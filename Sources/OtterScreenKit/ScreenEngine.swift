import Cocoa
import OtterScreenCore

extension DisplayMode {
    /// Ordre de présentation dans un menu ou un sélecteur.
    public static let menuOrder: [DisplayMode] = [.adaptive, .animatedDay, .animatedNight, .stillAutomatic, .stillDay, .stillNight]

    public var title: String {
        switch self {
        case .adaptive: return "Animation adaptative"
        case .stillAutomatic: return "Image fixe automatique"
        case .stillDay: return "Image fixe de jour"
        case .stillNight: return "Image fixe de nuit"
        case .animatedDay: return "Animation de jour"
        case .animatedNight: return "Animation de nuit"
        }
    }
}

public enum Schedule: String, CaseIterable, Sendable {
    case dawn = "Dawn", dusk = "Dusk" // clés des préférences

    public var title: String { self == .dawn ? "Aube" : "Crépuscule" }
    /// En demi-heures.
    public var choices: ClosedRange<Int> { self == .dawn ? 8...22 : 30...46 }

    public static func range(_ halfHours: Int) -> String {
        String(format: "%02d h %02d – %02d h %02d", halfHours / 2, halfHours % 2 * 30, halfHours / 2 + 1, halfHours % 2 * 30)
    }
}

/// Le fond d'écran animé, sans interface : il affiche un décor sur chaque écran,
/// suit le jour et la nuit, et se met en pause quand personne ne le voit.
///
/// Celui qui le pilote (le menu de l'app autonome, le panneau d'OtterIsland)
/// lit `scene`, `mode` et `status`, et est prévenu par `onChange`.
@MainActor
public final class ScreenEngine {
    public struct Status: Equatable, Sendable {
        /// « Jour · 24 images/s », « Fondu · nuit 40 % · Image fixe »…
        public var title = ""
        public var followsSun = false
        /// Heures du soleil, ou la raison pour laquelle on s'en passe.
        public var sunDetail = ""
        /// Faux : les horaires fixes d'aube et de crépuscule s'appliquent.
        public var hasPosition = false

        public init(title: String = "", followsSun: Bool = false, sunDetail: String = "", hasPosition: Bool = false) {
            self.title = title
            self.followsSun = followsSun
            self.sunDetail = sunDetail
            self.hasPosition = hasPosition
        }
    }

    public private(set) var scenes: [SceneInfo]
    public private(set) var scene: SceneInfo
    public private(set) var mode = DisplayMode.adaptive
    public private(set) var status = Status()
    public private(set) var isRunning = false
    /// Appelé quand `scene`, `mode`, `status` ou un horaire change.
    public var onChange: @MainActor () -> Void = {}
    /// Une autre app vient de démarrer son moteur : celui-ci s'est arrêté
    /// pour ne pas afficher deux fonds. À l'app de dire quoi faire ensuite.
    public var onDisplaced: @MainActor (EngineHost) -> Void = { _ in }

    /// L'autre app qui affiche déjà le fond, s'il y en a une. `start()` la
    /// fait céder : à vérifier avant de démarrer sans que l'utilisateur l'ait
    /// demandé (au lancement de l'app, par exemple).
    public static func otherHost() -> EngineHost? { EngineHost.other() }

    private let store: SceneStore
    private let prefs: UserDefaults
    private let keyPrefix: String
    private let followsSunByDefault: Bool
    private let reportURL: URL?
    private let sun = SunTracker()
    private var wallpaper: Wallpaper?
    private var timer: Timer?
    private var observers: [(NotificationCenter, NSObjectProtocol)] = []
    private var displaysAsleep = false
    private var sessionInactive = false
    private var lastReport = ""
    private var host: EngineHost?
    private var hostObserver: NSObjectProtocol?

    /// - Parameters:
    ///   - scenes: les décors disponibles, au moins un.
    ///   - keyPrefix: préfixe des clés de préférences, pour une app qui a déjà les siennes.
    ///   - followsSunByDefault: suivre le soleil demande la position, donc une
    ///     autorisation : une app hôte peut préférer que ce soit un choix.
    ///   - reportURL: fichier de diagnostic, réécrit à chaque changement d'état.
    public init(scenes: [SceneInfo], store: SceneStore, defaults: UserDefaults = .standard, keyPrefix: String = "",
                followsSunByDefault: Bool = true, reportURL: URL? = nil) {
        precondition(!scenes.isEmpty, "ScreenEngine : aucun décor")
        self.scenes = scenes
        self.scene = scenes[0]
        self.store = store
        self.prefs = defaults
        self.keyPrefix = keyPrefix
        self.followsSunByDefault = followsSunByDefault
        self.reportURL = reportURL
        loadPreferences()
    }

