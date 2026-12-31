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
#define H(e) A((cell)(intptr_t)(e))

enum { TAG_NPC = 0x244E5043, TAG_PLAYER = 0x504C5952, TAG_BREAK = 0x24445354, SIGN_ENT = 0x454E5424, SIGN_ACT = 0x454E5449 };
enum { O_SIGN = 0x20, O_LOCKS = 0x30, O_NAME = 0x40, O_PENDING = 0x80 };
enum { VT_SPAWN = 0x00608B28, VT_WAVE = 0x006090A0 };
enum { D_FLAGS = 0xD4, D_OBJ = 0xCC, DL_N = 0xA0, DL_DOM = 0xA4 };
enum { C_LIST = 0x30, C_STATE = 0x80, C_CTRL = 0x84, C_ENT = 0x88, C_DATA = 0x90 };
enum { PL_SKIN = 0x1AB, PL_1F7 = 0x1F7, PL_FLAGS2 = 0x1FB, PL_TEAM = 0x20F, PL_FRAGS = 0x213, PL_DEATHS = 0x217, PL_TREAS = 0x21B, PL_BODYDIR = 0x2E3 };
enum { MF_DEAD = 2, MF_THIRD = 0x100000, MF_TURNS = 0x7000000, APP_LEVEL = 0x40000 };
enum { AI_INACTIVE = 0x10000, AI_DEAD = 0x200000 };

typedef void (WR_THISCALL *VoidF)(void *);
typedef int (WR_THISCALL *IntF)(void *);
typedef void *(WR_THISCALL *GetF)(void *);

static bool in_level() { return (GV(uint32_t, G_APPSTATE) & APP_LEVEL) != 0; }
static uint8_t *me() { return (uint8_t *)g_api->Player(); }
static bool ok(void *e) { return e && g_api->EntIsValid(e); }
static uint8_t *npc(cell c) { void *e = (void *)(intptr_t)c; return ok(e) && g_api->EntTag(e) == TAG_NPC ? (uint8_t *)e : nullptr; }
static bool multi() { void *mp = GV(void *, G_SYS_MP); return mp && WR_I32(mp, 0x28) > 1; }
static std::string name_of(void *a)
{
    const char *s = (const char *)a + O_NAME;
    return std::string(s, strnlen(s, 0x40));
}
static std::string inst_name(void *e)
{
    void *in = WR_PTR(e, OFS_ENT_ANIM);
    const char *s = in ? (const char *)WR_PTR(in, 0x18) : nullptr;
    return s && !IsBadReadPtr(s, 1) ? std::string(s, strnlen(s, 0x40)) : "";
}

struct Hk { const char *fn; void *to; void **orig; int state; };
static bool need(Hk &h)
{
    if (!h.state) {
        h.state = engine_detour(h.fn, h.to, h.orig) ? 1 : -1;
        if (h.state < 0) SAY("%s cannot be hooked (another plugin or mod has it, or this is not 1.2)", h.fn);
    }
    return h.state > 0;
}

