import Foundation

/// The few `[global]` settings of an elogd configuration file the menu bar app needs.
///
/// elogd matches option names case-insensitively, so keys are normalised to lowercase
/// with collapsed whitespace ("Logbook dir" == "logbook  Dir").
struct ElogConfig {
    /// elogd listens on port 80 when no `Port` is configured (see `DEFAULT_PORT` in elogd.h).
    static let defaultPort = 80

    private var global: [String: String] = [:]

    /// A missing or unreadable file gives elogd's defaults. Older configurations are often Latin-1.
    init(contentsOf url: URL) {
        let text = (try? String(contentsOf: url, encoding: .utf8))
            ?? (try? String(contentsOf: url, encoding: .isoLatin1))
            ?? ""
        self.init(text: text)
    }

    init(text: String) {
        var inGlobal = false
        for rawLine in text.components(separatedBy: .newlines) {
            let line = rawLine.trimmingCharacters(in: .whitespaces)
            if line.isEmpty || line.hasPrefix(";") || line.hasPrefix("#") {
                continue
            }
            if line.hasPrefix("[") {
                inGlobal = line.lowercased().hasPrefix("[global")
                continue
            }
            guard inGlobal, let equals = line.firstIndex(of: "=") else { continue }
            let key = Self.normalise(String(line[..<equals]))
            let value = line[line.index(after: equals)...].trimmingCharacters(in: .whitespaces)
            global[key] = value
        }
    }

    var port: Int { global["port"].flatMap(Int.init) ?? Self.defaultPort }

    var usesSSL: Bool { global["ssl"].flatMap(Int.init).map { $0 != 0 } ?? false }

    /// `URL` option: the public address of the server, if the user configured one.
    var publicURL: URL? { global["url"].flatMap(URL.init(string:)) }

    var resourceDir: String? { global["resource dir"] }

    var logbookDir: String? { global["logbook dir"] }

    /// Address to open in the browser.
    var serverURL: URL {
        if let publicURL { return publicURL }
        let scheme = usesSSL ? "https" : "http"
        return URL(string: "\(scheme)://localhost:\(port)/")!
    }

    private static func normalise(_ key: String) -> String {
        key.lowercased()
            .split(whereSeparator: \.isWhitespace)
            .joined(separator: " ")
    }
}
