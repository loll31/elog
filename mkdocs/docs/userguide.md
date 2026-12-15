# ELOG User's Guide

*How to get the most from your ELOG server*

------------------------------------------------------------------------

## A Quick Intro

**ELOG** is part of a family of applications known as *weblogs*. Their
general purpose is:

1.  to make it easy for people to put information online in a
    chronological fashion, in the form of short, time-stamped text
    messages ("*entries*") with optional markup for presentation,
    and optional file attachments (images, archives, etc.);
2.  to make it easy for other people to access this information through
    a Web interface, browse entries, search, download files, and
    optionally add, update, delete or comment on entries.

**ELOG** is a remarkable implementation of a *weblog* in at least two
respects:

- its simplicity of use: you don't need to be a seasoned server
  operator or an experienced database administrator to run **ELOG**.
  One executable file (under Unix or Windows), a simple configuration
  text file, and it works. No Web server or relational database is
  required. It is also easy to translate the interface into the
  appropriate language for your users.

- its versatility: through its single configuration file, **ELOG** can
  be made to display an infinite number of variants of the *weblog*
  concept. There are options for what to display, how to display it,
  what commands are available and to whom, access control, etc.
  Moreover, a single server can host several *weblogs*, and each
  *weblog* can be totally different from the rest.

  This is actually a problem when writing a User's Guide, because
  **ELOG** servers, and individual *weblogs* on one server, can vary
  wildly in appearance and functionality. This guide only attempts to
  cover the main concepts of importance for **ELOG** users, describing
  the default "*out-of-the-box*" setup and how that behavior may have
  been modified by the server administrator.

## What Words Mean Here

Just to be clear, here are some definitions of terms that will be used
throughout the guide:

- **ELOG server**: the machine on which the **ELOG** server (`elogd`)
  runs. Its operating system (Windows/Unix/Linux/macOS) and status
  (server/desktop) are not important, and of course it will probably do
  many other things besides.
- **ELOG administrator**: the person who has the authority to modify
  the **ELOG** configuration file `elogd.cfg` on the server. This may be
  an actual system administrator, a normal user of a server, or just the
  owner of a Windows PC.
- **logbook**: a *weblog* made available by the **ELOG** server. There
  may be many distinct logbooks on one server.
- **entry**: an individual piece of information in a logbook. It can be
  as basic as a text message with a time stamp, or carry much more
  information: attributes (see below), formatted text, links, attached
  files, etc.

## Accessing an ELOG server and its logbook(s)

To access a logbook, point your Web browser at the appropriate URL. With
the example configuration file, which sets `Port = 8080`, the URL for a
local ELOG server is **`http://localhost:8080/<logbookname>`**. The
logbook files are stored in the directory **`<logbookname>`**, which is
a subdirectory of the logbook root directory defined by the
administrator. See the [administrator guide](adminguide.md) and the
[configuration options](config-logbook.md) on how to create a new
logbook.

If several logbooks are defined on the server, the entry page may be a
list of all logbooks, with their descriptions, numbers of entries, and
links to enter the logbook you want to use.

Alternatively, you may be taken directly to a specific logbook. By
default you will see a list of entries, but the administrator may have
defined a different "*start page*" for the logbook, like the list of
the day's entries, or directly the last entry, etc. (depending on what
is most convenient for that logbook's purpose).

Each entry in a logbook is identified by a unique ID, which is the last
part of the URL when that entry is displayed. This ID can be used to
create a bookmark in a browser pointing directly to a specific entry.

Access to a logbook may be controlled in several ways: it may be open
for all to read; it may require each user to have an individual user
account (login name) and password, possibly with read-only "*guest*"
access for users who are not logged in; and access may be granted or
denied depending on the address of the computer you are using. See
[Access control](config-access.md) for details.

## Viewing information in ELOG

There are two main viewing modes in a logbook:

- the "**entry**" view: this is when only one entry is displayed on
  screen (for example if you click on one in a list). Here are the
  various parts of the display:
    - if there are several logbooks on the **ELOG** server, you will see
      a row of "*tabs*" at the top with the names of all the logbooks.
      These are links that allow you to switch quickly between logbooks
      (*this may be disabled*).

    - below is a title bar with the name of the current logbook on the
      left, and the **ELOG** logo on the right. If you are logged in,
      there will be a "`Logged in as "<full name>"`" reminder in
      between.

    - next is the "*menu bar*": on the left is a series of links or
      buttons for **ELOG** commands available to you. These are explored
      in the sections below (*different users may see different
      menus*). On the right is a "*VCR-like*" set of buttons for
      browsing to the first, previous, next and last entry, also
      explained later (*this may be disabled*).

    - after these comes the actual entry information. It always starts
      with the entry time stamp, and may be followed by up to 100
      "*attributes*". These are like fields in a database and have been
      defined specifically for the current logbook. Each attribute has a
      checkbox beside it, explained below (*this may be disabled*).

    - the full-width box below holds the textual content (message) of the
      entry. This can be plain text, HTML, Markdown or ELCode. Note that
      for some special applications (say, a photo album or an event log)
      the attributes and/or the attached files may be enough
      information, so this field may not always be present.

    - finally, one or more attached files (that were uploaded to the
      server when the entry was created or edited) may be offered as
      clickable links for download or viewing, along with the file name
      and size. If these are images, they may be displayed directly on
      the page.

    At the bottom of every page is a common "*footer*" for the logbook.
    By default this is just a link to the **ELOG** home page, but it may
    be customized locally (typically to provide a navigation bar and
    links for integration with other Web sites).

