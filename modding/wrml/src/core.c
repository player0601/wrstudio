 
#include "wrml_internal.h"
#include <math.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>

#define GV(T, a) (*(T *)(uintptr_t)(a))

int wrml_enabled;

static char g_gameDir[MAX_PATH];
static char g_modsDir[MAX_PATH];
static char g_gameBuild[64];
static FILE *g_log;
static int  g_modsLoaded;

 
void wrml_log(const char *mod, const char *fmt, ...)
{
    if (!g_log) return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    fprintf(g_log, "%02d:%02d:%02d.%03d [%s] ", t.wHour, t.wMinute, t.wSecond,
            t.wMilliseconds, mod ? mod : "?");
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    va_end(ap);
    fputc('\n', g_log);
    fflush(g_log);
}

 
static void *game_player(void) { return GV(void *, G_PLAYER); }

static int game_is_sp(void)
{
    void *mp = GV(void *, G_SYS_MP);
    return mp && WR_I32(mp, 0x28) == 1 && !(GV(uint32_t, G_APPSTATE) & 0x20000u);
}

static int game_menu_open(void)
{
    void *ui = GV(void *, G_UI_SYSTEM);
    return ui && WR_F32(ui, OFS_UI_SAVED_SCALE) != 0.0f;
}

static int game_running(void)
{
    uint32_t s = GV(uint32_t, G_APPSTATE);
    return (s & 0x40000u) && !(s & 0x400000u);
}

extern int wrml_con_is_open(void);

static int game_gameplay_active(void)
{
    void *p = game_player();
    if (!p || !game_is_sp() || !game_running() || game_menu_open() || wrml_con_is_open()) return 0;
     
    if (GV(uint32_t, G_APPSTATE) & 0x1800u) return 0;
    if (WR_U32(p, OFS_PLR_MOVEFLAGS) & 0x400002u) return 0;    
    void *cin = GV(void *, G_SYS_CINEMA);
    if (cin && (*((uint8_t *)cin + 0x80) & 1)) return 0;
    return 1;
}

typedef void (WR_THISCALL *ShowMsgFn)(void *, const wchar_t *, float, int);
static void game_show_message(const wchar_t *text, float seconds)
{
    void *ui = GV(void *, G_UI_SYSTEM);
    if (!ui || !text) return;
    ShowMsgFn fn = (ShowMsgFn)((void **)WR_PTR(ui, 0))[8];    
    fn(ui, text, seconds, 0);
}

typedef void *(WR_THISCALL *TxmAddFn)(void *, const char *, int, int);
static void *game_load_texture(const char *name)
{
    void *mgr = GV(void *, G_TXM_MANAGER);
    if (!mgr || !name || !*name) return NULL;
    return ((TxmAddFn)(uintptr_t)F_TXM_ADD)(mgr, name, 0, -1);
}

typedef void (WR_THISCALL *TintFn)(void *, uint32_t);
static void game_screen_tint(uint32_t argb)
{
    void *r = GV(void *, G_SYS_RENDER);
    if (r) ((TintFn)(uintptr_t)F_SET_COLOR_FULLSCR)(r, argb);
}

 
typedef struct { WRML_Handler fn; void *user; } Sub;
#define MAX_SUBS 32
static Sub g_subs[WRML_EV_COUNT][MAX_SUBS];
static int g_nsubs[WRML_EV_COUNT];

static int api_subscribe(int ev, WRML_Handler fn, void *user)
{
    if (ev <= 0 || ev >= WRML_EV_COUNT || !fn || g_nsubs[ev] >= MAX_SUBS) return 0;
    g_subs[ev][g_nsubs[ev]].fn = fn;
    g_subs[ev][g_nsubs[ev]].user = user;
    g_nsubs[ev]++;
    return 1;
}

static void fire(int ev, void *args)
{
    for (int i = 0; i < g_nsubs[ev]; ++i)
        g_subs[ev][i].fn(ev, args, g_subs[ev][i].user);
}

void wrml_fire(int ev, void *args) { if (ev > 0 && ev < WRML_EV_COUNT) fire(ev, args); }
int  wrml_event_count(int ev)      { return (ev > 0 && ev < WRML_EV_COUNT) ? g_nsubs[ev] : 0; }
const char *wrml_game_dir(void)    { return g_gameDir; }

static int g_frame;
int wrml_frame_number(void) { return g_frame; }

 
static wrDirector g_dir;
static float g_realDt, g_worldDt, g_playerDt;
static int   g_swap;

static int   api_new_token(void)                  { return dir_new_token(&g_dir); }
static void  api_req_world(int t, float s)        { dir_request_world(&g_dir, t, s); }
int  wrml_dir_token(void)                        { return dir_new_token(&g_dir); }
void wrml_dir_world(int t, float s)              { dir_request_world(&g_dir, t, s); }
void wrml_dir_player(int t, float s)             { dir_request_player(&g_dir, t, s); }
static void  api_req_player(int t, float s)       { dir_request_player(&g_dir, t, s); }
static float api_world_scale(void)                { return GV(float, G_TIME_SCALE); }
static float api_real_dt(void)                    { return g_realDt; }

static float vanilla_base(void)
{
    void *p = game_player();
    if (p && WR_I32(p, OFS_PLR_POWERUPS + 2 * 8) == 2) return C_POWERUP_SLOWMO;
    return 1.0f;
}

static void director_apply(void)
{
    if (!game_running() || game_menu_open()) return;
    float out;
    if (dir_decide(&g_dir, GV(float, G_TIME_SCALE), vanilla_base(), &out))
        GV(float, G_TIME_SCALE) = out;       
}

 
static float player_clock_now(float *worldDtOut)
{
    float elapsed = GV(float, G_ELAPSED);
    if (worldDtOut) *worldDtOut = elapsed;
    if (game_menu_open()) return elapsed;
    return dir_player_dt(&g_dir, dir_real_dt(elapsed, GV(float, G_TIME_SCALE)), elapsed);
}

 
typedef void (WR_THISCALL *PhysFn)(void *);
static PhysFn o_phys_math, o_phys_drift;
static int g_pjlFreeze;

int wrml_world_stopped(void)
{
    return game_is_sp() && dir_world_request(&g_dir) <= WR_DIR_MIN_SCALE * 2.0f;
}
static int phys_held(void) { return (g_pjlFreeze || wrml_world_stopped()) && !game_menu_open(); }
static void WR_THISCALL hk_phys_math(void *m)  { if (!phys_held()) o_phys_math(m); }
static void WR_THISCALL hk_phys_drift(void *m) { if (!phys_held()) o_phys_drift(m); }
static int api_freeze_projectiles(int on) { if (on >= 0) g_pjlFreeze = on ? 1 : 0; return g_pjlFreeze | (wrml_world_stopped() << 1); }

 
static void (WR_THISCALL *o_plrmp_frame)(void *);
static void WR_THISCALL hk_plrmp_frame(void *self)
{
    void *p = game_player();
     
    if (!p || g_swap || !game_is_sp() || WR_PTR(p, 0x377) != self) { o_plrmp_frame(self); return; }
    float w;
    const float pd = player_clock_now(&w);
    if (pd == w) { o_plrmp_frame(self); return; }
    GV(float, G_ELAPSED) = pd;
    o_plrmp_frame(self);
    GV(float, G_ELAPSED) = w;
}

 
#define NKEYS (256 + 7)           
static uint8_t g_kcur[NKEYS], g_kprev[NKEYS];

