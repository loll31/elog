import AppKit
import ServiceManagement
import SwiftUI

struct SettingsView: View {
    let server: ServerController

    @AppStorage("startServerAtLaunch") private var startServerAtLaunch = true
    @State private var openAtLogin = SMAppService.mainApp.status == .enabled
    @State private var loginItemError: String?
    @State private var configChanged = false
    @State private var httpsChanged = false
    @State private var certificate: Certificates.Info?
    @State private var httpsMessage: String?
    @State private var httpsError: String?
    @State private var working = false
    @State private var confirmReplace = false

    @AppStorage(DaemonOptions.Key.verbosity) private var verbosity = 0
    @AppStorage(DaemonOptions.Key.disableKeepAlive) private var disableKeepAlive = false
    @AppStorage(DaemonOptions.Key.allowShellCommands) private var allowShellCommands = false
    @AppStorage(DaemonOptions.Key.interface) private var interface = ""
    @AppStorage(DaemonOptions.Key.extraArguments) private var extraArguments = ""
    @State private var optionsChanged = false

    var body: some View {
        TabView {
            generalTab
                .tabItem { Label("General", systemImage: "gearshape") }
            Form { httpsSection }
                .formStyle(.grouped)
                .tabItem { Label("HTTPS", systemImage: "lock") }
            Form { daemonOptionsSections }
                .formStyle(.grouped)
                .tabItem { Label("Server Options", systemImage: "terminal") }
        }
        .frame(width: 540, height: 520)
        .onAppear {
            server.reloadConfig()
            openAtLogin = SMAppService.mainApp.status == .enabled
        }
        .task(id: server.certificateURL) {
            certificate = nil
            if let url = server.certificateURL {
                certificate = await Certificates.info(of: url)
            }
        }
        .confirmationDialog("Replace the certificate generated earlier?", isPresented: $confirmReplace) {
            Button("Replace", role: .destructive) { generateCertificate() }
        } message: {
            Text("Browsers that trust the current certificate will warn again until the new one is trusted.")
        }
    }

    // MARK: - General