- the "**list**" views: these are lists of entries, resulting either
  from a "*Find*" command or from shortcuts such as the "*Last day*"
  and "*Last x entries*" commands (more on this below). This mode has
  many options, including:
    - a "*summary*" view: one entry per row in a table. Some attributes
      may not be displayed. If the entry text is displayed (or its first
      few lines), it goes into the rightmost column.

    - a "*full*" view: entries appear beneath one another, with
      attributes on one line and the text (and attachments, if present)
      below. Images may be displayed or just linked to.

    - a "*threaded*" view: entries are grouped together with their
      replies.

    - entries may appear most recent first, or in reverse order.

    - menus on list views are different from the entry view menu. By
      default they contain commands like "*New*", "*Find*", "*Select*",
      "*Import*", "*Config*", "*Last day*" and "*Help*", but they may
      have been customized by the administrator.

    Each entry in these lists has a link (usually its ID or its date)
    to the corresponding entry view.

## Browsing around and finding things

There are several interesting ways to peruse the information in a
logbook:

- *weblogs* are often used for applications where chronology (time) is
  relevant, so a very common approach is to look at "*what happened
  last*". In **ELOG** there are shortcuts for searches that display the
  last day's (24 hours) entries, or the last *n* entries (regardless of
  age). Note that the menus on the list views of these commands are a
  bit special: they contain the same command that created them, but with
  the search "*interval*" doubled. From the "*Last day*" list you can
  get the "*Last 2 days*" list, from that one the "*Last 4 days*", etc.,
  and similarly for "*Last 10 entries*", "*Last 20 entries*", etc.,
  making it easy to quickly go back in time.
- another useful method, very specific to **ELOG**, is "*filtered
  browsing*", again a shortcut for specific searches. In the entry
  view, the "*VCR*" buttons normally let you see the previous, next,
  first or last entry in the logbook. However, if in the current entry
  you check one (or more) of the checkboxes in front of the attributes,
  only entries having the same value for the checked attribute(s) will
  be displayed by the browse buttons. Thus you can quickly flip through
  all the entries you submitted yourself, or those of a certain
  type or category, depending on what attributes have been defined.
- for custom searches there is the query form given by the "*Find*"
  command. It lets you look for entries between two dates, with
  particular values for any attribute, or containing specific text
  (text fields are treated as regular expressions). If you fill in
  several fields, only entries that meet **all** criteria will be
  selected. Possible options include the sort order, summary or threaded
  display of the results, printer-friendly formatting, showing
  attachments or not, export to CSV or XML, and searching through all
  logbooks on the **ELOG** server (if applicable).

## Adding stuff to a logbook

If you have "*write access*" to a logbook, you may use the "*New*",
"*Edit*", "*Reply*" and "*Delete*" commands (the administrator decides
which of them are available to whom).

For the quality of the information committed to the logbook, you need
to understand and use these as well as possible. Here are some of the
important features of each command:

- **New**:
    - you will not be able to save your entry unless all attributes
      marked with a red star (<span style="color:red">\*</span>) are
      filled in.
    - some attributes may be pre-filled from system variables (like your
      user name). Pre-filled attributes may still be editable or
      read-only (like the entry creation date).
    - attributes may be text fields, list boxes (up to 100 values),
      radio buttons, checkboxes, or date fields. There is also a special
      type of attribute where several values are listed on a line with
      checkboxes, and you can check as many values as needed.
    - URLs in attributes (`http://...`, `https://...`, `ftp://...`,
      `mailto:...`) are automatically converted to links.
    - in addition to the above URLs, you can enter a tag
      **`elog:<id>`**, which references another entry in the same
      logbook. The tag **`elog:<logbook>/<id>`** references an entry in
      another logbook on the same server. The tag **`elog:<id>/<n>`**
      references attachment number *n* of an entry. To reference an
      attachment of the current entry, use **`elog:/<n>`**. An anchor
      inside an entry can be referenced with **`elog:<id>#<anchor>`**.
    - the text field, if present, may be pre-filled with a template if
      entries need to have a common, consistent format across the
      logbook. There may also be a comment above it to explain local
      rules and conventions, upload rules, etc.
    - the "*Encoding*" radio buttons select how the text is written:
      *HTML* (with the CKEditor 5 WYSIWYG editor), *Markdown*, or
      *plain* text. *ELCode*, the markup of older ELOG versions, is only
      offered if the administrator enabled it. Which encodings are
      offered and which one is preselected is defined by the options
      [Allowed encoding and Default encoding](config-editing.md).
    - with *Markdown* and *ELCode*, the "*Preview*" button switches a
      split view on and off: the text on the left, the formatted result
      on the right. The result follows the text while typing, at most
      once per second, and both sides scroll together. The browser
      remembers whether the split view is on. With *HTML* and *plain*
      text, "*Preview*" shows the whole entry as it will look.
    - a logbook may be configured to send a notification email to various
      recipients each time an entry is submitted. You can check
      "*Suppress Email notification*" if this is not wanted. The
      administrator may have checked this box by default, in which case
      you need to uncheck it explicitly to send the email. Then again, you
      may not have a choice (note that notification recipients may or may
      not be disclosed).
    - if the logbook allows attachments, there is an attachment field
      with a "*Browse*" button and an "*Upload*" button at the bottom of
      the form, and an area where you can drop files. Use these to pick
      one or more files on your local computer; they are uploaded to the
      **ELOG** server. Up to 50 files can be attached to an entry.
      **ELOG** creates thumbnails for attached images (JPEG, PNG, GIF and
      BMP) itself; for other formats like PDF or PostScript, thumbnails
      require ImageMagick on the server (see
      [Thumbnail size](config-editing.md)).

    !!! note
        There is an upper limit on the size of uploads. By default it is
        10 MB, but it can be changed by the administrator with
        [Max content length](config-editing.md).

- **Edit**:
    - normally the Edit form will have all the values of the existing
      entry in its fields for modification. However, sometimes you may
      see fields that have been blanked or replaced if this makes sense
      for a particular logbook application (e.g. a "*Last modified by*"
      field).
    - the "*Resubmit as new entry*" checkbox only appears on Edit forms.
      If it is unchecked, the modified entry keeps its original creation
      time stamp. If it is checked, the modified entry becomes the latest
      in the logbook, as if it had just been created. Again, it is
      possible that this is checked by default, or disabled altogether in
      some logbooks.
    - managing attachments through this form is easy. If all you want to
      change are the attributes or the text, don't touch the attachments
      at the bottom and the original attachments will be preserved. If
      you want to add an attachment, upload it as for a new entry. To
      remove an attachment, click the "*Delete*" button next to its
      name.
- **Reply**:
    - this command creates a new entry, but with the current entry's text
      "*quoted*" (by default with "`> `" in front of each line) in the
      compose form, much like when replying to an email.
    - the new entry has a special "*In reply to*" field with a link to
      the original entry; the latter also gets a "*Reply*" field with a
      link to the new entry. In the threaded list view, an entry and all
      its replies are shown together as a thread.
- **Delete**:
    - there is no "*Recycle bin*": once you have confirmed the
      deletion of an entry, it is gone for good, together with its
      attachments, so be careful! The same holds for the deletion of an
      attached file.

## Miscellaneous tips & tricks, things to be aware of

- you can link directly to a specific entry by its URL, using the
  entry ID (from another entry or an external Web page). It is also
  possible to link to a search result this way: use the "*Find*"
  form to compose a query that results in exactly what you want
  (either a single entry or a list of entries). Copy the URL of that
  result page from your browser, and use it as the target for your
  link.

- you cannot search entries for attachments by their file name.

- attributes that consist of just a checkbox ("*boolean*") can be
  searched for the checked (`1`) or unchecked (`0`) state in the
  "*Find*" form. You can also start from an entry where that attribute
  is unchecked and use "*filtered browsing*" to flip through all other
  entries where it is also unchecked.

- as mentioned above, the "*Reply*" command only provides a basic
  comment/chat facility; a full-blown discussion board is not
  **ELOG**'s purpose. If a logbook has a very specific purpose and
  format (picture gallery, event log, file library, etc.), it might be a
  good idea to disable that command there and move all
  chats/comments/discussions to a separate, dedicated logbook to avoid
  "*visual pollution*".

- it is important to understand that the **ELOG** server is a
  "*single-process*" and "*non-streaming*" application. In practice
  this means that:
    - only one request is processed at any one time by the server.

    - uploading or downloading an attachment file is a single request,
      and causes the entire file to be loaded into server memory while
      the request is being processed.

    This is normally not a problem for the sort of short, text-mode
    entries **ELOG** is designed to support. However, if a user starts
    to upload or download a large attachment file (or image) over a slow
    link, all other users of that **ELOG** server have to wait for that
    transfer to finish before they can access any logbook on that
    server. This is why there is a limit on the size of attachments, and
    why **ELOG** should not be used to distribute large files under
    intensive multi-user conditions.

