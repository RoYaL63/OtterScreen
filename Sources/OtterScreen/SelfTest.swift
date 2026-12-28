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

    private static func check(_ scene: SceneInfo) throws {
        let name = scene.title
        let wallpaper = Wallpaper(scene, store: SceneFiles.store)
        // Deux fenêtres, même avec un seul écran, pour tester le lecteur partagé.
        wallpaper.rebuildWindows(for: [NSScreen.screens[0], NSScreen.screens[0]], onScreen: false)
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

            let player = shown.player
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
        wallpaper.select(scene)
        try expect(day.player == nil && night.player == nil && day.still == nil, "\(name) : libération")
    }
}
