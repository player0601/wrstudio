#include "wrml_internal.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

#define GV(T, a) (*(T *)(uintptr_t)(a))

typedef struct { const char *key, *label; uint32_t vt; } DomKind;
static const DomKind KINDS[] = {
    { "dom_vis",    "Visibility portal",   VT_DOM_VIS },
    { "dom_snd",    "Ambient sound",       VT_DOM_SND },
    { "dom_mus",    "Music tempo",         VT_DOM_MUS },
    { "dom_msg",    "On-screen message",   VT_DOM_MSG },
    { "dom_secret", "Secret",              VT_DOM_SECRET },
    { "dom_act",    "Action trigger",      VT_DOM_ACT },
    { "dom_ai",     "Enemy spawner",       VT_DOM_AI },
    { "dom_arena",  "Arena encounter",     VT_DOM_ARENA },
    { "dom_clean",  "Cleanup volume",      VT_DOM_CLEAN },
    { "dom_kill",   "Kill volume",         VT_DOM_KILL },
    { "dom_tpt",    "Teleport",            VT_DOM_TPT },
};
#define NKINDS ((int)(sizeof KINDS / sizeof KINDS[0]))

#ifdef WRML_SELFTEST
void *wrml_st_dom_lists[NKINDS];
#endif

int wrml_dom_kinds(void) { return NKINDS; }

const char *wrml_dom_kind(int k, const char **label)
{
    if (k < 0 || k >= NKINDS) { if (label) *label = ""; return ""; }
    if (label) *label = KINDS[k].label;
    return KINDS[k].key;
}

static uint8_t *dom_list(int k)
{
    void *p = NULL;
    if (k < 0 || k >= NKINDS) return NULL;
#ifdef WRML_SELFTEST
    if (wrml_st_dom_lists[k]) p = wrml_st_dom_lists[k]; else
#endif
    switch (k) {
    case 0: p = GV(void *, G_SYS_VIS); break;
    case 1: case 2: {
        void *s = GV(void *, G_SYS_SOUND);
        p = s ? WR_PTR(s, k == 1 ? 0x28 : 0x2C) : NULL;
        break;
    }
    case 3: p = GV(void *, G_DOM_MSG); break;
    case 4: p = GV(void *, G_DOM_SECRET); break;
    case 5: p = GV(void *, G_DOM_ACT); break;
    case 6: p = GV(void *, G_DOM_SPAWN); break;
    case 7: p = GV(void *, G_DOM_ARENA); break;
    case 8: p = GV(void *, G_DOM_CLEAN); break;
    case 9: p = GV(void *, G_DOM_KILL); break;
    case 10: p = GV(void *, G_DOM_TPT); break;
    }
    if (!p || (uint32_t)(uintptr_t)WR_PTR(p, 0) != KINDS[k].vt) return NULL;
    int n = WR_I32(p, 0x9C);
    return (n >= 0 && n <= 100) ? (uint8_t *)p : NULL;
}

int wrml_dom_count(int k)
{
    uint8_t *l = dom_list(k);
    return l ? WR_I32(l, 0x9C) : 0;
}

static uint8_t *dom_get(int k, int i)
{
    uint8_t *l = dom_list(k);
    if (!l || i < 0 || i >= WR_I32(l, 0x9C)) return NULL;
    return (uint8_t *)WR_PTR(l, 0xA0 + 4 * i);
}

int wrml_dom_info(int k, int i, const char **name, WRML_V3 *mins, WRML_V3 *maxs)
{
    uint8_t *d = dom_get(k, i);
    if (name) *name = "";
    if (!d) return 0;
    void *obj = WR_PTR(d, 0xC8);
    const char *n = obj ? (const char *)WR_PTR(obj, 0x18) : NULL;
    if (name) *name = n ? n : "";
    const float *lo = (const float *)(d + 0x94 + 0x18), *hi = (const float *)(d + 0x94 + 0x24);
    WRML_V3 a = { lo[0], lo[1], lo[2] }, b = { hi[0], hi[1], hi[2] };
    if (!(a.x <= b.x && a.y <= b.y && a.z <= b.z) || b.x - a.x > 1e5f) {

        WRML_V3 c = { 0, 0, 0 };
        if (obj) ((void (WR_THISCALL *)(void *, WRML_V3 *))(uintptr_t)F_OBJ_GET_CENTER)(obj, &c);
        a = b = c;
    }
    if (mins) *mins = a;
    if (maxs) *maxs = b;
    return 1 | ((WR_U32(d, 0xD0) & 1u) ? 2 : 0);
}

