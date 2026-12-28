import CoreGraphics

/// Vrai si les fenêtres masquent `area` à plus de 98,5 %.
/// Les rectangles doivent partager le même repère.
public func isCovered(_ area: CGRect, by windows: [CGRect]) -> Bool {
    guard area.width > 0, area.height > 0 else { return true }
    var remaining = [area]
    for window in windows {
        remaining = remaining.flatMap { subtract(window, from: $0) }
        if remaining.isEmpty { return true }
    }
    let visible = remaining.reduce(0) { $0 + $1.width * $1.height }
    return visible < 0.015 * area.width * area.height
}

private func subtract(_ hole: CGRect, from piece: CGRect) -> [CGRect] {
    let i = piece.intersection(hole)
    if i.isNull || i.isEmpty { return [piece] }
    return [
        CGRect(x: piece.minX, y: piece.minY, width: i.minX - piece.minX, height: piece.height),
        CGRect(x: i.maxX, y: piece.minY, width: piece.maxX - i.maxX, height: piece.height),
        CGRect(x: i.minX, y: piece.minY, width: i.width, height: i.minY - piece.minY),
        CGRect(x: i.minX, y: i.maxY, width: i.width, height: piece.maxY - i.maxY),
    ].filter { $0.width > 0 && $0.height > 0 }
}
