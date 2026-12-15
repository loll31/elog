/********************************************************************

   Name:         history.cxx
   Created by:   ELOG contributors

   Contents:     Version history of logbook entries

   When "Enable history = 1" is set, every change made to an entry
   (creation, edit, deletion, restore, synchronisation) is appended to
   a per-entry history file:

      <logbook dir>/.history/<message id>.hist

   Each revision consists of a small header followed by an exact copy
   of the entry as stored in the YYMMDDa.log file:

      $@REV@$: 2
      Rev-Date: Sat Dec 12 23:50:00 2026
      Rev-Time: 1765579800
      Rev-Action: edit
      Rev-User: ritt
      Rev-Name: Stefan Ritt
      Rev-Host: host.example.com (192.168.1.10)
      Rev-Size: 345
      $@MID@$: 12
      Date: ...
      ...

   "Rev-Size" is the number of bytes of the entry copy that follows,
   so the entry text may contain anything. History files are only
   ever appended to. Attachments that are removed from an entry are
   moved to <logbook dir>/.history/attachments/ instead of being
   deleted. The logbook files themselves are not changed, and the
   indexer only reads ??????a.log files, so logbooks stay readable
   by any elogd version.

   ELOG is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

\********************************************************************/

#include "elogd.h"
#include "history.h"

#include <algorithm>
#include <string>
#include <vector>
#include <utility>

/*---- functions and globals of elogd.cxx used here ----------------*/

extern char rem_host[256];
extern char rem_host_ip[256];

void rsprintf(const char *format, ...);
void rsputs(const char *str);
void rsputs2(LOGBOOK *lbs, int absolute_link, const char *str);
void rsputs3(const char *text);
void rsputs_elcode(LOGBOOK *lbs, BOOL email_notify, const char *str);
const char *loc(const char *orig);
BOOL strieq(const char *str1, const char *str2);
void url_encode(char *ps, int size);
void show_standard_header(LOGBOOK *lbs, BOOL expires, const char *title, const char *path, BOOL rss_feed,
                          const char *cookie, const char *script, int refresh);
void show_standard_title(LOGBOOK *lbs, const char *text, int printable);
void generate_subdir_name(char *file_name, char *subdir, int size);
int my_read(int fh, void *buffer, unsigned int bytes);
time_t date_to_ltime(const char *date);
void send_file_direct(char *file_name, bool allow_html);
int ss_file_find(const char *path, const char *pattern, char **plist);
void xfree(void *pointer);
void redirect(LOGBOOK *lbs, const char *rel_path);
int el_submit(LOGBOOK *lbs, int message_id, BOOL bedit, const char *date, char attr_name[MAX_N_ATTR][NAME_LENGTH],
              char attr_value[MAX_N_ATTR][NAME_LENGTH], int n_attr, const char *text, const char *in_reply_to,
              const char *reply_to, const char *encoding, const char afilename[MAX_ATTACHMENTS][256],
              BOOL mark_original, const char *locked_by, const char *draft);
int el_retrieve(LOGBOOK *lbs, int message_id, char *date, char attr_list[MAX_N_ATTR][NAME_LENGTH],
                char attrib[MAX_N_ATTR][NAME_LENGTH], int n_attr, char *text, int *textsize,
                char *in_reply_to, char *reply_to, char attachment[MAX_ATTACHMENTS][MAX_PATH_LENGTH],
                char *encoding, char *locked_by, char *draft);
BOOL is_author(LOGBOOK *lbs, char attrib[MAX_N_ATTR][NAME_LENGTH], char *owner);
BOOL is_command_allowed(LOGBOOK *lbs, char *command, int message_id);
extern char attr_list[MAX_N_ATTR][NAME_LENGTH];

/*---- data structures ---------------------------------------------*/

#define ENTRY_SEPARATOR "========================================"

/* An entry as stored in a logbook file, split into its parts */
struct Snapshot {
   std::string date;
   std::vector<std::pair<std::string, std::string> > attributes;  /* user attributes, in file order */
   std::string in_reply_to, reply_to, encoding, text;
   std::vector<std::string> attachments;
};

/* One revision of a history file */
struct Revision {
   int rev = 0;
   time_t time = 0;
   std::string action, user, name, host, from;
   std::string raw;          /* exact copy of the entry */
   Snapshot snap;
};

/*---- paths -------------------------------------------------------*/

static std::string history_dir(LOGBOOK *lbs) {
   return std::string(lbs->data_dir) + ".history" + DIR_SEPARATOR_STR;
}

static std::string history_file(LOGBOOK *lbs, int message_id) {
   return history_dir(lbs) + std::to_string(message_id) + ".hist";
}

static std::string archive_dir(LOGBOOK *lbs) {
   return history_dir(lbs) + "attachments" + DIR_SEPARATOR_STR;
}

static void make_dir(const std::string &dir) {
   std::string path = dir;
   if (!path.empty() && path.back() == DIR_SEPARATOR)
      path.pop_back();
#ifdef OS_WINNT
   mkdir(path.c_str());
#else
   mkdir(path.c_str(), 0755);
#endif
}

static bool path_exists(const std::string &path) {
   struct stat st;
   return stat(path.c_str(), &st) == 0;
}

/* Location of an attachment in the logbook directory (attachments live in the year subdirectory) */
static std::string attachment_path(LOGBOOK *lbs, const std::string &file_name) {
   char subdir[MAX_PATH_LENGTH], name[MAX_PATH_LENGTH];
   strlcpy(name, file_name.c_str(), sizeof(name));
   generate_subdir_name(name, subdir, sizeof(subdir));
   return std::string(lbs->data_dir) + subdir + file_name;
}

/* Attachment names are generated by elogd ("YYMMDD_HHMMSS_name"); reject anything else
   so that a request parameter can never point outside the logbook directory. */
static bool valid_attachment_name(const std::string &name) {
   return name.size() > 14 && name[6] == '_' && name[13] == '_' && name.find('/') == std::string::npos &&
          name.find('\\') == std::string::npos && name.find("..") == std::string::npos;
}

/*---- configuration -----------------------------------------------*/

static bool cfg_flag(LOGBOOK *lbs, const char *option, bool default_value) {
   char str[256];
   if (!getcfg(lbs->name, option, str, sizeof(str)))
      return default_value;
   return atoi(str) == 1;
}

BOOL history_enabled(LOGBOOK *lbs) {
   return lbs != NULL && cfg_flag(lbs, "Enable history", false);
}

/* Without a password file there is no access control in ELOG (anybody can delete entries or
   change the configuration), so everybody counts as administrator */
static bool is_admin(LOGBOOK *lbs) {
   char str[256];
   if (!getcfg(lbs->name, "Password file", str, sizeof(str)))
      return true;
   return is_admin_user(lbs, getparam("unm")) != 0;
}

/* "Show history" / "Restore history" = all | admin */
static bool history_allowed(LOGBOOK *lbs, const char *option, const char *default_value) {
   char str[256];
   if (!getcfg(lbs->name, option, str, sizeof(str)))
      strlcpy(str, default_value, sizeof(str));
   if (strieq(str, "all"))
      return true;
   return is_admin(lbs);
}

static bool can_view(LOGBOOK *lbs) {
   return history_allowed(lbs, "Show history", "all");
}

/* Restoring a version modifies the entry, so with "Restore history = all" a user also needs
   the rights ELOG checks to edit it: the Edit command ("Menu commands", "Allow Edit",
   "Deny Edit"), "Restrict edit" (only the author) and "Restrict edit time". Administrators
   can always restore. */
