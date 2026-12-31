#define WR_WANT_VTABLE_NAMES
#include "wrml_internal.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define GV(T, a) (*(T *)(uintptr_t)(a))

typedef void (WR_THISCALL *FloatFn)(void *, float);

static float g_userFov = 75.0f;
static int   g_wide;

static float real_aspect_wh(void)
{
    int w = GV(int, G_SCREEN_DX), h = GV(int, G_SCREEN_DX + 4);
    if (w <= 0 || h <= 0) return 4.0f / 3.0f;
    return (float)w / (float)h;
}

float wrml_view_map_fov(float deg, int cinematic)
{
    const float d2r = 3.14159265f / 180.0f;
    if (deg <= 0.0f || deg >= 179.0f) return deg;
    float t = tanf(deg * 0.5f * d2r);
    if (!cinematic && g_userFov != 75.0f)
        t *= tanf(g_userFov * 0.5f * d2r) / tanf(75.0f * 0.5f * d2r);
    if (g_wide) t *= real_aspect_wh() / (4.0f / 3.0f);
    float out = 2.0f * atanf(t) / d2r;
    if (out > 170.0f) out = 170.0f;
    if (out < 1.0f) out = 1.0f;
    return out;
}

static float g_lastAskedFov = 75.0f, g_lastOutFov = 75.0f;

static void *ui_camera(void)
{
    void *ui = GV(void *, G_UI_SYSTEM);
    return ui ? WR_PTR(ui, OFS_UI_CAMERA) : NULL;
}
static void *game_camera(void)
{
    void *cam = GV(void *, G_CAMERA), *ui = GV(void *, G_UI_SYSTEM);
    if (cam && ui && cam == WR_PTR(ui, OFS_UI_CAMERA)) cam = WR_PTR(ui, OFS_UI_CAMERA + 4);
    return cam;
}

static void WR_THISCALL hk_set_fov(void *cam, float deg)
{
    if (cam && cam == ui_camera()) { ((FloatFn)(uintptr_t)F_CAM_SET_FOV)(cam, deg); return; }
    g_lastAskedFov = deg;
    g_lastOutFov = wrml_view_map_fov(deg, 0);
    ((FloatFn)(uintptr_t)F_CAM_SET_FOV)(cam, g_lastOutFov);
    g_lastOutFov = cam ? WR_F32(cam, OFS_CAM_FOV) : g_lastOutFov;
}
static void WR_THISCALL hk_set_fov_cinema(void *cam, float deg)
{
    if (cam && cam == ui_camera()) { ((FloatFn)(uintptr_t)F_CAM_SET_FOV)(cam, deg); return; }
    ((FloatFn)(uintptr_t)F_CAM_SET_FOV)(cam, wrml_view_map_fov(deg, 1));
}
static void WR_THISCALL hk_set_aspect(void *cam, float hw)
{
    if (g_wide && !(cam && cam == ui_camera())) hw = 1.0f / real_aspect_wh();
    ((FloatFn)(uintptr_t)F_CAM_SET_ASPECT)(cam, hw);
}

typedef void (WR_THISCALL *ZoomFn)(void *, int);
static void WR_THISCALL hk_zoom_notify(void *cc, int on)
{
    ((ZoomFn)(uintptr_t)CS_ZOOM_NOTIFY_1_TARGET)(cc, on);
    if (!cc || !on || WR_I32(cc, 0) != 1) return;
    const float saved = WR_F32(cc, 8);
    if (saved == g_lastOutFov && saved != g_lastAskedFov) {
        WR_F32(cc, 8) = g_lastAskedFov;
        WR_F32(cc, 4) = g_lastAskedFov - 55.0f;
    }
}

static void view_apply(void)
{
    void *cam = game_camera();
    if (!cam) return;
    ((FloatFn)(uintptr_t)F_CAM_SET_ASPECT)(cam, g_wide ? 1.0f / real_aspect_wh() : 0.75f);
    g_lastOutFov = wrml_view_map_fov(g_lastAskedFov, 0);
    ((FloatFn)(uintptr_t)F_CAM_SET_FOV)(cam, g_lastOutFov);
    g_lastOutFov = WR_F32(cam, OFS_CAM_FOV);
}

