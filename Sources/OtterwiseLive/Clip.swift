import AVFoundation
import OtterwiseCore
import QuartzCore

/// Fichiers d'un décor dans le bundle : `Scenes/<id>/`.
enum SceneFiles {
    static func catalog() throws -> SceneCatalog {
        guard let url = Bundle.main.url(forResource: "scenes", withExtension: "json") else {
            throw SceneCatalog.Invalid(reason: "scenes.json absent du bundle")
        }
        return try SceneCatalog(json: Data(contentsOf: url))
    }

    static func url(_ scene: SceneInfo, _ file: String) -> URL? {
        let url = Bundle.main.resourceURL?.appendingPathComponent("Scenes/\(scene.id)/\(file)")
        if let url, FileManager.default.fileExists(atPath: url.path) { return url }
        NSLog("Otterwise Live : média manquant %@/%@", scene.id, file)
        return nil
    }
}

enum Phase: String { case day, night }

/// Une ambiance (jour ou nuit d'un décor) : une image fixe et un lecteur, partagés par tous les écrans.
final class Clip {
    let scene: SceneInfo
    let phase: Phase
    private(set) var still: CGImage?
    private(set) var player: AVQueuePlayer?
    private(set) var state = ClipState.released
    private var looper: AVPlayerLooper?
    private var quality: Quality?

    init(_ scene: SceneInfo, _ phase: Phase) {
        self.scene = scene
        self.phase = phase
    }

    var name: String { "\(scene.id)/\(phase.rawValue)" }

    var framesPerSecond: Int {
        if case .playing(let quality) = state { return quality.framesPerSecond }
        return 0
    }

    /// `needed` vaut faux quand le mélange jour/nuit rend l'ambiance invisible : tout est alors libéré.
    func update(_ target: ClipState, needed: Bool) {
        if needed {
            if still == nil { still = loadStill() }
        } else {
            still = nil
        }
        apply(needed ? target : .released)
    }

    private func apply(_ target: ClipState) {
        guard target != state else { return }
        state = target
        switch target {
        case .released:
            unload()
        case .paused:
            player?.pause()
        case .playing(let wanted):
            if player == nil || quality != wanted { load(wanted) }
            player?.play()
        }
    }

    private func load(_ wanted: Quality) {
        unload()
        guard let url = SceneFiles.url(scene, phase.rawValue + (wanted == .eco ? "-eco" : "") + ".mp4") else { return }
        let player = AVQueuePlayer()
        player.isMuted = true
        player.preventsDisplaySleepDuringVideoPlayback = false
        looper = AVPlayerLooper(player: player, templateItem: AVPlayerItem(url: url))
        self.player = player
        quality = wanted
    }

    private func unload() {
        player?.pause()
        looper?.disableLooping()
        looper = nil
        player = nil
        quality = nil
    }

    private func loadStill() -> CGImage? {
        guard let url = SceneFiles.url(scene, phase.rawValue + ".png"), let source = CGImageSourceCreateWithURL(url as CFURL, nil) else { return nil }
        return CGImageSourceCreateImageAtIndex(source, 0, [kCGImageSourceShouldCacheImmediately: true] as CFDictionary)
    }
}

/// Affichage d'un `Clip` sur un écran : la vidéo par-dessus l'image fixe.
final class ClipLayer {
    let container = CALayer()
    let video = AVPlayerLayer()

    init(in root: CALayer) {
        container.frame = root.bounds
        container.allowsGroupOpacity = true
        container.contentsGravity = .resizeAspectFill
        container.masksToBounds = true
        video.frame = container.bounds
        video.videoGravity = .resizeAspectFill
        container.addSublayer(video)
        root.addSublayer(container)
    }

    func show(_ clip: Clip, opacity: Float, hidden: Bool) {
        container.contents = clip.still
        if video.player !== clip.player { video.player = clip.player }
        container.opacity = opacity
        container.isHidden = hidden
    }
}
