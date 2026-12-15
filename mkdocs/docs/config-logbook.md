# General logbook options

For each logbook, there is a section with the logbook name in square
brackets, so that each logbook can have different options. If an option
is not present in a logbook section, elogd looks for that option in the
**`[global]`** section. Thus if the following options are placed in the
**`[global]`** section, they are defaults for all logbooks. If they are
present in the **`[global]`** and in the logbook section, the logbook
option is used.

Several options below refer to a file given by a relative path. Unless
stated otherwise, such a path is relative to the logbook root directory
set with **`Logbook dir = ...`**. A path starting with "/" (Unix) or
"\\" or a drive letter like "x:" (Windows) is used as an absolute path.

## `Data dir = <directory>`

*Section:* logbook or `[global]` · *Default:* none

??? note "Obsolete"
    This option is obsolete since version 2.2.5 and should not be used.
    Use **`Subdir = ...`** instead. If it is still present, it takes
    precedence over **`Subdir`**, and a relative directory is
    interpreted relative to the resource directory.

## `Subdir = <directory>`

*Section:* logbook or `[global]` · *Default:* the logbook name

Each logbook has a separate directory where the logbook entries are
stored, which is controlled by this statement. If the directory does
not exist, it is created automatically by elogd. The subdirectory is
relative to the logbook root directory specified with the
**`Logbook dir = ...`** option. So if
**`Logbook dir = /usr/local/elog/logbooks`** and **`Subdir = Demo`**,
then the logbook data is stored in **`/usr/local/elog/logbooks/Demo`**.
If the **`Logbook dir = ...`** option is not specified, then
**`logbooks`** is used. If the subdirectory starts with a "/" ("\\"
under Windows), then it is used as an absolute path independent of the
logbook directory. To see which directories are used, start elogd with
the "-v" flag.

```text
Subdir = Demo
```

## `Comment = <comment>`

*Section:* logbook or `[global]` · *Default:* none

The comment is displayed on the logbook selection page. This page is
displayed if more than one logbook is defined on a host and no logbook
is specified in the URL. The comment is also shown instead of the
logbook name in the title bar of the logbook pages, and it is used as
the description of the RSS feed.

```text
Comment = General linux tips and tricks
```

## `Theme = <theme>`

*Section:* logbook or `[global]` · *Default:* `default`

A theme determines which layout and colors are used for a logbook,
similar to *skins* in other programs. The *theme* option points to a
subdirectory under the **`themes`** directory, which resides in the
resource directory. It contains all files for that theme. The format of
these files is described on the [Themes](config-themes.md) page.

## `CSS = <filename>`

*Section:* logbook or `[global]` · *Default:* none

A given theme can contain several Cascading Style Sheets (CSS). This can
be useful if several logbooks use the same images and icons, but
different colors. The file *elog.css* from the theme directory is always
used. This statement adds an additional CSS, which can overwrite
settings from *elog.css*. The file is looked up in the resource
directory first and then in the theme directory. If different CSS files
should be used for different output media, this can be accomplished
with a comma-separated list in the form
**`CSS = <file1>&<media1>,<file2>&<media2>`**. This is then translated
into separate style sheet statements for the different media. Entries
of such a list without a "&<media>" part are ignored. For example the
statement

```text
CSS = default.css&screen,print.css&print
```

results in the HTML statements:

```text
<link rel="stylesheet" type="text/css" href="default.css" media="screen">
<link rel="stylesheet" type="text/css" href="print.css" media="print">
```

!!! note
    In email notifications, the style sheet is embedded into the
    message. There, a single file given with this option is used
    instead of *elog.css* and must reside in the theme directory.

## `Title image = <string>`

*Section:* logbook or `[global]` · *Default:* the ELOG logo

HTML code for the icon in the upper right corner. By default, the
following code is used:

```text
<img border=0 src="elog.png" alt="ELOG logo" title="ELOG logo">
```

This code can be replaced by **`<string>`** to display a different icon
file, or to display some text. The icon image has to be present in the
theme directory, which is usually **`<elog root>/themes/default`**.
[Substitutions](config-subst.md) like **`$short_name`** can be used,
for example to show a picture of the logged-in user.

## `Title image URL = <URL>`

*Section:* logbook or `[global]` · *Default:* none

With this option, the icon in the upper right corner (the ELOG logo or
the HTML code from **`Title image`**) becomes a link to the given URL,
for example a corporate page. Without this option, the icon is not a
link.

```text
Title image URL = https://www.example.com/
```

## `Time format = <string>`

