#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <map>
#include <string>
#include "wramx.h"
#include "wr_addr.h"

#define NATIVE(name) static cell AMX_NATIVE_CALL n_##name(AMX *amx, const cell *params)
#define P(i) params[i]
#define NUMPARAMS ((int)(params[0] / (cell)sizeof(cell)))
#define GV(T, a) (*(T *)(uintptr_t)(a))
#define FN(T, a) ((T)(uintptr_t)(a))

bool wramx_sandbox(const std::string &in, std::string &out);

enum { MF_DEAD = 2, MF_CROUCH = 0x200, MF_SURFACE = 0x400, MF_WATER = 0x800, MF_KEY = 0x1000, MF_RELOAD_WANTED = 0x10000000, APP_LEVEL = 0x40000 };
enum { G_UI = 0x00994568 };
typedef int (WR_THISCALL *MapF)(void *, void *, int *);

static bool in_level() { return (GV(uint32_t, G_APPSTATE) & APP_LEVEL) != 0; }
static uint8_t *me() { return (uint8_t *)g_api->Player(); }
static uint32_t mflags() { uint8_t *p = me(); return p ? WR_U32(p, OFS_PLR_MOVEFLAGS) : 0; }
static int water_state(uint32_t f) { return f & MF_SURFACE ? 1 : f & MF_WATER ? 2 : 0; }
static int map_stat(uint32_t fn, int *total)
{
    void *s = GV(void *, G_STAT);
    uint8_t *p = me();
    int t = 0, n = s && p && in_level() ? FN(MapF, fn)(s, p, &t) : 0;
    if (total) *total = t;
    return n;
}

static void *g_who;
static uint32_t g_flags;
static int g_secrets = -1;
static int g_wantSave;
struct Bound { Plugin *p; bool lo, hi; float min, max; };
static std::map<int, Bound> g_bounds;

void more_level_reset() { g_who = nullptr; g_secrets = -1; }
void more_frame_pre()
{
    for (auto &b : g_bounds) {
        float v = g_api->CvarGetFloat(b.first), w = v;
        if (b.second.lo) w = std::max(w, b.second.min);
        if (b.second.hi) w = std::min(w, b.second.max);
        if (w != v) { char s[32]; snprintf(s, sizeof s, "%g", (double)w); g_api->CvarSet(b.first, s); }
    }
    if (g_wantSave) {
        int k = g_wantSave;
        g_wantSave = 0;
        void *ui = GV(void *, G_UI);
        if (ui && in_level() && g_api->IsSinglePlayer()) {
            if (k == 3) { FN(void (WR_THISCALL *)(void *), 0x0048CD30)(ui); return; }
            FN(void (WR_THISCALL *)(void *, int), 0x0048CC70)(ui, k == 2);
        }
    }
    uint8_t *p = me();
    if (!p || !in_level()) { g_who = nullptr; return; }
    uint32_t f = mflags(), was = g_flags;
    int sec = any_plugin_has(FWD_SECRET) ? map_stat(0x004AEC20, nullptr) : -1, swas = g_secrets;
    bool first = g_who != p;
    g_who = p;
    g_flags = f;
    g_secrets = sec;
    if (first) return;
    if ((f & MF_DEAD) && !(was & MF_DEAD)) forward_all(FWD_PLR_DEATH, {});
    if (water_state(f) != water_state(was)) forward_all(FWD_PLR_WATER, { A(water_state(f)) });
    if ((f ^ was) & MF_CROUCH) forward_all(FWD_PLR_CROUCH, { A((f & MF_CROUCH) != 0) });
    if (swas >= 0 && sec > swas) { int t = 0; sec = map_stat(0x004AEC20, &t); forward_all(FWD_SECRET, { A(sec), A(t) }); }
}

