/* ==========================================================================
 *  wrents.inc -- entities with behaviour from your plugin, blasts, glow,
 *  effects, level changes. Will Rock 1.2.
 *
 *      new box = wr_spawn_item("item_medkit1", origin);
 *      wr_ent_render(box, WR_RENDER_BRIGHT, 80, 255, 80);
 *      wr_set_touch(box, "box_touch", 1.5);
 *      wr_set_think(box, "box_think", 0.1);
 *
 *      public box_touch(ent, other) { wr_remove_ent(ent); }
 *
 *  What you set on an entity ends with the entity, your plugin or the level.
 * ========================================================================== */
#if defined _wrents_included
  #endinput
#endif
#define _wrents_included

/* ------------------------------------------------------ every entity ----- */
/** An entity is in the level: told on the frame after it was made, for the level's own too. */
forward wr_ent_spawn(ent, const classname[]);
/** An entity goes (not when the whole level does). Only its handle, class and last place are still good. */
forward wr_ent_removed(ent, const classname[], Float:x, Float:y, Float:z);
/** The player pressed USE on a button, altar, lever... return PLUGIN_HANDLED to stop it. */
forward wr_ent_use(ent);
/** The level ends. next = the level that follows, "" = back to the menu. Entities are all still there. */
forward wr_level_end(const next[]);

/* --------------------------------------------------------- one entity ----- */
/** Calls public handler(ent) every interval seconds of game time (slow motion slows it). "" ends it. */
native wr_set_think(ent, const handler[], Float:interval = 0.1);

#define WR_TOUCH_PLAYER 1
#define WR_TOUCH_NPC    2
#define WR_TOUCH_OTHER  4
/** Calls public handler(ent, other) when something comes within radius; again only after it has left. */
native wr_set_touch(ent, const handler[], Float:radius = 1.5, who = WR_TOUCH_PLAYER);
/** Makes any entity usable: the tip shows in front of it and USE calls public handler(ent, player). */
native wr_set_use(ent, const handler[], const tip[] = "", Float:radius = 4.0);

/** Takes an entity away, cleanly and without a death. An arena waits for the deaths of its enemies:
 *  for those use wr_kill_npc. The player and weapons in hand are refused. */
native wr_remove_ent(ent);

/** Reads a setting of an actor, as the level editor shows it: [section] key = value. A setting the actor does not
 *  have itself comes from its model. Returns 0, and an empty text, when neither has it. */
native wr_ent_prop(ent, const section[], const key[], out[], len);

/* -------------------------------------------------------------- blasts ----- */
/** Fills ents[] with what is within radius, nearest first. Returns how many.
 *  classname may end in * ("ai_mino*"). */
native wr_find_in_sphere(const Float:origin[3], Float:radius, ents[], max, const classname[] = "", bool:npcs_only = false);
/** The game's own blast damage: all of it within a third of the radius, a quarter at its edge, not through walls.
 *  by_player true: the kills are the player's and the player is not hurt. No picture or sound: see wr_effect. */
native wr_radius_damage(const Float:origin[3], Float:damage, Float:radius, bool:by_player = true);

/* ---------------------------------------------------------------- looks ----- */
#define WR_RENDER_NORMAL 0   /* as it was */
#define WR_RENDER_TINT   1   /* the light it stands in, coloured */
#define WR_RENDER_BRIGHT 2   /* its own colour, light or dark around it */
#define WR_RENDER_GLOW   3   /* added to what is behind it, like a ghost of light */
/** alpha 0..255: how solid it is */
native wr_ent_render(ent, mode, r = 255, g = 255, b = 255, alpha = 255);

/* -------------------------------------------------------------- effects ----- */
#define WR_FX_EXPLOSION   "sfx_barrel_expl"
#define WR_FX_FIREBALL    "sfx_cerber_pjl_expl"
#define WR_FX_FIRE_BLAST  "sfx_gefest_expl"
#define WR_FX_FIRE_HIT    "sfx_gefest_hit"
#define WR_FX_MACE_BLAST  "sfx_glad_mace_expl"
#define WR_FX_RAT_BLAST   "sfx_rat_expl"
#define WR_FX_GREEN_BLAST "sfx_medusa_expl"
#define WR_FX_MAGIC       "sfx_medusa_death"
#define WR_FX_SPHINX      "sfx_sphinx_pjl_expl"
#define WR_FX_ARROW_DUST  "sfx_satir_arrow_land"
#define WR_FX_SPEAR_DUST  "sfx_skel_spear_land"
#define WR_FX_DISCUS_DUST "sfx_discus_land"
#define WR_FX_BULLET_HIT  "sfx_mcg_hit"
#define WR_FX_SPLASH      "sfx_water_splash"
#define WR_FX_WATER_BLAST "sfx_water_expl"
#define WR_FX_LIGHTNING   "sfx_zeus_lgtn"
#define WR_FX_FLAME       "sfx_flame"      /* burns until wr_remove_ent */
/** Starts one of the game's effects, standing on a surface with this normal. scale 1.0 = the size the game uses.
 *  Returns its entity, 0 if refused. Only a picture: add wr_radius_damage and emit_sound. */
native wr_effect(const name[], const Float:origin[3], const Float:normal[3] = {0.0, 1.0, 0.0}, Float:scale = 1.0);

/* --------------------------------------------------------------- levels ----- */
/** Goes to another level from the scenes folder ("lev_1_1_outdoora"), weapons and health kept.
 *  results = true: ends this one first with the game's level-complete screen. Single player. */
native wr_change_level(const level[], bool:results = false);
