/* ==========================================================================
 *  wrhud.inc -- drawing, HUD messages, crosshair, field of view, screen
 *  tint and sound.
 *
 *  Drawing only works inside  public wr_hud_draw() . Coordinates are screen
 *  pixels (wr_screen_size). Colours are 0xAARRGGBB. Textures are the game's
 *  own names ("key_4x4", "helf_4x4", "cursor_00_01"...) or files you add
 *  through mods/override.
 * ========================================================================== */
#if defined _wrhud_included
  #endinput
#endif
#define _wrhud_included

native wr_draw_text(Float:x, Float:y, color, const text[], any:...);
/** scale 1.0 = the game's HUD text size (font_h at ui.tpl's scaleText 2.8). wr_draw_text uses WR_FONT_HUGE (font_h). */
native wr_draw_text_ex(Float:x, Float:y, color, align, Float:scale, font, const text[], any:...);
native wr_draw_image(const texture[], Float:x, Float:y, Float:w, Float:h, color = 0xFFFFFFFF);
/** a part of a picture: u0,v0 - u1,v1 (0..1 across, 0..1 down) drawn on x,y,w,h -- for gauges that fill smoothly */
native wr_draw_image_uv(const texture[], Float:x, Float:y, Float:w, Float:h, Float:u0, Float:v0, Float:u1, Float:v1, color = 0xFFFFFFFF);
native wr_text_width(const text[], Float:scale = 1.0, font = WR_FONT_HUGE);
/** a line's height in pixels at that scale (to keep text on a baseline when its size changes) */
native wr_text_height(Float:scale = 1.0, font = WR_FONT_HUGE);
native wr_screen_size(&width, &height);
/** Loads a texture ahead of time; true if it exists. */
native wr_precache_texture(const texture[]);
/** Tints the whole screen for one frame: call every frame to keep it. */
native wr_screen_tint(color);

/* AMX Mod X style HUD messages: x/y are 0..1 of the screen, -1.0 = centred */
native set_hudmessage(red = 200, green = 100, blue = 0, Float:x = -1.0, Float:y = 0.35, effects = 0, Float:fxtime = 6.0, Float:holdtime = 12.0, Float:fadeintime = 0.1, Float:fadeouttime = 0.2, channel = -1);
native show_hudmessage(id, const message[], any:...);

/* ------------------------------------------------------------- crosshair */
/** 1 = always show, 0 = hide, -1 = let the game decide (default). */
native wr_crosshair_show(mode);
/** 0 = the game's colours (green/yellow/red by target health). */
native wr_crosshair_color(color);
/** 0.0 = the game's scale (bigger when aiming close). */
native wr_crosshair_scale(Float:scale);
/** Replaces the crosshair texture; "" = the game's. */
native wr_crosshair_image(const texture[]);
/** Where the crosshair is on screen (pixels). */
native wr_crosshair_pos(&Float:x, &Float:y);

/* ---------------------------------------------------------- field of view */
/** Horizontal field of view in degrees (the game uses 75; the crossbow zooms down to 10.5). */
native wr_set_fov(Float:fov);
native wr_reset_fov();
native Float:wr_get_fov();
/** True while the player looks through a scope (the crossbow's zoom, or a plugin's that uses it). */
native bool:wr_is_zoomed();
/** Shows or hides the crossbow's scope overlay. */
native wr_scope_overlay(bool:show);

/* ------------------------------------------------------------------ sound
 * Sound names are the game's (e.g. "wpn_colt_shoot", "player_jump_start").
 * New sounds: put <name>.wav in mods/sounds/ and play it by name.
 */
/** Plays a sound on the player (not positional). volume in dB, 0 = full, negative = quieter. */
native wr_play_sound(const name[], Float:volume = 0.0);
native wr_play_sound_at(const name[], const Float:origin[3], Float:volume = 0.0);
/** Makes the game load another sound whenever it asks for `from` (call in plugin_init). */
native wr_remap_sound(const from[], const to[]);

/* ------------------------------------------------------------------ music
 * Music files: mods/music/<name> first (also tried with .mp3 .wav .ogg .wma),
 * then the game's music folder. The game plays music through DirectShow, so
 * any format Windows can play works. Levels switch between their "soft",
 * "hard" and "fight" tracks by area; wr_music_lock(true) holds that off.
 */
/** Starts a track (crossfades from the current one when fade is true). */
native wr_music_play(const file[], Float:volume_db = 0.0, bool:fade = true);
native wr_music_stop();
/** The file of the track playing now. @return false if none */
native wr_music_current(name[], len);
/** Volume of the whole music channel, dB (0 = full, negative = quieter). */
native wr_music_volume(Float:db);
/** true: the level's own music changes are held back; false: released (it plays what the level asked for meanwhile). */
native wr_music_lock(bool:lock);

/* ------------------------------------------------------------ phase 11 */
/*
 * HUD elements by their ui.tpl name: "hud_wnd" (the whole HUD), "armor_bar",
 * "ammo_bar", "key_bar", "blood_pic" (the pain overlay), "underwater_frame",
 * "hud_messages", "hud_cross_wnd"... (any element of ui.tpl)
 */
