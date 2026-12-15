# Mirroring

Sometimes it can be useful to have the same ELOG logbook on two
different computers. This might be the case if you travel with your
laptop but want to keep the logbooks from your desktop computer on the
laptop. The problem is that if you add an entry on your laptop, the
logbooks on the laptop and the desktop get out of sync. Merging the
ELOG database files does not help, since two entries could be made on
the same day on the laptop and the desktop, which would lead to a
conflict in that day's database file.

To solve this problem, *mirroring* was introduced in version 2.5.0.
It synchronizes one elogd server with a number of other servers on a
per-entry basis. No additional software is needed, only two elogd
servers talking to each other. The synchronization can be started
manually or periodically. If entries are changed, added or deleted on
both sides, they get merged properly during synchronization. To
minimize network traffic, each elogd server calculates an MD5 checksum
for each entry, and only these checksums are exchanged first. Entries
are transferred only when their checksums differ.

To set up mirroring, install elogd on two machines (for testing
purposes this also works on one machine with two elogd servers running
on different ports). This can be done in two ways:

1.  **Automatic configuration**

    A complete elogd server can be copied to a secondary server with the
    *clone* command. Assume the existing server resides at
    **`http://master.your.domain/`**, and you want to mirror this server
    to a new location at **`http://slave.your.domain/`**. Install the
    ELOG package on the slave machine, and then execute on the slave:

    ```text
    elogd -C http://master.your.domain
    ```

    or

    ```text
    elogd -C https://master.your.domain
    ```

    for a remote server using SSL. You have to put
    **`Allow clone = 1`** temporarily into the `[global]` section of
    `elogd.cfg` on the existing server to allow cloning.

    !!! warning
        **`Allow clone = 1`** gives password-free access to the
        configuration and the password files of your existing server, so
        remove it immediately after you have finished cloning.

    This command makes elogd retrieve the configuration file from the
    master and, after asking, all password files and logbook entries.
    elogd adds **`Mirror server = <URL>`** with the master's URL to the
    `[global]` section of the new configuration file and comments out a
    **`URL =`** statement. Both servers must be version 2.5.4 or later.
    In case of trouble, you can turn on verbose messages:

    ```text
    elogd -v -C http://master.your.domain
    ```

    which could give some hints. If a logbook on the master server uses
    restricted access, elogd asks for the user name and password of an
    admin user. After everything has been transferred, you can start
    elogd in the normal way.

2.  **Manual configuration**

    First, copy `elogd.cfg` from the master to the slave server. Make
    sure that the files are identical (except for the port setting if
    you run two servers on the same machine). Then add the following
    options. They are normally put into the `[global]` section of the
    configuration file.

## `Mirror server = <URL-list>`

*Section:* logbook or `[global]` · *Default:* none

This option specifies one or more mirror servers, separated by commas.
Each URL must contain the host, port and possible subdirectory of the
remote server, as if you would access it through your browser. A URL
without `http://` or `https://` uses plain HTTP. A typical statement
looks like:

```text
Mirror server = myhost.mydomain.org:8080, http://another.server.org/elog/, https://yet.another.org
```

The URL should not contain any logbook name, as this gets added
automatically. The second example contains a subdirectory, which is
typically used if elogd runs behind an Apache proxy. The third example
shows a server using SSL. If this option is present, a
**`Synchronize`** command appears in the menu of the logbook, and admin
users see a link *"Synchronize all logbooks"* on the logbook selection
page.

## `Mirror config = 0 | 1`

*Section:* logbook or `[global]` · *Default:* `0`

Normally, only the logbook entries are mirrored. With this option set
to **`1`**, the logbook sections of `elogd.cfg` are mirrored as well.
Only the individual logbook section is mirrored, not the `[global]`
section. Settings which are specific to one server, for example the
**`URL =`** statement, should therefore be kept in the `[global]`
section, so that they are not mirrored between servers. The
configuration is only compared after a first synchronization of the
logbook; if it was changed on both sides, a conflict is reported and
has to be resolved manually.

## `Mirror cron = Minute Hour Day Month Weekday`

*Section:* `[global]` only · *Default:* none (no periodic mirroring)

This option turns on periodic mirroring of all logbooks which have a
**`Mirror server`** and are not excluded with **`Mirror exclude`**. The
format is similar to that of the UNIX **`cron`** command: five values
separated by blanks. Each value can be an asterisk, which means all
possible values, a number, a range like `7-18`, or a comma-separated
list of numbers and ranges. Step values like `*/5` are not supported.
elogd checks the schedule once every minute. It is explained most
easily with examples:

| Mirror cron       | Meaning                                       |
|-------------------|-----------------------------------------------|
| `0 3 * * *`       | Every night at 3:00                           |
| `30 7,19 * * *`   | Every day at 7:30 and 19:30                   |
| `0 7-18 * * *`    | Once every hour from 7:00 to 18:00            |