static int   g_uiWide = 0;
static int   g_squeeze;
static float g_sqK = 1.0f, g_sqOff;
static int   g_hudMode;
static uint8_t *g_elStack[48];
static int   g_vwBoxed = -1;
static int   g_inUi;
int  wrml_hud_moves(void);
void wrml_apply_moves(float *x, float *y);
void wrml_hud_moves_refind(void);
static int   g_elDepth;

int wrml_ui_squeeze(float *k, float *off)
{
    void *ui = GV(void *, G_UI_SYSTEM);
    int w = GV(int, G_SCREEN_DX), h = GV(int, G_SCREEN_DX + 4);
    if (!g_wide || !g_uiWide || !ui || w <= 0 || h <= 0) return 0;
    float dw = WR_F32(ui, 0xEC), dh = WR_F32(ui, 0xF0);
    if (dw <= 0.0f || dh <= 0.0f) { dw = 4.0f; dh = 3.0f; }
    const float w43 = (float)h * dw / dh;
    if (w43 >= (float)w - 1.0f) return 0;
    if (k) *k = w43 / (float)w;
    if (off) *off = ((float)w - w43) * 0.5f;
    return 1;
}

static void anchor_of(float *k, float *shift)
{
    *k = g_sqK; *shift = g_sqOff;
    if (!g_hudMode || !g_elDepth) return;
    void *ui = GV(void *, G_UI_SYSTEM);
    const uint8_t *e = g_elStack[g_elDepth - 1];
    const float dw = WR_F32(ui, 0xEC);
    float x0 = WR_F32(e, 0x58), x1 = WR_F32(e, 0x60);
    if (x0 > x1) { float t = x0; x0 = x1; x1 = t; }
    if (x1 - x0 >= dw * 0.85f) { *k = 1.0f; *shift = 0.0f; return; }
    if (g_uiWide < 2) return;
    const float c = (x0 + x1) * 0.5f;
    if (c < dw / 3.0f) *shift = 0.0f;
    else if (c > dw * 2.0f / 3.0f) *shift = 2.0f * g_sqOff;
}

typedef int (WR_THISCALL *DrawPolyFn)(void *, int, uint8_t *, void *);
static DrawPolyFn o_draw_poly;
static int WR_THISCALL hk_draw_poly(void *drv, int n, uint8_t *v, void *cfg)
{
    const uint32_t ra = (uint32_t)(uintptr_t)__builtin_return_address(0);
    if (!(g_squeeze || (g_inUi && wrml_hud_moves())) || n <= 0 || n > 16 || !v ||
        ra < RA_POLY_COMPAT_LO || ra >= RA_POLY_COMPAT_HI)
        return o_draw_poly(drv, n, v, cfg);

    uint8_t buf[16 * 0x30];
    memcpy(buf, v, (size_t)n * 0x30);
    float k = 1.0f, sh = 0.0f;
    if (g_squeeze) anchor_of(&k, &sh);
    for (int i = 0; i < n; ++i) {
        float *x = (float *)(buf + i * 0x30), *y = x + 1;
        wrml_apply_moves(x, y);
        *x = *x * k + sh;
    }
    return o_draw_poly(drv, n, buf, cfg);
}

typedef int (WR_THISCALL *ActionFn)(void *, int, void *);
static ActionFn t_ui_action;
static int WR_THISCALL hk_ui_action(void *el, int act, void *p)
{
    if (act != 2 || g_elDepth >= 48) return t_ui_action(el, act, p);
    g_elStack[g_elDepth++] = (uint8_t *)el;
    int r = t_ui_action(el, act, p);
    --g_elDepth;
    return r;
}

