/* ==========================================================================
 *  regex.inc -- regular expressions (AMX Mod X names). The syntax is
 *  ECMAScript's (as in JavaScript), close to PCRE for everyday patterns.
 *  Flags: "i" = ignore case. The escape character is \\, so a digit is "\\d".
 * ========================================================================== */
#if defined _regex_included
  #endinput
#endif
#define _regex_included

const Regex:REGEX_MATCH_FAIL   = Regex:-2;
const Regex:REGEX_PATTERN_FAIL = Regex:-1;
const Regex:REGEX_NO_MATCH     = Regex:0;
const Regex:REGEX_OK           = Regex:1;

native Regex:regex_compile(const pattern[], &ret = 0, error[] = "", maxLen = 0, const flags[] = "");
/** @return substrings (> 0) on a match, 0 none, -2 error */
native regex_match_c(const string[], Regex:pattern, &ret = 0);
/** @return a handle to read substrings from (regex_free it), 0 no match, -1 bad pattern */
native Regex:regex_match(const string[], const pattern[], &ret = 0, error[] = "", maxLen = 0, const flags[] = "");
native regex_match_simple(const str[], const pattern[], const flags[] = "", error[] = "", maxLen = 0);
/** Substring str_id of the last match (0 = all of it). */
native regex_substr(Regex:id, str_id, buffer[], maxLen);
/** Replaces every match ($1 ... in replace). @return matches replaced */
native regex_replace(Regex:pattern, string[], maxLen, const replace[], flags = 0);
native regex_free(&Regex:id);
