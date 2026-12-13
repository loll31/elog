import AppKit
import SwiftUI

@main
struct ELOGMenuApp: App {
    @NSApplicationDelegateAdaptor(AppDelegate.self) private var appDelegate

    var body: some Scene {
        MenuBarExtra {
            MenuContent(server: appDelegate.server)
        } label: {
            Image(systemName: appDelegate.server.isActive ? "book.closed.fill" : "book.closed")
                .accessibilityLabel(Text(verbatim: "ELOG"))
        }

        Window("ELOG Server Log", id: WindowID.log) {
            LogView(server: appDelegate.server)
        }
        .defaultSize(width: 720, height: 420)

        Window("ELOG Settings", id: WindowID.settings) {
            SettingsView(server: appDelegate.server)
        }
        .windowResizability(.contentSize)

        Window("About ELOG", id: WindowID.about) {
            AboutView()
        }
        .windowResizability(.contentSize)
    }
}

enum WindowID {
    static let log = "log"
    static let settings = "settings"
    static let about = "about"
}

@MainActor
final class AppDelegate: NSObject, NSApplicationDelegate {
    /// Owned here so that the server can be stopped when the app terminates.
    let server = ServerController()

    func applicationWillTerminate(_ notification: Notification) {
        server.stopAndWait()
    }
}
