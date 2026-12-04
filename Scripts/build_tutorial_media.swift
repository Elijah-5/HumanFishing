// Small real-game teaching loops: 24 frames, 480x270, eight fps.
// Usage: swift ... INPUT(GIF|PNG directory) NAME START_SECONDS [DURATION_SECONDS]
import Foundation
import ImageIO
import UniformTypeIdentifiers
import CoreGraphics

let a=CommandLine.arguments
guard a.count>=4 else {fatalError("INPUT NAME START_SECONDS [DURATION_SECONDS]")}
let input=URL(fileURLWithPath:a[1]), name=a[2], start=Double(a[3])!, duration=a.count>4 ? Double(a[4])! : 3.0
var frames:[CGImage]=[], times:[Double]=[], pointers:[CGPoint?]=[]
var directory:ObjCBool=false
FileManager.default.fileExists(atPath:input.path,isDirectory:&directory)
if directory.boolValue {
    let files=try FileManager.default.contentsOfDirectory(at:input,includingPropertiesForKeys:[.contentModificationDateKey]).filter{$0.pathExtension=="png"}.sorted{$0.lastPathComponent<$1.lastPathComponent}
    let dates=try files.map{try $0.resourceValues(forKeys:[.contentModificationDateKey]).contentModificationDate!}
    for (i,f) in files.enumerated(){
        let s=CGImageSourceCreateWithURL(f as CFURL,nil)!
        frames.append(CGImageSourceCreateImageAtIndex(s,0,nil)!);times.append(dates[i].timeIntervalSince(dates[0]))
        if let data=try? Data(contentsOf:f.deletingPathExtension().appendingPathExtension("json")),let p=try? JSONSerialization.jsonObject(with:data) as? [String:Double] {pointers.append(CGPoint(x:p["x"]!,y:p["y"]!))} else {pointers.append(nil)}
    }
} else {
    let s=CGImageSourceCreateWithURL(input as CFURL,nil)!
    var t=0.0
    for i in 0..<CGImageSourceGetCount(s) {
        frames.append(CGImageSourceCreateImageAtIndex(s,i,nil)!);times.append(t);pointers.append(nil)
        let p=CGImageSourceCopyPropertiesAtIndex(s,i,nil)! as NSDictionary
        let gif=p[kCGImagePropertyGIFDictionary] as? NSDictionary
        t+=(gif?[kCGImagePropertyGIFUnclampedDelayTime] as? Double) ?? (gif?[kCGImagePropertyGIFDelayTime] as? Double) ?? 0.125
    }
}
guard !frames.isEmpty else {fatalError("No frames")}
func context(_ w:Int,_ h:Int)->CGContext {CGContext(data:nil,width:w,height:h,bitsPerComponent:8,bytesPerRow:w*4,space:CGColorSpaceCreateDeviceRGB(),bitmapInfo:CGImageAlphaInfo.noneSkipLast.rawValue)!}
func save(_ im:CGImage,_ path:String){let d=CGImageDestinationCreateWithURL(URL(fileURLWithPath:path) as CFURL,UTType.png.identifier as CFString,1,nil)!;CGImageDestinationAddImage(d,im,nil);precondition(CGImageDestinationFinalize(d))}
let atlas=context(3072,1088), contact=context(960,540)
atlas.setFillColor(CGColor(gray:0,alpha:1));atlas.fill(CGRect(x:0,y:0,width:3072,height:1088))
var selected:[CGImage]=[], sourceTimes:[Double]=[]
for i in 0..<24 {
    let at=start+Double(i)*duration/24.0
    let index=times.enumerated().min{abs($0.element-at)<abs($1.element-at)}!.offset
    let c=context(480,270);c.interpolationQuality = .high
    let original=frames[index]
    let crop=name=="QTE" ? CGRect(x:Double(original.width)*0.2,y:Double(original.height)*0.38,width:Double(original.width)*0.6,height:Double(original.height)*0.6) : name=="Gallery" ? CGRect(x:Double(original.width)*0.1,y:Double(original.height)*0.1,width:Double(original.width)*0.8,height:Double(original.height)*0.8) : CGRect(x:0,y:0,width:original.width,height:original.height)
    c.draw(original.cropping(to:crop)!,in:CGRect(x:0,y:0,width:480,height:270))
    if let p=pointers[index] {
        let x=(p.x-crop.minX)/crop.width*480, y=270-(p.y-crop.minY)/crop.height*270
        c.setFillColor(CGColor(red:0.1,green:0.9,blue:0.72,alpha:0.55));c.fillEllipse(in:CGRect(x:x-8,y:y-8,width:16,height:16))
        c.setStrokeColor(CGColor(gray:1,alpha:1));c.setLineWidth(2);c.strokeEllipse(in:CGRect(x:x-5,y:y-5,width:10,height:10))
    }
    let image=c.makeImage()!;selected.append(image);sourceTimes.append(times[index])
    // Atlas row zero is at the top in UE texture coordinates.
    atlas.draw(image,in:CGRect(x:(i%6)*512+16,y:1088-((i/6)*272+1)-270,width:480,height:270))
    if i%2==0 {let j=i/2;contact.draw(image,in:CGRect(x:(j%4)*240,y:540-(j/4+1)*180+22,width:240,height:135))}
}
let root=FileManager.default.currentDirectoryPath
let art=root+"/SourceArt/UI/Tutorial", docs=root+"/docs/media"
try FileManager.default.createDirectory(atPath:art,withIntermediateDirectories:true)
save(atlas.makeImage()!,art+"/T_Tutorial"+name+".png")
save(contact.makeImage()!,root+"/Saved/Validation/Tutorial"+name+"Contact.png")
let path=docs+"/tutorial-"+name.lowercased()+".gif"
var bytes=0, gifWidth=480
for width in [480,400,360,320] {
    let gif=CGImageDestinationCreateWithURL(URL(fileURLWithPath:path) as CFURL,UTType.gif.identifier as CFString,24,nil)!
    CGImageDestinationSetProperties(gif,[kCGImagePropertyGIFDictionary:[kCGImagePropertyGIFLoopCount:0]] as CFDictionary)
    for image in selected {
        let c=context(width,width*9/16);c.interpolationQuality = .high;c.draw(image,in:CGRect(x:0,y:0,width:width,height:width*9/16))
        CGImageDestinationAddImage(gif,c.makeImage()!,[kCGImagePropertyGIFDictionary:[kCGImagePropertyGIFDelayTime:0.125,kCGImagePropertyGIFUnclampedDelayTime:0.125]] as CFDictionary)
    }
    precondition(CGImageDestinationFinalize(gif));bytes=(try FileManager.default.attributesOfItem(atPath:path)[.size] as! NSNumber).intValue
    gifWidth=width;if bytes<=512000 {break}
}
precondition(bytes<=512000,"GIF exceeds 500 KiB")
let manifest:[String:Any] = ["source":a[1],"sourceTimes":sourceTimes,"frames":24,"fps":8,"seconds":3,"frameSize":[480,270],"atlasSize":[3072,1088],"cellSize":[512,272],"padding":[16,1],"gifBytes":bytes,"gifWidth":gifWidth]
try JSONSerialization.data(withJSONObject:manifest,options:[.prettyPrinted,.sortedKeys]).write(to:URL(fileURLWithPath:art+"/"+name+".json"))
print("\(name): \(bytes) bytes GIF; source \(times.first!)–\(times.last!)s; selected \(sourceTimes.first!)–\(sourceTimes.last!)s")
