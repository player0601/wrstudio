/* ==========================================================================
 *  celltrie.inc -- string-keyed maps (AMX Mod X "tries"): each key holds a
 *  number, a string or an array.
 * ========================================================================== */
#if defined _celltrie_included
  #endinput
#endif
#define _celltrie_included

const Trie:Invalid_Trie = Trie:0;
const Snapshot:Invalid_Snapshot = Snapshot:0;

native Trie:TrieCreate();
native TrieClear(Trie:handle);
native bool:TrieSetCell(Trie:handle, const key[], any:value, bool:replace = true);
native bool:TrieSetString(Trie:handle, const key[], const value[], bool:replace = true);
native bool:TrieSetArray(Trie:handle, const key[], const any:buffer[], size, bool:replace = true);
/** @return false if the key is missing or holds something else */
native bool:TrieGetCell(Trie:handle, const key[], &any:value);
native bool:TrieGetString(Trie:handle, const key[], output[], outputsize, &size = 0);
native bool:TrieGetArray(Trie:handle, const key[], any:output[], outputsize, &size = 0);
native bool:TrieDeleteKey(Trie:handle, const key[]);
native bool:TrieKeyExists(Trie:handle, const key[]);
native bool:TrieDestroy(&Trie:handle);
native TrieGetSize(Trie:handle);

/** The keys as they are now (sorted), to walk through them. */
native Snapshot:TrieSnapshotCreate(Trie:handle);
native TrieSnapshotLength(Snapshot:handle);
native TrieSnapshotKeyBufferSize(Snapshot:handle, index);
native TrieSnapshotGetKey(Snapshot:handle, index, buffer[], maxlength);
native TrieSnapshotDestroy(&Snapshot:handle);