static struct { Plugin *turn, *legs, *third, *pose, *rolls; float roll; int legsOn; float dist, up, side; int poseId; float poseLeft; } g_b;
static VoidF o_camera;
static void set_third(uint8_t *p, bool on)
{
    if (on) WR_U32(p, OFS_PLR_MOVEFLAGS) |= MF_THIRD; else WR_U32(p, OFS_PLR_MOVEFLAGS) &= ~(uint32_t)MF_THIRD;
}
static void roll_view()
{
    if (!g_b.rolls) return;
    float *m = (float *)GV(void *, G_CAMERA), s = sinf(g_b.roll), c = cosf(g_b.roll);
    WRML_V3 at = { m[12], m[13], m[14] }, f = { m[8], m[9], m[10] }, r, u;
    r = { m[0] * c + m[4] * s, m[1] * c + m[5] * s, m[2] * c + m[6] * s };
    u = { m[4] * c - m[0] * s, m[5] * c - m[1] * s, m[6] * c - m[2] * s };
    FN(void (WR_THISCALL *)(void *, WRML_V3 *, WRML_V3 *, WRML_V3 *, WRML_V3 *), 0x0056BD00)(m, &at, &u, &r, &f);
}
static void camera_view(void *pl);
static void __fastcall hk_camera(void *pl, void *)
{
    camera_view(pl);
    if (pl == me()) roll_view();
}
static void camera_view(void *pl)
{
    uint8_t *p = (uint8_t *)pl;
    if (p != me()) { o_camera(pl); return; }
    WRML_V3 d = { 0, 0, 0 };
    g_api->EntGetDir(p, &d);
    if (g_b.turn && !(WR_U32(p, OFS_PLR_MOVEFLAGS) & MF_DEAD)) {
        float l = sqrtf(d.x * d.x + d.z * d.z);
        if (l > 1e-4f) { WR_F32(p, PL_BODYDIR) = d.x / l; WR_F32(p, PL_BODYDIR + 4) = 0; WR_F32(p, PL_BODYDIR + 8) = d.z / l; }
        WR_U32(p, OFS_PLR_MOVEFLAGS) &= ~(uint32_t)MF_TURNS;
        WR_U32(p, PL_1F7) &= ~0xF0u;
    }
    if (!g_b.third || (WR_U32(p, OFS_PLR_MOVEFLAGS) & MF_DEAD)) { o_camera(pl); return; }
    set_third(p, false);
    o_camera(pl);
    set_third(p, true);
    void *cam = GV(void *, G_CAMERA);
    float *m = (float *)cam;
    WRML_V3 eye = { m[12], m[13], m[14] }, to, hit;
    float l = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    if (l < 1e-4f) return;
    to.x = eye.x - d.x / l * g_b.dist + m[0] * g_b.side;
    to.y = eye.y - d.y / l * g_b.dist + g_b.up;
    to.z = eye.z - d.z / l * g_b.dist + m[2] * g_b.side;
    void *ent = nullptr;
    if (g_api->Trace(&eye, &to, p, &hit, &ent) && !(ent && g_api->EntTag(ent) == TAG_NPC)) {
        float x = hit.x - eye.x, y = hit.y - eye.y, z = hit.z - eye.z, n = sqrtf(x * x + y * y + z * z), k = n > 0.3f ? (n - 0.3f) / n : 0;
        to = { eye.x + x * k, eye.y + y * k, eye.z + z * k };
    }
    FN(void (WR_THISCALL *)(void *, WRML_V3 *), 0x0056A440)(cam, &to);
}
static void (WR_THISCALL *o_animsync)(void *, uint8_t *);
static void __fastcall hk_animsync(void *body, void *, uint8_t *s)
{
    uint8_t *p = me();
    if (!g_b.pose || !p || WR_PTR(p, OFS_PLR_BODY) != body || (WR_U32(p, OFS_PLR_MOVEFLAGS) & MF_DEAD)) { o_animsync(body, s); return; }
    uint8_t c[0x53];
    memcpy(c, s, sizeof c);
    c[0x4F] = (uint8_t)g_b.poseId;
    o_animsync(body, c);
}
static Hk K_CAMERA = { "plrPLAYER::UpdateCamera", (void *)hk_camera, (void **)&o_camera, 0 };
static Hk K_ANIMSYNC = { "plrPLAYER_MP::ReadAnimSync", (void *)hk_animsync, (void **)&o_animsync, 0 };

static int g_inPick;
static bool pick(Forward f, const std::vector<Arg> &a, int *ret)
{
    if (g_inPick || !any_plugin_has(f)) return false;
    ++g_inPick;
    cell r = forward_all(f, a);
    --g_inPick;
    if (r < PLUGIN_HANDLED) return false;
    *ret = r == PLUGIN_HANDLED;
    return true;
}
static int (WR_THISCALL *o_pwpn)(void *, int, float);
static int (WR_THISCALL *o_pammo)(void *, int, float);
static int (WR_THISCALL *o_pmoney)(void *, float);
static int (WR_THISCALL *o_ptreas)(void *, float);
static int (WR_THISCALL *o_ppower)(void *, int);
static IntF o_pkey;
static int __fastcall hk_pwpn(void *p, void *, int w, float n)  { int r; return pick(FWD_PICK_WEAPON, { A(w), Af(n) }, &r) ? r : o_pwpn(p, w, n); }
static int __fastcall hk_pammo(void *p, void *, int w, float n) { int r; return pick(FWD_PICK_AMMO, { A(w), Af(n) }, &r) ? r : o_pammo(p, w, n); }
static int __fastcall hk_pmoney(void *p, void *, float n)       { int r; return pick(FWD_PICK_MONEY, { Af(n) }, &r) ? r : o_pmoney(p, n); }
static int __fastcall hk_ptreas(void *p, void *, float n)       { int r; return pick(FWD_PICK_TREASURE, { Af(n) }, &r) ? r : o_ptreas(p, n); }
static int __fastcall hk_ppower(void *p, void *, int i)         { int r; return pick(FWD_PICK_POWERUP, { A(i) }, &r) ? r : o_ppower(p, i); }
static int __fastcall hk_pkey(void *p, void *)                  { int r; return pick(FWD_PICK_KEY, {}, &r) ? r : o_pkey(p); }

