#include <map>
#include <cmath>
#include "wramx.h"
#include "wr_addr.h"

#define NATIVE(name) static cell AMX_NATIVE_CALL n_##name(AMX *amx, const cell *params)
#define P(i) params[i]
#define NUMPARAMS ((int)(params[0] / (cell)sizeof(cell)))
#define GV(T, a) (*(T *)(uintptr_t)(a))

static std::wstring widen(const std::string &s)
{
    std::wstring w;
    w.reserve(s.size());
    for (unsigned char c : s) w += (wchar_t)c;
    return w;
}

static std::map<std::string, void *> g_tex;
static void *texture(const std::string &name)
{
    auto it = g_tex.find(name);
    if (it != g_tex.end()) return it->second;
    void *t = g_api->LoadTexture(name.c_str());
    g_tex[name] = t;
    return t;
}
void game_level_reset_textures() { g_tex.clear(); }

static bool hud_hidden() { return WRML_HAS(g_api, HudHidden) && g_api->HudHidden(); }
NATIVE(wr_hud_is_hidden) { return hud_hidden(); }
NATIVE(wr_draw_text)
{
    if (!g_drawActive || hud_hidden()) return 0;
    std::string s = amx_format(amx, params, 4);
    return g_api->DrawText(c2f(P(1)), c2f(P(2)), (uint32_t)P(3), widen(s).c_str(), 0, 1.0f, WRML_FONT_HUGE);
}

NATIVE(wr_draw_text_ex)
{
    if (!g_drawActive || hud_hidden()) return 0;
    std::string s = amx_format(amx, params, 7);
    return g_api->DrawText(c2f(P(1)), c2f(P(2)), (uint32_t)P(3), widen(s).c_str(), (int)P(4), c2f(P(5)), (int)P(6));
}

NATIVE(wr_draw_image)
{
    if (!g_drawActive) return 0;
    void *t = texture(amx_string(amx, P(1)));
    if (!t) return 0;
    return g_api->DrawImage(t, c2f(P(2)), c2f(P(3)), c2f(P(4)), c2f(P(5)), NUMPARAMS >= 6 ? (uint32_t)P(6) : 0xFFFFFFFFu);
}

NATIVE(wr_draw_image_uv)
{
    if (!g_drawActive || !WRML_HAS(g_api, DrawImageUV)) return 0;
    void *t = texture(amx_string(amx, P(1)));
    if (!t) return 0;
    return g_api->DrawImageUV(t, c2f(P(2)), c2f(P(3)), c2f(P(4)), c2f(P(5)), c2f(P(6)), c2f(P(7)), c2f(P(8)), c2f(P(9)),
                              NUMPARAMS >= 10 ? (uint32_t)P(10) : 0xFFFFFFFFu);
}

NATIVE(wr_text_height)
{
    return g_api->TextHeight(NUMPARAMS >= 1 ? c2f(P(1)) : 1.0f, NUMPARAMS >= 2 ? (int)P(2) : WRML_FONT_HUGE);
}

NATIVE(wr_text_width)
{
    std::string s = amx_string(amx, P(1));
    return g_api->TextWidth(widen(s).c_str(), NUMPARAMS >= 2 ? c2f(P(2)) : 1.0f, NUMPARAMS >= 3 ? (int)P(3) : WRML_FONT_HUGE);
}

NATIVE(wr_screen_size)
{
    int w, h;
    g_api->ScreenSize(&w, &h);
    if (cell *a = amx_Address(amx, P(1))) *a = w;
    if (cell *b = amx_Address(amx, P(2))) *b = h;
    return 1;
}

NATIVE(wr_precache_texture) { return texture(amx_string(amx, P(1))) != nullptr; }

NATIVE(wr_screen_tint) { g_api->ScreenTint((uint32_t)P(1)); return 1; }

struct HudMsg { std::string text; float x, y; uint32_t rgb; float in, hold, out, t; bool live; };
static HudMsg g_hud[8];
static HudMsg g_next{"", -1.0f, 0.35f, 0x00C86400u, 0.1f, 5.0f, 0.2f, 0, false};
static int g_nextChannel = -1, g_autoChannel;

