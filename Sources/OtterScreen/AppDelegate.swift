import Cocoa
import OtterScreenCore
import OtterScreenKit

/// L'app autonome : une icône de barre des menus posée sur le moteur.
@MainActor
final class AppDelegate: NSObject, NSApplicationDelegate {
    private let prefs = UserDefaults.standard
    private let statusItem = NSStatusBar.system.statusItem(withLength: NSStatusItem.squareLength)
    private let catalog: SceneCatalog
    private let statusMenu: StatusMenu
    private let engine: ScreenEngine

    init(catalog: SceneCatalog) {
        self.catalog = catalog
        statusMenu = StatusMenu(scenes: catalog.scenes)
        engine = ScreenEngine(
            scenes: catalog.scenes, store: SceneFiles.store,
            reportURL: FileManager.default.homeDirectoryForCurrentUser
                .appendingPathComponent("Library/Caches/com.otterwise.otterscreen.txt"))
        super.init()
    }

    func applicationDidFinishLaunching(_ note: Notification) {
        let others = NSRunningApplication.runningApplications(withBundleIdentifier: Bundle.main.bundleIdentifier ?? "")
        if others.contains(where: { $0.processIdentifier != ProcessInfo.processInfo.processIdentifier }) {
            NSApp.terminate(nil)
            return
        }

        Legacy.importOnce()
        // Avant `scenes.json`, les préférences enregistraient un numéro de décor.
        if prefs.string(forKey: "Wallpaper") == nil, prefs.object(forKey: "WallpaperIndex") != nil {
            prefs.set(catalog.scene(savedID: nil, legacyIndex: prefs.integer(forKey: "WallpaperIndex")).id, forKey: "Wallpaper")
        }

        // Une autre app (OtterIsland) affiche déjà le fond : démarrer ici la
        // ferait céder. C'est un choix, on le demande.
        if let other = ScreenEngine.otherHost(), !asksToManageHere(insteadOf: other) {
            yield()
            return
        }

        setUpMenu()
        engine.onChange = { [weak self] in self?.reflect() }
        engine.onDisplaced = { [weak self] _ in self?.yield() }
        engine.start()
        reflect()
    }

    private func asksToManageHere(insteadOf other: EngineHost) -> Bool {
        let alert = NSAlert()
        alert.messageText = "\(other.name) gère déjà le fond animé"
        alert.informativeText = "Un seul des deux doit l'afficher : sinon deux fonds tournent l'un sur l'autre, pour rien. Si tu laisses \(other.name), OtterScreen se ferme et ne s'ouvrira plus à la connexion."
        alert.addButton(withTitle: "Laisser \(other.name)")
        alert.addButton(withTitle: "Gérer ici")
        NSApp.activate(ignoringOtherApps: true)
        return alert.runModal() == .alertSecondButtonReturn
    }

    /// Le fond est géré ailleurs : on se retire pour de bon, sans revenir à
    /// la prochaine connexion.
    private func yield() {
        let login = LoginItem()
        if login.isEnabled { try? login.toggle() }
        NSApp.terminate(nil)
    }

    private func setUpMenu() {
        statusItem.button?.image = NSImage(systemSymbolName: "water.waves", accessibilityDescription: "OtterScreen")
        statusItem.menu = statusMenu.menu
        statusMenu.markLogin(LoginItem().isEnabled)

        statusMenu.onFraming = { [weak self] in self?.engine.setFillScreen($0) }
        statusMenu.onScene = { [weak self] in self?.engine.select($0) }
        statusMenu.onMode = { [weak self] in self?.engine.select($0) }
        statusMenu.onSchedule = { [weak self] schedule, hour in self?.engine.setHour(hour, for: schedule) }
        statusMenu.onToggleSun = { [weak self] in self?.engine.toggleSun() }
        statusMenu.onRetryPosition = { [weak self] in self?.engine.retryPosition() }
        statusMenu.onToggleLogin = { [weak self] in
            do { try LoginItem().toggle() } catch { NSAlert(error: error).runModal() }
            self?.statusMenu.markLogin(LoginItem().isEnabled)
        }
    }

    /// Recopie l'état du moteur dans le menu.
    private func reflect() {
        let status = engine.status
        statusMenu.markFraming(fill: engine.fillsScreen)
        statusMenu.mark(scene: engine.scene, mode: engine.mode)
        for schedule in Schedule.allCases { statusMenu.markSchedule(schedule, hour: engine.hour(for: schedule)) }
        statusMenu.markSun(enabled: status.followsSun, detail: status.sunDetail, hasPosition: status.hasPosition)
        if !status.title.isEmpty {
            statusMenu.setTitle(status.title)
            statusItem.button?.toolTip = status.title
        }
    }
}
