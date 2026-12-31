/* ==========================================================================
 *  cellarray.inc -- dynamic arrays (AMX Mod X names and behaviour).
 *  An array holds items of `cellsize` cells each: numbers, strings (cut to
 *  cellsize - 1 characters) or small arrays. Handles belong to the plugin
 *  that made them and are freed when it unloads.
 * ========================================================================== */
#if defined _cellarray_included
  #endinput
#endif
#define _cellarray_included

const Array:Invalid_Array = Array:0;

/** @param cellsize  cells per item (1 for numbers, 32 for strings of 31 chars ...) */
native Array:ArrayCreate(cellsize = 1, reserved = 32);
native Array:ArrayClone(Array:which);
native ArrayClear(Array:which);
native ArraySize(Array:which);
native bool:ArrayResize(Array:which, newsize);
/** @return cells copied */
native ArrayGetArray(Array:which, item, any:output[], size = -1);
native ArrayGetCell(Array:which, item, block = 0, bool:asChar = false);
native ArrayGetString(Array:which, item, output[], size);
native ArraySetArray(Array:which, item, const any:input[], size = -1);
native ArraySetCell(Array:which, item, any:input, block = 0, bool:asChar = false);
native ArraySetString(Array:which, item, const input[]);
/** @return the new item's index */
native ArrayPushArray(Array:which, const any:input[], size = -1);
native ArrayPushCell(Array:which, any:input);
native ArrayPushString(Array:which, const input[]);
native ArrayInsertArrayAfter(Array:which, item, const any:input[]);
native ArrayInsertCellAfter(Array:which, item, any:input);
native ArrayInsertStringAfter(Array:which, item, const input[]);
native ArrayInsertArrayBefore(Array:which, item, const any:input[]);
native ArrayInsertCellBefore(Array:which, item, any:input);
native ArrayInsertStringBefore(Array:which, item, const input[]);
native ArraySwap(Array:which, item1, item2);
native ArrayDeleteItem(Array:which, item);
/** @return the first item equal to it, -1 if none */
native ArrayFindString(Array:which, const item[]);
native ArrayFindValue(Array:which, any:item);
/** Frees the array and sets the handle to Invalid_Array. */
native ArrayDestroy(&Array:which);
/**
 * Sorts with your function:
 *   public cmp(Array:array, item1, item2, const data[], data_size)
 * returns < 0 when item1 goes first, > 0 when item2 does, 0 when equal.
 * ArraySortEx gets the items' values (their first cell) instead of indexes.
 */
native ArraySort(Array:array, const comparefunc[], data[] = "", data_size = 0);
native ArraySortEx(Array:array, const comparefunc[], data[] = "", data_size = 0);