static bool can_edit_entry(LOGBOOK *lbs, int message_id) {
   char str[256], command[] = "Edit";

   if (!is_command_allowed(lbs, command, message_id))
      return false;

   if (getcfg(lbs->name, "Restrict edit", str, sizeof(str)) && atoi(str) == 1) {
      /* MAX_N_ATTR x NAME_LENGTH is too large for the stack */
      std::vector<char> buffer((size_t) MAX_N_ATTR * NAME_LENGTH);
      char (*attrib)[NAME_LENGTH] = reinterpret_cast<char (*)[NAME_LENGTH]>(buffer.data());
      char owner[256];
      if (el_retrieve(lbs, message_id, NULL, attr_list, attrib, lbs->n_attr, NULL, NULL, NULL, NULL,
                      NULL, NULL, NULL, NULL) != EL_SUCCESS)
         return false;
      if (!is_author(lbs, attrib, owner))
         return false;
   }

   if (getcfg(lbs->name, "Restrict edit time", str, sizeof(str))) {
      for (int i = 0; i < *lbs->n_el_index; i++)
         if (lbs->el_index[i].message_id == message_id)
            return time(NULL) <= lbs->el_index[i].file_time + atof(str) * 3600;
   }
   return true;
}

static bool can_restore(LOGBOOK *lbs, int message_id) {
   if (!history_allowed(lbs, "Restore history", "admin"))
      return false;
   return is_admin(lbs) || can_edit_entry(lbs, message_id);
}

/*---- reading entries and history files ---------------------------*/

/* Returns the exact text of an entry as stored in its logbook file, or "" if not found */
static std::string read_entry_raw(LOGBOOK *lbs, int message_id) {
   int index;
   for (index = 0; index < *lbs->n_el_index; index++)
      if (lbs->el_index[index].message_id == message_id)
         break;
   if (index == *lbs->n_el_index)
      return "";

   std::string file_name = std::string(lbs->data_dir) + lbs->el_index[index].subdir +
                           lbs->el_index[index].file_name;
   int fh = open(file_name.c_str(), O_RDONLY | O_BINARY);
   if (fh < 0)
      return "";

   std::vector<char> buffer(TEXT_SIZE + 20000);
   lseek(fh, lbs->el_index[index].offset, SEEK_SET);
   int n = my_read(fh, buffer.data(), (unsigned int) buffer.size() - 1);
   close(fh);
   if (n <= 0)
      return "";

   std::string raw(buffer.data(), n);
   if (raw.compare(0, 8, "$@MID@$:") != 0)
      return "";

   /* the entry ends where the next one starts */
   size_t next = raw.find("$@MID@$:", 8);
   while (next != std::string::npos && raw[next - 1] != '\n')
      next = raw.find("$@MID@$:", next + 8);
   if (next != std::string::npos)
      raw.resize(next);
   return raw;
}

static std::string trim(const std::string &s) {
   size_t b = s.find_first_not_of(" \t\r");
   if (b == std::string::npos)
      return "";
   size_t e = s.find_last_not_of(" \t\r");
   return s.substr(b, e - b + 1);
}

static std::vector<std::string> split_list(const std::string &s) {
   std::vector<std::string> list;
   size_t start = 0;
   while (start <= s.size()) {
      size_t comma = s.find(',', start);
      std::string item = trim(s.substr(start, comma == std::string::npos ? std::string::npos : comma - start));
      if (!item.empty())
         list.push_back(item);
      if (comma == std::string::npos)
         break;
      start = comma + 1;
   }
   return list;
}

static Snapshot parse_entry(const std::string &raw) {
   Snapshot snap;
   size_t pos = 0;

   while (pos < raw.size()) {
      size_t eol = raw.find('\n', pos);
      if (eol == std::string::npos)
         eol = raw.size();
      std::string line = raw.substr(pos, eol - pos);
      if (!line.empty() && line.back() == '\r')
         line.pop_back();
      pos = eol + 1;

      if (line == ENTRY_SEPARATOR) {
         snap.text = pos < raw.size() ? raw.substr(pos) : "";
         /* el_submit appends a newline after the text */
         if (!snap.text.empty() && snap.text.back() == '\n')
            snap.text.pop_back();
         if (!snap.text.empty() && snap.text.back() == '\r')
            snap.text.pop_back();
         break;
      }

      size_t colon = line.find(':');
      if (colon == std::string::npos)
         continue;
      std::string key = line.substr(0, colon);
      std::string value = trim(line.substr(colon + 1));

      if (key == "$@MID@$" || key == "Locked by" || key == "Draft")
         continue;
      else if (key == "Date")
         snap.date = value;
      else if (key == "In reply to")
         snap.in_reply_to = value;
      else if (key == "Reply to")
         snap.reply_to = value;
      else if (key == "Encoding")
         snap.encoding = value;
      else if (key == "Attachment")
         snap.attachments = split_list(value);
      else
         snap.attributes.push_back(std::make_pair(key, value));
   }
   return snap;
}

static bool is_draft(const std::string &raw) {
   size_t sep = raw.find(ENTRY_SEPARATOR);
   std::string header = raw.substr(0, sep);
   return header.find("\nDraft: ") != std::string::npos;
}

static std::vector<Revision> read_history_file(const std::string &path) {
   std::vector<Revision> list;

   int fh = open(path.c_str(), O_RDONLY | O_BINARY);
   if (fh < 0)
      return list;
   off_t size = lseek(fh, 0, SEEK_END);
   lseek(fh, 0, SEEK_SET);
   std::string data(size, '\0');
   int n = size > 0 ? my_read(fh, &data[0], (unsigned int) size) : 0;
   close(fh);
   if (n <= 0)
      return list;
   data.resize(n);

   size_t pos = 0;
   while (pos < data.size()) {
      if (data.compare(pos, 8, "$@REV@$:") != 0) {
         /* skip separators or a damaged record up to the next revision */
         size_t next = data.find("$@REV@$:", pos + 1);
         if (next == std::string::npos)
            break;
         pos = next;
         continue;
      }

      Revision r;
      long entry_size = -1;
      while (pos < data.size()) {
         size_t eol = data.find('\n', pos);
         if (eol == std::string::npos)
            eol = data.size();
         std::string line = data.substr(pos, eol - pos);
         pos = eol + 1;
         size_t colon = line.find(':');
         if (colon == std::string::npos)
            continue;
         std::string key = line.substr(0, colon);
         std::string value = trim(line.substr(colon + 1));

         if (key == "$@REV@$")
            r.rev = atoi(value.c_str());
         else if (key == "Rev-Time")
            r.time = (time_t) atol(value.c_str());
         else if (key == "Rev-Action")
            r.action = value;
         else if (key == "Rev-User")
            r.user = value;
         else if (key == "Rev-Name")
            r.name = value;
         else if (key == "Rev-Host")
            r.host = value;
         else if (key == "Rev-From")
            r.from = value;
         else if (key == "Rev-Size") {
            entry_size = atol(value.c_str());
            break;
         }
      }

      if (entry_size < 0 || pos + entry_size > data.size())
         break;
      r.raw = data.substr(pos, entry_size);
      r.snap = parse_entry(r.raw);
      pos += entry_size;
      list.push_back(r);
   }
   return list;
}

static std::vector<Revision> read_history(LOGBOOK *lbs, int message_id) {
   return read_history_file(history_file(lbs, message_id));
}

BOOL history_exists(LOGBOOK *lbs, int message_id) {
   return lbs != NULL && path_exists(history_file(lbs, message_id));
}

/*---- writing history files ---------------------------------------*/

static std::string single_line(const std::string &s) {
   std::string r = s;
   for (char &c : r)
      if (c == '\r' || c == '\n')
         c = ' ';
   return r;
}

static int next_revision_number(LOGBOOK *lbs, int message_id) {
   std::vector<Revision> list = read_history(lbs, message_id);
   return list.empty() ? 1 : list.back().rev + 1;
}

