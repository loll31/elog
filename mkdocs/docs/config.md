# ELOG - Syntax of elogd.cfg

*Global and individual logbook options for an ELOG server*

------------------------------------------------------------------------

The configuration file **`elogd.cfg`** contains entries which define the
structure of logbooks and the behavior of **`elogd`**. The file has a
simple text format. Each logbook is defined by a **`[<name>]`** section,
where `<name>` is the name of the logbook. The **`[global]`** section is
used for settings common to all logbooks. Each line contains a setting
name, followed by an equal sign and the value for this setting. Setting
names are not case sensitive. Lines starting with ";" or "#" are treated
as comments.

Here is a simple example, which defines two logbooks, "*Linux*" and
"*PC*":

``` text
[global]
SMTP host = mailsend.your.domain

[Linux]
Theme = default
Comment = General linux tips and tricks
Attributes = Author, Type, Category, Subject
Options Type = Routine, Software Installation, Problem Fixed, Configuration, Other
Options Category = General, Hardware, Software, Network, Account, Other
Options Author = Stefan, Linus, unknown
Required Attributes = Author

[PC]
Comment = Database PC installations
Attributes = Location, OS, Owner
Options Location = Building1, Building2
Options OS = Linux, Windows ME, Windows 2000
Required Attributes = Location, Owner
Email All = name@address, othername@otheraddress
Use Mail Subject = Location
```

## Notation

Items enclosed by **"<"** and **">"** should be replaced by a specific
string. If a value contains blanks (like a complete sentence), it should
**not** be enclosed in quotation marks.

If a setting has a number of possible options, they are shown in the
form **`option1|option2|...`**, meaning that one of the options (without
the vertical bar) should be used.

Options from the **`[global]`** section apply to all logbooks. Most
logbook options can also be placed in **`[global]`**, where they become
defaults for all logbooks; the same option in a logbook section
overrides them.

## Where to find an option

The options are described on the following pages. Use the search field
at the top to find a specific option by name.

| Page | What you configure there |
|------|--------------------------|
| [Option index A–Z](config-az.md) | All options in alphabetical order, each linked to its description |
| [Global options](config-global.md) | Server settings in **`[global]`**: port, SSL, language, URL, SMTP server, log file, logbook selection page |
| [Logbook groups](config-groups.md) | Hierarchy of logbooks in groups, independent top groups, what the logbook selection page shows |
| [General logbook options](config-logbook.md) | Look of a logbook: theme, titles, time and date format, menu commands, page texts |
| [Attributes](config-attributes.md) | Fields of an entry: **`Attributes`**, option lists, presets, required and locked attributes, RSS |
| [Conditional attributes](config-conditions.md) | Attribute options that depend on the value of other attributes |
| [Substitution and formatting](config-subst.md) | **`Subst`**, replies and edits, attribute types (date, numeric, user lists), styles, **`Execute`** commands, sorting |
| [Lists, search and browsing](config-lists.md) | The list of entries: display modes, columns, threads, quick filter, search, browsing |
| [Entries and attachments](config-editing.md) | Writing and editing entries: text format, editor, resubmitting, locking, drafts, attachments, thumbnails, version history |
| [Access control](config-access.md) | Password file, users and admins, self registration, allowed commands and hosts, Kerberos, LDAP, PAM, web server authentication |
| [Email notification](config-email.md) | Who gets an email for which entries, email subject, sender and format |
| [Themes](config-themes.md) | Layout and colors of a logbook, own themes |
| [Mirroring](config-mirroring.md) | Keep logbooks on several servers in sync |
