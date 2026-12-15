# Global options

The following options belong to the **`[global]`** section. Some of them
can also be put into a logbook section, as noted under *Section:*.

## `Port = <port>`

*Section:* `[global]` only · *Default:* `80`, or `443` with `SSL = 1`

Specifies the TCP port on which the server listens. Can be overridden
with the **`-p`** command line flag.

## `SSL = <0 | 1>`

*Section:* `[global]` only · *Default:* `0`

Turns on Secure Socket Layer transport. If SSL is on, one connects via
**`https://...`** to elogd. If the **`URL =`** option is used, make sure
to use **`https://...`** instead of **`http://...`** there. elogd reads
the certificate from `ssl/server.crt` and the private key from
`ssl/server.key` in the resource directory. The ELOG distribution
contains a simple self-signed certificate there. One can replace this
certificate and key with a real certificate to avoid browser pop-up
windows warning about the self-signed certificate.

## `SSL Passphrase = <passphrase>`

*Section:* `[global]` only · *Default:* none

If the private key `ssl/server.key` is encrypted, this option specifies
the passphrase needed to decrypt it when elogd starts. Without this
option, the key must not be encrypted.

!!! warning
    The passphrase is stored in plain text in `elogd.cfg`, so protect
    this file accordingly.

## `SSL certificate = <file>`, `SSL key = <file>`, `SSL chain = <file>`

*Section:* `[global]` only · *Default:* files in the `ssl` subdirectory

Certificate, private key and certificate chain used when **`SSL = 1`**,
all in PEM format. Relative file names are relative to the directory of
the configuration file. Without these options, `server.crt`, `server.key`
and, if it exists, `chain.crt` are taken from the `ssl` subdirectory of the
resource directory. The chain file contains the server certificate
followed by the intermediate certificates. If the key is encrypted, its
passphrase is given with **`SSL Passphrase`**. elogd has to be restarted
after a change.

!!! note
    The certificate shipped with ELOG is only meant for testing: its
    private key is public.

## `Verify SSL certificates = <0 | 1>`

*Section:* `[global]` only · *Default:* `0`

Applies to connections elogd makes to other servers via **`https://...`**,
like for the synchronization with a **`Mirror server`**. By default
(**`0`**), an invalid server certificate only produces a warning on the
console. If set to **`1`**, the certificate chain and the host name of the
server are verified, and the connection fails if the certificate is
invalid, expired, self-signed or issued for another host name.

## `SSL CA file = <file>`, `SSL CA path = <directory>`

*Section:* `[global]` only · *Default:* the default locations of OpenSSL

Trusted CA certificates (PEM format) for **`Verify SSL certificates = 1`**.
If neither option is given, the default locations of the OpenSSL
installation are used. On Windows, these usually do not exist, so a CA
file has to be specified there. To trust a server with a self-signed
certificate, put the certificate of that server into the CA file.

## `Interface = <interface>`

*Section:* `[global]` only · *Default:* all network interfaces

Specifies the network interface to listen on. Can be used if a computer
has several network cards, or to restrict access to the local host only,
in which case one can use 127.0.0.1 as the interface. Can be overridden
with the **`-n`** command line flag.

## `Resource dir = <directory>`

*Section:* `[global]` only · *Default:* the directory of `elogd.cfg`

Specifies the root directory for ELOG resources like help files, themes
and icons. Can be overridden with the **`-s`** flag when starting
elogd. *Changing this option requires a restart of elogd*.

## `Logbook dir = <directory>`

*Section:* `[global]` only · *Default:* subdirectory `logbooks` of the directory of `elogd.cfg`

Specifies the root directory for logbooks. Can be overridden with the
**`-d`** flag when starting elogd. The data of each logbook is stored in
a separate directory under this root directory, specified by the
**`Subdir`** option. *Changing this option requires a restart of
elogd*. Password files, log files and other files given with a relative
path are also looked up in this directory.

## `Language = <name>`

*Section:* `[global]` only · *Default:* `english`

The language setting determines the language of the elogd output.
Not affected by this setting are the configuration file options and the
commands specified with the optional **`Menu commands`** and
**`List menu commands`**, which have to be specified in English and are
translated automatically by elogd. The attribute names are unaffected by
the language setting and have to be translated manually.

If a language name is given (like "*german*", "*french*", "*spanish*",
"*dutch*" or "*brazilian*"; see the files in the `resources` directory
for all supported languages), elogd searches for a file named
**`resources/eloglang.<name>`** containing string translations from
English into that language. *If you create a new translation file,
please send it back to the author to be included in future
distributions*.

The online help is contained in the file
**`resources/eloghelp_<name>.html`**, like `eloghelp_english.html` or
`eloghelp_german.html`. These files are created by the script
**`helpgen/make_help.py`** of the source code from a common template
and one text file per language; for a new language, add a text file
there and the language to the script. If the file does not exist, elogd shows the English help
file, or the user guide on the ELOG web site if that is missing too.

