import CoreGraphics
import Foundation
import Testing
@testable import OtterScreenCore

private let paris: Calendar = {
    var c = Calendar(identifier: .gregorian)
    c.timeZone = TimeZone(identifier: "Europe/Paris")!
    return c
}()

private func noon(_ month: Int, _ day: Int) -> Date {
    paris.date(from: DateComponents(year: 2026, month: month, day: day, hour: 12))!
}

// Changements d'heure et solstices.
@Test(arguments: [(3, 29, 23.0), (6, 21, 24.0), (10, 25, 25.0), (12, 21, 24.0)])
func solarDayInParis(month: Int, day: Int, hours: Double) {
    let date = noon(month, day)
    let solar = SolarDay(date, latitude: 48.8566, longitude: 2.3522, calendar: paris)
    #expect(solar.end.timeIntervalSince(solar.start) / 3600 == hours)
    #expect(solar.events.map(\.isSunrise) == [true, false])
    #expect(solar.mix(at: date) == 0)
    #expect(solar.mix(at: solar.start) == 1)
    for event in solar.events {
        #expect(solar.mix(at: event.date) == 0.5)
        #expect(solar.mix(at: event.date.addingTimeInterval(-1800)) == (event.isSunrise ? 1 : 0))
        #expect(solar.mix(at: event.date.addingTimeInterval(1800)) == (event.isSunrise ? 0 : 1))
    }
}

@Test func polarDayAndNight() {
    #expect(SolarDay(noon(6, 21), latitude: 80, longitude: 10, calendar: paris).summary == "Jour polaire")
    #expect(SolarDay(noon(12, 21), latitude: 80, longitude: 10, calendar: paris).summary == "Nuit polaire")
}

@Test func fixedSchedule() {
    func mix(_ hour: Int, _ minute: Int = 0) -> Float {
        let date = paris.date(from: DateComponents(year: 2026, month: 5, day: 4, hour: hour, minute: minute))!
        return fixedScheduleMix(at: date, dawn: 7, dusk: 19, calendar: paris)
    }
    #expect(mix(3) == 1)
    #expect(mix(7, 30) == 0.5)
    #expect(mix(12) == 0)
    #expect(mix(19, 30) == 0.5)
    #expect(mix(23) == 1)
}

@Test func playbackStates() {
    func state(_ mode: DisplayMode, battery: Bool = false, low: Bool = false, asleep: Bool = false, visible: Bool = true) -> ClipState {
        PlaybackConditions(mode: mode, onBattery: battery, lowPower: low, asleep: asleep, anyScreenVisible: visible).state
    }
    for mode in [DisplayMode.adaptive, .animatedDay, .animatedNight] {
        #expect(state(mode) == .playing(.full))
        #expect(state(mode, battery: true) == .playing(.eco))
        #expect(state(mode, low: true) == .paused)
        #expect(state(mode, asleep: true) == .paused)
        #expect(state(mode, visible: false) == .paused)
    }
    for mode in [DisplayMode.stillAutomatic, .stillDay, .stillNight] {
        #expect(state(mode) == .released)
    }
}

/// Ces numéros sont déjà enregistrés chez l'utilisateur.
@Test func displayModeRawValuesAreStable() {
    #expect(DisplayMode.allCases.map(\.rawValue) == [0, 1, 2, 3, 4, 5])
    #expect(DisplayMode(rawValue: 4) == .animatedDay)
    #expect(DisplayMode.allCases.map(\.fixedMix) == [nil, nil, 0, 1, 0, 1])
}

@Test func recentPositionIsKept() {
    let now = noon(5, 4)
    var schedule = LocationSchedule()
    #expect(schedule.isDue(now))
    schedule.didAsk(now)
    #expect(!schedule.isDue(now.addingTimeInterval(60)))
    schedule.didSucceed(now)
    #expect(!schedule.isDue(now.addingTimeInterval(5 * 3600)))
    #expect(schedule.isDue(now.addingTimeInterval(6 * 3600)))
    schedule.requestNow()
    #expect(schedule.isDue(now))
}

@Test func coverage() {
    let screen = CGRect(x: 0, y: 0, width: 1000, height: 800)
    #expect(!isCovered(screen, by: []))
    #expect(isCovered(screen, by: [screen.insetBy(dx: -5, dy: -5)]))
    #expect(!isCovered(screen, by: [CGRect(x: 0, y: 0, width: 500, height: 800)]))
    #expect(isCovered(screen, by: [CGRect(x: 0, y: 0, width: 500, height: 800), CGRect(x: 500, y: 0, width: 500, height: 800)]))
    // Deux fenêtres superposées ne comptent pas double.
    #expect(!isCovered(screen, by: Array(repeating: CGRect(x: 0, y: 0, width: 600, height: 800), count: 2)))
    #expect(isCovered(screen, by: [CGRect(x: 0, y: 0, width: 990, height: 800)]))
    #expect(isCovered(.zero, by: []))
}