static const uint8_t *game_kbstate(void)
{
    void *in = GV(void *, G_SYS_INPUT);
    if (!in) return NULL;
    uint8_t *inp = (uint8_t *)WR_PTR(in, 0x3C);
    return inp ? inp + OFS_INP_KBSTATE : NULL;
}

static int we_have_focus(void)
{
    DWORD pid = 0;
    HWND w = GetForegroundWindow();
    if (!w) return 0;
    GetWindowThreadProcessId(w, &pid);
    return pid == GetCurrentProcessId();
}

static int g_wheelSeen, g_eatWheel;
static int api_eat_wheel(int on) { g_eatWheel = on ? 1 : 0; return 1; }
static void actions_update(void);
static void input_update(void)
{
    actions_update();
    memcpy(g_kprev, g_kcur, NKEYS);
    const uint8_t *kb = game_kbstate();
    if (kb) memcpy(g_kcur, kb, 256);
    else    memset(g_kcur, 0, 256);
    static const int vk[5] = { VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2 };
    const int focus = we_have_focus();
    for (int i = 0; i < 5; ++i)
        g_kcur[256 + i] = (focus && (GetAsyncKeyState(vk[i]) & 0x8000)) ? 0x80 : 0;
     
    g_kcur[261] = g_wheelSeen & 1 ? 0x80 : 0;
    g_kcur[262] = g_wheelSeen & 2 ? 0x80 : 0;
    g_kprev[261] = g_kprev[262] = 0;
    g_wheelSeen = 0;
}

 
#define NACT 64
static uint8_t g_acur[NACT], g_aprev[NACT];
static int api_action_on(int a);
static void actions_update(void)
{
    memcpy(g_aprev, g_acur, NACT);
    for (int a = 0; a < NACT; ++a) g_acur[a] = (uint8_t)api_action_on(a);
}
static int api_action_pressed(int a) { return a >= 0 && a < NACT && g_acur[a] && !g_aprev[a]; }

static int api_key_down(int k)     { return k >= 0 && k < NKEYS && (g_kcur[k] & 0x80); }
static int api_key_pressed(int k)  { return k >= 0 && k < NKEYS && (g_kcur[k] & 0x80) && !(g_kprev[k] & 0x80); }
static int api_key_released(int k) { return k >= 0 && k < NKEYS && !(g_kcur[k] & 0x80) && (g_kprev[k] & 0x80); }

static int api_action_on(int a)
{
    void *in = GV(void *, G_SYS_INPUT);
    if (!in) return 0;
    void *tbl = WR_PTR(in, 0x40);
    if (!tbl) return 0;
    int first = WR_I32(tbl, 8), end = WR_I32(tbl, 0xC);
    if (a < first || a >= end) return 0;
    uint8_t *cmds = (uint8_t *)WR_PTR(tbl, 4);
    return (int)(WR_U32(cmds, (a - first) * 0x9C) & 1u);
}

static const struct { const char *n; int k; } KEYS[] = {
    {"ESC",0x01},{"1",0x02},{"2",0x03},{"3",0x04},{"4",0x05},{"5",0x06},{"6",0x07},
    {"7",0x08},{"8",0x09},{"9",0x0A},{"0",0x0B},{"MINUS",0x0C},{"EQUALS",0x0D},
    {"BACKSPACE",0x0E},{"TAB",0x0F},{"Q",0x10},{"W",0x11},{"E",0x12},{"R",0x13},
    {"T",0x14},{"Y",0x15},{"U",0x16},{"I",0x17},{"O",0x18},{"P",0x19},
    {"LBRACKET",0x1A},{"RBRACKET",0x1B},{"ENTER",0x1C},{"LCTRL",0x1D},{"A",0x1E},
    {"S",0x1F},{"D",0x20},{"F",0x21},{"G",0x22},{"H",0x23},{"J",0x24},{"K",0x25},
    {"L",0x26},{"SEMICOLON",0x27},{"APOSTROPHE",0x28},{"GRAVE",0x29},{"TILDE",0x29},
    {"LSHIFT",0x2A},{"BACKSLASH",0x2B},{"Z",0x2C},{"X",0x2D},{"C",0x2E},{"V",0x2F},
    {"B",0x30},{"N",0x31},{"M",0x32},{"COMMA",0x33},{"PERIOD",0x34},{"SLASH",0x35},
    {"RSHIFT",0x36},{"LALT",0x38},{"SPACE",0x39},{"CAPSLOCK",0x3A},{"F1",0x3B},
    {"F2",0x3C},{"F3",0x3D},{"F4",0x3E},{"F5",0x3F},{"F6",0x40},{"F7",0x41},
    {"F8",0x42},{"F9",0x43},{"F10",0x44},{"F11",0x57},{"F12",0x58},
    {"NUMPAD7",0x47},{"NUMPAD8",0x48},{"NUMPAD9",0x49},{"NUMPAD4",0x4B},
    {"NUMPAD5",0x4C},{"NUMPAD6",0x4D},{"NUMPAD1",0x4F},{"NUMPAD2",0x50},
    {"NUMPAD3",0x51},{"NUMPAD0",0x52},{"RCTRL",0x9D},{"RALT",0xB8},{"HOME",0xC7},
    {"UP",0xC8},{"PGUP",0xC9},{"LEFT",0xCB},{"RIGHT",0xCD},{"END",0xCF},{"DOWN",0xD0},
    {"PGDN",0xD1},{"INSERT",0xD2},{"DELETE",0xD3},
    {"MOUSE1",256},{"MOUSE2",257},{"MOUSE3",258},{"MOUSE4",259},{"MOUSE5",260},
    {"MWHEELUP",261},{"MWHEELDOWN",262},
};

static int api_parse_key(const char *s)
{
    if (!s) return -1;
    while (*s == ' ') ++s;
    if (!*s || !_stricmp(s, "NONE")) return -1;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
        long v = strtol(s, NULL, 16);
        return (v >= 0 && v < NKEYS) ? (int)v : -1;
    }
    for (size_t i = 0; i < sizeof KEYS / sizeof KEYS[0]; ++i)
        if (!_stricmp(s, KEYS[i].n)) return KEYS[i].k;
    return -1;
}

int wrml_parse_key(const char *s) { return api_parse_key(s); }
const char *wrml_key_name(int k)
{
    static char buf[8];
    for (size_t i = 0; i < sizeof KEYS / sizeof KEYS[0]; ++i)
        if (KEYS[i].k == k) return KEYS[i].n;
    snprintf(buf, sizeof buf, "0x%02X", k);
    return buf;
}

 
typedef void (WR_THISCALL *GetInputFn)(void *);
static GetInputFn t_get_input;
static int g_block[WR_DIR_MAX_TOKENS + 1];
static int g_blockConsole;

static void api_block_input(int tok, int level)
{
    if (tok >= 0 && tok <= WR_DIR_MAX_TOKENS) g_block[tok] = level;
}
void wrml_input_block_console(int on) { g_blockConsole = on; }

