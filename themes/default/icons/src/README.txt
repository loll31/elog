Vector sources of the attribute icons (iconN.gif / iconN.png) and of the
smileys (smile.png, wink.png, ...) in the parent directory.

Each icon is rendered to a 20x20 PNG with full alpha, plus a 40x40 <name>@2x.png
for high-DPI (Retina) screens. The GIF versions are made from the 20x20 PNG by
blending soft edges onto white and cutting transparency at 50% alpha.

elogd adds srcset="<name>@2x.png 2x" to an icon (and to the logo elog.png) only
if the theme contains such a file, so custom icons without one are unaffected.
