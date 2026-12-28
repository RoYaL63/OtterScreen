import Foundation

/// Ouverture à la connexion, via un LaunchAgent.
struct LoginItem {
    static let label = "com.otterwise.otterscreen"

    private let directory: URL
    private var url: URL { directory.appendingPathComponent("\(Self.label).plist") }

    init(directory: URL = FileManager.default.homeDirectoryForCurrentUser.appendingPathComponent("Library/LaunchAgents")) {
        self.directory = directory
    }

    var isEnabled: Bool { FileManager.default.fileExists(atPath: url.path) }

    func toggle() throws {
        if isEnabled {
            try FileManager.default.removeItem(at: url)
        } else {
            try enable()
        }
    }

    /// Remplace l'ouverture à la connexion de l'ancien nom de l'app par la nouvelle.
    func replaceLegacy() throws {
        let old = directory.appendingPathComponent("\(Legacy.identifier).plist")
        guard FileManager.default.fileExists(atPath: old.path) else { return }
        try enable()
        try FileManager.default.removeItem(at: old)
    }

    private func enable() throws {
        let config: [String: Any] = [
            "Label": Self.label,
            "ProgramArguments": ["/usr/bin/open", "-g", Bundle.main.bundlePath],
            "RunAtLoad": true,
            "LimitLoadToSessionType": "Aqua",
        ]
        try FileManager.default.createDirectory(at: directory, withIntermediateDirectories: true)
        try PropertyListSerialization.data(fromPropertyList: config, format: .xml, options: 0).write(to: url, options: .atomic)
    }
}