/* Appends a revision. user_override is used for revisions not made by the current web user. */
static void append_revision(LOGBOOK *lbs, int message_id, const char *action, const std::string &raw,
                            time_t when, const char *user_override, const std::string &from = "") {
   make_dir(history_dir(lbs));

   std::string user, name, host;
   if (user_override) {
      user = user_override;
   } else {
      if (isparam("unm")) {
         char full_name[256];
         user = getparam("unm");
         full_name[0] = 0;
         if (get_full_name(lbs, getparam("unm"), full_name) == 1 && full_name[0])
            name = full_name;
      }
      host = rem_host;
      if (rem_host_ip[0] && strcmp(rem_host, rem_host_ip) != 0)
         host += host.empty() ? std::string(rem_host_ip) : std::string(" (") + rem_host_ip + ")";
   }

   char date[80];
   strftime(date, sizeof(date), "%a %b %d %H:%M:%S %Y", localtime(&when));

   std::string record = "$@REV@$: " + std::to_string(next_revision_number(lbs, message_id)) + "\n";
   record += std::string("Rev-Date: ") + date + "\n";
   record += "Rev-Time: " + std::to_string((long) when) + "\n";
   record += std::string("Rev-Action: ") + action + "\n";
   if (!user.empty())
      record += "Rev-User: " + single_line(user) + "\n";
   if (!name.empty())
      record += "Rev-Name: " + single_line(name) + "\n";
   if (!host.empty())
      record += "Rev-Host: " + single_line(host) + "\n";
   if (!from.empty())
      record += "Rev-From: " + from + "\n";
   record += "Rev-Size: " + std::to_string(raw.size()) + "\n";
   record += raw;
   if (raw.empty() || raw.back() != '\n')
      record += "\n";

   int fh = open(history_file(lbs, message_id).c_str(), O_WRONLY | O_CREAT | O_APPEND | O_BINARY, 0644);
   if (fh < 0) {
      eprintf("Cannot write history file \"%s\"\n", history_file(lbs, message_id).c_str());
      return;
   }
   if (write(fh, record.c_str(), record.size()) != (int) record.size())
      eprintf("Error writing history file \"%s\"\n", history_file(lbs, message_id).c_str());
   close(fh);
}

/* Entries that existed before history was enabled get their current content as revision 1 */
static void ensure_baseline(LOGBOOK *lbs, int message_id) {
   if (history_exists(lbs, message_id))
      return;
   std::string raw = read_entry_raw(lbs, message_id);
   if (raw.empty() || is_draft(raw))
      return;

   Snapshot snap = parse_entry(raw);
   time_t when = snap.date.empty() ? 0 : date_to_ltime(snap.date.c_str());
   if (when <= 0)
      when = time(NULL);
   append_revision(lbs, message_id, HIST_ORIGINAL, raw, when, "");
}

void history_before_change(LOGBOOK *lbs, int message_id) {
   if (!history_enabled(lbs) || message_id <= 0)
      return;
   ensure_baseline(lbs, message_id);
}

/* Gives the history of a deleted entry its own file name, so that a new entry reusing the
   same ID starts with an empty history. The file stays available for viewing and restoring. */
static void move_deleted_history(LOGBOOK *lbs, int message_id) {
   std::string current = history_file(lbs, message_id);
   if (!path_exists(current))
      return;
   std::vector<Revision> list = read_history(lbs, message_id);
   long when = list.empty() ? (long) time(NULL) : (long) list.back().time;
   std::string target;
   for (int n = 0;; n++) {
      target = history_dir(lbs) + std::to_string(message_id) + ".deleted-" + std::to_string(when + n) + ".hist";
      if (!path_exists(target))
         break;
   }
   if (rename(current.c_str(), target.c_str()) != 0)
      eprintf("Cannot rename history file \"%s\" to \"%s\"\n", current.c_str(), target.c_str());
}

void history_after_change(LOGBOOK *lbs, int message_id, const char *action, BOOL new_entry) {
   if (!history_enabled(lbs) || message_id <= 0)
      return;

   std::string raw = read_entry_raw(lbs, message_id);
   if (raw.empty() || is_draft(raw))
      return;

   /* An existing history ending with a deletion belongs to another entry whose ID has been
      reused, unless this is a restore. Drafts of new entries are submitted as edits, so
      new_entry alone does not catch every case. */
   std::vector<Revision> list = read_history(lbs, message_id);
   bool reused = !list.empty() && list.back().action == HIST_DELETE && strcmp(action, HIST_RESTORE) != 0;
   if (new_entry || reused) {
      move_deleted_history(lbs, message_id);
      list.clear();
   }

   /* nothing to record if the content did not change (e.g. "Submit" without modification) */
   if (!list.empty() && list.back().action != HIST_DELETE) {
      Snapshot a = list.back().snap, b = parse_entry(raw);
      if (a.date == b.date && a.attributes == b.attributes && a.text == b.text &&
          a.attachments == b.attachments && a.encoding == b.encoding)
         return;
   }

   /* the first recorded version of a new entry (or of a submitted draft) is its creation */
   if (list.empty() && strcmp(action, HIST_EDIT) == 0)
      action = HIST_CREATE;

   const char *user = strcmp(action, HIST_SYNC) == 0 ? "" : NULL;
   append_revision(lbs, message_id, action, raw, time(NULL), user);
}

void history_record_delete(LOGBOOK *lbs, int message_id) {
   if (!history_enabled(lbs) || message_id <= 0)
      return;
   std::string raw = read_entry_raw(lbs, message_id);
   if (raw.empty() || is_draft(raw))
      return;
   ensure_baseline(lbs, message_id);
   append_revision(lbs, message_id, HIST_DELETE, raw, time(NULL), NULL);
}

BOOL history_archive_attachment(LOGBOOK *lbs, const char *file_name) {
   if (!history_enabled(lbs) || !cfg_flag(lbs, "History attachments", true))
      return FALSE;
   if (!valid_attachment_name(file_name))
      return FALSE;

   std::string source = attachment_path(lbs, file_name);
   if (!path_exists(source))
      return FALSE;

   make_dir(history_dir(lbs));
   make_dir(archive_dir(lbs));
   std::string target = archive_dir(lbs) + file_name;
   remove(target.c_str());   /* rename() does not overwrite on Windows */
   if (rename(source.c_str(), target.c_str()) != 0) {
      eprintf("Cannot archive attachment \"%s\" to \"%s\"\n", source.c_str(), target.c_str());
      return FALSE;
   }
   return TRUE;
}

/* Every entry gets a "History" link: entries that were never modified since history was
   enabled show their current content as the only version (see show_history) */
BOOL history_viewable(LOGBOOK *lbs, int message_id) {
   return history_enabled(lbs) && can_view(lbs) &&
          (history_exists(lbs, message_id) || !read_entry_raw(lbs, message_id).empty());
}

BOOL history_archived_attachment(LOGBOOK *lbs, const char *file_name, char *path, int size) {
   if (!history_enabled(lbs) || !valid_attachment_name(file_name) || !can_view(lbs))
      return FALSE;
   std::string archived = archive_dir(lbs) + file_name;
   if (!path_exists(archived))
      return FALSE;
   strlcpy(path, archived.c_str(), size);
   return TRUE;
}

/*---- web interface helpers ---------------------------------------*/

static std::string html(const std::string &s) {
   std::string r;
   for (char c : s) {
      switch (c) {
         case '<': r += "&lt;"; break;
         case '>': r += "&gt;"; break;
         case '&': r += "&amp;"; break;
         case '"': r += "&quot;"; break;
         default: r += c;
      }
   }
   return r;
}

static std::string format_time(LOGBOOK *lbs, time_t t) {
   char format[256], str[256];
   if (!getcfg(lbs->name, "Time format", format, sizeof(format)))
      strlcpy(format, DEFAULT_TIME_FORMAT, sizeof(format));
   strftime(str, sizeof(str), format, localtime(&t));
   return str;
}

/* Entry date as displayed by elogd, or the stored text if it cannot be parsed */
static std::string format_entry_time(LOGBOOK *lbs, const std::string &date) {
   time_t t = date.empty() ? 0 : date_to_ltime(date.c_str());
   return t > 0 ? format_time(lbs, t) : date;
}

