# Conditional attributes

## Conditional attributes

When entering data into an ELOG form, it might be helpful to change the
options of the attributes depending on the value of other attributes.
Let's assume you have a logbook containing entries for different
computers with different operating systems. Your `elogd.cfg` file starts
like this:

``` text
Attributes = PC Name, Operating System, Version
Options Operating System = Linux, Windows
```

For the operating system version, you would like a list, but this list
has to be different for Linux and Windows. This can be achieved with
*conditional attributes*. Simply write the following configuration:

``` text
Attributes = PC Name, Operating System, Version
Options Operating System = Linux{1}, Windows{2}
{1} Options Version = 2.2, 2.4, 2.6
{2} Options Version = ME, 2k, NT, XP
```

If you write a new entry in that logbook, the drop-down list for
**`Version`** changes automatically depending on the
**`Operating System`**. Note that JavaScript has to be enabled for
this to work. Without JavaScript, an "Update" button appears next to
the Operating System, which has to be pressed to make the Version list
change.

!!! note
    The entry form is reloaded automatically only when a value is
    selected in a drop-down box (`Options`). For radio buttons
    (`ROptions`) and other attribute types, the new condition takes
    effect only the next time the form is reloaded, for example by a
    preview or an attachment upload.

The labels {1} and {2} in the configuration file are called
*conditions*. Depending on these conditions, certain other lines can be
activated. So if the Operating System *Linux* is selected, condition {1}
is true, which activates the line starting with {1} and selects the
options *2.2, 2.4, 2.6*. The condition label is not shown in the entry
form, and an option is matched without regard to case. Lines with a
condition are ignored as long as that condition is not true. If a line
with a true condition and a line without a condition define the same
option, the line with the condition is used.

This technique offers various other possibilities, since any
configuration option can be made conditional by adding a **`{<n>}`** in
front of that line, where <n\> is an arbitrary label such as a number.
One often used possibility is the definition of forms. Depending on an
attribute, the configuration option **`Preset text = ...`** can be used
to copy some predefined forms into the message body, which can then be
filled out. Consider the following example:

``` text
Attributes = Author, Type
Options Type = Network check{1}, System check{2}

{1} Preset text = network.txt
{2} Preset text = system.txt
```

This causes two text files *network.txt* and *system.txt* to be copied
into the message body when a new entry is made. The file *network.txt*
could look like:

``` text
Routers checked:  [ ]
DHCP checked:     [ ]
Comment: ...
```

This works like a predefined form: the user puts X's between the "[ ]"
when that item has been checked. Other possibilities are predefined
shift sheets in environments where ELOG is used as a shift logbook. The
shift sheet could contain the names of the shift crew, a checklist for
standard tasks, etc.

Another use of conditional attributes is in conjunction with the option
**`Message comment`**. Depending on some attribute values, different
message comments can be displayed to tell the user exactly what to
enter in the message body for that attribute value.

### Showing different attributes per condition

When using conditional attributes, it might be necessary to omit certain
attributes under certain conditions, to make the entry form shorter and
maybe change the order of the attributes. With the option
[`Show Attributes Edit`](config-attributes.md#show-attributes-edit-list),
a subset of all attributes can be specified, which get displayed in the
entry form in the same order as they are specified there. This option
mainly makes sense when used with conditions, such as:

``` text
Attributes = PC Name, Operating System, Version, Distribution
Options Operating System = Linux{1}, Windows{2}
{1} Show Attributes Edit = Operating System, Distribution, PC Name
{2} Show Attributes Edit = Operating System, PC Name, Version
```

The above statements cause the attribute **`Version`** to be only
visible when "Windows" is selected, and **`Distribution`** to be only
visible when "Linux" is selected. If "Windows" is selected, the PC
name is shown before the version.

## Multiple conditions

It is possible to define conditions in more than one options list. The
only requirement is that conditions are unique, meaning that a condition
used in one options list cannot be used in another list. This can easily be
avoided by using numbers for one condition and letters for the other
condition, like in the following example:

``` text
Attributes = PC Name, Operating System, Version, Location, Floor
Options Operating System = Linux{1}, Windows{2}
Options Location = Main Building{a}, New Building{b}, Old Building{c}
{1} Options Version = 2.2, 2.4, 2.6
{2} Options Version = ME, 2k, NT, XP
{a} Options Floor = Ground, First, Second
{b,c} Options Floor = Ground, First
```

It is possible to specify an OR of several conditions like in the case
{b,c}. This also works across different options lists: {1,a} would
mean *"The PC has Linux or is in the Main Building"*. To specify an AND
between conditions, a "&" is used. For example, the condition

```text
{1&a} ...
```

means "Linux AND Main Building". If several lines with condition
combinations are true, the upper one is used. A line can list up to 10
conditions.

## Conditions in the list display

Conditional attributes are usually only used to change items in the
entry form. It might, however, be desirable to have conditional
attributes also working in the list display (the page where several
entries are shown on a single page). The value of one attribute can then,
for example, change which other attributes get displayed via the
**`List display`** option. To enable the evaluation of conditional
attributes for the list display, one uses the following option.

### `List conditions = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

If set to 1, the conditions are evaluated for each entry in the list
display.

!!! warning
    This option can cause a significant performance degradation if many
    conditional attributes are defined, so it should only be turned on
    when it is really needed.

---

[Back to the overview](config.md)
