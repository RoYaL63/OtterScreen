import Foundation

/// Ouverture à la connexion, via un LaunchAgent.
enum LoginItem {
    private static let url = FileManager.default.homeDirectoryForCurrentUser
        .appendingPathComponent("Library/LaunchAgents/local.otterwise.live.plist")

    static var isEnabled: Bool { FileManager.default.fileExists(atPath: url.path) }

    static func toggle() throws {
        if isEnabled {
            try FileManager.default.removeItem(at: url)
            return
        }
        let config: [String: Any] = [
            "Label": "local.otterwise.live",
            "ProgramArguments": ["/usr/bin/open", "-g", Bundle.main.bundlePath],
            "RunAtLoad": true,
            "LimitLoadToSessionType": "Aqua",
        ]
        try PropertyListSerialization.data(fromPropertyList: config, format: .xml, options: 0).write(to: url, options: .atomic)
    }
}