int wrml_dom_point(int k, int i, int j, float *x, float *z)
{
    uint8_t *d = dom_get(k, i);
    if (!d) return 0;
    const int tris = WR_I32(d, 0x94 + 4);
    const float *pts = (const float *)WR_PTR(d, 0x94 + 0x30);
    if (j < 0 || tris <= 0 || tris > 4096 || j >= tris * 3 || !pts) return 0;
    if (x) *x = pts[j * 2];
    if (z) *z = pts[j * 2 + 1];
    return tris * 3;
}

static int domains_inside(char *out, int n)
{
    int len = 0, count = 0;
    out[0] = 0;
    for (int k = 0; k < NKINDS; ++k)
        for (int i = 0, c = wrml_dom_count(k); i < c; ++i) {
            const char *nm;
            if (wrml_dom_info(k, i, &nm, NULL, NULL) & 2) {
                int w = snprintf(out + len, (size_t)(n - len), "%s%s", count ? ", " : "", nm[0] ? nm : KINDS[k].key);
                if (w > 0 && len + w < n) len += w;
                ++count;
            }
        }
    return count;
}

typedef void (WR_THISCALL *XformFn)(void *, const WRML_V3 *, WRML_V3 *);
typedef void (WR_THISCALL *ProjFn)(void *, const WRML_V3 *, float *);

int wrml_world_to_screen(const WRML_V3 *p, float *sx, float *sy)
{
    void *cam = GV(void *, G_CAMERA);
    if (!cam || !p) return 0;
    WRML_V3 c;
    ((XformFn)(uintptr_t)F_CAM_XFORM_POINT)(cam, p, &c);
    if (c.z <= 0.05f) return 0;
    float q[2];
    ((ProjFn)(uintptr_t)F_CAM_PROJ_POINT)(cam, &c, q);
    if (sx) *sx = (q[0] - WR_F32(cam, 0x12C)) * WR_F32(cam, 0x158) + WR_F32(cam, 0x13C);
    if (sy) *sy = (WR_F32(cam, 0x138) + WR_F32(cam, 0x130) - q[1]) * WR_F32(cam, 0x15C) + WR_F32(cam, 0x140);
    return 1;
}

#define MAX_TRACK 2048
#define MAX_EVENTS 48
typedef struct { int type; float t; char cls[40]; WRML_V3 pos; } SpawnEv;
static uintptr_t g_prev[MAX_TRACK], g_cur[MAX_TRACK];
static int g_nprev = -1;
static SpawnEv g_ev[MAX_EVENTS];
static int g_nev, g_evHead;
static float g_clock;
static int g_trackUntil;

static int cmp_up(const void *a, const void *b)
{
    uintptr_t x = *(const uintptr_t *)a, y = *(const uintptr_t *)b;
    return x < y ? -1 : x > y;
}

static void add_event(int type, void *e)
{
    SpawnEv *v = &g_ev[g_evHead];
    g_evHead = (g_evHead + 1) % MAX_EVENTS;
    if (g_nev < MAX_EVENTS) ++g_nev;
    v->type = type;
    v->t = g_clock;
    snprintf(v->cls, sizeof v->cls, "%s", wrml_ent_class(e));
    memset(&v->pos, 0, sizeof v->pos);
    wrml_ent_get_pos(e, &v->pos);
}

static struct { uintptr_t e; char cls[40]; WRML_V3 pos; } g_info[MAX_TRACK];