static std::vector<std::pair<bool, std::string>> g_areas;
static int (WR_THISCALL *o_post)(void *, int, void *, void *, int *);
static int __fastcall hk_post(void *a, void *, int id, void *data, void *from, int *ret)
{
    uint32_t ev = WR_U32(a, O_PENDING) & 0x3FF;
    if (ev && in_level()) {
        std::string n = name_of(a);
        uint32_t vt = WR_U32(a, 0);
        bool wave = vt == VT_SPAWN || vt == VT_WAVE;
        if (any_plugin_has(FWD_SCRIPT_EVENT))
            for (int i = 0; i < 10; ++i)
                if (ev & 1u << i) forward_all(FWD_SCRIPT_EVENT, { As(n), A(1 << i) });
        if (wave && (ev & 1) && any_plugin_has(FWD_WAVE_START)) forward_all(FWD_WAVE_START, { As(n), A(vt == VT_SPAWN ? WR_I32(a, 0x1C4) : 0) });
        if (wave && (ev & 0x20) && any_plugin_has(FWD_WAVE_END)) forward_all(FWD_WAVE_END, { As(n) });
    }
    return o_post(a, id, data, from, ret);
}
static VoidF o_domains;
static void __fastcall hk_domains(void *list, void *)
{
    int n = WR_I32(list, DL_N);
    if (n <= 0 || n > 100 || !in_level()) { o_domains(list); return; }
    bool was[100];
    void **d = (void **)((uint8_t *)list + DL_DOM);
    for (int i = 0; i < n; ++i) was[i] = d[i] && (WR_U32(d[i], D_FLAGS) & 1);
    o_domains(list);
    for (int i = 0; i < n && i < WR_I32(list, DL_N); ++i) {
        if (!d[i]) continue;
        bool now = (WR_U32(d[i], D_FLAGS) & 1) != 0;
        if (now == was[i] || g_areas.size() > 256) continue;
        std::string s = name_of(d[i]);
        void *o = WR_PTR(d[i], D_OBJ);
        if (s.empty() && o && WR_PTR(o, 0x18)) s = (const char *)WR_PTR(o, 0x18);
        g_areas.push_back({ now, s });
    }
}

static VoidF o_cinema;
static bool g_playing;
static std::string g_cut;
static bool cut_skip()
{
    void *c = GV(void *, G_SYS_CINEMA);
    if (!c || !(WR_U32(c, C_STATE) & 1) || !WR_PTR(c, C_CTRL) || !WR_PTR(c, C_DATA)) return false;
    float left = WR_F32(WR_PTR(c, C_DATA), 0x50) * 0.001f - WR_F32(WR_PTR(c, C_CTRL), 0x24);
    if (left < 0.2f) return false;
    FN(void (WR_FASTCALL *)(float), 0x00510D30)(left - 0.1f);
    return true;
}
static void cut_watch(void *c)
{
    bool now = (WR_U32(c, C_STATE) & 1) != 0;
    if (now == g_playing) return;
    g_playing = now;
    if (now) {
        void *e = WR_PTR(c, C_ENT);
        g_cut = e ? name_of(e) : "";
        if (g_cut.empty() && e) g_cut = inst_name(e);
        if (forward_all(FWD_CUT_START, { As(g_cut) }) >= PLUGIN_HANDLED) cut_skip();
    } else forward_all(FWD_CUT_END, { As(g_cut) });
}
static void __fastcall hk_cinema(void *c, void *) { cut_watch(c); o_cinema(c); cut_watch(c); }
static int (WR_THISCALL *o_altar)(void *, void *);
static int __fastcall hk_altar(void *b, void *, void *by)
{
    if ((WR_U32(b, 0x16B) & 4) && forward_all(FWD_ALTAR, { A(WR_I32(b, 0x187)), H(by) }) >= PLUGIN_HANDLED) return 0;
    return o_altar(b, by);
}

static std::vector<std::pair<void *, void *>> g_spotted;
static VoidF o_decide;
static void __fastcall hk_decide(void *n, void *)
{
    void *was = WR_PTR(n, OFS_NPC_ENEMY + 8);
    o_decide(n);
    void *now = WR_PTR(n, OFS_NPC_ENEMY + 8);
    if (now && now != was && g_spotted.size() < 256) g_spotted.push_back({ n, now });
}
static struct { Plugin *p; void *npc; float cur, max; int icon; } g_boss;
static int (WR_THISCALL *o_boss)(void *, float *, float *, int *);
static int __fastcall hk_boss(void *a, void *, float *cur, float *max, int *type)
{
    if (!g_boss.p) return o_boss(a, cur, max, type);
    if (g_boss.npc) {
        if (!ok(g_boss.npc) || (WR_U32(g_boss.npc, OFS_NPC_AIFLAGS) & AI_DEAD)) { g_boss.p = nullptr; return o_boss(a, cur, max, type); }
        g_boss.cur = WR_F32(g_boss.npc, OFS_HEALTH);
        g_boss.max = WR_F32(g_boss.npc, OFS_ENT_MAXHEALTH);
    }
    *max = g_boss.max > 0 ? g_boss.max : 1.0f;
    *cur = std::max(0.0f, std::min(g_boss.cur, *max));
    *type = g_boss.icon;
    return 1;
}
static Hk K_BOSS = { "aiPLANNER::GetBossHealth", (void *)hk_boss, (void **)&o_boss, 0 };