static std::string action_label(const std::string &action) {
   if (action == HIST_ORIGINAL)
      return loc("Original version");
   if (action == HIST_CREATE)
      return loc("Created");
   if (action == HIST_EDIT)
      return loc("Edited");
   if (action == HIST_DELETE)
      return loc("Deleted");
   if (action == HIST_RESTORE)
      return loc("Restored");
   if (action == HIST_SYNC)
      return loc("Synchronized");
   return action;
}

static std::string user_label(const Revision &r) {
   std::string s = r.name.empty() ? r.user : r.name;
   if (s.empty())
      s = r.host;
   if (s.empty())
      s = r.action == HIST_SYNC ? std::string(loc("Remote server")) : std::string("-");
   return s;
}

/* Short description of what changed between two revisions */
static std::string change_summary(const Revision *prev, const Revision &cur) {
   if (cur.action == HIST_DELETE)
      return loc("Entry deleted");
   if (prev == NULL)
      return "";

   std::vector<std::string> changes;
   const Snapshot &a = prev->snap, &b = cur.snap;

   /* attributes present in either version */
   std::vector<std::string> names;
   for (auto &p : a.attributes)
      names.push_back(p.first);
   for (auto &p : b.attributes)
      if (std::find(names.begin(), names.end(), p.first) == names.end())
         names.push_back(p.first);

   for (auto &n : names) {
      std::string va, vb;
      for (auto &p : a.attributes)
         if (p.first == n)
            va = p.second;
      for (auto &p : b.attributes)
         if (p.first == n)
            vb = p.second;
      if (va != vb)
         changes.push_back(n);
   }
   if (a.date != b.date)
      changes.push_back(loc("Entry time"));
   if (a.text != b.text)
      changes.push_back(loc("Text"));
   if (a.attachments != b.attachments)
      changes.push_back(loc("Attachments"));

   std::string s;
   for (size_t i = 0; i < changes.size(); i++)
      s += (i ? ", " : "") + changes[i];
   return s;
}

/* The history file shown by the web interface: the history of entry "id" or, when "deleted"
   is set, the history of a deleted entry whose ID has since been reused
   (<id>.deleted-<time>.hist, see move_deleted_history) */
struct HistRef {
   int id = 0;
   std::string deleted;
};

static std::string ref_file(LOGBOOK *lbs, const HistRef &h) {
   if (h.deleted.empty())
      return history_file(lbs, h.id);
   return history_dir(lbs) + std::to_string(h.id) + ".deleted-" + h.deleted + ".hist";
}

static void page_header(LOGBOOK *lbs, const HistRef &h, const std::string &title) {
   char path[80];
   snprintf(path, sizeof(path), "%d", h.id);
   show_standard_header(lbs, TRUE, title.c_str(), path, FALSE, NULL, NULL, 0);
   show_standard_title(lbs, "", 0);
}

static void page_menu(const std::vector<std::pair<std::string, std::string> > &items) {
   rsprintf("<tr><td class=\"menuframe\"><span class=\"menu1\">\n");
   for (size_t i = 0; i < items.size(); i++) {
      if (i)
         rsprintf("|\n");
      rsprintf("&nbsp;<a href=\"%s\">%s</a>&nbsp;\n", items[i].first.c_str(), html(items[i].second).c_str());
   }
   rsprintf("</span></td></tr>\n\n");
}

static void page_footer(LOGBOOK *lbs) {
   rsprintf("</table>\n");
   show_bottom_text(lbs);
   rsprintf("</form></body></html>\r\n");
}

static std::string entry_link(const HistRef &h) {
   return std::to_string(h.id);
}

static std::string history_link(const HistRef &h, const std::string &params = "") {
   std::string s = std::to_string(h.id) + "?cmd=History";
   if (!h.deleted.empty())
      s += "&amp;deleted=" + h.deleted;
   if (!params.empty())
      s += "&amp;" + params;
   return s;
}

/* history_link() for HTTP redirects, which must not be HTML-encoded */
static std::string history_url(const HistRef &h, const std::string &params = "") {
   std::string s = history_link(h, params);
   size_t pos;
   while ((pos = s.find("&amp;")) != std::string::npos)
      s.replace(pos, 5, "&");
   return s;
}

/*---- version list ------------------------------------------------*/

static std::vector<std::string> archived_attachments(LOGBOOK *lbs, const HistRef &h,
                                                     const std::vector<Revision> &list);

static void show_version_list(LOGBOOK *lbs, const HistRef &h, const std::vector<Revision> &list) {
   bool deleted = !list.empty() && list.back().action == HIST_DELETE;

   char title[256];
   snprintf(title, sizeof(title), "%s #%d", loc("History of entry"), h.id);
   page_header(lbs, h, title);

   std::vector<std::pair<std::string, std::string> > menu;
   if (!deleted)
      menu.push_back(std::make_pair(entry_link(h), loc("Back to entry")));
   menu.push_back(std::make_pair(std::string("./"), loc("List")));
   if (deleted && can_restore(lbs, h.id))
      menu.push_back(std::make_pair(history_link(h, "restore=" + std::to_string(list.back().rev)),
                                    loc("Restore this entry")));
   if (is_admin(lbs)) {
      size_t n_archived = archived_attachments(lbs, h, list).size();
      if (n_archived > 0) {
         char str[256];
         snprintf(str, sizeof(str), loc("Delete archived attachments (%d)"), (int) n_archived);
         menu.push_back(std::make_pair(history_link(h, "purge=1"), std::string(str)));
      }
   }
   if (history_deleted_allowed(lbs))
      menu.push_back(std::make_pair(std::string("./?cmd=History"), loc("Deleted entries")));
   page_menu(menu);

   rsprintf("<tr><td><table class=\"listframe\" width=\"100%%\" cellspacing=0>\n");
   rsprintf("<tr><td colspan=7 class=\"attribvalue\"><b>%s</b>", html(title).c_str());
   if (deleted)
      rsprintf(" &mdash; <b>%s</b>", loc("This entry has been deleted"));
   rsprintf("</td></tr>\n");

   rsprintf("<tr><th class=\"listtitle\" colspan=2>%s</th>", loc("Compare"));
   rsprintf("<th class=\"listtitle\">%s</th>", loc("Version"));
   rsprintf("<th class=\"listtitle\">%s</th>", loc("Date"));
   rsprintf("<th class=\"listtitle\">%s</th>", loc("User"));
   rsprintf("<th class=\"listtitle\">%s</th>", loc("Action"));
   rsprintf("<th class=\"listtitle\">%s</th></tr>\n", loc("Changes"));

   /* newest first */
   for (int i = (int) list.size() - 1; i >= 0; i--) {
      const Revision &r = list[i];
      const Revision *prev = i > 0 ? &list[i - 1] : NULL;
      const char *cls = (list.size() - i) % 2 ? "list1" : "list2";
      bool is_current = !deleted && i == (int) list.size() - 1;

      rsprintf("<tr>");
      if (r.action == HIST_DELETE) {
         rsprintf("<td class=\"%s\"></td><td class=\"%s\"></td>", cls, cls);
      } else {
         /* default selection compares the two newest versions */
         rsprintf("<td class=\"%s\" align=center><input type=radio name=diff value=%d%s></td>", cls, r.rev,
                  i == (int) list.size() - 2 ? " checked" : "");
         rsprintf("<td class=\"%s\" align=center><input type=radio name=diff2 value=%d%s></td>", cls, r.rev,
                  i == (int) list.size() - 1 ? " checked" : "");
      }

      rsprintf("<td class=\"%s\" align=center><a href=\"%s\">%d</a>%s</td>", cls,
               history_link(h, "rev=" + std::to_string(r.rev)).c_str(), r.rev,
               is_current ? (std::string(" (") + loc("current") + ")").c_str() : "");
      rsprintf("<td class=\"%s\" nowrap>%s</td>", cls, html(format_time(lbs, r.time)).c_str());
      rsprintf("<td class=\"%s\"", cls);
      if (!r.host.empty())
         rsprintf(" title=\"%s\"", html(r.host).c_str());
      rsprintf(">%s</td>", html(user_label(r)).c_str());
      rsprintf("<td class=\"%s\">%s</td>", cls, html(action_label(r.action)).c_str());
      rsprintf("<td class=\"%s\">%s</td></tr>\n", cls, html(change_summary(prev, r)).c_str());
   }

   rsprintf("<tr><td colspan=7 class=\"attribvalue\">\n");
   rsprintf("<input type=hidden name=cmd value=\"History\">\n");
   if (!h.deleted.empty())
      rsprintf("<input type=hidden name=deleted value=\"%s\">\n", h.deleted.c_str());
   if (list.size() > 1)
      rsprintf("<input type=submit value=\"%s\">\n", loc("Compare selected versions"));
   rsprintf("</td></tr>\n");

   rsprintf("</table></td></tr>\n");
   page_footer(lbs);
}

