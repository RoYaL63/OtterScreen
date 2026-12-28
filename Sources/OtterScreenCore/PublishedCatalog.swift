import Foundation

/// Un décor tel que le dépôt le publie : de quoi le lister, le télécharger et
/// savoir s'il a changé depuis son installation.
public struct PublishedScene: Codable, Equatable, Identifiable, Sendable {
    public let id: String
    public let title: String
    /// Empreinte des médias du décor : change dès qu'un fichier change.
    public let revision: String
    /// Archive du décor, à côté du catalogue.
    public let archive: String
    /// SHA-256 de l'archive, vérifié après téléchargement.
    public let sha256: String
    public let bytes: Int
    /// Miniature, à côté du catalogue.
    public let thumbnail: String

    public init(id: String, title: String, revision: String, archive: String, sha256: String, bytes: Int, thumbnail: String) {
        self.id = id
        self.title = title
        self.revision = revision
        self.archive = archive
        self.sha256 = sha256
        self.bytes = bytes
        self.thumbnail = thumbnail
    }

    public var info: SceneInfo { SceneInfo(id: id, title: title) }
}

/// Liste des décors publiés (`catalog.json`), dans l'ordre d'affichage.
public struct PublishedCatalog: Codable, Equatable, Sendable {
    public let scenes: [PublishedScene]

    public init(json: Data) throws {
        self = try JSONDecoder().decode(PublishedCatalog.self, from: json)
        if scenes.isEmpty { throw SceneCatalog.Invalid(reason: "aucun décor") }
        if Set(scenes.map(\.id)).count != scenes.count { throw SceneCatalog.Invalid(reason: "identifiant en double") }
        // Ces noms deviennent des chemins sur le disque et des adresses : le
        // catalogue vient du réseau, on n'y accepte rien d'autre qu'un nom simple.
        for scene in scenes {
            for name in [scene.id, scene.archive, scene.thumbnail] where !Self.isPlainName(name) {
                throw SceneCatalog.Invalid(reason: "nom refusé : \(name)")
            }
            if scene.revision.isEmpty || scene.sha256.count != 64 { throw SceneCatalog.Invalid(reason: "empreinte absente : \(scene.id)") }
        }
    }

    public static func isPlainName(_ name: String) -> Bool {
        let allowed = Set("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.")
        return !name.isEmpty && !name.hasPrefix(".") && name.allSatisfy(allowed.contains)
    }
}

public enum SceneAvailability: Equatable, Sendable {
    case notInstalled, upToDate, updateAvailable
}

/// État d'un décor publié sur ce Mac, d'après la révision installée.
public func availability(of scene: PublishedScene, installedRevision: String?) -> SceneAvailability {
    guard let installedRevision else { return .notInstalled }
    return installedRevision == scene.revision ? .upToDate : .updateAvailable
}
