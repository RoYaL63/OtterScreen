import Foundation
import OtterScreenCore
import OtterScreenKit

/// Les décors embarqués dans l'app : `scenes.json` et `Scenes/<id>/`.
enum SceneFiles {
    static let store = SceneStore.bundled

    static func catalog() throws -> SceneCatalog {
        guard let url = Bundle.main.url(forResource: "scenes", withExtension: "json") else {
            throw SceneCatalog.Invalid(reason: "scenes.json absent du bundle")
        }
        return try SceneCatalog(json: Data(contentsOf: url))
    }

    static func url(_ scene: SceneInfo, _ file: String) -> URL? { store.url(scene, file) }
}