static int block_level(void)
{
    int l = g_blockConsole ? WRML_BLOCK_ALL : WRML_BLOCK_NONE;
    for (int i = 0; i <= WR_DIR_MAX_TOKENS; ++i) if (g_block[i] > l) l = g_block[i];
    return l;
}

extern void wrml_con_scroll_by(int lines);
static void WR_THISCALL hk_get_input(void *inp)
{
    t_get_input(inp);
    const int l = block_level();
    float *keys = (float *)((uint8_t *)inp + OFS_INP_KEYS);
     
    if (wrml_con_is_open()) {
        if (keys[0x130] > 0.0f) wrml_con_scroll_by(+3);
        if (keys[0x131] > 0.0f) wrml_con_scroll_by(-3);
    }
    if (keys[0x130] > 0.0f) g_wheelSeen |= 1;
    if (keys[0x131] > 0.0f) g_wheelSeen |= 2;
    if (g_eatWheel) keys[0x130] = keys[0x131] = 0.0f;
    if (l >= WRML_BLOCK_ALL) memset(keys, 0, 0x154 * sizeof(float));
    else if (l == WRML_BLOCK_NUMBERS) for (int k = 0x02; k <= 0x0B; ++k) keys[k] = 0.0f;
}

 
static void ini_path(const char *ini, char *out)
{
    snprintf(out, MAX_PATH, "%s\\%s", g_modsDir, ini);
}

static int api_ini_string(const char *ini, const char *sec, const char *key,
                          const char *def, char *out, int n)
{
    char p[MAX_PATH];
    ini_path(ini, p);
    return (int)GetPrivateProfileStringA(sec, key, def ? def : "", out, (DWORD)n, p);
}

static int api_ini_int(const char *ini, const char *sec, const char *key, int def)
{
    char b[64];
    if (!api_ini_string(ini, sec, key, "", b, sizeof b) || !b[0]) return def;
    return (int)strtoul(b, NULL, 0);    
}

static float api_ini_float(const char *ini, const char *sec, const char *key, float def)
{
    char b[64];
    if (!api_ini_string(ini, sec, key, "", b, sizeof b) || !b[0]) return def;
    return (float)atof(b);
}

 
#define SC_MAX 32
#define SC_BLOB 1024
typedef struct { char key[32]; int len; uint8_t data[SC_BLOB]; } ScEntry;
static ScEntry g_sc[SC_MAX];
static int g_nsc;

static int api_sc_put(const char *key, const void *data, int len)
{
    if (!key || len < 0 || len > SC_BLOB) return 0;
    int i;
    for (i = 0; i < g_nsc; ++i) if (!strncmp(g_sc[i].key, key, 31)) break;
    if (i == g_nsc) { if (g_nsc >= SC_MAX) return 0; ++g_nsc; }
    strncpy(g_sc[i].key, key, 31); g_sc[i].key[31] = 0;
    g_sc[i].len = len;
    memcpy(g_sc[i].data, data, (size_t)len);
    return 1;
}

static int api_sc_get(const char *key, void *data, int len)
{
    for (int i = 0; i < g_nsc; ++i)
        if (!strncmp(g_sc[i].key, key, 31)) {
            int n = g_sc[i].len < len ? g_sc[i].len : len;
            memcpy(data, g_sc[i].data, (size_t)n);
            return n;
        }
    return 0;
}

static void sc_file(const char *save, char *out)
{
    if (save[0] && (save[1] == ':' || save[0] == '\\' || save[0] == '/'))
        snprintf(out, MAX_PATH, "%s.wrml", save);
    else
        snprintf(out, MAX_PATH, "%s\\%s.wrml", g_gameDir, save);
}

static void sc_write(const char *save)
{
    char p[MAX_PATH];
    sc_file(save, p);
    FILE *f = fopen(p, "wb");
    if (!f) { wrml_log("wrml", "sidecar: cannot write %s", p); return; }
    const uint32_t hdr[2] = { 0x4C4D5257u  , 1u };
    fwrite(hdr, sizeof hdr, 1, f);
    fwrite(&g_nsc, 4, 1, f);
    for (int i = 0; i < g_nsc; ++i) {
        fwrite(g_sc[i].key, 32, 1, f);
        fwrite(&g_sc[i].len, 4, 1, f);
        fwrite(g_sc[i].data, (size_t)g_sc[i].len, 1, f);
    }
    fclose(f);
}

static void sc_read(const char *save)
{
    char p[MAX_PATH];
    g_nsc = 0;
    sc_file(save, p);
    FILE *f = fopen(p, "rb");
    if (!f) return;
    uint32_t hdr[2] = {0, 0};
    int n = 0;
    if (fread(hdr, sizeof hdr, 1, f) == 1 && hdr[0] == 0x4C4D5257u && hdr[1] == 1u &&
        fread(&n, 4, 1, f) == 1 && n >= 0 && n <= SC_MAX) {
        for (int i = 0; i < n; ++i) {
            ScEntry *e = &g_sc[i];
            if (fread(e->key, 32, 1, f) != 1 || fread(&e->len, 4, 1, f) != 1 ||
                e->len < 0 || e->len > SC_BLOB ||
                fread(e->data, (size_t)e->len, 1, f) != (e->len ? 1u : 0u)) break;
            e->key[31] = 0;
            g_nsc = i + 1;
        }
    }
    fclose(f);
}

 
typedef void (WR_THISCALL *VoidFn)(void *);
typedef int  (WR_THISCALL *HudFn)(void *, void *);
typedef int  (WR_THISCALL *PickFn)(void *, float);
typedef void (WR_THISCALL *DmgFn)(void *, void *);
typedef void (WR_THISCALL *ActFn)(void *, int);
typedef int  (WR_THISCALL *SaveLoadFn)(void *, char *, void *);

static VoidFn o_plr_frame, o_set_defaults;
static DmgFn  o_cdt;
static PickFn o_pick_health, o_pick_armor;
static HudFn  o_hud;
static void  *o_wpn_frame[WR_WEAPON_VTABLE_COUNT];

extern void wrml_con_attach(void);
extern void wrml_binds_frame(int (*pressed)(int));
static int g_conToken, g_conPause = 1;
static uint32_t g_prevMoveFlags;

