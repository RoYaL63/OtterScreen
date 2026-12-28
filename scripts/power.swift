// Mesure ce que l'animation coûte en énergie, pour la comparaison de la page (site/power.json).
// Lancement : sh scripts/power.sh [séries] [décor], sans toucher au Mac pendant la mesure (48 s par série).
//
// Chaque écran est couvert d'une fenêtre opaque : OtterScreen, dessous, se met en pause. La fenêtre affiche
// tour à tour l'image fixe, la vidéo éco (12 i/s) et la vidéo normale (24 i/s), puis laisse voir OtterScreen
// pour contrôle. La puissance est celle de tout le Mac, lue chaque seconde. On retient le niveau bas de
// chaque cas (10e centile) : le reste de l'activité du Mac n'ajoute du bruit que vers le haut.
import AppKit
import AVFoundation
import IOKit

setvbuf(stdout, nil, _IOLBF, 0)
let rounds = CommandLine.arguments.count > 1 ? Int(CommandLine.arguments[1]) ?? 10 : 10
let media = "Media/" + (CommandLine.arguments.count > 2 ? CommandLine.arguments[2] : "river")
let modes = ["Image fixe", "Vidéo 12 i/s", "Vidéo 24 i/s", "OtterScreen visible"]
let files = [nil, "/night-eco.mp4", "/night.mp4", nil]
let seconds = 8

// Capteur de puissance totale du Mac (clé PSTR du SMC), en watts.
var smc: io_connect_t = 0
IOServiceOpen(IOServiceGetMatchingService(kIOMainPortDefault, IOServiceMatching("AppleSMC")), mach_task_self_, 0, &smc)
func call(_ command: UInt8, size: UInt32 = 0) -> [UInt8] {
    var input = [UInt8](repeating: 0, count: 80), output = input, length = 80
    withUnsafeBytes(of: UInt32(0x50535452)) { input.replaceSubrange(0..<4, with: $0) } // "PSTR"
    withUnsafeBytes(of: size) { input.replaceSubrange(28..<32, with: $0) }
    input[42] = command
    IOConnectCallStructMethod(smc, 2, input, 80, &output, &length)
    return output
}
func watts() -> Double {
    let size = call(9)[28..<32].withUnsafeBytes { $0.loadUnaligned(as: UInt32.self) }
    return Double(call(5, size: size)[48..<52].withUnsafeBytes { $0.loadUnaligned(as: Float.self) })
}
guard watts() > 0.5, let source = CGImageSourceCreateWithURL(URL(fileURLWithPath: media + "/night.png") as CFURL, nil),
      let still = CGImageSourceCreateImageAtIndex(source, 0, nil) else {
    print("Capteur de puissance ou \(media)/night.png introuvable (à lancer depuis le dépôt, sur un Mac à puce Apple).")
    exit(1)
}

// L'écran ne doit ni s'assombrir ni s'éteindre pendant la mesure : cela fausserait la comparaison.
let awake = ProcessInfo.processInfo.beginActivity(options: [.idleDisplaySleepDisabled, .userInitiated], reason: "Mesure de puissance")

let app = NSApplication.shared
app.setActivationPolicy(.accessory)
var windows: [NSWindow] = [], layers: [AVPlayerLayer] = [], looper: AVPlayerLooper?
for screen in NSScreen.screens {
    let window = NSWindow(contentRect: screen.frame, styleMask: .borderless, backing: .buffered, defer: false)
    window.isOpaque = true
    window.ignoresMouseEvents = true
    window.hasShadow = false
    window.isReleasedWhenClosed = false
    let view = NSView(frame: CGRect(origin: .zero, size: screen.frame.size))
    view.wantsLayer = true
    view.layer!.contents = still
    view.layer!.contentsGravity = .resizeAspectFill
    view.layer!.masksToBounds = true
    let layer = AVPlayerLayer()
    layer.frame = view.bounds
    layer.videoGravity = .resizeAspectFill
    view.layer!.addSublayer(layer)
    window.contentView = view
    window.setFrame(screen.frame, display: true)
    windows.append(window)
    layers.append(layer)
}

func show(_ mode: Int) {
    looper?.disableLooping()
    looper = nil
    layers.forEach { $0.player?.pause(); $0.player = nil }
    guard mode < 3 else { return windows.forEach { $0.orderOut(nil) } }
    if let file = files[mode] {
        let player = AVQueuePlayer()
        player.isMuted = true
        player.preventsDisplaySleepDuringVideoPlayback = false
        looper = AVPlayerLooper(player: player, templateItem: AVPlayerItem(url: URL(fileURLWithPath: media + file)))
        layers.forEach { $0.player = player }
        player.play()
    }
    windows.forEach { $0.order(.below, relativeTo: 0) } // derrière les fenêtres ouvertes, devant le bureau
}

/// OtterScreen écrit son état ici : sert à vérifier qu'il est bien en pause sous la fenêtre.
func otterScreenPlays() -> Bool {
    let state = try? String(contentsOfFile: NSHomeDirectory() + "/Library/Caches/com.otterwise.otterscreen.txt", encoding: .utf8)
    return state?.contains("visible=true") ?? false
}
func low(_ values: [Double]) -> Double { values.isEmpty ? .nan : values.sorted()[Int(0.1 * Double(values.count - 1))] }

Task { @MainActor in
    var samples = [[[Double]]](repeating: [], count: modes.count) // [cas][série][relevés]
    var spoiled = 0
    for round in 0..<rounds {
        var line = "Série \(round + 1)/\(rounds) :"
        for mode in round % 2 == 0 ? Array(modes.indices) : modes.indices.reversed() {
            show(mode)
            try? await Task.sleep(for: .seconds(4))
            var values: [Double] = []
            for _ in 0..<seconds { values.append(watts()); try? await Task.sleep(for: .seconds(1)) }
            if mode < 3 && otterScreenPlays() { spoiled += 1; values = [] }
            samples[mode].append(values)
            line += String(format: "  %@ %.1f W", modes[mode], values.sorted()[safe: values.count / 2] ?? .nan)
        }
        print(line)
    }
    show(3)
    print("\nNiveau bas de chaque cas, tout le Mac compris :")
    let base = low(samples[0].flatMap { $0 })
    for mode in modes.indices {
        var text = String(format: "  %@  %.2f W", modes[mode].padding(toLength: 20, withPad: " ", startingAt: 0), low(samples[mode].flatMap { $0 }))
        if mode > 0 {
            // Intervalle à 95 % : on retire au sort des séries entières, 2 000 fois.
            let gaps = (0..<2000).map { _ -> Double in
                let pick = (0..<rounds).map { _ in Int.random(in: 0..<rounds) }
                return low(pick.flatMap { samples[mode][$0] }) - low(pick.flatMap { samples[0][$0] })
            }.filter { !$0.isNaN }.sorted()
            text += String(format: "   %+.2f W  (entre %+.2f et %+.2f)", low(samples[mode].flatMap { $0 }) - base, gaps[gaps.count / 40], gaps[gaps.count - 1 - gaps.count / 40])
        }
        print(text)
    }
    if spoiled > 0 { print("\n\(spoiled) relevés écartés : OtterScreen n'était pas en pause sous la fenêtre.") }
    exit(0)
}
app.run()

extension Array { subscript(safe index: Int) -> Element? { indices.contains(index) ? self[index] : nil } }
