#include <windows.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include "wramx.h"
#include "wr_addr.h"

#define NATIVE(name) static cell AMX_NATIVE_CALL n_##name(AMX *amx, const cell *params)
#define P(i) params[i]
#define NUMPARAMS ((int)(params[0] / (cell)sizeof(cell)))
#define GV(T, a) (*(T *)(uintptr_t)(a))
#define FN(T, a) ((T)(uintptr_t)(a))
#define SAY(...) g_api->ConPrint("[WRAMX] " __VA_ARGS__)

enum { TAG_NPC = 0x244E5043, TAG_PLAYER = 0x504C5952, SIGN_ENT = 0x454E5424, OFS_SIGN = 0x20 };
enum { O_RSTATE = 0x24, O_GEOM = 0x28, O_NEXT = 0x30, O_CHILD = 0x38, G_CONST = 0x5E, A_ROOT = 0x10 };
#define G_LEVEL_SYS 0x0098E84Cu
#define G_UI        0x00994568u

typedef void (WR_THISCALL *VoidF)(void *);
typedef void (WR_THISCALL *PtrF)(void *, void *);
typedef int (WR_THISCALL *UseF)(void *, void *, float *);
typedef void (WR_FASTCALL *RegF)(void *, void *, void *);

static RegF o_register;
static PtrF o_destroy, o_endlevel;
static VoidF o_use, o_blend;
static UseF o_canuse;
static int g_state;
static bool g_inUse;

static std::vector<void *> g_born;
enum { K_THINK, K_TOUCH, K_USE };
struct Call {
    int kind; void *ent; Plugin *p; int pub;
    float every, left, radius; int who;
    std::string tip;
    std::vector<void *> in;
    bool dead;
};
static std::vector<Call> g_calls;
struct Look { int mode; uint32_t rgb; int alpha; std::vector<std::pair<uint8_t *, uint32_t>> was; Plugin *p; };
static std::map<void *, Look> g_look;

static bool ok(void *e) { return e && g_api->EntIsValid(e); }
static bool pos_of(void *e, WRML_V3 *v) { return g_api->EntGetPos(e, v) != 0; }
static void vec_in(AMX *amx, cell a, WRML_V3 *v) { cell *c = amx_ref(amx, a); v->x = c2f(c[0]); v->y = c2f(c[1]); v->z = c2f(c[2]); }

static void look_apply(void *e, const Look &l)
{
    void *inst = WR_PTR(e, OFS_ENT_ANIM), *root = inst ? WR_PTR(inst, A_ROOT) : nullptr;
    if (!root) return;
    uint32_t c = l.rgb;
    if (l.mode == 1) {
        uint32_t now = FN(uint32_t (WR_THISCALL *)(void *, void *, void *, int), 0x00507A80)(e, nullptr, nullptr, 1);
        c = 0;
        for (int s = 0; s < 24; s += 8) c |= (((now >> s) & 255) * ((l.rgb >> s) & 255) / 255) << s;
    }
    FN(void (WR_THISCALL *)(void *, uint32_t, int, int), 0x004CBDC0)(root, c, 2, 8);
    if (l.mode == 3) FN(void (WR_THISCALL *)(void *, int, int), 0x004CC040)(root, 0x40, l.alpha);
    else if (l.alpha < 255) FN(void (WR_THISCALL *)(void *, int, int), 0x004CC040)(root, 0x80, l.alpha);
}