*Section:* logbook or `[global]` · *Default:* `%c`

This option determines how the date and time of a logbook entry, and of
attributes of type "datetime", are displayed. The format of the string
is the same as for the C function [strftime](strftime.txt), so a string
of **%A, %B %d, %Y, %H:%M** results in a display of **Thursday, November
15, 2001, 12:35**, for example. The default `%c` is the date and time
representation of the current locale.

```text
Time format = %A, %B %d, %Y, %H:%M
```

## `Time format <attribute> = <string>`

*Section:* logbook or `[global]` · *Default:* the value of **`Time format`**

Same, but just for an individual attribute of type "datetime".

## `Date format = <string>`

*Section:* logbook or `[global]` · *Default:* `%x`

This option determines how attributes of type "date" are displayed. The
format of the string is the same as for the C function
[strftime](strftime.txt), so a string of **%A, %B %d, %Y** results in a
display of **Thursday, November 15, 2001**, for example. The default
`%x` is the date representation of the current locale.

## `Date format <attribute> = <string>`

*Section:* logbook or `[global]` · *Default:* the value of **`Date format`**

Same, but just for an individual attribute of type "date".

## `Welcome Page = <file>`

*Section:* logbook or `[global]` · *Default:* none

By default, the list with the last entries of a logbook is displayed
when the logbook is selected. This can be overridden with this option,
which causes an HTML file to be shown instead of the entry list. This
file can contain further links for new logbook entries or for logbook
queries. Here is a simple example of such a file:

```text
<h1>Welcome to the test logbook</h1>
<ul>
  <li><a href="?cmd=new">Enter</a> a new message
  <li><a href="?cmd=find">Search</a> the logbook
</ul>
```

The file must be present in the resource directory. Alternatively, an
absolute path can be used if the file name starts with a **`"/"`**
(Unix) or **`"\"`** or **`"x:"`** (Windows).

## `Start page = <command>`

*Section:* logbook or `[global]` · *Default:* none

This option can be used to display a different start page.
**`command`** can be either *0?cmd=Last* to display the last entry, or
any other ELOG menu command in the form **`?cmd=xxx`**. To start with
the search page, use

```text
Start page = ?cmd=Find
```

!!! note
    If a language other than English is selected via the
    **`Language = xxx`** option, the commands have to be in that
    language as well (like *"Start page = 0?cmd=Letzter"* for German).

## `Submit Page = <file>`

*Section:* logbook or `[global]` · *Default:* none

This optional page is displayed after a new entry has been submitted
in a logbook. Here is an example:

```text
<h1>You successfully submitted a message</h1>
<a href="?cmd=Back">Back</a> to the logbook<p>
<a href="?cmd=New">Enter</a> another message
```

The file must be present in the logbook root directory
(**`Logbook dir`**). Alternatively, an absolute path can be used if the
file name starts with a **`"/"`** (Unix) or **`"\"`** or **`"x:"`**
(Windows).

## `Custom new form = <file>`

*Section:* logbook or `[global]` · *Default:* none

With this option, the given HTML file is sent instead of the built-in
form for entering a new entry (this includes replies). elogd sends the
file unchanged, without any substitutions, so the file must be a
complete HTML page which contains everything needed to submit an entry
to elogd.

!!! warning
    The file name is used exactly as given. A relative name is resolved
    against the working directory of elogd (which is "/" when running
    as a daemon), not against **`Logbook dir`**. Use an absolute path.

```text
Custom new form = /usr/local/elog/forms/new.html
```

## `Custom edit form = <file>`

*Section:* logbook or `[global]` · *Default:* none

Same as **`Custom new form`**, but for editing an existing entry.

## `Custom display form = <file>`

*Section:* logbook or `[global]` · *Default:* none

Same as **`Custom new form`**, but the file is sent instead of the
page which displays a single entry.

## `Message comment = <comment>`

*Section:* logbook or `[global]` · *Default:* none

This optional comment is displayed on top of the text entry field when
submitting a new entry. It can contain a sentence like "*Please enter
your message here:*".

## `Reply comment = <comment>`

*Section:* logbook or `[global]` · *Default:* none

This optional comment is displayed on top of the text entry field when
replying to an existing entry. It can contain a sentence like "*Please
enter your reply here:*".

## `Menu commands = <list>`

*Section:* logbook or `[global]` · *Default:* see below

This option specifies the menu commands displayed on top of the page
showing a single logbook entry. For certain installations, it can be
useful to disable some commands. The following commands are possible:

- **List** - Go back to the list of entries
- **New** - Enter new logbook entry
- **Edit** - Edit current logbook entry
- **Delete** - Delete current logbook entry
- **Reply** - Submit a reply to current entry
- **Duplicate** - Duplicate the current entry with the possibility to
  change some values
- **Download** - Download an entry in ASCII format
- **Find** - Search entries in logbooks
- **Last day** - Display entries from last day
- **Move to** - Move entry to other logbook
- **Copy to** - Copy entry to other logbook
- **Config** - Edit `elogd.cfg` (if **no** "*Password file*" is given)
- **Config** - Modify/Add user accounts (if "*Password file*" is
  given)
- **Admin** - Edit `elogd.cfg` (if "*Password file*" is given; shown
  only to administrators)
- **Login** - Login with user name and password (if "*Password file*"
  is given)
- **Import** - Show CSV (comma-separated values) import page
- **Logout** - Logout current user (if "*Password file*" is given)
- **Help** - General help

The commands are always in English, independent of the
**`Language = ...`** setting, and are automatically translated into the
specified language.

If this option is not present, the following default is used (with
**`Logout`** added after **`Config`** if a password file is used):

```text
Menu commands = List, New, Edit, Delete, Reply, Duplicate, Find, Config, Help
```

## `Copy to = <logbook list>`

*Section:* logbook or `[global]` · *Default:* all other logbooks

The commands **`Copy to`** and **`Move to`** make it possible to copy
or move a logbook entry from one logbook to another. By default, all
logbooks except the current logbook are shown as possible destinations.
With the configuration options **`Copy to = <logbook list>`** and
**`Move to = <logbook list>`**, it is possible to specify a list of
destination logbooks, separated by commas. This is useful if only
certain logbooks make sense as destinations. The flag
**`Preserve IDs`** can be used to keep the entry ID in the destination
logbook.

```text
Copy to = Linux, Archive
```

## `Move to = <logbook list>`

*Section:* logbook or `[global]` · *Default:* all other logbooks

Same as **`Copy to`**, but for the **`Move to`** command.

## `List Menu commands = <list>`

*Section:* logbook or `[global]` · *Default:* see below

This option specifies the menu commands displayed on top of the listing
page. Although all commands from above are possible, only the commands
**`New, Find, Select, Last x, Import, Config, Admin, Change password,
Logout`** and **`Help`** make sense. **`Last x`** shows links to display
the entries of the last days and the last entries. The command
**`Select`** can be used to select multiple entries for deletion or for
moving to other logbooks. Once **`Select`** is clicked, check boxes
appear in front of all entries which let the user select one or more
entries. A new menu bar shows up with a **`Delete`** and optionally a
**`Copy to ...`** and **`Move to ...`** button, if these commands are
present in the **`Menu commands`** list. Pressing one of these buttons
deletes, copies or moves all selected logbook entries.

If this option is not present, the following default is used (with
**`Logout`** added after **`Config`** if a password file is used, and
**`Synchronize`** if a mirror server is configured):

```text
List Menu commands = New, Find, Select, Import, Config, Last x, Help
```

## `Find Menu commands = <list>`

*Section:* logbook or `[global]` · *Default:* none

Older name of **`List Menu commands`**, which is still accepted. If
both options are present, **`Find Menu commands`** is used for the menu
of the listing page.

## `Guest Menu commands = <list>`

*Section:* logbook or `[global]` · *Default:* none

This option specifies the menu commands for guest access. Guest access
happens if a password file is used, but someone accesses the logbook
without having logged in, which means that no username/password is
given. In that case, the commands from the guest menu are displayed,
which usually contain a subset of the normal commands. A typical
scenario is a logbook which only has commands to read the logbook on
the guest menu, but no commands to write or edit entries. Instead, the
**Login** command is given in the guest menu, with which one can log in
as a real user (username and password have to match those from the
password file), which then allows full access via the **`Menu
commands`** list. A typical example of the menu settings for this
scenario is:

```text
Menu commands = List, New, Edit, Reply, Duplicate, Find, Config, Logout, Help
Guest menu commands = List, Find, Login, Help
```

!!! note
    The presence of this option opens guest access also to the listing
    and find result page. Use the **`Guest List Menu commands`** option
    below to control the commands shown to guests on that page.

## `Guest List Menu commands = <list>`

*Section:* logbook or `[global]` · *Default:* see below

Same as **`Guest Menu commands`**, but for the listing and find result
page. If **`Guest Menu commands`** is present but this option is not,
guests get only the commands *Find, Select, Login, Last x* and *Help*
on this page, plus *New* if it is contained in
**`Guest Menu commands`**.

