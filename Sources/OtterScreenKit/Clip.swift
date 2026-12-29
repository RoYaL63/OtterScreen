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
    fileprivate var backdrop: CGImage?

    // Couleurs diffuses pour les marges. Calcul unique, partagé entre les écrans.
    private func backdrop(for image: CGImage) -> CGImage? {
        let w = 24, h = 10
        guard let context = CGContext(data: nil, width: w, height: h, bitsPerComponent: 8,
                                      bytesPerRow: w * 4, space: CGColorSpaceCreateDeviceRGB(),
                                      bitmapInfo: CGImageAlphaInfo.noneSkipLast.rawValue) else { return nil }
        let rect = CGRect(x: 0, y: 0, width: w, height: h)
        context.interpolationQuality = .high
        context.draw(image, in: rect)
        context.setFillColor(red: 0.015, green: 0.025, blue: 0.055, alpha: 0.45)
        context.fill(rect)
        return context.makeImage()
    }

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
            if still == nil, let image = loadStill() {
                still = image
                backdrop = backdrop(for: image)
            }
        } else {
            still = nil
            backdrop = nil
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
    public let picture = CALayer()

    init(in root: CALayer) {
        container.frame = root.bounds
        container.allowsGroupOpacity = true
        container.contentsGravity = .resize
        container.magnificationFilter = .linear
        picture.frame = container.bounds
        picture.contentsGravity = .resizeAspect
        container.addSublayer(picture)
        container.masksToBounds = true
        video.frame = container.bounds
        video.videoGravity = .resizeAspect
        container.addSublayer(video)
        root.addSublayer(container)
    }

    public func show(_ clip: Clip, opacity: Float, hidden: Bool, fillScreen: Bool = false) {
        container.contents = fillScreen ? nil : clip.backdrop
        picture.contents = clip.still
        picture.contentsGravity = fillScreen ? .resizeAspectFill : .resizeAspect
        video.videoGravity = fillScreen ? .resizeAspectFill : .resizeAspect
        if video.player !== clip.player { video.player = clip.player }
        container.opacity = opacity
        container.isHidden = hidden
    }
}
