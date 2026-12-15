"""MkDocs hook: generate config-az.md, an alphabetical index of all
elogd.cfg options described on the config-*.md pages.

An option is a heading whose text starts with a code span, like
### `Thumbnail size = <size>`. The anchors are computed the same way as by the
"toc" Markdown extension, so the index always matches the pages without any
manual maintenance. Run automatically by "mkdocs build" ("make docs")."""

import html
import os
import re

from markdown.extensions.toc import slugify, unique
from mkdocs.structure.files import File

INDEX = "config-az.md"
HEADING = re.compile(r"^(#{1,6})\s+(.*?)\s*#*\s*$")
CODE = re.compile(r"`([^`]+)`")


def _title(text):
    m = re.search(r"^#\s+(.+)$", text, re.M)
    return m.group(1).strip() if m else ""


def _options(path):
    """Return (page title, [(syntax, anchor), ...]) for one page."""
    text = open(path, encoding="utf-8").read()
    used, out, fence = set(), [], False
    for line in text.split("\n"):
        if line.lstrip().startswith("```"):
            fence = not fence
            continue
        m = None if fence else HEADING.match(line)
        if not m:
            continue
        heading = m.group(2)
        # text of the heading as the toc extension sees it: markup removed
        plain = html.unescape(re.sub(r"[`*]", "", heading))
        anchor = unique(slugify(plain, "-"), used)
        if heading.startswith("`") and len(m.group(1)) >= 2:
            for syntax in CODE.findall(heading):
                out.append((syntax.strip(), anchor))
    return _title(text), out


def on_files(files, config):
    docs = config["docs_dir"]
    entries = []
    for name in sorted(os.listdir(docs)):
        if name.startswith("config-") and name.endswith(".md") and name != INDEX:
            title, options = _options(os.path.join(docs, name))
            for syntax, anchor in options:
                entries.append((syntax, name, anchor, title))

    key = lambda e: (e[0].lower(), e[3])
    entries.sort(key=key)

    lines = ["# Option index A–Z", "",
             "All options of **`elogd.cfg`** in alphabetical order. Click an",
             "option to jump to its description. This page is created",
             "automatically from the option pages.", ""]
    letters = sorted({e[0][0].upper() for e in entries})
    lines += [" · ".join("[%s](#%s)" % (c, c.lower()) for c in letters), ""]
    letter = None
    for syntax, page, anchor, title in entries:
        c = syntax[0].upper()
        if c != letter:
            letter = c
            lines += ["", "## %s" % c, ""]
        lines.append("- [`%s`](%s#%s) – %s" % (syntax, page, anchor, title))
    lines += ["", "---", "", "[Back to the overview](config.md)", ""]

    files.append(File.generated(config, INDEX, content="\n".join(lines)))
    return files
