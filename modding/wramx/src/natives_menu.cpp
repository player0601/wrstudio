#include "wramx.h"

#define NATIVE(name) static cell AMX_NATIVE_CALL n_##name(AMX *amx, const cell *params)
#define P(i) params[i]
#define NUMPARAMS ((int)(params[0] / (cell)sizeof(cell)))

enum { MENU_EXIT = -3, MENU_BACK = -2, MENU_MORE = -1 };
enum { MPROP_PERPAGE = 1, MPROP_BACKNAME, MPROP_NEXTNAME, MPROP_EXITNAME, MPROP_TITLE, MPROP_EXIT };

struct MenuItem { std::string name, info; int access; };
struct Menu {
    Plugin *plugin = nullptr;
    std::string title, handler;
    std::vector<MenuItem> items;
    int perPage = 7;
    bool exit = true, alive = true;
    std::string back = "Back", next = "More", exitName = "Exit";
};
static std::vector<Menu> g_menus;
static int g_open = -1, g_page = 0;

static Menu *get(cell id) { return (id >= 0 && id < (cell)g_menus.size() && g_menus[(size_t)id].alive) ? &g_menus[(size_t)id] : nullptr; }

static int pages(const Menu &m)
{
    int n = (int)m.items.size();
    return n == 0 ? 1 : (n + m.perPage - 1) / m.perPage;
}

static bool g_holdNumbers = false;

static void close_menu()
{
    g_open = -1;
    g_holdNumbers = true;
}

static bool number_held()
{
    for (int k = 0x02; k <= 0x0B; ++k) if (g_api->KeyDown(k)) return true;
    return false;
}

static void call_handler(Menu &m, cell menu, cell item)
{
    Plugin *p = m.plugin;
    std::string h = m.handler;
    call_public_by_name(p, h.c_str(), {A(1), A(menu), A(item)});
}

void menus_frame()
{
    Menu *m = get(g_open);
    if (!m && g_open >= 0) close_menu();
    if (g_open < 0) {
        if (g_holdNumbers && !number_held()) {
            g_holdNumbers = false;
            g_api->BlockGameInput(g_timeToken, WRML_BLOCK_NONE);
        }
        return;
    }
    if (!g_api->GameplayActive()) return;
    int key = 0;
    for (int k = 0x02; k <= 0x0B; ++k)
        if (g_api->KeyPressed(k)) { key = k - 0x01; break; }
    if (!key) return;
    const cell menu = g_open;
    const int n = (int)m->items.size();
    const int start = g_page * m->perPage;
    const int onPage = std::min(m->perPage, n - start);
    if (key >= 1 && key <= onPage) {
        close_menu();
        call_handler(*m, menu, start + key - 1);
    } else if (key == 8 && m->perPage == 7 && g_page > 0) {
        --g_page;
    } else if (key == 9 && m->perPage == 7 && g_page + 1 < pages(*m)) {
        ++g_page;
    } else if (key == 10 && m->exit) {
        close_menu();
        call_handler(*m, menu, MENU_EXIT);
    }
}

static uint32_t colour(char c)
{
    switch (c) {
    case 'y': return 0xFFFFD040u;
    case 'r': return 0xFFFF4040u;
    case 'd': return 0xFF909090u;
    case 'g': return 0xFF60FF60u;
    default:  return 0xFFFFFFFFu;
    }
}

static float draw_coloured(float x, float y, const std::string &s, uint32_t col, float scale)
{
    std::wstring seg;
    auto flush = [&]() {
        if (seg.empty()) return;
        g_api->DrawText(x, y, col, seg.c_str(), WRML_TEXT_LEFT, scale, WRML_FONT_HUGE);
        x += (float)g_api->TextWidth(seg.c_str(), scale, WRML_FONT_HUGE);
        seg.clear();
    };
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '^' && i + 1 < s.size() && strchr("wyrdg", s[i + 1])) { flush(); col = colour(s[++i]); continue; }
        if (s[i] == '\r') { flush(); col = colour('r'); continue; }
        if (s[i] == '\n') continue;
        seg += (wchar_t)(unsigned char)s[i];
    }
    flush();
    return x;
}

