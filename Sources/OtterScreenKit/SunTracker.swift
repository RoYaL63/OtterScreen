import CoreLocation
import OtterScreenCore

/// Suit le soleil à partir d'une position approximative, gardée uniquement en mémoire.
final class SunTracker: NSObject, CLLocationManagerDelegate {
    private(set) var solar: SolarDay?
    private(set) var status = "Position en attente"
    var onChange: () -> Void = {}

    private let manager = CLLocationManager()
    private var schedule = LocationSchedule()
    private var position: (latitude: Double, longitude: Double)?
    private var timeZone = ""

    func start() {
        manager.desiredAccuracy = kCLLocationAccuracyThreeKilometers
        manager.delegate = self
    }

    func requestNow() { schedule.requestNow() }

    func disable() {
        manager.stopUpdatingLocation()
        forget()
    }

    /// `mayAsk` vaut faux quand la position ne servirait à rien (veille, mode fixe).
    func refresh(now: Date, mayAsk: Bool) {
        let currentZone = TimeZone.autoupdatingCurrent.identifier
        if timeZone != currentZone {
            timeZone = currentZone
            solar = nil
            schedule.requestNow()
        }
        if mayAsk && schedule.isDue(now) { ask(now) }
        if let position, solar?.contains(now) != true {
            solar = SolarDay(now, latitude: position.latitude, longitude: position.longitude)
        }
    }

    private func ask(_ now: Date) {
        schedule.didAsk(now)
        switch manager.authorizationStatus {
        case .notDetermined:
            status = "Autorisation en attente"
            manager.requestWhenInUseAuthorization()
        case .denied, .restricted:
            status = "Localisation désactivée"
            forget()
        default:
            status = "Recherche de la position"
            manager.requestLocation()
        }
    }

    private func forget() {
        position = nil
        solar = nil
    }

    func locationManagerDidChangeAuthorization(_ manager: CLLocationManager) {
        if [.denied, .restricted].contains(manager.authorizationStatus) { forget() }
        schedule.requestNow()
        onChange()
    }

    func locationManager(_ manager: CLLocationManager, didUpdateLocations locations: [CLLocation]) {
        guard let point = locations.last, (0..<50000).contains(point.horizontalAccuracy),
              abs(point.timestamp.timeIntervalSinceNow) < 3600 else {
            schedule.didGetImprecise(Date())
            status = "Position imprécise"
            return
        }
        // Arrondi à 0,05° (environ 5 km) : largement suffisant pour le soleil.
        position = ((point.coordinate.latitude * 20).rounded() / 20, (point.coordinate.longitude * 20).rounded() / 20)
        solar = nil
        schedule.didSucceed(Date())
        onChange()
    }

    func locationManager(_ manager: CLLocationManager, didFailWithError error: Error) {
        status = "Position indisponible"
        schedule.didFail(Date())
        if manager.authorizationStatus == .denied {
            forget()
            status = "Localisation refusée"
        }
    }
}
