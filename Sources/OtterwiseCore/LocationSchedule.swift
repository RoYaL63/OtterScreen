import Foundation

/// Décide quand redemander la position. Le réveil du Mac n'entre pas en compte :
/// une position récente reste valable pour calculer le soleil.
public struct LocationSchedule {
    public static let afterSuccess: TimeInterval = 6 * 3600
    public static let afterFailure: TimeInterval = 15 * 60
    public static let afterImprecise: TimeInterval = 10 * 60

    private var next = Date.distantPast

    public init() {}

    public func isDue(_ now: Date) -> Bool { now >= next }
    public mutating func requestNow() { next = .distantPast }
    public mutating func didAsk(_ now: Date) { next = now.addingTimeInterval(Self.afterFailure) }
    public mutating func didFail(_ now: Date) { next = now.addingTimeInterval(Self.afterFailure) }
    public mutating func didGetImprecise(_ now: Date) { next = now.addingTimeInterval(Self.afterImprecise) }
    public mutating func didSucceed(_ now: Date) { next = now.addingTimeInterval(Self.afterSuccess) }
}
