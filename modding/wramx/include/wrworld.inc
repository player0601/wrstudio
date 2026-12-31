/* ==========================================================================
 *  wrworld.inc -- Will's body, pickup and weapon events, level scripts,
 *  areas, waves, cutscenes, altars, enemies, players. Will Rock 1.2.
 *
 *      public wr_area_enter(const area[]) client_print(0, print_chat, "%s", area);
 *      public wr_wave_end(const wave[])   wr_script_run("gate_01", "OPEN");
 *
 *  What you set ends with your plugin. Names of doors, areas and so on are
 *  the ones the level editor shows; the plugin level_events prints them.
 * ========================================================================== */
#if defined _wrworld_included
  #endinput
#endif
#define _wrworld_included

/* ---------------------------------------------------------- Will's body ----- */
/** false: the body always faces where you look, without the turning-on-the-spot animation. true: as in the game. */
native wr_body_turning(bool:on);
/** Your own legs when you look down: 1 shown, 0 not, -1 = the game's option. */
native wr_body_legs(on);
/** The camera behind you, in metres. It stays in front of walls; you aim at what is under the crosshair. */
native wr_third_person(bool:on, Float:distance = 3.0, Float:height = 0.4, Float:side = 0.0);
native bool:wr_is_third_person();
/** The model others see of you (mirrors and third person too), an entity. 0 = none. */
native wr_body();
/** The outfits of the multiplayer menu, 0 to 5. */
native wr_set_skin(skin);
native wr_get_skin();

#define WR_POSE_IDLE        0x01
#define WR_POSE_RUN         0x07
#define WR_POSE_RUN_BACK    0x12
#define WR_POSE_DEATH       0x1D
#define WR_POSE_JUMP        0x23
#define WR_POSE_TURN_LEFT   0x34
#define WR_POSE_TURN_RIGHT  0x3A
#define WR_POSE_GET_POWER   0x40   /* the altar */
#define WR_POSE_SWIM        0x46
#define WR_POSE_CROUCH_WALK 0x4C
#define WR_POSE_CROUCH      0x52
#define WR_POSE_DROWN       0x58
#define WR_POSE_HURT        0x6A
/** The body plays this for time seconds (0 = until you change it), whatever you do. -1 = the game decides again. */
native wr_body_pose(pose, Float:time = 0.0);

/* -------------------------------------------------------------- pickups -----
 * PLUGIN_HANDLED: the item is gone and does nothing; PLUGIN_HANDLED_MAIN: it stays there.
 * Things a plugin gives are told too, but not those given inside one of these. */
forward wr_pickup_weapon(weapon, Float:ammo);
forward wr_pickup_ammo(weapon, Float:amount);
forward wr_pickup_key();
/** Gold for the altars. */
forward wr_pickup_money(Float:amount);
/** The treasures of the Treasure Hunt. */
forward wr_pickup_treasure(Float:amount);
/** 0 Titan Damage, 1 Immortality, 2 Titan Motion. */
forward wr_pickup_powerup(which);

/* -------------------------------------------------------------- weapons ----- */
/** Another weapon is in the hands now. */
forward wr_weapon_switch(from, to);
/** A reload begins. */
forward wr_weapon_reload(weapon);
/** The last of its ammo is gone. */
forward wr_weapon_empty(weapon);

/* -------------------------------------------------------- level scripts ----- */
/** Gives a command to a thing of the level, as the level's own scripts do. Returns how many got it.
 *  "gate*" = everything whose name starts with gate.
 *    any thing    LOCK, UNLOCK, ENABLE_IACTION, DISABLE_IACTION
 *    door         OPEN, CLOSE             button      PUSH, POP
 *    lift, mover  START, STOP, TOGGLE     spawn area  SPAWN (number = how many)
 *    enemy        ACTIVATE                area        ACTIVATE, DEACTIVATE
 *  A locked door needs UNLOCK first. */
native wr_script_run(const object[], const command[], number = 0, Float:value = 0.0, const text[] = "", Float:delay = 0.0);
/** How many things have that name. */
native wr_script_find(const object[]);
/** Its locks, 0 = open to use. -1 = no such thing. */
native wr_script_locks(const object[]);
/** The names of all things of the level, one after another: 0 = past the last. */
native wr_script_name(index, name[], len);