/*---- single version ----------------------------------------------*/

static const Revision *find_revision(const std::vector<Revision> &list, int rev) {
   for (auto &r : list)
      if (r.rev == rev)
         return &r;
   return NULL;
}

/* The newest revision holding content (a deletion record repeats the last content) */
static const Revision *latest_content(const std::vector<Revision> &list) {
   for (int i = (int) list.size() - 1; i >= 0; i--)
      if (list[i].action != HIST_DELETE)
         return &list[i];
   return NULL;
}

/* URL of an attachment, relative to the logbook, as used by elogd ("YYMMDD_HHMMSS/name") */
static std::string attachment_url(const std::string &name) {
   char enc[MAX_PATH_LENGTH];
   strlcpy(enc, name.c_str() + 14, sizeof(enc));
   url_encode(enc, sizeof(enc));
   return name.substr(0, 13) + "/" + enc;
}

static bool is_image(const std::string &name) {
   std::string ext = name.substr(name.find_last_of('.') == std::string::npos ? name.size() : name.find_last_of('.'));
   for (char &c : ext)
      c = (char) tolower(c);
   return ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".gif" || ext == ".svg" || ext == ".webp";
}

static std::string revision_caption(LOGBOOK *lbs, const Revision &r) {
   char str[256];
   snprintf(str, sizeof(str), "%s %d", loc("Version"), r.rev);
   std::string caption = std::string(str) + " &mdash; " + html(action_label(r.action));
   std::string user = user_label(r);
   if (user != "-")
      caption += std::string(" ") + loc("by") + " " + html(user);
   return caption + ", " + html(format_time(lbs, r.time));
}

static void show_attachment_list(LOGBOOK *lbs, const Snapshot &snap) {
   if (snap.attachments.empty())
      return;
   rsprintf("<tr><td class=\"attribname\">%s:</td><td class=\"attribvalue\">\n", loc("Attachments"));
   for (auto &name : snap.attachments) {
      if (!valid_attachment_name(name)) {
         rsprintf("%s<br>\n", html(name).c_str());
         continue;
      }
      std::string url = attachment_url(name);
      bool live = path_exists(attachment_path(lbs, name));
      bool archived = !live && path_exists(archive_dir(lbs) + name);

      rsprintf("<a href=\"%s\">%s</a>", url.c_str(), html(name.substr(14)).c_str());
      if (archived)
         rsprintf(" <i>(%s)</i>", loc("archived"));
      else if (!live)
         rsprintf(" <i>(%s)</i>", loc("file no longer available"));
      rsprintf("<br>\n");
      if ((live || archived) && is_image(name))
         rsprintf("<img src=\"%s\" alt=\"%s\" style=\"max-width:400px;margin:4px 0\"><br>\n", url.c_str(),
                  html(name.substr(14)).c_str());
   }
   rsprintf("</td></tr>\n");
}

static void show_version(LOGBOOK *lbs, const HistRef &h, const std::vector<Revision> &list, int rev) {
   const Revision *r = find_revision(list, rev);
   if (r == NULL) {
      show_error(loc("This version does not exist"));
      return;
   }
   /* a deletion record shows the content the entry had when it was deleted */
   const Snapshot &snap = r->snap;
   const Revision *current = latest_content(list);
   bool deleted = list.back().action == HIST_DELETE;

   char title[256];
   snprintf(title, sizeof(title), "%s #%d, %s %d", loc("Entry"), h.id, loc("Version"), r->rev);
   page_header(lbs, h, title);

   std::vector<std::pair<std::string, std::string> > menu;
   menu.push_back(std::make_pair(history_link(h), loc("History")));
   if (!deleted)
      menu.push_back(std::make_pair(entry_link(h), loc("Back to entry")));
   int index = (int) (r - &list[0]);
   if (index > 0 && r->action != HIST_DELETE)
      menu.push_back(std::make_pair(history_link(h, "diff=" + std::to_string(list[index - 1].rev) +
                                                         "&amp;diff2=" + std::to_string(r->rev)),
                                    loc("Compare with previous version")));
   if (current && current->rev != r->rev && r->action != HIST_DELETE)
      menu.push_back(std::make_pair(history_link(h, "diff=" + std::to_string(r->rev) +
                                                         "&amp;diff2=" + std::to_string(current->rev)),
                                    loc("Compare with latest version")));
   if (can_restore(lbs, h.id) && (deleted || current == NULL || current->rev != r->rev))
      menu.push_back(std::make_pair(history_link(h, "restore=" + std::to_string(r->rev)),
                                    deleted ? loc("Restore this entry") : loc("Restore this version")));
   page_menu(menu);

   rsprintf("<tr><td><table class=\"listframe\" width=\"100%%\" cellspacing=0>\n");
   rsprintf("<tr><td colspan=2 class=\"attribvalue\"><b>%s</b>", revision_caption(lbs, *r).c_str());
   if (current && current->rev == r->rev && !deleted)
      rsprintf(" (%s)", loc("current"));
   if (r->action == HIST_DELETE)
      rsprintf("<br>%s", loc("Content of the entry when it was deleted"));
   rsprintf("</td></tr>\n");

   rsprintf("<tr><td nowrap width=\"10%%\" class=\"attribname\">%s:</td><td class=\"attribvalue\">%s</td></tr>\n",
            loc("Entry time"), html(format_entry_time(lbs, snap.date)).c_str());
   for (auto &a : snap.attributes) {
      std::string row = "<tr><td nowrap class=\"attribname\">" + html(a.first) + ":</td><td class=\"attribvalue\">" +
                        html(a.second) + "</td></tr>\n";
      rsputs(row.c_str());
   }
   if (!snap.in_reply_to.empty())
      rsprintf("<tr><td nowrap class=\"attribname\">%s:</td><td class=\"attribvalue\">"
               "<a href=\"%s\">%s</a></td></tr>\n", loc("In reply to"), html(snap.in_reply_to).c_str(),
               html(snap.in_reply_to).c_str());
   show_attachment_list(lbs, snap);
   rsprintf("</table></td></tr>\n");

   /* text, rendered like elogd renders entries; the renderers expect CR/LF line ends
      (el_retrieve converts them the same way, rsputs_elcode breaks lines on '\r') */
   std::string text;
   for (size_t i = 0; i < snap.text.size(); i++) {
      if (snap.text[i] == '\n' && (i == 0 || snap.text[i - 1] != '\r'))
         text += '\r';
      text += snap.text[i];
   }
   rsprintf("<tr><td class=\"messageframe\">");
   if (strieq(snap.encoding.c_str(), "HTML"))
      rsputs(text.c_str());
   else if (strieq(snap.encoding.c_str(), "ELCode"))
      rsputs_elcode(lbs, FALSE, text.c_str());
   else {
      rsputs("<pre class=\"messagepre\">");
      rsputs2(lbs, FALSE, text.c_str());
      rsputs("</pre>");
   }
   rsputs("</td></tr>\n");

   page_footer(lbs);
}

/*---- comparison --------------------------------------------------*/