void menus_draw()
{
    Menu *m = get(g_open);
    if (!m) return;
    int sw, sh;
    g_api->ScreenSize(&sw, &sh);
    if (sw <= 0) { sw = 640; sh = 480; }
    static int cv = 0;
    if (!cv) cv = g_api->CvarRegister("wr_menu_scale", "0.8", 0, "menu text size (1.0 = HUD text)");
    float scale = g_api->CvarGetFloat(cv);
    if (scale <= 0.05f) scale = 0.8f;
    const float lh = (float)g_api->TextHeight(scale, WRML_FONT_HUGE) * 1.15f;
    float x = sw * 0.03f, y = sh * 0.33f;

    char head[32];
    snprintf(head, sizeof head, "  ^d%d/%d", g_page + 1, pages(*m));
    std::string title = m->title + (pages(*m) > 1 ? head : "");
    draw_coloured(x, y, title, colour('y'), scale);
    y += lh * 1.5f;

    const int n = (int)m->items.size();
    const int start = g_page * m->perPage;
    for (int i = 0; i < m->perPage && start + i < n; ++i, y += lh) {
        char num[16];
        snprintf(num, sizeof num, "^r%d. ^w", i + 1);
        draw_coloured(x, y, num + m->items[(size_t)(start + i)].name, 0xFFFFFFFFu, scale);
    }
    y += lh * 0.5f;
    if (m->perPage == 7) {
        if (g_page > 0) { draw_coloured(x, y, "^r8. ^w" + m->back, 0xFFFFFFFFu, scale); y += lh; }
        if (g_page + 1 < pages(*m)) { draw_coloured(x, y, "^r9. ^w" + m->next, 0xFFFFFFFFu, scale); y += lh; }
    }
    if (m->exit) draw_coloured(x, y, "^r0. ^w" + m->exitName, 0xFFFFFFFFu, scale);
}

void menus_remove_plugin(Plugin *p)
{
    for (size_t i = 0; i < g_menus.size(); ++i)
        if (g_menus[i].plugin == p) {
            g_menus[i].alive = false;
            if ((int)i == g_open) close_menu();
        }
}

NATIVE(menu_create)
{
    Menu m;
    m.plugin = plugin_of(amx);
    m.title = amx_string(amx, P(1));
    m.handler = amx_string(amx, P(2));
    int idx;
    if (amx_FindPublic(amx, m.handler.c_str(), &idx) != AMX_ERR_NONE)
        return amx_error(amx, "menu_create: handler \"%s\" not found", m.handler.c_str());
    for (size_t i = 0; i < g_menus.size(); ++i)
        if (!g_menus[i].alive && (int)i != g_open) {
            g_menus[i] = m;
            return (cell)i;
        }
    g_menus.push_back(m);
    return (cell)g_menus.size() - 1;
}

NATIVE(menu_additem)
{
    Menu *m = get(P(1));
    if (!m) return amx_error(amx, "invalid menu %d", (int)P(1));
    MenuItem it;
    it.name = amx_string(amx, P(2));
    it.info = NUMPARAMS >= 3 ? amx_string(amx, P(3)) : "";
    it.access = NUMPARAMS >= 4 ? (int)P(4) : 0;
    m->items.push_back(it);
    return 1;
}

NATIVE(menu_display)
{
    Menu *m = get(P(2));
    if (!m) return amx_error(amx, "invalid menu %d", (int)P(2));
    g_open = (int)P(2);
    g_page = NUMPARAMS >= 3 ? (int)P(3) : 0;
    if (g_page < 0 || g_page >= pages(*m)) g_page = 0;
    g_holdNumbers = false;
    g_api->BlockGameInput(g_timeToken, WRML_BLOCK_NUMBERS);
    return 1;
}

