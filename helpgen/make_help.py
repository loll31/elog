#!/usr/bin/env python3
"""
Generate the help pages resources/eloghelp_<language>.html

The layout of all help pages is in template.html, the texts of each language
in texts/<code>.json, and the names of the menu buttons are taken from
resources/eloglang.<language>, so the help uses the same words as the buttons.

To change a help page, edit the template or the texts and run

    python3 helpgen/make_help.py

or "make helppages" in the build directory. Every language must have the same keys
as texts/en.json, with the same HTML tags and links; the script reports
differences and writes nothing if there are any.

The pages are written in pure ASCII, all other characters as numeric HTML
entities, so they are displayed correctly with any "Charset" of elogd.
"""

import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
RESOURCES = os.path.join(HERE, "..", "resources")

# help file name -> (texts/<code>.json, eloglang file for the button names)
LANGUAGES = {
    "english": ("en", None),
    "brazilian": ("pt-BR", "brazilian"),
    "czech": ("cs", "czech"),
    "danish": ("da", "danish"),
    "dutch": ("nl", "dutch"),
    "french": ("fr", "french"),
    "german": ("de", "german"),
    "indonesia": ("id", "indonesia"),
    "italian": ("it", "italian"),
    "japanese": ("ja", "japanese"),
    "polish": ("pl", "polish"),
    "slovak": ("sk", "slovak"),
    "spanish": ("es", "spanish"),
    "swedish": ("sv", "swedish"),
    "turkish": ("tr", "turkish"),
    "zh_CN-GB2312": ("zh", "zh_CN-UTF8"),
    "zh_CN-UTF8": ("zh", "zh_CN-UTF8"),
}

# button names used by the template as {{b_<name>}}
BUTTONS = ["New", "Edit", "Reply", "Duplicate", "Find", "Select", "List",
           "Full", "Summary", "Threaded", "Preview", "Upload"]

# encodings of the eloglang files, tried in this order
ENCODINGS = {"turkish": ["iso-8859-9"], "japanese": ["shift_jis", "euc-jp"]}
DEFAULT_ENCODINGS = ["utf-8", "latin-1"]


def read_buttons(langfile):
    data = open(os.path.join(RESOURCES, "eloglang." + langfile), "rb").read()
    for enc in ENCODINGS.get(langfile, DEFAULT_ENCODINGS):
        try:
            text = data.decode(enc)
            break
        except UnicodeDecodeError:
            pass
    else:
        sys.exit("Cannot decode eloglang." + langfile)

    names = {}
    for line in text.splitlines():
        if "=" in line and not line.lstrip().startswith("#"):
            key, value = line.split("=", 1)
            key = key.strip()
            if key in BUTTONS and key not in names and value.strip():
                names[key] = value.strip()
    return names


def markup(s):
    """HTML tags and placeholders of a text, which must not change in a translation"""
    return sorted(re.findall(r"<[^>]+>|\{\{\w+\}\}", s))


def html_text(s):
    s = s.replace("&nbsp;", " ")
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def main():
    template = open(os.path.join(HERE, "template.html"), encoding="ascii").read()
    english = json.load(open(os.path.join(HERE, "texts", "en.json"), encoding="utf-8"))

    pages = {}
    errors = []
    for name, (code, langfile) in LANGUAGES.items():
        texts = json.load(open(os.path.join(HERE, "texts", code + ".json"), encoding="utf-8"))
        for key in english:
            if key not in texts:
                errors.append(f"{code}.json: missing key \"{key}\"")
            elif markup(texts[key]) != markup(english[key]):
                errors.append(f"{code}.json: tags or links in \"{key}\" differ from en.json")
        for key in texts:
            if key not in english:
                errors.append(f"{code}.json: unknown key \"{key}\"")
        if errors:
            continue

        buttons = {b: b for b in BUTTONS}
        if langfile:
            buttons.update(read_buttons(langfile))
        values = dict(texts)
        for b, label in buttons.items():
            values["b_" + b] = html_text(label)

        page = template
        for _ in range(2):  # texts may contain button placeholders
            page = re.sub(r"\{\{(\w+)\}\}", lambda m: values[m.group(1)], page)
        pages[name] = page.encode("ascii", "xmlcharrefreplace").decode("ascii")

    if errors:
        print("\n".join(errors))
        sys.exit("No help pages written")

    for name, page in pages.items():
        with open(os.path.join(RESOURCES, "eloghelp_" + name + ".html"), "w",
                  encoding="ascii", newline="\n") as f:
            f.write(page)
    print(f"Wrote {len(pages)} help pages to resources/")


if __name__ == "__main__":
    main()
