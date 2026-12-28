import Foundation

/// Deux apps peuvent embarquer le moteur (OtterScreen et OtterIsland) : une
/// seule doit afficher le fond, sinon deux vidéos tournent l'une sur l'autre.
/// Règle : la dernière à démarrer son moteur l'emporte, l'autre cède.
///
/// Rend vrai si le moteur démarré à `myStart` doit céder à celui démarré à
/// `otherStart`. À démarrage simultané, le plus grand numéro de processus
/// l'emporte : il faut que les deux tranchent dans le même sens.
public func engineYields(myStart: Double, myPID: Int32, otherStart: Double, otherPID: Int32) -> Bool {
    if otherStart != myStart { return otherStart > myStart }
    return otherPID > myPID
}