NATIVE(set_hudmessage)
{
    const int n = NUMPARAMS;
    int r = n >= 1 ? (int)P(1) : 200, g = n >= 2 ? (int)P(2) : 100, b = n >= 3 ? (int)P(3) : 0;
    g_next.rgb = ((uint32_t)(r & 255) << 16) | ((uint32_t)(g & 255) << 8) | (uint32_t)(b & 255);
    g_next.x = n >= 4 ? c2f(P(4)) : -1.0f;
    g_next.y = n >= 5 ? c2f(P(5)) : 0.35f;
    g_next.hold = n >= 8 ? c2f(P(8)) : 12.0f;
    g_next.in = n >= 9 ? c2f(P(9)) : 0.1f;
    g_next.out = n >= 10 ? c2f(P(10)) : 0.2f;
    g_nextChannel = n >= 11 ? (int)P(11) : -1;
    return 1;
}

NATIVE(show_hudmessage)
{
    int ch = g_nextChannel;
    if (ch < 1 || ch > 8) { ch = 1 + (g_autoChannel++ % 4); }
    HudMsg &m = g_hud[ch - 1];
    m = g_next;
    m.text = amx_format(amx, params, 2);
    m.t = 0;
    m.live = true;
    return ch;
}

void hud_frame(float dt)
{
    for (HudMsg &m : g_hud) {
        if (!m.live) continue;
        m.t += dt;
        if (m.t > m.in + m.hold + m.out) m.live = false;
    }
}

void hud_draw()
{
    int sw, sh;
    g_api->ScreenSize(&sw, &sh);
    if (sw <= 0) return;
    for (HudMsg &m : g_hud) {
        if (!m.live) continue;
        float a = 1.0f;
        if (m.t < m.in && m.in > 0) a = m.t / m.in;
        else if (m.t > m.in + m.hold && m.out > 0) a = 1.0f - (m.t - m.in - m.hold) / m.out;
        if (a < 0) a = 0;
        const uint32_t col = ((uint32_t)(a * 255.0f) << 24) | m.rgb;

        float y = m.y < 0 ? sh * 0.5f : m.y * (float)sh;
        size_t start = 0;
        while (start <= m.text.size()) {
            size_t nl = m.text.find('\n', start);
            std::string line = m.text.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
            std::wstring w = widen(line);
            if (m.x < 0) g_api->DrawText(sw * 0.5f, y, col, w.c_str(), WRML_TEXT_CENTER, 1.0f, WRML_FONT_HUGE);
            else g_api->DrawText(m.x * (float)sw, y, col, w.c_str(), WRML_TEXT_LEFT, 1.0f, WRML_FONT_HUGE);
            y += 20.0f * (sh / 480.0f);
            if (nl == std::string::npos) break;
            start = nl + 1;
        }
    }
}

#ifndef OFS_CUR_FLAGS
#define OFS_CUR_FLAGS 0
#define OFS_CUR_COLOR 0x24
#define OFS_CUR_SCALE 0x28
#define OFS_CUR_TABLE 0x34
#endif
static int      g_xShow = -1;
static uint32_t g_xColor;
static float    g_xScale;
static void    *g_xTex;
static std::string g_xTexName;
static int      g_xTexSlot = -1;
static void    *g_xTexOrig;

static void restore_cursor_tex()
{
    if (g_xTexSlot < 0) return;
    uint8_t *table = (uint8_t *)WR_PTR((void *)(uintptr_t)G_CURSOR, OFS_CUR_TABLE);
    if (table) WR_PTR(table, g_xTexSlot * 16 + 0xC) = g_xTexOrig;
    g_xTexSlot = -1;
}

