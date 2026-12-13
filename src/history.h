/********************************************************************

   Name:         history.h
   Created by:   ELOG contributors

   Contents:     Entry version history (see history.cxx)

   ELOG is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

\********************************************************************/

#ifndef ELOG_HISTORY_H
#define ELOG_HISTORY_H

/* Actions stored in the "Rev-Action" field of a revision */
#define HIST_ORIGINAL "original"   /* entry as it was before history was enabled */
#define HIST_CREATE   "create"
#define HIST_EDIT     "edit"
#define HIST_DELETE   "delete"
#define HIST_RESTORE  "restore"
#define HIST_SYNC     "sync"

/* TRUE if "Enable history = 1" is set for this logbook (or in [global]) */
BOOL history_enabled(LOGBOOK *lbs);

/* TRUE if a history file exists for this entry */
BOOL history_exists(LOGBOOK *lbs, int message_id);

/* TRUE if the entry has a history that the current user is allowed to see */
BOOL history_viewable(LOGBOOK *lbs, int message_id);

/* Call before an existing entry is modified: stores its current content as the first
   revision if the entry has no history yet (entries created before history was enabled). */
void history_before_change(LOGBOOK *lbs, int message_id);

/* Call after an entry has been written: appends its new content as a revision.
   new_entry is TRUE when the entry did not exist before: elogd reuses the ID of a deleted
   last entry, so the history of that deleted entry is first moved aside. */
void history_after_change(LOGBOOK *lbs, int message_id, const char *action, BOOL new_entry);

/* Call before an entry is deleted: records the deletion, keeping the last content. */
void history_record_delete(LOGBOOK *lbs, int message_id);

/* Moves an attachment file to the history archive instead of deleting it.
   Returns TRUE if the file was archived, FALSE if the caller should delete it. */
BOOL history_archive_attachment(LOGBOOK *lbs, const char *file_name);

/* If an attachment has been archived and the user may view the history, stores its path
   in "path" and returns TRUE. Used to serve attachments of previous versions. */
BOOL history_archived_attachment(LOGBOOK *lbs, const char *file_name, char *path, int size);

/* TRUE if the current user may see the list of deleted entries (administrators) */
BOOL history_deleted_allowed(LOGBOOK *lbs);

/* Web interface for "?cmd=History" (version list, view, compare, restore, ...) */
void show_history(LOGBOOK *lbs, int message_id);

#endif