#define EACH_CHILD(o, c) for (uint8_t *first = (uint8_t *)WR_PTR(o, O_CHILD), *c = first; c; c = WR_PTR(c, O_NEXT) == first ? nullptr : (uint8_t *)WR_PTR(c, O_NEXT))
static void look_save(uint8_t *o, std::vector<std::pair<uint8_t *, uint32_t>> &v)
{
    if (WR_PTR(o, O_GEOM)) { v.push_back({ o, WR_U32(o, O_RSTATE) }); v.push_back({ o, WR_U32(WR_PTR(o, O_GEOM), G_CONST) }); }
    EACH_CHILD(o, c) look_save(c, v);
}
static void look_restore(uint8_t *o, const Look &l)
{
    if (WR_PTR(o, O_GEOM))
        for (size_t i = 0; i + 1 < l.was.size(); i += 2)
            if (l.was[i].first == o) {
                WR_U32(o, O_RSTATE) = l.was[i].second & ~0x20000000u;
                uint32_t &k = WR_U32(WR_PTR(o, O_GEOM), G_CONST);
                k = (k & 0xFFFFFFu) | (l.was[i + 1].second & 0xFF000000u);
                break;
            }
    EACH_CHILD(o, c) look_restore(c, l);
}
static void look_off(void *e)
{
    auto it = g_look.find(e);
    if (it == g_look.end()) return;
    Look l = it->second;
    g_look.erase(it);
    if (!ok(e)) return;
    void *inst = WR_PTR(e, OFS_ENT_ANIM), *root = inst ? WR_PTR(inst, A_ROOT) : nullptr;
    if (!root) return;
    look_restore((uint8_t *)root, l);
    uint32_t c = FN(uint32_t (WR_THISCALL *)(void *, void *, void *, int), 0x00507A80)(e, nullptr, nullptr, 1);
    FN(void (WR_THISCALL *)(void *, uint32_t, int, int), 0x004CBDC0)(root, c, 2, 8);
}

static void __fastcall hk_register(void *e, void *inst, void *init)
{
    o_register(e, inst, init);
    if (any_plugin_has(FWD_ENT_SPAWN)) g_born.push_back(e);
}

static void __fastcall hk_destroy(void *sys, void *, void *a)
{
    if (a && WR_U32(a, OFS_SIGN) == SIGN_ENT) {
        g_born.erase(std::remove(g_born.begin(), g_born.end(), a), g_born.end());
        for (Call &c : g_calls) {
            if (c.ent == a) c.dead = true;
            c.in.erase(std::remove(c.in.begin(), c.in.end(), a), c.in.end());
        }
        g_look.erase(a);
        more_ent_gone(a);
        if ((GV(uint32_t, G_APPSTATE) & 0x40000u) && any_plugin_has(FWD_ENT_REMOVED)) {
            WRML_V3 v = { 0, 0, 0 };
            pos_of(a, &v);
            const char *n = g_api->EntClassName(a);
            forward_all(FWD_ENT_REMOVED, { A((cell)(intptr_t)a), As(n ? n : ""), Af(v.x), Af(v.y), Af(v.z) });
        }
    }
    o_destroy(sys, a);
}

static std::string base_name(const char *s)
{
    std::string n = s ? s : "";
    size_t i = n.find_last_of("\\/");
    if (i != std::string::npos) n.erase(0, i + 1);
    i = n.rfind('.');
    if (i != std::string::npos) n.erase(i);
    return n;
}

static void __fastcall hk_endlevel(void *sys, void *, void *param)
{
    if (GV(uint32_t, G_APPSTATE) & 0x40000u) {
        std::string n = base_name(param ? (const char *)param + 4 : "");
        forward_all(FWD_LEVEL_END, { As(n) });
    }
    g_calls.clear();
    g_look.clear();
    g_born.clear();
    game_level_end();
    engine_level_end();
    o_endlevel(sys, param);
    g_born.clear();
}

static int __fastcall hk_canuse(void *pl, void *, void *inst, float *dist)
{
    int r = o_canuse(pl, inst, dist);
    if (r && g_inUse && inst) {
        void *e = nullptr;
        for (void *x = g_api->EntNext(nullptr); x; x = g_api->EntNext(x)) if (WR_PTR(x, OFS_ENT_ANIM) == inst) { e = x; break; }
        if (e && forward_all(FWD_ENT_USE, { A((cell)(intptr_t)e) }) >= PLUGIN_HANDLED) return 0;
    }
    return r;
}

