/* ===========================================================================
 *  wrmore.inc -- everyday helpers for plugins (Will Rock 1.2)
 * ======================================================================== */
#if defined _wrmore_included
    #endinput
#endif
#define _wrmore_included

/* ------------------------------------------------------------------ player */
/** The player just died. */
forward wr_player_death();
/** WR_WATER_*: out of the water, swimming at its surface, or below it. */
forward wr_player_water(depth);
forward wr_player_crouch(bool:down);
/** A secret area was found: how many now, and how many the level has. */
forward wr_secret_found(found, total);

const WR_WATER_NONE    = 0;
const WR_WATER_SURFACE = 1;
const WR_WATER_UNDER   = 2;

native bool:wr_is_crouching();
native wr_water_state();
/** Is a point in water (or lava)? surface = the height of the surface there. */
native bool:wr_in_water(const Float:point[3], &Float:surface = 0.0);
native bool:wr_has_key();
native wr_set_key(bool:on);
/** Reloads as the reload key does, with the animation. 0: full, no ammo left, or a weapon without a clip.
 *  (wr_reload_weapon fills the clip at once.) */
native wr_start_reload();
/** Tilts the view to one side, in degrees; 180 = upside down, 0 = straight again. It ends with your plugin. */
native wr_camera_roll(Float:degrees);

/* ------------------------------------------------------------------- level */
/** The numbers of the level's end screen, as they are now. */
native wr_level_stats(&kills = 0, &enemies = 0, &secrets = 0, &secrets_total = 0, &money = 0, &money_total = 0);
/** Seconds played in this level. */
native Float:wr_level_time();
/** The game's own quick save (or autosave), and loading the newest save. They happen at the next frame. */
native wr_save_game(bool:autosave = false);
native wr_load_last();
/** Starts the level again from its beginning. */
stock wr_restart_level()
{
    new l[64];
    wr_level_name(l, charsmax(l));
    return wr_change_level(l);
}

/* ---------------------------------------------------- your own data on things
 * Values kept on an entity by name; they are gone when the entity is.
 *     wr_ent_set_data(npc, "hits", wr_ent_get_data(npc, "hits") + 1);
 *     new Float:t = Float:wr_ent_get_data(npc, "burn", 0.0);                */
native wr_ent_set_data(ent, const key[], {_,Float,bool}:value);
native wr_ent_get_data(ent, const key[], {_,Float,bool}:none = 0);
native wr_ent_set_data_str(ent, const key[], const value[]);
native wr_ent_get_data_str(ent, const key[], out[], len);
native bool:wr_ent_has_data(ent, const key[]);

/** The nearest living enemy within a distance, 0 = none. */
stock wr_nearest_npc(const Float:origin[3], Float:distance = 1000.0)
{
    new e = 0, best = 0, Float:o[3], Float:d;
    while ((e = find_ent_by_class(e, "*")))
    {
        if (!wr_is_npc(e) || !wr_npc_alive(e)) continue;
        wr_get_ent_origin(e, o);
        d = vec_distance(origin, o);
        if (d < distance) { distance = d; best = e; }
    }
    return best;
}

/* ------------------------------------------------------------------- tools */
/** Reads a folder below bin\wramx:
 *     new d = open_dir("data"), name[64], bool:folder;
 *     while (next_file(d, name, charsmax(name), folder)) { ... }
 *     close_dir(d);                                                          */
native open_dir(const folder[]);
native next_file(dir, name[], len, &bool:folder = false);
native close_dir(dir);
/** Keeps a cvar between two values, whoever sets it. */
native set_pcvar_bounds(cvar, bool:has_min, Float:min_value = 0.0, bool:has_max = false, Float:max_value = 0.0);
native SortIntegers(array[], size, bool:descending = false);
native SortFloats(Float:array[], size, bool:descending = false);

/** Angles in degrees: yaw 0 = +z, pitch up = positive. */
stock Float:vec_to_yaw(const Float:v[3])
    return floatatan2(v[0], v[2], degrees);
stock Float:vec_to_pitch(const Float:v[3])
    return floatatan2(v[1], floatsqroot(v[0] * v[0] + v[2] * v[2]), degrees);
stock vec_from_angles(Float:yaw, Float:pitch, Float:out[3])
{
    new Float:c = floatcos(pitch, degrees);
    out[0] = floatsin(yaw, degrees) * c;
    out[1] = floatsin(pitch, degrees);
    out[2] = floatcos(yaw, degrees) * c;
}
