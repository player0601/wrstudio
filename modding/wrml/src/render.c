#include "wrml_internal.h"
#include <string.h>
#include <stdio.h>

#define GV(T, a) (*(T *)(uintptr_t)(a))

typedef void  (WR_THISCALL *RenderFn)(void *);
typedef void *(WR_THISCALL *GetFontFn)(void *, const char *);
typedef void *(WR_THISCALL *PrintWFn)(void *, float *ret, void *cam, const wchar_t *, float, float,
                                      uint32_t, const float *scale, int flags);
typedef void *(WR_THISCALL *SizeWFn)(void *, float *ret, const wchar_t *, const float *scale, int flags);
typedef void  (WR_THISCALL *QuadFn)(void *, void *cam, float, float, float, float, float, float,
                                    float, float, float, void *cfg);
typedef void  (WR_THISCALL *MtlFn)(void *, void *tex);

static RenderFn o_render;
static int g_inRender;

static const char *FONTS[3] = { "font_s", "font_b", "font_h" };

static void *ui(void) { return GV(void *, G_UI_SYSTEM); }
static void *ui_cam(void) { void *u = ui(); return u ? WR_PTR(u, OFS_UI_CAMERA) : NULL; }

static void *font(int f)
{
    void *mgr = GV(void *, G_FONT_MANAGER);
    if (!mgr) return NULL;
    if (f < 0 || f > 2) f = 1;
    return ((GetFontFn)(uintptr_t)F_FONT_GET)(mgr, FONTS[f]);
}

void wrml_screen_size(int *w, int *h)
{
    if (w) *w = GV(int, G_SCREEN_DX);
    if (h) *h = GV(int, G_SCREEN_DX + 4);
}

#define TEXT_BASE 2.8f

static void ui_scale(float s, float out[2])
{
    void *u = ui();
    s *= TEXT_BASE;
    out[0] = (u ? WR_F32(u, OFS_UI_SCALE) : 1.0f) * s;
    out[1] = (u ? WR_F32(u, OFS_UI_SCALE + 4) : 1.0f) * s;
    float k;
    if (wrml_ui_squeeze(&k, NULL)) out[0] *= k;
    if (out[0] <= 0.0f) out[0] = s;
    if (out[1] <= 0.0f) out[1] = s;
}

int wrml_draw_text(float x, float y, uint32_t argb, const wchar_t *text, int flags, float scale, int f)
{
    if (!g_inRender || !text) return 0;
    void *cam = ui_cam(), *fo = font(f);
    if (!cam || !fo) return 0;
    float sc[2], ret[2];
    ui_scale(scale > 0.0f ? scale : 1.0f, sc);
    ((PrintWFn)(uintptr_t)F_FONT_PRINTW)(fo, ret, cam, text, x, y, argb, sc, flags & 3);
    return 1;
}

int wrml_text_width(const wchar_t *text, float scale, int f)
{
    void *fo = font(f);
    if (!fo || !text) return 0;
    float sc[2], ret[2] = { 0, 0 };
    ui_scale(scale > 0.0f ? scale : 1.0f, sc);
    ((SizeWFn)(uintptr_t)F_FONT_SIZEW)(fo, ret, text, sc, 0);
    return (int)ret[0];
}

int wrml_text_height(float scale, int f)
{
    void *fo = font(f);
    float sc[2], ret[2] = { 0, 0 };
    ui_scale(scale > 0.0f ? scale : 1.0f, sc);
    if (fo) ((SizeWFn)(uintptr_t)F_FONT_SIZEW)(fo, ret, L"Wg|", sc, 0);
    if (ret[1] <= 1.0f) {
        int sw, sh; wrml_screen_size(&sw, &sh);
        ret[1] = 16.0f * scale * (sh > 0 ? sh / 480.0f : 1.0f);
    }
    return (int)(ret[1] + 0.5f);
}