struct Kill { void *killer, *victim; int weapon; };
static std::vector<Kill> g_kills;
static int (WR_THISCALL *o_startdeath)(void *, void *);
static int __fastcall hk_startdeath(void *p, void *, void *m)
{
    if (multi() && m && !(WR_U32(p, OFS_PLR_MOVEFLAGS) & MF_DEAD) && g_kills.size() < 64) {
        void *k = FN(void *(WR_THISCALL *)(void *, unsigned long, int), 0x0050E6B0)(GV(void *, G_SYS_MP), *(uint32_t *)((uint8_t *)m + 6), 0);
        if (k && (k == p || !ok(k) || g_api->EntTag(k) != TAG_PLAYER)) k = nullptr;
        g_kills.push_back({ k, p, *(int *)((uint8_t *)m + 0xB) });
    }
    return o_startdeath(p, m);
}
static int (WR_THISCALL *o_gomsg)(void *, int, void *, void *, int *);
static int __fastcall hk_gomsg(void *go, void *, int id, void *data, void *from, int *ret)
{
    int r = o_gomsg(go, id, data, from, ret);
    if ((id == 1000 || id == 0x3F4) && multi()) world_mp_frame(id);
    return r;
}
static Hk K_GOMSG = { "wrGO_SYSTEM::ProcessMsg", (void *)hk_gomsg, (void **)&o_gomsg, 0 };

static struct { Forward f; Hk h; } HOOKS[] = {
    { FWD_CLIENT_KILL,   { "plrPLAYER_COMMON::StartDeath", (void *)hk_startdeath, (void **)&o_startdeath, 0 } },
    { FWD_PICK_WEAPON,   { "plrPLAYER::PickWeapon", (void *)hk_pwpn, (void **)&o_pwpn, 0 } },
    { FWD_PICK_AMMO,     { "plrPLAYER::PickAmmo", (void *)hk_pammo, (void **)&o_pammo, 0 } },
    { FWD_PICK_KEY,      { "plrPLAYER::PickKey", (void *)hk_pkey, (void **)&o_pkey, 0 } },
    { FWD_PICK_MONEY,    { "plrPLAYER::PickMoney", (void *)hk_pmoney, (void **)&o_pmoney, 0 } },
    { FWD_PICK_TREASURE, { "plrPLAYER::PickTreasure", (void *)hk_ptreas, (void **)&o_ptreas, 0 } },
    { FWD_PICK_POWERUP,  { "plrPLAYER::PickPowerup", (void *)hk_ppower, (void **)&o_ppower, 0 } },
    { FWD_ALTAR,         { "wrsobTRA_BUTTON::Toggle", (void *)hk_altar, (void **)&o_altar, 0 } },
    { FWD_NPC_SPOTTED,   { "aiNPC::DecideEnemy", (void *)hk_decide, (void **)&o_decide, 0 } },
};
static Hk K_POST = { "entIACTIVE_OBJ::PostProcessMsg", (void *)hk_post, (void **)&o_post, 0 };
static Hk K_DOMAINS = { "gsDOMAIN_LIST::Update", (void *)hk_domains, (void **)&o_domains, 0 };
static Hk K_CINEMA = { "cinSYSTEM::ProcessFRAME", (void *)hk_cinema, (void **)&o_cinema, 0 };

void world_plugins_loaded()
{
    for (auto &x : HOOKS) if (!x.h.state && any_plugin_has(x.f)) need(x.h);
    if (!K_POST.state && (any_plugin_has(FWD_SCRIPT_EVENT) || any_plugin_has(FWD_WAVE_START) || any_plugin_has(FWD_WAVE_END))) need(K_POST);
    if (!K_DOMAINS.state && (any_plugin_has(FWD_AREA_ENTER) || any_plugin_has(FWD_AREA_LEAVE))) need(K_DOMAINS);
    if (!K_CINEMA.state && (any_plugin_has(FWD_CUT_START) || any_plugin_has(FWD_CUT_END))) need(K_CINEMA);
}

