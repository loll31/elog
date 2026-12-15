import SwiftUI

/// "About ELOG": versions of the original ELOG and of this version, with links and a summary
/// of the changes.
struct AboutView: View {
    private let info = BuildInfo.current

    private var appVersion: String {
        Bundle.main.object(forInfoDictionaryKey: "CFBundleShortVersionString") as? String ?? "?"
    }

    var body: some View {
        VStack(spacing: 14) {
            VStack(spacing: 4) {
                Image(systemName: "book.closed.fill")
                    .font(.system(size: 44))
                    .foregroundStyle(.tint)
                Text(verbatim: "ELOG")
                    .font(.title.bold())
                Text("Version \(info.version ?? info.elogVersion ?? appVersion)")
                    .foregroundStyle(.secondary)
            }

            GroupBox {
                VStack(alignment: .leading, spacing: 6) {
                    linkRow("Repository", info.upstreamURL?.absoluteString, info.upstreamURL)
                    linkRow("Based on", commitText(info.upstreamCommit, info.upstreamDate),
                            BuildInfo.commitURL(info.upstreamURL, info.upstreamCommit))
                    Text(verbatim: "© Stefan Ritt, Paul Scherrer Institut — GNU GPL v3")
                        .font(.caption)
                        .foregroundStyle(.secondary)
                }
                .frame(maxWidth: .infinity, alignment: .leading)
            } label: {
                Text("Original ELOG")
            }

            GroupBox {
                VStack(alignment: .leading, spacing: 6) {
                    linkRow("Repository", info.forkURL?.absoluteString, info.forkURL)
                    linkRow(info.forkRefIsTag ? "Tag" : "Branch", info.forkRef,
                            BuildInfo.refURL(info.forkURL, info.forkRef, isTag: info.forkRefIsTag))
                    linkRow("Commit", commitText(info.forkCommit, info.forkDate),
                            BuildInfo.commitURL(info.forkURL, info.forkCommit))
                    if info.isModified {
                        Text("Built with changes that are not committed.")
                            .font(.caption)
                            .foregroundStyle(.orange)
                    }
                    if let count = info.changeCount {
                        Text("\(count) changes since the original version")
                            .font(.caption)
                            .foregroundStyle(.secondary)
                    }
                    Text(verbatim: "© Loll31 — GNU GPL v3")
                        .font(.caption)
                        .foregroundStyle(.secondary)
                }
                .frame(maxWidth: .infinity, alignment: .leading)
            } label: {
                Text("This Version")
            }

            GroupBox {
                VStack(alignment: .leading, spacing: 4) {
                    ForEach(Self.changes.indices, id: \.self) { index in
                        Label {
                            Text(Self.changes[index])
                        } icon: {
                            Image(systemName: "checkmark.circle")
                                .foregroundStyle(.tint)
                        }
                    }
                    if let readme = info.readmeURL {
                        Link("Full description (README)", destination: readme)
                            .padding(.top, 4)
                    }
                }
                .frame(maxWidth: .infinity, alignment: .leading)
            } label: {
                Text("Changes")
            }
        }
        .padding(20)
        .frame(width: 480)
        .fixedSize(horizontal: false, vertical: true)
    }

    /// Main changes compared with the original ELOG (details in the README).
    private static let changes: [LocalizedStringResource] = [
        "Menu bar app for macOS: start, stop, server log, settings",
        "Version history of the entries: compare, restore, deleted entries",
        "HTTPS settings and self-signed certificate generation",
        "Configurable certificate files (SSL certificate, SSL key, SSL chain)",
        "LDAP, Kerberos and PAM authentication on macOS",
        "Fix of a crash in the Kerberos authentication",
        "elogd command line options in the settings",
    ]

    private func commitText(_ commit: String?, _ date: String?) -> String? {
        guard commit != nil else { return nil }
        return [BuildInfo.short(commit), date].compactMap { $0 }.joined(separator: ", ")
    }

    @ViewBuilder
    private func linkRow(_ title: LocalizedStringKey, _ text: String?, _ url: URL?) -> some View {
        LabeledContent(title) {
            if let text, let url {
                Link(text, destination: url)
                    .lineLimit(1)
                    .truncationMode(.middle)
            } else {
                Text(text ?? String(localized: "unknown"))
                    .foregroundStyle(.secondary)
            }
        }
    }
}