int wrml_draw_image(void *tex, float x, float y, float w, float h, uint32_t argb)
{
    if (!g_inRender || !tex) return 0;
    void *cam = ui_cam(), *drv = GV(void *, G_REND_DRV);
    if (!cam || !drv) return 0;
    uint8_t cfg[0x100];
    memset(cfg, 0, sizeof cfg);
    ((MtlFn)(uintptr_t)F_REND_CFG_MTL1)(cfg, tex);
    WR_U32(cfg, 0xB8) = 0x80AFu;
    WR_U32(cfg, 0xBC) = argb;
    const float z = WR_F32(cam, OFS_CAM_Z);
    ((QuadFn)(uintptr_t)F_REND_QUAD)(drv, cam, x, y, 0.0f, 0.0f, x + w, y + h, 1.0f, 1.0f, z, cfg);
    return 1;
}

typedef void (WR_THISCALL *LineFn)(void *, void *cam, const WRML_V3 *, const WRML_V3 *, uint32_t);
int wrml_draw_line3d(const WRML_V3 *a, const WRML_V3 *b, uint32_t argb)
{
    if (!g_inRender || !a || !b) return 0;
    void *cam = GV(void *, G_CAMERA), *drv = GV(void *, G_REND_DRV);
    if (!cam || !drv) return 0;
    WRML_V3 p = *a, q = *b;
    ((LineFn)(uintptr_t)F_REND_LINE)(drv, cam, &p, &q, argb);
    return 1;
}

extern int wrml_con_is_open(void);
extern int wrml_con_line_count(void);
extern const char *wrml_con_line(int i);
extern const char *wrml_con_input(void);
extern int wrml_con_scroll(void);

#define CON_FONT  2
static int g_cvConScale;
#define CON_SCALE (g_cvConScale ? wrml_cvar_float(g_cvConScale) : 0.55f)
static void draw_line(float x, float y, uint32_t c, const char *s)
{
    wchar_t w[200];
    int i = 0;
    for (; s[i] && i < 199; ++i) w[i] = (wchar_t)(unsigned char)s[i];
    w[i] = 0;
    wrml_draw_text(x, y, c, w, 0, CON_SCALE, CON_FONT);
}

void wrml_render_cvars(void)
{
    g_cvConScale = wrml_cvar_register("con_textscale", "0.55", 0, "console text size (1.0 = HUD text)");
}

static void draw_console(void)
{
    if (!wrml_con_is_open()) return;
    int sw, sh;
    wrml_screen_size(&sw, &sh);
    if (sw <= 0 || sh <= 0) { sw = 640; sh = 480; }
    const float lh = (float)wrml_text_height(CON_SCALE, CON_FONT) * 1.1f;
    const float bottom = sh * 0.5f;
    const int rows = (int)(bottom / lh) - 2;
    const int n = wrml_con_line_count();
    const int last = n - 1 - wrml_con_scroll();
    float y = bottom - 2.0f * lh;
    if (wrml_con_scroll() > 0) y -= lh;
    for (int i = last; i >= 0 && i > last - rows; --i, y -= lh)
        draw_line(8.0f, y, 0xFFE0E0E0u, wrml_con_line(i));
    if (wrml_con_scroll() > 0) {
        char more[64];
        snprintf(more, sizeof more, "-- %d more below (PgDn, wheel, Ctrl+End) --", wrml_con_scroll());
        draw_line(8.0f, bottom - 2.0f * lh, 0xFF909090u, more);
    }
    char in[300];
    snprintf(in, sizeof in, "] %s_", wrml_con_input());
    draw_line(8.0f, bottom - lh, 0xFFFFD040u, in);
}

extern void wrml_fire_render(void);

static void WR_THISCALL hk_render(void *self)
{
    wrml_ui_render_begin();
    o_render(self);
    wrml_ui_render_end();
    if (!(GV(uint32_t, G_APPSTATE) & 1u)) return;
    g_inRender = 1;
    wrml_fire_render();
    draw_console();
    g_inRender = 0;
}

int wrml_render_init(void)
{
    return wrml_hook_vtable(VT_UI_SYSTEM, VS_UI_RENDER, 0x00505260u, (void *)hk_render, (void **)&o_render);
}

#ifdef WRML_SELFTEST
void wrml_render_test_enter(int on) { g_inRender = on; }
#endif
