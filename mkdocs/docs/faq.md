# ELOG FAQ

**Frequently Asked Questions about usage and configuration**

Please also check the [ELOG Forum](https://elog.psi.ch/elogs/Forum).

------------------------------------------------------------------------

## How does one configure ELOG to display the last entry by default?

One can use the [Start page](config-logbook.md) option for that. The
entry

``` text
Start page = 0?cmd=Last
```

shows the last entry by default. To have the described behavior for all
logbooks, the above statement can be placed in the **`[global]`**
section.

## Are there any plans to implement a MySQL back end?

No. The idea behind **ELOG** is that it is a *simple to use, simple to
install* application. Many people use **ELOG** under Windows, and they
don't even know what MySQL means. Other people like the flat file
database format, because it's simple, easily accessible from other
programs, and it's easy to back up certain days or months of the
database (since the file names contain the date). Since **ELOG** should
be independent of any other package, a "switchable" back end between
the native **ELOG** format and MySQL would be needed, which is a lot of
work and not planned right now.

However, there are several contributions from other people who wrote
scripts to put ELOG entries into a MySQL database. One is available at
<https://elog.psi.ch/elogs/Forum/387>.

## Can I run the ELOG daemon from inside Apache or any other Web server?

No. The **ELOG** daemon was designed as a standalone server and it will
stay like that in the future. The reason for that is that **`elogd`**
should not rely on any other software. This is for example important for
many people running **`elogd`** under Windows, who have no clue how to
install Apache for Windows. The installation and maintenance of
**`elogd`** therefore become much simpler. To run **`elogd`** in
parallel to an Apache server on port 80, use Apache as a proxy,
following the instructions in the administrator guide
([Running elogd under Apache](adminguide.md#running-elogd-under-apache)).

## I can access my logbook without any password, isn't that a security problem?

By default, no password is used in **ELOG**. This can be useful for
public logbooks etc. that anybody should be able to read. To add
password security, read the documentation under [Access
control](config-access.md#access-control). The recommended setup is password file
security with guest access.

!!! warning
    Without SSL, passwords are transferred over the network in plain
    text and are therefore not secure. If this is a problem, a
    [secure](adminguide.md#secure-connections-howto) network connection
    should be used.

## I want a bookmark pointing to the last entry where an attribute has a certain value

Use the URL:

``` text
http://<your.host>/<logbook>/?cmd=Last&<attribute>=<value>
```

This executes the "*Last*" command using a filter with
**`<attribute>=<value>`**. The following URL displays the same page,
but also locks the attribute (checks the box next to `<attribute>`) so
that browsing (next, previous, first, last) only shows entries with that
attribute value:

``` text
http://<your.host>/<logbook>/?cmd=Last&<attribute>=<value>&l<attribute>=1
```

Note the "`l`" before the attribute name in the second parameter, as in
"`lAuthor=1`".

## I want a logbook with public read access (no password), but restricted write access

Use a logbook with user level access (password file), and add the
[Guest Menu commands](config-logbook.md) option to the configuration
file, like in the following example:

``` text
Menu commands = List, New, Edit, Reply, Find, Change password, Logout, Help
Guest menu commands = List, Find, Login, Help
```

If users access the logbook without supplying a user name, they are
treated as "guests" and see the "Guest menu commands", with which
one cannot submit or edit logbook entries. After clicking "Login",
users can log in with a user name and password and see the normal menu
commands, with which they can submit new logbook entries.

Optional self-registration is possible by specifying

``` text
Self register = 1
```

in the configuration file. New users can then create their own accounts
(see [Self register](config-access.md)).

## I have many logbooks with password files, so if I add a user or want to change a password, I have to do this for all logbooks, which is painful.

You can have several logbooks point to the same password file, or put
the [Password file](config-access.md) option into the **`[global]`**
section. If you then change a user or password in that file, the change
automatically becomes effective in all logbooks which use that file.

## How can I configure ELOG such that it displays something other than the entry list by default?

There is a simple trick. Use the [Start page](config-logbook.md)
option in **`elogd.cfg`** to redirect the start page to something else.
Here are some examples:

``` text
?npp=5                                  show the last 5 entries per page
?last=7                                 show the last 7 days (week)
?cmd=New                                show the new entry form
?cmd=Find                               show the "Find" page
?cmd=Search&<attrib>=<value>            search for entries with <attrib>=<value>
```

The various URLs can be copied from the browser's address bar when
doing various things there.

## I want to have additional commands specific to my logbook

New commands can be added for example with the
[Bottom text](config-logbook.md) option, like
**`Bottom text = bottom.html`**. To display all entries from the last
week and month with "Category = Info", one can put the following HTML
code into `bottom.html`:

``` html
<center>
<a href="?last=7&Category=Info">Info from last week</a> |
<a href="?last=31&Category=Info">Info from last month</a>
</center>
```

Note that the parameters **`last=7&Category=Info`** apply a filter to
the display. You can learn how to make these filters by looking at the
URL in your browser when you submit a "Find" command with certain
options.

## How does one configure ELOG to disable editing of existing entries? I want a logbook where one can enter entries but not change them afterwards.

This works with the option [Menu commands](config-logbook.md). By
default, commands like **`List, New, Edit, Delete, Reply, Duplicate,
Find, Config, Help`** are displayed and allowed. To prevent editing (and
deleting) of existing entries, remove the two commands and put the
following statement into **`elogd.cfg`**:

``` text
Menu commands = List, New, Reply, Find, Config, Help
```

This prohibits the execution of the commands "Edit" and "Delete".

## How can I track various revisions of an entry using the "Edit" command?

There are two ways:

- Add an attribute which keeps the revision dates and names as follows:

    ``` text
    Attributes = Author, ..., Revisions
    Locked attributes = Revisions
    Subst on Edit Revisions = $Revisions<br>$date by $long_name
    ```

    The "Revisions" attribute cannot be modified manually (since it's
    locked). On each edit, the date and the current author are appended
    to the previous revisions. The "`<br>`" puts a line break between
    the revisions. See [Locked Attributes](config-attributes.md) and
    [Subst on edit](config-subst.md).

- Create a thread for each entry. In addition to having the date and
  author of the different revisions, the content of each revision is
  kept. To revise an entry, one clicks "Reply" instead of "Edit" (one
  can disable the "Edit" command, for example). If one puts the
  following option into the configuration file:

    ``` text
    Reply string = ""
    ```

    then the reply contains the original text without the usual "`> `"
    at the beginning of each line. One can then edit the text and submit
    it. In the threaded list display, one then sees the different
    revisions as a thread.

## How can I enter a date which is different from the current one?

Usually, the current date and time are recorded when you add a new
entry. It might be, however, that one wants to enter "old" entries, or
some entries with a date in the future (like a to-do list with a due
date). To do that, one can add a new attribute (let's call it *Record
date*, to distinguish it from the predefined *Date*):

``` text
Attributes = Author, ..., Record date
Type Record date = date
Preset Record date = $date
Date format = %Y-%m-%d
List display = Record date, Author, ...
Start page = ?rsort=Record date
```

The *Preset Record date* statement sets the record date to the current
date, which can of course be changed when entering the entry. The
*List display* and *Start page* statements show the record date as the
first column in the summary display and also sort by it. The *Date
format* statement defines how the date is displayed. Since attributes of
[type](config-subst.md) "date" are stored as numbers, they are sorted
chronologically independent of the date format.

## I cannot get past the login page, it's always redisplayed even if I enter the right password?

This can happen if you change the login policy, for example move the
**`Password file =`** entry in the configuration file from a logbook
section to the **`[global]`** section or back. In that case some old
cookies could be stored in your browser, which confuse the system.
Please delete your cookies in the browser to resolve this problem. Read
your browser documentation on how to do that.

## How can I change an attribute for an entire thread? We have an attribute "open problem/fixed" which should be changed for the whole thread when the problem has been fixed.

This is a typical request of a bug-tracking setup. Someone enters a
request, opening a new thread. The expert(s) reply to the request,
and after a while, the request gets satisfied or the problem gets fixed.
If an attribute like "Status", having the options "open" and
"fixed", could be changed for the whole thread, one could very easily
search for all "open" problems.

Since this functionality is not implemented, an alternative strategy is
recommended: implement two (or more) logbooks. The first logbook has
open issues, the second one has fixed ones. When an entry changes state,
it simply has to be moved to the second logbook. This can be done by
adding the "Move to" command to the menu in the configuration file,
like:

``` text
Menu commands = List, New, Edit, Delete, Reply, Find, Move to, Config, Help
```

Note the additional ***Move to*** (see [Move to](config-logbook.md)).
This solution is even more elegant than having attributes changed in
whole threads, since one has two separate logbooks, and can treat the
second one more like an archive, make separate backups, or delete some
entries after some time, while keeping the open issues untouched.

## Can I use RSS feeds with password protected logbooks?

No. RSS feeds only work for logbooks which can be read without logging
in, for example via the [Guest Menu commands](config-logbook.md). The
feed (`elog.rdf`) is subject to the same access control as the rest of
the logbook, and RSS readers cannot log in to a logbook which requires a
user name and password.

## How can I mark a whole thread as open or closed?

Sometimes people want to mark a whole thread in some way. An example is
a to-do list, where they want a special icon on high-priority items, and
have this icon disappear once the task is finished. This can easily be
done with icons. The configuration could look like this:

``` text
Attributes = Author, Status, Subject
IOptions Status = icon1.gif, icon2.gif, icon4.gif
Preset Status = icon4.gif
Preset on reply Status = icon2.gif
Icon comment icon1.gif = Closed entry
Icon comment icon4.gif = Open entry
Thread display = $Author $Subject
Thread icon = Status
```

New entries get an exclamation mark icon, for example ("Preset Status =
..."). Replies to this entry get a reply icon. Once the thread should
be closed, one simply edits the top entry in that thread and changes the
icon. The icon1.gif from the distribution may not be ideally suited
for that, but one could make a green check mark icon, for example. The
[Thread display and Thread icon](config-lists.md) options make this icon
appear at the left side of the threaded display.

An alternative approach would be to use two logbooks. The first one
receives all new entries ("open items"). Once an entry (with its
replies) gets closed, it must be moved manually to the second logbook
("closed items"). This can be done with the "Move to" command (see
[Menu commands](config-logbook.md)). This way one nicely separates open
and closed items in two separate logbooks. One can still search both
logbooks at the same time if one checks "Search all logbooks" on the
"Find" page.

Since ELOG version 2.7.7, there is even a third way to do this. With
the line `Collapse to last = 1` in the configuration file (this is the
default, but it can be stated explicitly), select the "closed entry"
icon when writing the last entry of a thread that is ready to be marked
as closed. When the entries are viewed in "threaded" mode, the closed
entry icon appears on the last entry; and in "threaded, collapsed"
mode, the closed entry icon appears in the one line that represents the
whole thread (see [Collapse to last](config-lists.md)).

## Does ELOG have a spell checker?

No, but you can use the spell checker of your browser. All modern
browsers check the spelling in text fields, and also in the HTML editor
(CKEditor 5).

## Why are entries with large attachments submitted so slowly?

If email notifications are used, **`elogd`** has to pass these
attachments to the email server, which might take quite some time. Some
email servers don't even accept attachments if they are larger than a
few megabytes. In that case one can simply turn off the forwarding of
email attachments with

``` text
Email format = 111
```

This causes only the attachment names to be sent, not the attachments
themselves (see [Email format](config-email.md)). Alternatively,
[Max email attachment size](config-email.md) limits the size of
attachments sent by email; larger attachments are replaced by a link.

## The elogd daemon crashes from time to time, what can I do?

Bugs are constantly fixed in **`elogd`**, so an upgrade to the current
version is recommended as a first measure. If that does not help, the
key will be the reproducibility of the crash. I can only fix problems if
I can reproduce them. Sometimes it's related to strange logbook entries
which cause **`elogd`** to crash when they are edited. So if there is a
way to reproduce the problem, I need the files and configuration
related to it. If I can reproduce it in my local installation, I can
fix it pretty soon.

If that is not possible, an alternative is to run **`elogd`** under a
debugger, and do a stack trace if the program dies. Under Linux, this
can be done using the gdb debugger, which might look like this:

``` text
[~/elog]$ gdb ./elogd
GNU gdb Red Hat Linux (6.5-25.el5rh)
...

(gdb) run
Starting program: /afs/psi.ch/user/r/ritt/elog/elogd
elogd 2.7.5 built Dec  2 2008, 10:47:09 revision 2147
ImageMagick detected
Indexing logbooks ... test

Program received signal SIGSEGV, Segmentation fault.
0x08054beb in el_index_logbooks () at src/elogd.c:3892
3892       *p = (char)1;
(gdb) where
#0  0x08054beb in el_index_logbooks () at src/elogd.c:3892
#1  0x080b8774 in server_loop () at src/elogd.c:27565
#2  0x080bbdd5 in main (argc=1, argv=0xbfee5b54) at src/elogd.c:28923
(gdb)
```

So the basic command is to make a stack trace with "where" after a
segmentation fault. This tells me where in the code something went
wrong (in this case it was inside the function `el_index_logbooks()` at
line 3892). Please send me this information and I will then try to
figure out what was wrong.

## How can I create an ELOG entry automatically from a script?

The [User's Guide](userguide.md#elog-command-line-client) describes the
standalone "`elog`" utility, which can be used from a script or from
another program to submit an entry automatically. This works locally or
remotely, with optional attachments. Enter "`elog -h`" for a full
list of options. The `elog` utility is part of the distribution
and is installed in the same directory as the `elogd` daemon.

## I want to notify different people for different things, how do I set this up?

Assume you want to send an email notification to person A for a problem
report, to person B for a problem fix, and so on. The simplest way is to
use the [`Email <attribute> <value> = <email address>`](config-email.md)
syntax. So you could set up the following configuration:

``` text
Attributes = Author, Type
Options Type = Problem Report, Problem Fix
Email Type "Problem Report" = person.a@elog.com
Email Type "Problem Fix" = person.b@elog.com
```

If you want to select email addresses directly from a list, you can set
it up as follows:

``` text
Attributes = Author, Notify
MOptions Notify = Person A, Person B
Email Notify "Person A" = person.a@elog.com
Email Notify "Person B" = person.b@elog.com
```

This way you can select one or more people to be notified from the
predefined list for each entry.