native wr_hud_show(const element[], bool:show);
/** the game's Hide HUD option is on: draw no HUD of your own (wr_hud_show(.., true) is ignored then) */
native bool:wr_hud_is_hidden();
native wr_hud_visible(const element[]);           /* -1: no such element */
native wr_hud_color(const element[], color);       /* tints its picture */
native wr_hud_text_color(const element[], color);
native wr_hud_alpha(const element[], Float:alpha);
/** a game texture or one of yours (mods/override) on the element */
native wr_hud_texture(const element[], const texture[]);
/**
 * The number of an icon bar (health_bar, armor_bar, ammo_bar, money_bar,
 * key_bar, boss_bar): its text, its 4x4 icon ("helf_4x4", "key_4x4",
 * "power_chasi_4x4", "power_shield_4x4"... "" = keep) and text colour
 * (0 = keep), and the flash it does when the value changes.
 * Call them in wr_hud_update(): the game rewrites an element when its own
 * value changes, and key_bar is hidden by the game every frame.
 */
native wr_hud_text(const element[], const fmt[], any:...);
native wr_hud_icon(const element[], const texture[] = "", text_color = 0);
native wr_hud_flash(const element[]);

/**
 * The pain overlay (ui.tpl's white "blood" picture, tinted): normally
 * 0xFFFF0000, 0x800050C8 while the Unholy Shield is on.
 */
native wr_set_pain_colors(normal, shield);
/** the full-screen flash on a hit (0x28FF1414 for 0.2 s) */
native wr_set_damage_flash(color, Float:seconds);
/** shows the pain overlay now */
native wr_show_pain(color, Float:seconds = 0.3);

/** every sound effect's pitch (and speed), 1.0 = normal, 0.05 .. 4 */
native wr_sound_pitch(Float:pitch);
/** this sound (by name) keeps its normal pitch while wr_sound_pitch bends the others (bullet-time cues) */
native wr_sound_unpitched(const name[], bool:on = true);
native Float:wr_get_sound_pitch();
/** re-reads mods/sounds now (it is also checked every 1.5 s) */
native wr_sound_reload();
/** the music's speed and pitch, 1.0 = normal, 0.1 .. 4 */
native wr_music_rate(Float:rate);
native Float:wr_get_music_rate();
native Float:wr_get_music_volume();

/* ------------------------------------------------------------ phase 12 */
/**
 * Widescreen for the game's own UI: 0 stretched (the game's way), 1 menus
 * and HUD pillarboxed to 4:3, 2 menus pillarboxed and the HUD at the screen's
 * edges, 3 the look of the 1.2 widescreen patch: centred, with the full-screen
 * overlays (pain, crossbow scope) stretched (default; ui_widescreen= in
 * wrml.ini). -1 = just return the mode.
 */
native wr_ui_widescreen(mode = -1);
/** Black where nothing is drawn, instead of the last frame ("hall of mirrors"). */
native wr_clear_void(bool:on);

/**
 * The game's UI tree (ui.tpl: menus, windows, the HUD), depth first.
 * wr_ui_count() takes a fresh snapshot; then wr_ui_info(0 .. count-1).
 * cls is the element's C++ class ("wrUIHUD_WINDOW", "wrHUD_ICONBAR"...),
 * box its rect on the 4:3 design page (x0, y0, x1, y1), flags 0x2000 = hidden.
 * The console's  ui_tree [element]  prints the same.
 */
native wr_ui_count();
native wr_ui_info(i, name[], namelen, cls[], clslen, Float:box[4], &flags = 0, &parent = 0, &depth = 0);
/** index of an element by name (takes a snapshot), -1 = none */
native wr_ui_find(const name[]);
/**
 * Moves an element (and what is inside it) by dx, dy design units and scales
 * it about its centre, as it is drawn. 0, 0, 1.0 puts it back.
 */
native wr_hud_move(const element[], Float:dx, Float:dy, Float:scale = 1.0);
native wr_hud_move_reset();
/** where an element is drawn now, screen pixels (moves and widescreen applied) */
native wr_hud_screen_box(const element[], Float:box[4]);
/** the C++ class of an entity ("aiMINO", "plrPLAYER", "pwpBSK_BULLET"...) */
native wr_ent_cppclass(ent, out[], len);
/** a menu is open (the main menu, the in-game menu) */
native wr_menu_open();

/* multiplayer: 0 none, 1 single player, 2 hosting, 3 client, 4 dedicated
   server. Plugins run in single player; these tell what the game is doing. */
native wr_mp_mode();
native wr_mp_player_count();

/* ------------------------------------------------------------ phase 13
 * Music layers: up to 8 more tracks (slots 0-7; Will Payne uses 3 and 4-7) playing beside the game's
 * music, each its own DirectShow player: start two in step, keep one silent
 * (-100 dB) and crossfade them later. Files as for wr_music_play (mods/music
 * first, then the game's music folder).
 */
native wr_music_layer(slot, const file[], Float:db = 0.0, bool:loop = true);
native wr_music_layer_stop(slot);
/** fade a layer to db (0 = full, -100 = silent) over seconds (0 = at once) */
native wr_music_layer_volume(slot, Float:db, Float:seconds = 0.0);
native Float:wr_music_layer_get_volume(slot);
native wr_music_layer_playing(slot);
native wr_music_layer_rate(slot, Float:rate);
/** fade the game's own music to db over seconds */
native wr_music_fade(Float:db, Float:seconds);
