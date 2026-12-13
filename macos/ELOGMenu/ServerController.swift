import AppKit
import Darwin
import Foundation
import Observation

/// Starts, stops and monitors the elogd process embedded in the app bundle.
@MainActor
@Observable
final class ServerController {
    enum State: Equatable {
        case stopped
        case starting
        case running
        case stopping
        case failed(String)
    }

    private enum DefaultsKey {
        static let configPath = "configPath"
        static let startServerAtLaunch = "startServerAtLaunch"
    }

    /// Maximum amount of server output kept in memory for the log window.
    private static let maxLogLength = 200_000

    private(set) var state: State = .stopped
    private(set) var logText = ""
    private(set) var config = ElogConfig(text: "")

    private var process: Process?
    private var logFile: FileHandle?
    private var restartAfterStop = false
    private var killTask: Task<Void, Never>?

    // MARK: - Locations

    /// `~/Library/Application Support/ELOG`, holds the default configuration and logbooks.
    let dataDirectory: URL = URL.applicationSupportDirectory.appending(path: "ELOG", directoryHint: .isDirectory)

    let logFileURL: URL = URL.libraryDirectory.appending(path: "Logs/ELOG/elogd.log")

    private var defaultConfigURL: URL { dataDirectory.appending(path: "elogd.cfg") }

    private var pidFileURL: URL { dataDirectory.appending(path: "elogd.pid") }

    /// Themes, scripts, translations and SSL certificates copied in by build-elogd.sh.
    private var bundledResourcesURL: URL? { Bundle.main.resourceURL?.appending(path: "elog") }

    private var elogdURL: URL? { Bundle.main.url(forAuxiliaryExecutable: "elogd") }

    /// Configuration file chosen by the user, or the default one in the data directory.
    private(set) var configFileURL: URL

    var usesDefaultConfig: Bool { configFileURL == defaultConfigURL }

    /// Switches to another configuration file; `nil` goes back to the default one.
    /// The change applies the next time the server starts.
    func useConfigFile(_ url: URL?) {
        UserDefaults.standard.set(url?.path(percentEncoded: false), forKey: DefaultsKey.configPath)
        configFileURL = url ?? defaultConfigURL
        reloadConfig()
    }

    /// Directory containing the logbooks, resolved the same way elogd does it.
    var logbookDirectoryURL: URL {
        guard let dir = config.logbookDir, !dir.isEmpty else {
            return configFileURL.deletingLastPathComponent().appending(path: "logbooks", directoryHint: .isDirectory)
        }
        return resolve(dir, isDirectory: true)
    }

    var serverURL: URL { config.serverURL }

    // MARK: - HTTPS

    /// Certificate elogd uses with `SSL = 1`: the `SSL certificate` option, otherwise
    /// `<resource dir>/ssl/server.crt` (see init_ssl in elogd.cxx).
    var certificateURL: URL? {
        if let file = config.sslCertificate {
            return resolve(file, isDirectory: false)
        }
        let resources = config.resourceDir.map { resolve($0, isDirectory: true) } ?? bundledResourcesURL
        return resources?.appending(path: "ssl/server.crt")
    }

    /// The test certificate shipped with ELOG: expired, and its private key is public.
    var usesDemoCertificate: Bool {
        guard let certificateURL, let bundled = bundledResourcesURL?.appending(path: "ssl/server.crt") else {
            return false
        }
        return certificateURL.standardizedFileURL == bundled.standardizedFileURL
    }

    /// Where the app generates its self-signed certificate.
    var generatedCertificateURL: URL { dataDirectory.appending(path: "ssl/server.crt") }

    private var generatedKeyURL: URL { dataDirectory.appending(path: "ssl/server.key") }

    /// Turns HTTPS on or off in the configuration file. Applies at the next start of the server.
    func setHTTPS(_ enabled: Bool) throws {
        try ElogConfig.setGlobalOptions(["SSL": enabled ? "1" : "0"], in: configFileURL)
        reloadConfig()
    }

    /// Creates a self-signed certificate and configures elogd to use it with HTTPS turned on.
    func generateCertificate() async throws {
        try await Certificates.generateSelfSigned(certificate: generatedCertificateURL, key: generatedKeyURL)
        try ElogConfig.setGlobalOptions([
            "SSL": "1",
            "SSL certificate": generatedCertificateURL.path(percentEncoded: false),
            "SSL key": generatedKeyURL.path(percentEncoded: false),
        ], in: configFileURL)
        reloadConfig()
    }