static Call *usable()
{
    void *pl = g_api->Player();
    WRML_V3 me, d, it;
    if (!pl || !pos_of(pl, &me) || !g_api->EntGetDir(pl, &d)) return nullptr;
    float dl = sqrtf(d.x * d.x + d.z * d.z), best = 1e9f;
    if (dl < 1e-4f) return nullptr;
    Call *r = nullptr;
    for (Call &c : g_calls) {
        if (c.dead || c.kind != K_USE || !pos_of(c.ent, &it) || fabsf(me.y + 1.0f - it.y) > 4.0f) continue;
        float x = it.x - me.x, z = it.z - me.z, l = sqrtf(x * x + z * z);
        if (l > c.radius || l > best) continue;
        if (l > 0.5f && (x * d.x + z * d.z) / (l * dl) < 0.7f) continue;
        best = l;
        r = &c;
    }
    return r;
}

static void __fastcall hk_use(void *pl, void *)
{
    if (Call *c = usable()) {
        cell ret = 0;
        call_public(c->p, c->pub, { A((cell)(intptr_t)c->ent), A((cell)(intptr_t)pl) }, &ret);
        return;
    }
    g_inUse = any_plugin_has(FWD_ENT_USE);
    o_use(pl);
    g_inUse = false;
}

static void __fastcall hk_blend(void *e, void *)
{
    o_blend(e);
    auto it = g_look.find(e);
    if (it != g_look.end()) look_apply(e, it->second);
}

static bool hooks_ready()
{
    if (g_state) return g_state > 0;
    static const struct { uint32_t a; uint8_t b[10]; int n; void *fn; void **o; } H[] = {
        { 0x00507FF0, { 0x81, 0xEC, 0x74, 0x01, 0, 0 }, 6, (void *)hk_register, (void **)&o_register },
        { 0x004D08A0, { 0x53, 0x8B, 0xD9, 0x57, 0x8B, 0x7C, 0x24, 0x0C }, 8, (void *)hk_destroy, (void **)&o_destroy },
        { 0x00536B90, { 0x51, 0x57, 0x8B, 0xF9, 0x68, 0x00, 0x66, 0x63, 0x00 }, 9, (void *)hk_endlevel, (void **)&o_endlevel },
        { 0x00424F20, { 0x83, 0xEC, 0x24, 0x53, 0x56 }, 5, (void *)hk_canuse, (void **)&o_canuse },
        { 0x00424C10, { 0x81, 0xEC, 0xC0, 0, 0, 0 }, 6, (void *)hk_use, (void **)&o_use },
        { 0x005075A0, { 0x83, 0xEC, 0x60, 0x55, 0x8B, 0xA9, 0xC0, 0, 0, 0 }, 10, (void *)hk_blend, (void **)&o_blend },
    };
    for (auto &h : H) if (IsBadReadPtr((void *)(uintptr_t)h.a, 16)) { g_state = -1; return false; }
    g_state = 1;
    for (auto &h : H)
        if (!g_api->Detour(h.a, h.b, h.n, 0, h.fn, h.o)) {
            SAY("entity events: the game function at %08X is already changed (or not 1.2)", h.a);
            g_state = -1;
        }
    return g_state > 0;
}

