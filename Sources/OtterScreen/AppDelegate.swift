import Cocoa
import OtterScreenCore

final class AppDelegate: NSObject, NSApplicationDelegate {
    private let prefs = UserDefaults.standard
    private let statusItem = NSStatusBar.system.statusItem(withLength: NSStatusItem.squareLength)
    private let catalog: SceneCatalog
    private let statusMenu: StatusMenu
    private let sun = SunTracker()
    private var wallpaper: Wallpaper!
    private var scene: SceneInfo
    private var mode = DisplayMode.adaptive
    private var displaysAsleep = false
    private var sessionInactive = false
    private var lastReport = ""
    private let reportURL = FileManager.default.homeDirectoryForCurrentUser
        .appendingPathComponent("Library/Caches/com.otterwise.otterscreen.txt")

    init(catalog: SceneCatalog) {
        self.catalog = catalog
        statusMenu = StatusMenu(scenes: catalog.scenes)
        scene = catalog.scenes[0]
        super.init()
    }

    private var asleep: Bool { displaysAsleep || sessionInactive }
    private var followsSun: Bool { prefs.bool(forKey: "Solar") }

    func applicationDidFinishLaunching(_ note: Notification) {
        let others = NSRunningApplication.runningApplications(withBundleIdentifier: Bundle.main.bundleIdentifier ?? "")
        if others.contains(where: { $0.processIdentifier != ProcessInfo.processInfo.processIdentifier }) {
            NSApp.terminate(nil)
            return
        }

        Legacy.importOnce()
        prefs.register(defaults: ["Solar": true, Schedule.dawn.rawValue: 7.0, Schedule.dusk.rawValue: 19.0])
        scene = catalog.scene(savedID: prefs.string(forKey: "Wallpaper"), legacyIndex: prefs.integer(forKey: "WallpaperIndex"))
        mode = DisplayMode(rawValue: prefs.integer(forKey: "WallpaperMode")) ?? .adaptive
        wallpaper = Wallpaper(scene)

        setUpMenu()
        observeSystem()
        sun.onChange = { [weak self] in self?.refresh() }
        sun.start()
        rebuildWindows()
        Timer.scheduledTimer(withTimeInterval: 3, repeats: true) { [weak self] _ in self?.refresh() }.tolerance = 0.4
    }

    private func setUpMenu() {
        statusItem.button?.image = NSImage(systemSymbolName: "water.waves", accessibilityDescription: "OtterScreen")
        statusItem.menu = statusMenu.menu
        statusMenu.mark(scene: scene, mode: mode)
        statusMenu.markLogin(LoginItem().isEnabled)
        for schedule in Schedule.allCases { statusMenu.markSchedule(schedule, hour: prefs.double(forKey: schedule.rawValue)) }

        statusMenu.onScene = { [weak self] in self?.select($0) }
        statusMenu.onMode = { [weak self] in self?.select($0) }
        statusMenu.onSchedule = { [weak self] schedule, hour in
            self?.prefs.set(hour, forKey: schedule.rawValue)
            self?.statusMenu.markSchedule(schedule, hour: hour)
            self?.refresh()
        }
        statusMenu.onToggleSun = { [weak self] in
            guard let self else { return }
            prefs.set(!followsSun, forKey: "Solar")
            if followsSun { sun.requestNow() } else { sun.disable() }
            refresh()
        }
        statusMenu.onRetryPosition = { [weak self] in
            self?.sun.requestNow()
            self?.refresh()
        }
        statusMenu.onToggleLogin = { [weak self] in
            do { try LoginItem().toggle() } catch { NSAlert(error: error).runModal() }
            self?.statusMenu.markLogin(LoginItem().isEnabled)
        }
    }

