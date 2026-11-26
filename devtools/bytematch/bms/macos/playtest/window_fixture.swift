import AppKit
import OpenGL.GL

final class Surface: NSOpenGLView {
    override func draw(_ dirtyRect: NSRect) {
        openGLContext?.makeCurrentContext()
        let backing = convertToBacking(bounds)
        glViewport(0, 0, GLsizei(backing.width), GLsizei(backing.height))
        glClearColor(0.14, 0.38, 0.72, 1)
        glClear(GLbitfield(GL_COLOR_BUFFER_BIT))
        openGLContext?.flushBuffer()
        print("backing \(Int(backing.width)) \(Int(backing.height))")
        fflush(stdout)
    }
}

let app = NSApplication.shared
app.setActivationPolicy(.regular)
let mainMenu = NSMenu()
let appItem = NSMenuItem()
let appMenu = NSMenu()
appMenu.addItem(withTitle: "Quit", action: #selector(NSApplication.terminate(_:)), keyEquivalent: "q")
appItem.submenu = appMenu
mainMenu.addItem(appItem)
let viewItem = NSMenuItem()
let viewMenu = NSMenu(title: "View")
let full = viewMenu.addItem(withTitle: "Toggle Full Screen",
                            action: #selector(NSWindow.toggleFullScreen(_:)), keyEquivalent: "f")
full.keyEquivalentModifierMask = [.command, .control]
viewItem.submenu = viewMenu
mainMenu.addItem(viewItem)
app.mainMenu = mainMenu
let window = NSWindow(contentRect: NSRect(x: 0, y: 0, width: 640, height: 360),
                      styleMask: [.titled, .closable, .miniaturizable, .resizable],
                      backing: .buffered, defer: false)
window.title = "OpenGL fixture"
window.collectionBehavior = .fullScreenPrimary
let format = NSOpenGLPixelFormat(attributes: [UInt32(NSOpenGLPFADoubleBuffer), 0])!
let view = Surface(frame: .zero, pixelFormat: format)!
view.wantsBestResolutionOpenGLSurface = true
window.contentView = view
final class ClickAction: NSObject {
    @objc func click(_ sender: NSButton) {
        sender.title = "Input received"
        print("click received")
        fflush(stdout)
    }
}
let action = ClickAction()
let button = NSButton(title: "Black Mesa Playtest Fixture", target: action,
                      action: #selector(ClickAction.click(_:)))
button.font = .systemFont(ofSize: 24)
button.frame = NSRect(x: 40, y: 32, width: 430, height: 50)
view.addSubview(button)
window.center()
window.makeKeyAndOrderFront(nil)
app.activate(ignoringOtherApps: true)
app.run()
