# Access control and authentication

## Access control

!!! note
    Starting with version 2.9.0, password level access with the options
    *Read password*, *Write password* and *Admin password* is no longer
    supported. Please use the user level access as described below.

## Password file

Access control is done on a user level with a password file. When a user
logs in, a session ID is created and stored as a cookie in the browser.
With this cookie, the user can work in the logbook until the cookie
expires. For this, cookies must be enabled in the browser.

The following options control the behavior:

### `Password file = <file>`

*Section:* logbook or `[global]` · *Default:* none (no login required)

This file contains user names and passwords in XML format, such as

```text
<?xml version="1.0" encoding="ISO-8859-1"?>
<!-- created by MXML on Tue Nov 07 08:15:51 2006 -->
<list>
  <user>
    <name>stefan</name>
    <password encoding="SHA256">Ebx/a.9tFFQ/iUW3mU8GbnPpCVk74jFt56CmiJXVwdm</password>
    <full_name>Stefan Ritt</full_name>
    <last_logout>Tue Oct 17 12:59:47 2006</last_logout>
    <last_activity>Tue Nov 07 08:15:51 2006</last_activity>
    <email>stefan.ritt@psi.ch</email>
    <email_notify>
      <logbook>demo</logbook>
    </email_notify>
  </user>
  <user>
    <name>midas</name>
    <password encoding="SHA256">t56CmiJXVwdmEbx/a.9tFFQ/iUW3mU8GbnPpCVk74jF</password>
    <full_name>Midas User</full_name>
    <last_logout>0</last_logout>
    <last_activity>0</last_activity>
    <email>midas@psi.ch</email>
    <email_notify>
      <logbook>demo</logbook>
    </email_notify>
  </user>
</list>
```

The passwords are stored encrypted. New users can either be created by
clicking **Register as new user** on the login page if
**`Self register`** is set to a value above zero, or by an admin user on
the **Config** page by pressing **New user**. A relative file name is
taken relative to the logbook directory; an absolute path can be given
as well. When a user is logged in, the entry for this user can be
modified with the **Config** command.

To start a new password file, follow these steps:

- Specify a password file name with **`Password file = <file>`** in the
  configuration file.
- Connect to the logbook. Since the password file is empty, you are
  presented with the new user page. Enter the login name, full name,
  email and password, then click on the "Save" button.
- Add **`Admin user = <user>`** to the configuration file, using your
  login name from above.
- If you now open the "Config" page, you can add other users.
- Remove the self registration option if you like.

The presence of a password file requires all users to log in using
their name and password, except when guest access is allowed with the
[**`Guest Menu commands`**](config-logbook.md) option. An additional
advantage of this method is that the user name can be used as an
attribute value for logbook entries. For example, the following lines
could be added to the configuration file to fill in the *Author* and
the *Email* attributes with the current user name and email:

```text
Attributes = Author, Email, ...
Subst Author = $long_name from $remote_host
Subst Email = $user_email
```

Thus the author name is no longer user input, ensuring the entry always
contains the actual user name. For a full list of substitutions, see
the [**`Subst <attribute>`**](config-subst.md) option.

If the **`Password file`** option is in the **`[global]`** section, it
is used for all logbooks, and the login cookies are valid for all
logbooks: logging in to one logbook grants access to all of them. If the
option is in individual logbook sections, one has to log in to each
logbook separately.

The option [**`Logfile = <file>`**](config-global.md) can be used to log
all user logins and logouts plus all successful user connections.

### `Login expiration = <hours>`

*Section:* logbook or `[global]` · *Default:* none (end of browser
session, or 31 days with "Keep me logged in")

The login is stored in cookies in the browser. Their lifetime is
controlled by the **"Keep me logged in on this computer"** checkbox on
the login page and by this option:

- Without **`Login expiration`**, the cookies expire at the end of the
  browser session if the checkbox is unchecked, and after 31 days if it
  is checked.
- With **`Login expiration`** set to a value above zero, the cookies
  expire after this number of hours, which is shown next to the
  checkbox. Setting it to 24, for example, keeps a user logged in for
  one day. Fractions are allowed, e.g. 0.5 for 30 minutes.
