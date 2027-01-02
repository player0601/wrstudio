#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <cstring>

extern "C" {
#include "amx.h"
}
#include "wrml.h"

#define WRAMX_VERSION "1.4"
#define WRAMX_RUNTIME "0104"

enum Forward {
    FWD_PLUGIN_INIT, FWD_PLUGIN_CFG, FWD_PLUGIN_END,
    FWD_FRAME, FWD_POSTFRAME, FWD_LEVEL_START, FWD_PLAYER_RESET,
    FWD_JUMP, FWD_LAND,
    FWD_WEAPON_FIRE, FWD_PLAYER_DAMAGE, FWD_NPC_DAMAGE, FWD_NPC_DEATH,
    FWD_PICK_HEALTH, FWD_PICK_ARMOR, FWD_SOUND, FWD_HUD_DRAW, FWD_POWERUP_KEY,
    FWD_SAVE, FWD_LOAD, FWD_WEAPON_SHOOT, FWD_MUSIC, FWD_HUD_UPDATE, FWD_BULLET,
    FWD_ENT_SPAWN, FWD_ENT_REMOVED, FWD_ENT_USE, FWD_LEVEL_END,
    FWD_PICK_WEAPON, FWD_PICK_AMMO, FWD_PICK_KEY, FWD_PICK_MONEY, FWD_PICK_TREASURE, FWD_PICK_POWERUP,
    FWD_WPN_SWITCH, FWD_WPN_RELOAD, FWD_WPN_EMPTY, FWD_SCRIPT_EVENT, FWD_SCRIPT_COMMAND,
    FWD_AREA_ENTER, FWD_AREA_LEAVE, FWD_WAVE_START, FWD_WAVE_END, FWD_CUT_START, FWD_CUT_END, FWD_ALTAR,
    FWD_NPC_SPOTTED, FWD_CLIENT_JOIN, FWD_CLIENT_LEAVE, FWD_CLIENT_SPAWN, FWD_CLIENT_KILL, FWD_CLIENT_SCORE,
    FWD_PLR_DEATH, FWD_PLR_WATER, FWD_PLR_CROUCH, FWD_SECRET,
    FWD_COUNT
};

enum { PLUGIN_CONTINUE = 0, PLUGIN_HANDLED = 1, PLUGIN_HANDLED_MAIN = 2 };

struct Plugin {
    std::string file;
    std::string path;
    std::string name, version, author;
    AMX         amx{};
    void       *mem = nullptr;
    bool        running = false;
    bool        pending = false;
    bool        debug = false;
    void       *dbg = nullptr;
    bool        mp = false;
    uint64_t    mtime = 0;
    std::string pack;
    std::string root;
    std::string error;
    int         fwd[FWD_COUNT];
    std::vector<std::pair<std::string, std::string>> data;
};

extern const WRML_API *g_api;
extern std::vector<Plugin *> g_plugins;
extern std::string g_root;
extern std::string g_packNames;
const std::string &file_root();
extern int g_timeToken;

Plugin *plugin_of(AMX *amx);
bool plugin_awake(Plugin *p);
void world_mp_frame(int msg);
extern const WRML_ShotArgs *g_shot;
extern float g_frameTime[3];

std::string  amx_string(AMX *amx, cell addr);
void         amx_set_string(AMX *amx, cell addr, const std::string &s, int maxchars);
cell        *amx_ref(AMX *amx, cell addr);
inline float c2f(cell c) { float f; memcpy(&f, &c, 4); return f; }
inline cell  f2c(float f) { cell c; memcpy(&c, &f, 4); return c; }
std::string  amx_format(AMX *amx, const cell *params, int fmtIndex);
std::string  amx_format_ex(AMX *amx, const cell *params, int fmtIndex, int argStart);
std::string  amx_format_with(AMX *amx, const cell *params, const std::string &fmt, int argStart);
int          amx_error(AMX *amx, const char *fmt, ...);

struct Arg { cell v; std::string s; bool isString; };
inline Arg A(cell v)              { return Arg{v, {}, false}; }
inline Arg Af(float f)            { return Arg{f2c(f), {}, false}; }
inline Arg As(const std::string &s) { return Arg{0, s, true}; }
int  call_public(Plugin *p, int index, const std::vector<Arg> &args, cell *ret = nullptr);
int  call_public_by_name(Plugin *p, const char *name, const std::vector<Arg> &args, cell *ret = nullptr);
cell forward_all(Forward f, const std::vector<Arg> &args);

int register_core_natives(AMX *amx);
int register_string_natives(AMX *amx);
int register_cvar_natives(AMX *amx);
int register_task_natives(AMX *amx);
int register_menu_natives(AMX *amx);
int register_game_natives(AMX *amx);
int register_hud_natives(AMX *amx);
int register_damage_natives(AMX *amx);
int register_file_natives(AMX *amx);
int register_amxx_natives(AMX *amx);
int register_engine_natives(AMX *amx);
int register_ents_natives(AMX *amx);
int register_world_natives(AMX *amx);
int amxx_register_dynamic(AMX *amx);
void amxx_stub_unresolved(AMX *amx);
void amxx_clear_stubs(AMX *amx);
bool amxx_filter_unresolved(Plugin *p);
void amxx_remove_plugin(Plugin *p);
void amxx_frame(float dt);
void amxx_flush();
void files_close_plugin(Plugin *p);

void ents_plugins_loaded();
void start_level_init();
void ents_frame_pre(float worldDt);
void ents_frame_post();
void ents_remove_plugin(Plugin *p);
void engine_init();
bool engine_detour(const char *name, void *fn, void **orig);
bool cfg_force_legs(int on);
int register_more_natives(AMX *amx);
void more_frame_pre();
void more_level_reset();
void more_ent_gone(void *e);
void more_remove_plugin(Plugin *p);
void world_plugins_loaded();
void world_frame_pre(float worldDt);
void world_frame_post();
void world_level_reset();
void world_remove_plugin(Plugin *p);
void world_message(WRML_MsgArgs *a);
void engine_frame_pre();
void engine_frame_post(float worldDt);
void engine_level_reset();
void engine_level_end();
void game_level_end();
void ents_hooks();
void engine_remove_plugin(Plugin *p);
bool any_plugin_has(Forward f);
void tasks_frame(float dt);
void tasks_remove_plugin(Plugin *p);
void menus_frame();
void menus_draw();
void menus_remove_plugin(Plugin *p);
void cmds_remove_plugin(Plugin *p);
void hud_frame(float dt);
void hud_draw();
void game_frame_post();
void game_level_reset();
void runtime_exec_queued();

extern bool  g_damageActive;
extern float g_damageValue;
extern void *g_damageSource, *g_lastDamageSource;
extern float g_lastDamageTime;
extern int   g_drawActive;