static void apply_cursor()
{
    uint8_t *cur = (uint8_t *)(uintptr_t)G_CURSOR;
    if (g_xColor) WR_U32(cur, OFS_CUR_COLOR) = g_xColor;
    if (g_xScale > 0) WR_F32(cur, OFS_CUR_SCALE) = g_xScale;
    if (!g_xTex && !g_xTexName.empty()) g_xTex = texture(g_xTexName);
    if (g_xTex) {
        int slot = WR_I32(cur, 4);
        uint8_t *table = (uint8_t *)WR_PTR(cur, OFS_CUR_TABLE);
        if (table && slot >= 0 && slot < 16) {
            if (slot != g_xTexSlot) { restore_cursor_tex(); g_xTexSlot = slot; g_xTexOrig = WR_PTR(table, slot * 16 + 0xC); }
            WR_PTR(table, slot * 16 + 0xC) = g_xTex;
        }
    }
    if (g_xShow == 0) WR_U32(cur, OFS_CUR_FLAGS) |= 0x10u;
    else if (g_xShow == 1) WR_U32(cur, OFS_CUR_FLAGS) &= ~0x10u;
}

NATIVE(wr_crosshair_show)  { g_xShow = (int)P(1); return 1; }
NATIVE(wr_crosshair_color) { g_xColor = (uint32_t)P(1); return 1; }
NATIVE(wr_crosshair_scale) { g_xScale = c2f(P(1)); return 1; }
NATIVE(wr_crosshair_image)
{
    std::string n = amx_string(amx, P(1));
    restore_cursor_tex();
    g_xTexName = n;
    g_xTex = n.empty() ? nullptr : texture(n);
    return n.empty() || g_xTex != nullptr;
}
NATIVE(wr_crosshair_pos)
{
    uint8_t *cur = (uint8_t *)(uintptr_t)G_CURSOR;
    if (cell *x = amx_Address(amx, P(1))) *x = f2c(WR_F32(cur, 8));
    if (cell *y = amx_Address(amx, P(2))) *y = f2c(WR_F32(cur, 0xC));
    return 1;
}

typedef void (WR_THISCALL *FovFn)(void *, float);
static float g_fov;
static bool g_fovBack;

static void *camera() { return GV(void *, G_CAMERA); }
static bool player_zoomed()
{
    void *p = g_api->Player();
    return p && (WR_U32(p, OFS_PLR_MOVEFLAGS) & 0x20000000u);
}

static float mapped(float deg) { return g_api->ViewMapFov ? g_api->ViewMapFov(deg, 1) : deg; }
NATIVE(wr_set_fov)
{
    g_fovBack = false;
    g_fov = c2f(P(1));
    if (g_fov < 1.0f) g_fov = 1.0f;
    if (g_fov > 170.0f) g_fov = 170.0f;
    if (void *c = camera()) ((FovFn)(uintptr_t)F_CAM_SET_FOV)(c, mapped(g_fov));
    return 1;
}
NATIVE(wr_reset_fov)
{
    g_fov = 0;
    g_fovBack = player_zoomed();
    if (!g_fovBack) g_api->ViewFov(g_api->ViewGetFov());
    return 1;
}
NATIVE(wr_is_zoomed) { return player_zoomed(); }
NATIVE(wr_get_fov) { void *c = camera(); return f2c(c ? WR_F32(c, OFS_CAM_FOV) : 75.0f); }
NATIVE(wr_set_base_fov) { return g_api->ViewFov(c2f(P(1))); }
NATIVE(wr_get_base_fov) { return f2c(g_api->ViewGetFov()); }
NATIVE(wr_widescreen) { return g_api->ViewWidescreen((int)P(1)); }
NATIVE(wr_is_widescreen) { return g_api->ViewIsWidescreen(); }