- If persistent cookies are not desired, set **`Login expiration`** to
  zero. The checkbox is then not displayed and the cookies expire at
  the end of the browser session.

```text
Login expiration = 24
```

### `Admin user = <user list>`

*Section:* logbook or `[global]` · *Default:* none (every logged-in user
is an admin user)

A list of one or more user names, separated by commas, which have admin
rights. Admin users see a button **Change config file** on the config
page with which they can edit `elogd.cfg` through the web. They can
also add, modify and remove other users on the **Config** page and
change their passwords. In addition, admin users can delete or edit
entries of other users if [**`Restrict edit = 1`**](config-editing.md)
is set. Admin users can always log in to a logbook, even if they are not
listed in **`Login user`**. Admin users in the **`[global]`** section
can also change the **`[global]`** section of the configuration file.

!!! warning
    If **`Admin user`** is missing, every logged-in user has admin
    rights, including editing `elogd.cfg`. Always define it when a
    password file is used.

### `Login user = <user list>`

*Section:* logbook or `[global]` · *Default:* none (all users in the
password file)

A list of users, separated by commas, who can log in to a specific
logbook. This is useful with a global password file: if a
**`Password file`** is defined in the **`[global]`** section, all users
registered in that file can log in to all logbooks. If only certain
users should be able to log in to certain logbooks, put a
**`Login user`** option in each logbook section. Only the users listed
there (and the admin users) can log in to that logbook.

Compared with individual password files for individual logbooks, this
method has the advantage that only one central password file exists.
If a user changes her or his password, the new password is valid for
all logbooks. With individual password files, one would have to change
the password in each logbook separately.

```text
[global]
Password file = elogd.pwd

[Shift]
Login user = stefan, midas
```

### `Self register = 0|1|2|3|4`

*Section:* logbook or `[global]` · *Default:* `0`

With this option, new users can register an account themselves. The
login page then shows a link **"Register as new user"**, which leads to
a page where one can enter the login name, full name, email address
and password. A flag enables automatic email notification on new
entries in the logbook. These settings can later be changed with the
**Config** menu command.

- **0** disables self registration.
- **1** lets users register silently; they are logged in right away.
- **2** works like 1, but also sends an email notification to the admin
  user(s).
- **3** *only* sends an email notification to the admin user(s), who
  then validate the account by opening the URL given in the email.
  Until then the account is inactive.
- **4** sends an email to the new user, who then activates the account
  by opening the URL given in the email. This proves that the user has
  a working email address.

Options 2 to 4 need an [**`SMTP host`**](config-global.md) in the
**`[global]`** section; options 2 and 3 also need an
**`Admin user`** with an email address in the password file.

### `Allow password change = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

Enables or disables the ability of users to change their password. If
set to **0**, the **Change password** button on the config page and
the **"Forgot password?"** link on the login page are omitted. Admin
users can always change passwords.

### `Forgot password link = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

If set to **0**, a request for the "forgot password" page of a logbook
from a user who is not logged in is ignored, so passwords cannot be
reset by email. This option does not remove the **"Forgot password?"**
link from the login page; use **`Allow password change = 0`** for
that.

### `Allow <command> = <user list>`

*Section:* logbook or `[global]` · *Default:* none (all users)

Commands can be restricted to certain login names, separated by commas.
For each command, such as the ones defined with the
[**`Menu commands`**](config-logbook.md) and
[**`List Menu commands`**](config-logbook.md) options, a list of user
names can be given who are allowed to execute that command. Commands
not allowed for the current user are not shown in the menus and are
refused when sent directly. If the option is not present for a command,
all users may execute it.

The command name is written as in the menu, e.g. `New`, `Edit`,
`Delete`, `Reply`, `Duplicate`, `Find`, `Config`, `Admin`, `Copy to`,
`Move to`, `Upload` or `Import`. Importing entries also needs the `New`
command to be allowed. User names are compared without regard to case.
These options only have an effect if a **`Password file`** is used.

```text
Allow Delete = stefan
Allow Edit = stefan, midas
```

### `Deny <command> = <user list>`

*Section:* logbook or `[global]` · *Default:* none