enum DiffOp { DIFF_SAME, DIFF_DEL, DIFF_ADD };

static std::vector<std::string> split_lines(const std::string &text) {
   std::vector<std::string> lines;
   size_t start = 0;
   while (start <= text.size()) {
      size_t eol = text.find('\n', start);
      std::string line = text.substr(start, eol == std::string::npos ? std::string::npos : eol - start);
      if (!line.empty() && line.back() == '\r')
         line.pop_back();
      lines.push_back(line);
      if (eol == std::string::npos)
         break;
      start = eol + 1;
   }
   return lines;
}

/* Line diff: common prefix and suffix are stripped, the middle part is aligned with a longest
   common subsequence. Very large middle parts are shown as a full replacement. */
static std::vector<std::pair<DiffOp, std::string> > diff_lines(const std::vector<std::string> &a,
                                                               const std::vector<std::string> &b) {
   std::vector<std::pair<DiffOp, std::string> > result;
   size_t prefix = 0;
   while (prefix < a.size() && prefix < b.size() && a[prefix] == b[prefix])
      prefix++;
   size_t suffix = 0;
   while (suffix < a.size() - prefix && suffix < b.size() - prefix &&
          a[a.size() - 1 - suffix] == b[b.size() - 1 - suffix])
      suffix++;

   for (size_t i = 0; i < prefix; i++)
      result.push_back(std::make_pair(DIFF_SAME, a[i]));

   size_t n = a.size() - prefix - suffix, m = b.size() - prefix - suffix;
   if (n * m > 4000000) {
      for (size_t i = 0; i < n; i++)
         result.push_back(std::make_pair(DIFF_DEL, a[prefix + i]));
      for (size_t j = 0; j < m; j++)
         result.push_back(std::make_pair(DIFF_ADD, b[prefix + j]));
   } else {
      /* lcs[i][j] = length of the LCS of a[i..n) and b[j..m) (middle part only) */
      std::vector<std::vector<int> > lcs(n + 1, std::vector<int>(m + 1, 0));
      for (int i = (int) n - 1; i >= 0; i--)
         for (int j = (int) m - 1; j >= 0; j--)
            lcs[i][j] = a[prefix + i] == b[prefix + j] ? lcs[i + 1][j + 1] + 1
                                                       : std::max(lcs[i + 1][j], lcs[i][j + 1]);
      size_t i = 0, j = 0;
      while (i < n || j < m) {
         if (i < n && j < m && a[prefix + i] == b[prefix + j]) {
            result.push_back(std::make_pair(DIFF_SAME, a[prefix + i]));
            i++;
            j++;
         } else if (i < n && (j == m || lcs[i + 1][j] >= lcs[i][j + 1])) {
            /* removed lines are listed before the lines replacing them */
            result.push_back(std::make_pair(DIFF_DEL, a[prefix + i]));
            i++;
         } else {
            result.push_back(std::make_pair(DIFF_ADD, b[prefix + j]));
            j++;
         }
      }
   }

   for (size_t k = a.size() - suffix; k < a.size(); k++)
      result.push_back(std::make_pair(DIFF_SAME, a[k]));
   return result;
}

static const char *STYLE_DEL = "background-color:#ffe6e6";
static const char *STYLE_ADD = "background-color:#e6ffe6";
static const char *STYLE_CODE = "font-family:monospace;white-space:pre-wrap;word-break:break-all";

static void compare_row(const std::string &label, const std::string &va, const std::string &vb) {
   bool changed = va != vb;
   /* values can be long: written with rsputs, rsprintf has a fixed size buffer */
   std::string row = "<tr><td nowrap class=\"attribname\">" + html(label) + ":</td>";
   row += "<td class=\"attribvalue\"" + (changed ? std::string(" style=\"") + STYLE_DEL + "\"" : "") + ">" +
          html(va) + "</td>";
   row += "<td class=\"attribvalue\"" + (changed ? std::string(" style=\"") + STYLE_ADD + "\"" : "") + ">" +
          html(vb) + "</td></tr>\n";
   rsputs(row.c_str());
}

static std::string join(const std::vector<std::string> &list) {
   std::string s;
   for (size_t i = 0; i < list.size(); i++)
      s += (i ? ", " : "") + (list[i].size() > 14 && valid_attachment_name(list[i]) ? list[i].substr(14) : list[i]);
   return s;
}

static void show_text_diff(const std::string &ta, const std::string &tb) {
   const int context = 3;
   std::vector<std::pair<DiffOp, std::string> > diff = diff_lines(split_lines(ta), split_lines(tb));

   /* only lines near a change are shown */
   std::vector<bool> visible(diff.size(), false);
   for (size_t k = 0; k < diff.size(); k++)
      if (diff[k].first != DIFF_SAME)
         for (int d = -context; d <= context; d++)
            if ((int) k + d >= 0 && (int) k + d < (int) diff.size())
               visible[k + d] = true;

   rsprintf("<tr><td colspan=3 class=\"messageframe\">\n");
   if (ta == tb) {
      rsprintf("<i>%s</i>\n", loc("The text is identical"));
   } else {
      rsprintf("<table width=\"100%%\" cellspacing=0 cellpadding=1 style=\"%s\">\n", STYLE_CODE);
      int line_a = 0, line_b = 0;
      bool skipped = false;
      for (size_t k = 0; k < diff.size(); k++) {
         if (diff[k].first != DIFF_ADD)
            line_a++;
         if (diff[k].first != DIFF_DEL)
            line_b++;
         if (!visible[k]) {
            skipped = true;
            continue;
         }
         if (skipped) {
            rsprintf("<tr><td colspan=3 style=\"color:#888\">&hellip;</td></tr>\n");
            skipped = false;
         }
         const char *style = diff[k].first == DIFF_DEL ? STYLE_DEL : diff[k].first == DIFF_ADD ? STYLE_ADD : "";
         const char *sign = diff[k].first == DIFF_DEL ? "&minus;" : diff[k].first == DIFF_ADD ? "+" : "&nbsp;";
         std::string na = diff[k].first == DIFF_ADD ? "" : std::to_string(line_a);
         std::string nb = diff[k].first == DIFF_DEL ? "" : std::to_string(line_b);
         rsprintf("<tr style=\"%s\"><td width=\"1%%\" style=\"color:#888;text-align:right\">%s</td>"
                  "<td width=\"1%%\" style=\"color:#888;text-align:right\">%s</td><td>%s ",
                  style, na.c_str(), nb.c_str(), sign);
         rsputs(html(diff[k].second).c_str());
         rsprintf("</td></tr>\n");
      }
      if (skipped)
         rsprintf("<tr><td colspan=3 style=\"color:#888\">&hellip;</td></tr>\n");
      rsprintf("</table>\n");
   }
   rsprintf("</td></tr>\n");
}

