/* ==========================================================================
 *  wrplugins.inc -- plugins working together (AMX Mod X names):
 *    forwards  -- call a public in every plugin (or one) with arguments
 *    natives   -- a plugin gives natives other plugins call (an API)
 *    callfunc  -- call any public by name
 *    plugins   -- who is loaded
 *    cvar hooks, translations
 * ========================================================================== */
#if defined _wrplugins_included
  #endinput
#endif
#define _wrplugins_included

/* ------------------------------------------------------------- forwards
 * new fwd = CreateMultiForward("gm_round_start", ET_IGNORE, FP_CELL);
 * ExecuteForward(fwd, ret, round);   // every plugin's public gm_round_start(round)
 */
/* stop types: what ExecuteForward's ret becomes */
const ET_IGNORE   = 0;   /* return values are ignored */
const ET_STOP     = 1;   /* stops at the first PLUGIN_HANDLED */
const ET_STOP2    = 2;   /* the same, ret is the highest value */
const ET_CONTINUE = 3;   /* all run, ret is the highest value */
/* parameter types */
const FP_CELL      = 0;
const FP_FLOAT     = 1;
const FP_STRING    = 2;
const FP_STRINGEX  = 3;
const FP_ARRAY     = 4;  /* pass PrepareArray(array, size, copyback) */
const FP_VAL_BYREF = 5;  /* a number the callee can change */
const FP_DONE      = -1;

/** A forward to every plugin's public `name`. @return handle */
native CreateMultiForward(const name[], stop_type, ...);
/** A forward to one plugin's public. @return handle, -1 if it has no such public */
native CreateOneForward(plugin_id, const name[], ...);
/** An array argument for ExecuteForward. */
native PrepareArray(const any:array[], size, copyback = 0);
/** @return 1 when it ran, 0 on a wrong argument */
native ExecuteForward(forward_handle, &ret = 0, any:...);
native DestroyForward(forward_handle);

/* -------------------------------------------------------------- natives
 * In the API plugin:
 *   public plugin_natives() {
 *       register_library("gamemodes");
 *       register_native("gm_start", "native_gm_start");
 *   }
 *   public native_gm_start(plugin_id, argc) {
 *       new name[32];
 *       get_string(1, name, charsmax(name));
 *       return start_mode(name);
 *   }
 * Other plugins declare it (native gm_start(const name[]);) and call it.
 * plugin_natives runs in every plugin before any plugin_init, so the order
 * in plugins.ini does not matter.
 */
forward plugin_natives();
native register_native(const name[], const handler[], style = 0);
native register_library(const library[]);
/**
 * Optional natives: in plugin_natives, set a filter; a native that no plugin
 * gives then doesn't stop your plugin from loading when the filter returns
 * PLUGIN_HANDLED for it:
 *   public plugin_natives() set_native_filter("native_filter");
 *   public native_filter(const name[], index, trap) return PLUGIN_HANDLED;
 * Check LibraryExists("...") before calling one: a missing native that is
 * called raises an error.
 */
native set_native_filter(const handler[]);
native LibraryExists(const library[], type = 0);
/** Inside a native's handler: the caller's arguments (1 = first). */
native get_param(param);
native Float:get_param_f(param);
native get_param_byref(param);
native Float:get_float_byref(param);
native set_param_byref(param, value);
native set_float_byref(param, Float:value);
native get_string(param, dest[], maxlen);
native set_string(param, const dest[], maxlen);
native get_array(param, dest[], size);
native get_array_f(param, Float:dest[], size);
native set_array(param, const source[], size);
native set_array_f(param, const Float:source[], size);
native param_convert(num);
/** format with the native's own arguments: vdformat(buf, len, 1, 2) for (const fmt[], any:...) */
native vdformat(buffer[], len, fmt_arg, vararg_start);

/* ------------------------------------------------------------- callfunc */
/** @return 1, -1 plugin not found, -2 function not found */
native callfunc_begin(const func[], const plugin[] = "");
native callfunc_begin_i(func, plugin = -1);
/** A public's id in a plugin (-1 = this one), -1 if missing. */
native get_func_id(const funcName[], pluginId = -1);
native callfunc_push_int(value);
native callfunc_push_float(Float:value);
native callfunc_push_intrf(&value);
native callfunc_push_floatrf(&Float:value);
native callfunc_push_str(const VALUE[], bool:copyback = true);
native callfunc_push_array(const VALUE[], array_size, bool:copyback = true);
/** Runs it. @return what the public returned */
native callfunc_end();

/* -------------------------------------------------------------- plugins */
/** index -1 = this plugin. @return its index, -1 if there is none */
native get_plugin(index, filename[] = "", len1 = 0, name[] = "", len2 = 0, version[] = "", len3 = 0,
                  author[] = "", len4 = 0, status[] = "", len5 = 0);
native find_plugin_byfile(const filename[], ignoreCase = 1);

/* ----------------------------------------------------------- cvar hooks */
const cvarhook:Invalid_CvarHook = cvarhook:0;
/** callback(pcvar, const old_value[], const new_value[]), when the value changes (checked every frame). */
native cvarhook:hook_cvar_change(pcvar, const callback[]);
native disable_cvar_hook(cvarhook:handle);
native enable_cvar_hook(cvarhook:handle);
/** The variable always holds the cvar's value. */
native bind_pcvar_num(pcvar, &any:value);
native bind_pcvar_float(pcvar, &Float:value);
native bind_pcvar_string(pcvar, any:value[], maxlen);

/* --------------------------------------------------------- translations
 * register_dictionary("mymod.txt") reads wramx/data/lang/mymod.txt:
 *     [en]
 *     HELLO = Hello %s, you have %d gold^n(^n is a new line)
 *     [de]
 *     HELLO = Hallo %s, du hast %d Gold
 * then format(msg, charsmax(msg), "%L", LANG_SERVER, "HELLO", name, gold).
 * The language is the cvar amx_language (falls back to en).
 */
const LANG_SERVER = 0;
const LANG_PLAYER = -1;
native register_dictionary(const filename[]);
native lang_exists(const name[]);
native bool:LookupLangKey(Output[], OutputSize, const Key[], id = 0);