NATIVE(wr_is_crouching) { return (mflags() & MF_CROUCH) != 0; }
NATIVE(wr_water_state) { return water_state(mflags()); }
NATIVE(wr_in_water)
{
    cell *c = amx_ref(amx, P(1));
    if (!c || !in_level()) return 0;
    WRML_V3 v = { c2f(c[0]), c2f(c[1]), c2f(c[2]) };
    float s = 0;
    if (!FN(int (WR_FASTCALL *)(WRML_V3 *, float *, float), 0x0054B130)(&v, &s, 0.0f)) return 0;
    if (NUMPARAMS >= 2) if (cell *o = amx_ref(amx, P(2))) *o = f2c(s);
    return 1;
}
NATIVE(wr_has_key) { return (mflags() & MF_KEY) != 0; }
NATIVE(wr_set_key)
{
    uint8_t *p = me();
    if (!p) return 0;
    if (P(1)) WR_U32(p, OFS_PLR_MOVEFLAGS) |= MF_KEY; else WR_U32(p, OFS_PLR_MOVEFLAGS) &= ~(uint32_t)MF_KEY;
    return 1;
}
NATIVE(wr_start_reload)
{
    uint8_t *p = me();
    int w = p ? WR_I32(p, OFS_PLR_CUR_WPN) : 0;
    void **a = p ? (void **)WR_PTR(p, OFS_PLR_WEAPONS) : nullptr, *g = a && w > 0 && w < 11 ? a[w] : nullptr;
    if (!g || w == 3 || w == 6 || w == 9 || (mflags() & (MF_DEAD | MF_RELOAD_WANTED))) return 0;
    int clip = WR_I32(g, OFS_WPN_CLIP);
    if (clip < 0 || clip >= WR_I32(g, OFS_WPN_CLIPSIZE) || (int)(WR_F32(g, OFS_WPN_AMMO) - clip) <= 0) return 0;
    WR_U32(p, OFS_PLR_MOVEFLAGS) |= MF_RELOAD_WANTED;
    return 1;
}

NATIVE(wr_level_stats)
{
    static const uint32_t F[] = { 0x004AEB70, 0x004AEC20, 0x004AECD0 };
    if (!GV(void *, G_STAT) || !me() || !in_level()) return 0;
    for (int i = 0; i < 3; ++i) {
        int t = 0, n = map_stat(F[i], &t);
        if (NUMPARAMS >= i * 2 + 1) if (cell *o = amx_ref(amx, P(i * 2 + 1))) *o = n;
        if (NUMPARAMS >= i * 2 + 2) if (cell *o = amx_ref(amx, P(i * 2 + 2))) *o = t;
    }
    return 1;
}
NATIVE(wr_level_time) { void *s = GV(void *, G_STAT); return f2c(s && in_level() ? FN(float (WR_THISCALL *)(void *), 0x004AEB60)(s) : 0.0f); }
NATIVE(wr_save_game)
{
    if (!in_level() || !g_api->IsSinglePlayer() || (mflags() & MF_DEAD)) return 0;
    g_wantSave = NUMPARAMS >= 1 && P(1) ? 2 : 1;
    return 1;
}
NATIVE(wr_load_last)
{
    if (!in_level() || !g_api->IsSinglePlayer()) return 0;
    g_wantSave = 3;
    return 1;
}

struct Val { cell c; std::string s; };
static std::map<void *, std::map<std::string, Val>> g_data;
void more_ent_gone(void *e) { g_data.erase(e); }
static void *ent(cell c) { void *e = (void *)(intptr_t)c; return e && g_api->EntIsValid(e) ? e : nullptr; }
static Val *val(AMX *amx, cell e, cell k)
{
    auto i = ent(e) ? g_data.find((void *)(intptr_t)e) : g_data.end();
    if (i == g_data.end()) return nullptr;
    auto j = i->second.find(amx_string(amx, k));
    return j == i->second.end() ? nullptr : &j->second;
}
NATIVE(wr_ent_set_data)
{
    if (!ent(P(1))) return 0;
    ents_hooks();
    g_data[ent(P(1))][amx_string(amx, P(2))] = { P(3), "" };
    return 1;
}
NATIVE(wr_ent_get_data) { Val *v = val(amx, P(1), P(2)); return v ? v->c : P(3); }
NATIVE(wr_ent_set_data_str)
{
    if (!ent(P(1))) return 0;
    ents_hooks();
    g_data[ent(P(1))][amx_string(amx, P(2))] = { 0, amx_string(amx, P(3)) };
    return 1;
}
NATIVE(wr_ent_get_data_str)
{
    Val *v = val(amx, P(1), P(2));
    amx_set_string(amx, P(3), v ? v->s : "", (int)P(4));
    return v != nullptr;
}
NATIVE(wr_ent_has_data) { return val(amx, P(1), P(2)) != nullptr; }

