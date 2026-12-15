# Attribute substitution and formatting

## `Subst <attribute> = <string>`

*Section:* logbook or `[global]` · *Default:* none

When a new logbook entry is submitted, the value of an attribute can be
replaced by some text. The substitution is not applied when an entry is
edited or when a reply is submitted; use **`Subst on edit`** and
**`Subst on reply`** for these. The text can contain arbitrary fixed
text and the following values (names are case-insensitive):

- **$<attribute\>**: The entered value of the attribute itself
- **$host**: The host name where elogd is running
- **$remote_host**: The host name of the host from which the entry was
  submitted
- **$http_user**: The user name passed by a trusted proxy in the
  "X-Forwarded-User" header (see **`Trusted proxies`**), empty
  otherwise
- **$short_name**: The login name (if a password file is present),
  "Anonymous" if nobody is logged in
- **$long_name**: The full name from the password file for the
  current user
- **$user_email**: The email address from the password file for the
  current user, prefixed by "mailto:". Empty if the user has no email
  address
- **$logbook**: The name of the current logbook
- **$elogbook**: The name of the current logbook, URL-encoded, for use
  in links
- **$date**: The current local date and time, formatted via
  **`Time format`**
- **$utcdate**: The current UTC date (GMT) and time, formatted via
  **`Time format`**
- **$version**: The version of the ELOG server in the form x.y.z
- **$revision**: The Git commit of the ELOG server
- **$shell(<command\>)**: <command\> gets passed to the operating
  system shell and its output is used for the substitution. The command
  can contain the other substitutions above. This works only if elogd
  was started with the "-x" flag, see **`Execute`**

Depending on where a substitution is used, more values are available:

- **$message id**: The ID of the entry, for **`Subst on edit`**,
  **`Execute`**, **`Change`**, **`List Change`**, **`ID display`**,
  **`Thread display`**, **`Last submission`** and the **`Prepend`** and
  **`Append`** options
- **$entry time**: The date and time of the entry, formatted via
  **`Time format`**, for the same options as **$message id** except
  **`Subst on edit`** and **`Execute`**
- **$reply to**: The ID of the entry being replied to, for
  **`Subst on reply`**
- **$text** and **$attachments**: The text body and the attachments
  of the entry, for **`Execute`**

If the attribute is of type **`date`** or **`datetime`** (see
**`Type`**), **$date** and **$utcdate** are not formatted but give the
time in seconds since 1.1.1970, which is the format such attributes are
stored in. So `Subst Due = $date` sets a date attribute to the current
date.

!!! note
    Names are compared from the left: an attribute whose name is the
    beginning of a longer value name (for example an attribute "Date"
    and **$date**) hides the longer one, since attributes are checked
    first.

The following example uses this feature to add the remote host name to
the author:

```text
Subst Author = $author from $remote_host
```

The following example substitutes an attribute with the contents of a
file:

```text
Subst Info = $shell(cat /tmp/filename)              (Unix)
Subst Info = $shell(type c:\tmp\filename)           (Windows)
```

A special case are automatically generated tags, which are incremented
for each new entry. This is achieved by putting "#" characters into the
substitution string, which are used as a placeholder for the
incrementing index. Each "#" stands for one digit, thus the statement

```text
Subst Number = XYZ-#####
```

results in automatically created attributes *"Number"* of the form

```text
XYZ-00001
XYZ-00002
XYZ-00003
```

and so on. The new index is one more than the largest index found in
the existing entries whose attribute starts with the same text. A "#"
preceded by a backslash ("\\#") is kept as a literal "#".

In addition to the "#" characters, one may specify format specifiers
which are passed to the [strftime](strftime.txt) function. This allows
creating tags which contain the current year, month and so on. Once the
date part of the attribute changes, the index restarts from one. The
statement

```text
Subst Number = XYZ-%Y-%b-###
```

results in automatically created attributes *"Number"* of the form

```text
XYZ-2005-Oct-001
XYZ-2005-Oct-002
XYZ-2005-Oct-003
```

and

```text
XYZ-2005-Nov-001
XYZ-2005-Nov-002
```

in the next month.

## `Remove on reply = <list>`

*Section:* logbook or `[global]` · *Default:* none

This option clears one or more (separated by commas) attribute values
of a logbook entry when creating a reply to that entry. This can make
sense for example for the author, since the author of a reply can be
different from the original author.

## `Quote on reply = 0 | 1`

*Section:* logbook or `[global]` · *Default:* `1`

This flag controls whether the original text is quoted in a reply. If
it is **0**, the **`Prepend on reply`** and **`Append on reply`**
strings are not added either.

## `Reply string = <string>`

*Section:* logbook or `[global]` · *Default:* `"> "`

