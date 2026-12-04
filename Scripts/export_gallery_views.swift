// Export the approved concept-sheet panels unchanged for Meshy's four image slots.
import Foundation
import CoreGraphics
import ImageIO
import UniformTypeIdentifiers

let root = URL(fileURLWithPath: CommandLine.arguments[1], isDirectory: true)
let source = root.appendingPathComponent("SourceArt/Gallery/Concepts")
let output = root.appendingPathComponent("SourceArt/Gallery/Meshy_References")
let groups: [(String, String, [(Int, Int)])] = [
    ("01_Entry_Core", "entry-core-views-v1.png", [(0, 740), (740, 680), (1420, 752)]),
    ("02_Display_Bay", "display-bay-views-v1.png", [(0, 700), (700, 550), (1250, 657)]),
    ("03_End_Cap", "end-cap-views-v1.png", [(0, 850), (850, 450), (1300, 872)])
]
for (folder, filename, panels) in groups {
    let url = source.appendingPathComponent(filename)
    guard let data = CGImageSourceCreateWithURL(url as CFURL, nil),
          let original = CGImageSourceCreateImageAtIndex(data, 0, nil) else { fatalError(filename) }
    let destination = output.appendingPathComponent(folder, isDirectory: true)
    try FileManager.default.createDirectory(at: destination, withIntermediateDirectories: true)
    for (name, index, mirrored) in [("01_Main.png", 0, false), ("02_Left.png", 1, true), ("03_Back.png", 2, false), ("04_Right.png", 1, false)] {
        let (x, requestedWidth) = panels[index]
        let width = min(requestedWidth, original.width - x)
        guard let panel = original.cropping(to: CGRect(x: x, y: 0, width: width, height: original.height)),
              let context = CGContext(data: nil, width: 1024, height: 1024, bitsPerComponent: 8,
                bytesPerRow: 0, space: CGColorSpaceCreateDeviceRGB(), bitmapInfo: CGImageAlphaInfo.noneSkipLast.rawValue)
            else { fatalError("Cannot extract panel") }
        context.setFillColor(CGColor(red: 0.65, green: 0.72, blue: 0.76, alpha: 1))
        context.fill(CGRect(x: 0, y: 0, width: 1024, height: 1024))
        let scale = min(960.0 / Double(original.height), 960.0 / Double(panels.map { $0.1 }.max()!))
        let size = CGSize(width: Double(width) * scale, height: Double(original.height) * scale)
        if mirrored { context.translateBy(x: 1024, y: 0); context.scaleBy(x: -1, y: 1) }
        context.interpolationQuality = .high
        context.draw(panel, in: CGRect(x: (1024 - size.width) / 2, y: (1024 - size.height) / 2, width: size.width, height: size.height))
        let target = destination.appendingPathComponent(name)
        guard let image = context.makeImage(),
              let png = CGImageDestinationCreateWithURL(target as CFURL, UTType.png.identifier as CFString, 1, nil)
            else { fatalError("Cannot export") }
        CGImageDestinationAddImage(png, image, nil)
        guard CGImageDestinationFinalize(png) else { fatalError("Cannot save") }
    }
    print(destination.path)
}
