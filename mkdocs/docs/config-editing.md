# Entries, editing and attachments

These options control how entries are written, submitted and edited,
and how attachments are handled.

## Text and editor

These options select the text encodings an entry can use and set up
the editor in which the entry text is written.

### `Show text = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

This flag controls whether logbook entries contain a body text. If an
installation only requires attributes, this flag can be set to **0**.

### `Allowed encoding = <n>`

*Section:* logbook or `[global]` · *Default:* `13` (`15` if `Default encoding = 0`)

This option defines which encodings can be chosen for new entries.
**`<n>`** is the sum of the following flags:

- 1: plain text
- 2: ELCode
- 4: HTML
- 8: Markdown

To allow only plain text and HTML, for example, set **`<n>`** to 5. If
more than one encoding is allowed, the edit form shows radio buttons to
switch between them. The default allows plain text, HTML and Markdown.
ELCode is only offered for new entries if it is enabled explicitly with
this option or with `Default encoding = 0`. Existing entries always keep
their encoding when they are edited, even if that encoding is not
allowed for new entries.

```text
Allowed encoding = 5
```

!!! warning
    Allowing HTML encoding can be a security risk, since an entry may
    contain malicious scripting code. It should therefore only be allowed
    for installations where it is really needed and which have no public
    write access.

### `Default encoding = 0|1|2|3`

*Section:* logbook or `[global]` · *Default:* the first allowed of HTML, Markdown, ELCode, plain

This specifies the default encoding for new entries: **0** for
[ELCode](http://elog.psi.ch/elog/elcode_en.html), **1** for plain text,
**2** for HTML and **3** for Markdown. The value is only used if the
encoding is also permitted by **`Allowed encoding`**. Without this option,
HTML is used, which opens the built-in HTML editor (CKEditor 5). If this
editor is not wanted, or if people are concerned about cross-site
scripting, the default encoding should be set to **1** or **3**.

```text
Default encoding = 3
```

### `Allow HTML = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

This flag allows or denies the use of HTML in attribute values. If it
is **1**, attribute values containing HTML tags are displayed as HTML;
values containing scripting code are always shown as plain text.

!!! warning
    Allowing HTML can be a security risk, since an entry may contain
    malicious code. It should therefore only be allowed for
    installations where it is really needed and which have no public
    write access.

### `Markdown line breaks = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

This flag controls how line breaks in entries with Markdown encoding
are displayed. With **1**, every line break in the text is also a line
break in the displayed entry, so the entry looks as it was typed. With
**0**, standard Markdown rules apply: consecutive lines are joined into
one paragraph, and a line break must be forced by ending a line with two
spaces, while paragraphs are separated by an empty line. The Markdown
help page shown in the edit form follows this setting.

```text
Markdown line breaks = 0
```

### `Enable Smileys = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

In entries with ELCode encoding, certain sequences such as **:-)** are
automatically converted into small "smiley" images. If this behavior is
not wanted, it can be turned off with this option.

### `Fonts = <list>`

*Section:* logbook or `[global]` · *Default:* see below

Comma-separated list of fonts shown in the font drop-down box of the
ELCode toolbar in the edit form. The default is

```text
Fonts = Arial, Comic Sans MS, Courier New, Tahoma, Times New Roman, Verdana
```

On Unix systems some of these fonts might not be installed, in which
case they can be replaced by others like **Serif**, **Sans-serif** or
**Helvetica**.

### `Hard wrap = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

If entries are written in plain text, the browser automatically adds a
line break at the end of each line where the text wraps. This ensures
that the submitted entry has the same line breaks as the edit box. If
this behavior is not wanted, adding hard wraps can be turned off by
setting this value to **0**. If the user then enters a very long line
without hitting the Enter key, the long line is preserved, which can
make it hard to read.

```text
Hard wrap = 0
```

### `Message Width = <number>`

*Section:* logbook or `[global]` · *Default:* `112`

This value sets the number of characters per line of the text field in
the edit form. It can be increased for installations which need a wider
field, for example for pasting log files. When a plain text entry is
edited or replied to, the field is widened automatically to its longest
line. If neither **`Message width`** nor **`Message height`** is given,
some JavaScript code resizes the text field dynamically to fit the
browser window. These options do not apply to the HTML editor.

### `Message Height = <number>`

*Section:* logbook or `[global]` · *Default:* `20`

This value sets the number of lines of the text field in the edit form.
It can be changed for installations which need a different field size.
If neither **`Message width`** nor **`Message height`** is given, some
JavaScript code resizes the text field dynamically to fit the browser
window.

### `Admin textarea = <cols>,<rows>`

*Section:* logbook or `[global]` · *Default:* `120,30`

This defines the size of the text field on the configuration page,
where the administrator edits `elogd.cfg`.

```text
Admin textarea = 100,40
```

## Submitting and editing

These options control who can edit entries and when, and what happens
when an entry is submitted, resubmitted, copied or moved.