static void show_compare(LOGBOOK *lbs, const HistRef &h, const std::vector<Revision> &list, int rev_a, int rev_b) {
   if (rev_a > rev_b)
      std::swap(rev_a, rev_b);
   const Revision *ra = find_revision(list, rev_a), *rb = find_revision(list, rev_b);
   if (ra == NULL || rb == NULL) {
      show_error(loc("This version does not exist"));
      return;
   }
   const Snapshot &a = ra->snap, &b = rb->snap;

   char title[256];
   snprintf(title, sizeof(title), "%s #%d: %s %d / %d", loc("Entry"), h.id, loc("Compare versions"),
            rev_a, rev_b);
   page_header(lbs, h, title);

   std::vector<std::pair<std::string, std::string> > menu;
   menu.push_back(std::make_pair(history_link(h), loc("History")));
   if (list.back().action != HIST_DELETE)
      menu.push_back(std::make_pair(entry_link(h), loc("Back to entry")));
   page_menu(menu);

   rsprintf("<tr><td><table class=\"listframe\" width=\"100%%\" cellspacing=0>\n");
   rsprintf("<tr><th class=\"listtitle\"></th>");
   rsprintf("<th class=\"listtitle\" width=\"45%%\"><a href=\"%s\">%s</a></th>",
            history_link(h, "rev=" + std::to_string(rev_a)).c_str(), revision_caption(lbs, *ra).c_str());
   rsprintf("<th class=\"listtitle\" width=\"45%%\"><a href=\"%s\">%s</a></th></tr>\n",
            history_link(h, "rev=" + std::to_string(rev_b)).c_str(), revision_caption(lbs, *rb).c_str());

   compare_row(loc("Entry time"), format_entry_time(lbs, a.date), format_entry_time(lbs, b.date));

   /* attributes of both versions, in the order of the newer one */
   std::vector<std::string> names;
   for (auto &p : b.attributes)
      names.push_back(p.first);
   for (auto &p : a.attributes)
      if (std::find(names.begin(), names.end(), p.first) == names.end())
         names.push_back(p.first);
   for (auto &n : names) {
      std::string va, vb;
      for (auto &p : a.attributes)
         if (p.first == n)
            va = p.second;
      for (auto &p : b.attributes)
         if (p.first == n)
            vb = p.second;
      compare_row(n, va, vb);
   }
   if (a.encoding != b.encoding)
      compare_row(loc("Encoding"), a.encoding, b.encoding);
   if (!a.attachments.empty() || !b.attachments.empty())
      compare_row(loc("Attachments"), join(a.attachments), join(b.attachments));

   rsprintf("<tr><th class=\"listtitle\" colspan=3 align=left>%s</th></tr>\n", loc("Text"));
   show_text_diff(a.text, b.text);

   rsprintf("</table></td></tr>\n");
   page_footer(lbs);
}

/*---- restore -----------------------------------------------------*/

static bool entry_exists(LOGBOOK *lbs, int message_id) {
   for (int i = 0; i < *lbs->n_el_index; i++)
      if (lbs->el_index[i].message_id == message_id)
         return true;
   return false;
}

/* Moves an archived attachment back into the logbook directory if it is not there anymore */
static void unarchive_attachment(LOGBOOK *lbs, const std::string &name) {
   if (!valid_attachment_name(name))
      return;
   std::string live = attachment_path(lbs, name), archived = archive_dir(lbs) + name;
   if (path_exists(live) || !path_exists(archived))
      return;
   make_dir(live.substr(0, live.find_last_of(DIR_SEPARATOR) + 1));
   if (rename(archived.c_str(), live.c_str()) != 0)
      eprintf("Cannot restore attachment \"%s\" to \"%s\"\n", archived.c_str(), live.c_str());
}

/* Makes the history file of a deleted entry the history of entry "target_id" */
static void attach_history(LOGBOOK *lbs, const HistRef &h, int target_id) {
   std::string source = ref_file(lbs, h), target = history_file(lbs, target_id);
   if (source == target)
      return;
   move_deleted_history(lbs, target_id);
   if (rename(source.c_str(), target.c_str()) != 0)
      eprintf("Cannot rename history file \"%s\" to \"%s\"\n", source.c_str(), target.c_str());
}

/* Restores revision r. The entry is rewritten if it exists, otherwise it is created again,
   under its old ID if that is still free. Returns the ID of the restored entry or 0. */
static int restore_revision(LOGBOOK *lbs, const HistRef &h, const Revision &r) {
   /* el_submit takes fixed size arrays, too large for the stack */
   static char names[MAX_N_ATTR][NAME_LENGTH], values[MAX_N_ATTR][NAME_LENGTH];
   static char att[MAX_ATTACHMENTS][256];
   const Snapshot &snap = r.snap;

   memset(names, 0, sizeof(names));
   memset(values, 0, sizeof(values));
   memset(att, 0, sizeof(att));
   int n_attr = 0;
   for (auto &a : snap.attributes) {
      if (n_attr == MAX_N_ATTR)
         break;
      strlcpy(names[n_attr], a.first.c_str(), NAME_LENGTH);
      strlcpy(values[n_attr], a.second.c_str(), NAME_LENGTH);
      n_attr++;
   }
   for (size_t i = 0; i < snap.attachments.size() && i < MAX_ATTACHMENTS; i++) {
      unarchive_attachment(lbs, snap.attachments[i]);
      strlcpy(att[i], snap.attachments[i].c_str(), 256);
   }

   bool existing = h.deleted.empty() && entry_exists(lbs, h.id);
   int id;
   if (existing) {
      /* attachments of the current version that the restored one does not have are archived */
      Snapshot current = parse_entry(read_entry_raw(lbs, h.id));
      for (auto &name : current.attachments)
         if (std::find(snap.attachments.begin(), snap.attachments.end(), name) == snap.attachments.end())
            history_archive_attachment(lbs, name.c_str());

      history_before_change(lbs, h.id);
      id = el_submit(lbs, h.id, TRUE, snap.date.c_str(), names, values, n_attr, snap.text.c_str(), "<keep>",
                     "<keep>", snap.encoding.c_str(), att, TRUE, NULL, NULL);
      if (id <= 0)
         return 0;
   } else {
      /* deleted entry: replies were deleted with it, the parent may be gone as well */
      std::string in_reply_to = snap.in_reply_to;
      if (!in_reply_to.empty() && !entry_exists(lbs, atoi(in_reply_to.c_str())))
         in_reply_to = "";
      int wanted = entry_exists(lbs, h.id) ? 0 : h.id;
      id = el_submit(lbs, wanted, FALSE, snap.date.c_str(), names, values, n_attr, snap.text.c_str(),
                     in_reply_to.c_str(), "", snap.encoding.c_str(), att, TRUE, NULL, NULL);
      if (id <= 0)
         return 0;
      attach_history(lbs, h, id);
   }

   std::string from = std::to_string(r.rev);
   if (id != h.id)
      from += " #" + std::to_string(h.id);
   append_revision(lbs, id, HIST_RESTORE, read_entry_raw(lbs, id), time(NULL), NULL, from);
   return id;
}

/*---- archived attachments ----------------------------------------*/

/* Archived files referenced by a history that the current entry does not use anymore */
static std::vector<std::string> archived_attachments(LOGBOOK *lbs, const HistRef &h,
                                                     const std::vector<Revision> &list) {
   std::vector<std::string> in_use;
   if (h.deleted.empty() && entry_exists(lbs, h.id))
      in_use = parse_entry(read_entry_raw(lbs, h.id)).attachments;

   std::vector<std::string> result;
   for (auto &r : list)
      for (auto &name : r.snap.attachments)
         if (valid_attachment_name(name) && path_exists(archive_dir(lbs) + name) &&
             std::find(in_use.begin(), in_use.end(), name) == in_use.end() &&
             std::find(result.begin(), result.end(), name) == result.end())
            result.push_back(name);
   return result;
}

/*---- confirmation dialog -----------------------------------------*/

static void show_confirm(LOGBOOK *lbs, const HistRef &h, const std::string &question,
                         const std::string &param, const std::string &value) {
   page_header(lbs, h, loc("History"));
   rsprintf("<tr><td><table class=\"dlgframe\" cellspacing=0 align=center>\n");
   rsprintf("<tr><td class=\"dlgtitle\">%s</td></tr>\n", question.c_str());
   rsprintf("<tr><td align=center class=\"dlgform\">\n");
   rsprintf("<input type=hidden name=cmd value=\"History\">\n");
   if (!h.deleted.empty())
      rsprintf("<input type=hidden name=deleted value=\"%s\">\n", h.deleted.c_str());
   rsprintf("<input type=hidden name=\"%s\" value=\"%s\">\n", param.c_str(), html(value).c_str());
   rsprintf("<input type=submit name=confirm value=\"%s\">\n", loc("Yes"));
   rsprintf("<input type=submit name=confirm value=\"%s\">\n", loc("No"));
   rsprintf("</td></tr></table></td></tr>\n");
   page_footer(lbs);
}

