/* ==========================================================================
 *  wramx.inc -- WRAMX: Pawn scripting for Will Rock
 *
 *  #include <wramx> gives you everything. Plugins are Pawn 4 scripts:
 *  compile a .sma with WR Studio (F7) or wrxcc, put the .wrx in
 *  wramx/plugins and list it in wramx/configs/plugins.ini. Saving a new
 *  .wrx while the game runs reloads it.
 *
 *  Differences from AMX Mod X worth knowing:
 *    - constant lists are  const { A, B, C };  (Pawn 4 has no "enum")
 *    - the escape character is \  ("\n" is a new line)
 *    - there is one player; functions that take "id" accept any value
 * ========================================================================== */
#if defined _wramx_included
  #endinput
#endif
#define _wramx_included

#include <core>
#include <float>
#include <wramx_const>
#include <wrstring>
#include <wrmenu>
#include <wrhud>
#include <wrplayer>
#include <wrweapon>
#include <wrnpc>
#include <wrfile>
#include <wrvector>
#include <wrdebug>
#include <cellarray>
#include <celltrie>
#include <cellstack>
#include <datapack>
#include <wrplugins>
#include <wrengine>
#include <wrents>
#include <wrworld>
#include <wrmore>

/* ---------------------------------------------------------------- forwards
 * Define any of these as public; the runtime calls them. Return values
 * matter where noted.
 */

/** Called once when the plugin loads. Register cvars, commands, menus here. */
forward plugin_init();

/** Called after every plugin's plugin_init and after wramx.cfg ran: read cvars here. */
forward plugin_cfg();

/** Called when the plugin is unloaded or reloaded. */
forward plugin_end();

/** Every gameplay frame, before the player moves. dt = real seconds. */
forward wr_frame(Float:dt);

/** Every gameplay frame, after the player moved and fired. */
forward wr_postframe(Float:dt);

/** A level has started (plrPLAYER::ProcessINIT_LEVEL). */
forward wr_level_start();

/** New game / the player's inventory was reset to the defaults. */
forward wr_player_reset();

/** The player jumped (the game's own jump). */
forward wr_player_jump();

/** The player landed after a jump. */
forward wr_player_land();

/**
 * A shot went off (once per shot).
 * @param weapon   WR_WPN_* index
 * @return         PLUGIN_HANDLED to skip the game's camera kick
 */
forward wr_weapon_fire(weapon);

/**
 * The player is about to take damage. Change it with wr_set_damage().
 * @return PLUGIN_HANDLED to ignore the hit
 */
forward wr_player_damage(Float:damage, type);

/**
 * An enemy is about to take damage. Change it with wr_set_damage().
 * @param attacker  entity that caused it (the player: wr_player()), 0 if unknown
 * @return          PLUGIN_HANDLED to ignore the hit
 */
forward wr_npc_damage(npc, Float:damage, attacker, type);

/** An enemy died. by_player is true when the player killed it. */
forward wr_npc_death(npc, bool:by_player);

/**
 * The player walks over health. amount < 11 is a small vial, >= 150 mega health.
 * @return PLUGIN_HANDLED: item used up with no effect;
 *         PLUGIN_HANDLED_MAIN: item stays on the floor
 */
forward wr_pickup_health(Float:amount);

/** Same as wr_pickup_health, for armor. */
forward wr_pickup_armor(Float:amount);

/**
 * A sound is about to play.
 * @return PLUGIN_HANDLED to silence it
 */
forward wr_sound(const name[]);

/** Draw here: wr_draw_text, wr_draw_image. Called every rendered frame. */
forward wr_hud_draw();

/**
 * The game has just updated its HUD (wrUIHUD_WINDOW::ProcessUpdate) and is
 * about to draw it: change HUD elements here (wr_hud_show, wr_hud_text...).
 */
forward wr_hud_update();

/** A powerup key was pressed. @return PLUGIN_HANDLED to replace the game's handling. */
forward wr_powerup_key(index);

/** The game is being saved: store state with wr_data_set_*. */
forward wr_save();

/** A save was loaded: read state with wr_data_get_*. */
forward wr_load();

/**
 * A weapon's attack is really happening (pwp*::ProcessSHOOT, after Shoot
 * succeeded). Read the start point and direction with wr_get_shot().
 * @return PLUGIN_HANDLED to skip the weapon's own attack
 */
forward wr_weapon_shoot(weapon);