#define WR_SCRIPT_ACTIVATE   1
#define WR_SCRIPT_DEACTIVATE 2
#define WR_SCRIPT_START      4
#define WR_SCRIPT_STOP       8
#define WR_SCRIPT_ACTION     0x10
#define WR_SCRIPT_COMPLETE   0x20
#define WR_SCRIPT_LOCK       0x40
#define WR_SCRIPT_UNLOCK     0x80
/** Something happened to a thing of the level: what its ON_ACTIVATE, ON_START... scripts answer to. */
forward wr_script_event(const object[], event);
/** A level script gives a command. PLUGIN_HANDLED: it is not carried out. */
forward wr_script_command(const object[], const command[], number);

/** The player walks into an area of the level, or out of it. Spawn, action, music and sound areas alike. */
forward wr_area_enter(const area[]);
forward wr_area_leave(const area[]);
/** The first enemy of a spawn area comes. total = how many it will send, 0 = without end. */
forward wr_wave_start(const wave[], total);
/** A spawn area, or a wave of several, is over. */
forward wr_wave_end(const wave[]);

/* ------------------------------------------------- cutscenes and altars ----- */
/** PLUGIN_HANDLED: it is skipped at once, as with the skip key. */
forward wr_cutscene_start(const name[]);
forward wr_cutscene_end(const name[]);
/** Plays one of this level's cutscenes, "" = the first. Also one that was seen already. */
native wr_cutscene_play(const name[] = "");
native wr_cutscene_skip();
native bool:wr_cutscene_playing();
native wr_cutscene_name(index, name[], len);
/** A powerup altar is about to sell. PLUGIN_HANDLED: it does not, and the gold is kept. */
forward wr_altar_use(powerup, player);

/* -------------------------------------------------------------- enemies ----- */
/** An enemy has found somebody to fight. */
forward wr_npc_spotted(npc, target);
native wr_npc_wake(npc);
/** Sleeps until wr_npc_wake or the level's own script. */
native wr_npc_sleep(npc);
native bool:wr_npc_awake(npc);
/** Throws an enemy, metres a second. */
native wr_npc_push(npc, const Float:velocity[3]);

#define WR_BOSS_CYCLOP     0x11
#define WR_BOSS_HEPHAESTUS 0x12
#define WR_BOSS_MEDUSA     0x13
#define WR_BOSS_ZEUS       0x14
/** The boss bar shows this enemy's health until it dies. 0 = the game's own bar again. */
native wr_boss_bar(npc, icon = WR_BOSS_CYCLOP);
/** Any number in the boss bar: a timer, a wave's enemies... Ends with wr_boss_bar(0). */
native wr_boss_bar_set(Float:value, Float:max, icon = WR_BOSS_CYCLOP);

/** A vase, crate, wall... of the level falls to pieces. 0 = it is not breakable. */
native wr_break(ent);
native bool:wr_is_breakable(ent);

/* ---------------------------------------------------------- multiplayer -----
 * A client is a player's entity, yours too. The host is told everything, a guest what the host sends it. */
/** Plugins sleep in multiplayer. Call this in plugin_init and yours also runs in a game hosted on this computer
 *  (never on someone else's server): wr_level_start, wr_frame, wr_postframe, tasks, and the events of wrworld.inc
 *  and wrmore.inc. The older events (wr_weapon_fire, wr_player_damage...) stay single player only. */
native wr_allow_multiplayer();
native bool:wr_is_multiplayer();
native wr_clients(clients[], max);
native wr_client_name(client, name[], len);
native wr_client_stats(client, &frags, &deaths = 0, &treasures = 0, &team = 0);
forward wr_client_join(client, const name[]);
/** The client is gone: only the number and the name are still good. */
forward wr_client_leave(client, const name[]);
forward wr_client_spawn(client);
/** killer 0 = nobody: a fall, lava... weapon -1 = none. */
forward wr_client_kill(killer, victim, weapon);
forward wr_client_score(client, frags, deaths, treasures);
