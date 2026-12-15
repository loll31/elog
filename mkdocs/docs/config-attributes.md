# Attributes

## `Attributes = <list>`

*Section:* logbook or `[global]` · *Default:* `Author, Type, Category, Subject`

Defines the attributes of the logbook, separated by commas. A maximum
of 100 attributes can be defined. Typical values are "*Author*",
"*Subject*" or "*Type*". The following names are not allowed, since
they are used internally by elogd:

- ID
- Text
- Date
- Encoding
- Reply to
- In reply to
- Locked by
- Attachment

If the option is missing, the four default attributes are used, where
*Type* has the options "Routine, Other", *Category* the options
"General, Other", and *Author* is required.

```text
Attributes = Author, Type, Subject
```

## `Options <attribute> = <list>`

*Section:* logbook or `[global]` · *Default:* none (text field)

Usually, a text field is used for an attribute, where the user can
enter text of up to 1500 characters (this limit can be lowered with the
`Format <attribute>` option). If a drop-down box with preset items is
better for a given attribute, these items can be defined with this
statement. Up to 100 items can be defined, separated by commas. To add
an option containing a comma, enclose it in quotation marks:

```text
Options town = San Francisco, "Paris, Texas", "Paris, France"
```

An option may be followed by a condition in curly braces, see
[Conditional attributes](config-conditions.md).

!!! note
    Use only one of `Options`, `MOptions`, `ROptions` and `IOptions`
    for the same attribute. If several are given, the list of the last
    one in the order `Options`, `MOptions`, `ROptions`, `IOptions` is
    used, and the display type is not well defined.

## `Extendable options = <list>`

*Section:* logbook or `[global]` · *Default:* none

When using **`Options <attribute>`** to specify a list of possible
options, this list is fixed. Sometimes it is desirable to extend the
list when a new entry is made and a certain option is missing from the
list. By adding the attribute name to the **`Extendable options`**
list, a button "Add *attribute*" appears next to the attribute in the
entry form, which lets you add a new option to the list. The
`elogd.cfg` configuration file is then automatically updated, and the
new option appears in the list for all following entries. This works
for `Options`, `MOptions` and `ROptions` lists.

```text
Extendable options = Category, Location
```

## `ROptions <attribute> = <list>`

*Section:* logbook or `[global]` · *Default:* none

Same as **`Options`** above, but using radio buttons instead of a
drop-down box.

## `MOptions <attribute> = <list>`

*Section:* logbook or `[global]` · *Default:* none

This list allows for "*multiple options*", meaning that an attribute
can have several values simultaneously. In the entry form, each value
from the list is represented by a checkbox. Unlike with normal options,
multiple checkboxes can be checked for an entry. The attribute value
then becomes

```text
<value1> | <value2> | ...
```

On the "*Find*" page, each value is also shown as a checkbox. If
several values are checked, an entry matches if its attribute contains
any of them.

## `IOptions <attribute> = <list>`

*Section:* logbook or `[global]` · *Default:* none

This list specifies a set of icons for an attribute, which are shown
as radio buttons. Some icons are contained in the *themes/default/icons*
directory and can be used like this:

```text
Attributes = Author, Icon, Subject
IOptions Icon = icon1.gif, icon2.gif, icon3.gif
```

New icons are welcome and should be sent to the author to be
incorporated in the next version.

## `Sort Attribute Options <attribute> = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

If this option is 1, the options for this attribute are sorted
alphanumerically. This can be handy for locating options in long lists
in drop-down boxes, in quick filters for example.

## `Comment <attribute> = <comment>`

*Section:* logbook or `[global]` · *Default:* none

Optional comment which is displayed below the attribute name in the
entry form. It can be used to explain the attribute.

## `Tooltip <attribute> = <comment>`

*Section:* logbook or `[global]` · *Default:* none

Same as **`Comment <attribute>`**, except that the comment gets
displayed as a tooltip (small pop-up window) when the user moves the
mouse cursor over the attribute name. The tooltip is shown in the entry
form, on the single entry page and in the column headers of the list
display.

## `Tooltip <attribute> <attribute option> = <comment>`

*Section:* logbook or `[global]` · *Default:* none

Same as **`Tooltip <attribute>`**, but for the option values of an
**`MOptions`** or **`ROptions`** attribute. Using this option, a
different tooltip can be shown for each checkbox or radio button.

```text
Tooltip Status Fixed = The problem has been solved
```

!!! note
    Attribute names or options containing spaces must **not** be
    enclosed in quotes here.

## `Icon comment <icon> = <comment>`

*Section:* logbook or `[global]` · *Default:* none

Icons defined with **`IOptions`** may have a comment, which is then
used as the tooltip of the icon and in email notifications instead of
the icon file name. A separate icon comment has to be added for each
icon file.

```text
Icon comment icon1.gif = Important
```

## `Options <attribute> = boolean`

*Section:* logbook or `[global]` · *Default:* none

If an attribute is marked as "*boolean*" this way, a checkbox is
displayed for this attribute. Its value is 0 or 1.

## `Preset <attribute> = <string>`

*Section:* logbook or `[global]` · *Default:* none

Presets an attribute with a string for new entries. The string can
contain substitutions like the ones described under the
[`Subst <attribute>`](config-subst.md) option. One possible
application is to use the full name of the logged-in user for the
author field:

```text
Preset Author = $long_name
```

If the attribute should not be changeable in the entry form, use the
**`Locked Attributes`** option. If a preset value is given for an
attribute which has an options list, the preset value is selected in
the drop-down box by default. The preset is not applied when editing,
replying to or duplicating an entry; use the options below for that.

