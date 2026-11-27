import Cocoa
// prints any change of frontmost app, for N seconds
let secs = Double(CommandLine.arguments[1]) ?? 30
var last = ""
let end = Date().addingTimeInterval(secs)
while Date() < end {
  let n = NSWorkspace.shared.frontmostApplication?.localizedName ?? "?"
  if n != last { print(String(format: "%.2f", Date().timeIntervalSince1970), n); fflush(stdout); last = n }
  RunLoop.current.run(until: Date().addingTimeInterval(0.1))
}
