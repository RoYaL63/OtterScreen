// swift-tools-version: 6.0
import PackageDescription

let package = Package(
    name: "OtterScreen",
    platforms: [.macOS(.v14)],
    targets: [
        // Logique pure, sans interface : c'est ce que couvrent les tests.
        .target(name: "OtterScreenCore"),
        .executableTarget(name: "OtterScreen", dependencies: ["OtterScreenCore"]),
        .testTarget(name: "OtterScreenCoreTests", dependencies: ["OtterScreenCore"]),
    ],
    swiftLanguageModes: [.v5]
)