    private func observeSystem() {
        let workspace = NSWorkspace.shared.notificationCenter
        func on(_ name: Notification.Name, _ action: @escaping (AppDelegate) -> Void) {
            workspace.addObserver(forName: name, object: nil, queue: .main) { [weak self] _ in
                guard let self else { return }
                action(self)
                refresh()
            }
        }
        // Deux drapeaux distincts : rallumer l'écran ne doit pas réactiver une session en arrière-plan.
        on(NSWorkspace.screensDidSleepNotification) { $0.displaysAsleep = true }
        on(NSWorkspace.screensDidWakeNotification) { $0.displaysAsleep = false }
        on(NSWorkspace.sessionDidResignActiveNotification) { $0.sessionInactive = true }
        on(NSWorkspace.sessionDidBecomeActiveNotification) { $0.sessionInactive = false }
        NotificationCenter.default.addObserver(forName: NSApplication.didChangeScreenParametersNotification, object: nil, queue: .main) { [weak self] _ in
            self?.rebuildWindows()
        }
    }

    private func select(_ newScene: SceneInfo) {
        guard newScene != scene else { return }
        scene = newScene
        prefs.set(scene.id, forKey: "Wallpaper")
        statusMenu.mark(scene: scene, mode: mode)
        wallpaper.select(scene)
        refresh()
    }

    private func select(_ newMode: DisplayMode) {
        mode = newMode
        prefs.set(mode.rawValue, forKey: "WallpaperMode")
        statusMenu.mark(scene: scene, mode: mode)
        refresh()
    }

    private func rebuildWindows() {
        wallpaper.rebuildWindows(for: NSScreen.screens)
        refresh()
    }

    private func currentMix(_ now: Date) -> Float {
        if let fixed = mode.fixedMix { return fixed }
        if followsSun, let solar = sun.solar { return solar.mix(at: now) }
        return fixedScheduleMix(at: now, dawn: prefs.double(forKey: Schedule.dawn.rawValue), dusk: prefs.double(forKey: Schedule.dusk.rawValue))
    }

    private func refresh() {
        guard wallpaper != nil else { return }
        let now = Date()
        if followsSun { sun.refresh(now: now, mayAsk: mode.fixedMix == nil && !asleep) }
        let sunDetail = followsSun ? (sun.solar?.summary ?? sun.status + " · horaires fixes") : "Horaires fixes"
        statusMenu.markSun(enabled: followsSun, detail: sunDetail, hasPosition: followsSun && sun.solar != nil)

        let battery = SystemState.onBattery, low = SystemState.lowPower
        // Inutile d'interroger les fenêtres si rien ne peut être animé.
        let mayPlay = mode.isAnimated && !low && !asleep
        let covering = mayPlay ? SystemState.opaqueWindows() : []
        let visible = wallpaper.windows.map { $0.isDesktopVisible(windows: covering) }
        let conditions = PlaybackConditions(mode: mode, onBattery: battery, lowPower: low, asleep: asleep, anyScreenVisible: visible.contains(true))
        let mix = currentMix(now)
        wallpaper.update(conditions.state, mix: mix)

        report(mix: mix, sunDetail: sunDetail, visible: visible, context: "battery=\(battery) low=\(low) sleep=\(asleep)")
    }

    /// Met à jour le menu et le fichier de diagnostic, seulement si quelque chose a changé.
    private func report(mix: Float, sunDetail: String, visible: [Bool], context: String) {
        let phase = mix == 0 ? "Jour" : mix == 1 ? "Nuit" : "Fondu · nuit \(Int((mix * 100).rounded())) %"
        let fps = wallpaper.framesPerSecond
        var info = "\(scene.title) · \(mode.title) · \(sunDetail) · \(phase) \(context)"
        for (window, isVisible) in zip(wallpaper.windows, visible) {
            info += " \(window.frame) visible=\(isVisible) fps=\(isVisible ? fps : 0) day=\(window.day.video.isReadyForDisplay) night=\(window.night.video.isReadyForDisplay)"
        }
        guard info != lastReport else { return }
        lastReport = info
        let title = fps == 0 ? "\(phase) · Image fixe" : "\(phase) · \(fps) images/s"
        statusMenu.setTitle(title)
        statusItem.button?.toolTip = title
        try? info.write(to: reportURL, atomically: true, encoding: .utf8)
    }
}