@Test func sceneCatalog() throws {
    func catalog(_ ids: [String]) throws -> SceneCatalog {
        try SceneCatalog(json: JSONEncoder().encode(["scenes": ids.map { SceneInfo(id: $0, title: $0) }]))
    }
    let four = try catalog(["volcan", "river", "refuge", "library"])
    #expect(four.scene(savedID: "library", legacyIndex: 0).id == "library")
    // Reprise de l'ancien réglage numéroté, quel que soit l'ordre du menu.
    #expect(four.scene(savedID: nil, legacyIndex: 1).id == "refuge")
    // Décor supprimé ou réglage aberrant : premier de la liste.
    #expect(four.scene(savedID: "disparu", legacyIndex: 1).id == "volcan")
    #expect(four.scene(savedID: nil, legacyIndex: 99).id == "volcan")
    #expect(throws: SceneCatalog.Invalid.self) { try catalog([]) }
    #expect(throws: SceneCatalog.Invalid.self) { try catalog(["a", "a"]) }
}

@Test func legacySettings() {
    let old: [String: Any] = ["WallpaperIndex": 2, "WallpaperMode": 4, "Dawn": 6.5, "NSWindow Frame": "x"]
    let imported = settingsToImport(from: old, current: ["WallpaperMode": 1])
    #expect(Set(imported.keys) == ["WallpaperIndex", "Dawn"])
    #expect(imported["WallpaperIndex"] as? Int == 2)
    #expect(settingsToImport(from: [:], current: [:]).isEmpty)
}

// MARK: Décors publiés

private func publishedCatalog(_ scenes: String) -> Data {
    Data("{\"scenes\":[\(scenes)]}".utf8)
}

private func publishedScene(id: String = "river", archive: String = "river.zip", revision: String = "abc123") -> String {
    let sha = String(repeating: "a", count: 64)
    return "{\"id\":\"\(id)\",\"title\":\"Rivière\",\"revision\":\"\(revision)\",\"archive\":\"\(archive)\",\"sha256\":\"\(sha)\",\"bytes\":10,\"thumbnail\":\"\(id).png\"}"
}

@Test func publishedCatalogReadsScenes() throws {
    let catalog = try PublishedCatalog(json: publishedCatalog(publishedScene() + "," + publishedScene(id: "refuge", archive: "refuge.zip")))
    #expect(catalog.scenes.map(\.id) == ["river", "refuge"])
    #expect(catalog.scenes[0].info == SceneInfo(id: "river", title: "Rivière"))
}

// Le catalogue vient du réseau : ses noms deviennent des chemins.
@Test(arguments: ["../river.zip", "a/b.zip", ".hidden", "", "river zip"])
func publishedCatalogRefusesUnsafeNames(archive: String) {
    #expect(throws: SceneCatalog.Invalid.self) { try PublishedCatalog(json: publishedCatalog(publishedScene(archive: archive))) }
}

@Test func publishedCatalogRefusesDuplicatesAndEmpty() {
    #expect(throws: SceneCatalog.Invalid.self) { try PublishedCatalog(json: publishedCatalog(publishedScene() + "," + publishedScene())) }
    #expect(throws: SceneCatalog.Invalid.self) { try PublishedCatalog(json: publishedCatalog("")) }
    #expect(throws: SceneCatalog.Invalid.self) { try PublishedCatalog(json: publishedCatalog(publishedScene(revision: ""))) }
}

@Test func availabilityFollowsInstalledRevision() throws {
    let scene = try PublishedCatalog(json: publishedCatalog(publishedScene(revision: "v2"))).scenes[0]
    #expect(availability(of: scene, installedRevision: nil) == .notInstalled)
    #expect(availability(of: scene, installedRevision: "v2") == .upToDate)
    #expect(availability(of: scene, installedRevision: "v1") == .updateAvailable)
}

// MARK: Un seul moteur à la fois

@Test func latestEngineWins() {
    // Le moteur déjà en marche cède au nouveau, pas l'inverse.
    #expect(engineYields(myStart: 100, myPID: 10, otherStart: 200, otherPID: 20))
    #expect(!engineYields(myStart: 200, myPID: 20, otherStart: 100, otherPID: 10))
}

@Test func simultaneousEnginesAgree() {
    // Même instant : un seul des deux cède, quel que soit celui qui tranche.
    let first = engineYields(myStart: 100, myPID: 10, otherStart: 100, otherPID: 20)
    let second = engineYields(myStart: 100, myPID: 20, otherStart: 100, otherPID: 10)
    #expect(first && !second)
}
