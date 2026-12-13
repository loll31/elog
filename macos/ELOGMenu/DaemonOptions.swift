import Foundation

/// elogd command line options set in the app settings (see the option parsing in main() of elogd.cxx).
struct DaemonOptions: Equatable {
    /// UserDefaults keys, also used by @AppStorage in the settings.
    enum Key {
        static let verbosity = "elogdVerbosity"
        static let disableKeepAlive = "elogdDisableKeepAlive"
        static let allowShellCommands = "elogdAllowShellCommands"
        static let interface = "elogdInterface"
        static let extraArguments = "elogdExtraArguments"
    }

    /// `-v <n>`: 0 = normal, 1 = requested URLs, 2 = details, 3 = debug.
    var verbosity = 0
    /// `-k`: do not use HTTP keep-alive.
    var disableKeepAlive = false
    /// `-x`: allow the configuration to run shell commands ("Execute new", "Execute edit").
    var allowShellCommands = false
    /// `-n <interface>`: network interface to listen on, all interfaces if empty.
    var interface = ""
    /// Further options, written as on a command line.
    var extraArguments = ""

    static func load(from defaults: UserDefaults = .standard) -> DaemonOptions {
        DaemonOptions(
            verbosity: defaults.integer(forKey: Key.verbosity),
            disableKeepAlive: defaults.bool(forKey: Key.disableKeepAlive),
            allowShellCommands: defaults.bool(forKey: Key.allowShellCommands),
            interface: defaults.string(forKey: Key.interface) ?? "",
            extraArguments: defaults.string(forKey: Key.extraArguments) ?? ""
        )
    }

    /// Arguments added to the elogd command line.
    var arguments: [String] {
        var arguments: [String] = []
        if (1...3).contains(verbosity) {
            arguments += ["-v", String(verbosity)]
        }
        if disableKeepAlive {
            arguments.append("-k")
        }
        if allowShellCommands {
            arguments.append("-x")
        }
        let interface = interface.trimmingCharacters(in: .whitespaces)
        if !interface.isEmpty {
            arguments += ["-n", interface]
        }
        return arguments + Self.validate(Self.split(extraArguments)).accepted
    }

    /// Options of `extraArguments` that are not passed to elogd, with the reason.
    var rejectedArguments: [(option: String, reason: String)] {
        Self.validate(Self.split(extraArguments)).rejected
    }

    // MARK: - Parsing

    /// Splits a command line like a shell: blanks separate words, quotes and backslashes protect them.
    static func split(_ text: String) -> [String] {
        var words: [String] = []
        var current = ""
        var inWord = false
        var quote: Character?
        var escaped = false

        for character in text {
            if escaped {
                current.append(character)
                escaped = false
            } else if character == "\\" && quote != "'" {
                escaped = true
                inWord = true
            } else if let open = quote {
                if character == open {
                    quote = nil
                } else {
                    current.append(character)
                }
            } else if character == "\"" || character == "'" {
                quote = character
                inWord = true
            } else if character.isWhitespace {
                if inWord {
                    words.append(current)
                    current = ""
                    inWord = false
                }
            } else {
                current.append(character)
                inWord = true
            }
        }
        if inWord {
            words.append(current)
        }
        return words
    }

    /// Options that take a value (see the usage text of elogd).
    private static let optionsWithValue: Set<String> = ["-c", "-s", "-d", "-f", "-l", "-n", "-p", "-t", "-C"]

    /// Keeps the options elogd can run with under the app and rejects the others:
    /// options managed by the app, options that detach the server, and options that perform
    /// a single task (synchronization, cloning, ...) and exit.
    static func validate(_ words: [String]) -> (accepted: [String], rejected: [(option: String, reason: String)]) {
        var accepted: [String] = []
        var rejected: [(option: String, reason: String)] = []
        var index = 0

        while index < words.count {
            let word = words[index]
            // elogd only looks at the letter after "-" ("-foo" would be "-f"): only exact
            // option names are accepted, anything else falls through to "unknown option"
            let option = word
            var value: String?
            if optionsWithValue.contains(option), index + 1 < words.count {
                value = words[index + 1]
            } else if option == "-v", index + 1 < words.count, Int(words[index + 1]) != nil {
                value = words[index + 1]
            }
            let display = value.map { "\(word) \($0)" } ?? word
            index += value == nil ? 1 : 2

            switch option {
            case "-v", "-k", "-x", "-S", "-n":
                if optionsWithValue.contains(option) && value == nil {
                    rejected.append((display, String(localized: "a value is missing")))
                } else {
                    accepted.append(word)
                    if let value { accepted.append(value) }
                }
            case "-c", "-s", "-f":
                rejected.append((display, String(localized: "set by the app")))
            case "-p", "-d":
                // the app reads the port and the logbook directory from the configuration file
                rejected.append((display, String(localized: "set it in the configuration file (Port, Logbook dir)")))
            case "-D":
                rejected.append((display, String(localized: "the app could no longer control the server")))
            case "-m", "-M", "-C", "-t", "-T", "-h", "-l":
                rejected.append((display, String(localized: "performs a single task and exits")))
            default:
                rejected.append((display, String(localized: "unknown option")))
            }
        }
        return (accepted, rejected)
    }
}