static void WR_THISCALL hk_plr_frame(void *self)
{
    if (!g_modsLoaded) wrml_load_mods();
    wrml_con_attach();
    if (!game_is_sp()) { o_plr_frame(self); return; }

    ++g_frame;
    const float elapsed = GV(float, G_ELAPSED);
    g_worldDt = elapsed;
    g_realDt  = dir_real_dt(elapsed, GV(float, G_TIME_SCALE));
    input_update();

     
    dir_request_world(&g_dir, g_conToken, (wrml_con_is_open() && g_conPause) ? 0.02f : 1.0f);
    if (game_gameplay_active()) wrml_binds_frame(api_key_pressed);

    WRML_FrameArgs a = { self, g_realDt, g_worldDt, g_worldDt };
    fire(WRML_EV_PLAYER_FRAME_PRE, &a);

    g_playerDt = game_menu_open() ? g_worldDt : dir_player_dt(&g_dir, g_realDt, g_worldDt);
    g_swap = g_playerDt != g_worldDt;
    if (g_swap) GV(float, G_ELAPSED) = g_playerDt;
    o_plr_frame(self);
    wrml_models_frame(g_worldDt);
    wrml_anim_frame();
    wrml_debug_frame();
    wrml_sound_frame(g_realDt);
    wrml_layers_frame(g_realDt);
    wrml_view_frame();
    wrml_time_frame(g_realDt);
    if (g_swap) GV(float, G_ELAPSED) = g_worldDt;
    g_swap = 0;

    a.playerDt = g_playerDt;
    fire(WRML_EV_PLAYER_FRAME_POST, &a);
    if (wrml_con_is_open()) game_screen_tint(0xA0000000u);      

     
    director_apply();
}

 
static void WR_THISCALL hk_update_timers(void *self)
{
    if (g_swap) {
        GV(float, G_ELAPSED) = g_worldDt;
        ((VoidFn)(uintptr_t)F_PLR_UPDATE_TIMERS)(self);
        GV(float, G_ELAPSED) = g_playerDt;
    } else {
        ((VoidFn)(uintptr_t)F_PLR_UPDATE_TIMERS)(self);
    }
}

 
static uint8_t g_forced[NACT];
static int api_force_action(int a, int on)
{
    if (a < 0 || a >= NACT) return 0;
    if (on >= 0) g_forced[a] = (uint8_t)(on != 0);
    return g_forced[a];
}

static void WR_THISCALL hk_process_input(void *self)
{
    uint32_t *saved[NACT];
    uint32_t savedv[NACT];
    int nsaved = 0;
    void *in = GV(void *, G_SYS_INPUT);
    void *tbl = in ? WR_PTR(in, 0x40) : NULL;
    if (tbl && game_is_sp()) {
        int first = WR_I32(tbl, 8), end = WR_I32(tbl, 0xC);
        uint8_t *cmds = (uint8_t *)WR_PTR(tbl, 4);
        for (int a = 0; a < NACT && cmds; ++a)
            if (g_forced[a] && a >= first && a < end) {
                uint32_t *w = (uint32_t *)(cmds + (a - first) * 0x9C);
                saved[nsaved] = w; savedv[nsaved++] = *w;
                *w |= 1u;
            }
    }
    ((VoidFn)(uintptr_t)F_PLR_PROCESS_INPUT)(self);
    while (nsaved > 0) { --nsaved; *saved[nsaved] = savedv[nsaved]; }
    if (!game_is_sp()) return;
    WRML_FrameArgs a = { self, g_realDt, g_worldDt, g_playerDt };
    fire(WRML_EV_PLAYER_INPUT_POST, &a);

     
    const uint32_t mf = WR_U32(self, OFS_PLR_MOVEFLAGS);
    WRML_PlayerArgs pa = { self };
    if ((mf & 0x100u) && !(g_prevMoveFlags & 0x100u)) fire(WRML_EV_PLAYER_JUMP, &pa);
    if (!(mf & 0x100u) && (g_prevMoveFlags & 0x100u)) fire(WRML_EV_PLAYER_LAND, &pa);
    g_prevMoveFlags = mf;
}

 
static VoidFn o_init_level;
static int WR_THISCALL hk_init_level(void *self)
{
    wrml_models_level_reset();
    wrml_ent_sound_reset();
    wrml_debug_level_reset();
    wrml_time_level_reset();
    wrml_view_level_reset();
    int r = ((int (WR_THISCALL *)(void *))(void *)o_init_level)(self);
    WRML_PlayerArgs a = { self };
    g_prevMoveFlags = 0;
    memset(g_forced, 0, sizeof g_forced);
    if (game_is_sp()) fire(WRML_EV_LEVEL_START, &a);
    return r;
}

 
static void WR_THISCALL hk_shoot_notify(void *camctrl, int type)
{
    void *p = game_player();
    WRML_WeaponArgs a = { p, NULL, type, 0 };
    if (p) {
        void **arr = (void **)WR_PTR(p, OFS_PLR_WEAPONS);
        int i = WR_I32(p, OFS_PLR_CUR_WPN);
        if (arr && i >= 0 && i < 11) { a.weapon = arr[i]; a.index = i; }
        if (game_is_sp()) fire(WRML_EV_WEAPON_FIRE, &a);
    }
    if (!a.suppressKick)
        ((void (WR_THISCALL *)(void *, int))(uintptr_t)F_CAM_SHOOT_NOTIFY)(camctrl, type);
}

typedef int (WR_THISCALL *SendMsgFn)(void *, void *, int, void *, void *);
static SendMsgFn t_send;
static int WR_THISCALL hk_send_msg(void *sys, void *to, int id, void *data, void *from)
{
    if (g_nsubs[WRML_EV_MESSAGE] && game_is_sp()) {
        WRML_MsgArgs a = { to, id, data, from, 0 };
        fire(WRML_EV_MESSAGE, &a);
        if (a.cancel) return 0;
    }
    return t_send(sys, to, id, data, from);
}

static void WR_THISCALL hk_powerup_key(void *self, int idx)
{
    WRML_PowerupArgs a = { self, idx, 0 };
    if (game_is_sp()) fire(WRML_EV_POWERUP_KEY, &a);
    if (!a.handled) ((ActFn)(uintptr_t)F_PLR_ACTIVATE_PWR)(self, idx);
}

static void WR_THISCALL hk_npc_death(void *npc, void *dmg)
{
    const int wasDead = (WR_U32(npc, OFS_NPC_AIFLAGS) & 0x200000u) != 0;
    ((DmgFn)(uintptr_t)F_NPC_START_DEATH)(npc, dmg);
    if (wasDead || !game_is_sp()) return;
    void *p = game_player();
    WRML_DeathArgs a = { npc, dmg, 0, -1 };
    if (dmg) {
        a.damageType = WR_I32(dmg, OFS_DMG_TYPE);
        a.killedByPlayer = p && WR_U32(dmg, OFS_DMG_SRC) == WR_U32(p, OFS_ENT_ID);
    }
    fire(WRML_EV_NPC_DEATH, &a);
}

static void WR_THISCALL hk_cdt(void *self, void *dmg)
{
    if (!dmg || !game_is_sp() || WR_F32(self, OFS_HEALTH) < 0.0f || !g_nsubs[WRML_EV_PLAYER_DAMAGE]) {
        o_cdt(self, dmg);
        return;
    }
    float *amt = &WR_F32(dmg, OFS_DMG_AMOUNT);
    const float orig = *amt;
    WRML_DamageArgs a = { self, dmg, WR_I32(dmg, OFS_DMG_TYPE), amt, 0 };
    fire(WRML_EV_PLAYER_DAMAGE, &a);
    if (!a.cancel) o_cdt(self, dmg);
    *amt = orig;
}

static int WR_THISCALL hk_pick_health(void *self, float amount)
{
    WRML_PickArgs a = { self, amount, 0, 0 };
    if (game_is_sp()) fire(WRML_EV_PICK_HEALTH, &a);
    return a.handled ? a.result : o_pick_health(self, amount);
}

static int WR_THISCALL hk_pick_armor(void *self, float amount)
{
    WRML_PickArgs a = { self, amount, 0, 0 };
    if (game_is_sp()) fire(WRML_EV_PICK_ARMOR, &a);
    return a.handled ? a.result : o_pick_armor(self, amount);
}

