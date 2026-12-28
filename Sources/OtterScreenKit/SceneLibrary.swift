import CryptoKit
import Foundation
import OtterScreenCore

/// Les décors que le dépôt publie, et ceux qui sont installés sur ce Mac.
///
/// Le catalogue (`catalog.json`) et les archives sont des fichiers joints à la
/// version `decors` du dépôt. Chaque décor installé garde sa révision : c'est
/// ce qui permet de signaler qu'une mise à jour l'attend.
///
///     Application Support/OtterScreen/
///       catalog.json              dernier catalogue lu
///       Thumbnails/<id>-<rév>.png
///       Scenes/<id>/day.mp4 …     plus `.revision`
public final class SceneLibrary: Sendable {
    public static let defaultCatalogURL = URL(string: "https://github.com/RoYaL63/OtterScreen/releases/download/decors/catalog.json")!

    /// Les fichiers qui font un décor complet.
    public static let sceneFiles = ["day.mp4", "night.mp4", "day-eco.mp4", "night-eco.mp4", "day.png", "night.png", "thumb.png"]

    public struct Failure: Error, Equatable, LocalizedError {
        public let message: String
        public var errorDescription: String? { message }
    }

    /// Dossier des décors installés.
    public let directory: URL
    public let catalogURL: URL
    private var root: URL { directory.deletingLastPathComponent() }

    /// - Parameter catalogURL: par défaut celui du dépôt ; la variable
    ///   d'environnement `OTTERSCREEN_CATALOG_URL` le remplace, pour essayer
    ///   des décors avant de les publier.
    public init(directory: URL = SceneStore.sharedDirectory, catalogURL: URL? = nil) {
        self.directory = directory
        let override = ProcessInfo.processInfo.environment["OTTERSCREEN_CATALOG_URL"].flatMap(URL.init(string:))
        self.catalogURL = catalogURL ?? override ?? Self.defaultCatalogURL
    }

    public var store: SceneStore { SceneStore(directories: [directory]) }

    // MARK: Catalogue

    /// Le dernier catalogue lu, sans réseau.
    public func cachedCatalog() -> PublishedCatalog? {
        guard let data = try? Data(contentsOf: root.appendingPathComponent("catalog.json")) else { return nil }
        return try? PublishedCatalog(json: data)
    }

    /// Relit le catalogue en ligne et le garde pour la prochaine fois.
    public func refresh() async throws -> PublishedCatalog {
        var request = URLRequest(url: catalogURL)
        request.cachePolicy = .reloadIgnoringLocalCacheData
        let (data, response) = try await URLSession.shared.data(for: request)
        try Self.check(response)
        let catalog = try PublishedCatalog(json: data)
        try FileManager.default.createDirectory(at: root, withIntermediateDirectories: true)
        try data.write(to: root.appendingPathComponent("catalog.json"), options: .atomic)
        return catalog
    }

    // MARK: Décors installés

    public func installedRevision(of id: String) -> String? {
        let folder = directory.appendingPathComponent(id)
        guard let revision = try? String(contentsOf: folder.appendingPathComponent(".revision"), encoding: .utf8) else { return nil }
        // Un dossier incomplet (copie interrompue) ne compte pas comme installé.
        let complete = Self.sceneFiles.allSatisfy { FileManager.default.fileExists(atPath: folder.appendingPathComponent($0).path) }
        return complete ? revision.trimmingCharacters(in: .whitespacesAndNewlines) : nil
    }

    public func availability(of scene: PublishedScene) -> SceneAvailability {
        OtterScreenCore.availability(of: scene, installedRevision: installedRevision(of: scene.id))
    }

    /// Les décors installés, dans l'ordre du catalogue.
    public func installedScenes(in catalog: PublishedCatalog) -> [SceneInfo] {
        catalog.scenes.filter { installedRevision(of: $0.id) != nil }.map(\.info)
    }

    public func remove(_ id: String) throws {
        guard PublishedCatalog.isPlainName(id) else { throw Failure(message: "Nom de décor refusé.") }
        let folder = directory.appendingPathComponent(id)
        if FileManager.default.fileExists(atPath: folder.path) { try FileManager.default.removeItem(at: folder) }
    }

    // MARK: Téléchargements

    /// La miniature d'un décor, téléchargée une fois par révision.
    public func thumbnail(for scene: PublishedScene) async -> URL? {
        let installed = directory.appendingPathComponent("\(scene.id)/thumb.png")
        if availability(of: scene) == .upToDate, FileManager.default.fileExists(atPath: installed.path) { return installed }
        let folder = root.appendingPathComponent("Thumbnails")
        let cached = folder.appendingPathComponent("\(scene.id)-\(scene.revision.prefix(16)).png")
        if FileManager.default.fileExists(atPath: cached.path) { return cached }
        do {
            let (data, response) = try await URLSession.shared.data(from: sibling(scene.thumbnail))
            try Self.check(response)
            try FileManager.default.createDirectory(at: folder, withIntermediateDirectories: true)
            try data.write(to: cached, options: .atomic)
            return cached
        } catch {
            return nil
        }
    }

