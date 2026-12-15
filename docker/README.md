# elog-ldap: ELOG with LDAP authentication in Docker

This Dockerfile builds a small Docker image of the ELOG server (elogd) on Debian
([minideb](https://github.com/bitnami/minideb)), with LDAP authentication. It is the successor of
[loll31/elog-ldap](https://github.com/loll31/elog-ldap): instead of cloning the original ELOG,
it builds the sources of this repository, which are ELOG 3.2 with:

- the **version history** of the entries (`Enable history = 1`, on by default in the image):
  date and user of every change, comparison and restore of versions, deleted entries;
- configurable SSL certificate files (`SSL certificate`, `SSL key`, `SSL chain`).

elogd is built with **SSL** and **LDAP**; the build fails if either library is missing, and
GitHub Actions checks every change by logging in with an account of a public LDAP test directory.

The image keeps the layout of a standard ELOG installation:

| Item | Location |
| --- | --- |
| Configuration | `/usr/local/elog/elogd.cfg` (bind your own file) |
| Logbooks | `/usr/local/elog/logbooks` (bind a volume to keep them) |
| Password file | anywhere, set by `Password file` in the configuration, e.g. `/etc/elogd.passwd` |
| Version of the image | `/etc/elogd.version` |

elogd runs as user `elog` (uid and gid 1031).

## Building the image

From the root of the repository (the whole repository is the build context):

```sh
git clone --recursive https://github.com/loll31/elog.git
cd elog
docker build -f docker/Dockerfile -t elog-ldap .
```

Build arguments (`--build-arg NAME=value`):

| Argument | Default | Meaning |
| --- | --- | --- |
| `MAX_N_LIST` | 500 | maximum number of options of an attribute (ELOG: 100) |
| `TEXT_SIZE` | 500000 | maximum size of the text of an entry in bytes (ELOG: 250000) |
| `CPU_FLAGS` | no AVX | compiler flags for x86_64; the default binary also runs on older CPUs such as the Intel Celeron J3455 |
| `ELOG_VERSION` | | version written to `/etc/elogd.version`, e.g. `$(tools/elog-version.sh \| sed -n 's/^VERSION=//p')` |
| `ELOG_REVISION` | | revision shown by elogd, e.g. `"$(git log -n 1 --pretty=format:'%ad - %h' --date=short)"` |

Shell commands started by elogd (`Execute new`, option `-x`) run with bash.

## Running the container

```sh
docker volume create mylogbooks
docker run -p 8080:8080 \
  --mount type=volume,source=mylogbooks,target=/usr/local/elog/logbooks \
  --mount type=bind,source="$PWD/elogd.cfg",target=/usr/local/elog/elogd.cfg \
  --mount type=bind,source="$PWD/elogd.passwd",target=/etc/elogd.passwd \
  elog-ldap
```

The configuration and password files must be writable by the user of the container (uid
1031): `chown 1031 elogd.cfg elogd.passwd`. ELOG is then available at http://localhost:8080.

## LDAP configuration

In the `[global]` section (or a logbook section) of `elogd.cfg`:

```ini
Authentication = LDAP
# address of the LDAP server, ldaps:// also works
LDAP server = ldap://10.0.0.1:389
# where the users are; the bind DN is <login attribute>=<user>,<userbase>
LDAP userbase = cn=users,dc=project,dc=corp,dc=fr
LDAP login attribute = uid
# add LDAP users to the password file at their first login
LDAP register = 1
Password file = /etc/elogd.passwd
Self register = 1
# passwords are changed in the directory, not in ELOG
Allow password change = 0
```

Note the spelling `Authentication`: an option with a typo is ignored without warning.
Administrators are given by `Admin user = <login>, ...`; without it, every user can change
the configuration.

## HTTPS

Add `SSL = 1` to `elogd.cfg` and bind your certificate and key, for example:

```sh
  --mount type=bind,source="$PWD/server.crt",target=/usr/local/elog/ssl/server.crt \
  --mount type=bind,source="$PWD/server.key",target=/usr/local/elog/ssl/server.key
```

or point to them with `SSL certificate = <file>` and `SSL key = <file>` (and `SSL chain` for
intermediate certificates). The certificate in the image is the test certificate of ELOG: its
private key is public, so do not use it beyond testing.

## Email notification

In the `[global]` section of `elogd.cfg`:

```ini
SMTP host = mail.corp.fr
Default Email From = elog-notif@corp.fr
Use Email Subject = CORP / ELOG $logbook $message id : $subject
Use Email Heading = A new entry was added to logbook $logbook by $long_name on $date.<br>
Use Email Subject Edit = CORP / ELOG $logbook $message id (edit) : $subject
Use Email Heading Edit = The entry of logbook $logbook was edited by $long_name on $date.<br>
# with (127) or without (111) attachments
Email Format = 127
# 1 = text, 2 = HTML + ELCode, 4 = HTML
Email Encoding = 4
# no email by default, and none after an edit
Suppress default = 1
Suppress Email on edit = 1
```

The image contains ImageMagick and Ghostscript for the thumbnails of attachments, including PDF
and PostScript files (the ImageMagick policy of Debian, which forbids these formats, is relaxed
for them).

---

ELOG © Stefan Ritt, Paul Scherrer Institut — GNU GPL v3.
Docker image and changes of this version © Loll31 — GNU GPL v3.
