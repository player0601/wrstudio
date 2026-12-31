#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include "wrml.h"
#include "wr_addr.h"

void wrml_log(const char *mod, const char *fmt, ...);
int  wrml_write(uint32_t addr, const void *bytes, int len);
int  wrml_hook_vtable(uint32_t vtbl, int slot, uint32_t expect, void *fn, void **orig);
int  wrml_redirect_call(uint32_t site, uint32_t expectTarget, void *fn);
int  wrml_patch(uint32_t addr, const void *expect, const void *bytes, int len);
int  wrml_detour(uint32_t addr, const uint8_t *expect, int steal, uint32_t relMask,
                 void *fn, void **trampoline);

int  wrml_core_init(HMODULE self);
void wrml_load_mods(void);
extern int wrml_enabled;

int  wrml_overrides_init(const char *gameDir, const char *modsDir, const char *roots);
int  wrml_overrides_hits(void);

void wrml_fire(int ev, void *args);
int  wrml_event_count(int ev);
const char *wrml_game_dir(void);
int  wrml_frame_number(void);
int  wrml_parse_key(const char *s);
const char *wrml_key_name(int k);
void wrml_input_block_console(int on);
void wrml_fire_render(void);

void wrml_con_print(const char *fmt, ...);
int  wrml_cmd_register(const char *name, WRML_CmdFn fn, void *user, const char *help);
int  wrml_cmd_unregister(const char *name);
int  wrml_exec(const char *line);
int  wrml_exec_file(const char *path);
int  wrml_cvar_register(const char *name, const char *def, int flags, const char *help);
int  wrml_cvar_find(const char *name);
const char *wrml_cvar_string(int h);
float wrml_cvar_float(int h);
void wrml_cvar_set(int h, const char *v);
int  wrml_cvar_write(const char *path, int mask, const char *header);
int  wrml_con_is_open(void);
void wrml_con_toggle(int open);
LRESULT wrml_con_key(UINT msg, WPARAM w);
void wrml_console_init(const char *cfg, const char *modsDir);
void wrml_console_load_binds(void);
int  wrml_bind(int key, const char *cmd, int save);
int  wrml_text_height(float scale, int font);
void *wrml_spawn_projectile_ex(const char *cls, const char *tpl, const WRML_V3 *origin,
                               const WRML_V3 *dir, float speed, float damage, int byPlayer,
                               float spin, float linger);
void *wrml_find_tpl(const char *name);
int   wrml_entity_tpl(const char *cls, const char *want, char *out, size_t n);
int  wrml_model_create(const char *tpl, const WRML_V3 *pos, const WRML_V3 *dir);
int  wrml_model_move(int h, const WRML_V3 *pos, const WRML_V3 *dir);
int  wrml_model_remove(int h);
int  wrml_model_attach(int h, void *ent, float spin, float linger);
int  wrml_ent_set_hidden(void *ent, int hide);
void wrml_models_frame(float dt);
void wrml_models_level_reset(void);
int  wrml_models_count(void);
int  wrml_ent_valid(void *e);
void *wrml_spawn_entity(const char *cls, const char *tpl, const WRML_V3 *origin, const WRML_V3 *dir);
int  wrml_ent_get_dir(void *e, WRML_V3 *out);
int  wrml_ent_set_dir(void *e, const WRML_V3 *dir);
int  wrml_phys_set(int which, float v);
int  wrml_register_class(const char *name, const char *base, const char *tpl);
void wrml_classes_ready(void);
int  wrml_class_exists(const char *name);
int  wrml_anim_count(void *e);
const char *wrml_anim_name(void *e, int seq);
int  wrml_anim_find(void *e, const char *name);
int  wrml_anim_get(void *e, float *time);
int  wrml_anim_set(void *e, int seq, float time, int hold);
void wrml_anim_release(void *e);
void wrml_anim_frame(void);
int  wrml_music_play(const char *name, float volumeDb, int fade);
int  wrml_music_stop(void);
const char *wrml_music_current(void);
int  wrml_music_volume(float db);
int  wrml_music_lock(int lock);
void *hk_set_music_addr(void);
float wrml_phys_get(int which);
void wrml_ent_invalidate(void);
void *wrml_spawn_projectile(const char *cls, const char *tpl, const WRML_V3 *origin,
                            const WRML_V3 *dir, float speed, float damage, int byPlayer);
int  wrml_con_line_count(void);
const char *wrml_con_line(int i);

int  wrml_render_init(void);
int  wrml_draw_text(float x, float y, uint32_t argb, const wchar_t *text, int flags, float scale, int font);
int  wrml_draw_image(void *tex, float x, float y, float w, float h, uint32_t argb);
void wrml_screen_size(int *w, int *h);
int  wrml_text_width(const wchar_t *text, float scale, int font);

int  wrml_sound_init(const char *modsDir);
int  wrml_play_sound(const char *name, const WRML_V3 *pos, float vol);
int  wrml_sound_remap(const char *from, const char *to);
const char *wrml_sound_mapped(const char *name);
const char *wrml_sound_local(const char *name);