    /// Absolute path for a file name from the configuration; elogd resolves relative names
    /// against its working directory, which the app sets to the configuration directory.
    private func resolve(_ path: String, isDirectory: Bool) -> URL {
        let expanded = (path as NSString).expandingTildeInPath
        let hint: URL.DirectoryHint = isDirectory ? .isDirectory : .notDirectory
        if expanded.hasPrefix("/") {
            return URL(filePath: expanded, directoryHint: hint)
        }
        return configFileURL.deletingLastPathComponent().appending(path: expanded, directoryHint: hint)
    }

    var isActive: Bool { state == .running || state == .starting }

    // MARK: - Lifecycle

    init() {
        UserDefaults.standard.register(defaults: [DefaultsKey.startServerAtLaunch: true])
        if let path = UserDefaults.standard.string(forKey: DefaultsKey.configPath), !path.isEmpty {
            configFileURL = URL(filePath: path)
        } else {
            configFileURL = dataDirectory.appending(path: "elogd.cfg")
        }
        try? prepareDefaultDataDirectory()
        reloadConfig()
        terminateOrphanedServer()
        if UserDefaults.standard.bool(forKey: DefaultsKey.startServerAtLaunch) {
            start()
        }
    }

    func reloadConfig() {
        config = ElogConfig(contentsOf: configFileURL)
    }

    // MARK: - Commands

    func start() {
        guard process == nil else { return }

        do {
            if usesDefaultConfig {
                try prepareDefaultDataDirectory()
            }
            guard FileManager.default.fileExists(atPath: configFileURL.path(percentEncoded: false)) else {
                throw ServerError(String(localized: "Configuration file not found: \(configFileURL.path(percentEncoded: false))"))
            }
            guard let elogdURL else {
                throw ServerError(String(localized: "elogd is missing from the application bundle."))
            }
            reloadConfig()
            try launch(elogdURL)
        } catch {
            state = .failed(error.localizedDescription)
            // Startup errors also go to elogd.log; launch() may already have opened it.
            if logFile == nil {
                openLogFile()
            }
            appendLog("=== \(Date.now.formatted(date: .abbreviated, time: .standard)) : \(error.localizedDescription)\n")
            try? logFile?.close()
            logFile = nil
        }
    }

    func stop() {
        guard let process, state != .stopping else { return }
        state = .stopping
        process.terminate()

        // elogd exits right away on SIGTERM; force it if it is stuck.
        killTask = Task { [weak self] in
            try? await Task.sleep(for: .seconds(5))
            guard !Task.isCancelled, let self, let process = self.process, process.isRunning else { return }
            kill(process.processIdentifier, SIGKILL)
        }
    }

    func restart() {
        if process == nil {
            start()
        } else {
            restartAfterStop = true
            stop()
        }
    }

    /// Called when the app quits: the server must not outlive the menu bar app.
    func stopAndWait() {
        guard let process, process.isRunning else { return }
        process.terminate()
        let deadline = Date.now.addingTimeInterval(3)
        while process.isRunning && Date.now < deadline {
            usleep(50_000)
        }
        if process.isRunning {
            kill(process.processIdentifier, SIGKILL)
        }
    }

    func clearLog() {
        logText = ""
    }

    // MARK: - Process handling

    private func launch(_ elogdURL: URL) throws {
        let configPath = configFileURL.path(percentEncoded: false)
        var arguments = ["-c", configPath, "-f", pidFileURL.path(percentEncoded: false)]
        // An explicit "Resource Dir" in the configuration takes precedence over the bundled resources.
        if config.resourceDir == nil, let resources = bundledResourcesURL {
            arguments += ["-s", resources.path(percentEncoded: false)]
        }
        // options chosen in the settings; options the app cannot run elogd with are left out
        let options = DaemonOptions.load()
        arguments += options.arguments

        let process = Process()
        process.executableURL = elogdURL
        process.arguments = arguments
        // elogd resolves relative paths (e.g. "Logbook dir = logbooks") against its working directory.
        process.currentDirectoryURL = configFileURL.deletingLastPathComponent()

        // Apps launched from the Finder get a minimal PATH; elogd looks for ImageMagick there.
        var environment = ProcessInfo.processInfo.environment
        let path = environment["PATH"] ?? "/usr/bin:/bin:/usr/sbin:/sbin"
        environment["PATH"] = "/opt/homebrew/bin:/usr/local/bin:/opt/local/bin:" + path
        process.environment = environment

        let pipe = Pipe()
        process.standardOutput = pipe
        process.standardError = pipe
        process.standardInput = FileHandle.nullDevice

        pipe.fileHandleForReading.readabilityHandler = { [weak self] handle in
            let data = handle.availableData
            guard !data.isEmpty else {
                handle.readabilityHandler = nil
                return
            }
            let text = String(decoding: data, as: UTF8.self)
            Task { @MainActor in
                self?.handleOutput(text)
            }
        }

        process.terminationHandler = { [weak self] process in
            let status = process.terminationStatus
            let reason = process.terminationReason
            Task { @MainActor in
                self?.handleTermination(status: status, reason: reason)
            }
        }

        openLogFile()
        appendLog("\n=== \(Date.now.formatted(date: .abbreviated, time: .standard)) : elogd \(arguments.joined(separator: " "))\n")
        for rejected in options.rejectedArguments {
            appendLog(String(localized: "=== option ignored: \(rejected.option) (\(rejected.reason))") + "\n")
        }

        try process.run()
        self.process = process
        state = .starting
    }

