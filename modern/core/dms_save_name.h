#ifndef DMS_SAVE_NAME_H
#define DMS_SAVE_NAME_H

/* Portable filename-only helpers, no filesystem operations and no writes.
   The original single-player game uses CALLSIGN.sgX slot filenames.
   A missing extension inherits the source .sg0...sgf suffix. */
const char *dms_source_save_extension(const char *source_path);
int dms_suggest_save_name(char *output, unsigned int capacity,
                          const char *source_path);
int dms_complete_save_name(char *destination, unsigned int capacity,
                           const char *source_path);

#endif
