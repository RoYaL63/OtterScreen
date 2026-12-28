import Cocoa

let app = NSApplication.shared
if let index = CommandLine.arguments.firstIndex(of: "--self-test") {
    exit(SelfTest.run(only: Array(CommandLine.arguments[(index + 1)...])))
}
do {
    let delegate = AppDelegate(catalog: try SceneFiles.catalog())
    app.delegate = delegate
    withExtendedLifetime(delegate) { app.run() } // NSApplication ne retient pas son délégué
} catch {
    NSLog("Otterwise Live : %@", "\(error)")
    exit(1)
}