static void ui_view_window(void);
void wrml_ui_render_begin(void)
{
    g_elDepth = 0;
    g_inUi = 1;
    if (wrml_hud_moves()) wrml_hud_moves_refind();
    g_squeeze = wrml_ui_squeeze(&g_sqK, &g_sqOff);
    g_hudMode = !(GV(uint32_t, G_APPSTATE) & 0x1000u);
    const int boxed = g_squeeze && !g_hudMode;
    if (boxed != g_vwBoxed) ui_view_window();
}
void wrml_ui_render_end(void) { g_squeeze = 0; g_elDepth = 0; g_inUi = 0; }

typedef void (WR_THISCALL *VW4Fn)(void *, float, float, float, float);
static void ui_view_window(void)
{
    void *ui = GV(void *, G_UI_SYSTEM), *cam = ui_camera();
    if (!ui || !cam) return;
    const int w = WR_I32(ui, 0xF4), h = WR_I32(ui, 0xF8);
    if (w <= 0 || h <= 0) return;
    float k, off;
    const int boxed = wrml_ui_squeeze(&k, &off) && (GV(uint32_t, G_APPSTATE) & 0x1000u);
    g_vwBoxed = boxed;
    if (boxed)
        ((VW4Fn)(uintptr_t)F_CAM_SET_VIEWWINDOW)(cam, off, 0.0f, (float)w * k, (float)h);
    else
        ((VW4Fn)(uintptr_t)F_CAM_SET_VIEWWINDOW)(cam, 0.0f, 0.0f, (float)w, (float)h);
}
static void WR_THISCALL hk_ui_resize(void *ui)
{
    ((void (WR_THISCALL *)(void *))(uintptr_t)F_UI_RESIZE)(ui);
    ui_view_window();
}

static void WR_FASTCALL hk_ucoord(const float *in, float *out)
{
    void *ui = GV(void *, G_UI_SYSTEM);
    float k, off;
    const int w = GV(int, G_SCREEN_DX);
    float u = in[0];
    if (wrml_ui_squeeze(&k, &off) && w > 0 && (GV(uint32_t, G_APPSTATE) & 0x1000u)) {
        u = ((u * (float)w) - off) / ((float)w * k);
        if (u < 0.0f) u = 0.0f;
        if (u > 1.0f) u = 1.0f;
    }
    out[0] = WR_F32(ui, 0xEC) * u;
    out[1] = WR_F32(ui, 0xF0) * in[1];
}

int wrml_ui_widescreen(int mode)
{
    if (mode < 0) mode = 0;
    if (mode > 2) mode = 2;
    g_uiWide = mode;
    ui_view_window();
    return 1;
}
int wrml_ui_widescreen_mode(void) { return g_uiWide; }

static int g_clear;
int wrml_clear_void(int on)
{
    static const uint8_t z = 2, zc = 3;
    on = on ? 1 : 0;
    if (on == g_clear) return 1;
    int ok = on ? wrml_patch(SITE_CLEAR_FLAGS, &z, &zc, 1) : wrml_patch(SITE_CLEAR_FLAGS, &zc, &z, 1);
    if (ok) g_clear = on;
    return ok;
}

int wrml_view_fov(float deg)
{
    if (deg < 10.0f) deg = 10.0f;
    if (deg > 160.0f) deg = 160.0f;
    g_userFov = deg;
    view_apply();
    return 1;
}
float wrml_view_get_fov(void) { return g_userFov; }

int wrml_view_widescreen(int on)
{
    g_wide = on ? 1 : 0;
    view_apply();
    wrml_ui_widescreen(g_uiWide);
    return 1;
}
int wrml_view_is_widescreen(void) { return g_wide; }

static void *ui_root(void)
{
    void *ui = GV(void *, G_UI_SYSTEM);
    return ui ? WR_PTR(ui, 0x12C) : NULL;
}

void *wrml_hud_find(const char *name)
{
    void *root = ui_root();
    if (!root || !name || !*name) return NULL;
    char b[64];
    snprintf(b, sizeof b, "%s", name);
    return ((void *(WR_THISCALL *)(void *, const char *))(uintptr_t)F_UI_FIND)(root, b);
}

