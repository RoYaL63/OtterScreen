import Cocoa
import OtterwiseCore

extension DisplayMode {
    static let menuOrder: [DisplayMode] = [.adaptive, .animatedDay, .animatedNight, .stillAutomatic, .stillDay, .stillNight]

    var title: String {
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

enum Schedule: String, CaseIterable {
    case dawn = "Dawn", dusk = "Dusk" // clés des préférences

    var title: String { self == .dawn ? "Aube" : "Crépuscule" }
    /// En demi-heures.
    var choices: ClosedRange<Int> { self == .dawn ? 8...22 : 30...46 }

    static func range(_ halfHours: Int) -> String {
        String(format: "%02d h %02d – %02d h %02d", halfHours / 2, halfHours % 2 * 30, halfHours / 2 + 1, halfHours % 2 * 30)
    }
}

/// Construit le menu et reflète l'état ; les décisions restent dans `AppDelegate`.
final class StatusMenu: NSObject {
    let menu = NSMenu()
    private let scenes: [SceneInfo]
    private(set) var sceneItems: [NSMenuItem] = []
    private(set) var modeItems: [NSMenuItem] = []

    var onScene: (SceneInfo) -> Void = { _ in }
    var onMode: (DisplayMode) -> Void = { _ in }
    var onSchedule: (Schedule, Double) -> Void = { _, _ in }
    var onToggleSun: () -> Void = {}
    var onRetryPosition: () -> Void = {}
    var onToggleLogin: () -> Void = {}

    private let header = NSMenuItem(title: "Otterwise Live", action: nil, keyEquivalent: "")
    private let sunItem = NSMenuItem(title: "Suivre le soleil", action: #selector(toggleSun), keyEquivalent: "")
    private let sunDetail = NSMenuItem()
    private let retryItem = NSMenuItem(title: "Actualiser la position", action: #selector(retryPosition), keyEquivalent: "")
    private let loginItem = NSMenuItem(title: "Ouvrir à la connexion", action: #selector(toggleLogin), keyEquivalent: "")
    private var scheduleItems: [Schedule: NSMenuItem] = [:]

    init(scenes: [SceneInfo]) {
        self.scenes = scenes
        super.init()
        menu.addItem(header)
        menu.addItem(.separator())
        menu.addItem(withTitle: "Fond d’écran", action: nil, keyEquivalent: "")
        for (index, scene) in scenes.enumerated() {
            let item = menu.addItem(withTitle: scene.title, action: #selector(chooseScene(_:)), keyEquivalent: "")
            item.target = self
            item.tag = index
            if let url = SceneFiles.url(scene, "thumb.png"), let image = NSImage(contentsOf: url) {
                image.size = NSSize(width: 76, height: 26)
                item.image = image
                // Depuis macOS 27, AppKit masque les images de menu sauf demande explicite.
                if #available(macOS 27.0, *) { item.preferredImageVisibility = .visible }
            }
            sceneItems.append(item)
        }
        menu.addItem(.separator())
        menu.addItem(withTitle: "Affichage", action: nil, keyEquivalent: "")
        for mode in DisplayMode.menuOrder {
            let item = menu.addItem(withTitle: mode.title, action: #selector(chooseMode(_:)), keyEquivalent: "")
            item.target = self
            item.tag = mode.rawValue
            modeItems.append(item)
        }
        menu.addItem(.separator())
        menu.addItem(withTitle: "Cycle jour et nuit", action: nil, keyEquivalent: "").submenu = makeScheduleMenu()
        loginItem.target = self
        menu.addItem(loginItem)
        menu.addItem(.separator())
        menu.addItem(withTitle: "Quitter et retrouver le fond d’origine", action: #selector(quit), keyEquivalent: "q").target = self
    }

    private func makeScheduleMenu() -> NSMenu {
        let submenu = NSMenu()
        for item in [sunItem, sunDetail, retryItem] {
            item.target = self
            submenu.addItem(item)
        }
        for schedule in Schedule.allCases {
            let choices = NSMenu()
            for halfHours in schedule.choices {
                let item = choices.addItem(withTitle: Schedule.range(halfHours), action: #selector(chooseSchedule(_:)), keyEquivalent: "")
                item.target = self
                item.tag = halfHours
                item.representedObject = schedule.rawValue
            }
            let item = submenu.addItem(withTitle: schedule.title, action: nil, keyEquivalent: "")
            item.submenu = choices
            scheduleItems[schedule] = item
        }
        return submenu
    }

    func setTitle(_ title: String) { header.title = title }

    func mark(scene: SceneInfo, mode: DisplayMode) {
        for item in sceneItems { item.state = scenes[item.tag] == scene ? .on : .off }
        for item in modeItems { item.state = item.tag == mode.rawValue ? .on : .off }
    }

    func markLogin(_ enabled: Bool) { loginItem.state = enabled ? .on : .off }

    func markSun(enabled: Bool, detail: String, hasPosition: Bool) {
        sunItem.state = enabled ? .on : .off
        retryItem.isHidden = !enabled
        if sunDetail.title != detail { sunDetail.title = detail }
        for item in scheduleItems.values { item.isHidden = hasPosition }
    }

    func markSchedule(_ schedule: Schedule, hour: Double) {
        guard let item = scheduleItems[schedule] else { return }
        let halfHours = Int(hour * 2)
        item.title = "\(schedule.title) · \(Schedule.range(halfHours))"
        for choice in item.submenu?.items ?? [] { choice.state = choice.tag == halfHours ? .on : .off }
    }

    @objc private func chooseScene(_ sender: NSMenuItem) { onScene(scenes[sender.tag]) }
    @objc private func chooseMode(_ sender: NSMenuItem) { DisplayMode(rawValue: sender.tag).map(onMode) }
    @objc private func chooseSchedule(_ sender: NSMenuItem) {
        guard let key = sender.representedObject as? String, let schedule = Schedule(rawValue: key) else { return }
        onSchedule(schedule, Double(sender.tag) / 2)
    }
    @objc private func toggleSun() { onToggleSun() }
    @objc private func retryPosition() { onRetryPosition() }
    @objc private func toggleLogin() { onToggleLogin() }
    @objc private func quit() { NSApp.terminate(nil) }
}
