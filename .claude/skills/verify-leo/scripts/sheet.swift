// Stacks PNGs into one contact sheet: swift sheet.swift out.png a.png b.png ...
import AppKit
let args = Array(CommandLine.arguments.dropFirst())
let images = args.dropFirst().map { path -> (String, CGImage) in
    let rep = NSBitmapImageRep(data: FileManager.default.contents(atPath: path)!)!
    return (URL(fileURLWithPath: path).deletingPathExtension().lastPathComponent, rep.cgImage!)
}
let width = max(700, images.map { $0.1.width }.max()!), label = 26
let height = images.reduce(0) { $0 + $1.1.height + label }
let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: width, pixelsHigh: height, bitsPerSample: 8,
                           samplesPerPixel: 4, hasAlpha: true, isPlanar: false, colorSpaceName: .deviceRGB,
                           bytesPerRow: 0, bitsPerPixel: 0)!
NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: rep)
NSColor(white: 0.55, alpha: 1).setFill()
NSRect(x: 0, y: 0, width: width, height: height).fill()
var y = height
for (name, image) in images {
    y -= label
    (name as NSString).draw(at: NSPoint(x: 6, y: y + 4), withAttributes: [.font: NSFont.boldSystemFont(ofSize: 15)])
    y -= image.height
    NSImage(cgImage: image, size: .zero).draw(in: NSRect(x: 0, y: y, width: image.width, height: image.height))
}
try rep.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: args[0]))