Valid ranges for each value are:

| Item    | Range                                |
|---------|--------------------------------------|
| Minute  | 0-59                                 |
| Hour    | 0-23                                 |
| Day     | 1-31                                 |
| Month   | 0-11 with 0=January, 1=February, etc. |
| Weekday | 0-6 with 0=Sunday, 1=Monday, etc.    |

!!! warning
    The day, month and weekday values do not work as in UNIX `cron`.
    Mirroring is started when the minute and the hour match and either
    both day and month match, or the weekday matches. The month is
    counted from 0 (January) to 11 (December). In the weekday field, an
    asterisk is not treated as "all values" but as 0, so it matches only
    on Sundays. As a consequence, `30 7 1,15 * *` runs on the 1st and
    15th of each month **and** on every Sunday, and `0 7-18 * * 1-5`
    runs every day, because day and month `*` always match. To restrict
    mirroring to certain weekdays, use a day that never matches, like
    `0 7-18 0 * 1-5` for every hour from Monday to Friday; to restrict
    it to certain days of the month, use a weekday that never matches,
    like `30 7 1,15 * 7`.

If mirroring is turned on, it is advisable to turn on logging with the
[**`Logfile =`**](config-global.md#logfile-file) option, so that one
can inspect the log file to see whether mirroring works correctly.

## `Mirror user = <name>`

*Section:* logbook or `[global]` · *Default:* none

If periodic mirroring is used via the **`Mirror cron =`** statement and
the remote logbook uses user-level access, this statement specifies the
user name which is used to log in to the remote logbook. The password
is taken from the local password file and has to match the password in
the remote password file, otherwise access is denied. The user name is
typically the login name of the administrator. When synchronizing from
the browser, the user name and password of the logged-in user are used
instead.

## `Mirror simulate = 0 | 1`

*Section:* logbook or `[global]` · *Default:* `0`

If one wants to try out mirroring without causing any harm, one can
turn on this flag. During synchronization, entries are compared and
the necessary transfers are displayed, but not executed.

## `Mirror exclude = 0 | 1`

*Section:* logbook or `[global]` · *Default:* `0`

By default, all logbooks are mirrored. Individual logbooks can be
excluded from mirroring by putting **`Mirror exclude = 1`** into their
logbook section of the configuration file (**not** the `[global]`
section, which would exclude all logbooks). This applies to periodic
mirroring, to *"Synchronize all logbooks"* and to the command line
synchronization of all logbooks. The **`Synchronize`** command inside
an excluded logbook still works.

## Synchronization

If **`Mirror server`** is present in the configuration file, a new menu
command **`Synchronize`** appears on the logbook page. Clicking on this
command starts the synchronization:

![](img/sync.gif)

On the left side one sees the entry IDs. Entries which are equal locally
and remotely are not displayed. To detect changes, the local server keeps
a copy of the remote checksums from the last synchronization in a file
ending in `.md5` in the logbook root directory, one per logbook and
remote server. Here are the rules for
synchronization:

- If an entry has been modified locally but not remotely, it is
  submitted to the remote server.
- If an entry has been modified remotely but not locally, it is
  retrieved from the remote server and saved locally.
- If an entry has been modified remotely and locally since the last
  synchronization, an error is shown that the entries are conflicting.
  In that case one has to merge the entries manually and delete the
  entry on one side.
- If an entry has been deleted locally, it is deleted remotely, unless
  it has been modified remotely, in which case it is retrieved again.
- If an entry has been deleted remotely, it is deleted locally, unless
  it has been modified locally, in which case it is submitted again.
- If a new entry exists locally, it is submitted.
- If a new entry exists remotely, it is retrieved from the remote server
  and saved locally.
- If new entries exist locally and remotely having the same entry ID,
  the local entry is moved to an ID higher than all local and remote
  IDs, then the remote one is retrieved. Care should be taken if
  external links (such as **`elog:123`**) to the local entries are used,
  since they will afterwards point to the wrong entry.
- Entries which are currently locked for editing on the local server
  are skipped.

When synchronizing from the browser, deletions are only listed first;
they are executed after clicking on the link *"Click here to delete
... entries"* below the list. Periodic mirroring executes deletions
directly.

Synchronization can also be started from the command line, for example
from a script. **`elogd -m`** synchronizes all logbooks and only lists
the entries which should be deleted, while **`elogd -M`** also deletes
them.

By starting the synchronization on one elogd server, this server becomes
the client and the other one becomes the server. This means that the
local server actively compares the local and the remote entries, and
updates one or the other if necessary. The remote server does not need
any mirror option in its configuration file, since the local server
acts like a web browser to send entries to and retrieve entries from
the remote server. The remote server may however also contain mirror
settings in its configuration file; this way the synchronization can be
started from both servers.

---

[Back to the overview](config.md)