### `List after submit = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

If this flag is **1**, the list page is shown after a new entry has
been submitted. If this flag is **0**, the entry just submitted is shown.

### `Restrict edit = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

If this flag is **1**, users can only edit and delete their own entries.
The system checks whether the currently logged-in user matches the user
stored in an author attribute, which must be filled with `$short_name`
or `$long_name` via a *"Preset &lt;attribute&gt;"* option. Admin users
can edit and delete all entries.

### `Restrict edit time = <hours>`

*Section:* logbook or `[global]` · *Default:* none (no restriction)

If this option is set, an entry can only be edited within the given
number of hours after its creation. This can be useful to ensure that
old entries cannot be modified. Hours can also be fractional, like 0.5
for 30 minutes. This option does not apply to admin users, see the next
option.

```text
Restrict edit time = 24
```

### `Admin restrict edit time = <hours>`

*Section:* logbook or `[global]` · *Default:* none (no restriction)

The same option for admin users. This can be useful if normal users
are not allowed to change entries after **`Restrict edit time`**, but an
admin user should be allowed to do so for a longer time. If this option
is missing or set to zero, admin users can edit entries forever.

### `Fix text = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

With this option the main text body is fixed, so that it cannot be
changed with the **`Edit`** command later. This feature can be useful
for setups where some attributes must be changed later, but the text
body should be preserved.

### `Use Lock = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

If this flag is **1**, a logbook entry is *locked* when someone edits it
(clicking the *Edit* command). A locked entry is displayed with a
warning sign indicating that it is currently being edited by someone and
should not be touched. This can be helpful in installations where
several people can edit entries. Without locking, the second submission
of an edited entry overwrites the first submission without notice. When
someone tries to edit a locked entry, elogd shows who locked it, but the
entry can still be edited (the lock can be "stolen"); it is then the
user's responsibility to avoid any conflict.

If someone edits an entry but leaves the page or closes the browser
without submitting the changes, the browser asks for confirmation and
the lock is removed automatically. If JavaScript is turned off in the
browser or the connection is lost, a stale lock can remain. In that
case the entry has to be edited again and submitted (or the edit
canceled with *Back*) to remove the lock.

!!! note
    Logbooks accessible from the internet usually get scanned by search
    engines. A bot can follow the *Edit* link of each entry, which results
    in all entries being locked. In such cases locking has to be turned
    off.

### `Allow branching = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

With this option one can prohibit "branching", which means that an
entry gets more than one reply. When branching is prohibited, only
linear threads are possible: one head entry, one reply to it, then one
reply to the reply, and so on.

### `Resubmit default = 0|1|2`

*Section:* logbook or `[global]` · *Default:* `0`

This specifies the default state of the "*Resubmit as new entry*" check
box in the edit form. If this box is checked, the entry is removed from
its current position in the database and submitted as a new entry. This
can be useful, for example, for applications where users want to see
which records have been updated recently. With **0** the box is
unchecked, with **1** it is checked, and with **2** it is not displayed
at all.

### `Resubmit replies = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

If this flag is set to **1** and an entry which has replies is
resubmitted as a new entry, all replies of this entry are resubmitted as
new entries as well.

### `Preserve IDs = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

When a logbook entry is copied or moved to another logbook, it obtains
a new entry ID in the destination logbook. This can cause problems if
the logbook entries reference each other by their IDs. To keep the same
ID in the destination logbook, this flag can be set to **1** in the
source logbook. If an entry with the same ID exists already in the
destination logbook, it gets overwritten.

### `Max content length = <bytes>`

*Section:* `[global]` only · *Default:* `10485760` (10 MB)

This option restricts the size of a request sent to elogd, which
effectively limits the size of attachments. When very large (more than
100 MB) attachments are uploaded, elogd can be busy with the upload for
a long time and not respond to other requests during that time. To avoid
this, the maximum size can be restricted, and the server then refuses
larger uploads with an error message. elogd has to be restarted after a
change.

```text
Max content length = 52428800
```

## Drafts

These options control the saving of unfinished entries as drafts.

### `Save drafts = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

When text for a new entry is entered in the browser, it might get lost
if the browser window is closed before the entry has been submitted. To
avoid this, entries can be saved as drafts, to be finished and submitted
later. This is done by clicking the **`Save`** button or by the
*autosave* feature (see next option). The **`Save drafts`** option turns
this feature on or off; with **0**, autosave is turned off as well.

### `Autosave = <seconds>`

*Section:* logbook or `[global]` · *Default:* `10`

Drafts can be sent to the server automatically while an entry is being
edited (see previous option). This option sets the delay in seconds
between the first change after the last save and the next automatic
save. Setting **`Autosave`** to zero disables the autosave feature.

### `List drafts = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

