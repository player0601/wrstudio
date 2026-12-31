/* ==========================================================================
 *  wrfile.inc -- files (AMX Mod X names). Paths are relative to the game's
 *  wramx folder: "data/scores.txt" is <game>\wramx\data\scores.txt.
 *  Absolute paths and ".." are refused. Folders are created when writing.
 * ========================================================================== */
#if defined _wrfile_included
  #endinput
#endif
#define _wrfile_included

native file_exists(const file[]);
native dir_exists(const dir[]);
native mkdir(const dir[]);
native delete_file(const file[]);
/** Size in bytes, -1 if missing. */
native file_size(const file[]);
/**
 * Reads line `line` (0 = first) into text.
 * @return the next line's index, 0 when there is no such line
 */
native read_file(const file[], line, text[], len, &txtlen);
/** Writes text as line `line`, or appends it with line = -1. */
native write_file(const file[], const text[], line = -1);

/** Opens a file: mode "r", "w", "a", "rb"... @return handle, 0 on failure */
native fopen(const file[], const mode[]);
native fclose(file);
/** Reads one line including its line break. @return characters read, 0 at the end */
native fgets(file, buffer[], maxlength);
native fputs(file, const text[]);
native fprintf(file, const fmt[], any:...);
native feof(file);

/** "configs" -- the folder for settings files. */
native get_configsdir(name[], len);
/** "data" -- the folder for plugin data. */
native get_datadir(name[], len);