static void WR_THISCALL hk_set_defaults(void *self)
{
    o_set_defaults(self);
    WRML_PlayerArgs a = { self };
    if (game_is_sp()) fire(WRML_EV_PLAYER_RESET, &a);
}

static int WR_THISCALL hk_hud(void *self, void *p)
{
    WRML_HudArgs a = { self, game_player() };
    const int live = a.player && game_is_sp();
    if (live) fire(WRML_EV_HUD_PRE, &a);
    int r = o_hud(self, p);
    if (live) fire(WRML_EV_HUD_POST, &a);
    return r;
}

static int weapon_is_players(void *w)
{
    void *p = game_player();
    if (!p) return 0;
    void **arr = (void **)WR_PTR(p, OFS_PLR_WEAPONS);
    if (!arr) return 0;
    for (int i = 0; i < 11; ++i) if (arr[i] == w) return 1;
    return 0;
}

 
 
typedef int (WR_THISCALL *InitSubsysFn)(void *);
static InitSubsysFn o_init_subsys;
static int WR_THISCALL hk_init_subsys(void *app)
{
    int r = o_init_subsys(app);
    wrml_classes_ready();
    return r;
}

static void *o_wpn_shoot[WR_WEAPON_VTABLE_COUNT];
static void *o_wpn_shootfn[WR_WEAPON_VTABLE_COUNT];
typedef void (WR_THISCALL *ShootFn)(void *, void *);
typedef int  (WR_THISCALL *ShootFnFn)(void *, void *, WRML_V3 *);
typedef void (WR_THISCALL *OrgDirFn)(void *, WRML_V3 *, WRML_V3 *);

 
static struct { void *wpn; WRML_V3 aim; } g_aim[16];
static int WR_THISCALL hk_wpn_shootfn(void *self, void *target, WRML_V3 *aim)
{
    const uint32_t vt = (uint32_t)(uintptr_t)WR_PTR(self, 0);
    ShootFnFn orig = NULL;
    for (int i = 0; i < WR_WEAPON_VTABLE_COUNT; ++i)
        if (WR_WEAPON_VTABLES[i].vtbl == vt) { orig = (ShootFnFn)o_wpn_shootfn[i]; break; }
    if (!orig) return 0;
    if (aim) {
        int slot = -1;
        for (int i = 0; i < 16; ++i) if (g_aim[i].wpn == self) { slot = i; break; }
        if (slot < 0) for (int i = 0; i < 16; ++i) if (!g_aim[i].wpn) { slot = i; break; }
        if (slot < 0) slot = 0;
        g_aim[slot].wpn = self;
        g_aim[slot].aim = *aim;
    }
    return orig(self, target, aim);
}

 
static void shot_origin_dir(void *wpn, WRML_V3 *org, WRML_V3 *dir)
{
    WRML_V3 axis = { 0, 0, 1 };
    int haveOrg = 0;
    org->x = org->y = org->z = 0.0f;
    if (WR_PTR(wpn, 0x17B) && WR_PTR(wpn, OFS_ENT_ANIM)) {
        ((OrgDirFn)(uintptr_t)F_WPN_ORG_DIR_TIP)(wpn, org, &axis);
        haveOrg = 1;
    }
    void *cam = GV(void *, G_CAMERA);
    if (!haveOrg && cam) ((void (WR_THISCALL *)(void *, WRML_V3 *))(uintptr_t)F_CAM_GET_ORIGIN)(cam, org);
    else if (!haveOrg && game_player() && WR_PTR(game_player(), OFS_ENT_ANIM))
        ((void (WR_THISCALL *)(void *, WRML_V3 *))(uintptr_t)F_ANIM_GET_POS)(WR_PTR(game_player(), OFS_ENT_ANIM), org);
    *dir = axis;
    for (int i = 0; i < 16; ++i)
        if (g_aim[i].wpn == wpn) {
            WRML_V3 d = { g_aim[i].aim.x - org->x, g_aim[i].aim.y - org->y, g_aim[i].aim.z - org->z };
            float l = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
            if (l > 1e-4f) { dir->x = d.x / l; dir->y = d.y / l; dir->z = d.z / l; }
            break;
        }
}

 
static void WR_THISCALL hk_wpn_shoot(void *self, void *msg)
{
    const uint32_t vt = (uint32_t)(uintptr_t)WR_PTR(self, 0);
    ShootFn orig = NULL;
    int idx = -1;
    for (int i = 0; i < WR_WEAPON_VTABLE_COUNT; ++i)
        if (WR_WEAPON_VTABLES[i].vtbl == vt) { orig = (ShootFn)o_wpn_shoot[i]; idx = i; break; }
    if (!orig) return;
    if (g_nsubs[WRML_EV_WEAPON_SHOOT] && game_is_sp() && msg && weapon_is_players(self)) {
        void *p = game_player();
        WRML_ShotArgs a;
        memset(&a, 0, sizeof a);
        a.player = p; a.weapon = self; a.index = -1;
        void **arr = p ? (void **)WR_PTR(p, OFS_PLR_WEAPONS) : NULL;
        for (int i = 0; arr && i < 11; ++i) if (arr[i] == self) a.index = i;
         
        shot_origin_dir(self, &a.origin, &a.dir);
        (void)idx;
        fire(WRML_EV_WEAPON_SHOOT, &a);
        if (a.cancel) return;
    }
    orig(self, msg);
}

static void WR_THISCALL hk_wpn_frame(void *self)
{
    const uint32_t vt = (uint32_t)(uintptr_t)WR_PTR(self, 0);
    VoidFn orig = NULL;
    for (int i = 0; i < WR_WEAPON_VTABLE_COUNT; ++i)
        if (WR_WEAPON_VTABLES[i].vtbl == vt) { orig = (VoidFn)o_wpn_frame[i]; break; }
    if (!orig) return;    

    float world;
    const float pdt = player_clock_now(&world);
    if (pdt != world && game_is_sp() && weapon_is_players(self)) {
        GV(float, G_ELAPSED) = pdt;
        orig(self);
        GV(float, G_ELAPSED) = world;
    } else {
        orig(self);
    }
}

static int WR_THISCALL hk_gsl_save(void *self, char *path, void *hdr)
{
    int r = ((SaveLoadFn)(uintptr_t)F_GSL_SAVE)(self, path, hdr);
    if (r && path) {
        g_nsc = 0;
        WRML_SaveArgs a = { path, 1 };
        fire(WRML_EV_SAVE, &a);
        if (g_nsc) sc_write(path);
        wrml_log("wrml", "saved %s (%d sidecar blobs)", path, g_nsc);
    }
    return r;
}