    private func handleOutput(_ text: String) {
        appendLog(text)
        // Look at the end of the log rather than `text`, the message may arrive in two chunks.
        if state == .starting && logText.suffix(2_000).contains("erver listening on port") {
            state = .running
        }
    }

    private func handleTermination(status: Int32, reason: Process.TerminationReason) {
        let wasStopping = state == .stopping
        killTask?.cancel()
        killTask = nil
        process = nil
        try? logFile?.close()
        logFile = nil

        // elogd catches SIGTERM and exits normally, e.g. when stopped with `kill` from a terminal.
        if wasStopping || status == 0 || (reason == .uncaughtSignal && status == SIGTERM) {
            appendLog(String(localized: "=== elogd stopped") + "\n")
            state = .stopped
        } else {
            let lastLine = logText
                .split(whereSeparator: \.isNewline)
                .last { !$0.hasPrefix("===") }
                .map(String.init) ?? String(localized: "exit code \(status)")
            appendLog(String(localized: "=== elogd exited (code \(status))") + "\n")
            state = .failed(lastLine)
        }

        if restartAfterStop {
            restartAfterStop = false
            start()
        }
    }

    private func appendLog(_ text: String) {
        logText += text
        if logText.count > Self.maxLogLength {
            logText = String(logText.suffix(Self.maxLogLength / 2))
        }
        if let data = text.data(using: .utf8) {
            try? logFile?.write(contentsOf: data)
        }
    }

    private func openLogFile() {
        let fileManager = FileManager.default
        try? fileManager.createDirectory(at: logFileURL.deletingLastPathComponent(), withIntermediateDirectories: true)
        if !fileManager.fileExists(atPath: logFileURL.path(percentEncoded: false)) {
            fileManager.createFile(atPath: logFileURL.path(percentEncoded: false), contents: nil)
        }
        logFile = try? FileHandle(forWritingTo: logFileURL)
        _ = try? logFile?.seekToEnd()
    }

    /// Stops an elogd left running by a previous instance of the app that did not quit cleanly,
    /// otherwise the new server could not bind to its port.
    private func terminateOrphanedServer() {
        guard let text = try? String(contentsOf: pidFileURL, encoding: .utf8),
              let pid = pid_t(text.trimmingCharacters(in: .whitespacesAndNewlines)),
              pid > 0 else { return }

        var buffer = [UInt8](repeating: 0, count: Int(MAXPATHLEN))
        let length = proc_pidpath(pid, &buffer, UInt32(buffer.count))
        if length > 0,
           String(decoding: buffer.prefix(Int(length)), as: UTF8.self).hasSuffix("/elogd") {
            kill(pid, SIGTERM)
            usleep(300_000)
        }
        try? FileManager.default.removeItem(at: pidFileURL)
    }

    // MARK: - First launch

    /// Creates `~/Library/Application Support/ELOG` with the example configuration and demo logbook.
    private func prepareDefaultDataDirectory() throws {
        let fileManager = FileManager.default
        guard !fileManager.fileExists(atPath: defaultConfigURL.path(percentEncoded: false)),
              let resources = bundledResourcesURL else { return }

        let logbooks = dataDirectory.appending(path: "logbooks", directoryHint: .isDirectory)
        try fileManager.createDirectory(at: logbooks, withIntermediateDirectories: true)
        try fileManager.copyItem(at: resources.appending(path: "elogd.cfg.example"), to: defaultConfigURL)

        let demo = logbooks.appending(path: "demo")
        if !fileManager.fileExists(atPath: demo.path(percentEncoded: false)) {
            try? fileManager.copyItem(at: resources.appending(path: "logbooks/demo"), to: demo)
        }
    }
}

private struct ServerError: LocalizedError {
    let errorDescription: String?

    init(_ message: String) {
        errorDescription = message
    }
}