static char g_startLevel[MAX_PATH];
typedef int (__fastcall *fnReadBool)(void **, const char *, const char *, int *);
typedef int (__fastcall *fnReadString)(void **, const char *, const char *, char *, int);
static fnReadBool o_readbool;
static fnReadString o_readstring;
static int g_legs = -1;
static int __fastcall hk_readbool(void **c, const char *sect, const char *key, int *out)
{
    if (g_legs >= 0 && !strcmp(key, "VIDEO_PlrLegs")) { *out = g_legs; return 1; }
    if (g_startLevel[0] && !lstrcmpiA(key, "UseMenu") && !lstrcmpiA(sect, "Video")) { *out = 0; return 1; }
    return o_readbool(c, sect, key, out);
}
static int __fastcall hk_readstring(void **c, const char *sect, const char *key, char *out, int n)
{
    if (!lstrcmpiA(key, "File") && !lstrcmpiA(sect, "Level")) { lstrcpynA(out, g_startLevel, n); return 1; }
    return o_readstring(c, sect, key, out, n);
}
static bool hook_readbool()
{
    static const uint8_t B[] = { 0x83, 0xEC, 0x34, 0x53, 0x8B, 0x5C, 0x24, 0x3C };
    return o_readbool || (!IsBadReadPtr((void *)0x004AF940, 16) && g_api->Detour(0x004AF940, B, 8, 0, (void *)hk_readbool, (void **)&o_readbool));
}
bool cfg_force_legs(int on)
{
    if (on >= 0 && !hook_readbool()) return false;
    g_legs = on;
    return true;
}
void start_level_init()
{
    static const uint8_t S[] = { 0x53, 0x8B, 0x5C, 0x24, 0x0C };
    DWORD n = GetEnvironmentVariableA("WR_START_LEVEL", g_startLevel, sizeof g_startLevel);
    if (!n || n >= sizeof g_startLevel || IsBadReadPtr((void *)0x004AFA50, 16)) { g_startLevel[0] = 0; return; }
    if (hook_readbool() &&
        g_api->Detour(0x004AFA50, S, 5, 0, (void *)hk_readstring, (void **)&o_readstring)) SAY("WRStudio: starting in %s", g_startLevel);
}

static void sweep()
{
    g_calls.erase(std::remove_if(g_calls.begin(), g_calls.end(), [](const Call &c) { return c.dead; }), g_calls.end());
}

void ents_hooks() { hooks_ready(); }

void ents_plugins_loaded()
{
    for (int f : { (int)FWD_ENT_SPAWN, (int)FWD_ENT_REMOVED, (int)FWD_ENT_USE, (int)FWD_LEVEL_END })
        if (any_plugin_has((Forward)f)) { hooks_ready(); return; }
}

void ents_frame_pre(float worldDt)
{
    if (!g_state) ents_plugins_loaded();
    if (g_state <= 0) return;
    if (!g_born.empty()) {
        std::vector<void *> b;
        b.swap(g_born);
        for (void *e : b) {
            if (!ok(e)) continue;
            const char *n = g_api->EntClassName(e);
            forward_all(FWD_ENT_SPAWN, { A((cell)(intptr_t)e), As(n ? n : "") });
        }
    }
    if (g_calls.empty()) return;
    for (size_t i = 0; i < g_calls.size(); ++i) {
        if (g_calls[i].dead) continue;
        if (!ok(g_calls[i].ent)) { g_calls[i].dead = true; continue; }
        if (g_calls[i].kind == K_THINK) {
            g_calls[i].left -= worldDt;
            if (g_calls[i].left > 0) continue;
            g_calls[i].left += g_calls[i].every;
            if (g_calls[i].left < 0) g_calls[i].left = 0;
            Call c = g_calls[i];
            call_public(c.p, c.pub, { A((cell)(intptr_t)c.ent) });
        } else if (g_calls[i].kind == K_TOUCH) {
            WRML_V3 o, v;
            if (!pos_of(g_calls[i].ent, &o)) continue;
            Call c = g_calls[i];
            std::vector<void *> now, fresh;
            for (void *x = g_api->EntNext(nullptr); x; x = g_api->EntNext(x)) {
                if (x == c.ent) continue;
                uint32_t t = g_api->EntTag(x);
                int k = t == TAG_PLAYER ? 1 : t == TAG_NPC ? 2 : 4;
                if (!(c.who & k) || !pos_of(x, &v)) continue;
                float up = k == 4 ? 0.0f : 1.8f, dy = o.y - v.y;
                dy = dy < 0 ? dy : dy > up ? dy - up : 0;
                float dx = o.x - v.x, dz = o.z - v.z;
                if (dx * dx + dy * dy + dz * dz > c.radius * c.radius) continue;
                now.push_back(x);
                if (std::find(c.in.begin(), c.in.end(), x) == c.in.end()) fresh.push_back(x);
            }
            g_calls[i].in = now;
            for (void *x : fresh) {
                if (g_calls[i].dead) break;
                if (ok(x)) call_public(c.p, c.pub, { A((cell)(intptr_t)c.ent), A((cell)(intptr_t)x) });
                if (i >= g_calls.size()) return;
            }
        }
        if (g_calls.empty()) return;
    }
    static float tip;
    tip -= worldDt;
    if (tip <= 0)
        if (Call *c = usable())
            if (!c->tip.empty() && !FN(int (WR_THISCALL *)(void *), 0x0048F7F0)(GV(void *, G_UI))) {
                std::wstring w(c->tip.begin(), c->tip.end());
                g_api->ShowMessage(w.c_str(), 1.0f);
                tip = 1.0f;
            }
    sweep();
}

