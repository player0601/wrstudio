/* ==========================================================================
 *  wrweapon.inc -- the player's weapons. Weapons are WR_WPN_* indices.
 * ========================================================================== */
#if defined _wrweapon_included
  #endinput
#endif
#define _wrweapon_included

native wr_get_weapon();
/** Switches weapon (only owned ones). animated = 1 plays holster/draw. */
native wr_set_weapon(weapon, animated = 1);
native wr_has_weapon(weapon);
native wr_give_weapon(weapon, Float:ammo = 0.0);

/** Total ammo, including what is in the clip. */
native Float:wr_get_weapon_ammo(weapon);
native wr_set_weapon_ammo(weapon, Float:ammo);
/** Rounds in the clip, -1 for weapons without one. */
native wr_get_weapon_clip(weapon);
native wr_set_weapon_clip(weapon, clip);
native wr_get_weapon_clipsize(weapon);
native wr_set_weapon_clipsize(weapon, size);
/** Refills the clip from the reserve at once. */
native wr_reload_weapon(weapon);

/** WPROP_FIRERATE, WPROP_DAMAGE, WPROP_MAXAMMO, WPROP_COOLDOWN */
native Float:wr_get_weapon_prop(weapon, prop);
native wr_set_weapon_prop(weapon, prop, Float:value);

/** Projectile speed for WR_WPN_BAZOOKA (50), WR_WPN_ACIDGUN (128), WR_WPN_CROSSBOW (297.6). */
native wr_set_projectile_speed(weapon, Float:speed);
native Float:wr_get_projectile_speed(weapon);

/** In wr_player_damage / wr_npc_damage: change the damage about to be dealt. */
native wr_set_damage(Float:damage);
native Float:wr_get_damage();
/**
 * In wr_player_damage: what hit you -- the projectile ("sfx_bsk_bullet",
 * "pjl_stone1_cyclop"...), the enemy itself (melee), or wr_player() (your own
 * splash). 0 = unknown. wr_ent_classname / wr_ent_cppclass tell what it is.
 */
native wr_get_damage_source();
/** the same for the last hit, any time; age = seconds since */
native wr_last_damage_source(&Float:age = 0.0);

/* ------------------------------------------------------------- projectiles
 * wr_weapon_shoot(weapon) is called when a weapon's attack really happens
 * (pwp*::ProcessSHOOT, after the game's Shoot succeeded). There,
 * wr_get_shot() gives the start point and direction; return PLUGIN_HANDLED
 * to skip the weapon's own attack (no swing hit, no bullet, no rocket).
 */
native wr_get_shot(Float:origin[3], Float:dir[3]);

/**
 * Spawns a projectile the way the bazooka spawns its rocket.
 * @param classname  entity class: "sfx_bsk_bullet" is the rocket (flies straight,
 *                   explodes on impact). The projectile keeps its own model: the
 *                   classes look up named parts in it ("BULLET", "rot_center"...).
 * @param model      a model to show instead, e.g. "pwp_svl_item" (the shovel pickup):
 *                   the projectile is hidden and this model rides on it; "" = none
 * @param speed      units per second (the rocket uses 50)
 * @param damage     damage on hit (the rocket uses the bazooka's damage)
 * @param spin       how fast the model tumbles, radians per second
 * @param linger     seconds the model stays where the projectile ended
 * @return           the entity, 0 if the game refused (see wrml.log)
 */
native wr_spawn_projectile(const classname[], const model[], const Float:origin[3], const Float:dir[3],
                           Float:speed, Float:damage, bool:by_player = true,
                           Float:spin = 10.0, Float:linger = 1.5);

/* ------------------------------------------------------------------ models
 * Any template ("pwp_svl_item", "item_medkit", "ai_lion"...) as a standalone
 * model: it is drawn but has no behaviour. Templates load on demand. Models
 * disappear with the level; handles from an old level are simply invalid.
 */
native wr_model_create(const template[], const Float:origin[3], const Float:dir[3]);
native wr_model_move(model, const Float:origin[3], const Float:dir[3]);
native wr_model_remove(model);
/** Makes a model follow an entity (facing its motion, tumbling at spin rad/s), staying linger s after it ends. */
native wr_model_attach(model, ent, Float:spin = 0.0, Float:linger = 0.0);
/** Plays one of the template's sequences ("DEATH_HIP", "IDLE"...) on a model: looped, or
 *  once and held on its last frame; speed x the world clock. Returns its index, -1 if none. */
native wr_model_anim(model, const seq[], bool:loop = true, Float:speed = 1.0);
/** Hides or shows an entity's model (the engine's own hide flag). */
native wr_ent_set_hidden(ent, bool:hidden);

/* ------------------------------------------------------------ phase 11 */
/** Hides the weapon in your hands (the engine's own hide flag), any weapon. */
native wr_hide_weapon(bool:hide);
native wr_weapon_hidden();
/** Takes a weapon away: not owned, no ammo. */
native wr_take_weapon(weapon);

/* ------------------------------------------- the weapon model's sequences
 * Play one of the template's sequences on the weapon in your hands -- a
 * converted model's extra ones too (a raised knife ...).
 *   WR_WANIM_OFF   back to the weapon's own animation (IDLE)
 *   WR_WANIM_ONCE  play once and hold the last frame
 *   WR_WANIM_LOOP  loop
 *   WR_WANIM_POSE  hold the pose at `time` (seconds into it)
 * Cleared when you switch weapons. Returns the sequence index, -1 if the
 * model has no such sequence. */
#define WR_WANIM_OFF  0
#define WR_WANIM_ONCE 1
#define WR_WANIM_LOOP 2
#define WR_WANIM_POSE 3
native wr_weapon_anim(const seq[], mode = WR_WANIM_ONCE, Float:time = 0.0);
native bool:wr_weapon_anim_has(const seq[]);
/** seconds into the sequence played (-1: none), and its length */
native Float:wr_weapon_anim_time(&Float:len = 0.0);
