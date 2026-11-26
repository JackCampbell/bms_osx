import AppKit
import CoreGraphics
import Vision

func emit(_ value: Any) throws {
    let data = try JSONSerialization.data(withJSONObject: value, options: [.sortedKeys])
    FileHandle.standardOutput.write(data)
    print()
}

func rect(_ b: CGRect) -> [String: CGFloat] {
    ["x": b.minX, "y": b.minY, "width": b.width, "height": b.height]
}

let args = CommandLine.arguments
if args.count == 3 && args[1] == "ocr" {
    let request = VNRecognizeTextRequest()
    request.recognitionLevel = .accurate
    request.usesLanguageCorrection = false
    try VNImageRequestHandler(url: URL(fileURLWithPath: args[2])).perform([request])
    try emit((request.results ?? []).compactMap { observation -> [String: Any]? in
        guard let candidate = observation.topCandidates(1).first else { return nil }
        let box = observation.boundingBox
        return ["text": candidate.string, "confidence": candidate.confidence,
                "bounds": rect(CGRect(x: box.minX, y: 1 - box.maxY,
                                      width: box.width, height: box.height))]
    })
} else {
    let pid = args.count == 2 ? Int(args[1]) : nil
    let screens: [[String: Any]] = NSScreen.screens.compactMap { screen in
        guard let number = screen.deviceDescription[NSDeviceDescriptionKey("NSScreenNumber")] as? NSNumber
        else { return nil }
        let id = number.uint32Value
        let mode = CGDisplayCopyDisplayMode(id)
        return ["id": id, "main": id == CGMainDisplayID(), "name": screen.localizedName,
                "bounds": rect(CGDisplayBounds(id)),
                "scale": screen.backingScaleFactor, "pixels": [
                    mode?.pixelWidth ?? CGDisplayPixelsWide(id),
                    mode?.pixelHeight ?? CGDisplayPixelsHigh(id)]]
    }
    let info = CGWindowListCopyWindowInfo([.optionAll, .excludeDesktopElements],
                                        kCGNullWindowID) as? [[String: Any]] ?? []
    let windows: [[String: Any]] = info.compactMap { row in
        guard let owner = row[kCGWindowOwnerPID as String] as? Int, owner == pid,
              row[kCGWindowLayer as String] as? Int == 0,
              let bounds = row[kCGWindowBounds as String] as? NSDictionary,
              let box = CGRect(dictionaryRepresentation: bounds)
        else { return nil }
        let screen = screens.max { left, right in
            func area(_ screen: [String: Any]) -> CGFloat {
                let overlap = box.intersection(CGDisplayBounds(screen["id"] as! UInt32))
                return overlap.isNull ? 0 : overlap.width * overlap.height
            }
            return area(left) < area(right)
        }
        return ["id": row[kCGWindowNumber as String] as! Int, "bounds": rect(box),
                "onscreen": row[kCGWindowIsOnscreen as String] as? Bool ?? false,
                "display": (screen?["id"] as? UInt32 ?? 0),
                "display_scale": (screen?["scale"] as? CGFloat ?? 1)]
    }
    let cursor = CGEvent(source: nil)?.location ?? .zero
    try emit(["windows": windows, "displays": screens,
              "front_pid": NSWorkspace.shared.frontmostApplication?.processIdentifier ?? 0,
              "cursor": ["x": cursor.x, "y": cursor.y]])
}