/*---- deleted entries ---------------------------------------------*/

BOOL history_deleted_allowed(LOGBOOK *lbs) {
   return history_enabled(lbs) && is_admin(lbs);
}

struct DeletedEntry {
   HistRef ref;
   Revision last;     /* the deletion record, holding the last content */
   int n_versions;
};

static std::vector<DeletedEntry> find_deleted_entries(LOGBOOK *lbs) {
   std::vector<DeletedEntry> result;
   char *files = NULL;
   int n = ss_file_find(history_dir(lbs).c_str(), "*.hist", &files);

   for (int i = 0; i < n; i++) {
      std::string name = files + i * MAX_PATH_LENGTH;
      HistRef h;
      h.id = atoi(name.c_str());
      if (h.id <= 0)
         continue;
      size_t dot = name.find(".deleted-");
      if (dot != std::string::npos)
         h.deleted = name.substr(dot + 9, name.size() - dot - 9 - 5);

      std::vector<Revision> list = read_history_file(history_dir(lbs) + name);
      if (list.empty() || list.back().action != HIST_DELETE)
         continue;
      DeletedEntry d;
      d.ref = h;
      d.last = list.back();
      d.n_versions = (int) list.size();
      result.push_back(d);
   }
   if (files)
      xfree(files);

   std::sort(result.begin(), result.end(),
             [](const DeletedEntry &a, const DeletedEntry &b) { return a.last.time > b.last.time; });
   return result;
}

static std::string entry_subject(const Snapshot &snap) {
   for (auto &a : snap.attributes)
      if (strieq(a.first.c_str(), "Subject"))
         return a.second;
   return snap.attributes.empty() ? "" : snap.attributes.front().second;
}

static void show_deleted_list(LOGBOOK *lbs) {
   std::vector<DeletedEntry> list = find_deleted_entries(lbs);
   HistRef none;

   show_standard_header(lbs, TRUE, loc("Deleted entries"), ".", FALSE, NULL, NULL, 0);
   show_standard_title(lbs, "", 0);
   std::vector<std::pair<std::string, std::string> > menu;
   menu.push_back(std::make_pair(std::string("./"), loc("List")));
   page_menu(menu);

   rsprintf("<tr><td><table class=\"listframe\" width=\"100%%\" cellspacing=0>\n");
   rsprintf("<tr><td colspan=5 class=\"attribvalue\"><b>%s</b></td></tr>\n", loc("Deleted entries"));
   if (list.empty()) {
      rsprintf("<tr><td colspan=5 class=\"attribvalue\">%s</td></tr>\n", loc("No deleted entries"));
   } else {
      rsprintf("<tr><th class=\"listtitle\">%s</th><th class=\"listtitle\">%s</th>", loc("ID"), loc("Subject"));
      rsprintf("<th class=\"listtitle\">%s</th><th class=\"listtitle\">%s</th>", loc("Deleted on"), loc("Deleted by"));
      rsprintf("<th class=\"listtitle\">%s</th></tr>\n", loc("Versions"));
      for (size_t i = 0; i < list.size(); i++) {
         const DeletedEntry &d = list[i];
         const char *cls = i % 2 ? "list2" : "list1";
         std::string link = history_link(d.ref);
         std::string row = std::string("<tr><td class=\"") + cls + "\" align=center><a href=\"" + link + "\">" +
                           std::to_string(d.ref.id) + "</a></td>";
         row += std::string("<td class=\"") + cls + "\"><a href=\"" + link + "\">" +
                html(entry_subject(d.last.snap)) + "</a></td>";
         row += std::string("<td class=\"") + cls + "\" nowrap>" + html(format_time(lbs, d.last.time)) + "</td>";
         row += std::string("<td class=\"") + cls + "\">" + html(user_label(d.last)) + "</td>";
         row += std::string("<td class=\"") + cls + "\" align=center>" + std::to_string(d.n_versions) + "</td></tr>\n";
         rsputs(row.c_str());
      }
   }
   rsprintf("</table></td></tr>\n");
   page_footer(lbs);
}

/*---- entry point -------------------------------------------------*/

static bool all_digits(const std::string &s) {
   return !s.empty() && s.find_first_not_of("0123456789") == std::string::npos;
}

void show_history(LOGBOOK *lbs, int message_id) {
   if (!history_enabled(lbs)) {
      show_error(loc("History is not enabled for this logbook"));
      return;
   }
   if (!can_view(lbs)) {
      show_error(loc("You are not allowed to view the history"));
      return;
   }

   if (message_id <= 0) {
      if (!history_deleted_allowed(lbs)) {
         show_error(loc("Only administrators can view deleted entries"));
         return;
      }
      show_deleted_list(lbs);
      return;
   }

   HistRef h;
   h.id = message_id;
   if (isparam("deleted")) {
      h.deleted = getparam("deleted");
      if (!all_digits(h.deleted)) {
         show_error(loc("Invalid parameter"));
         return;
      }
   }

   std::vector<Revision> list = read_history_file(ref_file(lbs, h));

   /* entry not modified since history was enabled: its current content is the original
      version (nothing is written, the file is created on the first change) */
   if (list.empty() && h.deleted.empty()) {
      std::string raw = read_entry_raw(lbs, h.id);
      if (!raw.empty() && !is_draft(raw)) {
         Revision r;
         r.rev = 1;
         r.action = HIST_ORIGINAL;
         r.raw = raw;
         r.snap = parse_entry(raw);
         r.time = r.snap.date.empty() ? 0 : date_to_ltime(r.snap.date.c_str());
         list.push_back(r);
      }
   }
   if (list.empty()) {
      show_error(loc("No history available for this entry"));
      return;
   }
   /* the content of deleted entries is only shown to administrators, also via a direct URL */
   if (list.back().action == HIST_DELETE && !history_deleted_allowed(lbs)) {
      show_error(loc("Only administrators can view deleted entries"));
      return;
   }
   bool confirmed = isparam("confirm") && strcmp(getparam("confirm"), loc("Yes")) == 0;
   bool cancelled = isparam("confirm") && !confirmed;

   if (isparam("restore")) {
      if (!can_restore(lbs, h.id)) {
         show_error(loc("You are not allowed to restore versions"));
         return;
      }
      const Revision *r = find_revision(list, atoi(getparam("restore")));
      if (r == NULL) {
         show_error(loc("This version does not exist"));
         return;
      }
      if (cancelled) {
         redirect(lbs, history_url(h).c_str());
         return;
      }
      if (!confirmed) {
         char str[256];
         snprintf(str, sizeof(str), loc("Restore version %d of entry #%d?"), r->rev, h.id);
         show_confirm(lbs, h, str, "restore", std::to_string(r->rev));
         return;
      }
      int id = restore_revision(lbs, h, *r);
      if (id <= 0) {
         show_error(loc("The version could not be restored"));
         return;
      }
      redirect(lbs, std::to_string(id).c_str());
      return;
   }

   if (isparam("purge")) {
      if (!is_admin(lbs)) {
         show_error(loc("Only administrators can delete archived attachments"));
         return;
      }
      std::vector<std::string> files = archived_attachments(lbs, h, list);
      if (cancelled || files.empty()) {
         redirect(lbs, history_url(h).c_str());
         return;
      }
      if (!confirmed) {
         char str[256];
         snprintf(str, sizeof(str), loc("Permanently delete %d archived attachments of entry #%d?"),
                  (int) files.size(), h.id);
         show_confirm(lbs, h, str, "purge", "1");
         return;
      }
      for (auto &name : files)
         remove((archive_dir(lbs) + name).c_str());
      redirect(lbs, history_url(h).c_str());
      return;
   }

   if (isparam("rev"))
      show_version(lbs, h, list, atoi(getparam("rev")));
   else if (isparam("diff") && isparam("diff2"))
      show_compare(lbs, h, list, atoi(getparam("diff")), atoi(getparam("diff2")));
   else
      show_version_list(lbs, h, list);
}
