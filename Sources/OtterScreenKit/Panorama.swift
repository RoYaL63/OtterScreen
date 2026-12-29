import CoreGraphics
import Foundation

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

    /// Prolonge uniquement les bords. La photo et la vidéo restent intactes
    /// au centre. Calcul effectué à l'arrivée du décor ou au changement d'écran.
    func background(_ image: CGImage) -> CGImage? {
        guard size.width > 0, size.height > 0, frame.size != size else { return nil }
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