struct Client { std::string name; int frags, deaths, treas; bool dead; };
static std::map<void *, Client> g_clients;
static bool is_client(void *e)
{
    uint8_t *p = me();
    return g_api->EntTag(e) == TAG_PLAYER && !(p && e == WR_PTR(p, OFS_PLR_BODY));
}
static void clients_frame()
{
    if (!multi() || !in_level()) { g_clients.clear(); return; }
    if (!any_plugin_has(FWD_CLIENT_JOIN) && !any_plugin_has(FWD_CLIENT_LEAVE) && !any_plugin_has(FWD_CLIENT_SPAWN) && !any_plugin_has(FWD_CLIENT_SCORE)) return;
    std::vector<void *> now;
    for (void *e = g_api->EntNext(nullptr); e; e = g_api->EntNext(e)) if (is_client(e)) now.push_back(e);
    std::vector<std::pair<void *, std::string>> gone;
    for (auto i = g_clients.begin(); i != g_clients.end();)
        if (std::find(now.begin(), now.end(), i->first) == now.end()) { gone.push_back({ i->first, i->second.name }); i = g_clients.erase(i); } else ++i;
    for (auto &x : gone) forward_all(FWD_CLIENT_LEAVE, { H(x.first), As(x.second) });
    for (void *e : now) {
        if (!ok(e)) continue;
        Client c = { inst_name(e), WR_I32(e, PL_FRAGS), WR_I32(e, PL_DEATHS), WR_I32(e, PL_TREAS), (WR_U32(e, OFS_PLR_MOVEFLAGS) & MF_DEAD) != 0 };
        auto i = g_clients.find(e);
        if (i == g_clients.end()) {
            if (c.name.empty()) continue;
            g_clients[e] = c;
            forward_all(FWD_CLIENT_JOIN, { H(e), As(c.name) });
            if (!c.dead) forward_all(FWD_CLIENT_SPAWN, { H(e) });
            continue;
        }
        Client w = i->second;
        i->second = c;
        if (w.dead && !c.dead) forward_all(FWD_CLIENT_SPAWN, { H(e) });
        if (w.frags != c.frags || w.treas != c.treas || w.deaths != c.deaths) forward_all(FWD_CLIENT_SCORE, { H(e), A(c.frags), A(c.deaths), A(c.treas) });
    }
}

void world_message(WRML_MsgArgs *a)
{
    if (a->id == 0x3F8) {
        if (!a->data || !a->target || !any_plugin_has(FWD_SCRIPT_COMMAND)) return;
        uint32_t s = WR_U32(a->target, O_SIGN);
        if (s != SIGN_ENT && s != SIGN_ACT) return;
        const char *c = (const char *)a->data + 8;
        if (forward_all(FWD_SCRIPT_COMMAND, { As(name_of(a->target)), As(std::string(c, strnlen(c, 0x40))), A(WR_I32(a->data, 0x48)) }) >= PLUGIN_HANDLED) a->cancel = 1;
    }
}

static int g_wpn = -1, g_was = 0, g_emptyWpn = -1;
static bool g_empty;

void world_frame_pre(float worldDt)
{
    world_plugins_loaded();
    uint8_t *p = me();
    if (p) {
        if (g_b.third && !(WR_U32(p, OFS_PLR_MOVEFLAGS) & MF_DEAD)) set_third(p, true);
        if (g_b.pose && g_b.poseLeft > 0 && (g_b.poseLeft -= worldDt) <= 0) g_b.pose = nullptr;
    }
    if (!g_areas.empty()) {
        std::vector<std::pair<bool, std::string>> v;
        v.swap(g_areas);
        for (auto &x : v) forward_all(x.first ? FWD_AREA_ENTER : FWD_AREA_LEAVE, { As(x.second) });
    }
    if (!g_spotted.empty()) {
        std::vector<std::pair<void *, void *>> v;
        v.swap(g_spotted);
        for (auto &x : v) if (ok(x.first) && ok(x.second)) forward_all(FWD_NPC_SPOTTED, { H(x.first), H(x.second) });
    }
    clients_frame();
    if (!g_kills.empty()) {
        std::vector<Kill> v;
        v.swap(g_kills);
        for (auto &x : v) if (ok(x.victim)) forward_all(FWD_CLIENT_KILL, { H(ok(x.killer) ? x.killer : nullptr), H(x.victim), A(x.weapon) });
    }
}

void world_frame_post()
{
    uint8_t *p = me();
    if (!p || !in_level() || (!any_plugin_has(FWD_WPN_SWITCH) && !any_plugin_has(FWD_WPN_RELOAD) && !any_plugin_has(FWD_WPN_EMPTY))) { g_wpn = -1; return; }
    int w = WR_I32(p, OFS_PLR_CUR_WPN), was = g_wpn;
    void **arr = (void **)WR_PTR(p, OFS_PLR_WEAPONS), *wp = arr && w >= 0 && w < 11 ? arr[w] : nullptr;
    void *in = wp ? WR_PTR(wp, OFS_ENT_ANIM) : nullptr;
    int seq = in ? WR_I32(in, 0xE0) : -1, f = seq == 8 || seq == 9;
    bool reload = f && !g_was, empty = wp && w > 0 && FN(IntF, 0x004180C0)(wp);
    bool ran = empty && !g_empty && g_emptyWpn == w;
    g_wpn = w; g_was = f; g_empty = empty; g_emptyWpn = w;
    if (was >= 0 && was != w) forward_all(FWD_WPN_SWITCH, { A(was), A(w) });
    if (was >= 0 && reload) forward_all(FWD_WPN_RELOAD, { A(w) });
    if (was >= 0 && ran) forward_all(FWD_WPN_EMPTY, { A(w) });
}

