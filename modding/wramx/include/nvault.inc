/* ==========================================================================
 *  nvault.inc -- a key/value store kept on disk (AMX Mod X's nVault):
 *  wramx/data/vault/<name>.vault. Survives quitting the game; shared by the
 *  plugins that open the same name. Every entry has a time stamp (seconds
 *  since 1970); nvault_pset makes one that nvault_prune leaves alone.
 * ========================================================================== */
#if defined _nvault_included
  #endinput
#endif
#define _nvault_included

#if !defined INVALID_HANDLE
const INVALID_HANDLE = -1;
#endif

/** @param name  letters, digits and _ ("xp_levels") @return vault, INVALID_HANDLE on error */
native nvault_open(const name[]);
native nvault_close(vault);
/**
 * nvault_get(vault, key)            -> the value as a number
 * nvault_get(vault, key, Float:f)   -> f = the value as a Float
 * nvault_get(vault, key, buf, len)  -> the string, returns its length
 */
native nvault_get(vault, const key[], any:...);
native nvault_lookup(vault, const key[], value[], maxlen, &timestamp);
native nvault_set(vault, const key[], const value[]);
/** Permanent: nvault_prune doesn't remove it. */
native nvault_pset(vault, const key[], const value[]);
native nvault_remove(vault, const key[]);
native nvault_touch(vault, const key[], timestamp = -1);
/** Removes non-permanent entries stamped between start and end. @return how many */
native nvault_prune(vault, start, end);
