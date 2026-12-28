/// Réglages à reprendre d'Otterwise Live, l'ancien nom de l'app.
/// Un réglage déjà présent dans OtterScreen n'est jamais écrasé.
public func settingsToImport(from old: [String: Any], current: [String: Any]) -> [String: Any] {
    let keys: Set = ["Wallpaper", "WallpaperIndex", "WallpaperMode", "Solar", "Dawn", "Dusk"]
    return old.filter { keys.contains($0.key) && current[$0.key] == nil }
}