int wrml_hud_set(const char *name, int what, uint32_t value)
{
    uint8_t *e = (uint8_t *)wrml_hud_find(name);
    if (!e) return 0;
    void *ri = e + 0x6C;
    switch (what) {
    case 0:
        if (value) WR_U32(e, OFS_UIEL_FLAGS) &= ~0x2000u;
        else       WR_U32(e, OFS_UIEL_FLAGS) |= 0x2000u;
        return 1;
    case 1: ((void (WR_THISCALL *)(void *, uint32_t))(uintptr_t)F_UIR_SET_COLOR)(ri, value); return 1;
    case 2: ((void (WR_THISCALL *)(void *, uint32_t))(uintptr_t)F_UIR_SET_TCOLOR)(ri, value); return 1;
    case 3: { float f; memcpy(&f, &value, 4); ((FloatFn)(uintptr_t)F_UIR_SET_ALPHA)(ri, f); return 1; }
    }
    return 0;
}

int wrml_hud_texture(const char *name, void *tex)
{
    uint8_t *e = (uint8_t *)wrml_hud_find(name);
    if (!e || !tex) return 0;
    ((void (WR_THISCALL *)(void *, void *))(uintptr_t)F_UIR_SET_TEX)(e + 0x6C, tex);
    return 1;
}

int wrml_hud_visible(const char *name)
{
    uint8_t *e = (uint8_t *)wrml_hud_find(name);
    return e ? !(WR_U32(e, OFS_UIEL_FLAGS) & 0x2000u) : -1;
}

int wrml_hud_text(const char *name, const wchar_t *text)
{
    uint8_t *e = (uint8_t *)wrml_hud_find(name);
    void *re = e ? WR_PTR(e, OFS_UIEL_RENDER) : NULL;
    if (!re || !text) return 0;
    WR_U32(re, OFS_RELEM_FLAGS) &= ~8u;
    ((void (WR_THISCALL *)(void *, const wchar_t *, int))(uintptr_t)F_RELEM_SET_TEXTW)(re, text, 0x7FFFFFFF);
    return 1;
}

int wrml_hud_icon(const char *name, void *tex, uint32_t textColor)
{
    uint8_t *e = (uint8_t *)wrml_hud_find(name);
    void *re = e ? WR_PTR(e, OFS_UIEL_RENDER) : NULL;
    if (!re) return 0;
    if (tex) WR_PTR(re, OFS_RELEM_TEX) = tex;
    if (textColor) WR_U32(re, OFS_RELEM_COLOR) = textColor;
    return 1;
}

int wrml_hud_pulse(const char *name)
{
    uint8_t *e = (uint8_t *)wrml_hud_find(name);
    if (!e) return 0;
    if (WR_I32(e, OFS_UIEL_PULSE) >= 0) WR_I32(e, OFS_UIEL_PULSE) = 1;
    return 1;
}

static uint32_t g_painNormal = 0xFFFF0000u, g_painShield = 0x800050C8u, g_flashColor = 0x28FF1414u;
static float    g_flashTime = 0.2f;

int wrml_pain_colors(uint32_t normal, uint32_t shield)
{
    int ok = wrml_patch(SITE_PAIN_NORMAL, &g_painNormal, &normal, 4) &&
             wrml_patch(SITE_PAIN_SHIELD, &g_painShield, &shield, 4);
    if (ok) { g_painNormal = normal; g_painShield = shield; }
    return ok;
}

int wrml_damage_flash(uint32_t color, float seconds)
{
    int ok = wrml_patch(SITE_PAIN_FLASH_COLOR, &g_flashColor, &color, 4) &&
             wrml_patch(SITE_PAIN_FLASH_TIME, &g_flashTime, &seconds, 4);
    if (ok) { g_flashColor = color; g_flashTime = seconds; }
    return ok;
}