void world_level_reset()
{
    g_areas.clear();
    g_spotted.clear();
    g_kills.clear();
    g_boss = {};
    g_b.pose = nullptr;
    g_wpn = -1;
    g_was = 0;
    g_emptyWpn = -1;
}

static void third_off()
{
    g_b.third = nullptr;
    if (uint8_t *p = me()) set_third(p, false);
}
void world_remove_plugin(Plugin *p)
{
    if (g_b.turn == p) g_b.turn = nullptr;
    if (g_b.rolls == p) g_b.rolls = nullptr;
    if (g_b.legs == p) { g_b.legs = nullptr; cfg_force_legs(-1); }
    if (g_b.pose == p) g_b.pose = nullptr;
    if (g_b.third == p) third_off();
    if (g_boss.p == p) g_boss = {};
}

NATIVE(wr_body_turning)
{
    if (P(1)) { g_b.turn = nullptr; return 1; }
    if (!need(K_CAMERA)) return 0;
    g_b.turn = plugin_of(amx);
    return 1;
}
NATIVE(wr_body_legs)
{
    int on = (int)P(1);
    if (!cfg_force_legs(on < 0 ? -1 : on != 0)) return 0;
    g_b.legs = on < 0 ? nullptr : plugin_of(amx);
    return 1;
}
NATIVE(wr_third_person)
{
    if (!P(1)) { third_off(); return 1; }
    if (!need(K_CAMERA)) return 0;
    g_b.third = plugin_of(amx);
    g_b.dist = NUMPARAMS >= 2 ? c2f(P(2)) : 3.0f;
    g_b.up = NUMPARAMS >= 3 ? c2f(P(3)) : 0.4f;
    g_b.side = NUMPARAMS >= 4 ? c2f(P(4)) : 0.0f;
    return 1;
}
NATIVE(wr_camera_roll)
{
    if (!c2f(P(1))) { g_b.rolls = nullptr; return 1; }
    if (!need(K_CAMERA)) return 0;
    g_b.rolls = plugin_of(amx);
    g_b.roll = c2f(P(1)) * 0.01745329f;
    return 1;
}
NATIVE(wr_is_third_person) { return g_b.third != nullptr; }
NATIVE(wr_body) { uint8_t *p = me(); return p ? (cell)(intptr_t)WR_PTR(p, OFS_PLR_BODY) : 0; }
NATIVE(wr_set_skin)
{
    uint8_t *p = me();
    if (!p || P(1) < 0 || P(1) > 5 || !WR_PTR(p, OFS_PLR_BODY) || !in_level()) return 0;
    FN(void (WR_THISCALL *)(void *, int), 0x00425890)(p, (int)P(1));
    return 1;
}
NATIVE(wr_get_skin) { uint8_t *p = me(); return p ? WR_I32(p, PL_SKIN) : -1; }
NATIVE(wr_body_pose)
{
    if (P(1) < 0) { g_b.pose = nullptr; return 1; }
    if (P(1) > 0x76 || !need(K_ANIMSYNC)) return 0;
    g_b.pose = plugin_of(amx);
    g_b.poseId = (int)P(1);
    g_b.poseLeft = NUMPARAMS >= 2 ? c2f(P(2)) : 0.0f;
    return 1;
}

