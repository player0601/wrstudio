/* ==========================================================================
 *  wrdebug.inc -- the level debugger's natives: domains, 3D lines,
 *  projection, engine counters, spawn events.
 * ========================================================================== */
#if defined _wrdebug_included
  #endinput
#endif
#define _wrdebug_included

/* ---------------------------------------------------------------- domains
 * Every trigger-volume system of the level, by kind 0 .. wr_dom_kinds()-1:
 *   dom_vis dom_snd dom_mus dom_msg dom_secret dom_act dom_ai dom_arena
 *   dom_clean dom_kill dom_tpt
 * (the same names the level editor uses).
 */
native wr_dom_kinds();
/** key = "dom_act" ..., label = "Action trigger" ... */
native wr_dom_kind(kind, key[], keylen, label[] = "", labellen = 0);
/** @return the number of domains of that kind in this level */
native wr_dom_count(kind);
/**
 * Name and bounding box of domain i of a kind.
 * @return 0 = no such domain, else WR_DOM_EXISTS | WR_DOM_INSIDE (player in it)
 */
native wr_dom_info(kind, i, name[], len, Float:mins[3], Float:maxs[3]);
/**
 * The volume's floor shape: corner j of its triangles (3 per triangle),
 * x and z (the floor height is mins[1]).
 * @return the number of corners, 0 if j is out of range
 */
native wr_dom_point(kind, i, j, &Float:x, &Float:z);

/* ----------------------------------------------------------- drawing aid */
/** Screen position of a world point. @return 0 if it is behind the camera */
native wr_world_to_screen(const Float:pos[3], &Float:x, &Float:y);
/** A line in the world (drawn over the scene). Only inside wr_hud_draw. */
native wr_draw_line3d(const Float:a[3], const Float:b[3], color);

/* ---------------------------------------------------------------- engine */
/** WR_STAT_ENTITIES, _SOUND_CHANNELS, _MODELS, _CLASSES, _FPS, _FRAME_MS, _DOMAINS */
native Float:wr_engine_stat(which);
/** the level file being played */
native wr_level_name(name[], len);

/* ------------------------------------------------- custom domains, level sheet
 * Level objects whose name holds `sub` (a domain type of your own: "&dom_fov"),
 * the same way the game's domain lists claim "&dom_mus" etc. */
native wr_scene_dom_count(const sub[]);
/** 0 none, 1 found, 3 found and the player is inside its box */
native wr_scene_dom_info(const sub[], i, name[], len, Float:mins[3], Float:maxs[3]);
/** a key of its property sheet: [section] key=value -> value (quotes removed by the game) */
native wr_scene_dom_prop(const sub[], i, const section[], const key[], out[], len);
/** a key of the level's own property sheet (the editor's global scene header: [MUSIC], ...) */
native wr_scene_prop(const section[], const key[], out[], len);
/**
 * Distance fog (the Direct3D driver's own, unused by the game): colour
 * 0xRRGGBB, the distance where it starts, where it is thickest, and how
 * thick it is there (0..1). Stays on until wr_fog(false); a new level
 * clears it. Returns 0 when the video driver has no fog.
 */
native wr_fog(bool:on, color = 0x808080, Float:near = 5.0, Float:far = 40.0, Float:intensity = 1.0);
native wr_fog_supported();
/**
 * Entities appearing and disappearing, newest first (i = 0). Tracking runs
 * while something asks for it (this native, or dbg_live 1).
 * @return 1 spawned, -1 removed, 0 no such event
 */
native wr_dbg_event(i, classname[], len, Float:pos[3], &Float:age);

/** draws the 12 edges of a box */
stock wr_draw_box3d(const Float:mins[3], const Float:maxs[3], color)
{
    new Float:c[8][3];
    for (new i = 0; i < 8; i++)
    {
        c[i][0] = (i & 1) ? maxs[0] : mins[0];
        c[i][1] = (i & 2) ? maxs[1] : mins[1];
        c[i][2] = (i & 4) ? maxs[2] : mins[2];
    }
    for (new i = 0; i < 8; i++)
        for (new b = 1; b < 8; b <<= 1)
            if (!(i & b)) wr_draw_line3d(c[i], c[i | b], color);
}