NATIVE(wr_hud_show) { return P(2) && hud_hidden() ? 0 : g_api->HudSet(amx_string(amx, P(1)).c_str(), 0, P(2) ? 1u : 0u); }
NATIVE(wr_hud_color) { return g_api->HudSet(amx_string(amx, P(1)).c_str(), 1, (uint32_t)P(2)); }
NATIVE(wr_hud_text_color) { return g_api->HudSet(amx_string(amx, P(1)).c_str(), 2, (uint32_t)P(2)); }
NATIVE(wr_hud_alpha) { return g_api->HudSet(amx_string(amx, P(1)).c_str(), 3, (uint32_t)P(2)); }
NATIVE(wr_hud_visible) { return g_api->HudVisible(amx_string(amx, P(1)).c_str()); }
NATIVE(wr_hud_texture)
{
    void *t = texture(amx_string(amx, P(2)));
    return t ? g_api->HudTexture(amx_string(amx, P(1)).c_str(), t) : 0;
}
NATIVE(wr_hud_text)
{
    std::string s = amx_format(amx, params, 2);
    return g_api->HudText(amx_string(amx, P(1)).c_str(), widen(s).c_str());
}
NATIVE(wr_hud_icon)
{
    std::string tn = NUMPARAMS >= 2 ? amx_string(amx, P(2)) : std::string();
    void *t = tn.empty() ? nullptr : texture(tn);
    if (!tn.empty() && !t) return 0;
    return g_api->HudIcon(amx_string(amx, P(1)).c_str(), t, NUMPARAMS >= 3 ? (uint32_t)P(3) : 0u);
}
NATIVE(wr_hud_flash) { return g_api->HudPulse(amx_string(amx, P(1)).c_str()); }

NATIVE(wr_ui_widescreen) { return g_api->UiWidescreen(NUMPARAMS >= 1 ? (int)P(1) : -1); }
NATIVE(wr_clear_void)    { return g_api->ClearVoid((int)P(1)); }
NATIVE(wr_ui_count)      { return g_api->UiRefresh(); }

NATIVE(wr_ui_info)
{
    const char *nm = nullptr, *cl = nullptr; float b[4]; uint32_t fl = 0; int par = -1, dep = 0;
    if (!g_api->UiInfo((int)P(1), &nm, &cl, b, &fl, &par, &dep)) return 0;
    amx_set_string(amx, P(2), nm ? nm : "", (int)P(3));
    amx_set_string(amx, P(4), cl ? cl : "", (int)P(5));
    if (cell *o = amx_Address(amx, P(6))) for (int i = 0; i < 4; ++i) o[i] = f2c(b[i]);
    if (NUMPARAMS >= 7) if (cell *o = amx_Address(amx, P(7))) *o = (cell)fl;
    if (NUMPARAMS >= 8) if (cell *o = amx_Address(amx, P(8))) *o = par;
    if (NUMPARAMS >= 9) if (cell *o = amx_Address(amx, P(9))) *o = dep;
    return 1;
}
NATIVE(wr_ui_find)
{
    std::string want = amx_string(amx, P(1));
    int n = g_api->UiRefresh();
    for (int i = 0; i < n; ++i) {
        const char *nm = nullptr;
        if (g_api->UiInfo(i, &nm, nullptr, nullptr, nullptr, nullptr, nullptr) && nm && !_stricmp(nm, want.c_str())) return i;
    }
    return -1;
}
NATIVE(wr_hud_move)       { return g_api->HudMove(amx_string(amx, P(1)).c_str(), c2f(P(2)), c2f(P(3)), NUMPARAMS >= 4 ? c2f(P(4)) : 1.0f); }
NATIVE(wr_hud_move_reset) { g_api->HudMoveReset(); return 1; }
NATIVE(wr_hud_screen_box)
{
    float b[4];
    if (!g_api->HudScreenBox(amx_string(amx, P(1)).c_str(), b)) return 0;
    if (cell *o = amx_Address(amx, P(2))) for (int i = 0; i < 4; ++i) o[i] = f2c(b[i]);
    return 1;
}
NATIVE(wr_ent_cppclass)
{
    void *e = (void *)(intptr_t)P(1);
    if (!e || !g_api->EntIsValid(e)) return 0;
    std::string n = g_api->RttiName(e);
    amx_set_string(amx, P(2), n, (int)P(3));
    return (cell)n.size();
}