    /// Télécharge, vérifie et installe un décor, à la place de l'ancienne
    /// version s'il y en a une. `progress` va de 0 à 1, sur n'importe quel fil.
    public func install(_ scene: PublishedScene, progress: @escaping @Sendable (Double) -> Void = { _ in }) async throws {
        let fileManager = FileManager.default
        let work = fileManager.temporaryDirectory.appendingPathComponent("OtterScreen-\(UUID().uuidString)")
        try fileManager.createDirectory(at: work, withIntermediateDirectories: true)
        defer { try? fileManager.removeItem(at: work) }

        let archive = work.appendingPathComponent("decor.zip")
        try await Self.download(sibling(scene.archive), to: archive, progress: progress)
        guard try Self.sha256(of: archive) == scene.sha256.lowercased() else {
            throw Failure(message: "Le téléchargement de « \(scene.title) » est abîmé. Réessaie.")
        }

        let unpacked = work.appendingPathComponent("unpacked")
        try Self.unzip(archive, to: unpacked)
        // On ne prend dans l'archive que les fichiers attendus, par leur nom.
        let staged = work.appendingPathComponent(scene.id)
        try fileManager.createDirectory(at: staged, withIntermediateDirectories: true)
        for file in Self.sceneFiles {
            let source = unpacked.appendingPathComponent(file)
            guard fileManager.fileExists(atPath: source.path) else {
                throw Failure(message: "Le décor « \(scene.title) » est incomplet : \(file) manque.")
            }
            try fileManager.moveItem(at: source, to: staged.appendingPathComponent(file))
        }
        try scene.revision.write(to: staged.appendingPathComponent(".revision"), atomically: true, encoding: .utf8)

        try fileManager.createDirectory(at: directory, withIntermediateDirectories: true)
        let destination = directory.appendingPathComponent(scene.id)
        if fileManager.fileExists(atPath: destination.path) {
            _ = try fileManager.replaceItemAt(destination, withItemAt: staged)
        } else {
            try fileManager.moveItem(at: staged, to: destination)
        }
    }

    // MARK: Outils

    /// Les archives et miniatures sont publiées à côté du catalogue.
    private func sibling(_ name: String) -> URL {
        catalogURL.deletingLastPathComponent().appendingPathComponent(name)
    }

    private static func check(_ response: URLResponse) throws {
        if let http = response as? HTTPURLResponse, !(200..<300).contains(http.statusCode) {
            throw Failure(message: "Le serveur a répondu \(http.statusCode).")
        }
    }

    private static func download(_ url: URL, to destination: URL, progress: @escaping @Sendable (Double) -> Void) async throws {
        try await withCheckedThrowingContinuation { (continuation: CheckedContinuation<Void, Error>) in
            let task = URLSession.shared.downloadTask(with: url) { file, response, error in
                do {
                    if let error { throw error }
                    guard let file, let response else { throw Failure(message: "Téléchargement interrompu.") }
                    try check(response)
                    // Le fichier temporaire disparaît au retour : on le déplace tout de suite.
                    try FileManager.default.moveItem(at: file, to: destination)
                    continuation.resume()
                } catch {
                    continuation.resume(throwing: error)
                }
            }
            let observation = task.progress.observe(\.fractionCompleted) { value, _ in progress(value.fractionCompleted) }
            // L'observation doit vivre aussi longtemps que la tâche.
            objc_setAssociatedObject(task, "OtterScreen.progress", observation, .OBJC_ASSOCIATION_RETAIN)
            task.resume()
        }
    }

    static func sha256(of file: URL) throws -> String {
        let handle = try FileHandle(forReadingFrom: file)
        defer { try? handle.close() }
        var hasher = SHA256()
        while let chunk = try handle.read(upToCount: 1 << 20), !chunk.isEmpty { hasher.update(data: chunk) }
        return hasher.finalize().map { String(format: "%02x", $0) }.joined()
    }

    private static func unzip(_ archive: URL, to folder: URL) throws {
        let process = Process()
        process.executableURL = URL(fileURLWithPath: "/usr/bin/ditto")
        process.arguments = ["-x", "-k", archive.path, folder.path]
        process.standardOutput = FileHandle.nullDevice
        process.standardError = FileHandle.nullDevice
        try process.run()
        process.waitUntilExit()
        guard process.terminationStatus == 0 else { throw Failure(message: "L'archive du décor est illisible.") }
    }
}
