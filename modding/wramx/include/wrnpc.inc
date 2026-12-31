/* ==========================================================================
 *  wrnpc.inc -- entities and enemies.
 *
 *  Entities are handles (0 = none). Class names are the level-file names:
 *  "ai_mino", "ai_cyclop", "ai_glad_knife", ... ; a trailing * matches a
 *  prefix ("ai_mino*" also finds "ai_mino_atrium").
 *
 *      new ent = 0;
 *      while ((ent = find_ent_by_class(ent, "ai_mino*")))
 *          if (wr_npc_alive(ent)) wr_kill_npc(ent);
 * ========================================================================== */
#if defined _wrnpc_included
  #endinput
#endif
#define _wrnpc_included

native is_valid_ent(ent);
/** Next entity after start (0 = from the beginning) whose class matches. */
native find_ent_by_class(start, const classname[]);
native wr_ent_classname(ent, classname[], len);
/** WR_TAG_NPC, WR_TAG_PLAYER, WR_TAG_ITEM, ... */
native wr_ent_tag(ent);
native wr_is_npc(ent);
native Float:wr_get_ent_health(ent);
native wr_set_ent_health(ent, Float:health);
native Float:wr_get_ent_maxhealth(ent);
native wr_get_ent_origin(ent, Float:origin[3]);
native wr_set_ent_origin(ent, const Float:origin[3]);

native wr_npc_alive(npc);
/** Living enemies of a class ("" = all). */
native wr_npc_count(const classname[] = "");
/** Kills through the game's damage path (death animation, drops, kill stats), credited to the player. gib = explode. */
native wr_kill_npc(npc, bool:gib = false);
native wr_damage_ent(ent, Float:damage, type = WR_DMG_GENERAL, bool:by_player = true);

/** Frozen enemies skip all AI and animation (like the Medusa gun). */
native wr_npc_freeze(npc, bool:frozen);
native wr_npc_frozen(npc);
/** Animation/move speed multiplier, 1.0 = normal. */
native wr_npc_set_speed(npc, Float:rate);
native Float:wr_npc_get_speed(npc);
/** Sets who the enemy fights: the player (wr_player()), another enemy, or 0. */
native wr_npc_set_target(npc, target);
native wr_npc_get_target(npc);
/** A passive enemy has no target and doesn't pick one (it still wanders toward the player). */
native wr_npc_set_passive(npc, bool:passive);
native wr_npc_is_passive(npc);

/**
 * Spawns an entity the way a level places one (EXPERIMENTAL: level-file
 * properties such as waypoints do not exist for it; classes use defaults).
 * @param classname  level class name: "ai_mino", "ai_cyclop", "item_medkit" ...
 * @param template   model template, "" = the class's own
 * @return           the entity, 0 if the game refused (see wrml.log)
 */
native wr_spawn_ent(const classname[], const template[], const Float:origin[3], const Float:dir[3]);
/** Facing direction (unit vector). */
native wr_get_ent_dir(ent, Float:dir[3]);
/** Turns an entity to face dir (about the vertical axis). */
native wr_set_ent_dir(ent, const Float:dir[3]);

/* ------------------------------------------------------------ new classes
 * A new entity class is a copy of an existing one under a new name: same
 * behaviour (the same C++ class), its own name and, optionally, its own model
 * template. Register in plugin_init: the class is added when the game has
 * registered its own (before any level loads), so levels made in an editor
 * and wr_spawn_ent can both use it. Plugins tell their instances apart by
 * class name (find_ent_by_class) and give them extra behaviour.
 */
/** @param template  model template, "" = the base class's; it must have the base's animation names */
native wr_register_class(const classname[], const base_class[], const template[] = "");
native wr_class_exists(const classname[]);

/* -------------------------------------------------------------- animation
 * Sequences of an entity's model, by index or name ("IDLE", "TROT", "JUMP"
 * for the rat -- the part after _SEQ_ in the model's sequence names).
 */
native wr_anim_count(ent);
native wr_anim_name(ent, seq, name[], len);
/** @return the index, -1 if the model has no such sequence */
native wr_anim_find(ent, const name[]);
/** @return the current sequence (-1 none); time = seconds into it */
native wr_anim_get(ent, &Float:time = 0.0);
/**
 * Switches to a sequence. hold = true keeps it: whenever the entity's own
 * logic switches away, it is put back (until wr_anim_release).
 */
native wr_anim_set(ent, seq, Float:time = 0.0, bool:hold = false);
native wr_anim_release(ent);

/* -------------------------------------------------------- entity sounds
 * A sound that follows an entity (its own sound channel, removed with it).
 *   WR_SND_ONCE  start it (again) now
 *   WR_SND_KEEP  keep it going: call it every frame while a state lasts and
 *                it plays on without restarting -- and starts over when it
 *                ends -- exactly how the minotaur's roar runs through its
 *                APPEAR animation (mino_appear)
 *   WR_SND_LOOP  loop until wr_ent_sound_stop
 * The sound is a game sound name or mods/sounds/<name>.wav.
 */
native wr_ent_sound(ent, const sound[], mode = WR_SND_ONCE, Float:volume = 0.0);
native wr_ent_sound_stop(ent);
native wr_ent_sound_playing(ent);

/* ------------------------------------------------------------ phase 11 */
/**
 * Spawns an entity from a template, its class taken from the template's own
 * [ANIM_PROP] nameClass -- items ("item_medkit1", "item_armor1",
 * "pwp_stg_ammo"), "vase", "barrel"... the way the level places them.
 */
native wr_spawn_item(const template[], const Float:origin[3], const Float:dir[3] = {0.0, 0.0, 1.0});
/** the pitch of an entity's own sound channel (wr_ent_sound), 1.0 = normal */
native wr_ent_sound_pitch(ent, Float:pitch);

/* ------------------------------------------------------------- ray casts
 * The game's own ray (scnSCENE::ShootRay, as the guns use it): the level's
 * geometry and every model with collision -- enemies, doors, props.
 */
/**
 * @param start, end  the segment
 * @param hit         where it stopped (end if nothing was in the way)
 * @param ent         the entity hit, 0 = the level itself / nothing
 * @param skip        an entity the ray passes through: -1 = the player, 0 = none
 * @return            1 if something was hit before end
 */
native wr_trace_line(const Float:start[3], const Float:end[3], Float:hit[3], &ent = 0, skip = -1);
/** wr_trace_line, and the normal of the face it hit (straight up when nothing was hit) */
native wr_trace_normal(const Float:start[3], const Float:end[3], Float:hit[3], Float:normal[3], &ent = 0, skip = -1);
/** The entity under the crosshair this frame (the game's own aim ray), 0 if none. */
native wr_aim_target();
/** The world point under the crosshair. */
native wr_aim_point(Float:point[3]);

/** true if nothing blocks the line from a point to an entity (aimed 1 unit above its origin) */
stock wr_can_see(const Float:eye[3], target)
{
    return wr_can_see_ex(eye, target, 1.0);
}
stock wr_can_see_ex(const Float:eye[3], target, Float:up)
{
    new Float:dest[3], Float:stop[3], what = 0;
    wr_get_ent_origin(target, dest);
    dest[1] += up;
    if (!wr_trace_line(eye, dest, stop, what)) return 1;
    return what == target;
}
