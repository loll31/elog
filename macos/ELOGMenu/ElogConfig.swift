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

    /// `SSL certificate` / `SSL key`: certificate files, absolute or relative to the configuration directory.
    var sslCertificate: String? { global["ssl certificate"].flatMap { $0.isEmpty ? nil : $0 } }

    var sslKey: String? { global["ssl key"].flatMap { $0.isEmpty ? nil : $0 } }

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

    // MARK: - Writing

    /// Sets (or removes, for `nil`) options of the `[global]` section of a configuration file.
    /// Everything else in the file — comments, other sections, encoding, line ends — is kept.
    static func setGlobalOptions(_ options: KeyValuePairs<String, String?>, in url: URL) throws {
        let data = try Data(contentsOf: url)
        let encoding: String.Encoding = String(data: data, encoding: .utf8) != nil ? .utf8 : .isoLatin1
        guard let text = String(data: data, encoding: encoding) else {
            throw CocoaError(.fileReadInapplicableStringEncoding)
        }
        let updated = settingGlobalOptions(options, in: text)
        guard let newData = updated.data(using: encoding) else {
            throw CocoaError(.fileWriteInapplicableStringEncoding)
        }
        try newData.write(to: url, options: .atomic)
    }

    /// Text version of `setGlobalOptions(_:in:)`. Existing lines are replaced in place,
    /// new options are added right after the `[global]` header, which is created if missing.
    static func settingGlobalOptions(_ options: KeyValuePairs<String, String?>, in text: String) -> String {
        let eol = text.contains("\r\n") ? "\r\n" : "\n"
        var lines = text.components(separatedBy: eol)
        var pending = options.map { (key: $0.key, normalised: normalise($0.key), value: $0.value) }

        guard let header = lines.firstIndex(where: {
            $0.trimmingCharacters(in: .whitespaces).lowercased() == "[global]"
        }) else {
            let added = pending.compactMap { option in option.value.map { "\(option.key) = \($0)" } }
            return (["[global]"] + added + [""]).joined(separator: eol) + eol + text
        }

        var index = header + 1
        while index < lines.count && !lines[index].trimmingCharacters(in: .whitespaces).hasPrefix("[") {
            let line = lines[index].trimmingCharacters(in: .whitespaces)
            if !line.hasPrefix(";"), !line.hasPrefix("#"), let equals = line.firstIndex(of: "="),
               let position = pending.firstIndex(where: { $0.normalised == normalise(String(line[..<equals])) }) {
                let option = pending.remove(at: position)
                if let value = option.value {
                    lines[index] = "\(option.key) = \(value)"
                } else {
                    lines.remove(at: index)
                    continue
                }
            }
            index += 1
        }

        let added = pending.compactMap { option in option.value.map { "\(option.key) = \($0)" } }
        lines.insert(contentsOf: added, at: header + 1)
        return lines.joined(separator: eol)
    }
}
