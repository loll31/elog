"""MkDocs hook: put the ELOG version and release date on the PDF cover.

The version is read from src/elog-version.h, the release date from the
matching "Version x.y.z, released <date>" heading in ChangeLog.md. If
ChangeLog.md has no entry for the version yet, the cover says "unreleased"."""

import os
import re

from mkdocs.plugins import event_priority


def _read(path):
    try:
        return open(path, encoding="utf-8", errors="replace").read()
    except OSError:
        return ""


def elog_version(root):
    """Return (version, release date or None)."""
    m = re.search(r'#define\s+VERSION\s+"([^"]+)"',
                  _read(os.path.join(root, "src", "elog-version.h")))
    if not m:
        return None, None
    version = m.group(1)
    m = re.search(r"^#*\s*Version\s+" + re.escape(version) + r",\s*released\s+(.+?)\s*$",
                  _read(os.path.join(root, "ChangeLog.md")), re.M)
    return version, m.group(1) if m else None


# run before the to-pdf plugin reads its options in its own on_config
@event_priority(100)
def on_config(config):
    root = os.path.dirname(os.path.dirname(os.path.abspath(config["config_file_path"])))
    version, date = elog_version(root)
    if not version:
        return config
    subtitle = "Version %s, %s" % (version, "released " + date if date else "unreleased")

    plugin = config["plugins"].get("to-pdf")
    if plugin is not None and not plugin.config.get("cover_subtitle"):
        plugin.config["cover_subtitle"] = subtitle
    config["extra"]["elog_version"] = subtitle
    return config