static void track_frame(void)
{
    int n = 0;
    for (void *p = wrml_ent_next(NULL); p && n < MAX_TRACK; p = wrml_ent_next(p)) g_cur[n++] = (uintptr_t)p;
    qsort(g_cur, (size_t)n, sizeof g_cur[0], cmp_up);
    if (g_nprev >= 0) {
        int i = 0, j = 0;
        while (i < g_nprev || j < n) {
            if (j >= n || (i < g_nprev && g_prev[i] < g_cur[j])) {
                SpawnEv *v = &g_ev[g_evHead];
                g_evHead = (g_evHead + 1) % MAX_EVENTS;
                if (g_nev < MAX_EVENTS) ++g_nev;
                v->type = -1; v->t = g_clock;
                snprintf(v->cls, sizeof v->cls, "%s", g_info[i].cls);
                v->pos = g_info[i].pos;
                ++i;
            } else if (i >= g_nprev || g_cur[j] < g_prev[i]) {
                add_event(1, (void *)g_cur[j]);
                ++j;
            } else { ++i; ++j; }
        }
    }
    for (int k = 0; k < n; ++k) {
        g_prev[k] = g_cur[k];
        g_info[k].e = g_cur[k];
        snprintf(g_info[k].cls, sizeof g_info[k].cls, "%s", wrml_ent_class((void *)g_cur[k]));
        memset(&g_info[k].pos, 0, sizeof g_info[k].pos);
        wrml_ent_get_pos((void *)g_cur[k], &g_info[k].pos);
    }
    g_nprev = n;
}

int wrml_dbg_event(int i, const char **cls, WRML_V3 *pos, float *age)
{
    g_trackUntil = wrml_frame_number() + 120;
    if (i < 0 || i >= g_nev) return 0;
    const SpawnEv *v = &g_ev[(g_evHead - 1 - i + MAX_EVENTS * 2) % MAX_EVENTS];
    if (cls) *cls = v->cls;
    if (pos) *pos = v->pos;
    if (age) *age = g_clock - v->t;
    return v->type;
}

extern int wrml_models_count(void);

static int ent_count(void)
{
    int n = 0;
    for (void *p = wrml_ent_next(NULL); p && n < 100000; p = wrml_ent_next(p)) ++n;
    return n;
}

static int chn_count(void)
{
    void *s = GV(void *, G_SYS_SOUND);
    uint8_t *list = s ? (uint8_t *)WR_PTR(s, 0x30) : NULL;
    if (!list) return 0;
    int n = WR_I32(list, 0x08), used = 0;
    void **c = (void **)WR_PTR(list, 0x0C);
    for (int i = 0; c && i < n && i < 4096; ++i) if (c[i]) ++used;
    return used;
}

static float g_fps, g_frameMs;

float wrml_engine_stat(int which)
{
    switch (which) {
    case 0: return (float)ent_count();
    case 1: return (float)chn_count();
    case 2: return (float)wrml_models_count();
    case 3: return (float)GV(int, G_ENT_CLASS_COUNT);
    case 4: return g_fps;
    case 5: return g_frameMs;
    case 6: { int n = 0; for (int k = 0; k < NKINDS; ++k) n += wrml_dom_count(k); return (float)n; }
    }
    return 0.0f;
}

const char *wrml_level_name(void)
{
    const char *n = (const char *)(uintptr_t)G_SCENE_NAME;
    return n[0] ? n : "";
}

static int g_cvLive, g_cvRate;
static float g_liveTimer, g_cmdTimer;
static LARGE_INTEGER g_qpf, g_last;
static int g_framesSince;
static float g_fpsTimer;
static unsigned g_seq;

static void live_path(char *out, size_t n, const char *file)
{
    snprintf(out, n, "%s\\%s", wrml_game_dir(), file);
}

