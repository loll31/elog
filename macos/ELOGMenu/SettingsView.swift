import AppKit
import ServiceManagement
import SwiftUI

struct SettingsView: View {
    let server: ServerController

    @AppStorage("startServerAtLaunch") private var startServerAtLaunch = true
    @State private var openAtLogin = SMAppService.mainApp.status == .enabled
    @State private var loginItemError: String?
    @State private var configChanged = false

    var body: some View {
        Form {
            Section("Startup") {
                // Not bound to $openAtLogin directly: the displayed value must reflect the
                // actual SMAppService status, which can differ from what was requested.
                Toggle("Open ELOG at login", isOn: Binding(
                    get: { openAtLogin },
                    set: { updateLoginItem($0) }
                ))
                if let loginItemError {
                    Text(loginItemError)
                        .font(.caption)
                        .foregroundStyle(.red)
                }
                Toggle("Start the server when the app launches", isOn: $startServerAtLaunch)
            }

            Section("Configuration") {
                LabeledContent("File") {
                    Text(server.configFileURL.path(percentEncoded: false))
                        .textSelection(.enabled)
                        .truncationMode(.middle)
                        .lineLimit(1)
                        .help(server.configFileURL.path(percentEncoded: false))
                }
                HStack {
                    Button("Choose…", action: chooseConfigFile)
                    Button("Use Default") {
                        server.useConfigFile(nil)
                        configChanged = true
                    }
                    .disabled(server.usesDefaultConfig)
                    Spacer()
                    Button("Show in Finder") {
                        NSWorkspace.shared.activateFileViewerSelecting([server.configFileURL])
                    }
                }
                if configChanged && server.isActive {
                    HStack {
                        Text("Restart the server to use this file.")
                            .font(.caption)
                            .foregroundStyle(.secondary)
                        Spacer()
                        Button("Restart") {
                            server.restart()
                            configChanged = false
                        }
                    }
                }
            }

            Section("Server") {
                LabeledContent("Address", value: server.serverURL.absoluteString)
                LabeledContent("Logbooks") {
                    Text(server.logbookDirectoryURL.path(percentEncoded: false))
                        .textSelection(.enabled)
                        .truncationMode(.middle)
                        .lineLimit(1)
                }
                Text("The port, HTTPS and logbooks are set in the configuration file (see the ELOG documentation).")
                    .font(.caption)
                    .foregroundStyle(.secondary)
            }
        }
        .formStyle(.grouped)
        .frame(width: 520)
        .fixedSize(horizontal: false, vertical: true)
        .onAppear {
            server.reloadConfig()
            openAtLogin = SMAppService.mainApp.status == .enabled
        }
    }

    private func chooseConfigFile() {
        let panel = NSOpenPanel()
        panel.message = String(localized: "Choose an elogd configuration file (elogd.cfg)")
        panel.canChooseDirectories = false
        panel.allowsMultipleSelection = false
        panel.directoryURL = server.configFileURL.deletingLastPathComponent()
        guard panel.runModal() == .OK, let url = panel.url else { return }
        server.useConfigFile(url)
        configChanged = true
    }

    private func updateLoginItem(_ enabled: Bool) {
        do {
            if enabled {
                try SMAppService.mainApp.register()
            } else {
                try SMAppService.mainApp.unregister()
            }
            loginItemError = nil
        } catch {
            loginItemError = error.localizedDescription
        }
        openAtLogin = SMAppService.mainApp.status == .enabled
    }
}