Denies a command to a list of users. This can be used, for example, to
deny a guest user to create or modify entries. If this option is
present for a command, users who are not logged in (guests) cannot
execute that command either. **`Deny`** is checked before
**`Allow`**.

```text
Deny Delete = guest
```

### `Hosts allow = <list>`

*Section:* logbook or `[global]` · *Default:* none

This option and **`Hosts deny`** restrict access to the logbook to
certain computers. They are similar to the UNIX *hosts.allow* and
*hosts.deny* files. The list can consist of individual host names or IP
addresses, IP address prefixes like **`123.213.`** (note the trailing
dot), domain names like **`.mit.edu`** (note the leading dot), or the
word **`All`**. The following rules are applied:

- Access is granted when a host matches a pattern in
  **`Hosts allow`**.
- Otherwise, access is denied when a host matches a pattern in
  **`Hosts deny`**.
- Otherwise, access is granted.

These rules are applied *before* any password is checked. To debug
problems, start **`elogd`** with the **`-v`** flag, in which case the
rule checking is printed on the screen.

```text
Hosts deny = All
Hosts allow = 192.168.1., .psi.ch
```

### `Hosts deny = <list>`

*Section:* logbook or `[global]` · *Default:* none

Denies access to the logbook for the hosts in the list. See
**`Hosts allow`** above for the format of the list and the rules
applied.

## Kerberos authentication

