import AppKit
import SwiftUI

/// Content of the menu shown when clicking the ELOG icon in the menu bar.
struct MenuContent: View {
    let server: ServerController

    @Environment(\.openWindow) private var openWindow

    var body: some View {
        Text(statusText)

        Divider()

        Button("Start Server", systemImage: "play.fill") {
            server.start()
        }
        .disabled(server.isActive || server.state == .stopping)

        Button("Stop Server", systemImage: "stop.fill") {
            server.stop()
        }
        .disabled(!server.isActive)

        Button("Restart Server", systemImage: "arrow.clockwise") {
            server.restart()
        }
        .disabled(server.state == .stopping)

        Divider()

        Button("Open ELOG in Browser", systemImage: "safari") {
            NSWorkspace.shared.open(server.serverURL)
        }
        .keyboardShortcut("o")
        .disabled(server.state != .running)

        Button("Open Logbooks Folder", systemImage: "folder") {
            NSWorkspace.shared.open(server.logbookDirectoryURL)
        }

        Button("Edit Configuration…", systemImage: "doc.text") {
            openInTextEditor(server.configFileURL)
        }

        Button("Show Server Log…", systemImage: "list.bullet.rectangle") {
            show(WindowID.log)
        }
        .keyboardShortcut("l")

        Divider()

        Button("About ELOG", systemImage: "info.circle") {
            show(WindowID.about)
        }

        Button("Settings…", systemImage: "gearshape") {
            show(WindowID.settings)
        }
        .keyboardShortcut(",")

        Button("Quit ELOG", systemImage: "power") {
            NSApp.terminate(nil)
        }
        .keyboardShortcut("q")
    }

    private var statusText: String {
        switch server.state {
        case .stopped: String(localized: "ELOG: stopped")
        case .starting: String(localized: "ELOG: starting…")
        case .running: String(localized: "ELOG: running on port \(server.config.port)")
        case .stopping: String(localized: "ELOG: stopping…")
        case .failed(let message): String(localized: "ELOG: error — \(message)")
        }
    }

    /// The app has no Dock icon, so it must be activated for its windows to come to the front.
    private func show(_ id: String) {
        openWindow(id: id)
        NSApp.activate()
    }

    /// elogd.cfg has no registered file type, so open it explicitly with TextEdit.
    private func openInTextEditor(_ url: URL) {
        guard let textEdit = NSWorkspace.shared.urlForApplication(withBundleIdentifier: "com.apple.TextEdit") else {
            NSWorkspace.shared.open(url)
            return
        }
        NSWorkspace.shared.open([url], withApplicationAt: textEdit, configuration: NSWorkspace.OpenConfiguration())
    }
}