static int WR_THISCALL hk_gsl_load(void *self, char *path, void *hdr)
{
    int r = ((SaveLoadFn)(uintptr_t)F_GSL_LOAD)(self, path, hdr);
    if (r && path) {
        sc_read(path);
        WRML_SaveArgs a = { path, 1 };
        fire(WRML_EV_LOAD, &a);
        wrml_log("wrml", "loaded %s (%d sidecar blobs)", path, g_nsc);
    }
    return r;
}

 
static int api_hook_vtable(uint32_t v, int s, uint32_t e, void *f, void **o) { return wrml_hook_vtable(v, s, e, f, o); }
static int api_redirect(uint32_t s, uint32_t e, void *f)                 { return wrml_redirect_call(s, e, f); }
static int api_ui_wide(int m) { return m < 0 ? wrml_ui_widescreen_mode() : wrml_ui_widescreen(m); }
static int api_detour(uint32_t a, const uint8_t *e, int n, uint32_t m, void *f, void **t) { return wrml_detour(a, e, n, m, f, t); }
static int api_patch(uint32_t a, const void *e, const void *b, int n)    { return wrml_patch(a, e, b, n); }

static WRML_API g_api;

static void api_camera_origin(WRML_V3 *out)
{
    void *cam = GV(void *, G_CAMERA);
    if (!out) return;
    out->x = out->y = out->z = 0.0f;
    if (cam) ((void (WR_THISCALL *)(void *, WRML_V3 *))(uintptr_t)F_CAM_GET_ORIGIN)(cam, out);
}

static void api_build(void)
{
    g_api.size = sizeof g_api;
    g_api.version = WRML_API_VERSION;
    g_api.gameBuild = g_gameBuild;
    g_api.gameDir = g_gameDir;
    g_api.Log = wrml_log;
    g_api.Subscribe = api_subscribe;
    g_api.HookVTable = api_hook_vtable;
    g_api.RedirectCall = api_redirect;
    g_api.Detour = api_detour;
    g_api.Patch = api_patch;
    g_api.NewTimeToken = api_new_token;
    g_api.RequestWorldScale = api_req_world;
    g_api.RequestPlayerScale = api_req_player;
    g_api.WorldScale = api_world_scale;
    g_api.RealDt = api_real_dt;
    g_api.KeyDown = api_key_down;
    g_api.KeyPressed = api_key_pressed;
    g_api.KeyReleased = api_key_released;
    g_api.ParseKey = api_parse_key;
    g_api.ActionOn = api_action_on;
    g_api.GameplayActive = game_gameplay_active;
    g_api.IniInt = api_ini_int;
    g_api.IniFloat = api_ini_float;
    g_api.IniString = api_ini_string;
    g_api.Player = game_player;
    g_api.IsSinglePlayer = game_is_sp;
    g_api.ShowMessage = game_show_message;
    g_api.LoadTexture = game_load_texture;
    g_api.ScreenTint = game_screen_tint;
    g_api.SidecarPut = api_sc_put;
    g_api.SidecarGet = api_sc_get;

     
    g_api.ConPrint = wrml_con_print;
    g_api.RegisterCommand = wrml_cmd_register;
    g_api.UnregisterCommand = wrml_cmd_unregister;
    g_api.ExecCommand = wrml_exec;
    g_api.CvarRegister = wrml_cvar_register;
    g_api.CvarFind = wrml_cvar_find;
    g_api.CvarGetString = wrml_cvar_string;
    g_api.CvarGetFloat = wrml_cvar_float;
    g_api.CvarSet = wrml_cvar_set;
    g_api.ConsoleIsOpen = wrml_con_is_open;
    g_api.BlockGameInput = api_block_input;
    g_api.ActionPressed = api_action_pressed;
    g_api.DrawText = wrml_draw_text;
    g_api.DrawImage = wrml_draw_image;
    g_api.ScreenSize = wrml_screen_size;
    g_api.TextWidth = wrml_text_width;
    g_api.PlaySound = wrml_play_sound;
    g_api.RemapSound = wrml_sound_remap;
    g_api.EntNext = wrml_ent_next;
    g_api.EntIsValid = wrml_ent_valid;
    g_api.EntClassName = wrml_ent_class;
    g_api.EntTag = wrml_ent_tag;
    g_api.DamageEntity = wrml_ent_damage;
    g_api.EntGetPos = wrml_ent_get_pos;
    g_api.EntSetPos = wrml_ent_set_pos;
    g_api.TextHeight = wrml_text_height;
    g_api.SpawnProjectile = wrml_spawn_projectile;
    g_api.SpawnProjectileEx = wrml_spawn_projectile_ex;
    g_api.ModelCreate = wrml_model_create;
    g_api.ModelMove = wrml_model_move;
    g_api.ModelRemove = wrml_model_remove;
    g_api.ModelAttach = wrml_model_attach;
    g_api.EntSetHidden = wrml_ent_set_hidden;
    g_api.SpawnEntity = wrml_spawn_entity;
    g_api.EntGetDir = wrml_ent_get_dir;
    g_api.EntSetDir = wrml_ent_set_dir;
    g_api.PhysSet = wrml_phys_set;
    g_api.PhysGet = wrml_phys_get;
    g_api.CameraOrigin = api_camera_origin;
    g_api.MusicPlay = wrml_music_play;
    g_api.MusicStop = wrml_music_stop;
    g_api.MusicCurrent = wrml_music_current;
    g_api.MusicVolume = wrml_music_volume;
    g_api.MusicLock = wrml_music_lock;
    g_api.RegisterClass = wrml_register_class;
    g_api.ClassExists = wrml_class_exists;
    g_api.AnimCount = wrml_anim_count;
    g_api.AnimName = wrml_anim_name;
    g_api.AnimFind = wrml_anim_find;
    g_api.AnimGet = wrml_anim_get;
    g_api.AnimSet = wrml_anim_set;
    g_api.AnimRelease = wrml_anim_release;
    g_api.EntSound = wrml_ent_sound;
    g_api.EntSoundStop = wrml_ent_sound_stop;
    g_api.EntSoundPlaying = wrml_ent_sound_playing;
    g_api.DomKinds = wrml_dom_kinds;
    g_api.DomKind = wrml_dom_kind;
    g_api.DomCount = wrml_dom_count;
    g_api.DomInfo = wrml_dom_info;
    g_api.DomPoint = wrml_dom_point;
    g_api.WorldToScreen = wrml_world_to_screen;
    g_api.DrawLine3D = wrml_draw_line3d;
    g_api.EngineStat = wrml_engine_stat;
    g_api.LevelName = wrml_level_name;
    g_api.DebugEvent = wrml_dbg_event;
    g_api.NpcKill = wrml_npc_kill;
    g_api.PlayerRevive = wrml_player_revive;
    g_api.EntSoundPitch = wrml_ent_sound_pitch;
    g_api.SoundPitch = wrml_sound_pitch;
    g_api.SoundGetPitch = wrml_sound_get_pitch;
    g_api.SoundRescan = wrml_sound_rescan;
    g_api.MusicRate = wrml_music_rate;
    g_api.MusicGetRate = wrml_music_get_rate;
    g_api.MusicGetVolume = wrml_music_get_volume;
    g_api.ViewFov = wrml_view_fov;
    g_api.ViewGetFov = wrml_view_get_fov;
    g_api.ViewWidescreen = wrml_view_widescreen;
    g_api.ViewIsWidescreen = wrml_view_is_widescreen;
    g_api.HudSet = wrml_hud_set;
    g_api.HudTexture = wrml_hud_texture;
    g_api.HudVisible = wrml_hud_visible;
    g_api.PainColors = wrml_pain_colors;
    g_api.DamageFlash = wrml_damage_flash;
    g_api.ShowPain = wrml_show_pain;
    g_api.WeaponHide = wrml_weapon_hide;
    g_api.WeaponHidden = wrml_weapon_hidden;
    g_api.WeaponTake = wrml_weapon_take;
    g_api.TimeRecord = wrml_time_record;
    g_api.TimeRewind = wrml_time_rewind;
    g_api.TimeRecorded = wrml_time_recorded;
    g_api.TimeRewinding = wrml_time_rewinding;
    g_api.ViewMapFov = wrml_view_map_fov;
    g_api.Trace = wrml_trace;
    g_api.AimEnt = wrml_aim_ent;
    g_api.HudText = wrml_hud_text;
    g_api.HudIcon = wrml_hud_icon;
    g_api.HudPulse = wrml_hud_pulse;
    g_api.UiWidescreen = api_ui_wide;
    g_api.ClearVoid = wrml_clear_void;
    g_api.UiRefresh = wrml_ui_refresh;
    g_api.UiInfo = wrml_ui_info;
    g_api.HudMove = wrml_hud_move;
    g_api.HudMoveReset = wrml_hud_move_reset;
    g_api.HudScreenBox = wrml_hud_screen_box;
    g_api.RttiName = wrml_rtti_name;
    g_api.MpMode = wrml_mp_mode;
    g_api.MpNextPlayer = wrml_mp_next_player;
    g_api.TraceEx = wrml_trace_ex;
    g_api.EatWheel = api_eat_wheel;
    g_api.LayerPlay = wrml_layer_play;
    g_api.LayerStop = wrml_layer_stop;
    g_api.LayerVolume = wrml_layer_volume;
    g_api.LayerGetVolume = wrml_layer_get_volume;
    g_api.LayerPlaying = wrml_layer_playing;
    g_api.LayerRate = wrml_layer_rate;
    g_api.MusicFade = wrml_music_fade;
    g_api.FreezeProjectiles = api_freeze_projectiles;
    g_api.ForceAction = api_force_action;
    g_api.SoundUnpitched = wrml_sound_unpitched;
}

