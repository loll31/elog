# Email notification

To send email automatically when entries are created or edited in a
logbook, an [**`SMTP host`**](config-global.md) entry must be present in
the **`[global]`** section of the configuration file. Notifications are
sent to the addresses given with the **`Email <attribute> <value>`** and
**`Email All`** options, and to all users in the password file who have
enabled email notification for the logbook on their **Config** page
(unless **`Suppress Email to users = 1`**).

Wherever substitutions are mentioned below, the text can contain
**`$<attribute>`**, which is replaced by the current value of that
attribute, and the other substitutions of the
[**`Subst <attribute>`**](config-subst.md) option, such as
**`$long_name`**, **`$user_email`**, **`$logbook`**, **`$host`** or
**`$date`**.

## `Email <attribute> <value> = <list>`

*Section:* logbook or `[global]` · *Default:* none

Whenever an entry is submitted in which **`attribute`** is equal to
**`value`**, an email notification is sent to the email addresses in
**`list`**. Several email addresses may be given, separated by commas.
For attributes with multiple values (**`MOptions`**), each selected
value is checked. The email addresses can contain substitutions. If a
logbook contains, for example, an attribute *name* which contains
email names, one can put *$name@domain* to form a valid email address.

Multiple **`Email ...`** statements may occur in a configuration file.
If either the attribute or the value contains one or more blanks, it
must be enclosed in quotation marks:

```text
Email Type "Normal routine" = shift@example.org
Email Category Problem = expert@example.org, $name@example.org
```

## `Email All = <list>`

*Section:* logbook or `[global]` · *Default:* none

Sends an email notification for every new or edited entry, independent
of the attribute values, to the addresses in the list. The list can
contain substitutions.

```text
Email All = name@address, othername@otheraddress
```

## `Use Email Subject = <string>`

*Section:* logbook or `[global]` · *Default:* `New ELOG entry`, or
`Updated ELOG entry` for edited entries

Specifies the text used as the email subject. The text can contain
substitutions and, in addition, **`$message id`** for the ID of the
entry.

```text
Use Email Subject = ELOG $logbook: $subject (entry $message id)
```

## `Use Email Subject Edit = <string>`

*Section:* logbook or `[global]` · *Default:* value of
**`Use Email Subject`**

Works the same way as **`Use Email Subject`**, but is used for updated
(edited) entries.

## `Use Email Heading = <string>`

*Section:* logbook or `[global]` · *Default:* `A new ELOG entry has been
submitted:` or `An old ELOG entry has been updated:`

Specifies the text for the heading line of the email (see flag 1 of
**`Email Format`**). The text can contain substitutions. Without this
option, the HTML email (**`Email Encoding = 2`**) uses *"A new entry
has been submitted on <host>:"* instead.

## `Use Email Heading Edit = <string>`

*Section:* logbook or `[global]` · *Default:* value of
**`Use Email Heading`**

Works the same way as **`Use Email Heading`** for updated (edited)
entries. It is only used if **`Use Email Heading`** is also present.

## `Use Email From = <string>`

*Section:* logbook or `[global]` · *Default:* none

Used for the *From:* field of the email. Since many email servers do
not accept invalid *From:* addresses in order to reduce spam, it might
be important that a real email address is used there. If
**`Use Email From`** is present, it is always used, and it can contain
substitutions. If not, the email address of the currently logged-in
user is used. If no user is logged in, the option
**`Default Email From`** is used. Only if this option is not specified
either, a generic address *ELog@<hostname\>* is used, which might be
rejected by the SMTP server. If the logged-in user has no email address,
the address of an admin user from the password file is used.

```text
Use Email From = elog@example.org
```

## `Default Email From = <string>`

*Section:* logbook or `[global]` · *Default:* `ELog@<hostname>`

The *From:* address used when **`Use Email From`** is not set and no
user is logged in. See **`Use Email From`** above.

## `Omit Email To = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

