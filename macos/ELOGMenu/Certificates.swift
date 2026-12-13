import Foundation

/// Self-signed certificates for elogd's HTTPS mode, using the tools shipped with macOS
/// (`/usr/bin/openssl` is LibreSSL, `/usr/bin/security` manages the keychain).
enum Certificates {
    struct Info: Equatable {
        let subject: String
        let expiry: Date?

        var isExpired: Bool { expiry.map { $0 < .now } ?? false }
    }

    struct ToolError: LocalizedError {
        let errorDescription: String?
    }

    /// Subject and expiry date of a PEM certificate, or nil if it cannot be read.
    static func info(of url: URL) async -> Info? {
        guard let output = try? await run("/usr/bin/openssl", [
            "x509", "-noout", "-subject", "-enddate", "-nameopt", "oneline", "-in", url.path(percentEncoded: false),
        ]) else { return nil }

        var subject = "", expiry: Date?
        for line in output.split(whereSeparator: \.isNewline) {
            if line.hasPrefix("subject=") {
                subject = line.dropFirst("subject=".count).trimmingCharacters(in: .whitespaces)
            } else if line.hasPrefix("notAfter=") {
                expiry = parseDate(String(line.dropFirst("notAfter=".count)))
            }
        }
        return Info(subject: subject, expiry: expiry)
    }

    /// Creates a self-signed certificate valid for this Mac ("localhost", its host name and
    /// loopback addresses). It follows Apple's requirements for TLS server certificates:
    /// RSA 2048, SHA-256, subject alternative names, serverAuth usage, at most 825 days.
    static func generateSelfSigned(certificate: URL, key: URL) async throws {
        var names = ["DNS:localhost", "IP:127.0.0.1", "IP:::1"]
        let hostName = ProcessInfo.processInfo.hostName
        if !hostName.isEmpty, hostName != "localhost", !hostName.contains(":") {
            names.append("DNS:\(hostName)")
        }

        try FileManager.default.createDirectory(at: certificate.deletingLastPathComponent(),
                                                withIntermediateDirectories: true)
        _ = try await run("/usr/bin/openssl", [
            "req", "-x509", "-newkey", "rsa:2048", "-sha256", "-days", "825", "-nodes",
            "-keyout", key.path(percentEncoded: false), "-out", certificate.path(percentEncoded: false),
            "-subj", "/CN=\(hostName.isEmpty ? "localhost" : hostName)/O=ELOG",
            "-addext", "subjectAltName=\(names.joined(separator: ","))",
            "-addext", "extendedKeyUsage=serverAuth",
            "-addext", "basicConstraints=critical,CA:FALSE",
        ])
        // the key is not encrypted (elogd runs unattended): only the user may read it
        try FileManager.default.setAttributes([.posixPermissions: 0o600], ofItemAtPath: key.path(percentEncoded: false))
    }

    /// Marks the certificate as trusted for TLS in the login keychain, so that Safari and
    /// Chrome accept it. macOS asks the user to confirm with their password.
    static func trust(_ certificate: URL) async throws {
        let keychain = URL.libraryDirectory.appending(path: "Keychains/login.keychain-db")
        _ = try await run("/usr/bin/security", [
            "add-trusted-cert", "-r", "trustRoot", "-p", "ssl",
            "-k", keychain.path(percentEncoded: false), certificate.path(percentEncoded: false),
        ])
    }

    // MARK: - Helpers

    /// Runs a command line tool and returns its standard output; throws with its error output.
    private static func run(_ tool: String, _ arguments: [String]) async throws -> String {
        try await withCheckedThrowingContinuation { continuation in
            let process = Process()
            process.executableURL = URL(filePath: tool)
            process.arguments = arguments
            let output = Pipe(), errors = Pipe()
            process.standardOutput = output
            process.standardError = errors
            process.standardInput = FileHandle.nullDevice
            process.terminationHandler = { process in
                let out = String(decoding: output.fileHandleForReading.readDataToEndOfFile(), as: UTF8.self)
                let err = String(decoding: errors.fileHandleForReading.readDataToEndOfFile(), as: UTF8.self)
                if process.terminationStatus == 0 {
                    continuation.resume(returning: out)
                } else {
                    let message = err.trimmingCharacters(in: .whitespacesAndNewlines)
                    continuation.resume(throwing: ToolError(
                        errorDescription: message.isEmpty ? "\(tool) (\(process.terminationStatus))" : message))
                }
            }
            do {
                try process.run()
            } catch {
                continuation.resume(throwing: error)
            }
        }
    }

    /// Parses OpenSSL dates such as "Dec 13 11:05:46 2027 GMT" (the day may be space-padded).
    private static func parseDate(_ text: String) -> Date? {
        let formatter = DateFormatter()
        formatter.locale = Locale(identifier: "en_US_POSIX")
        formatter.dateFormat = "MMM d HH:mm:ss yyyy zzz"
        let compact = text.split(separator: " ", omittingEmptySubsequences: true).joined(separator: " ")
        return formatter.date(from: compact)
    }
}
