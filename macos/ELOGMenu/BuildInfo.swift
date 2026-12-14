import Foundation

/// Versions recorded by build-elogd.sh in BuildInfo.plist: the original ELOG commit this build
/// is based on and the commit of the repository it was built from.
struct BuildInfo {
    static let current = BuildInfo(bundle: .main)

    private let values: [String: String]

    init(bundle: Bundle) {
        guard let url = bundle.url(forResource: "BuildInfo", withExtension: "plist"),
              let dictionary = NSDictionary(contentsOf: url) as? [String: String] else {
            values = [:]
            return
        }
        values = dictionary
    }

    var elogVersion: String? { values["ELOGVersion"] }

    /// Version of this build, for example 3.1.6-38db190b_1 (see tools/elog-version.sh).
    var version: String? { values["Version"] }

    // MARK: Original ELOG

    var upstreamURL: URL? { values["UpstreamURL"].flatMap(URL.init(string:)) }
    var upstreamCommit: String? { values["UpstreamCommit"] }
    var upstreamDate: String? { values["UpstreamDate"] }

    /// Commits of this version that are not in the original ELOG.
    var changeCount: Int? { values["ChangeCount"].flatMap(Int.init) }

    // MARK: This version

    var forkURL: URL? { values["ForkURL"].flatMap(URL.init(string:)) }
    /// Branch, or tag when the app was built from a release tag.
    var forkRef: String? { values["ForkRef"] }
    var forkRefIsTag: Bool { values["ForkRefType"] == "tag" }
    var forkCommit: String? { values["ForkCommit"] }
    var forkDate: String? { values["ForkDate"] }

    /// The app was built with changes that were not committed.
    var isModified: Bool { values["ForkModified"] == "1" }

    // MARK: Links (GitHub and Gitea use the same commit URLs, branch URLs differ)

    static func commitURL(_ repository: URL?, _ commit: String?) -> URL? {
        guard let repository, let commit else { return nil }
        return repository.appending(path: "commit/\(commit)")
    }

    static func refURL(_ repository: URL?, _ ref: String?, isTag: Bool) -> URL? {
        guard let repository, let ref else { return nil }
        if repository.host()?.hasSuffix("github.com") == true {
            return repository.appending(path: "tree/\(ref)")
        }
        return repository.appending(path: isTag ? "src/tag/\(ref)" : "src/branch/\(ref)")
    }

    /// README of the macOS app in the branch or tag this version was built from.
    var readmeURL: URL? {
        guard let forkURL, let forkRef else { return nil }
        if forkURL.host()?.hasSuffix("github.com") == true {
            return forkURL.appending(path: "blob/\(forkRef)/macos/README.md")
        }
        return forkURL.appending(path: "src/\(forkRefIsTag ? "tag" : "branch")/\(forkRef)/macos/README.md")
    }

    static func short(_ commit: String?) -> String {
        String((commit ?? "").prefix(8))
    }
}
