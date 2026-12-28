import Foundation

public struct SceneInfo: Codable, Equatable, Sendable {
    /// Nom du dossier dans `Media/`, enregistré dans les préférences : ne pas le renommer.
    public let id: String
    public let title: String

    public init(id: String, title: String) {
        self.id = id
        self.title = title
    }
}

/// Liste des décors, lue dans `scenes.json`. L'ordre est celui du menu.
public struct SceneCatalog: Decodable {
    public let scenes: [SceneInfo]

    public struct Invalid: Error, Equatable {
        public let reason: String
        public init(reason: String) { self.reason = reason }
    }

    /// Avant `scenes.json`, les préférences enregistraient un numéro.
    static let legacyOrder = ["river", "refuge", "library", "rooftop"]

    public init(json: Data) throws {
        self = try JSONDecoder().decode(SceneCatalog.self, from: json)
        if scenes.isEmpty { throw Invalid(reason: "aucun décor") }
        if Set(scenes.map(\.id)).count != scenes.count { throw Invalid(reason: "identifiant en double") }
    }

    /// Décor enregistré, ou le premier s'il a disparu.
    public func scene(savedID: String?, legacyIndex: Int) -> SceneInfo {
        let legacyID = Self.legacyOrder.indices.contains(legacyIndex) ? Self.legacyOrder[legacyIndex] : nil
        let id = savedID ?? legacyID
        return scenes.first { $0.id == id } ?? scenes[0]
    }
}
