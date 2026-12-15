# Releasing a new ELOG version

The steps below use version 3.2.0 as an example. `build` is the build
directory, created with `cmake -S . -B build`.

## 1. Update version and documentation (Mac)

- Describe new configuration options on the matching
  `mkdocs/docs/config-*.md` page. The A–Z index is created automatically.
- Set the new version in these files:
  - `src/elog-version.h`: `#define VERSION "3.2.0"`
  - `mkdocs/docs/index.md`: "Current version"
  - `mkdocs/docs/download_info.md`: the current version, and the package
    names in "Building all packages on macOS"
  - `man/elog.1` and `man/elogd.8`: version and date in the `.TH` line
- In `ChangeLog.md`, check that all changes are listed, and replace
  "not yet released" by the release date, for example
  `## Version 3.2.0, released March 2nd, 2027`. The cover of the PDF
  manual takes the date from there.

## 2. Language files and help pages (Mac)

```bash
cmake --build build --target loc
```

- This adds new strings to all `resources/eloglang.*` files and removes
  unused ones. Translate the new strings in `eloglang.german` and
  `eloglang.german_UTF8`.
- If the help page or the names of buttons changed, edit
  `helpgen/template.html` and `helpgen/texts/*.json` (see
  `helpgen/README.md`), then:

```bash
cmake --build build --target helppages
```

## 3. Build and test (Mac)

```bash
cmake --build build
```

- The build must not show any warnings.
- Run the automatic checks of login, import, upload and the protection
  against script injection. They start their own elogd on a free port
  and must end with `"passed"`:

```bash
python3 tests/security_server.py build
```

- Start the new elogd with a test configuration and click through:
  list, new entry with attachments, edit, reply, find, the date picker,
  the configuration page, and the help page.
- `build/elog` must still be able to submit an entry.

## 4. Documentation (Mac)

```bash
cmake --build build --target docs
```

- Check `mkdocs/site/index.html` and `mkdocs/site/pdf/document.pdf`.
  MkDocs must not report any warnings.

## 5. Packages (Mac)

```bash
cmake --build build --target dist
```

- This creates the source archive, the Windows installer and the RPM and
  Debian packages for x86_64 and aarch64 in `build/dist` (see
  "Building all packages on macOS" in `mkdocs/docs/download_info.md`).
- Install one of the packages in a Linux VM and check that elogd starts.

## 6. Commit and push (Mac)

```bash
git commit -a -m "Release 3.2.0"
```

```bash
git tag -a v3.2.0 -m "Release 3.2.0"
```

```bash
git push && git push --tags
```

- Merge master into the develop branch.

## 7. Update the demo server elog.psi.ch

elogd runs there from the checkout, as `~ritt/elog/build/elogd -D -c
/srv/elogs/elogd.cfg`, with its files in `/srv/elogs`. The build
directory needs `-DELOG_SERVER_DIR=/srv/elogs` once (the second command
below); cmake remembers it and all other options of the build directory.

```bash
cd ~ritt/elog && git pull && git submodule update
```

```bash
cmake -S . -B build -DELOG_SERVER_DIR=/srv/elogs
```

```bash
cd build
```

```bash
make
```

```bash
make docs
```

```bash
sudo make install-server
```

```bash
sudo systemctl restart elogd
```

- `make install-server` copies only `scripts/`, `resources/` and `themes/`
  into `/srv/elogs`. Configuration, logbooks and password files stay as
  they are. Don't use a plain `make install` there: it would install its
  own `elogd.service` for `/usr/local/elog` and restart elogd with it.
- Files that were removed from the repository stay in `/srv/elogs`; they
  do no harm.
- `make docs` updates the documentation at https://elog.psi.ch/elog/:
  Apache serves `~ritt/elog/mkdocs/site` there (`Alias /elog
  /home/ritt/elog/mkdocs/site`). MkDocs empties that directory before
  it builds the pages, so other files under https://elog.psi.ch/elog/
  need their own `Alias`, like `Alias /elog/download
  /home/ritt/html/elog/download`. This also holds for the talks linked
  from the start page (https://elog.psi.ch/elog/talks/). It needs MkDocs
  with the Material theme and the to-pdf plugin, see `cmake/docs.cmake`.
- Check https://elog.psi.ch/elogs/ and the version on the help page, and
  https://elog.psi.ch/elog/ and its PDF.

## 8. Publish

Releases are published at https://gitea.psi.ch/ritt/elog/releases:

- Open "New Release", choose the tag `v3.2.0` pushed in step 6, use
  "ELOG 3.2.0" as title and the section of the new version from
  `ChangeLog.md` as description.
- Attach all files from `build/dist`: the source archive, the Windows
  installer and the RPM and Debian packages.
- Check that the files can be downloaded from the release page.
- Announce the new version in the forum.

Older versions are at https://elog.psi.ch/elog/download/ (packages in
`RPMS/`, Windows installers in `windows/`). New versions are no longer
put there.
