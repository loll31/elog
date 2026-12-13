import AppKit
import SwiftUI

/// Live output of elogd. The same output is also appended to ~/Library/Logs/ELOG/elogd.log.
struct LogView: View {
    let server: ServerController

    var body: some View {
        ScrollView {
            Group {
                if server.logText.isEmpty {
                    Text("No output from the server.")
                        .foregroundStyle(.secondary)
                } else {
                    Text(verbatim: server.logText)
                }
            }
            .font(.system(.body, design: .monospaced))
            .textSelection(.enabled)
            .frame(maxWidth: .infinity, alignment: .leading)
            .padding()
        }
        .defaultScrollAnchor(.bottom)
        .toolbar {
            ToolbarItemGroup {
                Button("Clear", systemImage: "trash") {
                    server.clearLog()
                }
                .help("Clear the display (the log file is kept)")

                Button("Show in Finder", systemImage: "folder") {
                    NSWorkspace.shared.activateFileViewerSelecting([server.logFileURL])
                }
                .help("Show elogd.log in the Finder")
            }
        }
        .frame(minWidth: 480, minHeight: 240)
    }
}