static char g_cfgPath[MAX_PATH];
const char *wrml_ini_path(void) { return g_cfgPath; }

void wrml_fire_render(void)
{
    WRML_RenderArgs a;
    wrml_screen_size(&a.screenW, &a.screenH);
    fire(WRML_EV_RENDER_2D, &a);
}

 
typedef int (__cdecl *ModInitFn)(const WRML_API *, WRML_MODINFO *);

static int cmp_str(const void *a, const void *b) { return _stricmp((const char *)a, (const char *)b); }

void wrml_load_mods(void)
{
    if (g_modsLoaded || !wrml_enabled) return;
    g_modsLoaded = 1;
    wrml_console_load_binds();           

    static char names[64][MAX_PATH];
    int n = 0;
    char pat[MAX_PATH];
    snprintf(pat, sizeof pat, "%s\\*.dll", g_modsDir);
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pat, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (n < 64) { snprintf(names[n], MAX_PATH, "%s", fd.cFileName); ++n; }
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    qsort(names, (size_t)n, sizeof names[0], cmp_str);

    for (int i = 0; i < n; ++i) {
        char full[MAX_PATH * 2];
        snprintf(full, sizeof full, "%s\\%s", g_modsDir, names[i]);
        HMODULE m = LoadLibraryA(full);
        if (!m) { wrml_log("wrml", "%s: LoadLibrary failed (%lu)", names[i], GetLastError()); continue; }
        ModInitFn init = (ModInitFn)(void *)GetProcAddress(m, "wrmlModInit");
        if (!init) init = (ModInitFn)(void *)GetProcAddress(m, "_wrmlModInit");
        if (!init) { wrml_log("wrml", "%s: no wrmlModInit export -- skipped", names[i]); FreeLibrary(m); continue; }
        WRML_MODINFO info;
        memset(&info, 0, sizeof info);
        if (!init(&g_api, &info)) {
            wrml_log("wrml", "%s: init returned 0 -- unloaded", names[i]);
            FreeLibrary(m);
            continue;
        }
        wrml_log("wrml", "loaded %s: %s %s by %s", names[i], info.name, info.version, info.author);
        wrml_con_print("mod: %s %s (%s)", info.name, info.version, names[i]);
    }
    wrml_log("wrml", "%d mod file(s) scanned", n);
}

#ifdef WRML_SELFTEST
#include "selftest.inc"
#endif

 
static int verify_image(void)
{
    const uint8_t *base = (const uint8_t *)GetModuleHandleA(NULL);
    if (!base || (uintptr_t)base != 0x00400000u) return 0;
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)base;
    const IMAGE_NT_HEADERS32 *nt = (const IMAGE_NT_HEADERS32 *)(base + dos->e_lfanew);
    if (nt->FileHeader.TimeDateStamp != WR_EXPECT_TIMESTAMP) return 0;
    if (nt->OptionalHeader.SizeOfImage != WR_EXPECT_SIZEOFIMAGE) return 0;
    if (nt->OptionalHeader.AddressOfEntryPoint != WR_EXPECT_ENTRY_RVA) return 0;
    return memcmp(base + WR_EXPECT_ENTRY_RVA, WR_ENTRY_FINGERPRINT, 32) == 0;
}

#define HOOK(ok, expr, what) do { if (!(expr)) { wrml_log("wrml", "core hook failed: %s", what); ok = 0; } } while (0)