void ents_frame_post()
{
    for (auto &x : g_look) if (ok(x.first)) look_apply(x.first, x.second);
}

void ents_remove_plugin(Plugin *p)
{
    for (Call &c : g_calls) if (c.p == p) c.dead = true;
    std::vector<void *> mine;
    for (auto &x : g_look) if (x.second.p == p) mine.push_back(x.first);
    for (void *e : mine) look_off(e);
}

static cell set_call(AMX *amx, void *e, int kind, cell name, float every, float radius, int who, const std::string &tip)
{
    std::string h = amx_string(amx, name);
    if (!ok(e)) return 0;
    Plugin *p = plugin_of(amx);
    for (Call &c : g_calls) if (c.ent == e && c.kind == kind && c.p == p) c.dead = true;
    if (h.empty()) return 1;
    int pub;
    if (amx_FindPublic(amx, h.c_str(), &pub) != AMX_ERR_NONE) { SAY("public \"%s\" not found", h.c_str()); return 0; }
    if (!hooks_ready()) return 0;
    g_calls.push_back({ kind, e, p, pub, every, every, radius, who, tip, {}, false });
    return 1;
}
NATIVE(wr_set_think)
{
    float t = NUMPARAMS >= 3 ? c2f(P(3)) : 0.1f;
    return set_call(amx, (void *)(intptr_t)P(1), K_THINK, P(2), t < 0 ? 0 : t, 0, 0, "");
}
NATIVE(wr_set_touch)
{
    return set_call(amx, (void *)(intptr_t)P(1), K_TOUCH, P(2), 0, NUMPARAMS >= 3 ? c2f(P(3)) : 1.5f, NUMPARAMS >= 4 ? (int)P(4) : 1, "");
}
NATIVE(wr_set_use)
{
    return set_call(amx, (void *)(intptr_t)P(1), K_USE, P(2), 0, NUMPARAMS >= 4 ? c2f(P(4)) : 4.0f, 0,
                    NUMPARAMS >= 3 ? amx_string(amx, P(3)) : "");
}

NATIVE(wr_remove_ent)
{
    void *e = (void *)(intptr_t)P(1);
    if (!ok(e) || e == g_api->Player()) return 0;
    void *pl = g_api->Player();
    void **w = pl ? (void **)WR_PTR(pl, OFS_PLR_WEAPONS) : nullptr;
    for (int i = 0; w && i < 11; ++i) if (w[i] == e) return 0;
    FN(void (WR_THISCALL *)(void *, void *, int, void *), 0x004D0410)((void *)(uintptr_t)G_MSG_SYSTEM, e, 2, nullptr);
    return 1;
}

NATIVE(wr_ent_prop)
{
    void *e = (void *)(intptr_t)P(1);
    char buf[256] = "";
    void *inst = ok(e) ? WR_PTR(e, OFS_ENT_ANIM) : nullptr;
    std::string s = amx_string(amx, P(2)), k = amx_string(amx, P(3));
    int r = inst && FN(int (WR_THISCALL *)(void *, const char *, const char *, char *, int), 0x004CE960)(inst, s.c_str(), k.c_str(), buf, sizeof buf - 1);
    amx_set_string(amx, P(4), r ? buf : "", (int)P(5));
    return r;
}

