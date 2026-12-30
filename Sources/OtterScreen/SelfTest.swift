import AVFoundation
import Cocoa
import OtterScreenCore
import OtterScreenKit

/// Vérifie le vrai bundle (médias, lecture, pause) sans rien afficher ni toucher aux préférences.
/// Lancement : OtterScreen --self-test [identifiants de décors]
enum SelfTest {
    private struct Failure: Error { let message: String }

    static func run(only ids: [String]) -> Int32 {
        do {
            let scenes = try SceneFiles.catalog().scenes
            for id in ids { try expect(scenes.contains { $0.id == id }, "décor inconnu : \(id)") }
            try checkMenu(scenes)
            try checkLoginItem()
            for scene in scenes where ids.isEmpty || ids.contains(scene.id) { try check(scene) }
            print("PASS")
            return 0
        } catch {
            print("ÉCHEC : \((error as? Failure)?.message ?? "\(error)")")
            return 1
        }
    }

    private static func expect(_ condition: Bool, _ message: String) throws {
        if !condition { throw Failure(message: message) }
    }

    private static func wait(_ seconds: Double, until done: () -> Bool = { false }) {
        let limit = Date().addingTimeInterval(seconds)
        while Date() < limit && !done() { RunLoop.main.run(until: Date().addingTimeInterval(0.02)) }
    }

    private static func time(_ clip: Clip) -> Double { clip.player?.currentTime().seconds ?? 0 }

    private static func checkMenu(_ scenes: [SceneInfo]) throws {
        let menu = StatusMenu(scenes: scenes)
        try expect(menu.sceneItems.count == scenes.count, "décors du menu")
        for item in menu.sceneItems {
            try expect(item.image != nil, "miniature absente : \(item.title)")
            if #available(macOS 27.0, *) { try expect(item.preferredImageVisibility == .visible, "miniature masquée : \(item.title)") }
        }
        for fill in [false, true] {
            menu.markFraming(fill: fill)
            try expect(menu.framingItems.filter { $0.state == .on }.map(\.tag) == [fill ? 1 : 0], "cadrage")
        }
        for mode in DisplayMode.allCases {
            menu.mark(scene: scenes[0], mode: mode)
            try expect(menu.modeItems.filter { $0.state == .on }.map(\.tag) == [mode.rawValue], "coche du mode \(mode)")
        }
    }

    private static func checkLoginItem() throws {
        let folder = FileManager.default.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        defer { try? FileManager.default.removeItem(at: folder) }
        let item = LoginItem(directory: folder)
        try item.replaceLegacy()
        try expect(!item.isEnabled, "ouverture à la connexion activée sans demande")
        try FileManager.default.createDirectory(at: folder, withIntermediateDirectories: true)
        let old = folder.appendingPathComponent("\(Legacy.identifier).plist")
        try Data().write(to: old)
        try item.replaceLegacy()
        try expect(item.isEnabled && !FileManager.default.fileExists(atPath: old.path), "reprise de l'ouverture à la connexion")
        try item.toggle()
        try expect(!item.isEnabled, "désactivation de l'ouverture à la connexion")
    }

    // Le même décor doit aussi couvrir les écrans absents pendant le test.
    private static func checkFraming(_ layer: ClipLayer, _ clip: Clip) throws {
        guard let image = clip.still else { throw Failure(message: "Panorama absent") }
        let original = layer.container.bounds
        let ratio = CGFloat(image.width) / CGFloat(image.height)
        let player = clip.player
        CATransaction.begin()
        CATransaction.setDisableActions(true)
        defer {
            layer.container.bounds = original
            layer.show(clip, opacity: 1, hidden: false)
            CATransaction.commit()
        }
        for (w, h) in [(1470, 956), (3440, 1440), (3840, 1080), (900, 1440), (image.width, image.height)] {
            let bounds = CGRect(x: 0, y: 0, width: w, height: h)
            layer.container.bounds = bounds
            layer.show(clip, opacity: 1, hidden: false)
            let frame = layer.picture.frame
            try expect(frame == layer.video.frame && bounds.insetBy(dx: -0.01, dy: -0.01).contains(frame),
                       "Le panorama dépasse l’écran")
            try expect(abs(frame.width / frame.height - ratio) < 0.00001 &&
                       min(bounds.width - frame.width, bounds.height - frame.height) < 0.01,
                       "Déformation ou réduction excessive")
            let backdrop = layer.container.contents as AnyObject?
            try expect((backdrop != nil) == (bounds != frame), "Remplissage des marges")
            // À cette taille le dessin occupe les 1470 points. Le fond de secours
            // est limité à 1152 et ne doit pas masquer un oubli à l'assemblage.
            if w == 1470 && h == 956 {
                guard let backdrop else { throw Failure(message: clip.name + " : fond manquant") }
                try expect(CFGetTypeID(backdrop) == CGImage.typeID && (backdrop as! CGImage).width == w,
                           clip.name + " : prolongement illustré absent du bundle")
            }
            layer.show(clip, opacity: 0.6, hidden: false)
            try expect(layer.container.contents as AnyObject? === backdrop && layer.video.player === player,
                       "Le fondu a recréé les marges ou le lecteur")
        }
    }

