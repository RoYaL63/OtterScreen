import AVFoundation
import OtterScreenCore
import QuartzCore

public enum Phase: String { case day, night }

/// Une ambiance (jour ou nuit d'un décor) : une image fixe et un lecteur, partagés par tous les écrans.
public final class Clip {
    public let scene: SceneInfo
    public let phase: Phase
    public private(set) var still: CGImage?
    public private(set) var player: AVQueuePlayer?
    public private(set) var state = ClipState.released
    private let store: SceneStore
    private var looper: AVPlayerLooper?
    private var quality: Quality?

    public init(_ scene: SceneInfo, _ phase: Phase, store: SceneStore) {
        self.scene = scene
        self.phase = phase
        self.store = store
    }

    public var name: String { "\(scene.id)/\(phase.rawValue)" }

    public var framesPerSecond: Int {
        if case .playing(let quality) = state { return quality.framesPerSecond }
        return 0
    }

    /// `needed` vaut faux quand le mélange jour/nuit rend l'ambiance invisible : tout est alors libéré.
    public func update(_ target: ClipState, needed: Bool) {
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
        guard let url = store.url(scene, phase.rawValue + (wanted == .eco ? "-eco" : "") + ".mp4") else { return }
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
        guard let url = store.url(scene, phase.rawValue + ".png"), let source = CGImageSourceCreateWithURL(url as CFURL, nil) else { return nil }
        return CGImageSourceCreateImageAtIndex(source, 0, [kCGImageSourceShouldCacheImmediately: true] as CFDictionary)
    }
}

/// Affichage d'un `Clip` sur un écran : la vidéo par-dessus l'image fixe.
public final class ClipLayer {
    public let container = CALayer()
    public let video = AVPlayerLayer()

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

    public func show(_ clip: Clip, opacity: Float, hidden: Bool) {
        container.contents = clip.still
        if video.player !== clip.player { video.player = clip.player }
        container.opacity = opacity
        container.isHidden = hidden
    }
}