void *wrml_ent_next(void *prev);
int   wrml_ent_valid(void *e);
const char *wrml_ent_class(void *e);
uint32_t wrml_ent_tag(void *e);
int   wrml_ent_damage(void *e, float amount, int type, int byPlayer);
int   wrml_ent_get_pos(void *e, WRML_V3 *out);
int   wrml_ent_set_pos(void *e, const WRML_V3 *p);
void  wrml_ent_invalidate(void);

typedef void *(__cdecl *NewFn)(unsigned);
typedef int   (WR_THISCALL *AddChnFn)(void *sys, void *chn, void *ent, void *obj);
extern NewFn    wrml_snd_new;
extern AddChnFn wrml_snd_add_channel;
int  wrml_ent_sound(void *ent, const char *name, int mode, float vol);
int  wrml_ent_sound_stop(void *ent);
int  wrml_ent_sound_playing(void *ent);
void wrml_ent_sound_reset(void);

const char *wrml_ini_path(void);
int  wrml_ent_sound_pitch(void *ent, float pitch);
int  wrml_sound_pitch(float pitch);
float wrml_sound_get_pitch(void);
int  wrml_sound_unpitched(const char *name, int on);
int  wrml_sound_rescan(void);
void wrml_sound_frame(float realDt);
int  wrml_music_rate(float rate);
float wrml_music_get_rate(void);
float wrml_music_get_volume(void);

int  wrml_npc_kill(void *n, int gib);
int  wrml_player_revive(float health);

int  wrml_view_init(void);
void wrml_view_frame(void);
void wrml_view_level_reset(void);
int  wrml_view_fov(float deg);
float wrml_view_get_fov(void);
int  wrml_view_widescreen(int on);
int  wrml_view_is_widescreen(void);
float wrml_view_map_fov(float deg, int cinematic);
int   wrml_trace(const WRML_V3 *from, const WRML_V3 *to, void *skip, WRML_V3 *hit, void **hitEnt);
void *wrml_aim_ent(WRML_V3 *point);
int   wrml_trace_ex(const WRML_V3 *from, const WRML_V3 *to, void *skip, WRML_V3 *hit, void **hitEnt, WRML_V3 *normal);
int   wrml_hud_text(const char *name, const wchar_t *text);
int   wrml_hud_icon(const char *name, void *tex, uint32_t textColor);
int   wrml_hud_pulse(const char *name);
int   wrml_ui_squeeze(float *k, float *off);
void  wrml_ui_render_begin(void);
void  wrml_ui_render_end(void);
int   wrml_ui_widescreen(int mode);
int   wrml_ui_widescreen_mode(void);
int   wrml_clear_void(int on);
const char *wrml_rtti_name(const void *obj);
int   wrml_ui_refresh(void);
int   wrml_ui_info(int i, const char **name, const char **type, float box[4], uint32_t *flags, int *parent, int *depth);
int   wrml_hud_move(const char *name, float dx, float dy, float scale);
void  wrml_hud_move_reset(void);
int   wrml_hud_screen_box(const char *name, float out[4]);
void  wrml_ui_tree_init(void);
int   wrml_layer_play(int slot, const char *file, float db, int loop);
int   wrml_layer_stop(int slot);
int   wrml_layer_volume(int slot, float db, float seconds);
float wrml_layer_get_volume(int slot);
int   wrml_layer_playing(int slot);
int   wrml_layer_rate(int slot, float rate);
int   wrml_music_fade(float db, float seconds);
void  wrml_layers_frame(float realDt);
const char *wrml_music_resolve(const char *name);
int   wrml_mp_mode(void);
void *wrml_mp_next_player(void *prev);
void *wrml_hud_find(const char *name);
int  wrml_hud_set(const char *name, int what, uint32_t value);
int  wrml_hud_texture(const char *name, void *tex);
int  wrml_hud_visible(const char *name);
int  wrml_pain_colors(uint32_t normal, uint32_t shield);
int  wrml_damage_flash(uint32_t color, float seconds);
int  wrml_show_pain(uint32_t color, float seconds);
int  wrml_weapon_hide(int hide);
int  wrml_weapon_hidden(void);
int  wrml_weapon_take(int idx);

void wrml_time_init(void);
void wrml_time_frame(float realDt);
void wrml_time_level_reset(void);
int  wrml_time_record(int seconds);
int  wrml_time_rewind(int on, float speed);
float wrml_time_recorded(void);
int  wrml_time_rewinding(void);

int  wrml_draw_line3d(const WRML_V3 *a, const WRML_V3 *b, uint32_t argb);

int  wrml_dom_kinds(void);
const char *wrml_dom_kind(int k, const char **label);
int  wrml_dom_count(int k);
int  wrml_dom_info(int k, int i, const char **name, WRML_V3 *mins, WRML_V3 *maxs);
int  wrml_dom_point(int k, int i, int j, float *x, float *z);
int  wrml_world_to_screen(const WRML_V3 *p, float *sx, float *sy);
float wrml_engine_stat(int which);
const char *wrml_level_name(void);
int  wrml_dbg_event(int i, const char **cls, WRML_V3 *pos, float *age);
void wrml_debug_init(void);
void wrml_debug_frame(void);
void wrml_debug_level_reset(void);

#include "director.h"
