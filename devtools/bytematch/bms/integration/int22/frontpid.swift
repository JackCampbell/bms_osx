import Cocoa
// Like playtest/nofocus/frontwatch, with the process id: prints every change of the frontmost
// application as "time pid name" for N seconds. A game the user is running is also called
// bms_osx, so the checks match a test game by its process id.
// build: swiftc -O frontpid.swift -o <int22-dir>/tools/frontpid
let secs = Double(CommandLine.arguments[1]) ?? 30
var last: pid_t = -1
let end = Date().addingTimeInterval(secs)
while Date() < end {
  let app = NSWorkspace.shared.frontmostApplication
  let pid = app?.processIdentifier ?? 0
  if pid != last { print(String(format: "%.2f", Date().timeIntervalSince1970), pid, app?.localizedName ?? "?"); fflush(stdout); last = pid }
  RunLoop.current.run(until: Date().addingTimeInterval(0.1))
}
