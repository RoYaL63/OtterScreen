/// Les valeurs brutes sont enregistrées dans les préférences : ne pas les renuméroter.
public enum DisplayMode: Int, CaseIterable {
    case adaptive = 0, stillAutomatic, stillDay, stillNight, animatedDay, animatedNight

    public var isAnimated: Bool { self == .adaptive || self == .animatedDay || self == .animatedNight }

    /// Mélange jour/nuit imposé par le mode, ou nil s'il suit l'heure.
    public var fixedMix: Float? {
        switch self {
        case .adaptive, .stillAutomatic: return nil
        case .stillDay, .animatedDay: return 0
        case .stillNight, .animatedNight: return 1
        }
    }
}

public enum Quality: Int {
    case eco = 12, full = 24
    public var framesPerSecond: Int { rawValue }
}

public enum ClipState: Equatable {
    /// Aucun lecteur : l'image fixe est affichée.
    case released
    /// Le lecteur éventuel est figé sur l'image en cours et reprendra au même endroit.
    case paused
    case playing(Quality)
}

public struct PlaybackConditions {
    public var mode: DisplayMode
    public var onBattery: Bool
    public var lowPower: Bool
    public var asleep: Bool
    /// Au moins un écran laisse voir le fond.
    public var anyScreenVisible: Bool

    public init(mode: DisplayMode, onBattery: Bool, lowPower: Bool, asleep: Bool, anyScreenVisible: Bool) {
        self.mode = mode
        self.onBattery = onBattery
        self.lowPower = lowPower
        self.asleep = asleep
        self.anyScreenVisible = anyScreenVisible
    }

    public var state: ClipState {
        if !mode.isAnimated { return .released }
        if lowPower || asleep || !anyScreenVisible { return .paused }
        return .playing(onBattery ? .eco : .full)
    }
}