## `charset = <name>`

*Section:* `[global]` only · *Default:* `ISO-8859-1`

Specifies the character set of the pages produced by elogd. Can be used
to switch to Russian or Asian fonts.

## `Logbook Tabs = [0|1]`

*Section:* logbook or `[global]` · *Default:* `1`

This flag controls the display of "*tabs*" on top of the logbook page,
which allow quick switching between logbooks.

## `Main Tab = <string>`

*Section:* `[global]` only · *Default:* none

If this option is present, an additional first tab is displayed which
takes you back to the main logbook selection page. The **`string`** is
used as the text of the tab.

## `Main Tab URL = <string>`

*Section:* `[global]` only · *Default:* none

Normally the main tab brings one back to the logbook selection page. If
one wants a different destination, such as a special web page outside
of ELOG, one can use this option to specify a full URL.

## `Welcome Title = <html code>`

*Section:* `[global]` only · *Default:* none

This optional HTML code is displayed in the title of the logbook
selection page. It can contain images via **`<img src="welcome.gif">`**.
These images must be stored in the resource directory or in the theme
directory.

The following line is an example Welcome Title, which displays an image
and a text below:

```text
Welcome title = <img src="welcome.jpg"><p><font size=5 color=white>Welcome to our Elog</font>
```

## `Page title = <string>`

*Section:* logbook or `[global]` · *Default:* `ELOG`, or `ELOG Logbook Selection` for the selection page

The string specified here is used for the title of the pages showing a
single entry. It is also used by most browsers for bookmark names.
<string\> can contain substitutions like \$<attribute\>, where
<attribute\> gets replaced by the attribute value of each entry. The
option **`Page title`** in the **`[global]`** section is used for the
logbook selection page.

## `List page title = <string>`

*Section:* logbook or `[global]` · *Default:* `ELOG <logbook>`

The same for the summary or find result page. This may include
substitutions as well, although attribute substitutions make no sense
here, since the summary page may contain many entries with different
attributes.

## `Selection page = <file>`

*Section:* `[global]` only · *Default:* none

When this option is present, a user defined file is displayed instead of
the logbook selection page. A relative file name refers to the logbook
directory. Alternatively, an absolute path can be used if the file name
starts with a **`"/"`** (Unix) or **`"\"`** or **`"x:"`** (Windows), and
if the option contains a URL starting with **`http://`** or
**`https://`**, the browser is redirected there. The file can be
completely customized to contain logos etc. As a template, the standard
selection page produced by elogd can be used.

## `Guest Selection page = <file>`

*Section:* `[global]` only · *Default:* none

The same for installations which have a global password file, so that
the logbook selection page is also password protected. It might be,
however, that some logbooks have guest access, in which case guest
access to the selection page should be allowed as well (maybe with only
a subset of the available logbooks). In that case this option can be
used to show a list of logbooks with guest access to users who are not
logged in. File names and URLs are treated like for
**`Selection page`**.

## `Protect Selection page = 0 | 1`

*Section:* `[global]` only · *Default:* `0`

Normally, one can see the logbook selection page without having to log
in. If one wants to require a login for the selection page, this switch
can be set to **`1`**. For this to work, the **`Password file = ...`**
option must be in the **`[global]`** section of the configuration file.

## `Expand Selection page = 0 | 1`

*Section:* `[global]` only · *Default:* `1`

If this option is not present or set to **`1`**, the logbook selection
page is expanded (all logbooks are shown if groups of logbooks are
present). If this option is **`0`**, only the group names are displayed.
If one clicks on a group, its logbooks are shown. Setting this option to
**`0`** only makes sense if one has so many logbooks that they would not
fit into a single browser window.

## `SMTP host = <host.domain>`

*Section:* `[global]` only · *Default:* none

This defines the SMTP host needed to send automatic email notifications.
You can get the host name from your email program or your local system
administrator.

## `SMTP username = <username>`

*Section:* logbook or `[global]` · *Default:* none

Some SMTP servers require authentication with a user name and password.
This option specifies the SMTP user name, while the option
**`SMTP password`** can be created or modified via the **`-t`** flag
when starting elogd. This is necessary since the password is stored
encrypted. To set your SMTP password, enter on the command line:

```text
elogd -t <your password>
```

## `SMTP port = <port>`

*Section:* logbook or `[global]` · *Default:* `25`

This defines the port on which the SMTP server is listening. Some newer
servers use port 587.

## `Logfile = <file>`

*Section:* logbook or `[global]` · *Default:* none

This option specifies a file which logs all login and logout activities
and successful user connections for logbooks with user level access. If
the **`Logging level`** (see below) is larger than 1, write and read
accesses can be logged as well. A relative file name refers to the
logbook directory.

## `Logging level = 1 | 2 | 3 | 4`

*Section:* logbook or `[global]` · *Default:* `2`

Specifies the logging level. The higher this value, the more information
is logged:

- **1:** Log only logins and logouts
- **2:** Log also write accesses
- **3:** Log also read accesses
- **4:** Log also every HTTP request

## `URL = <http[s]://host.domain[:port]/[subdir/]>`

*Section:* `[global]` (a logbook section can override it for redirections) · *Default:* derived from the browser request

If one of the following is true:

- elogd runs with *SSL* enabled
- elogd runs behind a proxy
- the automatic email notifications contain the wrong URL

then the URL under which elogd is running has to be specified manually
with this option. The URL has to contain the port number if it is not
the standard port 80, or 443 for SSL, and it has to contain the
directory if elogd runs behind a proxy, like

URL                                 | Condition
------------------------------------|-----------------------------
`URL = http://host.domain:8080/`    |if running on port 8080
`URL = https://host.domain/`        |if SSL is enabled (SSL = 1)
`URL = http://host.domain/subdir/`  |if running behind a proxy

This URL is then used for any redirection. For example, if one submits
a new entry, the URL in the browser reads
**...<logbook\>/?cmd=Submit&\...**, containing all the attributes etc.
After the submission, this page gets redirected to
**...<logbook\>/<ID\>**, where <ID\> is the ID of the new entry. For
the redirection via the HTTP "Location:" header, an absolute URL is
required. Since elogd cannot figure out the complete URL under which it
is running when accessed through an Apache proxy, this option is
necessary to tell elogd the complete URL.

## `Relative redirect = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

Under some circumstances, absolute redirection via a complete URL may
not work. If you access elogd in two different ways simultaneously, for
example directly and via a stunnel connection, a single absolute URL
cannot be used, because one connection starts with **http://** and the
other with **https://**. Another case is when the elogd server has a
dynamic IP address which changes from time to time. With
**`Relative redirect = 1`**, relative redirection is used. This uses
the current URL from the browser, whatever it is, and only specifies
the last part of the URL. Relative redirections were not allowed by
older versions of the HTTP standard, and problems have been reported
with the Safari browser, so this option should only be used when it is
really needed.

## `Usr = <name>`, `Grp = <name>`

*Section:* `[global]` only · *Default:* `elog`, or `nobody` and `nogroup` if these do not exist

The user and group to run elogd under when it is started by root.

## `Resolve host names = 0|1`

*Section:* `[global]` only · *Default:* `0`

Resolve remote host names if set to **1**. If set to **0**, only IP
addresses are stored in any log file. If the **`Hosts allow/deny`**
options are used with host names, this option must be set to **1**. If
turned on, the DNS server is contacted on each HTTP request to elogd,
which can slow down the server considerably if the DNS server is slow.

## `Trusted proxies = <list>`

*Section:* `[global]` only · *Default:* none (headers accepted from any client)

Comma-separated list of IP addresses of reverse proxies (like Apache or
nginx) in front of elogd, such as `Trusted proxies = 127.0.0.1`. The HTTP
headers `X-Forwarded-For`, `X-Forwarded-Host` and `X-Forwarded-User` are
then only accepted from these addresses and ignored for all other
clients. If this option is not present, these headers are accepted from
any client, as in previous versions.

!!! warning
    Since anybody who can connect directly to elogd can send these
    headers, it is **strongly recommended** to set this option whenever
    elogd runs behind a proxy, especially together with
    `Authentication = Webserver`, where `X-Forwarded-User` logs in a
    user without password.

## `Frame ancestors = <list>`

*Section:* `[global]` only · *Default:* only pages of the same server

By default, elogd tells browsers that its pages may only be embedded
(in a frame or iframe) by pages of the same server. This protects
against *clickjacking*, where a foreign web site shows ELOG pages in a
hidden frame and tricks users into clicking buttons there. If ELOG
pages should be embedded into pages of other web sites, for example
an experiment dashboard, list these sites here, separated by commas,
like `Frame ancestors = https://dashboard.example.org, *.example.org`.
Only list sites which you trust.

## `Allow clone = 0|1`

*Section:* `[global]` only · *Default:* `0`

Allows another elogd to clone this server with **`elogd -C <url>`**
(see [Mirroring](config-mirroring.md)). If set to **`1`**, elogd sends
its complete configuration file on request, and the password files of
the logbooks to their admin users. Otherwise these requests are
refused with the message "Cloning not allowed".

!!! warning
    The configuration file is sent without any login, to everybody who
    may connect according to **`Hosts allow/deny`**. Set this option
    only temporarily while cloning a server, and remove it afterwards.

??? note "Obsolete"
    The options **`Types`** and **`Categories`** come from ELOG 1.1.x.
    elogd reads them only to detect such an old configuration: if a
    logbook contains **`Types = ...`**, elogd shows an upgrade page
    instead of the logbook, which suggests replacing them by
    **`Attributes = Author, Type, Category, Subject`** together with
    **`Options Type = ...`** and **`Options Category = ...`**.

---

[Back to the overview](config.md)