Starting with version 2.9.0, site authentication has been implemented
in elogd using the [Kerberos](http://web.mit.edu/kerberos/)
authentication scheme. This widely used system is also used in MS
Windows Domain Controllers, and can be used for site logins, meaning
that the same credentials can be used on all computers of a site.

To use this authentication, Kerberos has to be installed on the server
running elogd. Please read the Kerberos documentation on how to do this
or talk to your site administrator. There are packages for Linux,
Windows and macOS. Then compile **`elogd`** with Kerberos support by
adding **`-DUSE_KRB5=ON`** to the cmake command (see the admin guide).
To configure elogd to use Kerberos, use the following options:

### `Authentication = <method(s)>`

*Section:* logbook or `[global]` · *Default:* `File`

The authentication method(s), separated by commas. Possible methods are
**`File`** (password file), **`Kerberos`**, **`LDAP`**, **`PAM`** and
**`Webserver`**. Kerberos, LDAP and PAM are only available if elogd was
compiled with the corresponding support. If several methods are given,
such as **`Kerberos, File`**, they are tried in the order Kerberos,
LDAP, PAM and File, independent of the order in the option, until one
succeeds. The password file is only checked if **`File`** is listed or
the option is missing.

If the option contains **`Kerberos`**, the user credentials are
authenticated using the default Kerberos realm. This is typically
obtained from the file **`c:\windows\krb5.ini`** (Windows) or
**`/etc/krb5.conf`** (Linux). Another realm can be set with the
**`Kerberos Realm`** option.

When Kerberos authentication is used, the password file is still used
to store additional user information such as the full name and the
email address, but the authentication is done by the Kerberos server.

If both methods **`Kerberos, File`** are enabled, the credentials are
first checked with the Kerberos server and, if not successful, with the
password file. This allows combined installations with central and
local ELOG accounts. After a successful login, the password in the
password file is overwritten with the encrypted password just entered.
This allows the system to work with **`File`** even if the Kerberos
server is temporarily not accessible.

The **Change password** button on the config page only changes the
password in the password file, not in the Kerberos database. Kerberos
passwords have to be changed by other means (such as via the Windows
login if you use a Windows Domain).

```text
Authentication = Kerberos, File
```

### `Kerberos Realm = <realm>`

*Section:* logbook or `[global]` · *Default:* the default realm of the
Kerberos configuration

If set, the user name is extended with `@<realm>` before it is checked
by the Kerberos server, overriding the default realm.

```text
Kerberos Realm = EXAMPLE.ORG
```

### `Authentication = Webserver`

*Section:* logbook or `[global]` · *Default:* `File`

Besides Kerberos, elogd version 3.0 and higher can be configured to
accept an authentication done by a web server acting as a proxy in front
of elogd. elogd then accepts the user name set in the request header
`X-Forwarded-User` as already logged in. If the user is not yet in the
password file, the new user page is shown to complete the account. To
make this work, the web server has to be configured accordingly, as
described in the admin guide.

With **`Webserver`** in the option, every request must contain the
`X-Forwarded-User` header; otherwise elogd shows the error
"Misconfigured webserver".

!!! warning
    Any client connecting directly to elogd could send this header. Set
    [**`Trusted proxies`**](config-global.md) in the **`[global]`**
    section to the IP address of the web server, so that the header is
    only accepted from there.

## LDAP authentication

LDAP (Lightweight Directory Access Protocol) support has been
implemented by vykozlov in a separate branch at
<https://github.com/vykozlov/elog-ldap>. The code has been merged into
this distribution on an as-is basis.

To use LDAP authentication, compile **`elogd`** with LDAP support by
adding **`-DUSE_LDAP=ON`** to the cmake command (see the admin guide),
then set the following options in `elogd.cfg`:

```text
Authentication = LDAP
LDAP server = ldap://example.org:389
LDAP userbase = ou=People,dc=example,dc=org
LDAP login attribute = uid
LDAP register = 1
```

It is not possible to change a password in the LDAP database from
within ELOG.

### `LDAP server = <URL>`

*Section:* logbook or `[global]` · *Default:* none (required)

The URL of the LDAP server, such as `ldap://example.org:389`.

### `LDAP userbase = <DN>`

*Section:* logbook or `[global]` · *Default:* none (required)

The base DN (distinguished name) under which the users are found, such
as `ou=People,dc=example,dc=org`.

### `LDAP login attribute = <attribute>`

*Section:* logbook or `[global]` · *Default:* none (required)

The attribute of the DN which contains the login name, such as `uid` or
`cn`. elogd authenticates a user by binding to the LDAP server with the
DN `<attribute>=<user>,<userbase>`, e.g.
`uid=user,ou=People,dc=example,dc=org`.

### `LDAP register = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

If set to **1**, users authenticated by LDAP who are not yet in the
local password file are added to it automatically, with the full name
(from `givenName` and `sn`) and the email address (from `mail`) taken
from the LDAP server. An entry in the password file is necessary for
email notifications. If set to **0**, such users can only log in if
**`Self register`** is enabled, and then have to complete the new user
page.

## PAM authentication

PAM (Pluggable Authentication Modules) support has been implemented by
Jan Christoph Terasa. To use PAM in elogd, do the following:

- Compile **`elogd`** with PAM support by adding **`-DUSE_PAM=ON`** to
  the cmake command (see the admin guide).

- Enable PAM authentication in `elogd.cfg`:

    ```text
    Authentication = PAM
    Password file = elogd.passwd
    Self register = 3
    ```

    The **`Password file`** is used to store the user names and email
    addresses of PAM authenticated users, since this information cannot
    be (universally) requested via PAM. For security reasons the
    password file does **not** store a hash of the user password. Self
    registration has to be enabled (**`Self register`** ≥ 1) to use PAM
    authentication: users who are not yet in the password file are
    asked for their details after the first successful login.

- elogd uses the PAM service name `elogd`, so the system needs a
  corresponding PAM configuration such as `/etc/pam.d/elogd`.

- To use PAM, the PAM module in **`elogd`** needs to be able to access
  the authentication facilities on the system (e.g. be able to read
  `/etc/shadow`). This can be achieved by either running **`elogd`** as
  `root`, or by setting the appropriate SUID/SGID bits on the binary.

!!! warning
    When running elogd as root, be careful when using the `-x` option to
    enable the execution of commands via `$shell`, since the commands
    are executed with the access rights of the user running `elogd`!

It is not possible to change the PAM password within ELOG. Instead,
please use the methods available on the system.

## Logout

### `Logout to main = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

If this flag is **1**, the *Logout* command takes you back to the
logbook selection page instead of the login page.

### `Logout to URL = <URL>`

*Section:* logbook or `[global]` · *Default:* none

If this URL is set, the *Logout* command takes you to the web page
specified by the URL. It is ignored if **`Logout to main = 1`**.

---

[Back to the overview](config.md)
