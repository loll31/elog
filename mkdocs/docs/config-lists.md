# Lists, search and browsing

These options control the list of entries a logbook shows, how it
can be searched and filtered, and how the user moves between
entries.

## Display mode and pages

These options select how entries are shown in a listing (full,
summary or threaded), how much of each entry is shown, and how the
list is split into pages.

### `Display mode = [full|summary|threaded]`

*Section:* logbook or `[global]` · *Default:* `summary` for listing pages, `full` on the find form

Default display mode of the listing pages, such as the default
logbook page and the "Last xxx" pages. On the find entry form, the
mode radio buttons are set accordingly. A mode the user selected
before takes precedence.

### `Mode commands = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

If this flag is missing or set to **1**, the links "Full",
"Summary" and "Threaded" are shown on the top of the listing page.
If this flag is set to **0**, these commands are hidden. This might be
useful in logbooks where only one mode makes sense, for example.

### `Summary lines = x`

*Section:* logbook or `[global]` · *Default:* `3`

This specifies the number of text lines displayed for each entry in
summary mode. Zero displays no text at all.

### `Summary line length = x`

*Section:* logbook or `[global]` · *Default:* `40`, or `140` if **`Summary lines`** is 10 or more

This specifies the number of characters of the summary lines. After
this number of characters, a line break is inserted in long lines to
keep the column from getting too wide.

### `Expand default = 0|1|2|3`

*Section:* logbook or `[global]` · *Default:* `1`

This setting determines how entries are displayed in threaded mode.
The following values are possible:

- **0**: Only the thread heads are displayed, no replies. A "+"
  indicates which entry has one or more replies.
- **1**: Entries and replies are displayed, but no text body.
- **2**: Entries and replies are displayed together with the first
  few lines of the text body. The number of lines is controlled by
  the **`Summary lines`** option.
- **3**: Entries and replies are displayed together with the full
  text body.

### `Collapse to last = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

In threaded view with **`Expand default = 0`**, each thread is
collapsed into a single line. If this flag is **1**, the last entry of
each thread is shown, otherwise the first entry of the thread is
shown.

### `Entries per page = <number>`

*Section:* logbook or `[global]` · *Default:* `20`

Number of logbook entries displayed per page in a listing or search
result.

### `All display limit = <n>`

*Section:* logbook or `[global]` · *Default:* `500`

If a logbook contains many entries, the list gets divided into pages,
with page navigation for the next, the previous, a specific page and
all pages. If the logbook contains a large number of entries (\>500),
the display of all these entries can take very long and might slow
down the elogd server, especially if the entries are displayed in
"full" mode instead of "summary" mode. Therefore the "All" link
should not be offered in the page navigation for large logbooks. This
option specifies the number of entries from which on the "All" link
is hidden.

### `Reverse sort = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

If this flag is **1**, all listing pages (the default page view, the
result of a search query and the result of the *"Last day"* query)
are sorted in reverse order (newest entry down to oldest). The check
box *Sort in reverse order* on the search form is then checked by
default, too. Sorting in reverse order can make sense if there are
many pages of entries, but the most recent ones should be displayed on
the first page.

### `Show last default = <days>`

*Section:* logbook or `[global]` · *Default:* `0`

In large logbooks, search operations can take quite long, blocking
other users from accessing ELOG. On the *Find* page, one can restrict
the search to a certain time period, like the last day, last week,
etc., which makes searching much faster. If one forgets, however, to
select anything in the *Show last* drop-down box, the search can again
take quite long. This option pre-selects a value in the *Show last*
drop-down box, so that the user does not have to think about selecting
a time period. The following values are possible: **0, 1, 3, 7, 31,
92, 182, 364**. "0" means an unrestricted search by default.

### `Last default = <n>`

*Section:* logbook or `[global]` · *Default:* none (all entries)

Some logbooks are very big and searching through all entries with a
quick filter can be time consuming. This option restricts the listing
by default to the entries of the last <n\> days and pre-selects this
value in the **`Date`** quick filter. <n\> should match one of the
entries of the date quick filter, which are 1, 3, 7, 31, 92, 182 and
364.

### `Refresh = <seconds>`

*Section:* logbook or `[global]` · *Default:* `0` (no refresh)

