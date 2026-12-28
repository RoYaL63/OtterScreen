import AVFoundation
import OtterwiseCore
import QuartzCore

enum Place: Int, CaseIterable {
    case river = 0, refuge, library, rooftop // valeurs enregistrées dans les préférences

    var title: String {
        switch self {
        case .river: return "Rivière"
        case .refuge: return "Refuge islandais"
        case .library: return "Bibliothèque enchantée"
        case .rooftop: return "Rooftop cyberpunk"
        }
    }

    var prefix: String {
        switch self {
        case .river: return ""
        case .refuge: return "Refuge"
        case .library: return "Library"
        case .rooftop: return "Roof"
        }
    }
}

func mediaURL(_ name: String, _ ext: String) -> URL? {
    let url = Bundle.main.url(forResource: name, withExtension: ext)
    if url == nil { NSLog("Otterwise Live : média manquant %@.%@", name, ext) }
    return url
}

/// Une ambiance (jour ou nuit d'un décor) : une image fixe et un lecteur, partagés par tous les écrans.
final class Clip {
    let name: String
    private(set) var still: CGImage?
    private(set) var player: AVQueuePlayer?
    private(set) var state = ClipState.released
    private var looper: AVPlayerLooper?
    private var quality: Quality?

    init(name: String) { self.name = name }

    var framesPerSecond: Int {
        if case .playing(let quality) = state { return quality.framesPerSecond }
        return 0
    }

    /// `needed` vaut faux quand le mélange jour/nuit rend l'ambiance invisible : tout est alors libéré.
    func update(_ target: ClipState, needed: Bool) {
        if needed {
            if still == nil { still = Self.loadStill(name) }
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
        guard let url = mediaURL(name + (wanted == .eco ? "Eco" : ""), "mp4") else { return }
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

    private static func loadStill(_ name: String) -> CGImage? {
        guard let url = mediaURL(name, "png"), let source = CGImageSourceCreateWithURL(url as CFURL, nil) else { return nil }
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