int wrml_show_pain(uint32_t color, float seconds)
{
    void *ui = GV(void *, G_UI_SYSTEM);
    void *uh = ui ? WR_PTR(ui, 0x144) : NULL;
    if (!uh) return 0;
    ((void (WR_THISCALL *)(void *, float, int, uint32_t))(uintptr_t)F_UH_SHOW_PAIN)(uh, seconds, 1, color);
    return 1;
}

static int g_hideWeapon;

int wrml_weapon_hide(int hide) { g_hideWeapon = hide ? 1 : 0; return 1; }
int wrml_weapon_hidden(void) { return g_hideWeapon; }

static uint8_t *g_hidInst;
static int      g_hidOrig;

void wrml_view_frame(void)
{
    void *p = GV(void *, G_PLAYER);
    uint8_t *cur = NULL;
    if (p) {
        void **arr = (void **)WR_PTR(p, OFS_PLR_WEAPONS);
        int i = WR_I32(p, OFS_PLR_CUR_WPN);
        void *w = (arr && i >= 0 && i <= 10) ? arr[i] : NULL;
        cur = w ? (uint8_t *)WR_PTR(w, OFS_ENT_ANIM) : NULL;
    }
    if (g_hidInst && (!g_hideWeapon || g_hidInst != cur)) {
        if (!g_hidOrig) *(uint32_t *)(g_hidInst + 4) &= ~1u;
        g_hidInst = NULL;
    }
    if (g_hideWeapon && cur) {
        if (g_hidInst != cur) { g_hidInst = cur; g_hidOrig = *(uint32_t *)(cur + 4) & 1u; }
        *(uint32_t *)(cur + 4) |= 1u;
    }
}

void wrml_view_level_reset(void) { g_hidInst = NULL; }

int wrml_weapon_take(int idx)
{
    void *p = GV(void *, G_PLAYER);
    if (!p || idx < 0 || idx > 10) return 0;
    void **arr = (void **)WR_PTR(p, OFS_PLR_WEAPONS);
    void *w = arr ? arr[idx] : NULL;
    if (!w) return 0;
    WR_U32(w, OFS_WPN_FLAGS) &= ~1u;
    WR_F32(w, OFS_WPN_AMMO) = 0.0f;
    if (WR_I32(w, OFS_WPN_CLIP) > 0) WR_I32(w, OFS_WPN_CLIP) = 0;
    return 1;
}

static void c_fov(int argc, const char **argv, const char *args, void *u)
{
    if (argc > 1) wrml_view_fov((float)atof(argv[1]));
    wrml_con_print("fov %.0f (what 4:3 shows at 75)%s", g_userFov, g_wide ? ", widescreen" : "");
}
static void c_wide(int argc, const char **argv, const char *args, void *u)
{
    if (argc > 1) wrml_view_widescreen(atoi(argv[1]));
    wrml_con_print("widescreen %s (screen %.3f:1)", g_wide ? "on (Hor+)" : "off (stretched 4:3)", real_aspect_wh());
}
static void c_ui_wide(int argc, const char **argv, const char *args, void *u)
{
    if (argc > 1) wrml_ui_widescreen(atoi(argv[1]));
    static const char *m[] = { "stretched", "pillarboxed", "pillarboxed menus, HUD at the edges" };
    wrml_con_print("ui_widescreen %d: %s", g_uiWide, m[g_uiWide]);
}
static void c_clear(int argc, const char **argv, const char *args, void *u)
{
    if (argc > 1) wrml_clear_void(atoi(argv[1]));
    wrml_con_print("clear_void %d", g_clear);
}