struct Dir { Plugin *p; HANDLE h; WIN32_FIND_DATAA d; bool have; };
static std::map<int, Dir> g_dirs;
static int g_nextDir;
NATIVE(open_dir)
{
    std::string f;
    std::string in = amx_string(amx, P(1));
    if (!wramx_sandbox(in, f) || g_dirs.size() >= 32) return 0;
    Dir d = { plugin_of(amx), INVALID_HANDLE_VALUE, {}, true };
    d.h = FindFirstFileA((f + "\\*").c_str(), &d.d);
    if (d.h == INVALID_HANDLE_VALUE) return 0;
    g_dirs[++g_nextDir] = d;
    return g_nextDir;
}
NATIVE(next_file)
{
    auto i = g_dirs.find((int)P(1));
    if (i == g_dirs.end()) return 0;
    Dir &d = i->second;
    while (d.have) {
        std::string n = d.d.cFileName;
        bool folder = (d.d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        d.have = FindNextFileA(d.h, &d.d) != 0;
        if (n == "." || n == "..") continue;
        amx_set_string(amx, P(2), n, (int)P(3));
        if (NUMPARAMS >= 4) if (cell *o = amx_ref(amx, P(4))) *o = folder;
        return 1;
    }
    return 0;
}
NATIVE(close_dir)
{
    auto i = g_dirs.find((int)P(1));
    if (i == g_dirs.end()) return 0;
    FindClose(i->second.h);
    g_dirs.erase(i);
    return 1;
}
NATIVE(set_pcvar_bounds)
{
    if (!P(1)) return 0;
    if (!P(2) && !P(4)) { g_bounds.erase((int)P(1)); return 1; }
    g_bounds[(int)P(1)] = { plugin_of(amx), P(2) != 0, P(4) != 0, c2f(P(3)), c2f(P(5)) };
    return 1;
}
template <class Less> static cell sort_cells(AMX *amx, cell a, cell n, bool down, Less less)
{
    cell *c = amx_ref(amx, a), *e = n > 0 ? amx_ref(amx, a + (n - 1) * (cell)sizeof(cell)) : nullptr;
    if (!c || !e) return 0;
    if (down) std::stable_sort(c, c + n, [&](cell x, cell y) { return less(y, x); }); else std::stable_sort(c, c + n, less);
    return 1;
}
NATIVE(SortIntegers) { return sort_cells(amx, P(1), P(2), P(3) != 0, [](cell x, cell y) { return x < y; }); }
NATIVE(SortFloats)   { return sort_cells(amx, P(1), P(2), P(3) != 0, [](cell x, cell y) { return c2f(x) < c2f(y); }); }

void more_remove_plugin(Plugin *p)
{
    for (auto i = g_dirs.begin(); i != g_dirs.end();) if (i->second.p == p) { FindClose(i->second.h); i = g_dirs.erase(i); } else ++i;
    for (auto i = g_bounds.begin(); i != g_bounds.end();) if (i->second.p == p) i = g_bounds.erase(i); else ++i;
}

static const AMX_NATIVE_INFO LIST[] = {
    {"wr_is_crouching", n_wr_is_crouching}, {"wr_water_state", n_wr_water_state}, {"wr_in_water", n_wr_in_water},
    {"wr_has_key", n_wr_has_key}, {"wr_set_key", n_wr_set_key}, {"wr_start_reload", n_wr_start_reload},
    {"wr_level_stats", n_wr_level_stats}, {"wr_level_time", n_wr_level_time}, {"wr_save_game", n_wr_save_game}, {"wr_load_last", n_wr_load_last},
    {"wr_ent_set_data", n_wr_ent_set_data}, {"wr_ent_get_data", n_wr_ent_get_data}, {"wr_ent_set_data_str", n_wr_ent_set_data_str},
    {"wr_ent_get_data_str", n_wr_ent_get_data_str}, {"wr_ent_has_data", n_wr_ent_has_data},
    {"open_dir", n_open_dir}, {"next_file", n_next_file}, {"close_dir", n_close_dir}, {"set_pcvar_bounds", n_set_pcvar_bounds},
    {"SortIntegers", n_SortIntegers}, {"SortFloats", n_SortFloats},
    {nullptr, nullptr},
};
int register_more_natives(AMX *amx) { return amx_Register(amx, LIST, -1); }
