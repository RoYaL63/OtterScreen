import Cocoa
import OtterwiseCore

final class WallpaperWindow: NSWindow {
    private(set) var day: ClipLayer!
    private(set) var night: ClipLayer!

    init(screen: NSScreen) {
        super.init(contentRect: screen.frame, styleMask: .borderless, backing: .buffered, defer: false)
        isReleasedWhenClosed = false
        level = NSWindow.Level(rawValue: Int(CGWindowLevelForKey(.desktopWindow)) + 1)
        ignoresMouseEvents = true
        collectionBehavior = [.canJoinAllSpaces, .stationary, .ignoresCycle]
        hasShadow = false
        let view = contentView!
        view.wantsLayer = true
        day = ClipLayer(in: view.layer!)
        night = ClipLayer(in: view.layer!)
    }

    /// Le bureau est-il visible sur cet écran, compte tenu des fenêtres ouvertes ?
    func isDesktopVisible(windows: [CGRect]) -> Bool {
        guard occlusionState.contains(.visible) else { return false }
        guard let screen else { return true }
        // CGWindowList compte depuis le haut de l'écran principal, AppKit depuis le bas.
        let top = NSScreen.screens.first?.frame.maxY ?? 0
        let area = screen.visibleFrame
        return !isCovered(CGRect(x: area.minX, y: top - area.maxY, width: area.width, height: area.height), by: windows)
    }
}

/// Le décor courant et ses fenêtres, une par écran. Chaque vidéo n'est décodée qu'une fois.
final class Wallpaper {
    private(set) var windows: [WallpaperWindow] = []
    private(set) var day: Clip
    private(set) var night: Clip

    init(_ place: Place) {
        (day, night) = Self.clips(place)
    }

    func select(_ place: Place) {
        for clip in [day, night] { clip.update(.released, needed: false) }
        (day, night) = Self.clips(place)
    }

    func rebuildWindows(for screens: [NSScreen], onScreen: Bool = true) {
        let old = windows
        windows = screens.map(WallpaperWindow.init(screen:))
        if onScreen { windows.forEach { $0.orderFrontRegardless() } }
        old.forEach { $0.close() }
    }

    func update(_ state: ClipState, mix: Float) {
        CATransaction.begin()
        CATransaction.setDisableActions(true)
        day.update(state, needed: mix < 1)
        night.update(state, needed: mix > 0)
        for window in windows {
            window.day.show(day, opacity: 1, hidden: mix == 1)
            window.night.show(night, opacity: mix, hidden: mix == 0)
        }
        CATransaction.commit()
    }

    var framesPerSecond: Int { max(day.framesPerSecond, night.framesPerSecond) }

    private static func clips(_ place: Place) -> (Clip, Clip) {
        (Clip(name: place.prefix + "Day"), Clip(name: place.prefix + "Night"))
    }
}
