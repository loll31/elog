# Themes

Themes are layout and color schemes which determine the look and feel of
a logbook (sometimes called *"skins"*). A theme consists of a set of
images and icons, which are used for example for the title banner and
the browse buttons, and a Cascading Style Sheet (CSS), which defines
the colors, fonts and spacing of the ELOG pages.

Each theme resides in a separate subdirectory of the **`themes`**
directory in the resource directory and is selected with the
**`Theme = <dir>`** option in the configuration file. If this option is
missing, the theme **`default`** is used. The default theme contains
these files:

- **`elog.css`** - the main style sheet, which is always used
- **`compact.css`**, **`tiny.css`** - additional style sheets for a
  more compact layout, which can be selected with the
  **`CSS = <filename>`** option
- **`*.png`**, **`favicon.ico`** - images like the ELOG logo
  (**`elog.png`**), buttons and the browser icon
- **`elog.svg`** - the source of the logo **`elog.png`** (92 x 31
  pixels), which can be edited and rendered again for an own theme
- **`icons/`** - images for attribute icons and emoticons
- **`icons/svg/`** - SVG icons which elogd puts inline into the pages
  for menu commands, buttons and the editor toolbar (see
  **`Menu icons = 0|1`**)

When a browser requests an image or a style sheet, elogd first looks
for it in the resource directory and then in the theme directory. SVG
icons which are missing in a theme are taken from the default theme.

Each theme can contain several style sheets. The file **`elog.css`** is
always loaded, and an additional style sheet selected with the
**`CSS = <filename>`** option can overwrite its settings. This is the
recommended way to change colors and fonts; **`elog.css`** itself
should not be modified.

A default theme is contained in the distribution. If new themes are
developed by users, they can be sent back to the author, to be included
in future releases.

To change colors and fonts, the source of an ELOG page can be examined.
All elements use CSS classes which are specified in the
**`class="<name>"`** statements. These classes can be found in the
**`.../themes/default/elog.css`** file. For a description of all CSS
properties, please consult for example the
[W3C](https://www.w3.org/Style/CSS/) consortium.

If a CSS file is edited, most browsers require a "reload" to refresh
the modified file. The elogd daemon does not have to be restarted after
a change in a CSS file.

These two images display the same logbook entry using different themes:

![](img/theme1.jpg)![](img/theme2.jpg)

---

[Back to the overview](config.md)
