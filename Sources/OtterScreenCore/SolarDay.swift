import Foundation

/// Lever et coucher du soleil pour une journée civile, calculés localement.
public struct SolarDay {
    public struct Event {
        public let date: Date
        public let isSunrise: Bool
    }

    public let start: Date
    public let end: Date
    public private(set) var events: [Event] = []
    private let initialMix: Double

    /// Marge autour de la journée : un fondu dure 30 min de part et d'autre d'un événement.
    private static let margin: TimeInterval = 1860
    private static let fadeDuration: TimeInterval = 3600

    public init(_ now: Date, latitude: Double, longitude: Double, calendar: Calendar = .autoupdatingCurrent) {
        start = calendar.startOfDay(for: now)
        end = calendar.date(byAdding: .day, value: 1, to: start)!

        var cursor = start.addingTimeInterval(-Self.margin)
        var isUp = Self.isDaylight(cursor, latitude, longitude)
        initialMix = isUp ? 0 : 1

        while cursor < end.addingTimeInterval(Self.margin) {
            let next = cursor.addingTimeInterval(60)
            if Self.isDaylight(next, latitude, longitude) != isUp {
                // Dichotomie : précision inférieure à la seconde.
                var low = cursor, high = next
                for _ in 0..<10 {
                    let middle = low.addingTimeInterval(high.timeIntervalSince(low) / 2)
                    if Self.isDaylight(middle, latitude, longitude) == isUp { low = middle } else { high = middle }
                }
                isUp.toggle()
                events.append(Event(date: high, isSunrise: isUp))
            }
            cursor = next
        }
    }

    public func contains(_ date: Date) -> Bool { date >= start && date < end }

    /// 0 = plein jour, 1 = pleine nuit, entre les deux = fondu.
    public func mix(at now: Date) -> Float {
        var night = initialMix
        for event in events {
            let step = smoothstep(0.5 + now.timeIntervalSince(event.date) / Self.fadeDuration)
            night += event.isSunrise ? -step : step
        }
        return Float(min(1, max(0, night)))
    }

    public var summary: String {
        let formatter = DateFormatter()
        formatter.timeZone = .autoupdatingCurrent
        formatter.dateFormat = "HH:mm"
        let parts = events.filter { contains($0.date) }.map {
            ($0.isSunrise ? "Lever " : "Coucher ") + formatter.string(from: $0.date.addingTimeInterval(30))
        }
        if parts.isEmpty { return mix(at: start.addingTimeInterval(43200)) < 0.5 ? "Jour polaire" : "Nuit polaire" }
        return parts.joined(separator: " · ")
    }

    private static func isDaylight(_ date: Date, _ latitude: Double, _ longitude: Double) -> Bool {
        let rad = Double.pi / 180
        let days = date.timeIntervalSince1970 / 86400 - 10957.5 // depuis J2000
        let anomaly = (357.529 + 0.98560028 * days) * rad
        let eclipticLongitude = (280.459 + 0.98564736 * days + 1.915 * sin(anomaly) + 0.020 * sin(2 * anomaly)) * rad
        let obliquity = (23.439 - 0.00000036 * days) * rad
        let rightAscension = atan2(cos(obliquity) * sin(eclipticLongitude), cos(eclipticLongitude))
        let declination = asin(sin(obliquity) * sin(eclipticLongitude))
        let hourAngle = (280.46061837 + 360.98564736629 * days + longitude) * rad - rightAscension
        let sinAltitude = sin(latitude * rad) * sin(declination)
            + cos(latitude * rad) * cos(declination) * cos(hourAngle)
        return sinAltitude >= sin(-0.833 * rad) // réfraction et rayon du disque
    }
}

func smoothstep(_ value: Double) -> Double {
    let v = min(1, max(0, value))
    return v * v * (3 - 2 * v)
}

/// Fondu à heures fixes, utilisé tant que la position est inconnue.
public func fixedScheduleMix(at date: Date, dawn: Double, dusk: Double, calendar: Calendar = .autoupdatingCurrent) -> Float {
    let c = calendar.dateComponents([.hour, .minute, .second], from: date)
    let hour = Double(c.hour!) + Double(c.minute!) / 60 + Double(c.second!) / 3600
    return Float(1 - smoothstep(hour - dawn) + smoothstep(hour - dusk))
}
