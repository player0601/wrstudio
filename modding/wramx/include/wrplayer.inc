/* ==========================================================================
 *  wrplayer.inc -- the player, keys and time.
 * ========================================================================== */
#if defined _wrplayer_included
  #endinput
#endif
#define _wrplayer_included

/** The player entity (0 when there is none, e.g. in the menus). */
native wr_player();

native Float:wr_get_health();
native wr_set_health(Float:health);
native Float:wr_get_armor();
native wr_set_armor(Float:armor);
native Float:wr_get_money();
native wr_set_money(Float:money);

/** Physics velocity (units/s): gravity, knockback, jumps and impulses. */
native wr_get_velocity(Float:velocity[3]);
native wr_set_velocity(const Float:velocity[3]);
native wr_add_velocity(const Float:velocity[3]);
native wr_get_origin(Float:origin[3]);
native wr_set_origin(const Float:origin[3]);
/** Where the player looks (unit vector). */
native wr_get_aim_vector(Float:dir[3]);

native wr_get_player_flags();
native wr_is_alive();
native wr_is_on_ground();
native wr_is_jumping();
native wr_set_godmode(bool:on);
native wr_get_godmode();

/** Launches the player upwards from anywhere; 10.0 is the game's jump. */
native wr_force_jump(Float:speed = 10.0);

/** Turns the view by degrees: pitch (kept between looking down and up) and yaw. */
native wr_view_punch(Float:pitch, Float:yaw = 0.0);
/** Shoves the camera by an offset (camera space) for duration seconds, like the shotgun kick. */
native wr_camera_kick(Float:x, Float:y, Float:z, Float:duration);

/** @return WR_POWERUP_NONE / OWNED / ACTIVE, and the seconds left */
native wr_get_powerup(index, &Float:time);
native wr_set_powerup(index, pstate, Float:time);

/* ------------------------------------------------------------------- keys
 * Key names: A-Z, 0-9, F1-F12, SPACE, LSHIFT, LCTRL, LALT, TAB, ENTER,
 * UP/DOWN/LEFT/RIGHT, NUMPAD0-9, MOUSE1-MOUSE5, MWHEELUP, MWHEELDOWN (a
 * press per notch) ...  Actions are the
 * player's bindings (WR_ACT_*).
 */
native wr_key_id(const name[]);
/** true: the mouse wheel no longer switches weapons (MWHEELUP / MWHEELDOWN still work as keys) */
native wr_block_wheel(bool:on);
native wr_key_down(key);
/** True on the frame the key went down. */
native wr_key_pressed(key);
native wr_key_released(key);
native wr_action_down(action);
/**
 * Holds a game action (WR_ACT_*) down as if its key were held -- e.g.
 * wr_force_action(WR_ACT_CROUCH, 1) keeps the player crouched until
 * wr_force_action(WR_ACT_CROUCH, 0). -1 queries. Level start lets go.
 */
native wr_force_action(action, on);
native wr_action_pressed(action);
/** In a level, alive, no menu/console/cutscene. */
native wr_gameplay_active();

/* ------------------------------------------------------------------- time */
/**
 * Slows the world: world = 0.3 runs everything at 30 %. player is the
 * player's own speed as a fraction of real time while the world is slow
 * (0.0 = slowed like everything else). wr_set_timescale(1.0) ends it.
 * Requests from all plugins and mods are combined.
 */
native wr_set_timescale(Float:world, Float:player = 0.0);
native Float:wr_get_timescale();
/**
 * Holds every projectile, chunk and piece of debris where it is (no move, no
 * hit) until released -- also while the world runs. A stopped world
 * (wr_set_timescale(0.0, ...)) holds them by itself.
 */
native wr_freeze_projectiles(bool:on);
/** The world is stopped (by any plugin or mod). */
native bool:wr_world_stopped();

/* ---------------------------------------------------------------- physics
 * The player's movement literals, changed in the game's code: they apply
 * to the player only and stay until changed back (reset them in plugin_end).
 */
/** WR_PHYS_GRAVITY, WR_PHYS_RUN_SPEED, WR_PHYS_JUMP_SPEED ... */
native wr_set_physics(prop, Float:value);
native Float:wr_get_physics(prop);
/** Back to the game's values. */
native wr_reset_physics();

/** Where the camera is (the player's eyes in first person). */
native wr_get_camera_origin(Float:origin[3]);
/** Puts the camera at origin looking at target, every frame until wr_camera_release()
 *  (after the game's own camera: works while dead too). Released at level start. */
native wr_camera_set(const Float:origin[3], const Float:target[3]);
native wr_camera_release();
/** The game's own (unfinished) demo recorder, the .sdf of [Multiplayer] DemoFile:
 *  a bare name records to mods/demos/<name>.sdf, a path is used as given. */
native wr_demo_record(const name[]);
native wr_demo_stop();
native bool:wr_demo_recording();

/* ------------------------------------------------------------ phase 11 */
/** Brings the player back from death (health, default 100). @return 0 if alive */
native wr_revive(Float:health = 100.0);

/**
 * Records the world (enemies, projectiles, and the player) for the last
 * `seconds` (max 30, 0 = off), so it can be rewound.
 */
native wr_time_record(seconds);
/**
 * Rewinds: the world stops and plays backwards at `speed` x real time.
 * The player goes back too only with the cvar rewind_player 1; enemies that
 * died come back only with rewind_revive 1. Stop it with on = false; the
 * history after that point is dropped.
 */
native wr_time_rewind(bool:on, Float:speed = 1.0);
/** seconds that can be rewound */
native Float:wr_time_recorded();
native wr_time_rewinding();

/**
 * The player's field of view: what a 4:3 screen shows at the game's 75.
 * Zooming (crossbow, minigun scope) keeps its ratio. Saved as fov= in wrml.ini.
 */
native wr_set_base_fov(Float:degrees);
native Float:wr_get_base_fov();
/** Widescreen: the real aspect ratio instead of a stretched 4:3, and Hor+ FOV. */
native wr_widescreen(bool:on);
native wr_is_widescreen();