int wrml_view_init(void)
{
    const char *ini = wrml_ini_path();
    g_wide = (int)GetPrivateProfileIntA("wrml", "widescreen", 1, ini);
    char b[32];
    GetPrivateProfileStringA("wrml", "fov", "75", b, sizeof b, ini);
    g_userFov = (float)atof(b);
    if (g_userFov < 10.0f || g_userFov > 160.0f) g_userFov = 75.0f;
    g_uiWide = (int)GetPrivateProfileIntA("wrml", "ui_widescreen", 0, ini);
    if (g_uiWide < 0 || g_uiWide > 2) g_uiWide = 2;
    int ok = 1;
    ok &= wrml_redirect_call(CS_ZOOM_NOTIFY_1, CS_ZOOM_NOTIFY_1_TARGET, (void *)hk_zoom_notify);
    ok &= wrml_redirect_call(CS_ZOOM_NOTIFY_2, CS_ZOOM_NOTIFY_2_TARGET, (void *)hk_zoom_notify);
    ok &= wrml_redirect_call(CS_UI_UCOORD, CS_UI_UCOORD_TARGET, (void *)hk_ucoord);
    ok &= wrml_redirect_call(CS_UI_RESIZE_1, CS_UI_RESIZE_1_TARGET, (void *)hk_ui_resize);
    ok &= wrml_redirect_call(CS_UI_RESIZE_2, CS_UI_RESIZE_2_TARGET, (void *)hk_ui_resize);
    ok &= wrml_hook_vtable(VT_D3D_REND, VS_REND_DRAWPOLY, 0x004AC730u, (void *)hk_draw_poly, (void **)&o_draw_poly);
    ok &= wrml_detour(DT_UI_ACTION, DT_UI_ACTION_BYTES, DT_UI_ACTION_STEAL, DT_UI_ACTION_RELOC,
                      (void *)hk_ui_action, (void **)&t_ui_action);
    if (GetPrivateProfileIntA("wrml", "clear_void", 1, ini)) ok &= wrml_clear_void(1);
    ok &= wrml_redirect_call(CS_FOV_ZOOM, CS_FOV_ZOOM_TARGET, (void *)hk_set_fov);
    ok &= wrml_redirect_call(CS_FOV_UNZOOM, CS_FOV_UNZOOM_TARGET, (void *)hk_set_fov);
    ok &= wrml_redirect_call(CS_FOV_UPDATE, CS_FOV_UPDATE_TARGET, (void *)hk_set_fov);
    ok &= wrml_redirect_call(CS_FOV_WINDOW, CS_FOV_WINDOW_TARGET, (void *)hk_set_fov);
    ok &= wrml_redirect_call(CS_FOV_CINEMA, CS_FOV_CINEMA_TARGET, (void *)hk_set_fov_cinema);
    ok &= wrml_redirect_call(CS_ASPECT_WINDOW, CS_ASPECT_WINDOW_TARGET, (void *)hk_set_aspect);
    wrml_cmd_register("fov", c_fov, NULL, "fov <degrees> - field of view (75 = the game's)");
    wrml_cmd_register("widescreen", c_wide, NULL, "widescreen 0/1 - real aspect ratio, Hor+ FOV");
    wrml_cmd_register("ui_widescreen", c_ui_wide, NULL, "ui_widescreen 0/1/2 - menus and HUD: stretched / pillarboxed / HUD at the edges");
    wrml_cmd_register("clear_void", c_clear, NULL, "clear_void 0/1 - black where there is no geometry (no hall of mirrors)");
    return ok;
}

#define UI_MAX 1024
static uint8_t *g_uiList[UI_MAX];
static int      g_uiParent[UI_MAX], g_uiDepth[UI_MAX], g_uiN;

static int in_image(uint32_t a) { return a >= 0x00400000u && a < 0x00A00000u; }

const char *wrml_rtti_name(const void *obj)
{
    static char out[96];
    out[0] = 0;
    if (!obj) return out;
    uint32_t vt = *(const uint32_t *)obj;
    if (!in_image(vt)) return out;

    int lo = 0, hi = WR_VTABLE_NAME_COUNT - 1;
    while (lo <= hi) {
        const int mid = (lo + hi) / 2;
        if (WR_VTABLE_NAMES[mid].vt == vt) return WR_VTABLE_NAMES[mid].name;
        if (WR_VTABLE_NAMES[mid].vt < vt) lo = mid + 1; else hi = mid - 1;
    }

    uint32_t col = *(const uint32_t *)(uintptr_t)(vt - 4);
    if (!in_image(col)) return out;
    uint32_t td = *(const uint32_t *)(uintptr_t)(col + 0x0C);
    if (!in_image(td)) return out;
    const char *n = (const char *)(uintptr_t)(td + 8);
    if (n[0] != '.' || n[1] != '?' || n[2] != 'A') return out;
    n += 4;
    int i = 0;
    for (; n[i] && n[i] != '@' && i < (int)sizeof out - 1; ++i) out[i] = n[i];
    out[i] = 0;
    return out;
}