static void write_snapshot(void)
{
    char path[MAX_PATH], tmp[MAX_PATH];
    live_path(path, sizeof path, "wrml_live.txt");
    live_path(tmp, sizeof tmp, "wrml_live.tmp");
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    void *pl = GV(void *, G_PLAYER);
    fprintf(f, "WRML_LIVE 1\n");
    fprintf(f, "seq %u\n", ++g_seq);
    fprintf(f, "time %.3f\n", g_clock);
    fprintf(f, "level %s\n", wrml_level_name());
    fprintf(f, "fps %.1f frame_ms %.2f timescale %.3f\n", g_fps, g_frameMs, GV(float, G_TIME_SCALE));
    if (pl) {
        WRML_V3 p = { 0, 0, 0 };
        wrml_ent_get_pos(pl, &p);
        const float *v = &WR_F32(pl, OFS_PLR_VEL);
        fprintf(f, "player %.3f %.3f %.3f vel %.3f %.3f %.3f health %.1f armor %.1f weapon %d flags %08X floor %.3f\n",
                p.x, p.y, p.z, v[0], v[1], v[2], WR_F32(pl, OFS_HEALTH), WR_F32(pl, OFS_PLR_ARMOR),
                WR_I32(pl, OFS_PLR_CUR_WPN), WR_U32(pl, OFS_PLR_MOVEFLAGS), WR_F32(pl, OFS_PLR_FLOOR_HEIGHT));
        WRML_V3 d = { 0, 0, 1 };
        wrml_ent_get_dir(pl, &d);
        fprintf(f, "facing %.3f %.3f %.3f\n", d.x, d.y, d.z);
    }
    void *cam = GV(void *, G_CAMERA);
    if (cam)
        fprintf(f, "camera %.3f %.3f %.3f dir %.3f %.3f %.3f fov %.1f\n",
                WR_F32(cam, 0x30), WR_F32(cam, 0x34), WR_F32(cam, 0x38),
                WR_F32(cam, 0x20), WR_F32(cam, 0x24), WR_F32(cam, 0x28), WR_F32(cam, OFS_CAM_FOV));
    fprintf(f, "stats entities %d channels %d models %d classes %d\n", ent_count(), chn_count(),
            wrml_models_count(), GV(int, G_ENT_CLASS_COUNT));
    const char *mus = wrml_music_current();
    fprintf(f, "music %s\n", mus ? mus : "");
    char inside[512];
    domains_inside(inside, sizeof inside);
    fprintf(f, "inside %s\n", inside);
    for (int k = 0; k < NKINDS; ++k) {
        int c = wrml_dom_count(k);
        fprintf(f, "domlist %d %s %d %s\n", k, KINDS[k].key, c, KINDS[k].label);
        for (int i = 0; i < c; ++i) {
            const char *nm; WRML_V3 a, b;
            int fl = wrml_dom_info(k, i, &nm, &a, &b);
            if (fl) fprintf(f, "dom %d %d %d %.3f %.3f %.3f %.3f %.3f %.3f %s\n", k, i, (fl & 2) ? 1 : 0,
                            a.x, a.y, a.z, b.x, b.y, b.z, nm);
        }
    }
    int n = 0;
    for (void *e = wrml_ent_next(NULL); e && n < 1500; e = wrml_ent_next(e), ++n) {
        WRML_V3 p = { 0, 0, 0 };
        wrml_ent_get_pos(e, &p);
        const uint32_t tag = wrml_ent_tag(e);
        const int npc = tag == 0x244E5043u;
        const int dead = npc && (WR_U32(e, OFS_NPC_AIFLAGS) & 0x200000u);
        fprintf(f, "ent %08X %s %.3f %.3f %.3f %.1f %d\n", (unsigned)(uintptr_t)e,
                wrml_ent_class(e)[0] ? wrml_ent_class(e) : "?", p.x, p.y, p.z,
                (npc || e == pl) ? WR_F32(e, OFS_HEALTH) : -1.0f, npc ? (dead ? 2 : 1) : 0);
    }
    for (int i = 0; i < g_nev; ++i) {
        const char *cls; WRML_V3 p; float age;
        int t = wrml_dbg_event(i, &cls, &p, &age);
        fprintf(f, "event %c %.2f %s %.3f %.3f %.3f\n", t > 0 ? '+' : '-', age, cls[0] ? cls : "?", p.x, p.y, p.z);
    }
    int lc = wrml_con_line_count();
    for (int i = lc > 24 ? lc - 24 : 0; i < lc; ++i) fprintf(f, "con %s\n", wrml_con_line(i));
    fprintf(f, "end\n");
    fclose(f);
    MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING);
}

