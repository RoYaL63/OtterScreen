import AppKit
import OtterScreenCore

/// L'app dont le moteur affiche le fond en ce moment.
public struct EngineHost: Equatable, Sendable {
    public let pid: Int32
    /// Nom à montrer : « OtterScreen », « OtterIsland ».
    public let name: String
    let started: Double

    /// Annonce envoyée à toutes les apps quand un moteur démarre.
    public static let changed = Notification.Name("com.otterwise.otterscreen.engine-changed")

    /// Trace du moteur en marche, pour qui se lance après lui.
    private static var file: URL {
        SceneStore.sharedDirectory.deletingLastPathComponent().appendingPathComponent("engine.plist")
    }

    static var mine: EngineHost {
        let name = Bundle.main.object(forInfoDictionaryKey: "CFBundleName") as? String ?? ProcessInfo.processInfo.processName
        return EngineHost(pid: ProcessInfo.processInfo.processIdentifier, name: name, started: Date().timeIntervalSince1970)
    }

    private var payload: [String: Any] { ["pid": Int(pid), "name": name, "started": started] }

    init(pid: Int32, name: String, started: Double) {
        self.pid = pid
        self.name = name
        self.started = started
    }

    init?(_ payload: [AnyHashable: Any]?) {
        guard let pid = payload?["pid"] as? Int, let name = payload?["name"] as? String, let started = payload?["started"] as? Double else { return nil }
        self.init(pid: Int32(pid), name: name, started: started)
    }

    /// Une autre app affiche-t-elle déjà le fond ? Une trace laissée par une
    /// app fermée, ou tuée sans prévenir, ne compte pas.
    public static func other() -> EngineHost? {
        guard let data = try? Data(contentsOf: file),
              let payload = try? PropertyListSerialization.propertyList(from: data, format: nil) as? [String: Any],
              let host = EngineHost(payload), host.pid != ProcessInfo.processInfo.processIdentifier,
              let app = NSRunningApplication(processIdentifier: host.pid), !app.isTerminated else { return nil }
        return host
    }

    func announce() {
        try? FileManager.default.createDirectory(at: Self.file.deletingLastPathComponent(), withIntermediateDirectories: true)
        try? PropertyListSerialization.data(fromPropertyList: payload, format: .xml, options: 0).write(to: Self.file, options: .atomic)
        DistributedNotificationCenter.default().postNotificationName(Self.changed, object: nil, userInfo: payload, deliverImmediately: true)
    }

    /// Efface la trace si c'est encore la nôtre, et prévient qu'il n'y a plus de fond.
    func withdraw() {
        if let data = try? Data(contentsOf: Self.file),
           let payload = try? PropertyListSerialization.propertyList(from: data, format: nil) as? [String: Any],
           EngineHost(payload)?.pid == pid {
            try? FileManager.default.removeItem(at: Self.file)
        }
        DistributedNotificationCenter.default().postNotificationName(Self.changed, object: nil, userInfo: nil, deliverImmediately: true)
    }

    func yields(to other: EngineHost) -> Bool {
        other.pid != pid && engineYields(myStart: started, myPID: pid, otherStart: other.started, otherPID: other.pid)
    }
}
