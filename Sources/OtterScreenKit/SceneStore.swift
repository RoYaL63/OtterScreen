import Foundation
import OtterScreenCore

/// Où trouver les médias des décors : un ou plusieurs dossiers contenant
/// chacun `<id>/day.mp4`, `<id>/night.png`…
public struct SceneStore: Sendable {
    public let directories: [URL]

    public init(directories: [URL]) {
        self.directories = directories
    }

    /// Les décors embarqués dans l'app : `Resources/Scenes/`.
    public static var bundled: SceneStore {
        SceneStore(directories: [Bundle.main.resourceURL?.appendingPathComponent("Scenes")].compactMap { $0 })
    }

    /// Les décors téléchargés, communs à toutes les apps qui utilisent le moteur.
    public static var sharedDirectory: URL {
        let support = FileManager.default.urls(for: .applicationSupportDirectory, in: .userDomainMask).first
            ?? FileManager.default.homeDirectoryForCurrentUser.appendingPathComponent("Library/Application Support")
        return support.appendingPathComponent("OtterScreen/Scenes")
    }

    public func url(_ scene: SceneInfo, _ file: String) -> URL? {
        for directory in directories {
            let url = directory.appendingPathComponent("\(scene.id)/\(file)")
            if FileManager.default.fileExists(atPath: url.path) { return url }
        }
        NSLog("OtterScreen : média manquant %@/%@", scene.id, file)
        return nil
    }
}
