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

    // MARK: Original ELOG

    var upstreamURL: URL? { values["UpstreamURL"].flatMap(URL.init(string:)) }
    var upstreamCommit: String? { values["UpstreamCommit"] }
    var upstreamDate: String? { values["UpstreamDate"] }

    /// Commits of this version that are not in the original ELOG.
    var changeCount: Int? { values["ChangeCount"].flatMap(Int.init) }

    // MARK: This version

    var forkURL: URL? { values["ForkURL"].flatMap(URL.init(string:)) }
    var forkBranch: String? { values["ForkBranch"] }
    var forkCommit: String? { values["ForkCommit"] }
    var forkDate: String? { values["ForkDate"] }

    /// The app was built with changes that were not committed.
    var isModified: Bool { values["ForkModified"] == "1" }

    // MARK: Links (GitHub and Gitea use the same commit URLs, branch URLs differ)

    static func commitURL(_ repository: URL?, _ commit: String?) -> URL? {
        guard let repository, let commit else { return nil }
        return repository.appending(path: "commit/\(commit)")
    }

    static func branchURL(_ repository: URL?, _ branch: String?) -> URL? {
        guard let repository, let branch else { return nil }
        let isGitHub = repository.host()?.hasSuffix("github.com") == true
        return repository.appending(path: isGitHub ? "tree/\(branch)" : "src/branch/\(branch)")
    }

    /// README of the macOS app in the branch this version was built from.
    var readmeURL: URL? {
        guard let forkURL, let forkBranch else { return nil }
        let isGitHub = forkURL.host()?.hasSuffix("github.com") == true
        return forkURL.appending(path: isGitHub ? "blob/\(forkBranch)/macos/README.md"
                                                : "src/branch/\(forkBranch)/macos/README.md")
    }

    static func short(_ commit: String?) -> String {
        String((commit ?? "").prefix(8))
    }
}