static void poll_commands(void)
{
    char path[MAX_PATH], run[MAX_PATH];
    live_path(path, sizeof path, "wrml_cmd.txt");
    if (GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES) return;
    live_path(run, sizeof run, "wrml_cmd.run");
    DeleteFileA(run);
    if (!MoveFileA(path, run)) return;
    FILE *f = fopen(run, "r");
    if (f) {
        char line[512];
        int n = 0;
        while (fgets(line, sizeof line, f) && n < 64) {
            size_t l = strlen(line);
            while (l && (line[l - 1] == '\n' || line[l - 1] == '\r')) line[--l] = 0;
            if (!line[0]) continue;
            wrml_con_print("] %s  (from a tool)", line);
            wrml_exec(line);
            ++n;
        }
        fclose(f);
    }
    DeleteFileA(run);
}

void wrml_debug_frame(void)
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (!g_qpf.QuadPart) { QueryPerformanceFrequency(&g_qpf); g_last = now; }
    float dt = (float)(now.QuadPart - g_last.QuadPart) / (float)(g_qpf.QuadPart ? g_qpf.QuadPart : 1);
    g_last = now;
    if (dt < 0 || dt > 1.0f) dt = 0.0f;
    g_clock += dt;
    ++g_framesSince;
    g_fpsTimer += dt;
    if (g_fpsTimer >= 0.5f) {
        g_fps = g_framesSince / g_fpsTimer;
        g_frameMs = 1000.0f * g_fpsTimer / (float)g_framesSince;
        g_framesSince = 0;
        g_fpsTimer = 0.0f;
    }
    const int live = g_cvLive && wrml_cvar_float(g_cvLive) != 0.0f;
    if (live || wrml_frame_number() < g_trackUntil) track_frame();
    else g_nprev = -1;

    g_cmdTimer += dt;
    if (g_cmdTimer >= 0.2f) { g_cmdTimer = 0.0f; poll_commands(); }
    if (live) {
        g_liveTimer += dt;
        float rate = g_cvRate ? wrml_cvar_float(g_cvRate) : 0.25f;
        if (rate < 0.05f) rate = 0.05f;
        if (g_liveTimer >= rate) { g_liveTimer = 0.0f; write_snapshot(); }
    }
}

void wrml_debug_level_reset(void)
{
    g_nprev = -1;
    g_nev = g_evHead = 0;
}

static int set_player_pos(const WRML_V3 *p)
{
    void *pl = GV(void *, G_PLAYER);
    if (!pl) return 0;
    if (!wrml_ent_set_pos(pl, p)) return 0;
    float *v = &WR_F32(pl, OFS_PLR_VEL);
    v[0] = v[1] = v[2] = 0.0f;
    return 1;
}

static void c_tp(int argc, const char **argv, const char *args, void *u)
{
    if (argc < 4) { wrml_con_print("dbg_tp <x> <y> <z>"); return; }
    WRML_V3 p = { (float)atof(argv[1]), (float)atof(argv[2]), (float)atof(argv[3]) };
    wrml_con_print(set_player_pos(&p) ? "teleported to %.2f %.2f %.2f" : "no player", p.x, p.y, p.z);
}

static int find_domain(const char *a, const char *b, int *k, int *i)
{

    if (b && *b) {
        for (int q = 0; q < NKINDS; ++q)
            if (!_stricmp(a, KINDS[q].key) || (a[0] >= '0' && a[0] <= '9' && atoi(a) == q)) {
                *k = q; *i = atoi(b);
                return *i >= 0 && *i < wrml_dom_count(q);
            }
        return 0;
    }
    for (int q = 0; q < NKINDS; ++q)
        for (int j = 0, c = wrml_dom_count(q); j < c; ++j) {
            const char *nm;
            if (wrml_dom_info(q, j, &nm, NULL, NULL) && !_stricmp(nm, a)) { *k = q; *i = j; return 1; }
        }
    return 0;
}