    private static func check(_ scene: SceneInfo) throws {
        let name = scene.title
        let wallpaper = Wallpaper(scene, store: SceneFiles.store)
        // Deux fenêtres, même avec un seul écran, pour tester le lecteur partagé.
        let screens = NSScreen.screens
        wallpaper.rebuildWindows(for: screens.count == 1 ? screens + screens : screens, onScreen: false)
        let day = wallpaper.day, night = wallpaper.night

        for (mix, shown, other) in [(Float(0), day, night), (1, night, day)] {
            wallpaper.update(.released, mix: mix)
            try expect(shown.still != nil && shown.player == nil, "\(name) : image fixe \(shown.name)")
            try expect(other.still == nil && other.player == nil, "\(name) : \(other.name) devrait être libéré")

            for quality in [Quality.eco, .full] {
                wallpaper.update(.playing(quality), mix: mix)
                wait(3) { time(shown) > 0.3 }
                try expect(time(shown) > 0.3, "\(name) : \(shown.name) \(quality) ne démarre pas")
                try expect(other.player == nil, "\(name) : \(other.name) décodé pour rien")
            }

            for window in wallpaper.windows {
                let layer = mix == 0 ? window.day! : window.night!
                let bounds = layer.container.bounds
                wait(2) { !layer.video.videoRect.isEmpty }
                let rect = layer.video.convert(layer.video.videoRect, to: layer.container)
                try expect(layer.picture.frame == layer.video.frame, "Alignement de l’image et de la vidéo")
                try expect(abs(rect.midX - bounds.midX) < 1 && abs(rect.midY - bounds.midY) < 1, "Centrage")
                try expect(!rect.isEmpty && bounds.insetBy(dx: -1, dy: -1).contains(rect), "panorama entier")
                if let still = shown.still {
                    let ratio = CGFloat(still.width) / CGFloat(still.height)
                    try expect(abs(rect.width / rect.height - ratio) < 0.01, "proportions du panorama")
                }
                if scene.id == "sanctuary" { print("Panorama", bounds.size, rect) }
            }
            let player = shown.player
            let illustrated = ["coast", "desert", "library", "refuge", "river", "rooftop", "sanctuary", "space"]
            if illustrated.contains(scene.id), let window = wallpaper.windows.first {
                let layer = mix == 0 ? window.day! : window.night!
                try checkFraming(layer, shown)
            }
            for fill in [false, true, false] {
                wallpaper.update(.playing(.full), mix: mix, fillScreen: fill)
                for window in wallpaper.windows {
                    let layer = mix == 0 ? window.day! : window.night!
                    try expect(layer.picture.contentsGravity == (fill ? .resizeAspectFill : .resizeAspect), "cadrage fixe")
                    try expect(layer.video.videoGravity == (fill ? .resizeAspectFill : .resizeAspect), "cadrage animé")
                    let margins = !fill && layer.picture.frame != layer.container.bounds
                    try expect((layer.container.contents != nil) == margins, "marges du panorama")
                    try expect(layer.video.player === player, "changement de cadrage sans redémarrage")
                }
            }
            wallpaper.update(.paused, mix: mix)
            wait(0.2)
            let paused = time(shown)
            for (index, window) in wallpaper.windows.enumerated() {
                let layer = mix == 0 ? window.day! : window.night!
                try expect(!layer.container.isHidden && layer.video.player === player, "\(name) : couche de l'écran \(index)")
                try expect(layer.video.isReadyForDisplay, "\(name) : pas d'image sur l'écran \(index)")
            }
            wait(0.2)
            try expect(time(shown) == paused, "\(name) : la pause ne tient pas")
            wallpaper.update(.playing(.full), mix: mix)
            wait(0.2)
            try expect(shown.player === player && time(shown) >= paused, "\(name) : la reprise repart de zéro")
            print(shown.name, "OK")
        }

        wallpaper.update(.playing(.full), mix: 0.5)
        wait(3) { time(day) > 0.2 && time(night) > 0.2 }
        try expect(time(day) > 0.2 && time(night) > 0.2, "\(name) : fondu")
        if scene.id == "river" {
            for quality in [Quality.full, .eco] {
                wallpaper.update(.playing(quality), mix: 0)
                wait(3) { time(day) > 0.1 }
                day.player?.seek(to: CMTime(seconds: 26, preferredTimescale: 600),
                                 toleranceBefore: .zero, toleranceAfter: .zero)
                wait(2) { time(day) >= 25.9 }
                try expect(time(day) >= 25.9, "Carpe accessible le jour")
                wallpaper.update(.playing(quality), mix: 0.01)
                wait(3) { time(day) > 5.9 && time(night) > 0.1 }
                try expect((5.9..<9).contains(time(day)), "Reprise du fondu sans carpe à 6 s (\(time(day)) s)")
                let player = day.player, item = player?.currentItem
                wallpaper.update(.playing(quality), mix: 0.8)
                try expect(day.player === player, "Lecteur stable pendant le fondu")
                player?.seek(to: CMTime(seconds: 19.7, preferredTimescale: 600),
                             toleranceBefore: .zero, toleranceAfter: .zero)
                wait(3) { player?.currentItem !== item && time(day) < 2 }
                try expect(player?.currentItem !== item && time(day) < 2 && time(night) > 0,
                           "Boucle de 20 s sans carpe pendant le fondu en \(quality)")
            }
        }
        wallpaper.select(scene)
        try expect(day.player == nil && night.player == nil && day.still == nil, "\(name) : libération")
    }
}