    /// Relit le décor et le mode enregistrés. Refait au démarrage : l'app a pu
    /// reprendre d'anciens réglages entre-temps.
    private func loadPreferences() {
        prefs.register(defaults: [key("Solar"): followsSunByDefault, key(Schedule.dawn.rawValue): 7.0, key(Schedule.dusk.rawValue): 19.0])
        let saved = prefs.string(forKey: key("Wallpaper"))
        scene = scenes.first { $0.id == saved } ?? scenes[0]
        mode = DisplayMode(rawValue: prefs.integer(forKey: key("WallpaperMode"))) ?? .adaptive
    }

    private func key(_ name: String) -> String { keyPrefix + name }
    private var asleep: Bool { displaysAsleep || sessionInactive }
    public var fillsScreen: Bool { prefs.bool(forKey: key("FillScreen")) }

    public func setFillScreen(_ enabled: Bool) {
        prefs.set(enabled, forKey: key("FillScreen"))
        refresh()
        onChange()
    }

    public var followsSun: Bool { prefs.bool(forKey: key("Solar")) }

    public func hour(for schedule: Schedule) -> Double { prefs.double(forKey: key(schedule.rawValue)) }

    // MARK: Marche / arrêt

    public func start() {
        guard !isRunning else { return }
        isRunning = true
        loadPreferences()
        wallpaper = Wallpaper(scene, store: store)
        takeTurn()

        observeSystem()
        sun.onChange = { [weak self] in self?.refresh() }
        sun.start()
        rebuildWindows()
        let timer = Timer.scheduledTimer(withTimeInterval: 3, repeats: true) { [weak self] _ in
            MainActor.assumeIsolated { self?.refresh() }
        }
        timer.tolerance = 0.4
        self.timer = timer
    }

    /// Retire le fond animé : le fond d'écran de macOS réapparaît.
    public func stop() {
        guard isRunning else { return }
        isRunning = false
        timer?.invalidate()
        timer = nil
        for (center, observer) in observers { center.removeObserver(observer) }
        observers = []
        if let hostObserver { DistributedNotificationCenter.default().removeObserver(hostObserver) }
        hostObserver = nil
        host?.withdraw()
        host = nil
        sun.onChange = {}
        sun.disable()
        wallpaper?.close()
        wallpaper = nil
        lastReport = ""
        status = Status()
        onChange()
    }

    /// Annonce ce moteur aux autres apps, qui cèdent, et écoute leurs annonces
    /// pour céder à son tour.
    private func takeTurn() {
        let host = EngineHost.mine
        self.host = host
        hostObserver = DistributedNotificationCenter.default().addObserver(forName: EngineHost.changed, object: nil, queue: .main) { [weak self] note in
            let other = EngineHost(note.userInfo)
            MainActor.assumeIsolated {
                guard let self, let other, let mine = self.host, mine.yields(to: other) else { return }
                self.stop()
                self.onDisplaced(other)
            }
        }
        host.announce()
    }

    private func observeSystem() {
        let workspace = NSWorkspace.shared.notificationCenter
        func on(_ center: NotificationCenter, _ name: Notification.Name, _ action: @escaping @MainActor (ScreenEngine) -> Void) {
            let observer = center.addObserver(forName: name, object: nil, queue: .main) { [weak self] _ in
                MainActor.assumeIsolated {
                    guard let self else { return }
                    action(self)
                }
            }
            observers.append((center, observer))
        }
        // Deux drapeaux distincts : rallumer l'écran ne doit pas réactiver une session en arrière-plan.
        on(workspace, NSWorkspace.screensDidSleepNotification) { $0.displaysAsleep = true; $0.refresh() }
        on(workspace, NSWorkspace.screensDidWakeNotification) { $0.displaysAsleep = false; $0.refresh() }
        on(workspace, NSWorkspace.sessionDidResignActiveNotification) { $0.sessionInactive = true; $0.refresh() }
        on(workspace, NSWorkspace.sessionDidBecomeActiveNotification) { $0.sessionInactive = false; $0.refresh() }
        on(.default, NSApplication.didChangeScreenParametersNotification) { $0.rebuildWindows() }
    }

    // MARK: Commandes

