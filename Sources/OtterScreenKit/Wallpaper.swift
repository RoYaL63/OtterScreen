import Cocoa
import OtterScreenCore

public final class WallpaperWindow: NSWindow {
    public private(set) var day: ClipLayer!
    public private(set) var night: ClipLayer!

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
    public func isDesktopVisible(windows: [CGRect]) -> Bool {
        guard occlusionState.contains(.visible) else { return false }
        guard let screen else { return true }
        // CGWindowList compte depuis le haut de l'écran principal, AppKit depuis le bas.
        let top = NSScreen.screens.first?.frame.maxY ?? 0
        let area = screen.visibleFrame
        return !isCovered(CGRect(x: area.minX, y: top - area.maxY, width: area.width, height: area.height), by: windows)
    }
}

/// Le décor courant et ses fenêtres, une par écran. Chaque vidéo n'est décodée qu'une fois.
public final class Wallpaper {
    public private(set) var windows: [WallpaperWindow] = []
    public private(set) var day: Clip
    public private(set) var night: Clip
    private let store: SceneStore

    public init(_ scene: SceneInfo, store: SceneStore) {
        self.store = store
        (day, night) = Self.clips(scene, store)
    }

    /// À rappeler avec le même décor quand ses fichiers ont été remplacés sur le disque.
    public func select(_ scene: SceneInfo) {
        for clip in [day, night] { clip.update(.released, needed: false) }
        (day, night) = Self.clips(scene, store)
    }

    /// Referme tout : plus aucune fenêtre ni lecteur.
    public func close() {
        for clip in [day, night] { clip.update(.released, needed: false) }
        rebuildWindows(for: [])
    }

    public func rebuildWindows(for screens: [NSScreen], onScreen: Bool = true) {
        let old = windows
        windows = screens.map(WallpaperWindow.init(screen:))
        if onScreen { windows.forEach { $0.orderFrontRegardless() } }
        old.forEach { $0.close() }
    }

    public func update(_ state: ClipState, mix: Float, fillScreen: Bool = false) {
        CATransaction.begin()
        CATransaction.setDisableActions(true)
        day.update(state, needed: mix < 1, blending: mix > 0 && mix < 1)
        night.update(state, needed: mix > 0)
        for window in windows {
            window.day.show(day, opacity: 1, hidden: mix == 1, fillScreen: fillScreen)
            window.night.show(night, opacity: mix, hidden: mix == 0, fillScreen: fillScreen)
        }
        CATransaction.commit()
    }

    public var framesPerSecond: Int { max(day.framesPerSecond, night.framesPerSecond) }

    private static func clips(_ scene: SceneInfo, _ store: SceneStore) -> (Clip, Clip) {
        (Clip(scene, .day, store: store), Clip(scene, .night, store: store))
    }
}
