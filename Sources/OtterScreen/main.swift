import Cocoa

let app = NSApplication.shared
if let index = CommandLine.arguments.firstIndex(of: "--self-test") {
    exit(SelfTest.run(only: Array(CommandLine.arguments[(index + 1)...])))
}
// Le code de premier niveau tourne sur le fil principal, sans que Swift 5 le sache.
MainActor.assumeIsolated {
    do {
        let delegate = AppDelegate(catalog: try SceneFiles.catalog())
        app.delegate = delegate
        withExtendedLifetime(delegate) { app.run() } // NSApplication ne retient pas son délégué
    } catch {
        NSLog("OtterScreen : %@", "\(error)")
        exit(1)
    }
}