## `Preset text = <string> or <file>`

*Section:* logbook or `[global]` · *Default:* none

This preset value is used for the main body text of new entries. It can
be a file name or a string. A relative file name refers to the logbook
root directory (see `Logbook dir`); an absolute path can be used if the
file name starts with **`/`** (Unix) or **`\`** or **`x:`** (Windows).
If no such file exists, the value is used as text, where
substitutions are evaluated and `\n` is replaced by a line break. A
value without any blanks is taken as a file name, and an error message
is shown in the text area if the file cannot be found.

```text
Preset text = shift_report.txt
```

## `Preset on edit <attribute> = <string>`

*Section:* logbook or `[global]` · *Default:* none

Same as **`Preset <attribute>`**, but evaluated when editing existing
entries.

## `Preset on reply <attribute> = <string>`

*Section:* logbook or `[global]` · *Default:* none

Same as **`Preset <attribute>`**, but evaluated for replies.

## `Preset on first reply <attribute> = <string>`

*Section:* logbook or `[global]` · *Default:* none

While **`Preset on reply <attribute>`** is evaluated for any reply,
this one is only evaluated for a reply to an entry which is not a reply
itself, i.e. the first level of replies in a thread. It can be useful,
for example, to do something like this:

```text
Preset on first reply Subject = Re: $Subject
```

So the "Re:" only gets added once, and you don't get long chains of
"Re: Re: Re: ...". If **`Preset on reply`** is defined for the same
attribute, it overrides this option.

## `Preset on duplicate <attribute> = <string>`

*Section:* logbook or `[global]` · *Default:* none

Same as **`Preset <attribute>`**, but evaluated for duplicated entries.

## `Locked Attributes = <list>`

*Section:* logbook or `[global]` · *Default:* none

The attributes specified here cannot be modified in the entry form.
This only makes sense for preset attributes.

## `Fixed Attributes Edit = <list>`

*Section:* logbook or `[global]` · *Default:* none

The attributes specified here cannot be modified when an existing
entry is modified via the **`Edit`** button. This feature can be
useful to preserve the original author of the entry, when using the
**`Preset Author = $long_name`** option as described above.

## `Fixed Attributes Reply = <list>`

*Section:* logbook or `[global]` · *Default:* none

The attributes specified here cannot be modified when replying to an
existing entry via the **`Reply`** button. This feature can be useful
to preserve the original subject of an entry, for example.

## `Required Attributes = <list>`

*Section:* logbook or `[global]` · *Default:* none

The attributes specified here are required when an entry is submitted.
The attribute names are marked with a red \* in the entry form.

```text
Required Attributes = Author, Subject
```

## `Show Attributes = <list>`

*Section:* logbook or `[global]` · *Default:* all attributes

Only the attributes in this list are shown on the single entry page, in
the given order. Omitting attributes can make sense for attributes
which are automatically derived from other attributes via the
**`Change <attribute>`** option.

## `Show Attributes Edit = <list>`

*Section:* logbook or `[global]` · *Default:* all attributes

The same as **`Show Attributes`**, but for the entry form: only the
listed attributes are shown, in the given order. Together with
conditions, the form can show different attributes depending on the
value of another attribute, see
[Showing different attributes per condition](config-conditions.md#showing-different-attributes-per-condition).

## `Propagate Attributes = <list>`

*Section:* logbook or `[global]` · *Default:* none

With this option, changes in an attribute are automatically propagated
to all entries of a thread. This can be useful if one has an attribute
"problem status", for example, with the options "open", "under
investigation" and "fixed". A thread related to a specific problem can
then have several replies. If the problem gets fixed, a new reply can
be made with the attribute "problem status" set to "fixed", and the
propagation then causes all entries of this thread to become "fixed".

```text
Propagate Attributes = Problem status
```

## `Page title = <string>`

*Section:* logbook or `[global]` · *Default:* `ELOG`

The string specified here is used as the title of the web page showing
a single entry. It is also used by most browsers for bookmark names.
The string can contain substitutions as described under the
[`Subst <attribute>`](config-subst.md) option, plus `$message id` and
`$entry time`. When given in the `[global]` section, it is also used as
the title of the logbook selection page (default there:
`ELOG Logbook Selection`).

```text
Page title = ELOG - $subject
```

## `Edit Page title = <string>`

*Section:* logbook or `[global]` · *Default:* `ELOG <logbook name>`

The string specified here is used as the title of the entry form. It is
also used by most browsers for bookmark names. The string can contain
substitutions as described under the
[`Subst <attribute>`](config-subst.md) option.

## `RSS Title = <string>`

*Section:* logbook or `[global]` · *Default:* all attribute values

ELOG supports so-called *RSS feeds*. One can subscribe to new logbook
entries with an RSS reader. Once new entries are submitted to the
logbook, they become visible in the subscription. By default, the title
of each item in the feed consists of all non-empty attribute values of
the entry, separated by commas. With this option one can change this
behavior. The following substitutions are possible, in addition to
those described under [`Subst <attribute>`](config-subst.md):

- **$<attribute\>**: The value of the attribute
- **$logbook**: The name of the current logbook
- **$entry time**: The entry date and time, formatted via
  "*Time format*"
- **$message id**: The entry ID

A typical example would be:

```text
RSS Title = $subject, posted by $author on $entry time
```

## `RSS Entries = <n>`

*Section:* logbook or `[global]` · *Default:* `15`

Number of most recent entries included in the RSS feed. Drafts are
not shown, but they count towards this number.

---

[Back to the overview](config.md)