If this flag is set to **1**, the *To:* field of the email contains
just "ELOG" instead of the real email addresses of the recipients. This
can be useful if recipients should not see the email addresses of the
other recipients.

## `Suppress Email to users = 0|1`

*Section:* logbook or `[global]` · *Default:* `0`

If set to **1**, email is only sent to the recipients of the
**`Email <attribute> <value>`** and **`Email All`** statements, but not
to the users who have registered for automatic email notification in
the password file.

## `Email attributes = <list>`

*Section:* logbook or `[global]` · *Default:* all attributes

To send only some attributes in an email notification, list them in
this option. The order of the list determines the order in the email.
This applies to the plain text and HTML formats
(**`Email Encoding`** 1 and 2).

```text
Email attributes = Author, Type, Subject
```

## `Use Email URL = <URL>`

*Section:* logbook or `[global]` · *Default:* the logbook URL derived
from **`URL`**

Sets the URL of the logbook used in email notifications. The entry
number is appended directly, so the URL must point to the logbook
itself and end with a slash. This can be useful if no **`URL = ...`**
statement is used for some reason, or if recipients reach the server
under a different address.

```text
Use Email URL = https://elog.example.org/demo/
```

## `Suppress default = 0|1|2|3`

*Section:* logbook or `[global]` · *Default:* `0`

Specifies the default state of the **Suppress Email notification**
checkbox on the entry form for new entries:

- **0**: The box is unchecked, an email notification is sent unless the
  user checks it.
- **1**: The box is checked. For installations where an email
  notification is normally not necessary; for an important entry,
  users can uncheck it.
- **2**: The box is not displayed, so an email notification is always
  sent.
- **3**: The box is not displayed and the email notification is always
  suppressed.

## `Suppress Email on edit = 0|1|2|3`

*Section:* logbook or `[global]` · *Default:* `0`

The same as **`Suppress default`**, but for edited entries. It does not
fall back to the value of **`Suppress default`**.

## `Display Email recipients = 0|1`

*Section:* logbook or `[global]` · *Default:* `1`

If this flag is **1**, the email recipients are displayed after an
entry has been submitted which produced an email notification (only
their number for ten or more recipients). Setting this flag to **0**
suppresses this display, in case users need not see that email is being
sent and to whom.

## `Email Format = <n>`

*Section:* logbook or `[global]` · *Default:* `63`

Specifies what is sent in an email notification. <n\> is the sum of the
following flags:

- 1 : Heading line "A new ELOG entry has been submitted..." (see
  **`Use Email Heading`**)
- 2 : Attributes
- 4 : URL of the logbook entry
- 8 : Message body
- 16: Attachments as email attachments
- 32: Logbook name
- 64: Names of the attachments, with links to them

So to send, for example, only the attributes and the URL, set <n\> to
**6**. The default of **63** sends everything except the attachment
links. With **`Email Encoding = 4`**, the email contains the entry as
displayed by elogd and only the flags 16 and 64 are used.

```text
Email Format = 6
```

## `Email Encoding = <n>`

*Section:* logbook or `[global]` · *Default:* `1` for plain text
entries, `4` for ELCode, HTML and Markdown entries

Specifies in which encoding an email is sent. <n\> is the sum of the
following flags:

- 1 : Plain text
- 2 : HTML in the form of the plain text, with the attributes in a table
  and ELCode or Markdown in the text interpreted
- 4 : Full HTML page as shown in elogd

So to send email in plain text and full HTML, set <n\> to **5**. Some
email clients can then switch from one view to the other.

## `Max email attachment size = <n>`

*Section:* logbook or `[global]` · *Default:* `10000000`

The maximum allowed attachment size in bytes for email notifications.
Most mail delivery systems have a maximum size and refuse to accept
larger emails. If an attachment of an entry exceeds this limit, no
attachments are included in the email notification; instead, their
names with links to the attachments on the elogd server are sent (flag
64 of **`Email Format`**). The default is ten million bytes.

---

[Back to the overview](config.md)