The listing page can be refreshed periodically with this option. If
it is given, the page automatically reloads after <seconds\>. This can
be useful for logbooks where other people often post entries or where
some entries are posted automatically (via the elog utility) and one
wants to keep an eye on what's new.

## Columns and threads

These options select the columns of the listing table, which of them
link to the entry, and what a line looks like in threaded mode.

### `List display = <list>`

*Section:* logbook or `[global]` · *Default:* `ID, Date, <all attributes>`

Specifies the display and order of the columns in a listing page or a
search result page. In addition to all attributes, the following items
can be specified:

- **`ID`** for the entry ID
- **`Date`** for the entry date/time
- **`Logbook`** for the logbook name
- **`Edit`** to display a column with an edit icon to directly edit
  an entry
- **`Delete`** to display a column with a delete icon to directly
  delete an entry

The restriction to certain attributes can be helpful if many
attributes are defined in a logbook, which usually makes the table too
big to fit in the browser. The default

```text
List display = ID, Date, <all attributes>
```

displays the entry ID, the date, and all attributes. The display of
the text body is controlled by the **`Display mode`** and
**`Summary lines`** options. If a search goes over "all logbooks", an
additional column with the logbook name of each entry is added in
front.

### `Guest List display = <list>`

*Section:* logbook or `[global]` · *Default:* same as **`List display`**

Same as **`List display`**, but for guest access (a logbook with a
password file, but the user is not logged in). Please see also
**`Guest display`**. In addition to **`List display`**, one can
optionally specify **`Text`** as an attribute here. Without that
attribute, the summary text of the entry body is not shown. This makes
it possible to show the text for registered users and hide it for
guest access.

### `Link display = <list>`

*Section:* logbook or `[global]` · *Default:* all columns

Normally, each column in the listing contains a link to the
individual entry. If this is not desired, the list of columns with
links can be restricted to a subset with this option.

### `Thread display = <string>`

*Section:* logbook or `[global]` · *Default:* none (normal columns)

Optional way to specify the line contents in threaded mode. All
substitutions of the **`Subst`** option can be used (see
[Attribute substitution](config-subst.md)), most importantly:

- **$<attribute\>**: The value of the attribute
- **$logbook**: The name of the current logbook
- **$entry time**: The entry date and time, formatted via
  **`Time format`**
- **$message id**: The entry ID

A typical example would be

```text
Thread display = $subject, posted by $author on $entry time
```

### `Thread icon = <attribute>`

*Section:* logbook or `[global]` · *Default:* none

If a logbook uses icons for an attribute (an attribute whose values
are file names in the `icons` directory), these icons can be displayed
in threaded mode instead of the default icons. This option only has
an effect together with **`Thread display`**.

## Search and filters

These options add quick filters to the listing page and set the
defaults of the search.

### `Quick filter = <list>`

*Section:* logbook or `[global]` · *Default:* none

Specifies a comma-separated list of attributes for which a drop-down
filter is displayed on the listing page. By selecting a value from
that drop-down box, only entries with that value are displayed. In
addition to all attributes defined in the **`Attributes`** list,
**`Date`**, **`ID`** and **`Subtext`** can be listed here. Using the
**`Date`** filter, the entries of the last day, week, month and so on
can be displayed. The **`Subtext`** filter works on the entry body
text.

### `Case sensitive search = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

This switch has two meanings. First, it defines the default state of
the **`Case sensitive`** check box on the "Find" page. Second, it
determines whether the quick filters are case sensitive.

### `Search all logbooks = 0|1|2`

*Section:* logbook or `[global]` · *Default:* `1`

If this flag is **1** or **2**, the search form displays the check box
*"Search all logbooks"*. If the flag is **2**, the check box is
checked by default. Setting this flag to **0** hides the check box and
disables searching over all logbooks. This might be necessary for
public logbooks if there are also protected logbooks; otherwise the
search result would also display entries from the protected logbooks.

## Browsing

These options control the next/previous buttons on the page of a
single entry.

### `Enable browsing = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

If this flag is **1**, browsing (hitting the next/previous button) is
enabled. On some rare occasions it might be necessary to disable
browsing.

### `Filtered browsing = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

If this flag is **1**, browsing (hitting the next/previous button) can
be filtered by individual attributes. A check box is shown next to each
attribute; if it is checked, only entries with the same attribute
value are displayed.

---

[Back to the overview](config.md)
