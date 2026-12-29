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
    // Art/river/day.inc réserve la première boucle de 20 s au fondu sans carpe.
    private static let riverPeriod = 20.0
    private var riverBlend = false
    private var resumeObserver: NSKeyValueObservation?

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
    public func update(_ target: ClipState, needed: Bool, blending: Bool = false) {
        if needed {
            if still == nil, let image = loadStill() {
                still = image
            }
        } else {
            still = nil
        }
        let cleanLoop = needed && blending && phase == .day && scene.id == "river"
        var resume: CMTime?
        if cleanLoop != riverBlend {
            riverBlend = cleanLoop
            // Conserver la phase de l'écume et du ciel aux deux limites du fondu.
            if let t = player?.currentTime().seconds, t.isFinite {
                resume = CMTime(seconds: t.truncatingRemainder(dividingBy: Self.riverPeriod),
                                preferredTimescale: 600)
            }
            apply(.released)
        }
        apply(needed ? target : .released)
        if let resume, let player {
            // Le looper insère son premier élément de manière asynchrone.
            resumeObserver = player.observe(\.status, options: [.initial, .new]) { [weak self] queue, _ in
                guard queue.status == .readyToPlay else { return }
                DispatchQueue.main.async {
                    guard let self, self.player === queue, self.resumeObserver != nil else { return }
                    self.resumeObserver = nil
                    queue.seek(to: resume, toleranceBefore: .zero, toleranceAfter: .zero)
                }
            }
        }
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
        let item = AVPlayerItem(url: url)
        if riverBlend {
            let end = CMTime(seconds: Self.riverPeriod, preferredTimescale: 600)
            looper = AVPlayerLooper(player: player, templateItem: item,
                                    timeRange: CMTimeRange(start: .zero, duration: end))
        } else {
            looper = AVPlayerLooper(player: player, templateItem: item)
        }
        self.player = player
        quality = wanted
    }

    private func unload() {
        resumeObserver = nil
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
    private let topJoin = CALayer()
    private let bottomJoin = CALayer()
    private var lastImage: CGImage?
    private var lastBounds: CGRect = .null
    private var lastFill = false

    init(in root: CALayer) {
        container.frame = root.bounds
        container.autoresizingMask = [.layerWidthSizable, .layerHeightSizable]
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
        container.addSublayer(topJoin)
        container.addSublayer(bottomJoin)
        root.addSublayer(container)
    }

    public func show(_ clip: Clip, opacity: Float, hidden: Bool, fillScreen: Bool = false) {
        // Un lecteur partagé, mais chaque écran a son propre rapport de forme.
        // Limiter la couche vidéo au panorama évite que ses marges opaques
        // recouvrent le prolongement, en particulier lors de la reprise.
        let bounds = container.bounds
        if clip.still !== lastImage || bounds != lastBounds || lastFill != fillScreen {
            lastImage = clip.still
            lastBounds = bounds
            lastFill = fillScreen
            var frame = bounds
            topJoin.contents = nil
            bottomJoin.contents = nil
            if !fillScreen, let image = clip.still {
                let panorama = Panorama(image: image, bounds: bounds)
                frame = panorama.frame
                container.contents = panorama.background(image, scene: clip.scene.id, phase: clip.phase.rawValue)
                // L'aurore et les éclairs peuvent changer de couleur au bord du film.
                // Deux raccords fixes évitent de filtrer la vidéo à chaque image.
                if bounds.height - frame.height > frame.height * 0.02 {
                    for (layer, top) in [(topJoin, true), (bottomJoin, false)] {
                        guard let strip = Panorama.join(image, top: top) else { continue }
                        let h = frame.height * CGFloat(strip.height) / CGFloat(image.height)
                        layer.frame = CGRect(x: frame.minX, y: top ? frame.maxY - h : frame.minY,
                                             width: frame.width, height: h)
                        layer.contents = strip
                    }
                }
            } else {
                container.contents = nil
            }
            picture.contents = clip.still
            picture.contentsGravity = fillScreen ? .resizeAspectFill : .resizeAspect
            video.videoGravity = fillScreen ? .resizeAspectFill : .resizeAspect
            picture.frame = frame
            video.frame = frame
        }
        if video.player !== clip.player { video.player = clip.player }
        container.opacity = opacity
        container.isHidden = hidden
    }
}
