import CoreGraphics
import Foundation
import ImageIO

/// Un cadrage par fenêtre, indépendant du décor et de la résolution du lecteur.
struct Panorama {
    let frame: CGRect
    private let size: CGSize
    private let aboveAndBelow: Bool

    init(image: CGImage, bounds: CGRect) {
        size = bounds.size
        let ratio = CGFloat(image.width) / CGFloat(image.height)
        aboveAndBelow = bounds.width < bounds.height * ratio
        let w = min(bounds.width, bounds.height * ratio)
        let h = min(bounds.height, bounds.width / ratio)
        frame = CGRect(x: bounds.midX - w / 2, y: bounds.midY - h / 2, width: w, height: h)
    }

    /// La photo et la vidéo gardent le même cadre. Seul le fond de la fenêtre
    /// change, à l'arrivée du décor ou au changement d'écran.
    func background(_ image: CGImage, scene: String, phase: String) -> CGImage? {
        guard size.width > 0, size.height > 0, frame.size != size else { return nil }
        if aboveAndBelow, let artwork = Self.illustration(scene: scene, phase: phase),
           let result = illustratedBackground(image, artwork: artwork) { return result }
        return fallback(image)
    }

    // L'app peut embarquer directement les dessins ou le bundle produit par
    // SwiftPM. Un hôte sans ressources doit encore pouvoir afficher le film.
    private static let resources: Bundle = {
        if let url = Bundle.main.url(forResource: "OtterScreen_OtterScreenKit", withExtension: "bundle"),
           let bundle = Bundle(url: url) { return bundle }
        #if SWIFT_PACKAGE
        if Bundle.main.bundleURL.pathExtension != "app" { return Bundle.module }
        #endif
        return Bundle.main
    }()

    static func illustration(scene: String, phase: String) -> CGImage? {
        guard !scene.contains("/"), !phase.contains("/"),
              let url = resources.url(forResource: "\(scene)-\(phase)", withExtension: "jpg", subdirectory: "Panoramas"),
              let source = CGImageSourceCreateWithURL(url as CFURL, nil) else { return nil }
        return CGImageSourceCreateImageAtIndex(source, 0, nil)
    }

    /// Éteint progressivement le mouvement au contact du dessin fixe.
    /// La transparence est calculée une fois sur une petite fraction de la photo.
    static func join(_ image: CGImage, top: Bool) -> CGImage? {
        let w = image.width, h = max(1, image.height / (top ? 9 : 18))
        let area = CGRect(x: 0, y: 0, width: w, height: h)
        let source = area.offsetBy(dx: 0, dy: top ? 0 : CGFloat(image.height - h))
        guard let strip = image.cropping(to: source),
              let context = CGContext(data: nil, width: w, height: h, bitsPerComponent: 8, bytesPerRow: 0,
                    space: CGColorSpace(name: CGColorSpace.sRGB) ?? CGColorSpaceCreateDeviceRGB(),
                    bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue),
              let fade = CGGradient(colorSpace: CGColorSpaceCreateDeviceGray(),
                    colorComponents: [1, 1, 1, 0.88, 1, 0.5, 1, 0.12, 1, 0], locations: nil, count: 5)
        else { return nil }
        context.draw(strip, in: area)
        context.setBlendMode(.destinationIn)
        let end = CGPoint(x: 0, y: h)
        context.drawLinearGradient(fade, start: top ? end : .zero, end: top ? .zero : end, options: [])
        return context.makeImage()
    }

