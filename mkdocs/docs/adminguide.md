# ELOG Administrator's Guide  

*How to set up and run your very own ELOG server*

---

## Installing and running on Linux  


### Installation from the RPM or Debian package

ELOG is available as an RPM package (Red Hat, Rocky, Alma 9) and as a
Debian package (Debian 12, Ubuntu 22.04 and later), for Intel (x86_64)
and ARM (aarch64) processors. Get the file
**`elog-x.x.x-x.el9.x86_64.rpm`** or **`elog_x.x.x-x_amd64.deb`** from
the [releases](https://gitea.psi.ch/ritt/elog/releases) page and execute
as root **`dnf install ./elog-x.x.x-x.el9.x86_64.rpm`** or
**`apt install ./elog_x.x.x-x_amd64.deb`**. This installs the
**`elogd`** daemon in **`/usr/local/sbin`**, the **`elog`** program in
**`/usr/local/bin`** and the man pages in **`/usr/local/man`**. The
resource files (themes, scripts, language files) and the demo logbook
are installed under **`/usr/local/elog`**, together with the example
configuration **`elogd.cfg.example`**, which is copied to
**`/usr/local/elog/elogd.cfg`** if that file does not exist yet. An
existing **`elogd.cfg`** is never overwritten. The package creates the
user and group **`elog`**, under which elogd runs, and a self-signed
certificate for https in **`/usr/local/elog/ssl`** (if the
**`openssl`** command is installed). To start the daemon now and at
each boot, enter

``` text
systemctl enable --now elogd
```

It listens on the port specified in **`/usr/local/elog/elogd.cfg`**,
which is 8080 in the example configuration. So one can connect with any
browser to the URL:

- `http://localhost:8080`

After changing **`elogd.cfg`**, the daemon re-reads it with
**`systemctl reload elogd`**. Removing the package stops and disables
the service.

On Linux systems without systemd, elogd can be started with
**`elogd -D -c /usr/local/elog/elogd.cfg`** from a startup script.

### Installation from the source code

Download the latest **`elog-x.x.x-Source.tar.gz`** archive from the
[releases](https://gitea.psi.ch/ritt/elog/releases) page and expand it with
**`tar -xzvf elog-x.x.x-Source.tar.gz`**, or clone the git repository as
described on the [download](download_info.md) page.

Make sure you have a C++ compiler, [CMake](https://cmake.org) and the
OpenSSL development package (**`libssl-dev`** on Debian and Ubuntu,
**`openssl-devel`** on Red Hat and its derivatives) installed. ELOG is
built with CMake:

``` text
cd elog
cmake -S . -B build
cmake --build build
```

This creates the executables **`elogd`** and **`elog`** in the directory
**`build`**. Optional features are turned on or off in the first cmake
command:

| CMake option | Default | Meaning |
|--------------|---------|---------|
| **`-DUSE_SSL=ON/OFF`** | ON | https support with OpenSSL |
| **`-DUSE_LDAP=ON/OFF`** | OFF | LDAP authentication |
| **`-DUSE_PAM=ON/OFF`** | OFF | PAM authentication |
| **`-DUSE_KRB5=ON/OFF`** | OFF | Kerberos authentication |
| **`-DUSE_ASAN=ON/OFF`** | OFF | compile with the address sanitizer to find memory errors (for debugging, best in a separate build directory) |

The executables can then be copied to a convenient place like
**`/usr/local/bin`** or **`~/bin`**. Alternatively,
**`sudo cmake --install build`** (or **`sudo make install`** in the
directory **`build`**) installs the daemon **`elogd`** to
**`/usr/local/sbin`**, **`elog`** to **`/usr/local/bin`**, the man
pages to **`/usr/local/man`** and the other files to
**`/usr/local/elog`**. Like the packages, it creates the user
**`elog`**, the configuration file **`elogd.cfg`** and the SSL
certificate if they are missing, without overwriting an existing
configuration. On Linux it also installs the systemd service
**`elogd.service`**, on macOS the launchd service
**`ch.psi.elogd.plist`**. Another directory can be chosen with
**`-DCMAKE_INSTALL_PREFIX=<dir>`**.

To update a server that keeps its files in another directory, for
example after **`git pull`**, set that directory once and install only
the web files:

``` text
$ cmake -S . -B build -DELOG_SERVER_DIR=/srv/elogs
$ cd build
$ make
$ sudo make resources
$ make restart
```

This copies **`scripts`**, **`resources`** and **`themes`** into
**`/srv/elogs`** and leaves the configuration, the logbooks and the
service alone. Without make, the same is done by
**`sudo cmake --install build --component server`**.
**`make restart`** restarts elogd with
**`sudo systemctl restart elogd`**, which is also needed to use a new
binary.

The build system has the following additional targets, which are built
with **`cmake --build build --target <target>`** (or
**`make <target>`** in the directory **`build`**):

- **`dist`** creates packages for the system it runs on (a Debian
  package if **`dpkg`** is installed, an RPM package if **`rpmbuild`**
  is installed) and the source archive in the directory **`build`**.
  The package release number can be set with **`-DELOG_RELEASE=<n>`**
  (default 1). On macOS, it creates the source archive, the Windows
  installer and the Linux packages for Intel and ARM in
  **`build/dist`**, see
  [Building all packages on macOS](download_info.md#building-all-packages-on-macos).
- **`docs`** creates this documentation with
  [MkDocs](https://www.mkdocs.org) as HTML pages in **`mkdocs/site`**
  and as PDF in **`mkdocs/site/pdf/document.pdf`**. It needs MkDocs with
  the Material theme and the to-pdf plugin (for example
  **`uv tool install mkdocs --with mkdocs-material --with mkdocs-to-pdf`**)
  and the Pango library.
- **`resources`** copies the web files into the directory set
  with **`-DELOG_SERVER_DIR`**, see above.
- **`restart`** restarts the elogd service with
  **`sudo systemctl restart elogd`**.
- **`loc`** adds new strings from **`src/elogd.cxx`** to all language
  files **`resources/eloglang.*`**, which can then be translated.

The **`elogd`** executable can be started manually for testing with

`elogd -p 8080`

where the **`-p`** flag specifies the port. Without the **`-p`** flag,
the server uses the [**`Port`**](config-global.md#port-port) option of
the configuration file, or the standard web port 80 (443 if
[**`SSL = 1`**](config-global.md#ssl-0-1)) if that option is missing.

!!! note
    Ports below 1024 can only be used if **`elogd`** is started as root.

When **`elogd`** is started as root, it attaches to the specified port
and then switches to a non-root account. This is necessary to avoid
security problems. It looks in the **`[global]`** section of the
configuration file for the options **`Usr`** and **`Grp`**. If found,
**`elogd`** runs under that user and group name. The names must of
course exist on the system (usually in **`/etc/passwd`** and
**`/etc/group`**). If **`Usr`** and **`Grp`** are not present,
**`elogd`** tries user and group **`elog`**, then **`nobody`** and
**`nogroup`**.

!!! warning
    The account **`elogd`** runs under must have read and write access
    to the configuration file and the logbook directories. The packages
    and **`cmake --install`** create the user and group **`elog`** and
    give it the directory **`/usr/local/elog`**.

If the program complains with something like "*Cannot bind to port
...*", another program (often another instance of **`elogd`**) is
already using this port. Choose another port or stop the other program.

The source code contains the example configuration file
**`elogd.cfg.example`** and a demo logbook in the
**`logbooks/demo`** subdirectory. To try it, copy the example to
**`elogd.cfg`** and start **`elogd`** in the top directory of the
source code:

``` text
cp elogd.cfg.example elogd.cfg
build/elogd
```

The demo logbook can then be accessed with a browser at the URL
**`http://localhost:8080`** (or whatever port you started the elog
daemon on). If **`elogd`** is started in some other directory, the
configuration file must be specified with the **`-c`** flag. If it is
given with its full path, the resource directory (themes, scripts, ...)
defaults to the directory of the configuration file and the logbook
directory to its subdirectory **`logbooks`**. They can be changed with
the options [**`Resource dir`**](config-global.md#resource-dir-directory)
and [**`Logbook dir`**](config-global.md#logbook-dir-directory).

Once testing is complete, **`elogd`** is typically started with the
**`-D`** flag to run as a *daemon* in the background, like this:

`elogd -p 8080 -c /usr/local/elog/elogd.cfg -D`

!!! note
    It is mandatory to specify the full path of the configuration file
    when **`elogd`** is started as a daemon.

To test the daemon, connect to your host via:

`http://your.host:8080/`

If port 80 is used, the port can be omitted in the URL. If several
logbooks are defined on a host, they can be specified in the URL:

`http://your.host/<logbook>`

where `<logbook>` is the name of the logbook.

The contents of the all-important configuration file **`elogd.cfg`** are
described in [Config](config.md).

## Notes for various platforms

This section contains notes for installing and running ELOG under
various operating systems.

### macOS

Under macOS, **ELOG** must be compiled from the source code. The command
line tools (compiler etc.) are needed, which can be installed with
`xcode-select --install`. ELOG is then compiled with CMake as described
above. SSL support (access via https://...) needs OpenSSL, which can be
installed for example with [Homebrew](https://brew.sh)
(`brew install openssl cmake`). Without OpenSSL, add `-DUSE_SSL=OFF` to
the first cmake command.

After successful compilation, run `sudo cmake --install build` to
install all required files under the installation directory, which is
`/usr/local` by default. A subdirectory `/usr/local/elog` is created
which contains the resource files and a simple example logbook. The ELOG
server can now be started either manually with

`/usr/local/sbin/elogd -c /usr/local/elog/elogd.cfg`

or as a service with

``` text
sudo launchctl enable system/ch.psi.elogd
sudo launchctl bootstrap system /Library/LaunchDaemons/ch.psi.elogd.plist
```

To stop the service, use

``` text
sudo launchctl bootout system /Library/LaunchDaemons/ch.psi.elogd.plist
sudo launchctl disable system/ch.psi.elogd
```

!!! note
    Some users reported that on some systems the daemon needs *Full Disk
    Access*, which is granted under `System Settings / Privacy &
    Security`.

### Debian

Debian has its own ELOG package, see <https://tracker.debian.org/pkg/elog>.

### Solaris

With some combinations of Solaris servers and browsers there have been
problems with **ELOG**'s *keep-alive* feature. In such a case add the
**`-k`** flag to the **`elogd`** command line to turn keep-alives off.

### FreeBSD

[David Otto](mailto:ottodavid@gmx.net) maintains the [ELOG port for
FreeBSD](https://www.freshports.org/www/elog). To install ELOG on a
FreeBSD system, you can simply type

``` text
cd /usr/ports/www/elog
make install clean
```

## Running elogd under Apache  

If **`elogd`** should run on port 80 in parallel to an Apache server,
Apache can be configured to serve ELOG in a subdirectory. Start
**`elogd`** normally on port 8080 (or similar) as described above and
make sure it works there. Then put the following redirection into the
Apache configuration file:

``` text
Redirect permanent /elog http://your.host.domain/elog/
ProxyPass /elog/ http://your.host.domain:8080/
```

Make sure that the Apache modules mod_proxy, mod_proxy_http and
mod_alias are enabled. The *Redirect* statement is necessary to
automatically append a "/" to a request like
**`http://your.host.domain/elog`**. Apache then works as a proxy and
forwards all requests starting with **`/elog/`** to the elogd daemon.

!!! warning
    Do not put `ProxyRequests On` into your configuration file. This
    option is not necessary and can be misused for spamming and proxy
    forwarding of otherwise blocked sites.

Because **`elogd`** uses links to itself (for example in the email
notification and the redirection after a submit), it has to know under
which URL it is running. If you run it behind a proxy, add the line

`URL = http://your.proxy.host/subdir/`

to the **`[global]`** section of **`elogd.cfg`**, see
[**`URL`**](config-global.md#url-httpshostdomainportsubdir).

## Using Apache authentication

It is also possible to log in via an Apache authentication module. In
**`elogd.cfg`**, set the
[authentication method](config-access.md#authentication-webserver) to
"Webserver":

`Authentication = Webserver`

This makes elogd take the logged-in user from the HTTP header
"X-Forwarded-User", which Apache sets.

!!! warning
    Any client which can connect directly to elogd could send this
    header. Therefore, add the IP address of the web server to the
    [**`Trusted proxies`**](config-global.md#trusted-proxies-list)
    option in the **`[global]`** section, so that the header is only
    accepted from there (strongly recommended):

    ``` text
    Trusted proxies = 127.0.0.1
    ```

A simple example of an Apache 2.4 configuration (including the proxy)
is:


``` text
# this is required to pass the generated variable X-Forwarded-User on to the proxy
ProxyPassInterpolateEnv On

ProxyPass /elog/ http://your.host.domain:8080/

<Location  "/elog">
	AuthType Basic
	AuthName "elog-server"
	AuthUserFile "/opt/elog/htpasswd"
	Require valid-user
	RequestHeader unset Authorization
	RequestHeader add X-Forwarded-User %{REMOTE_USER}s
	# elog doesn't like the '@', so we need to cut it
	RequestHeader edit X-Forwarded-User "@(.*)$" ""
</Location>
```


## Installing ImageMagick  

When images are attached to ELOG entries, thumbnails are created for a
quick preview, which can be resized and rotated. For JPEG, PNG, GIF and
BMP images this is built into ELOG and needs no additional software.
Thumbnails of PDF, PostScript and EPS files and of TIFF, SVG and ICO
images, as well as the
[**`Thumbnail options`**](config-editing.md#thumbnail-options-options)
option, need the ImageMagick package (and GhostScript for PDF and
PostScript files). While these packages are installed on many Linux
systems, Windows users have to download and install them manually.
ELOG uses the **`magick`** command of ImageMagick 7 if it is available,
otherwise the **`convert`** and **`identify`** commands of ImageMagick 6.
ImageMagick can be obtained from
[imagemagick.org](https://imagemagick.org/) and GhostScript from
[ghostscript.com](https://www.ghostscript.com/). After the
installation, make sure that both packages are in the path. This can be
checked by opening a command prompt and typing
**`magick -version`**. This command should return something like:

``` text
C:\>magick -version
Version: ImageMagick 7.1.2-15 Q16-HDRI x64 https://imagemagick.org
Copyright: (C) 1999 ImageMagick Studio LLC
```

When ELOG is started interactively, it checks for the ImageMagick
installation and shows whether it is found:

``` text
C:\Program Files\ELOG>elogd
elogd 3.1.6 built Dec 15 2026, 11:44:57 revision 67deccd9
CKEditor 5 detected
ImageMagick detected, using "magick"
Indexing logbooks ... done
Server listening on port 8080 ...
```

If ImageMagick is not installed, thumbnails are only created for JPEG,
PNG, GIF and BMP images, but ELOG otherwise runs normally.

## Installing and running in Windows  

**ELOG** is distributed in binary (executable) form for Windows 10 and
11. It runs in a *console window*, or as a *service* (the Windows
equivalent of a UNIX *daemon*).

Download the **`elog<version>.exe`** file of the
[latest release](https://gitea.psi.ch/ritt/elog/releases/latest) and execute it. The installer puts the
**ELOG** system into a directory you specify and adds some menu
shortcuts. With these shortcuts, the daemon `elogd.exe` can be started
directly and the demo logbook can be accessed with the browser.
Alternatively, the `elogd.exe` daemon can be registered as a service,
so it gets started automatically when Windows boots. This can be
selected during installation, or done later with the start menu
shortcuts or with **`elogd -install`** and **`elogd -remove`** in a
command prompt with administrator rights.

The Windows executables and the installer can also be built from the
source code with the MinGW-w64 compiler, for example cross-compiled on
macOS or Linux. See
[Building the Windows version](download_info.md#building-the-windows-version).

Under Windows, ports below 1024 can be used without restriction. So if
no web server is running on the same PC, the **ELOG** daemon can be
started on the standard web port 80. To do so, change the
**`port = 8080`** option in `elogd.cfg` to **`port = 80`** and restart
elogd.

## Server Configuration  

The **ELOG** daemon **`elogd`** can be executed with the following
options:

``` text
elogd [-C <url>] [-c <file>] [-D] [-d <dir>] [-f <file>] [-h] [-k] [-l <logbook>] [-M] [-m]
      [-n <interface>] [-p <port>] [-S] [-s <dir>] [-t <pwd>] [-v [<n>]] [-x]
```

| Option | Meaning |
|--------|---------|
| **`-C <url>`** | clone the configuration of a remote elogd at `<url>`, optionally together with its password files and logbook entries, then exit |
| **`-c <file>`** | configuration file (default **`elogd.cfg`** in the current directory; full path mandatory if **`-D`** is used) |
| **`-D`** | become a daemon (Unix), or run as a service (Windows) |
| **`-d <dir>`** | logbook root directory, overrides [**`Logbook dir`**](config-global.md#logbook-dir-directory) |
| **`-f <file>`** | PID file, into which the process ID of elogd is written when the server is started (Unix only) |
| **`-h`** | show the usage text |
| **`-k`** | do not use TCP keep-alive |
| **`-l <logbook>`** | logbook for **`-m`** and **`-M`**, all logbooks if not given |
| **`-m`** | synchronize logbook(s) with the remote server given by [**`Mirror server`**](config-mirroring.md#mirror-server-url-list), then exit |
| **`-M`** | like **`-m`**, but also remove entries which were deleted on the remote server |
| **`-n <interface>`** | on a "multihomed" server, host name or IP address of the interface elogd listens on, overrides [**`Interface`**](config-global.md#interface-interface) |
| **`-p <port>`** | TCP port of the http server, overrides [**`Port`**](config-global.md#port-port) |
| **`-S`** | silent: with **`-install`** and **`-remove`** (Windows), do not wait for a key press |
| **`-s <dir>`** | resource directory (themes, scripts, language files, ...), overrides [**`Resource dir`**](config-global.md#resource-dir-directory) |
| **`-t <pwd>`** | write the password for the SMTP server encrypted into the configuration file as **`SMTP password`**, then exit |
| **`-v [<n>]`** | verbose output for debugging: 1 shows the requested URLs, 2 (the default) more information, 3 debug output |
| **`-x`** | enable the execution of shell commands with [**`Execute`**](config-subst.md#execute-new-edit-delete-command) |
| **`-install`** | (Windows) install elogd as a service and start it |
| **`-remove`** | (Windows) stop and remove the elogd service |

The appearance, functionality and behavior of the various logbooks on
an **ELOG** server are determined by the single **`elogd.cfg`** file in
the **ELOG** installation directory.

This file may be edited directly in the file system, or from a form in
the **ELOG** web interface (when the *Config* menu command is
available). In the latter case, changes are applied immediately without
having to restart the server. After editing the file directly, the
server has to re-read it: under Unix, send it a HUP signal with
**`killall -HUP elogd`** (or **`systemctl reload elogd`** if it runs as
a systemd service) instead of restarting it. Under Windows, elogd
notices the change by itself.

The many options of this unique but very important file are documented
on the separate **[elogd.cfg syntax page](config.md)**.

To better control the appearance and layout of the logbooks,
**`elogd.cfg`** may optionally specify additional files containing HTML
code, and custom [themes](config-themes.md). These have to be edited
directly in the file system.

The meaning of the directory flags **`-s`** and **`-d`** is explained in
the description of the options
[**`Resource dir`**](config-global.md#resource-dir-directory) and
[**`Logbook dir`**](config-global.md#logbook-dir-directory).

## Secure Connections HOWTO  

### Using elogd itself

**`elogd`** supports secure connections over SSL/TLS (https) directly,
if it was compiled with OpenSSL (**`-DUSE_SSL=ON`**, the default).

!!! warning
    It is recommended to run ELOG only through secure https connections
    if passwords are used. Otherwise, the passwords are sent over the
    network in clear text and are exposed to sniffing attacks.

To use SSL, put [**`SSL = 1`**](config-global.md#ssl-0-1) into the
**`[global]`** section of the configuration file. Without a
**`Port`** option, elogd then listens on port 443. If the
[**`URL`**](config-global.md#url-httpshostdomainportsubdir) option is
used, make sure to use **`https://...`** instead of **`http://...`**
there. elogd reads the certificate from **`ssl/server.crt`** and the
key from **`ssl/server.key`** in the resource directory and does not
start if they are missing. The packages and **`cmake --install`**
create a self-signed certificate for the host in
**`/usr/local/elog/ssl`**; the source code contains an example
certificate in the **`ssl`** subdirectory. Replace them with a
certificate from a certification authority to avoid browser warnings
about the self-signed certificate. If that certificate is signed by an
intermediate certificate, put the intermediate certificates into
**`ssl/chain.crt`**, otherwise clients like the **`elog`** program
cannot verify the certificate. The same applies to an Apache in front
of elogd, which needs the intermediate certificates in its own
configuration.

### Using Apache

Another possibility is to use the [Apache](https://httpd.apache.org)
web server as a proxy server providing secure connections. To do so,
Apache has to be configured accordingly and a certificate has to be
generated. See *Running elogd under Apache* above on how to run elogd
under Apache. Once configured correctly, elogd can be accessed via
*http://your.host* and via *https://your.host* simultaneously.

The redirection statement has to be changed to

``` text
Redirect permanent /elog https://your.host.domain/elog/
ProxyPass /elog/ http://your.host.domain:8080/
```

and the following has to be added to the section
*&lt;VirtualHost ...:443&gt;* in the SSL configuration of Apache (for
example **`/etc/httpd/conf.d/ssl.conf`**):

``` text
# Proxy setup for ELOG
ProxyPass /elog/ http://host.where.elogd.is.running:8080/
ProxyPassReverse /elog/ http://host.where.elogd.is.running:8080/
```

Then the following URL statement has to be written to **`elogd.cfg`**:

`URL = https://your.host.domain/elog/`

There are more detailed step-by-step instructions in the
[contributions section](https://elog.psi.ch/elogs/Contributions/11).

### Using ssh

**`elogd`** can be accessed through an SSH tunnel. To do so, open an
SSH tunnel like:

`ssh -L 1234:your.server.name:8080 your.server.name`

This opens a secure tunnel from your local host, port 1234, to the
server host where the **`elogd`** daemon is running on port 8080. Now
you can access **`http://localhost:1234`** from your browser and reach
**`elogd`** in a secure way.

## How It All Works  

For the technically curious:

The concept of **ELOG** is very simple. The logbook functionality is
implemented by a single daemon program, **`elogd`**, which is written in
C++. It contains an integrated web server, which does not serve files
like standard web servers, but reads logbook entries from its database
and formats them into HTML. Since the **ELOG** daemon contains its own
*http* server, no additional server like Apache is required. Only a few
JavaScript files (like the HTML editor CKEditor 5) and the images of the
themes are served from the resource directory.

The "*database*" in which **ELOG** saves its entries is in plain text
format. One file is created for each day in the form **`YYMMDDa.log`**
(where YY is the year, MM the month and DD the day), in a subdirectory
for each year (like **`2001/011108a.log`**) of the logbook directory.
For ELOG versions 1.x.x, the format was **`YYMMDD.log`**. Entries are
separated internally by the string **`$@MID@$`**. If this string is
entered in an entry (main body text or attribute), it gets converted
automatically in order not to invalidate the database structure.

If attachments are submitted, they are saved as separate files named
**`YYMMDD_HHMMSS_name`**, where in addition to the date the time is
specified, and **`name`** is the original file name of the attachment.
They are stored in the same year subdirectory as the entries. To copy
the database to another computer, only the \*.log files and the
attachment files need to be copied. To copy for example all files from
March 2001, just select them with **`2001/0103??a.log`** and
**`2001/0103??_*`**.