NATIVE(wr_music_layer)
{
    return g_api->LayerPlay((int)P(1), amx_string(amx, P(2)).c_str(), NUMPARAMS >= 3 ? c2f(P(3)) : 0.0f,
                            NUMPARAMS >= 4 ? (int)P(4) : 1);
}
NATIVE(wr_music_layer_stop)       { return g_api->LayerStop((int)P(1)); }
NATIVE(wr_music_layer_volume)     { return g_api->LayerVolume((int)P(1), c2f(P(2)), NUMPARAMS >= 3 ? c2f(P(3)) : 0.0f); }
NATIVE(wr_music_layer_get_volume) { return f2c(g_api->LayerGetVolume((int)P(1))); }
NATIVE(wr_music_layer_playing)    { return g_api->LayerPlaying((int)P(1)); }
NATIVE(wr_music_layer_rate)       { return g_api->LayerRate((int)P(1), c2f(P(2))); }
NATIVE(wr_music_fade)             { return g_api->MusicFade(c2f(P(1)), c2f(P(2))); }
NATIVE(wr_menu_open) { return (*(uint32_t *)(uintptr_t)G_APPSTATE & 0x1000u) != 0; }
NATIVE(wr_mp_mode)   { return g_api->MpMode(); }
NATIVE(wr_mp_player_count)
{
    int n = 0;
    for (void *p = g_api->MpNextPlayer(nullptr); p && n < 64; p = g_api->MpNextPlayer(p)) ++n;
    return n;
}
NATIVE(wr_set_pain_colors) { return g_api->PainColors((uint32_t)P(1), (uint32_t)P(2)); }
NATIVE(wr_set_damage_flash) { return g_api->DamageFlash((uint32_t)P(1), c2f(P(2))); }
NATIVE(wr_show_pain) { return g_api->ShowPain((uint32_t)P(1), NUMPARAMS >= 2 ? c2f(P(2)) : 0.3f); }

NATIVE(wr_sound_pitch) { return g_api->SoundPitch(c2f(P(1))); }
NATIVE(wr_get_sound_pitch) { return f2c(g_api->SoundGetPitch()); }
NATIVE(wr_sound_reload) { return g_api->SoundRescan(); }
NATIVE(wr_music_rate) { return g_api->MusicRate(c2f(P(1))); }
NATIVE(wr_get_music_rate) { return f2c(g_api->MusicGetRate()); }
NATIVE(wr_get_music_volume) { return f2c(g_api->MusicGetVolume()); }

typedef void (WR_THISCALL *HudFrameFn)(void *, int);
NATIVE(wr_scope_overlay)
{
    void *ui = GV(void *, G_UI_SYSTEM);
    if (!ui) return 0;
    ((HudFrameFn)((void **)WR_PTR(ui, 0))[7])(ui, P(1) ? 1 : 0);
    return 1;
}

NATIVE(wr_play_sound)
{
    return g_api->PlaySound(amx_string(amx, P(1)).c_str(), nullptr, NUMPARAMS >= 2 ? c2f(P(2)) : 0.0f);
}
NATIVE(wr_play_sound_at)
{
    cell *o = amx_Address(amx, P(2));
    WRML_V3 v = { c2f(o[0]), c2f(o[1]), c2f(o[2]) };
    return g_api->PlaySound(amx_string(amx, P(1)).c_str(), &v, NUMPARAMS >= 3 ? c2f(P(3)) : 0.0f);
}
NATIVE(wr_remap_sound) { return g_api->RemapSound(amx_string(amx, P(1)).c_str(), amx_string(amx, P(2)).c_str()); }

void game_frame_post_hud()
{
    apply_cursor();
    if (g_fovBack && !player_zoomed()) { g_fovBack = false; g_api->ViewFov(g_api->ViewGetFov()); }
    if (g_fov > 0 && !player_zoomed())
        if (void *c = camera())
            if (fabsf(WR_F32(c, OFS_CAM_FOV) - mapped(g_fov)) > 0.01f) ((FovFn)(uintptr_t)F_CAM_SET_FOV)(c, mapped(g_fov));
}

void game_level_reset_hud()
{
    g_xTexSlot = -1;
    g_tex.clear();
    g_xTex = nullptr;
}