String used to mark the lines of the original entry in a reply to a
plain text entry. It can be an empty string ("") if no marking is
desired. Entries written in ELCode, Markdown or HTML are quoted with the
quote formatting of that encoding instead.

## `Subst on reply <attribute> = <string>`

*Section:* logbook or `[global]` · *Default:* none

Substitution of attributes for replies. This option can be used to
replace the current subject with "Re: <old subject\>":

```text
Subst on reply subject = Re: $subject
```

Note that this option works only for the first reply. So a
reply to a reply would still have **Re: <old subject\>** and not
**Re: Re: <old subject\>**. If you want the substitution for all
replies, please use **`Preset on reply`** instead.

## `Subst on edit <attribute> = <string>`

*Section:* logbook or `[global]` · *Default:* none

Substitution of attributes for edited entries. This option can be used
for example to replace the author by the user who edits the entry:

```text
Subst on edit author = $long_name
```

## `Format <attribute> = <flags>,<css_class_name>,<css_class_value>,<width>,<size>`

*Section:* logbook or `[global]` · *Default:* `0,attribname,attribvalue,80,1500`

Optional formatting parameters for attributes. The following items can
be defined in the comma-separated list:

Values used for the single entry display page and the entry form:

- **<flags\>**: Sum of the following flags:
    - **1**: Display the attribute in the same line as the previous
      attribute
    - **2**: Display radio buttons or check boxes in separate lines (if
      applicable)
- **<css_class_name\>**, **<css_class_value\>**: Cascading Style Sheet
  class names used for the cells containing the attribute name or
  value, respectively. The classes must be defined in the style sheet
  file (usually *themes/default/default.css*).

Values used for the entry form only:

- **<width\>**: Width of the text entry field in characters
- **<size\>**: Maximum number of characters allowed

Trailing parameters can be omitted, so it is possible to specify for
example only the flags.

## `Type <attribute> = date | datetime | numeric | userlist | useremail | muserlist | museremail`

*Section:* logbook or `[global]` · *Default:* none (free text)

A normal attribute can contain strings of any type. With this option,
attributes can be forced to be numeric or to be a date/time, or to
consist of a list of all users from the password file. When new logbook
entries are made, numeric attributes are checked to contain only
digits, ",", "." and "-". The browser checks this before submitting,
and elogd checks it again, so that also entries submitted with the
**`elog`** client or by a script are checked. Numeric attributes are
sorted numerically in the entry list.

Attributes of type **`date`** are treated as a date. Their display
format can be controlled by the **`Date format`** option (or
**`Date format <attribute>`** for a single attribute). Upon entry,
drop-down boxes are displayed which let the user select the day, month
and year. Alternatively, the calendar button next to them opens a
calendar below the fields, where a day can be picked with the mouse or
the keyboard (arrow keys, Page Up/Down for months, Enter to select,
Escape to close). Date attributes are saved
internally as seconds since 1.1.1970, and can therefore be sorted
properly by clicking on the header of a logbook entry list. On the
find page, dates can be searched for via a start and end date. If date
attributes are used in a quick filter, a drop-down quick filter box is
displayed which lets the user select "last day", "last week",
"next week", and so on. The **`datetime`** type combines a date and a
time in HH:MM. Its display is controlled by the **`Time format`**
option (or **`Time format <attribute>`**).

If the attribute type is **`userlist`**, a drop-down box is displayed
which contains all user names from the current password file. This can
be useful for example in a bug tracking system, where a new entry gets
assigned to an individual. The type **`useremail`** is similar, just a
list of the email addresses of all registered users. This can be used
to send email notifications to the assigned people by using this
attribute in an **`Email all = <attribute>`** statement. The types
**`muserlist`** and **`museremail`** are the same as **`userlist`** and
**`useremail`**, except that several user names or email addresses can
be selected at once using check boxes.

## `Style <attribute> <value> = <style>`

*Section:* logbook or `[global]` · *Default:* none

Optional formatting of logbook entries in list mode. For some logbooks
it might be useful to display different entries in a different color,
for example. To achieve this, a CSS style can be attached to an entry
based on the value of an attribute. If you have an attribute called
**`importance`** and you want to highlight all entries where
**`importance`** is **`severe`**, for example, you can specify the
following style:

```text
Style importance severe = background-color:red
```

For possible formatting, please refer to some CSS documentation. You
can change the colors, font styles and sizes. The style is then valid
for the whole row of that entry. If several attributes have a matching
style, the one of the first attribute is used.

For empty attributes one can specify "", such as

```text
Style importance "" = background-color:red
```

## `Cell Style <attribute> <value> = <style>`

*Section:* logbook or `[global]` · *Default:* none

Same as above, but only for the cell containing <attribute\>. The
following options

```text
Attributes = Author, Status
Options Status = Fixed, Under Process, Not Fixed
Cell Style Status Fixed  = background-color:green
Cell Style Status Not Fixed  = background-color:red
Cell Style Status Under Process  = background-color:yellow
```