    // Chaque planche réunit le haut et le bas du dessin, sans la partie animée.
    // Ancrer les deux raccords au film et rogner seulement le bord extérieur.
    // Sur un écran plus haut que le dessin, seul le prolongement s'allonge.
    private func illustratedBackground(_ image: CGImage, artwork: CGImage) -> CGImage? {
        let w = CGFloat(artwork.width), strip = CGFloat(artwork.height / 2)
        let scale = min(1, w / size.width, 2048 / size.height)
        let width = max(1, (size.width * scale).rounded())
        let height = max(1, (size.height * scale).rounded())
        let margin = ((size.height - frame.height) * 0.5 * height / size.height).rounded()
        let extent = max(margin, (strip * width / w).rounded())
        let rect = CGRect(x: 0, y: 0, width: w, height: strip)
        guard let top = artwork.cropping(to: rect),
              let bottom = artwork.cropping(to: rect.offsetBy(dx: 0, dy: strip)),
              let context = CGContext(data: nil, width: Int(width), height: Int(height), bitsPerComponent: 8,
                    bytesPerRow: 0, space: CGColorSpace(name: CGColorSpace.sRGB) ?? CGColorSpaceCreateDeviceRGB(),
                    bitmapInfo: CGImageAlphaInfo.noneSkipLast.rawValue) else { return nil }
        context.interpolationQuality = .high
        // La première image sous le lecteur couvre les fractions de pixel à la jointure.
        context.draw(image, in: CGRect(x: 0, y: margin, width: width, height: height - 2 * margin))
        context.draw(top, in: CGRect(x: 0, y: height - margin, width: width, height: extent))
        context.draw(bottom, in: CGRect(x: 0, y: margin - extent, width: width, height: extent))
        return context.makeImage()
    }

    // Décors tiers sans illustration et écrans plus larges que le panorama.
    private func fallback(_ image: CGImage) -> CGImage? {
        let scale = min(1, 1152 / max(size.width, size.height))
        let w = max(1, Int((size.width * scale).rounded()))
        let h = max(1, Int((size.height * scale).rounded()))
        let along = aboveAndBelow ? w : h
        let across = aboveAndBelow ? h : w
        let gap = aboveAndBelow ? size.height - frame.height : size.width - frame.width
        let pad = min((across - 1) / 2, max(0, Int((gap * scale / 2).rounded())))
        let inset = CGFloat(pad)
        let area = CGRect(x: 0, y: 0, width: w, height: h)
            .insetBy(dx: aboveAndBelow ? 0 : inset, dy: aboveAndBelow ? inset : 0)
        guard let context = CGContext(data: nil, width: w, height: h, bitsPerComponent: 8,
                    bytesPerRow: w * 4, space: CGColorSpaceCreateDeviceRGB(),
                    bitmapInfo: CGImageAlphaInfo.noneSkipLast.rawValue),
              let data = context.data else { return nil }
        context.interpolationQuality = .high
        context.draw(image, in: area)
        let pixels = data.assumingMemoryBound(to: SIMD4<UInt8>.self)
        let step = aboveAndBelow ? 1 : w
        let stride = aboveAndBelow ? w : 1
        let inside = across - 2 * pad

        // Two sliding averages soften each row progressively. The first
        // samples follow the edge closely, then blend a wider strip of it.
        typealias RGB = SIMD4<Float>
        var row = [RGB](repeating: .zero, count: along)
        var prefix = [RGB](repeating: .zero, count: along + 1)
        for end in [false, true] {
            let origin = (end ? across - 1 - pad : pad) * stride
            let direction = end ? -stride : stride
            for d in 0..<pad {
                let t = Float(d + 1)
                let offset = min(inside - 1, Int(0.35 * t * t / (t + 20)))
                let source = origin + direction * offset
                let target = origin - direction * (d + 1)
                let gain = 1 / (1 + t * 0.26)
                for j in 0..<along {
                    let color = RGB(pixels[source + step * j])
                    row[j] += (color - row[j]) * (d == 0 ? 1 : gain)
                }
                let radius = min(along / 3, Int(0.44 * t + 0.5))
                for pass in 0...1 {
                    for j in 0..<along { prefix[j + 1] = prefix[j] + row[j] }
                    for j in 0..<along {
                        let a = max(j - radius, 0), b = min(j + radius + 1, along)
                        let color = (prefix[b] - prefix[a]) / Float(b - a)
                        if pass == 0 {
                            row[j] = color
                        } else {
                            pixels[target + j * step] = SIMD4<UInt8>(clamping: SIMD4<Int32>(color.rounded(.toNearestOrEven)))
                        }
                    }
                }
            }
        }
        return context.makeImage()
    }
}