/**
 * The game is switching music (a level music area, the menu...).
 * @param name  the music file it asked for
 * @return      PLUGIN_HANDLED to keep the current music instead
 */
forward wr_music(const name[]);

/* ------------------------------------------------------------------ plugin */

/** Name, version and author, shown by wr_plugins. Call in plugin_init. */
native register_plugin(const plugin_name[], const version[], const author[]);

/** Prints to the console (open it with the ` key). */
native server_print(const message[], any:...);

/** Prints to the console. id is ignored (single player). */
native console_print(id, const message[], any:...);

/** Prints a line: print_center/print_chat show it on screen, print_console in the console. */
native client_print(id, type, const message[], any:...);

/** Writes to wrml.log with the plugin's name. */
native log_amx(const message[], any:...);

native get_plugin_name(name[], len);
native get_plugins_num();
native is_plugin_loaded(const name[]);

/* -------------------------------------------------------------------- cvars */

/**
 * Registers a console variable. Its value is kept in wramx/configs/wramx.cfg
 * (the file is extended with new cvars automatically, and re-read when saved).
 * @return a pointer for get_pcvar_* / set_pcvar_*
 */
native register_cvar(const name[], const string[], flags = FCVAR_NONE, Float:fvalue = 0.0, const description[] = "");
native cvar_exists(const cvar[]);
native get_cvar_pointer(const cvar[]);
native get_pcvar_num(pcvar);
native Float:get_pcvar_float(pcvar);
native get_pcvar_string(pcvar, string[], maxlen);
native set_pcvar_num(pcvar, num);
native set_pcvar_float(pcvar, Float:num);
native set_pcvar_string(pcvar, const string[]);
native get_cvar_num(const cvar[]);
native Float:get_cvar_float(const cvar[]);
native get_cvar_string(const cvar[], output[], len);
native set_cvar_num(const cvar[], value);
native set_cvar_float(const cvar[], Float:value);
native set_cvar_string(const cvar[], const value[]);

/* ----------------------------------------------------------------- commands */

/**
 * Registers a console command. function is called as  public function(id)
 * and reads its arguments with read_argv / read_args.
 */
native register_concmd(const cmd[], const function[], flags = -1, const info[] = "");

/** Same as register_concmd (AMX Mod X name). */
native register_clcmd(const cmd[], const function[], flags = -1, const info[] = "");

native read_argc();
native read_argv(id, output[], len);
native read_argv_int(id);
native Float:read_argv_float(id);
native read_args(output[], len);

/** Runs a console command at the end of the frame, e.g. server_cmd("wr_reload"). */
native server_cmd(const command[], any:...);

/** Runs queued server_cmd commands now. */
native server_exec();

/** Binds a key to a console command (saved in mods/wrml_binds.cfg). */
native wr_bind(const key[], const command[]);

/** Binds a key only if the player hasn't bound it to something already. */
native wr_bind_default(const key[], const command[]);

/* -------------------------------------------------------------------- tasks */

/**
 * Calls a public function after time seconds. flags: "a" = repeat `repeat`
 * times, "b" = repeat forever. With len > 0 the function is called as
 * function(const param[], id), otherwise function(id).
 * Tasks count real gameplay time (paused in menus, not slowed by slow motion).
 */
native set_task(Float:time, const function[], id = 0, const any:parameter[] = "", len = 0, const flags[] = "", repeat = 0);
native remove_task(id = 0);
native task_exists(id = 0);
native change_task(id = 0, Float:newtime = 1.0);

/* --------------------------------------------------------------- save data
 * Kept per plugin inside each save game and restored on load (wr_load).
 */
native wr_data_set_num(const key[], value);
native wr_data_set_float(const key[], Float:value);
native wr_data_set_str(const key[], const value[]);
native wr_data_get_num(const key[], def = 0);
native Float:wr_data_get_float(const key[], Float:def = 0.0);
native wr_data_get_str(const key[], output[], len);

/* ----------------------------------------------------------- time & random */

/** Seconds since the level started (game time). */
native Float:get_gametime();

/**
 * Seconds this frame. which: 0 = the player's clock (use this for velocities
 * and anything the player's physics integrates), 1 = the world's (slowed by
 * slow motion), 2 = the wall clock (what wr_frame's dt is).
 */
native Float:wr_frametime(which = 0);

/** Seconds since the game started (wall clock). */
native Float:wr_realtime();

/** Unix time. */
native get_systime();

native random_num(a, b);
native Float:random_float(Float:a, Float:b);
