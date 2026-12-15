# Logbook groups

## Groups of logbooks

If an installation has very many logbooks, it can be hard to navigate
between them. To make things more structured, it is possible to build a
hierarchy of logbooks. A logbook group can contain any number of
logbooks as well as other logbook groups.

### `Group <group name> = <logbook1>, <logbook2>, <other group>, ...`

*Section:* `[global]` only · *Default:* none

Defines a group of logbooks and other groups. To define the following
logbook hierarchy:

![](img/hierarchy.gif)

one would use the following statements:

```text
[global]
Group Linux PCs = Red Hat, Debian, Mandrake
Group Windows PCs = 98, ME, NT, XP, CE
Group CE = 1.0, 2.0
```

The logbook tabs would then look like this:

![](img/tabs.gif)

The selected group or logbook becomes blue. The lower groups and
logbooks change according to the selected upper group. A logbook can be
contained in more than one group, but then it should not be the first
logbook in those groups. The colors of the tabs and the title bar can be
specified in the CSS file.

## Top groups

Sometimes groups of logbooks should be completely separate. Imagine two
groups of logbooks, one for the engineering department and one for the
administration department. These groups should have different
administrators, and the logbook tabs at the top of the screen should not
show the logbooks of the other department. Prior to ELOG version
2.4.1, one had to run two elogd servers in parallel, listening on
different ports. Since 2.4.1, one can achieve the same behavior using
**`Top group`**.

### `Top group <name> = <group1>, <group2>, ...`

*Section:* `[global]` only · *Default:* none

Defines a top group, which contains logbooks or groups of logbooks. The
configuration could look like this:

```text
Group Linux PCs = Red Hat, Debian, Mandrake
Group Windows PCs = 98, ME, NT, XP, CE
Group CE = 1.0, 2.0

Top group engineering = Linux PCs, Windows PCs
Top group administration = Employees, Purchases

[global engineering]
Password file = engineers.pwd
Admin user = stefan

[global administration]
Password file = admin.pwd
Admin user = bill
```

There can be a **`[global]`** section for each top group of logbooks.
The rule is that a setting in an individual logbook section overrides a
setting in the **`[global <top group>]`** section, which in turn
overrides a setting in the **`[global]`** section. This way one can
define settings for all top groups (such as the SMTP host) in the
**`[global]`** section, and define different password files and
administrators in the individual top group sections.

If top groups are used, the root of the elogd server is not accessible
any more. Suppose elogd is normally accessible under
**`http://your.host:8080/`**; this URL becomes invalid with top groups,
so that one group cannot "see" the logbooks of the other groups.
Instead, one has to append the top group name to the URL, such as
**`http://your.host:8080/engineering`** or
**`http://your.host:8080/administration`**. Someone who does not know
the top group name cannot see the list of logbooks, so the groups
become completely independent of each other. If this is not wanted, it
can be changed by setting **`Show top groups = 1`** (see below).

## Logbook selection page

The following options control which logbooks the logbook selection page
and the logbook tabs show, and how users get back to that page.

### `Hidden = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

If this flag is **1**, the logbook is not displayed on the logbook
selection page and in the logbook tabs. This can be useful for logbooks
which are only accessed for backup or archiving and would clutter up the
logbook list for the normal user. To access hidden logbooks, one has to
enter the logbook URL directly, or use a bookmark.

### `Hide Comments = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

If this flag is **1**, the text of the logbook's **`Comment`** option
is not displayed on the logbook selection page.

### `Show top groups = 0|1`

*Section:* `[global]` only · *Default:* `0`

When using top groups, the root of the elogd server is not accessible
any more, to avoid cases where one group can "see" the logbooks of the
other groups. elogd then answers requests for the root with "404 Not
Found". If this is unwanted, the flag **`Show top groups`** can be
set to **`1`**, in which case a list of the available top groups is
shown.

### `Back to main = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

If this flag is **1**, the "*List*" button takes you back to the logbook
selection page instead of the list of entries of the current logbook.
The same applies when leaving the entry editor with "*Back*".

---

[Back to the overview](config.md)
