# Help page generator

Creates the help pages `resources/eloghelp_<language>.html`, which elogd
shows for the "Help" menu command.

- `template.html`: layout of the page, the same for all languages
- `texts/<code>.json`: the texts of one language, with the same keys,
  HTML tags and links as `texts/en.json`
- button names like "New" or "Reply" are taken from
  `resources/eloglang.<language>`, so the help uses the words of the buttons

After a change, run in the source directory

    python3 helpgen/make_help.py

or `cmake --build build --target helppages`. The script checks all
translations against `en.json` and writes nothing if one is incomplete.
The pages are pure ASCII with HTML entities, so they work with any
`Charset` set in elogd.cfg.

To add a language, create `texts/<code>.json` from `en.json` and add the
language to `LANGUAGES` in `make_help.py`.
