/* ==========================================================================
 *  datapack.inc -- a pack of values written and read back in order (AMX Mod
 *  X names); handy to hand several values to a task.
 * ========================================================================== */
#if defined _datapack_included
  #endinput
#endif
#define _datapack_included

const DataPack:Invalid_DataPack = DataPack:0;

native DataPack:CreateDataPack();
native WritePackCell(DataPack:pack, any:cell);
native WritePackFloat(DataPack:pack, Float:val);
native WritePackString(DataPack:pack, const str[]);
native ReadPackCell(DataPack:pack);
native Float:ReadPackFloat(DataPack:pack);
native ReadPackString(DataPack:pack, buffer[], maxlen);
/** Back to the start; clear = true also empties it. */
native ResetPack(DataPack:pack, bool:clear = false);
native GetPackPosition(DataPack:pack);
native SetPackPosition(DataPack:pack, position);
native bool:IsPackEnded(DataPack:pack);
native DestroyDataPack(&DataPack:pack);