static void ui_collect(uint8_t *e, int parent, int depth)
{
    for (; e && g_uiN < UI_MAX; e = (uint8_t *)WR_PTR(e, 0x10)) {
        const int me = g_uiN++;
        g_uiList[me] = e; g_uiParent[me] = parent; g_uiDepth[me] = depth;
        if (depth < 32) ui_collect((uint8_t *)WR_PTR(e, 0x14), me, depth + 1);
    }
}

int wrml_ui_refresh(void)
{
    g_uiN = 0;
    void *root = ui_root();
    if (root) ui_collect((uint8_t *)root, -1, 0);
    return g_uiN;
}

int wrml_ui_info(int i, const char **name, const char **type, float box[4], uint32_t *flags, int *parent, int *depth)
{
    if (i < 0 || i >= g_uiN) return 0;
    uint8_t *e = g_uiList[i];
    if (name) *name = (const char *)(e + 0x18);
    if (type) *type = wrml_rtti_name(e);
    if (box) { box[0] = WR_F32(e, 0x58); box[1] = WR_F32(e, 0x5C); box[2] = WR_F32(e, 0x60); box[3] = WR_F32(e, 0x64); }
    if (flags) *flags = WR_U32(e, OFS_UIEL_FLAGS);
    if (parent) *parent = g_uiParent[i];
    if (depth) *depth = g_uiDepth[i];
    return 1;
}

#define MAX_MOVES 32
static struct { uint8_t *el; char name[48]; float dx, dy, s; } g_moves[MAX_MOVES];
static int g_nMoves;

int wrml_hud_move(const char *name, float dx, float dy, float scale)
{
    uint8_t *e = (uint8_t *)wrml_hud_find(name);
    if (!e) return 0;
    int i;
    for (i = 0; i < g_nMoves && g_moves[i].el != e; ++i) {}
    const int reset = dx == 0.0f && dy == 0.0f && (scale == 1.0f || scale <= 0.0f);
    if (i == g_nMoves) {
        if (reset) return 1;
        if (g_nMoves == MAX_MOVES) return 0;
        ++g_nMoves;
    } else if (reset) {
        g_moves[i] = g_moves[--g_nMoves];
        return 1;
    }
    g_moves[i].el = e;
    snprintf(g_moves[i].name, sizeof g_moves[i].name, "%s", name);
    g_moves[i].dx = dx; g_moves[i].dy = dy; g_moves[i].s = scale > 0.0f ? scale : 1.0f;
    return 1;
}
void wrml_hud_move_reset(void) { g_nMoves = 0; }

void wrml_hud_moves_refind(void)
{
    for (int i = 0; i < g_nMoves; ++i) {
        uint8_t *e = (uint8_t *)wrml_hud_find(g_moves[i].name);
        if (e) g_moves[i].el = e;
    }
}
int wrml_hud_moves(void) { return g_nMoves; }

void wrml_apply_moves(float *x, float *y)
{
    if (!g_nMoves || !g_elDepth) return;
    void *ui = GV(void *, G_UI_SYSTEM);
    const float sx = WR_F32(ui, OFS_UI_SCALE), sy = WR_F32(ui, OFS_UI_SCALE + 4);
    if (sx <= 0.0f || sy <= 0.0f) return;
    for (int d = 0; d < g_elDepth; ++d)
        for (int i = 0; i < g_nMoves; ++i) {
            if (g_moves[i].el != g_elStack[d]) continue;
            const uint8_t *e = g_elStack[d];
            const float cx = (WR_F32(e, 0x58) + WR_F32(e, 0x60)) * 0.5f;
            const float cy = (WR_F32(e, 0x5C) + WR_F32(e, 0x64)) * 0.5f;
            float u = *x / sx, v = *y / sy;
            u = cx + (u - cx) * g_moves[i].s + g_moves[i].dx;
            v = cy + (v - cy) * g_moves[i].s + g_moves[i].dy;
            *x = u * sx; *y = v * sy;
        }
}