static bool next_active(void *&a)
{
    do a = a ? FN(GetF, 0x005089D0)(a) : FN(GetF, 0x004D09D0)((void *)(uintptr_t)G_MSG_SYSTEM);
    while (a && WR_U32(a, O_SIGN) != SIGN_ENT && WR_U32(a, O_SIGN) != SIGN_ACT);
    return a != nullptr;
}
static int find_active(std::string n, void **first)
{
    bool pre = !n.empty() && n.back() == '*';
    if (pre) n.pop_back();
    int c = 0;
    if (n.empty()) return 0;
    for (void *a = nullptr; next_active(a);) {
        const char *s = (const char *)a + O_NAME;
        if (pre ? !_strnicmp(s, n.c_str(), n.size()) : !_stricmp(s, n.c_str())) if (!c++ && first) *first = a;
    }
    return c;
}
NATIVE(wr_script_run)
{
    std::string o = amx_string(amx, P(1)), c = amx_string(amx, P(2)), t = NUMPARAMS >= 5 ? amx_string(amx, P(5)) : "";
    if (!in_level() || o.empty() || o.size() > 63 || c.empty() || c.size() > 63 || t.size() > 63) return 0;
    int n = find_active(o, nullptr);
    if (!n) return 0;
    if (n > 46) { SAY("wr_script_run: %d objects are called \"%s\", the game takes 46 at most", n, o.c_str()); return 0; }
    uint8_t d[0xBC] = {};
    char names[1][0x40] = {};
    d[1] = 0x40;
    d[2] = 0xA0;
    bool pre = o.back() == '*';
    if (pre) { o.pop_back(); WR_U32(d, 4) = 0x20000000; }
    strcpy(names[0], o.c_str());
    strcpy((char *)d + 8, c.c_str());
    WR_I32(d, 0x48) = NUMPARAMS >= 3 ? (int)P(3) : 0;
    WR_F32(d, 0x50) = NUMPARAMS >= 4 ? c2f(P(4)) : 0.0f;
    WR_I32(d, 0x58) = WR_I32(d, 0x48) != 0;
    strcpy((char *)d + 0x60, t.c_str());
    WR_I32(d, 0xA0) = 1;
    *(void **)(d + 0xA4) = names;
    WR_F32(d, 0xA8) = NUMPARAMS >= 6 ? c2f(P(6)) : 0.0f;
    WR_I32(d, 0xAC) = WR_I32(d, 0xB0) = WR_I32(d, 0xB8) = -1;
    WR_I32(d, 0xB4) = 1;
    FN(void (WR_FASTCALL *)(void *, void *), 0x0050B150)(d, nullptr);
    return n;
}
NATIVE(wr_script_find)
{
    return in_level() ? find_active(amx_string(amx, P(1)), nullptr) : 0;
}
NATIVE(wr_script_locks)
{
    void *a = nullptr;
    return in_level() && find_active(amx_string(amx, P(1)), &a) ? WR_I32(a, O_LOCKS) : -1;
}
NATIVE(wr_script_name)
{
    int i = (int)P(1);
    if (!in_level() || i < 0) return 0;
    for (void *a = nullptr; next_active(a);) {
        if (!*((const char *)a + O_NAME)) continue;
        if (i--) continue;
        amx_set_string(amx, P(2), name_of(a), (int)P(3));
        return 1;
    }
    return 0;
}

static void *cut_find(const std::string &n)
{
    uint8_t *c = GV(uint8_t *, G_SYS_CINEMA);
    if (!c || !in_level() || !g_api->IsSinglePlayer()) return nullptr;
    for (int i = 0; i < 20 && i < WR_I32(c, 0x2C); ++i) {
        void *e = ((void **)(c + C_LIST))[i];
        if (e && (n.empty() || !_stricmp(name_of(e).c_str(), n.c_str()) || !_stricmp(inst_name(e).c_str(), n.c_str()))) return e;
    }
    return nullptr;
}
NATIVE(wr_cutscene_play)
{
    void *e = cut_find(NUMPARAMS >= 1 ? amx_string(amx, P(1)) : "");
    uint8_t *c = GV(uint8_t *, G_SYS_CINEMA);
    if (!e || (WR_U32(c, C_STATE) & 5) != 4) return 0;
    WR_I32(e, O_LOCKS) = 0;
    return 1;
}
NATIVE(wr_cutscene_skip) { return cut_skip(); }
NATIVE(wr_cutscene_name)
{
    uint8_t *c = GV(uint8_t *, G_SYS_CINEMA);
    if (!c || !in_level() || P(1) < 0 || P(1) >= 20 || P(1) >= WR_I32(c, 0x2C)) return 0;
    void *e = ((void **)(c + C_LIST))[P(1)];
    if (!e) return 0;
    std::string n = name_of(e);
    amx_set_string(amx, P(2), n.empty() ? inst_name(e) : n, (int)P(3));
    return 1;
}
NATIVE(wr_cutscene_playing) { void *c = GV(void *, G_SYS_CINEMA); return c && (WR_U32(c, C_STATE) & 1); }