    private var generalTab: some View {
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
                Text("The port and the logbooks are set in the configuration file (see the ELOG documentation).")
                    .font(.caption)
                    .foregroundStyle(.secondary)
            }
        }
        .formStyle(.grouped)
    }

    // MARK: - Server options

    private var daemonOptions: DaemonOptions {
        DaemonOptions(verbosity: verbosity, disableKeepAlive: disableKeepAlive,
                      allowShellCommands: allowShellCommands, interface: interface,
                      extraArguments: extraArguments)
    }

    @ViewBuilder
    private var daemonOptionsSections: some View {
        Section {
            Picker("Log level (-v)", selection: $verbosity) {
                Text("Normal").tag(0)
                Text("Requested URLs").tag(1)
                Text("Details").tag(2)
                Text("Debug").tag(3)
            }
            Toggle("Disable keep-alive (-k)", isOn: $disableKeepAlive)
            Toggle("Allow shell commands (-x)", isOn: $allowShellCommands)
            if allowShellCommands {
                Text("The configuration can then run shell commands (\"Execute new\", \"Execute edit\") with your user rights. Only enable this for a configuration you trust.")
                    .font(.caption)
                    .foregroundStyle(.orange)
            }
            TextField("Listen interface (-n)", text: $interface, prompt: Text("All interfaces"))
            Text("With 127.0.0.1, ELOG can only be reached from this Mac.")
                .font(.caption)
                .foregroundStyle(.secondary)
        } header: {
            Text("elogd Options")
        } footer: {
            Text("The server messages appear in the server log window.")
                .font(.caption)
                .foregroundStyle(.secondary)
        }

        Section("Additional Options") {
            TextField("Options", text: $extraArguments, prompt: Text(verbatim: "-S"))
                .font(.system(.body, design: .monospaced))
            ForEach(Array(daemonOptions.rejectedArguments.enumerated()), id: \.offset) { _, rejected in
                Text("Ignored: \(rejected.option) (\(rejected.reason))")
                    .font(.caption)
                    .foregroundStyle(.red)
            }
            LabeledContent("Command line") {
                Text(verbatim: (["elogd", "…"] + daemonOptions.arguments).joined(separator: " "))
                    .font(.system(.caption, design: .monospaced))
                    .textSelection(.enabled)
                    .lineLimit(2)
            }
            if optionsChanged && server.isActive {
                HStack {
                    Text("Restart the server to apply the options.")
                        .font(.caption)
                        .foregroundStyle(.secondary)
                    Spacer()
                    Button("Restart") {
                        server.restart()
                        optionsChanged = false
                    }
                }
            }
        }
        .onChange(of: daemonOptions) {
            optionsChanged = true
        }
    }

    // MARK: - HTTPS

    @ViewBuilder
    private var httpsSection: some View {
        Section("HTTPS") {
            Toggle("Use HTTPS", isOn: Binding(
                get: { server.config.usesSSL },
                set: { setHTTPS($0) }
            ))

            LabeledContent("Certificate") {
                VStack(alignment: .trailing, spacing: 2) {
                    if let certificate {
                        Text(certificate.subject)
                            .lineLimit(1)
                            .truncationMode(.middle)
                        if let expiry = certificate.expiry {
                            Text(certificate.isExpired
                                 ? String(localized: "Expired on \(expiry.formatted(date: .abbreviated, time: .omitted))")
                                 : String(localized: "Valid until \(expiry.formatted(date: .abbreviated, time: .omitted))"))
                                .font(.caption)
                                .foregroundStyle(certificate.isExpired ? .red : .secondary)
                        }
                    } else {
                        Text("No certificate")
                            .foregroundStyle(.secondary)
                    }
                }
                .help(server.certificateURL?.path(percentEncoded: false) ?? "")
            }

            if server.usesDemoCertificate {
                Text("This is the test certificate shipped with ELOG: it has expired and its private key is public. Generate your own certificate before using HTTPS.")
                    .font(.caption)
                    .foregroundStyle(.orange)
            }

            HStack {
                Button("Generate Self-Signed Certificate") {
                    if FileManager.default.fileExists(atPath: server.generatedCertificateURL.path(percentEncoded: false)) {
                        confirmReplace = true
                    } else {
                        generateCertificate()
                    }
                }
                Button("Trust in Keychain…", action: trustCertificate)
                    .disabled(certificate == nil || server.usesDemoCertificate)
                Spacer()
                if working {
                    ProgressView()
                        .controlSize(.small)
                }
                Button("Show in Finder") {
                    if let url = server.certificateURL {
                        NSWorkspace.shared.activateFileViewerSelecting([url])
                    }
                }
                .disabled(certificate == nil)
            }
            .disabled(working)

            if let httpsError {
                Text(httpsError)
                    .font(.caption)
                    .foregroundStyle(.red)
            } else if let httpsMessage {
                Text(httpsMessage)
                    .font(.caption)
                    .foregroundStyle(.secondary)
            }

            if httpsChanged && server.isActive {
                HStack {
                    Text("Restart the server to apply the HTTPS settings.")
                        .font(.caption)
                        .foregroundStyle(.secondary)
                    Spacer()
                    Button("Restart") {
                        server.restart()
                        httpsChanged = false
                    }
                }
            }

            Text("Browsers warn about a self-signed certificate until it is trusted. Firefox uses its own list of trusted certificates.")
                .font(.caption)
                .foregroundStyle(.secondary)
        }
    }

    private func setHTTPS(_ enabled: Bool) {
        do {
            try server.setHTTPS(enabled)
            httpsError = nil
            httpsMessage = nil
            httpsChanged = true
        } catch {
            httpsError = error.localizedDescription
        }
    }

    private func generateCertificate() {
        working = true
        Task {
            defer { working = false }
            do {
                try await server.generateCertificate()
                httpsError = nil
                httpsMessage = String(localized: "Certificate created and HTTPS turned on.")
                httpsChanged = true
                if let url = server.certificateURL {
                    certificate = await Certificates.info(of: url)
                }
            } catch {
                httpsError = error.localizedDescription
            }
        }
    }

    private func trustCertificate() {
        guard let url = server.certificateURL else { return }
        working = true
        Task {
            defer { working = false }
            do {
                try await Certificates.trust(url)
                httpsError = nil
                httpsMessage = String(localized: "The certificate is now trusted by Safari and Chrome on this Mac.")
            } catch {
                httpsError = error.localizedDescription
            }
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