static void c_tp_dom(int argc, const char **argv, const char *args, void *u)
{
    int k, i;
    if (argc < 2 || !find_domain(argv[1], argc > 2 ? argv[2] : NULL, &k, &i)) {
        wrml_con_print("dbg_tp_dom <kind> <index> | <domain name>   (dbg_domains lists them)");
        return;
    }
    const char *nm; WRML_V3 a, b;
    wrml_dom_info(k, i, &nm, &a, &b);
    WRML_V3 c = { (a.x + b.x) * 0.5f, a.y + 0.5f, (a.z + b.z) * 0.5f };
    if (set_player_pos(&c)) wrml_con_print("teleported into %s (%s %d)", nm, KINDS[k].key, i);
}

static void c_domains(int argc, const char **argv, const char *args, void *u)
{
    const char *only = argc > 1 ? argv[1] : NULL;
    for (int k = 0; k < NKINDS; ++k) {
        if (only && _stricmp(only, KINDS[k].key)) continue;
        int c = wrml_dom_count(k);
        wrml_con_print("%-10s %3d  %s%s", KINDS[k].key, c, KINDS[k].label, dom_list(k) ? "" : "  (not in this level)");
        if (!only) continue;
        for (int i = 0; i < c; ++i) {
            const char *nm; WRML_V3 a, b;
            int fl = wrml_dom_info(k, i, &nm, &a, &b);
            wrml_con_print("  %2d %s %-28s %.1f %.1f %.1f .. %.1f %.1f %.1f", i, (fl & 2) ? "*" : " ", nm,
                           a.x, a.y, a.z, b.x, b.y, b.z);
        }
    }
    char in[512];
    if (domains_inside(in, sizeof in)) wrml_con_print("you are in: %s", in);
}

static void c_where(int argc, const char **argv, const char *args, void *u)
{
    void *pl = GV(void *, G_PLAYER);
    WRML_V3 p = { 0, 0, 0 };
    if (pl) wrml_ent_get_pos(pl, &p);
    char in[512];
    domains_inside(in, sizeof in);
    wrml_con_print("%s  pos %.2f %.2f %.2f  %s%s", wrml_level_name(), p.x, p.y, p.z, in[0] ? "in " : "", in);
}

static void c_ents(int argc, const char **argv, const char *args, void *u)
{

    const char *only = argc > 1 ? argv[1] : NULL;
    struct { char cls[40]; int n; } c[128];
    int nc = 0, total = 0;
    for (void *e = wrml_ent_next(NULL); e; e = wrml_ent_next(e)) {
        const char *cl = wrml_ent_class(e);
        ++total;
        if (only) {
            if (_stricmp(cl, only)) continue;
            WRML_V3 p = { 0, 0, 0 };
            wrml_ent_get_pos(e, &p);
            wrml_con_print("  %08X %s  %.1f %.1f %.1f", (unsigned)(uintptr_t)e, cl, p.x, p.y, p.z);
            continue;
        }
        int i;
        for (i = 0; i < nc && _stricmp(c[i].cls, cl); ++i) {}
        if (i == nc) { if (nc == 128) continue; snprintf(c[nc].cls, 40, "%s", cl[0] ? cl : "?"); c[nc++].n = 0; }
        c[i].n++;
    }
    for (int i = 0; i < nc; ++i) wrml_con_print("  %4d  %s", c[i].n, c[i].cls);
    wrml_con_print("%d entities", total);
}

void wrml_debug_init(void)
{
    g_cvLive = wrml_cvar_register("dbg_live", "0", 0, "write wrml_live.txt for WR Studio / the level editor");
    g_cvRate = wrml_cvar_register("dbg_live_rate", "0.25", 0, "seconds between live snapshots");
    wrml_cmd_register("dbg_tp", c_tp, NULL, "dbg_tp <x> <y> <z> - move the player");
    wrml_cmd_register("dbg_tp_dom", c_tp_dom, NULL, "dbg_tp_dom <kind> <index> | <name> - into a domain");
    wrml_cmd_register("dbg_domains", c_domains, NULL, "dbg_domains [kind] - the level's domains");
    wrml_cmd_register("dbg_where", c_where, NULL, "level, position and the domains you are in");
    wrml_cmd_register("dbg_ents", c_ents, NULL, "dbg_ents [class] - entities per class");
}