    /// Remplace la liste des décors (un décor vient d'être installé ou retiré).
    /// Si le décor affiché a disparu, le premier de la liste prend sa place.
    public func setScenes(_ newScenes: [SceneInfo]) {
        guard !newScenes.isEmpty, newScenes != scenes else { return }
        scenes = newScenes
        if !scenes.contains(scene) {
            let saved = prefs.string(forKey: key("Wallpaper"))
            scene = scenes.first { $0.id == saved } ?? scenes[0]
            wallpaper?.select(scene)
            refresh()
        }
        onChange()
    }

    public func select(_ newScene: SceneInfo) {
        guard newScene != scene, scenes.contains(newScene) else { return }
        scene = newScene
        prefs.set(scene.id, forKey: key("Wallpaper"))
        wallpaper?.select(scene)
        refresh()
        onChange()
    }

    /// Recharge le décor affiché, dont les fichiers viennent d'être remplacés.
    public func reloadScene() {
        wallpaper?.select(scene)
        refresh()
    }

    public func select(_ newMode: DisplayMode) {
        mode = newMode
        prefs.set(mode.rawValue, forKey: key("WallpaperMode"))
        refresh()
        onChange()
    }

    public func setHour(_ hour: Double, for schedule: Schedule) {
        prefs.set(hour, forKey: key(schedule.rawValue))
        refresh()
        onChange()
    }

    public func toggleSun() {
        prefs.set(!followsSun, forKey: key("Solar"))
        if followsSun { sun.requestNow() } else { sun.disable() }
        refresh()
        onChange()
    }

    public func retryPosition() {
        sun.requestNow()
        refresh()
    }

    // MARK: Boucle

    private func rebuildWindows() {
        wallpaper?.rebuildWindows(for: NSScreen.screens)
        refresh()
    }

    private func currentMix(_ now: Date) -> Float {
        if let fixed = mode.fixedMix { return fixed }
        if followsSun, let solar = sun.solar { return solar.mix(at: now) }
        return fixedScheduleMix(at: now, dawn: hour(for: .dawn), dusk: hour(for: .dusk))
    }

    private func refresh() {
        guard let wallpaper else { return }
        let now = Date()
        if followsSun { sun.refresh(now: now, mayAsk: mode.fixedMix == nil && !asleep) }
        let sunDetail = followsSun ? (sun.solar?.summary ?? sun.status + " · horaires fixes") : "Horaires fixes"

        let battery = SystemState.onBattery, low = SystemState.lowPower
        // Inutile d'interroger les fenêtres si rien ne peut être animé.
        let mayPlay = mode.isAnimated && !low && !asleep
        let covering = mayPlay ? SystemState.opaqueWindows() : []
        let visible = wallpaper.windows.map { $0.isDesktopVisible(windows: covering) }
        let conditions = PlaybackConditions(mode: mode, onBattery: battery, lowPower: low, asleep: asleep, anyScreenVisible: visible.contains(true))
        let mix = currentMix(now)
        wallpaper.update(conditions.state, mix: mix, fillScreen: fillsScreen)

        report(wallpaper, mix: mix, sunDetail: sunDetail, visible: visible, context: "battery=\(battery) low=\(low) sleep=\(asleep)")
    }

    /// Met à jour `status` et le fichier de diagnostic, seulement si quelque chose a changé.
    private func report(_ wallpaper: Wallpaper, mix: Float, sunDetail: String, visible: [Bool], context: String) {
        let phase = mix == 0 ? "Jour" : mix == 1 ? "Nuit" : "Fondu · nuit \(Int((mix * 100).rounded())) %"
        let fps = wallpaper.framesPerSecond
        var info = "\(scene.title) · \(mode.title) · \(sunDetail) · \(phase) \(context)"
        for (window, isVisible) in zip(wallpaper.windows, visible) {
            info += " \(window.frame) visible=\(isVisible) fps=\(isVisible ? fps : 0) day=\(window.day.video.isReadyForDisplay) night=\(window.night.video.isReadyForDisplay)"
        }
        let newStatus = Status(title: fps == 0 ? "\(phase) · Image fixe" : "\(phase) · \(fps) images/s",
                               followsSun: followsSun, sunDetail: sunDetail, hasPosition: followsSun && sun.solar != nil)
        if newStatus != status {
            status = newStatus
            onChange()
        }
        guard info != lastReport else { return }
        lastReport = info
        if let reportURL { try? info.write(to: reportURL, atomically: true, encoding: .utf8) }
    }
}