- you can use bookmarks to pre-populate various attributes when
  submitting an **ELOG** entry. This can be useful if the same person
  often creates similar entries from the same PC. For example, with a
  bookmark of the form:

        http://your.host/your_logbook/?cmd=New&pAuthor=joe&pType=Info

    a new entry is created, with the "*Author*" field pre-populated
    with "*joe*" and the "*Info*" value preselected for the "*Type*"
    field. The same is possible for any attribute defined in the logbook
    (note the leading "p" in front of the attribute name). Thus you can
    define a set of bookmarks for various types of logbook entries.

## elog command line client

In addition to submitting logbook entries through the Web interface, you
can use the standalone "*client*" program **`elog`**, which is part of
the distribution. It submits new entries, replies, and edits of existing
entries, or downloads entries.

The parameters are:

``` text
elog -h <hostname> [-p port] [-d subdir]
                              Location where elogd is running
     -l logbook/experiment    Name of logbook or experiment
     -s                       Use SSL for communication
     [-v]                     For verbose output
     [-u username password]   User name and password
     [-f <attachment>]        (up to 50 attachments)
     -a <attribute>=<value>   (up to 50 attributes)
     [-r <id>]                Reply to existing message
     [-q]                     Quote original text on reply
     [-e <id>]                Edit existing message
     [-w <id>|last]           Download existing message (last message)
     [-x]                     Suppress email notification
     [-n 0|1|2|3]             Encoding: 0:ELCode,1:plain (default),2:HTML,3:Markdown
     -m <textfile>] | <text>
```

Arguments with blanks must be enclosed in quotes. The message text can
either be given on the command line, piped in like

``` text
cat text | elog -h ... -l ... -a ...
```

or read from a file with the **`-m`** flag. Multiple attributes and
attachments can be supplied. If attributes with multiple possible values
are defined in a logbook (via the
[MOptions](config-attributes.md) option), the values can be
separated with a "`|`", like **`-a "<attribute>=<value1> | <value2>"`**.

!!! note
    The default port is 80, also with **`-s`**. If elogd runs on a
    different port, for example 8080 or 443 for SSL, specify it with
    **`-p`**. If elogd runs under a subdirectory of a Web server (for
    example behind an Apache proxy), specify that directory with **`-d`**.

When editing an entry with **`-e`**, only the attributes given with
**`-a`** are changed, and the text is only replaced if a new text is
given on the command line or with **`-m`**. With **`-w <id>`** or
**`-w last`**, the entry is downloaded and printed together with its
attributes.

With **`-s`**, **`elog`** checks the certificate of the server against
the certification authorities installed on the system and the host name
given with **`-h`**. If the check fails, for example for a self-signed
certificate or if the server does not send its intermediate
certificates, it prints the warning "Possibly invalid certificate" with
the reason and continues. Additional CA certificates can be given in
the environment variable **`SSL_CERT_FILE`**.

**`elog`** exits with status 0 on success and 1 on any error, for
example if elogd cannot be reached or reports a missing required
attribute, so scripts can check whether an entry was submitted.

The **`elog`** program makes it possible to submit logbook entries
automatically from the system or from scripts. In some shift logbooks
this feature is used to enter alarm messages automatically into the
logbook.

## RSS Feed

RSS (RDF Site Summary or Really Simple Syndication) is a Web feed
format to publish new or updated ELOG entries. This is a bit like the
email notifications present in ELOG, but the RSS system does not go
through an email reader, but through a dedicated RSS reader. This helps
to separate ELOG updates from other email or spam. An RSS "channel" can
be subscribed to, so one gets notified whenever a new or updated entry
exists. You can use a dedicated RSS reader or aggregator, or a browser
extension for reading feeds.

To obtain the RSS feed, simply request the file **`elog.rdf`** from a
logbook. For the ELOG forum, the URL is

[`https://elog.psi.ch/elogs/Forum/elog.rdf`](https://elog.psi.ch/elogs/Forum/elog.rdf)

Enter this URL in your feed reader to subscribe to that logbook.
Standalone RSS readers can also notify the user of new entries with
dialog boxes and sounds. For a list of available RSS aggregators, see
[here](https://en.wikipedia.org/wiki/Comparison_of_feed_aggregators).
The number of entries and the title of the feed can be configured with
the options [RSS Entries and RSS Title](config-attributes.md).

!!! note
    The RSS feed only works for logbooks which can be read without
    logging in, for example with
    [Guest Menu commands](config-logbook.md). Feed readers cannot log in
    to a password-protected logbook.