int wrml_hud_screen_box(const char *name, float out[4])
{
    uint8_t *e = (uint8_t *)wrml_hud_find(name);
    void *ui = GV(void *, G_UI_SYSTEM);
    if (!e || !ui) return 0;
    const float sx = WR_F32(ui, OFS_UI_SCALE), sy = WR_F32(ui, OFS_UI_SCALE + 4);
    float x0 = WR_F32(e, 0x58), y0 = WR_F32(e, 0x5C), x1 = WR_F32(e, 0x60), y1 = WR_F32(e, 0x64);
    if (x0 > x1) { float t = x0; x0 = x1; x1 = t; }
    if (y0 > y1) { float t = y0; y0 = y1; y1 = t; }
    float px[2] = { x0 * sx, x1 * sx }, py[2] = { y0 * sy, y1 * sy };

    uint8_t *saved[48]; const int sd = g_elDepth;
    memcpy(saved, g_elStack, sizeof saved);
    g_elDepth = 0;
    { uint8_t *chain[48]; int n = 0;
      for (int i = 0; i < g_uiN; ++i) if (g_uiList[i] == e) {
          for (int j = i; j >= 0 && n < 48; j = g_uiParent[j]) chain[n++] = g_uiList[j];
          break; }
      if (!n) chain[n++] = e;
      for (int k = n - 1; k >= 0; --k) g_elStack[g_elDepth++] = chain[k]; }
    for (int k = 0; k < 2; ++k) wrml_apply_moves(&px[k], &py[k]);
    float k2 = 1.0f, sh = 0.0f;
    const int savedHud = g_hudMode;
    g_hudMode = !(GV(uint32_t, G_APPSTATE) & 0x1000u);
    if (wrml_ui_squeeze(&g_sqK, &g_sqOff)) anchor_of(&k2, &sh);
    g_hudMode = savedHud;
    g_elDepth = sd; memcpy(g_elStack, saved, sizeof saved);
    out[0] = px[0] * k2 + sh; out[2] = px[1] * k2 + sh;
    out[1] = py[0]; out[3] = py[1];
    return 1;
}

static void c_ui_tree(int argc, const char **argv, const char *args, void *u)
{
    const int n = wrml_ui_refresh();
    const char *filter = argc > 1 ? argv[1] : NULL;
    int under = -1;
    for (int i = 0; i < n; ++i) {
        const char *nm, *ty; float b[4]; uint32_t fl; int par, dep;
        wrml_ui_info(i, &nm, &ty, b, &fl, &par, &dep);
        if (filter) {
            if (under < 0 && !_stricmp(nm, filter)) under = dep;
            else if (under >= 0 && dep <= under) under = -2;
            if (under < 0) continue;
        }
        wrml_con_print("%*s%s  [%s]  %.0f,%.0f - %.0f,%.0f%s", dep * 2, "", nm, ty, b[0], b[1], b[2], b[3],
                       (fl & 0x2000u) ? "  hidden" : "");
        wrml_log("ui", "%*s%s [%s] %.1f %.1f %.1f %.1f flags %08X", dep * 2, "", nm, ty, b[0], b[1], b[2], b[3], fl);
    }
    wrml_con_print("%d UI elements (also in wrml.log)", n);
}

void wrml_ui_tree_init(void)
{
    wrml_cmd_register("ui_tree", c_ui_tree, NULL, "ui_tree [element] - the game's UI elements (ui.tpl): name, class, box");
}