static const AMX_NATIVE_INFO LIST[] = {
    {"wr_draw_text", n_wr_draw_text},
    {"wr_draw_text_ex", n_wr_draw_text_ex},
    {"wr_draw_image", n_wr_draw_image}, {"wr_draw_image_uv", n_wr_draw_image_uv}, {"wr_text_height", n_wr_text_height},
    {"wr_hud_is_hidden", n_wr_hud_is_hidden}, {"wr_is_zoomed", n_wr_is_zoomed},
    {"wr_text_width", n_wr_text_width},
    {"wr_screen_size", n_wr_screen_size},
    {"wr_precache_texture", n_wr_precache_texture},
    {"wr_screen_tint", n_wr_screen_tint},
    {"set_hudmessage", n_set_hudmessage},
    {"show_hudmessage", n_show_hudmessage},
    {"wr_crosshair_show", n_wr_crosshair_show},
    {"wr_crosshair_color", n_wr_crosshair_color},
    {"wr_crosshair_scale", n_wr_crosshair_scale},
    {"wr_crosshair_image", n_wr_crosshair_image},
    {"wr_crosshair_pos", n_wr_crosshair_pos},
    {"wr_set_fov", n_wr_set_fov},
    {"wr_reset_fov", n_wr_reset_fov},
    {"wr_get_fov", n_wr_get_fov},
    {"wr_set_base_fov", n_wr_set_base_fov}, {"wr_get_base_fov", n_wr_get_base_fov},
    {"wr_widescreen", n_wr_widescreen}, {"wr_is_widescreen", n_wr_is_widescreen},
    {"wr_hud_show", n_wr_hud_show}, {"wr_hud_color", n_wr_hud_color}, {"wr_hud_text_color", n_wr_hud_text_color},
    {"wr_hud_alpha", n_wr_hud_alpha}, {"wr_hud_visible", n_wr_hud_visible}, {"wr_hud_texture", n_wr_hud_texture},
    {"wr_hud_text", n_wr_hud_text},
    {"wr_ui_widescreen", n_wr_ui_widescreen}, {"wr_clear_void", n_wr_clear_void}, {"wr_ui_count", n_wr_ui_count},
    {"wr_ui_info", n_wr_ui_info}, {"wr_ui_find", n_wr_ui_find}, {"wr_hud_move", n_wr_hud_move},
    {"wr_hud_move_reset", n_wr_hud_move_reset}, {"wr_hud_screen_box", n_wr_hud_screen_box},
    {"wr_menu_open", n_wr_menu_open},
    {"wr_music_layer", n_wr_music_layer}, {"wr_music_layer_stop", n_wr_music_layer_stop},
    {"wr_music_layer_volume", n_wr_music_layer_volume}, {"wr_music_layer_get_volume", n_wr_music_layer_get_volume},
    {"wr_music_layer_playing", n_wr_music_layer_playing}, {"wr_music_layer_rate", n_wr_music_layer_rate},
    {"wr_music_fade", n_wr_music_fade}, {"wr_ent_cppclass", n_wr_ent_cppclass}, {"wr_mp_mode", n_wr_mp_mode}, {"wr_mp_player_count", n_wr_mp_player_count}, {"wr_hud_icon", n_wr_hud_icon}, {"wr_hud_flash", n_wr_hud_flash},
    {"wr_set_pain_colors", n_wr_set_pain_colors}, {"wr_set_damage_flash", n_wr_set_damage_flash},
    {"wr_show_pain", n_wr_show_pain},
    {"wr_sound_pitch", n_wr_sound_pitch}, {"wr_get_sound_pitch", n_wr_get_sound_pitch},
    {"wr_sound_reload", n_wr_sound_reload},
    {"wr_music_rate", n_wr_music_rate}, {"wr_get_music_rate", n_wr_get_music_rate},
    {"wr_get_music_volume", n_wr_get_music_volume},
    {"wr_scope_overlay", n_wr_scope_overlay},
    {"wr_play_sound", n_wr_play_sound},
    {"wr_play_sound_at", n_wr_play_sound_at},
    {"wr_remap_sound", n_wr_remap_sound},
    {nullptr, nullptr},
};

int register_hud_natives(AMX *amx) { return amx_Register(amx, LIST, -1); }