static bool match(const char *n, const std::string &want)
{
    if (want.empty()) return true;
    if (!n) return false;
    if (want.back() == '*') return !_strnicmp(n, want.c_str(), want.size() - 1);
    return !_stricmp(n, want.c_str());
}
NATIVE(wr_find_in_sphere)
{
    WRML_V3 o, v;
    vec_in(amx, P(1), &o);
    float r = c2f(P(2));
    cell *out = amx_ref(amx, P(3));
    std::string want = NUMPARAMS >= 5 ? amx_string(amx, P(5)) : "";
    bool npcs = NUMPARAMS >= 6 && P(6);
    std::vector<std::pair<float, void *>> f;
    for (void *e = g_api->EntNext(nullptr); e; e = g_api->EntNext(e)) {
        if (!ok(e) || (npcs && g_api->EntTag(e) != TAG_NPC) || !match(g_api->EntClassName(e), want) || !pos_of(e, &v)) continue;
        float d = (v.x - o.x) * (v.x - o.x) + (v.y - o.y) * (v.y - o.y) + (v.z - o.z) * (v.z - o.z);
        if (d <= r * r) f.push_back({ d, e });
    }
    std::sort(f.begin(), f.end());
    int n = std::min((int)f.size(), (int)P(4));
    for (int i = 0; i < n; ++i) out[i] = (cell)(intptr_t)f[(size_t)i].second;
    return n < 0 ? 0 : n;
}

typedef void (WR_FASTCALL *BlastF)(void *, WRML_V3 *, float, float, int, int, void *, unsigned, void *);
NATIVE(wr_radius_damage)
{
    WRML_V3 o;
    vec_in(amx, P(1), &o);
    if (!(GV(uint32_t, G_APPSTATE) & 0x40000u) || IsBadReadPtr((void *)0x00546410, 6) || memcmp((void *)0x00546410, "\x81\xEC\xD0\0\0\0", 6)) return 0;
    void *by = NUMPARAMS < 4 || P(4) ? g_api->Player() : nullptr;
    FN(BlastF, 0x00546410)(by, &o, c2f(P(2)), c2f(P(3)), 4, -1, nullptr, 0xFFFFFFFFu, nullptr);
    return 1;
}

NATIVE(wr_ent_render)
{
    void *e = (void *)(intptr_t)P(1);
    int mode = (int)P(2);
    if (!ok(e)) return 0;
    if (mode <= 0) { look_off(e); return 1; }
    if (!hooks_ready()) return 0;
    auto clamp = [](cell c) { return (uint32_t)(c < 0 ? 0 : c > 255 ? 255 : c); };
    void *inst = WR_PTR(e, OFS_ENT_ANIM), *root = inst ? WR_PTR(inst, A_ROOT) : nullptr;
    if (!root) return 0;
    if (g_look.count(e) && (g_look[e].mode != mode || (g_look[e].alpha < 255 && clamp(P(6)) == 255))) look_off(e);
    Look &l = g_look[e];
    if (l.was.empty()) look_save((uint8_t *)root, l.was);
    l.mode = mode;
    l.p = plugin_of(amx);
    l.rgb = clamp(P(3)) << 16 | clamp(P(4)) << 8 | clamp(P(5));
    l.alpha = (int)clamp(P(6));
    look_apply(e, l);
    return 1;
}

