/* ==========================================================================
 *  cellstack.inc -- last in, first out (AMX Mod X names).
 * ========================================================================== */
#if defined _cellstack_included
  #endinput
#endif
#define _cellstack_included

const Stack:Invalid_Stack = Stack:0;

native Stack:CreateStack(blocksize = 1);
native PushStackCell(Stack:handle, any:value);
native PushStackString(Stack:handle, const value[]);
native PushStackArray(Stack:handle, const any:values[], size = -1);
native bool:PopStackCell(Stack:handle, &any:value, block = 0, bool:asChar = false);
native bool:PopStackString(Stack:handle, buffer[], maxlength, &written = 0);
native bool:PopStackArray(Stack:handle, any:buffer[], size = -1);
native bool:IsStackEmpty(Stack:handle);
native DestroyStack(&Stack:handle);
