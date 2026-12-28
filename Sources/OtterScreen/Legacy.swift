import Foundation
import OtterScreenCore

/// Reprise unique des réglages d'Otterwise Live, l'ancien nom de l'app.
enum Legacy {
    static let identifier = "local.otterwise.live"
    private static let doneKey = "ImportedOtterwiseLive"

    static func importOnce(into prefs: UserDefaults = .standard) {
        guard !prefs.bool(forKey: doneKey) else { return }
        let old = prefs.persistentDomain(forName: identifier) ?? [:]
        let current = prefs.persistentDomain(forName: LoginItem.label) ?? [:]
        for (key, value) in settingsToImport(from: old, current: current) { prefs.set(value, forKey: key) }
        do {
            try LoginItem().replaceLegacy()
            prefs.set(true, forKey: doneKey)
        } catch {
            NSLog("OtterScreen : ouverture à la connexion non reprise : %@", "\(error)") // nouvel essai au prochain lancement
        }
    }
}