for example produce the following listing:

![](img/cell_style.png)

## `Change <attribute> = <string>`

*Section:* logbook or `[global]` · *Default:* none

Instead of substituting an attribute, the original attribute can be
kept and just its display on the single entry page can be changed. This
can be very handy for constructing HTML links out of attributes. Assume
that a company has a telephone book reachable under

```text
http://any.company.com/telbook.cgi?search=<name>
```

where <name\> has to be replaced by a search string. Now one can
construct an automatic telephone book lookup with the following
options:

```text
Attributes = Name, Telephone, ...
Change Telephone = <a href="http://any.company.com/telbook.cgi?search=$Name">$Name's telephone number</a>
```

The attribute **`Telephone`** is now automatically constructed from
the attribute **`Name`** and consists of a link to the company's
telephone book. The advantage of this system is that if the URL of the
telephone book changes one day, only one statement in the configuration
file has to be changed, while otherwise (as with the
**`Subst Telephone = ...`** option) all entries would have to be
changed manually.

## `List Change <attribute> = <string>`

*Section:* logbook or `[global]` · *Default:* none

The same option for the list display.

## `Execute new | edit | delete = <command>`

*Section:* logbook or `[global]` · *Default:* none

It is possible to execute a shell command on the server side after a
new entry has been submitted, edited or deleted. This feature has been
used in the past for SMS notifications over a telephone system and for
synchronization of the ELOG database with an external SQL database. The
**`<command>`** can contain substitutions similar to the **`Subst`**
option. In addition, the ID of the entry can be referred to via
**`$message id`**, the list of all attachments (with their full paths)
via **`$attachments`** and the text body of the entry via **`$text`**.
Only the first 1500 characters of the text are used, in order not to
exceed the limits of the shell. The following (Unix) command writes a
notification into some file:

```text
Execute new = echo "New entry with ID $message id of type $type from $long_name on $remote_host" >> /tmp/elog.log
```

!!! warning
    This feature can be a security problem. If someone can edit
    `elogd.cfg` through the **`Config`** command of elogd, that person
    can put malicious code into `elogd.cfg` and execute it. This is even
    more severe if elogd runs with root privileges. To avoid such
    problems, the execute facility (including **$shell()**
    substitutions) is disabled in elogd by default and has to be
    enabled explicitly with the "-x" command line flag. The
    administrator then has to ensure, of course, that only trusted
    people can edit `elogd.cfg`.

## `Suppress execute default = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

External scripts can be called with the **`Execute new`** and
**`Execute edit`** options. If these options are set, a check box
appears on the entry form which lets the user suppress execution of the
external script. This flag determines the default state of this check
box. In logbooks where a script should only occasionally be executed,
it could make sense to set this flag to **1**. Any other value hides
the check box.

## `Last submission = <string>`

*Section:* logbook or `[global]` · *Default:* `$entry time by $author`

This option determines what gets displayed on the logbook selection
page in the *Last submission* column. If a logbook does not contain an
**`Author`** attribute, the default is just **`$entry time`**.

## `ID display = <string>`

*Section:* logbook or `[global]` · *Default:* `$message id`

This option determines the display of the entry ID. In some
applications, the entry ID can be used as a tag, containing more than
just the ID number. For example

```text
ID display = TAG-$message id
```

would display the entry ID as "TAG-1", "TAG-2", ... and so on.

## `Prepend on reply = <string>`

*Section:* logbook or `[global]` · *Default:* none

With this option a string can be placed on top of a reply. Using
string substitution, this can be useful for adding the author and the
date of a reply, like

```text
Prepend on reply = Added $date by $long_name\n\n
```

where "\\n" causes a line break.

## `Append on reply = <string>`

*Section:* logbook or `[global]` · *Default:* none

Same as before, but gets added after the quoted text of the original
entry.

## `Prepend on edit = <string>`

*Section:* logbook or `[global]` · *Default:* none

Same as **`Prepend on reply`**, but placed on top of the text when an
entry is edited.

## `Append on edit = <string>`

*Section:* logbook or `[global]` · *Default:* none

Same as **`Append on reply`**, but added after the text when an entry
is edited.

## `Sort Attributes = <list>`

*Section:* logbook or `[global]` · *Default:* none (sort by ID)

For the list display, the entries are normally sorted by their ID.
Alternatively, one can specify one or more (separated by commas)
attributes, which are used for sorting. The first attribute in the
list has the highest priority. Only if two entries have the same value
in the first sort attribute, they are sorted according to the second
sort attribute and so on. To the list of attributes one can add
**ID**, **Date** and **Logbook**, although **ID** only makes sense
together with other attributes, since it is the primary sort key
anyway.

---

[Back to the overview](config.md)