int wrml_core_init(HMODULE self)
{
    (void)self;
    GetModuleFileNameA(NULL, g_gameDir, MAX_PATH);
    char *slash = strrchr(g_gameDir, '\\');
    if (slash) *slash = 0;

    char modsSub[64];
    char *cfg = g_cfgPath;
    snprintf(cfg, sizeof g_cfgPath, "%s\\wrml.ini", g_gameDir);
    const int enabled = (int)GetPrivateProfileIntA("wrml", "enabled", 1, cfg);
    GetPrivateProfileStringA("wrml", "mods_dir", "mods", modsSub, sizeof modsSub, cfg);
    snprintf(g_modsDir, sizeof g_modsDir, "%s\\%s", g_gameDir, modsSub);

    char logp[MAX_PATH];
    snprintf(logp, sizeof logp, "%s\\wrml.log", g_gameDir);
    g_log = fopen(logp, "w");
    wrml_log("wrml", "Will Rock Mod Loader, API %d", WRML_API_VERSION);

    if (!enabled) { wrml_log("wrml", "disabled in wrml.ini"); return 0; }
    if (!verify_image()) {
        wrml_log("wrml", "WillRock.exe is not the supported build (need TimeDateStamp %08X) -- "
                         "running as a plain dinput proxy", WR_EXPECT_TIMESTAMP);
        return 0;
    }
    snprintf(g_gameBuild, sizeof g_gameBuild, "WillRock (TimeDateStamp %08X)", WR_EXPECT_TIMESTAMP);

    int ok = 1;
    HOOK(ok, wrml_hook_vtable(VT_PLAYER, VS_PLR_FRAME, 0x0041B550u, (void *)hk_plr_frame, (void **)&o_plr_frame), "plrPLAYER::ProcessFRAME");
    HOOK(ok, wrml_hook_vtable(VT_PLAYER, VS_PLR_CDT_FIREABLE, 0x0041BA90u, (void *)hk_cdt, (void **)&o_cdt), "plrPLAYER::ProcessCDT_FIREABLE");
    HOOK(ok, wrml_hook_vtable(VT_PLAYER, VS_PLR_PICK_HEALTH, 0x00421D90u, (void *)hk_pick_health, (void **)&o_pick_health), "plrPLAYER::PickHealth");
    HOOK(ok, wrml_hook_vtable(VT_PLAYER, VS_PLR_PICK_ARMOR, 0x00421E00u, (void *)hk_pick_armor, (void **)&o_pick_armor), "plrPLAYER::PickArmor");
    HOOK(ok, wrml_hook_vtable(VT_PLAYER, VS_PLR_SET_DEFAULTS, 0x0041C330u, (void *)hk_set_defaults, (void **)&o_set_defaults), "plrPLAYER::SetDefaultValues");
    HOOK(ok, wrml_hook_vtable(VT_HUD_WINDOW, VS_HUD_UPDATE, 0x0048BA40u, (void *)hk_hud, (void **)&o_hud), "wrUIHUD_WINDOW::ProcessUpdate");
    for (int i = 0; i < WR_WEAPON_VTABLE_COUNT; ++i)
        HOOK(ok, wrml_hook_vtable(WR_WEAPON_VTABLES[i].vtbl, VS_WPN_FRAME, WR_WEAPON_VTABLES[i].frame,
                                  (void *)hk_wpn_frame, &o_wpn_frame[i]), WR_WEAPON_VTABLES[i].cls);
    HOOK(ok, wrml_hook_vtable(VT_APP_SYSTEM, VS_APP_INIT_SUBSYS, 0x0049C400u, (void *)hk_init_subsys, (void **)&o_init_subsys), "wrAPP_SYSTEM::InitSubsys");
    for (int i = 0; i < WR_WEAPON_VTABLE_COUNT; ++i)
        HOOK(ok, wrml_hook_vtable(WR_WEAPON_VTABLES[i].vtbl, VS_WPN_SHOOTFN, WR_WEAPON_VTABLES[i].shootfn,
                                  (void *)hk_wpn_shootfn, &o_wpn_shootfn[i]), WR_WEAPON_VTABLES[i].cls);
    for (int i = 0; i < WR_WEAPON_VTABLE_COUNT; ++i)
        HOOK(ok, wrml_hook_vtable(WR_WEAPON_VTABLES[i].vtbl, VS_WPN_SHOOT, WR_WEAPON_VTABLES[i].shoot,
                                  (void *)hk_wpn_shoot, &o_wpn_shoot[i]), WR_WEAPON_VTABLES[i].cls);
    HOOK(ok, wrml_redirect_call(CS_PROCESS_INPUT, CS_PROCESS_INPUT_TARGET, (void *)hk_process_input), "call ProcessInput");
    HOOK(ok, wrml_redirect_call(CS_UPDATE_TIMERS, CS_UPDATE_TIMERS_TARGET, (void *)hk_update_timers), "call UpdateTimers");
    HOOK(ok, wrml_redirect_call(CS_PWR_KEY_0, CS_PWR_KEY_0_TARGET, (void *)hk_powerup_key), "powerup key 0");
    HOOK(ok, wrml_redirect_call(CS_PWR_KEY_1, CS_PWR_KEY_1_TARGET, (void *)hk_powerup_key), "powerup key 1");
    HOOK(ok, wrml_redirect_call(CS_PWR_KEY_2, CS_PWR_KEY_2_TARGET, (void *)hk_powerup_key), "powerup key 2");
    HOOK(ok, wrml_redirect_call(CS_NPC_DEATH, CS_NPC_DEATH_TARGET, (void *)hk_npc_death), "call aiNPC::StartDeath");
    HOOK(ok, wrml_redirect_call(CS_GSL_SAVE, CS_GSL_SAVE_TARGET, (void *)hk_gsl_save), "call gslSL::Save");
    HOOK(ok, wrml_redirect_call(CS_GSL_LOAD, CS_GSL_LOAD_TARGET, (void *)hk_gsl_load), "call gslSL::Load");

     
    HOOK(ok, wrml_hook_vtable(VT_PLAYER, VS_PLR_INIT_LEVEL, 0x0041ADE0u, (void *)hk_init_level, (void **)&o_init_level), "plrPLAYER::ProcessINIT_LEVEL");
    HOOK(ok, wrml_redirect_call(CS_SHOOT_NOTIFY, CS_SHOOT_NOTIFY_TARGET, (void *)hk_shoot_notify), "call ShootNotify");
    HOOK(ok, wrml_detour(DT_MSG_SEND, DT_MSG_SEND_BYTES, DT_MSG_SEND_STEAL, DT_MSG_SEND_RELOC, (void *)hk_send_msg, (void **)&t_send), "msgSYSTEM::SendMsg");
    HOOK(ok, wrml_detour(DT_INP_GET_INPUT, DT_INP_GET_INPUT_BYTES, DT_INP_GET_INPUT_STEAL, DT_INP_GET_INPUT_RELOC, (void *)hk_get_input, (void **)&t_get_input), "inpINPUT::GetInput");
    HOOK(ok, wrml_render_init(), "uiUI_SYSTEM::Render");
    HOOK(ok, wrml_sound_init(g_modsDir), "sound hooks");
    HOOK(ok, wrml_hook_vtable(VT_PHYS_MATH, VS_PHYS_PROCESS, 0x004F6F20u, (void *)hk_phys_math, (void **)&o_phys_math), "physMATH::ProcessPhysics");
    HOOK(ok, wrml_hook_vtable(VT_PHYS_DRIFT_MATH, VS_PHYS_PROCESS, 0x004F6F20u, (void *)hk_phys_drift, (void **)&o_phys_drift), "physDRIFT_MATH::ProcessPhysics");
    HOOK(ok, wrml_hook_vtable(VT_PLAYER_MP, VS_PLRMP_FRAME, 0x004268F0u, (void *)hk_plrmp_frame, (void **)&o_plrmp_frame), "plrPLAYER_MP::ProcessFRAME");
    g_conToken = dir_new_token(&g_dir);
    g_conPause = (int)GetPrivateProfileIntA("wrml", "console_pause", 1, cfg);
    wrml_console_init(cfg, g_modsDir);
    wrml_debug_init();
    wrml_time_init();
    HOOK(ok, wrml_view_init(), "FOV / widescreen");
    wrml_ui_tree_init();

    char roots[512];
    GetPrivateProfileStringA("wrml", "overrides", "", roots, sizeof roots, cfg);
    if (GetPrivateProfileIntA("wrml", "data_overrides", 1, cfg))
        HOOK(ok, wrml_overrides_init(g_gameDir, g_modsDir, roots), "data overrides");

    api_build();
    wrml_enabled = ok;
    wrml_log("wrml", ok ? "core hooks installed" : "core hooks incomplete -- mods disabled");
#ifdef WRML_SELFTEST
    if (ok && getenv("WRML_SELFTEST")) selftest_arm();
#endif
    return ok;
}
