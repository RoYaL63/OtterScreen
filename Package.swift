// swift-tools-version: 6.0
import PackageDescription

let package = Package(
    name: "OtterScreen",
    platforms: [.macOS(.v14)],
    products: [
        // Le moteur, pour une app qui veut afficher les décors elle-même (OtterIsland).
        .library(name: "OtterScreenKit", targets: ["OtterScreenKit", "OtterScreenCore"]),
    ],
    targets: [
        // Logique pure, sans interface : c'est ce que couvrent les tests.
        .target(name: "OtterScreenCore"),
        // Le moteur : lecture, fenêtres, soleil, décors téléchargés. Aucun menu.
        .target(name: "OtterScreenKit", dependencies: ["OtterScreenCore"],
                resources: [.copy("Panoramas")]),
        // L'app autonome : une icône de barre des menus posée sur le moteur.
        .executableTarget(name: "OtterScreen", dependencies: ["OtterScreenKit"]),
        .testTarget(name: "OtterScreenCoreTests", dependencies: ["OtterScreenCore"]),
    ],
    swiftLanguageModes: [.v5]
)
