// Encode actual game screenshot frames to H.264 with the captured timing.
// swift -module-cache-path /private/tmp/hf-swift-cache Scripts/encode_motion_video.swift FRAMES OUTPUT.mp4
import Foundation
import AVFoundation
import AppKit
import ImageIO

let args = CommandLine.arguments
guard args.count == 3 || args.count == 4 else { fatalError("Usage: FRAMES OUTPUT.mp4") }
let sourceURL = URL(fileURLWithPath: args[1], isDirectory: true)
let destinationURL = URL(fileURLWithPath: args[2])
let frames = try FileManager.default.contentsOfDirectory(at: sourceURL, includingPropertiesForKeys: [.contentModificationDateKey])
    .filter { $0.pathExtension.lowercased() == "png" }.sorted { $0.lastPathComponent < $1.lastPathComponent }
guard !frames.isEmpty else { fatalError("No captured frames") }
let times = try frames.map { try $0.resourceValues(forKeys: [.contentModificationDateKey]).contentModificationDate! }
try? FileManager.default.removeItem(at: destinationURL)
let writer = try AVAssetWriter(outputURL: destinationURL, fileType: .mp4)
let width = 1280, height = 720
let input = AVAssetWriterInput(mediaType: .video, outputSettings: [
    AVVideoCodecKey: AVVideoCodecType.h264,
    AVVideoWidthKey: width, AVVideoHeightKey: height,
    AVVideoCompressionPropertiesKey: [AVVideoAverageBitRateKey: 3_000_000,
                                     AVVideoProfileLevelKey: AVVideoProfileLevelH264HighAutoLevel]
])
input.expectsMediaDataInRealTime = false
let adaptor = AVAssetWriterInputPixelBufferAdaptor(assetWriterInput: input, sourcePixelBufferAttributes: [
    kCVPixelBufferPixelFormatTypeKey as String: Int(kCVPixelFormatType_32ARGB),
    kCVPixelBufferWidthKey as String: width, kCVPixelBufferHeightKey as String: height,
    kCVPixelBufferCGImageCompatibilityKey as String: true,
    kCVPixelBufferCGBitmapContextCompatibilityKey as String: true
])
writer.add(input)
guard writer.startWriting() else { fatalError("Writer: \(String(describing: writer.error))") }
writer.startSession(atSourceTime: .zero)
var lastTime = CMTime.zero
for (index, frame) in frames.enumerated() {
    while !input.isReadyForMoreMediaData {
        if writer.status == .failed { fatalError("Writer: \(String(describing: writer.error))") }
        Thread.sleep(forTimeInterval: 0.005)
    }
    autoreleasepool {
        guard let source = CGImageSourceCreateWithURL(frame as CFURL, nil),
              let image = CGImageSourceCreateImageAtIndex(source, 0, nil) else { fatalError("Unreadable frame") }
        var pixelBuffer: CVPixelBuffer?
        CVPixelBufferPoolCreatePixelBuffer(nil, adaptor.pixelBufferPool!, &pixelBuffer)
        guard let buffer = pixelBuffer else { fatalError("No pixel buffer") }
        CVPixelBufferLockBaseAddress(buffer, [])
        let context = CGContext(data: CVPixelBufferGetBaseAddress(buffer), width: width, height: height,
                                bitsPerComponent: 8, bytesPerRow: CVPixelBufferGetBytesPerRow(buffer),
                                space: CGColorSpaceCreateDeviceRGB(), bitmapInfo: CGImageAlphaInfo.noneSkipFirst.rawValue)!
        context.draw(image, in: CGRect(x: 0, y: 0, width: width, height: height))
        context.setFillColor(NSColor.black.withAlphaComponent(0.65).cgColor)
        context.fill(CGRect(x: 20, y: height - 69, width: 610, height: 49))
        NSGraphicsContext.saveGraphicsState()
        NSGraphicsContext.current = NSGraphicsContext(cgContext: context, flipped: false)
        let stage = frame.deletingPathExtension().lastPathComponent.split(separator: "-", maxSplits: 1).last.map(String.init) ?? "Animation"
        let label = (args.count > 3 ? args[3] : "Tide Oracle") + "  |  " + (stage == "InWater" ? "In water (restrained)" : stage)
        (label as NSString).draw(at: NSPoint(x: 36, y: height - 55), withAttributes: [
            .font: NSFont.systemFont(ofSize: 24, weight: .semibold), .foregroundColor: NSColor.white
        ])
        NSGraphicsContext.restoreGraphicsState()
        CVPixelBufferUnlockBaseAddress(buffer, [])
        let time = CMTime(seconds: max(Double(index) / 60.0, times[index].timeIntervalSince(times[0])), preferredTimescale: 600)
        guard adaptor.append(buffer, withPresentationTime: time) else { fatalError("Append: \(String(describing: writer.error))") }
        lastTime = time
    }
}
input.markAsFinished()
writer.endSession(atSourceTime: CMTimeAdd(lastTime, CMTime(seconds: 0.15, preferredTimescale: 600)))
let completed = DispatchSemaphore(value: 0)
writer.finishWriting { completed.signal() }
completed.wait()
guard writer.status == .completed else { fatalError("Encoding failed: \(String(describing: writer.error))") }
print("\(destinationURL.path): \(frames.count) real game frames, \(CMTimeGetSeconds(CMTimeAdd(lastTime, CMTime(seconds: 0.15, preferredTimescale: 600)))) seconds, \(try FileManager.default.attributesOfItem(atPath: destinationURL.path)[.size]!) bytes")
