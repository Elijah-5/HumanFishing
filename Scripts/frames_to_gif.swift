// Encode a compact preview with macOS ImageIO; no third-party dependencies.
import Foundation
import CoreGraphics
import ImageIO
import UniformTypeIdentifiers

let args = CommandLine.arguments
guard args.count >= 3 else { fatalError("Usage: frames_to_gif.swift INPUT_DIRECTORY OUTPUT.gif [WIDTH] [DELAY] [x,y,width,height]") }
let input = URL(fileURLWithPath: args[1], isDirectory: true)
let output = URL(fileURLWithPath: args[2])
let width = args.count > 3 ? Int(args[3])! : 640
let delay = args.count > 4 ? Double(args[4])! : 0.18
let crop = args.count > 5 ? args[5].split(separator: ",").map { Double($0)! } : []
guard crop.isEmpty || crop.count == 4 else { fatalError("Crop must be x,y,width,height in source pixels") }
let frames = try FileManager.default.contentsOfDirectory(at: input, includingPropertiesForKeys: nil)
    .filter { $0.pathExtension.lowercased() == "png" }.sorted { $0.lastPathComponent < $1.lastPathComponent }
guard !frames.isEmpty else { fatalError("No PNG frames in input directory") }
try FileManager.default.createDirectory(at: output.deletingLastPathComponent(), withIntermediateDirectories: true)
guard let destination = CGImageDestinationCreateWithURL(output as CFURL, UTType.gif.identifier as CFString, frames.count, nil) else { fatalError("Cannot open GIF destination") }
CGImageDestinationSetProperties(destination, [kCGImagePropertyGIFDictionary: [kCGImagePropertyGIFLoopCount: 0]] as CFDictionary)
for frame in frames {
    guard let source = CGImageSourceCreateWithURL(frame as CFURL, nil), let fullImage = CGImageSourceCreateImageAtIndex(source, 0, nil) else { fatalError("Cannot read frame") }
    let image: CGImage
    if crop.isEmpty { image = fullImage }
    else {
        guard let cropped = fullImage.cropping(to: CGRect(x: crop[0], y: crop[1], width: crop[2], height: crop[3])) else { fatalError("Invalid crop") }
        image = cropped
    }
    let height = Int(Double(image.height) * Double(width) / Double(image.width))
    let space = CGColorSpaceCreateDeviceRGB()
    guard let context = CGContext(data: nil, width: width, height: height, bitsPerComponent: 8, bytesPerRow: 0, space: space, bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue) else { fatalError("Cannot resize frame") }
    context.interpolationQuality = .high
    context.draw(image, in: CGRect(x: 0, y: 0, width: width, height: height))
    guard let resized = context.makeImage() else { fatalError("Cannot make frame") }
    CGImageDestinationAddImage(destination, resized, [kCGImagePropertyGIFDictionary: [kCGImagePropertyGIFDelayTime: delay, kCGImagePropertyGIFUnclampedDelayTime: delay]] as CFDictionary)
}
guard CGImageDestinationFinalize(destination) else { fatalError("Cannot encode GIF") }
print("Encoded \(frames.count) frames: \(output.path)")
