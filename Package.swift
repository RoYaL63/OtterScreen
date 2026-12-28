// swift-tools-version: 6.0
import PackageDescription

let package = Package(
    name: "OtterwiseLive",
    platforms: [.macOS(.v14)],
    targets: [
        // Logique pure, sans interface : c'est ce que couvrent les tests.
        .target(name: "OtterwiseCore"),
        .executableTarget(name: "OtterwiseLive", dependencies: ["OtterwiseCore"]),
        .testTarget(name: "OtterwiseCoreTests", dependencies: ["OtterwiseCore"]),
    ],
    swiftLanguageModes: [.v5]
)
