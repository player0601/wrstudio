/* ==========================================================================
 *  wrengine.inc -- the game itself, for plugins: its C++ functions, fields and
 *  globals by name, hooks, calls, memory, and a second model in your hands.
 *
 *  Will Rock 1.2 only: on another build the names are off and wr_hook says so.
 *  With these a plugin can do what a mod dll can, a crash included: a wrong
 *  address or a wrong argument stops the game. In the console:
 *      wr_files [part]      the game's C++ files
 *      wr_find <part>       functions, fields and globals with that in the name
 *      wr_watch <function>  print each call of it (again: stop)
 * ========================================================================== */
#if defined _wrengine_included
  #endinput
#endif
#define _wrengine_included

/* ------------------------------------------------------------------- names */
/** address of a game function, "pwpCOLT::ThrowClip"; 0 = not known. A second
 *  function of the same name is "name#2". */
native wr_func(const name[]);
/** offset of a field, wr_field("plrPLAYER", "floorHeight"); base classes are searched too; -1 = not known */
native wr_field(const class_name[], const field[]);
/** address of a global, wr_global("gsElapsedTime"); 0 = not known */
native wr_global(const name[]);

/* ------------------------------------------------------------------ memory */
native bool:wr_mem_ok(addr, size = 4);
/** size 1, 2 or 4; an address that cannot be read gives 0 */
native wr_mem_get(addr, size = 4);
native Float:wr_mem_get_f(addr);
native wr_mem_set(addr, any:value, size = 4);
native wr_mem_get_str(addr, out[], len);
/** changes code or data for as long as the plugin runs: wr_mem_patch(0x408AB9, "00 00 80 40", "00 00 00 41").
 *  Refused (0) unless the old bytes are there. Returns an id for wr_mem_unpatch. */
native wr_mem_patch(addr, const old_hex[], const new_hex[]);
native wr_mem_unpatch(id);

/** a field of an object (an entity, wr_player(), ...) by name */
stock wr_get(obj, const class_name[], const field[], size = 4)
{
    new o = wr_field(class_name, field);
    return o < 0 ? 0 : wr_mem_get(obj + o, size);
}
stock Float:wr_get_f(obj, const class_name[], const field[])
{
    new o = wr_field(class_name, field);
    return o < 0 ? 0.0 : wr_mem_get_f(obj + o);
}
stock wr_set(obj, const class_name[], const field[], any:value, size = 4)
{
    new o = wr_field(class_name, field);
    return o < 0 ? 0 : wr_mem_set(obj + o, value, size);
}

/* ----------------------------------------------------------------- calling */
#define WR_CDECL    0
#define WR_THISCALL 1   /* Class::Function: the object first */
#define WR_FASTCALL 2   /* the game's plain functions */
/** wr_call(wr_func("pwpCOLT::ThrowClip"), WR_THISCALL, weapon) */
native wr_call(addr, conv, any:...);
/** the same for a function that returns a float */
native Float:wr_call_f(addr, conv, any:...);
/** text as the game wants it, for wr_call (good for the next 31 calls) */
native wr_cstr(const text[]);
/** address of an array of yours, e.g. a Float:v[3] the game reads or fills in */
native wr_ptr(const any:array[]);

/* ----------------------------------------------------------------- hooking */
/**
 * wr_hook("plrPLAYER::ProcessInput", "on_move") calls
 *     public on_move(player)
 * before the game's function, with the object first (Class:: functions) and
 * then its arguments (declare a float one as Float:x).
 *     return PLUGIN_CONTINUE;          the game's function runs
 *     return wr_hook_return(5);        it does not, and its caller gets 5
 * Returns the address, 0 = refused (the console says why). Hooks end with the plugin.
 */
native wr_hook(const function[], const handler[]);
/** a function without a name: start_hex = its first whole instructions, 5 bytes or more */
native wr_hook_at(addr, const handler[], conv, stack_args, const start_hex[], relmask = 0);
native wr_unhook(addr);
/* in a handler */
native wr_hook_arg(i);
native Float:wr_hook_arg_f(i);
/** the game's function gets this argument instead */
native wr_hook_set_arg(i, any:value);
/** runs the game's function now and gives its result, to look at or change what it did: then return wr_hook_return(result) */
native wr_hook_orig();
native Float:wr_hook_orig_f();
native wr_hook_return(any:result = 0);
native wr_hook_return_f(Float:result);

/** a line in the game, where "press E to use" (GAME_TIP_USE) is shown */
native wr_tip(Float:seconds, const fmt[], any:...);

/* ------------------------------------------------------- weapons in hand --- */
/* wr_weapon_state: what the weapon in hand is doing */
#define WR_WSEQ_IDLE       1
#define WR_WSEQ_IDLE_1     2
#define WR_WSEQ_RUN        3
#define WR_WSEQ_TAKE_OFF   4
#define WR_WSEQ_TAKE_OFF_EMPTY 5
#define WR_WSEQ_PUT_ON     6
#define WR_WSEQ_SHOOT      7
#define WR_WSEQ_RELOAD     8
#define WR_WSEQ_FORCE_RELOAD 9
#define WR_WSEQ_PREPARE    10   /* the pistol only: back from a shot */
/** frac: how far it is, 0..1 */
native wr_weapon_state(&Float:frac = 0.0);
/** speed of the weapon's animations and with them its firing and reloading; 0 = the game's own */
native wr_weapon_speed(Float:speed);
/** no swaying while idle */
native wr_weapon_still(weapon, bool:on);

/** A second model held with a weapon (the left pistol): it is drawn, lit, hidden and animated like the weapon,
 *  sequence by sequence. "" takes it away. Gone after a level change: make it again when wr_has_hand_model() is false. */
native wr_hand_model(const model[], weapon = -1);
native bool:wr_has_hand_model();
/** hand 0 = the weapon, 1 = the second model: hold a pose for this frame (call it in wr_postframe).
 *  seq is SHOOT, IDLE, TAKE_OFF ..., frac 0..1 how far into it. The weapon's own firing and reloading go on. */
native wr_hand_pose(hand, const seq[], Float:frac);
/** the hand the next shots leave from (muzzle, flash, shells) */
native wr_hand_fire(hand);
/** the hand the last shot left from */
native wr_hand_fired();
native wr_muzzle(Float:origin[3], Float:dir[3]);

#define WR_HIT_WATER 0
#define WR_HIT_WALL  1
#define WR_HIT_FLESH 2
#define WR_HIT_NONE  3
/** every bullet (each shotgun pellet too) of the pistol, shotgun, machine gun and minigun */
forward wr_bullet(weapon, hit);
/** in wr_bullet: from the muzzle to where it hit */
native wr_get_bullet(Float:from[3], Float:to[3]);

/** wr_model_move turns a model sideways only and keeps it upright; this points it anywhere, up and down too */
native wr_model_aim(model, const Float:origin[3], const Float:dir[3]);