NATIVE(menu_cancel) { if (g_open >= 0) close_menu(); return 1; }
NATIVE(menu_items) { Menu *m = get(P(1)); return m ? (cell)m->items.size() : 0; }
NATIVE(menu_pages) { Menu *m = get(P(1)); return m ? pages(*m) : 0; }

NATIVE(menu_destroy)
{
    Menu *m = get(P(1));
    if (!m) return 0;
    if (g_open == (int)P(1)) close_menu();
    m->alive = false;
    m->items.clear();
    return 1;
}

NATIVE(menu_item_getinfo)
{
    Menu *m = get(P(1));
    int i = (int)P(2);
    if (!m || i < 0 || i >= (int)m->items.size()) return 0;
    const MenuItem &it = m->items[(size_t)i];
    if (cell *acc = amx_Address(amx, P(3))) *acc = it.access;
    amx_set_string(amx, P(4), it.info, (int)P(5));
    if (NUMPARAMS >= 7 && P(7) > 0) amx_set_string(amx, P(6), it.name, (int)P(7));
    return 1;
}

NATIVE(menu_item_setname)
{
    Menu *m = get(P(1));
    int i = (int)P(2);
    if (!m || i < 0 || i >= (int)m->items.size()) return 0;
    m->items[(size_t)i].name = amx_string(amx, P(3));
    return 1;
}

NATIVE(menu_setprop)
{
    Menu *m = get(P(1));
    if (!m || NUMPARAMS < 3) return 0;
    cell *v = amx_Address(amx, P(3));
    switch (P(2)) {
    case MPROP_PERPAGE: m->perPage = (*v >= 1 && *v <= 7) ? (int)*v : 7; break;
    case MPROP_BACKNAME: m->back = amx_string(amx, P(3)); break;
    case MPROP_NEXTNAME: m->next = amx_string(amx, P(3)); break;
    case MPROP_EXITNAME: m->exitName = amx_string(amx, P(3)); break;
    case MPROP_TITLE: m->title = amx_string(amx, P(3)); break;
    case MPROP_EXIT: m->exit = *v >= 0; break;
    default: return 0;
    }
    return 1;
}

NATIVE(player_menu_info)
{
    if (cell *a = amx_Address(amx, P(2))) *a = g_open;
    if (cell *b = amx_Address(amx, P(3))) *b = g_open;
    if (NUMPARAMS >= 4) if (cell *c = amx_Address(amx, P(4))) *c = g_page;
    return g_open >= 0;
}

static const AMX_NATIVE_INFO LIST[] = {
    {"menu_create", n_menu_create},
    {"menu_additem", n_menu_additem},
    {"menu_display", n_menu_display},
    {"menu_cancel", n_menu_cancel},
    {"menu_items", n_menu_items},
    {"menu_pages", n_menu_pages},
    {"menu_destroy", n_menu_destroy},
    {"menu_item_getinfo", n_menu_item_getinfo},
    {"menu_item_setname", n_menu_item_setname},
    {"menu_setprop", n_menu_setprop},
    {"player_menu_info", n_player_menu_info},
    {nullptr, nullptr},
};

int register_menu_natives(AMX *amx) { return amx_Register(amx, LIST, -1); }

extern "C" WRML_EXPORT int __cdecl wramxMenuOpen(void) { return g_open; }
extern "C" WRML_EXPORT void __cdecl wramxMenuSelect(int key)
{
    Menu *m = get(g_open);
    if (!m) return;
    const cell menu = g_open;
    const int start = g_page * m->perPage;
    if (key >= 1 && key <= std::min(m->perPage, (int)m->items.size() - start)) { close_menu(); call_handler(*m, menu, start + key - 1); }
    else if (key == 10) { close_menu(); call_handler(*m, menu, MENU_EXIT); }
}