## `Guest Find Menu commands = <list>`

*Section:* logbook or `[global]` · *Default:* none

Older name of **`Guest List Menu commands`**, which is still accepted.
If both options are present, **`Guest Find Menu commands`** is used for
the menu of the listing page.

## `Menu icons = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

Menu commands are shown with a small icon in front of their text. The
icons are SVG files in the directory **`icons/svg`** of the theme and
are colored by *elog.css*. A theme can replace an icon with a file of
the same name; icons missing in a theme are taken from the default
theme. Commands without an icon, like ones added by the
**`Menu commands`** option for user defined pages, are shown with text
only. Setting this option to 0 shows all menu commands with text only.

```text
Menu icons = 0
```

## `Menu text = <file>`

*Section:* logbook or `[global]` · *Default:* none

If this option is present, an additional menu row is displayed below
the menu of the single entry page with the contents of <file\>. This
file can contain arbitrary text, images or links. One example would be
the following text to go back to the listing page and display the next
*Routine* entry and all *Routine* entries:

```text
<small>
&nbsp;<a href="?cmd=next&type=Routine">Next Routine entry</a>&nbsp;|
&nbsp;<a href="../?Type=Routine">All Routine entries</a>
</small>
```

The file must be present in the logbook root directory
(**`Logbook dir`**), unless an absolute path is given. If the file
cannot be found, an error message is shown in the menu row.

## `List Menu text = <file>`

*Section:* logbook or `[global]` · *Default:* none

The same for the listing page.

## `Find menu text = <file>`

*Section:* logbook or `[global]` · *Default:* none

Older name of **`List Menu text`**, which is still accepted. If both
options are present, **`Find menu text`** is used.

## `Filter Menu text = <file>`

*Section:* logbook or `[global]` · *Default:* none

The same for the filter line in the listing page.

## `Guest Display = <list>`

*Section:* logbook or `[global]` · *Default:* all attributes and the text

This option specifies which attributes are displayed on guest access.
It is possible to display only a subset of all attributes for guest
access, but the full list if someone is logged in (using the option
**`Password file`**). The option has no effect without a password file.
The **`list`** consists of comma-separated attributes, including the
word *text*, if the entry body text should be displayed for guests.

```text
Guest Display = Date, Author, Subject, text
```

## `Top text = <file> | <string>`

*Section:* logbook or `[global]` · *Default:* none

The text of this option is displayed at the top of every ELOG page. It
can be a string or the name of a file whose contents are displayed.
This might be useful to display company logos etc. If a file is
specified, it must be present in the logbook root directory
(**`Logbook dir`**). Alternatively, an absolute path can be used if the
file name starts with a **`"/"`** (Unix) or **`"\"`** or **`"x:"`**
(Windows). If no file with that name exists, the value is displayed as
a string.

## `Bottom text = <file> | <string>`

*Section:* logbook or `[global]` · *Default:* link to the ELOG home page

The text of this option is displayed at the bottom of every ELOG page
instead of the little link to the ELOG home page. It can be a string or
a file. It can contain for example a link back to the main logbook
selection page like:

```text
Bottom text = <center><a href="/">Main page</a></center>
```

Or it can contain other useful links. [Substitutions](config-subst.md)
can be used in the string or the file. If a file is specified, it must
be present in the logbook root directory (**`Logbook dir`**).
Alternatively, an absolute path can be used if the file name starts
with a **`"/"`** (Unix) or **`"\"`** or **`"x:"`** (Windows). An empty
value removes the link to the ELOG home page.

## `Bottom text login = <file> | <string>`

*Section:* logbook or `[global]` · *Default:* link to the ELOG home page

The same as **`Bottom text`**, but for the login page. This allows
displaying a different text at the bottom of the login page. It can
also be used to execute some JavaScript.

## `Help URL = <URL>`

*Section:* logbook or `[global]` · *Default:* none

This URL is used for the Help button. By default, the file
**`resources/eloghelp_xx.html`** in the resource directory is returned,
where *xx* is the language set with **`Language = ...`** in
**`[global]`** (*english* if none is set). Edit this file directly to
add site-specific help for all logbooks. Alternatively, use the
**`Help URL`** option to specify different help pages for different
logbooks. If the value contains **`http://`** or **`https://`**, the
browser is redirected to it. Otherwise it is taken as the name of an
HTML file, which must be present in the **`resources`** subdirectory of
the resource directory.

```text
Help URL = https://www.example.com/elog-help.html
```

---

[Back to the overview](config.md)