static const struct { const char *name; float size; char up; } FX[] = {
    { "sfx_barrel_expl", 1.5f, 'y' }, { "sfx_rat_expl", 0.3f, 'y' }, { "sfx_cerber_pjl_expl", 0.2f, 'y' },
    { "sfx_gefest_hit", 0.4f, 'y' }, { "sfx_gefest_expl", 1.0f, 'y' }, { "sfx_glad_mace_expl", 0.1f, 'y' },
    { "sfx_medusa_expl", 1.0f, 'y' }, { "sfx_medusa_death", 1.0f, 'y' }, { "sfx_sphinx_pjl_expl", 1.0f, 'y' },
    { "sfx_satir_arrow_land", 0.3f, 'y' }, { "sfx_skel_spear_land", 0.3f, 'y' }, { "sfx_discus_land", 0.13f, 'y' },
    { "sfx_water_splash", 1.3f, 'y' }, { "sfx_water_expl", 0.25f, 'y' }, { "sfx_mcg_hit", 1.0f, 'y' },
    { "sfx_zeus_lgtn", 0.0f, 'z' }, { "sfx_flame", 0.0f, 'y' },
};
NATIVE(wr_effect)
{
    std::string n = amx_string(amx, P(1));
    WRML_V3 o, d = { 0, 1, 0 };
    vec_in(amx, P(2), &o);
    if (NUMPARAMS >= 3) vec_in(amx, P(3), &d);
    float k = NUMPARAMS >= 4 ? c2f(P(4)) : 1.0f, l = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    if (l < 1e-5f) d = { 0, 1, 0 }; else { d.x /= l; d.y /= l; d.z /= l; }
    void *scene = GV(void *, G_SCENE), *sys = GV(void *, G_LEVEL_SYS);
    if (!scene || !sys || !(GV(uint32_t, G_APPSTATE) & 0x40000u)) return 0;
    for (auto &f : FX) {
        if (_stricmp(n.c_str(), f.name)) continue;
        uint8_t cd[0x200] = {};
        float init[8] = { f.size * k };
        char cls[64], tpl[128];
        strcpy(cls, f.name);
        strcpy(tpl, f.name);
        if (!FN(void *(WR_THISCALL *)(void *, const char *), 0x00537230)(sys, tpl)) { SAY("wr_effect: no template \"%s\"", tpl); return 0; }
        FN(VoidF, F_ANIM_CREATE_DATA)(cd);
        WRML_V3 x = { 1, 0, 0 };
        typedef void (WR_THISCALL *LcsF)(void *, const WRML_V3 *, const WRML_V3 *);
        FN(LcsF, f.up == 'z' ? 0x00562870 : 0x00562B50)(cd + 0x12, &o, f.up == 'z' ? &x : &d);
        void *e = FN(void *(WR_FASTCALL *)(void *, char *, char *, void *, void *, int), F_ENT_CREATE)(scene, cls, tpl, cd, f.size > 0 ? init : nullptr, 0);
        return (cell)(intptr_t)e;
    }
    SAY("wr_effect: \"%s\" is not one of the effects that work on their own (see wrents.inc)", n.c_str());
    return 0;
}

NATIVE(wr_change_level)
{
    std::string n = base_name(amx_string(amx, P(1)).c_str()), dir = (const char *)G_SCENE_NAME;
    size_t i = dir.find_last_of("\\/");
    dir = i == std::string::npos ? "..\\scenes\\" : dir.substr(0, i + 1);
    if (n.empty() || n.size() > 60 || !(GV(uint32_t, G_APPSTATE) & 0x40000u) || !g_api->IsSinglePlayer()) return 0;
    if (GetFileAttributesA((dir + n + ".lg").c_str()) == INVALID_FILE_ATTRIBUTES) { SAY("wr_change_level: no level \"%s\" in %s", n.c_str(), dir.c_str()); return 0; }
    static uint8_t m[0x154];
    memset(m, 0, sizeof m);
    m[1] = 0x40;
    m[2] = 0x54; m[3] = 0x01;
    strcpy((char *)m + 4, n.c_str());
    WR_I32(m, 0x14C) = NUMPARAMS >= 2 && P(2) ? 1 : 0;
    FN(void (WR_THISCALL *)(void *, int, void *, void *), 0x004D06F0)((void *)(uintptr_t)G_MSG_SYSTEM, 0x4CB, m, nullptr);
    return 1;
}

static const AMX_NATIVE_INFO LIST[] = {
    {"wr_set_think", n_wr_set_think}, {"wr_set_touch", n_wr_set_touch}, {"wr_set_use", n_wr_set_use},
    {"wr_remove_ent", n_wr_remove_ent}, {"wr_ent_prop", n_wr_ent_prop}, {"wr_find_in_sphere", n_wr_find_in_sphere}, {"wr_radius_damage", n_wr_radius_damage},
    {"wr_ent_render", n_wr_ent_render}, {"wr_effect", n_wr_effect}, {"wr_change_level", n_wr_change_level},
    {nullptr, nullptr},
};
int register_ents_natives(AMX *amx) { return amx_Register(amx, LIST, -1); }
