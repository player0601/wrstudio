/* ==========================================================================
 *  wrstring.inc -- string functions (AMX Mod X names). Strings are
 *  unpacked: one character per cell.
 * ========================================================================== */
#if defined _wrstring_included
  #endinput
#endif
#define _wrstring_included

/** Formats into output (max len characters): %d %i %u %x %c %s %f %.2f %b %% */
native format(output[], len, const format[], any:...);
native formatex(output[], len, const format[], any:...);
native strlen(const string[]);
native copy(dest[], len, const src[]);
native add(dest[], len, const src[], max = 0);
native equal(const a[], const b[], c = 0);
native equali(const a[], const b[], c = 0);
/**
 * format() with the arguments of the function calling it, from the vararg-th
 * on -- for your own stocks that take (const fmt[], any:...):
 *   my_print(const fmt[], any:...) { new s[128]; vformat(s, charsmax(s), fmt, 2); ... }
 */
native vformat(buffer[], len, const fmt[], vararg);
/** < 0, 0, > 0 like C's strcmp (for sorting). */
native strcmp(const string1[], const string2[], bool:ignorecase = false);
native strncmp(const string1[], const string2[], num, bool:ignorecase = false);
/** Index of search in source, -1 if absent. */
native contain(const source[], const search[]);
native containi(const source[], const search[]);
native str_to_num(const string[]);
native Float:str_to_float(const string[]);
native num_to_str(num, string[], len);
native float_to_str(Float:fl, string[], len);
native strtolower(string[]);
native strtoupper(string[]);
/** Replaces the first occurrence. */
native replace(text[], len, const what[], const with[]);
/** Replaces every occurrence, returns how many. */
native replace_all(text[], len, const what[], const with[]);
native trim(text[]);
/** Splits at the first space. */
native strbreak(const text[], left[], leftlen, right[], rightlen);
/** Splits into words ("quoted" ones keep their spaces): parse(text, a, 31, b, 31, ...). Returns how many. */
native parse(const text[], any:...);
native isdigit(ch);
native isalpha(ch);
native isspace(ch);
native isalnum(ch);