NATIVE(wr_npc_wake)
{
    uint8_t *n = npc(P(1));
    if (!n || (WR_U32(n, OFS_NPC_AIFLAGS) & AI_DEAD)) return 0;
    WR_I32(n, O_LOCKS) = 0;
    return FN(int (WR_THISCALL *)(void *, int), 0x0054F190)(n, 1);
}
NATIVE(wr_npc_sleep)
{
    uint8_t *n = npc(P(1));
    if (!n || (WR_U32(n, OFS_NPC_AIFLAGS) & AI_DEAD)) return 0;
    if (WR_I32(n, O_LOCKS) < 1) WR_I32(n, O_LOCKS) = 1;
    if (!(WR_U32(n, OFS_NPC_AIFLAGS) & AI_INACTIVE)) FN(VoidF, 0x0054F1F0)(n);
    return 1;
}
NATIVE(wr_npc_awake) { uint8_t *n = npc(P(1)); return n && !(WR_U32(n, OFS_NPC_AIFLAGS) & (AI_INACTIVE | AI_DEAD)); }
NATIVE(wr_npc_push)
{
    uint8_t *n = npc(P(1));
    cell *c = amx_ref(amx, P(2));
    if (!n || !c || (WR_U32(n, OFS_NPC_AIFLAGS) & AI_DEAD)) return 0;
    WRML_V3 v = { c2f(c[0]), c2f(c[1]), c2f(c[2]) };
    FN(void (WR_THISCALL *)(void *, WRML_V3 *), 0x0054E850)(n, &v);
    return 1;
}
NATIVE(wr_boss_bar)
{
    uint8_t *n = npc(P(1));
    if (!P(1)) { g_boss = {}; return 1; }
    if (!n || !need(K_BOSS)) return 0;
    g_boss = { plugin_of(amx), n, 0, 1, NUMPARAMS >= 2 ? (int)P(2) : 0x11 };
    return 1;
}
NATIVE(wr_boss_bar_set)
{
    if (!need(K_BOSS)) return 0;
    g_boss = { plugin_of(amx), nullptr, c2f(P(1)), c2f(P(2)), NUMPARAMS >= 3 ? (int)P(3) : 0x11 };
    return 1;
}
NATIVE(wr_break)
{
    void *e = (void *)(intptr_t)P(1);
    if (!ok(e) || g_api->EntTag(e) != TAG_BREAK || !in_level()) return 0;
    FN(void (WR_THISCALL *)(void *, int), 0x00554570)(e, 0);
    return 1;
}
NATIVE(wr_is_breakable) { void *e = (void *)(intptr_t)P(1); return ok(e) && g_api->EntTag(e) == TAG_BREAK; }

NATIVE(wr_is_multiplayer) { return multi(); }
NATIVE(wr_allow_multiplayer)
{
    if (!need(K_GOMSG)) return 0;
    plugin_of(amx)->mp = true;
    return 1;
}
static void *client(cell c) { void *e = (void *)(intptr_t)c; return ok(e) && is_client(e) ? e : nullptr; }
NATIVE(wr_clients)
{
    cell *o = amx_ref(amx, P(1));
    int n = 0;
    if (!o || !in_level()) return 0;
    for (void *e = g_api->EntNext(nullptr); e && n < P(2); e = g_api->EntNext(e)) if (is_client(e)) o[n++] = (cell)(intptr_t)e;
    return n;
}
NATIVE(wr_client_name)
{
    void *e = client(P(1));
    if (!e) return 0;
    amx_set_string(amx, P(2), inst_name(e), (int)P(3));
    return 1;
}
NATIVE(wr_client_stats)
{
    void *e = client(P(1));
    static const int O[] = { PL_FRAGS, PL_DEATHS, PL_TREAS, PL_TEAM };
    if (!e) return 0;
    for (int i = 0; i < 4 && i + 2 <= NUMPARAMS; ++i) if (cell *o = amx_ref(amx, P(i + 2))) *o = WR_I32(e, O[i]);
    return 1;
}

static const AMX_NATIVE_INFO LIST[] = {
    {"wr_body_turning", n_wr_body_turning}, {"wr_body_legs", n_wr_body_legs}, {"wr_third_person", n_wr_third_person},
    {"wr_is_third_person", n_wr_is_third_person}, {"wr_body", n_wr_body}, {"wr_set_skin", n_wr_set_skin},
    {"wr_get_skin", n_wr_get_skin}, {"wr_camera_roll", n_wr_camera_roll}, {"wr_body_pose", n_wr_body_pose},
    {"wr_script_run", n_wr_script_run}, {"wr_script_find", n_wr_script_find}, {"wr_script_locks", n_wr_script_locks}, {"wr_script_name", n_wr_script_name},
    {"wr_cutscene_play", n_wr_cutscene_play}, {"wr_cutscene_skip", n_wr_cutscene_skip}, {"wr_cutscene_name", n_wr_cutscene_name},
    {"wr_cutscene_playing", n_wr_cutscene_playing},
    {"wr_npc_wake", n_wr_npc_wake}, {"wr_npc_sleep", n_wr_npc_sleep}, {"wr_npc_awake", n_wr_npc_awake}, {"wr_npc_push", n_wr_npc_push},
    {"wr_boss_bar", n_wr_boss_bar}, {"wr_boss_bar_set", n_wr_boss_bar_set}, {"wr_break", n_wr_break}, {"wr_is_breakable", n_wr_is_breakable},
    {"wr_is_multiplayer", n_wr_is_multiplayer}, {"wr_allow_multiplayer", n_wr_allow_multiplayer}, {"wr_clients", n_wr_clients}, {"wr_client_name", n_wr_client_name}, {"wr_client_stats", n_wr_client_stats},
    {nullptr, nullptr},
};
int register_world_natives(AMX *amx) { return amx_Register(amx, LIST, -1); }