By default, draft entries which are currently being edited are shown
on the list page in other browsers. This can be confusing to other
users, since the draft entries are updated frequently. To avoid this,
this flag can be set to **`0`**, which hides all draft entries in the
list view. If they are hidden, the only way to get back to them is to
click the **`New`** menu item, in which case the system presents a list
of open drafts which can be continued.

## Attachments

These options control the upload and display of attachments and the
creation of thumbnails for images.

### `Enable attachments = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

This flag controls the attachment section at the bottom of the edit
form. If this flag is **0**, the attachment section is not displayed and
the attachment column of the summary list is hidden. This might be
useful for logbooks where attachments are not used.

### `Attachment comment = <comment>`

*Section:* logbook or `[global]` · *Default:* none

This optional comment is displayed above the attachment section when
entering a new entry. It can contain a sentence like
"*Please upload your attachments here:*".

### `Preview attachments = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

This flag controls the display of attachments in the edit form. If an
attachment has been uploaded but the entry has not yet been submitted,
the uploaded attachments are shown at the bottom if this flag is **1**.
Only text files and images are shown, of course.

### `Show attachments = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

This flag controls the display of attachments such as images on normal
logbook pages. For logbooks with large images, this flag can be turned
off, so that attachments are only displayed when they are clicked on.

### `Attachment lines = <n>`

*Section:* logbook or `[global]` · *Default:* `300`

This specifies the number of lines displayed for text attachments. For
long text attachments, it can be useful to display only the first few
lines, so that the page does not get too long.

### `Thumbnail size = <size>`

*Section:* logbook or `[global]` · *Default:* none (original image size)

This option determines the default thumbnail size. Thumbnails of JPEG,
PNG, GIF and BMP images are created by elogd itself. For other formats
(PDF, PostScript, EPS, TIFF, SVG and ICO files) the ImageMagick package
has to be installed. Refer to the
[admin guide](adminguide.md#installing-imagemagick) for installation
instructions. The thumbnail size **`<size>`** uses the syntax of the
**`-thumbnail`** option of ImageMagick, also for the built-in thumbnails.
A value of **`300`** converts all pictures to thumbnails 300 pixels
wide. A value of **`300>`** converts all pictures to thumbnails 300
pixels wide if they are initially larger than 300 pixels, and leaves
them untouched if they are smaller. A value of **`10%`** converts all
pictures to 10% of their original size. If this option is missing, the
thumbnails are created with the original image size, and can then be
resized and rotated interactively with the image manipulation buttons:

![](img/thumbnail.png)

Setting **`Thumbnail size = 0`** turns off the thumbnail creation.

```text
Thumbnail size = 600>
```

### `Thumbnail options = <options>`

*Section:* logbook or `[global]` · *Default:* none

With this option one can pass additional parameters to ImageMagick.
They are passed unchanged to the **magick** or **convert** program.
Commonly used is the **-density** option to increase the image quality
when converting from PDF or EPS files. If this option is set and
ImageMagick is installed, ImageMagick is also used for JPEG, PNG, GIF
and BMP images instead of the built-in functions.

```text
Thumbnail options = -density 300
```


## Version history

When the version history is enabled, ELOG keeps every version of the
logbook entries: each creation, modification, deletion, restore and
synchronization is recorded with its date and the user who made it.
Each entry gets a **History** link in its menu, which shows the list of
versions. From there, a previous version can be displayed, two versions
can be compared (changed attributes and a line by line difference of the
text), and a version can be restored. Deleted entries remain available to
administrators through the **Deleted entries** link of the logbook list,
and can be restored as well.

The history of entry *n* is stored in `.history/n.hist` inside the
logbook directory, next to the `YYMMDDa.log` files, which are not
changed. Attachments removed from an entry are moved to
`.history/attachments/` instead of being deleted. The history files are
plain text and are only appended to. Entries created before the history
was enabled get their current content as first version ("original")
when they are modified for the first time.

### `Enable history = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

Enables the version history for a logbook.

### `Show history = all|admin`

*Section:* logbook or `[global]` · *Default:* `all`

Who can see the history of entries: all users who can read the logbook,
or only administrators.

### `Restore history = all|admin`

*Section:* logbook or `[global]` · *Default:* `admin`

Who can restore previous versions. Restoring a version modifies the
entry, so with **`all`** a user who is not an administrator also needs the
right to edit the entry: the **Edit** command (**`Menu commands`**,
**`Allow Edit`**, **`Deny Edit`**), **`Restrict edit`** (only the author)
and **`Restrict edit time`** apply. Administrators can always restore.
Viewing deleted entries and deleting archived attachments is always
restricted to administrators. Without a password file there is no access
control in ELOG, so all users have these rights.

### `History attachments = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

If set to **`1`**, attachments removed from an entry or belonging to a
deleted entry are archived, so that previous versions can still display
them. If set to **`0`**, they are deleted as without history. Archived
attachments of an entry can be deleted by an administrator from the
history page (**Delete archived attachments**).

---

[Back to the overview](config.md)
