namespace dbg {

enum { IDC_DTREE = 3000, IDC_DMAP, IDC_DCMD, IDC_DSEND, IDC_DOVERLAY, IDC_DTPDOM, IDC_DSPAWNCLS, IDC_DSPAWN,
       IDC_DSTATUS, IDM_DTP_HERE = 3100, IDM_DSPAWN_HERE, IDM_DCOPY_POS };

struct Dom { int kind = 0, idx = 0, inside = 0; float mn[3] = {}, mx[3] = {}; std::string name; };
struct Ent { std::string id, cls; float p[3] = {}; float hp = -1; int npc = 0; };
struct Snapshot {
    bool ok = false;
    unsigned seq = 0;
    std::string level, music, inside;
    float fps = 0, frameMs = 0, timescale = 1;
    bool havePlayer = false;
    float pos[3] = {}, vel[3] = {}, facing[3] = {0, 0, 1};
    float health = 0, armor = 0, floorH = 0;
    int weapon = 0; unsigned flags = 0;
    bool haveCam = false; float camPos[3] = {}, camDir[3] = {}, fov = 0;
    int entities = 0, channels = 0, models = 0, classes = 0;
    struct Kind { std::string key, label; int count = 0; };
    std::vector<Kind> kinds;
    std::vector<Dom> doms;
    std::vector<Ent> ents;
    std::vector<std::string> events, con;
};

static HWND g_wnd, g_tree, g_map, g_cmd, g_spawnCls, g_stat;
static Snapshot g_snap;
static FILETIME g_lastWrite;
static DWORD g_lastData, g_lastKeepAlive;
static std::map<std::string, HTREEITEM> g_items;
static std::map<HTREEITEM, std::string> g_itemCmd;
static float g_zoom = 4.0f;
static float g_center[2]; static bool g_follow = true;
static POINT g_dragFrom; static bool g_drag;
static float g_menuWorld[2];

static const COLORREF KIND_RGB[] = {
    RGB(0x8A,0x7D,0xFF), RGB(0x35,0xD0,0xA0), RGB(0xB0,0x6B,0xFF), RGB(0xFF,0xD1,0x66), RGB(0xF7,0xB7,0x33),
    RGB(0xFF,0xA2,0x3A), RGB(0xFF,0x6B,0x4A), RGB(0xFF,0x3D,0x6E), RGB(0x9A,0xA5,0xB1), RGB(0xE0,0x20,0x20),
    RGB(0x4A,0xDE,0x80) };
static COLORREF kind_rgb(int k) { return k >= 0 && k < 11 ? KIND_RGB[k] : RGB(0x33,0xBB,0xDD); }

static std::string live_path() { return g_gameDir + "\\wrml_live.txt"; }

static bool send(const std::string &line)
{
    if (g_gameDir.empty()) return false;
    FILE *f = fopen((g_gameDir + "\\wrml_cmd.txt").c_str(), "a");
    if (!f) return false;
    fprintf(f, "%s\n", line.c_str());
    fclose(f);
    return true;
}

static std::vector<std::string> words(const std::string &s, size_t max = 64)
{
    std::vector<std::string> w;
    size_t i = 0;
    while (i < s.size() && w.size() < max) {
        while (i < s.size() && s[i] == ' ') ++i;
        if (i >= s.size()) break;
        if (w.size() + 1 == max) { w.push_back(s.substr(i)); break; }
        size_t e = s.find(' ', i);
        w.push_back(s.substr(i, e == std::string::npos ? std::string::npos : e - i));
        i = e == std::string::npos ? s.size() : e;
    }
    return w;
}
static float F(const std::vector<std::string> &w, size_t i) { return i < w.size() ? (float)atof(w[i].c_str()) : 0.0f; }
static std::string rest(const std::string &line, size_t nWords)
{
    size_t i = 0;
    for (size_t k = 0; k < nWords && i != std::string::npos; ++k) {
        i = line.find(' ', i);
        if (i != std::string::npos) ++i;
    }
    return i == std::string::npos ? "" : line.substr(i);
}

static bool parse(const std::string &text, Snapshot &s)
{
    s = Snapshot();
    size_t a = 0;
    bool head = false, end = false;
    while (a < text.size()) {
        size_t b = text.find('\n', a);
        std::string line = text.substr(a, b == std::string::npos ? std::string::npos : b - a);
        a = b == std::string::npos ? text.size() : b + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::vector<std::string> w = words(line, 24);
        if (w.empty()) continue;
        const std::string &k = w[0];
        if (k == "WRML_LIVE") head = true;
        else if (k == "seq") s.seq = (unsigned)atoi(w.size() > 1 ? w[1].c_str() : "0");
        else if (k == "level") s.level = rest(line, 1);
        else if (k == "music") s.music = rest(line, 1);
        else if (k == "inside") s.inside = rest(line, 1);
        else if (k == "fps") { s.fps = F(w, 1); s.frameMs = F(w, 3); s.timescale = F(w, 5); }
        else if (k == "player" && w.size() >= 18) {
            s.havePlayer = true;
            for (int i = 0; i < 3; ++i) { s.pos[i] = F(w, 1 + i); s.vel[i] = F(w, 5 + i); }
            s.health = F(w, 9); s.armor = F(w, 11); s.weapon = atoi(w[13].c_str());
            s.flags = (unsigned)strtoul(w[15].c_str(), nullptr, 16); s.floorH = F(w, 17);
        }
        else if (k == "facing") for (int i = 0; i < 3; ++i) s.facing[i] = F(w, 1 + i);
        else if (k == "camera" && w.size() >= 10) {
            s.haveCam = true;
            for (int i = 0; i < 3; ++i) { s.camPos[i] = F(w, 1 + i); s.camDir[i] = F(w, 5 + i); }
            s.fov = F(w, 9);
        }
        else if (k == "stats") { s.entities = (int)F(w, 2); s.channels = (int)F(w, 4); s.models = (int)F(w, 6); s.classes = (int)F(w, 8); }
        else if (k == "domlist" && w.size() >= 4) {
            Snapshot::Kind kd; kd.key = w[2]; kd.count = atoi(w[3].c_str()); kd.label = rest(line, 4);
            s.kinds.push_back(kd);
        }
        else if (k == "dom" && w.size() >= 10) {
            Dom d; d.kind = atoi(w[1].c_str()); d.idx = atoi(w[2].c_str()); d.inside = atoi(w[3].c_str());
            for (int i = 0; i < 3; ++i) { d.mn[i] = F(w, 4 + i); d.mx[i] = F(w, 7 + i); }
            d.name = rest(line, 10);
            s.doms.push_back(d);
        }
        else if (k == "ent" && w.size() >= 8) {
            Ent e; e.id = w[1]; e.cls = w[2];
            for (int i = 0; i < 3; ++i) e.p[i] = F(w, 3 + i);
            e.hp = F(w, 6); e.npc = atoi(w[7].c_str());
            s.ents.push_back(e);
        }
        else if (k == "event") s.events.push_back(rest(line, 1));
        else if (k == "con") s.con.push_back(rest(line, 1));
        else if (k == "end") end = true;
    }
    s.ok = head && end;
    return s.ok;
}

static std::set<std::string> g_seen;
static bool g_expanded;

static HTREEITEM node(const std::string &key, const std::string &parentKey, const std::string &text, const std::string &cmd = "")
{
    g_seen.insert(key);
    HTREEITEM parent = TVI_ROOT;
    if (!parentKey.empty()) { auto p = g_items.find(parentKey); if (p != g_items.end()) parent = p->second; }
    auto it = g_items.find(key);
    if (it == g_items.end()) {
        TVINSERTSTRUCTA ins = {};
        ins.hParent = parent; ins.hInsertAfter = TVI_LAST;
        ins.item.mask = TVIF_TEXT;
        ins.item.pszText = (char *)text.c_str();
        HTREEITEM h = (HTREEITEM)SendMessageA(g_tree, TVM_INSERTITEMA, 0, (LPARAM)&ins);
        g_items[key] = h;
        if (!cmd.empty()) g_itemCmd[h] = cmd;
        return h;
    }
    char cur[512] = "";
    TVITEMA ti = {}; ti.mask = TVIF_TEXT; ti.hItem = it->second; ti.pszText = cur; ti.cchTextMax = sizeof cur;
    SendMessageA(g_tree, TVM_GETITEMA, 0, (LPARAM)&ti);
    if (text != cur) { ti.pszText = (char *)text.c_str(); SendMessageA(g_tree, TVM_SETITEMA, 0, (LPARAM)&ti); }
    if (!cmd.empty()) g_itemCmd[it->second] = cmd;
    return it->second;
}

static std::string fmt(const char *f, ...)
{
    char b[512];
    va_list ap; va_start(ap, f); vsnprintf(b, sizeof b, f, ap); va_end(ap);
    return b;
}

static void fill_tree()
{
    const Snapshot &s = g_snap;
    g_seen.clear();
    SendMessageA(g_tree, WM_SETREDRAW, FALSE, 0);
    node("eng", "", "Engine");
    node("eng/lvl", "eng", "level: " + (s.level.empty() ? std::string("(none)") : s.level));
    node("eng/fps", "eng", fmt("%.0f fps, %.2f ms per frame, time x%.2f", s.fps, s.frameMs, s.timescale));
    node("eng/cnt", "eng", fmt("%d entities, %d sound channels, %d mod models, %d entity classes", s.entities, s.channels, s.models, s.classes));
    node("eng/mus", "eng", "music: " + (s.music.empty() ? std::string("-") : s.music));
    node("plr", "", s.havePlayer ? fmt("Player  %.2f %.2f %.2f", s.pos[0], s.pos[1], s.pos[2]) : "Player (none)");
    if (s.havePlayer) {
        node("plr/pos", "plr", fmt("position %.3f %.3f %.3f", s.pos[0], s.pos[1], s.pos[2]),
             fmt("dbg_tp %.3f %.3f %.3f", s.pos[0], s.pos[1], s.pos[2]));
        node("plr/vel", "plr", fmt("velocity %.2f %.2f %.2f  (%.2f horizontal)", s.vel[0], s.vel[1], s.vel[2],
                                   sqrtf(s.vel[0] * s.vel[0] + s.vel[2] * s.vel[2])));
        node("plr/face", "plr", fmt("facing %.2f %.2f %.2f", s.facing[0], s.facing[1], s.facing[2]));
        node("plr/hp", "plr", fmt("health %.0f  armor %.0f  weapon %d", s.health, s.armor, s.weapon));
        node("plr/fl", "plr", fmt("move flags %08X  floor %.2f%s", s.flags, s.floorH, (s.flags & 2) ? "  DEAD" : ""));
        node("plr/in", "plr", "in domains: " + (s.inside.empty() ? std::string("-") : s.inside));
    }
    if (s.haveCam) {
        node("cam", "", "Camera");
        node("cam/pos", "cam", fmt("origin %.2f %.2f %.2f", s.camPos[0], s.camPos[1], s.camPos[2]));
        node("cam/dir", "cam", fmt("forward %.2f %.2f %.2f   fov %.0f", s.camDir[0], s.camDir[1], s.camDir[2], s.fov));
    }
    int total = 0;
    for (auto &k : s.kinds) total += k.count;
    node("dom", "", fmt("Domains (%d)", total));
    for (size_t k = 0; k < s.kinds.size(); ++k) {
        int in = 0;
        for (auto &d : s.doms) if (d.kind == (int)k && d.inside) ++in;
        std::string kk = fmt("dom/%d", (int)k);
        node(kk, "dom", fmt("%s (%d)  %s%s", s.kinds[k].key.c_str(), s.kinds[k].count, s.kinds[k].label.c_str(), in ? "   <- you are in one" : ""));
        for (auto &d : s.doms) {
            if (d.kind != (int)k) continue;
            node(fmt("dom/%d/%d", d.kind, d.idx), kk,
                 fmt("%s%s   %.1f %.1f %.1f .. %.1f %.1f %.1f", d.inside ? "> " : "", d.name.c_str(),
                     d.mn[0], d.mn[1], d.mn[2], d.mx[0], d.mx[1], d.mx[2]),
                 fmt("dbg_tp_dom %d %d", d.kind, d.idx));
        }
    }
    std::map<std::string, int> perClass;
    for (auto &e : s.ents) perClass[e.cls]++;
    node("ent", "", fmt("Entities (%d)", (int)s.ents.size()));
    for (auto &pc : perClass) node("ent/" + pc.first, "ent", fmt("%s (%d)", pc.first.c_str(), pc.second));
    for (auto &e : s.ents) {
        std::string t = fmt("%s  %.1f %.1f %.1f", e.id.c_str(), e.p[0], e.p[1], e.p[2]);
        if (e.npc) t += fmt("  hp %.0f%s", e.hp, e.npc == 2 ? " (dead)" : "");
        node("ent/" + e.cls + "/" + e.id, "ent/" + e.cls, t, fmt("dbg_tp %.2f %.2f %.2f", e.p[0], e.p[1] + 1.0f, e.p[2]));
    }
    node("ev", "", fmt("Spawn log (%d)", (int)s.events.size()));
    for (size_t i = 0; i < s.events.size(); ++i) node(fmt("ev/%d", (int)i), "ev", s.events[i]);
    node("con", "", "Console");
    for (size_t i = 0; i < s.con.size(); ++i) node(fmt("con/%d", (int)i), "con", s.con[i]);

    std::vector<std::string> gone;
    for (auto &it : g_items) if (!g_seen.count(it.first)) gone.push_back(it.first);
    std::sort(gone.begin(), gone.end(), [](const std::string &a, const std::string &b) { return a.size() > b.size(); });
    for (auto &k : gone) {
        auto it = g_items.find(k);
        if (it == g_items.end()) continue;
        g_itemCmd.erase(it->second);
        SendMessageA(g_tree, TVM_DELETEITEM, 0, (LPARAM)it->second);

        for (auto c = g_items.begin(); c != g_items.end();)
            if (c->first.compare(0, k.size() + 1, k + "/") == 0) c = g_items.erase(c); else ++c;
        g_items.erase(k);
    }

    if (!g_expanded && s.havePlayer) {
        for (const char *k : { "eng", "plr", "dom" })
            if (g_items.count(k)) SendMessageA(g_tree, TVM_EXPAND, TVE_EXPAND, (LPARAM)g_items[k]);
        g_expanded = true;
    }
    SendMessageA(g_tree, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_tree, nullptr, FALSE);
}

static void world_to_map(const RECT &rc, float x, float z, int &px, int &py)
{

    px = (rc.right / 2) - (int)((x - g_center[0]) * g_zoom);
    py = (rc.bottom / 2) - (int)((z - g_center[1]) * g_zoom);
}
static void map_to_world(const RECT &rc, int px, int py, float &x, float &z)
{
    x = g_center[0] - (px - rc.right / 2) / g_zoom;
    z = g_center[1] - (py - rc.bottom / 2) / g_zoom;
}

static void paint_map(HWND h)
{
    PAINTSTRUCT ps;
    HDC wdc = BeginPaint(h, &ps);
    RECT rc; GetClientRect(h, &rc);
    HDC dc = CreateCompatibleDC(wdc);
    HBITMAP bmp = CreateCompatibleBitmap(wdc, rc.right, rc.bottom);
    HGDIOBJ oldBmp = SelectObject(dc, bmp);
    HBRUSH bg = CreateSolidBrush(RGB(24, 26, 30));
    FillRect(dc, &rc, bg);
    DeleteObject(bg);
    SetBkMode(dc, TRANSPARENT);
    SelectObject(dc, g_uiFont);
    const Snapshot &s = g_snap;
    if (g_follow && s.havePlayer) { g_center[0] = s.pos[0]; g_center[1] = s.pos[2]; }

    HPEN grid = CreatePen(PS_SOLID, 1, RGB(38, 41, 47));
    HGDIOBJ oldPen = SelectObject(dc, grid);
    float x0, z0, x1, z1;
    map_to_world(rc, 0, 0, x0, z0); map_to_world(rc, rc.right, rc.bottom, x1, z1);
    if (g_zoom > 0.6f) {
        for (float gx = floorf(std::min(x0, x1) / 10) * 10; gx <= std::max(x0, x1); gx += 10) {
            int px, py; world_to_map(rc, gx, 0, px, py); MoveToEx(dc, px, 0, nullptr); LineTo(dc, px, rc.bottom);
        }
        for (float gz = floorf(std::min(z0, z1) / 10) * 10; gz <= std::max(z0, z1); gz += 10) {
            int px, py; world_to_map(rc, 0, gz, px, py); MoveToEx(dc, 0, py, nullptr); LineTo(dc, rc.right, py);
        }
    }
    SelectObject(dc, GetStockObject(NULL_BRUSH));

    for (int pass = 0; pass < 2; ++pass)
        for (auto &d : s.doms) {
            if ((d.kind == 0) != (pass == 0)) continue;
            int ax, ay, bx, by;
            world_to_map(rc, d.mn[0], d.mn[2], ax, ay);
            world_to_map(rc, d.mx[0], d.mx[2], bx, by);
            if (std::max(ax, bx) < 0 || std::min(ax, bx) > rc.right || std::max(ay, by) < 0 || std::min(ay, by) > rc.bottom) continue;
            HPEN p = CreatePen(d.kind == 0 ? PS_DOT : PS_SOLID, d.inside ? 2 : 1, d.inside ? RGB(255, 255, 255) : kind_rgb(d.kind));
            SelectObject(dc, p);
            Rectangle(dc, std::min(ax, bx), std::min(ay, by), std::max(ax, bx) + 1, std::max(ay, by) + 1);
            SelectObject(dc, grid);
            DeleteObject(p);
            if (g_zoom >= 3.0f && d.kind != 0) {
                SetTextColor(dc, d.inside ? RGB(255, 255, 255) : kind_rgb(d.kind));
                TextOutA(dc, std::min(ax, bx) + 2, std::min(ay, by) + 1, d.name.c_str(), (int)d.name.size());
            }
        }

    for (auto &e : s.ents) {
        int px, py; world_to_map(rc, e.p[0], e.p[2], px, py);
        if (px < -4 || py < -4 || px > rc.right + 4 || py > rc.bottom + 4) continue;
        COLORREF c = e.npc == 1 ? RGB(255, 70, 70) : e.npc == 2 ? RGB(110, 110, 110) : RGB(120, 170, 255);
        HBRUSH b = CreateSolidBrush(c);
        RECT r = { px - 3, py - 3, px + 3, py + 3 };
        FillRect(dc, &r, b);
        DeleteObject(b);
        if (g_zoom >= 6.0f && e.npc) {
            SetTextColor(dc, c);
            TextOutA(dc, px + 5, py - 6, e.cls.c_str(), (int)e.cls.size());
        }
    }

    if (s.havePlayer) {
        int px, py; world_to_map(rc, s.pos[0], s.pos[2], px, py);
        HPEN p = CreatePen(PS_SOLID, 2, RGB(80, 255, 120));
        SelectObject(dc, p);
        HBRUSH b = CreateSolidBrush(RGB(80, 255, 120));
        HGDIOBJ ob = SelectObject(dc, b);
        Ellipse(dc, px - 5, py - 5, px + 6, py + 6);
        SelectObject(dc, ob);
        DeleteObject(b);
        float fx = s.facing[0], fz = s.facing[2], l = sqrtf(fx * fx + fz * fz);
        if (l > 0.01f) {
            int qx, qy; world_to_map(rc, s.pos[0] + fx / l * 18.0f / g_zoom, s.pos[2] + fz / l * 18.0f / g_zoom, qx, qy);
            MoveToEx(dc, px, py, nullptr); LineTo(dc, qx, qy);
        }
        SelectObject(dc, grid);
        DeleteObject(p);
    }
    SetTextColor(dc, RGB(150, 150, 150));
    std::string info = fmt("%.1f px/unit%s   wheel: zoom   drag: pan   double-click: follow   right-click: teleport / spawn",
                           g_zoom, g_follow ? "  (following)" : "");
    TextOutA(dc, 6, rc.bottom - 18, info.c_str(), (int)info.size());
    SelectObject(dc, oldPen);
    DeleteObject(grid);
    BitBlt(wdc, 0, 0, rc.right, rc.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, oldBmp);
    DeleteObject(bmp);
    DeleteDC(dc);
    EndPaint(h, &ps);
}

static LRESULT CALLBACK map_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
    case WM_PAINT: paint_map(h); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_MOUSEWHEEL: {
        float f = GET_WHEEL_DELTA_WPARAM(w) > 0 ? 1.25f : 0.8f;
        g_zoom = std::max(0.1f, std::min(64.0f, g_zoom * f));
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    }
    case WM_LBUTTONDOWN: g_drag = true; g_dragFrom = { (short)LOWORD(l), (short)HIWORD(l) }; SetCapture(h); SetFocus(h); return 0;
    case WM_MOUSEMOVE:
        if (g_drag) {
            POINT p = { (short)LOWORD(l), (short)HIWORD(l) };
            if (abs(p.x - g_dragFrom.x) + abs(p.y - g_dragFrom.y) > 2) g_follow = false;
            if (!g_follow) {
                g_center[0] += (p.x - g_dragFrom.x) / g_zoom;
                g_center[1] += (p.y - g_dragFrom.y) / g_zoom;
                g_dragFrom = p;
                InvalidateRect(h, nullptr, FALSE);
            }
        }
        return 0;
    case WM_LBUTTONUP: g_drag = false; ReleaseCapture(); return 0;
    case WM_LBUTTONDBLCLK: g_follow = true; InvalidateRect(h, nullptr, FALSE); return 0;
    case WM_RBUTTONUP: {
        RECT rc; GetClientRect(h, &rc);
        map_to_world(rc, (short)LOWORD(l), (short)HIWORD(l), g_menuWorld[0], g_menuWorld[1]);
        HMENU pm = CreatePopupMenu();
        char cls[64] = "";
        GetWindowTextA(g_spawnCls, cls, sizeof cls);
        AppendMenuA(pm, MF_STRING, IDM_DTP_HERE, fmt("Teleport the player here (%.1f, %.1f)", g_menuWorld[0], g_menuWorld[1]).c_str());
        AppendMenuA(pm, MF_STRING | (cls[0] ? 0 : MF_GRAYED), IDM_DSPAWN_HERE, fmt("Spawn %s here", cls[0] ? cls : "(class)").c_str());
        AppendMenuA(pm, MF_STRING, IDM_DCOPY_POS, "Copy this position");
        POINT p = { (short)LOWORD(l), (short)HIWORD(l) };
        ClientToScreen(h, &p);
        TrackPopupMenu(pm, TPM_RIGHTBUTTON, p.x, p.y, 0, g_wnd, nullptr);
        DestroyMenu(pm);
        return 0;
    }
    }
    return DefWindowProcA(h, m, w, l);
}

static void set_status(const std::string &t) { SetWindowTextA(g_stat, t.c_str()); }

static void refresh()
{
    if (g_gameDir.empty()) { set_status("Set the game folder first (Tools > Game folder)."); return; }
    const DWORD now = GetTickCount();
    if (now - g_lastKeepAlive > 10000) { send("dbg_live 1"); g_lastKeepAlive = now; }
    WIN32_FILE_ATTRIBUTE_DATA fa;
    if (!GetFileAttributesExA(live_path().c_str(), GetFileExInfoStandard, &fa)) {
        set_status("Waiting for the game... (start Will Rock with WRML: the debugger asks it for dbg_live 1)");
        return;
    }
    if (CompareFileTime(&fa.ftLastWriteTime, &g_lastWrite) != 0) {
        std::string text;
        if (read_file(live_path(), text)) {
            Snapshot s;
            if (parse(text, s)) {
                g_snap = s;
                g_lastWrite = fa.ftLastWriteTime;
                g_lastData = now;
                fill_tree();
                InvalidateRect(g_map, nullptr, FALSE);
            }
        }
    }
    FILETIME ft; GetSystemTimeAsFileTime(&ft);
    ULARGE_INTEGER a, b;
    a.LowPart = ft.dwLowDateTime; a.HighPart = ft.dwHighDateTime;
    b.LowPart = fa.ftLastWriteTime.dwLowDateTime; b.HighPart = fa.ftLastWriteTime.dwHighDateTime;
    double age = a.QuadPart > b.QuadPart ? (a.QuadPart - b.QuadPart) / 1e7 : 0.0;
    if (age > 3.0)
        set_status(fmt("Not live: the last snapshot is %.0f s old (game closed, paused in a menu, or dbg_live 0)", age));
    else
        set_status(fmt("LIVE  %s   %.0f fps   pos %.1f %.1f %.1f   %d entities   in: %s",
                       g_snap.level.c_str(), g_snap.fps, g_snap.pos[0], g_snap.pos[1], g_snap.pos[2], g_snap.entities,
                       g_snap.inside.empty() ? "-" : g_snap.inside.c_str()));
}

static void layout_dbg()
{
    RECT rc; GetClientRect(g_wnd, &rc);
    const int W = rc.right, H = rc.bottom, treeW = std::max(260, W * 2 / 5), barH = 30, statH = 22;
    MoveWindow(g_stat, 6, 4, W - 12, statH - 4, TRUE);
    MoveWindow(g_tree, 4, statH, treeW - 6, H - statH - barH - 4, TRUE);
    MoveWindow(g_map, treeW, statH, W - treeW - 4, H - statH - barH - 4, TRUE);
    int y = H - barH + 2, x = 4;
    MoveWindow(g_cmd, x, y, 260, 24, TRUE); x += 264;
    MoveWindow(GetDlgItem(g_wnd, IDC_DSEND), x, y, 60, 24, TRUE); x += 70;
    MoveWindow(GetDlgItem(g_wnd, IDC_DOVERLAY), x, y, 110, 24, TRUE); x += 114;
    MoveWindow(GetDlgItem(g_wnd, IDC_DTPDOM), x, y, 120, 24, TRUE); x += 130;
    MoveWindow(g_spawnCls, x, y, 110, 24, TRUE); x += 114;
    MoveWindow(GetDlgItem(g_wnd, IDC_DSPAWN), x, y, 70, 24, TRUE);
}

static void send_from_box()
{
    char b[512] = "";
    GetWindowTextA(g_cmd, b, sizeof b);
    if (!b[0]) return;
    if (send(b)) { SetWindowTextA(g_cmd, ""); out_line(std::string("debugger -> game: ") + b); }
}

static LRESULT CALLBACK dbg_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
    case WM_SIZE: layout_dbg(); return 0;
    case WM_TIMER: refresh(); return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO *)l)->ptMinTrackSize = { 760, 420 }; return 0;
    case WM_NOTIFY: {
        NMHDR *nh = (NMHDR *)l;
        if (nh->hwndFrom == g_tree && nh->code == NM_DBLCLK) {
            HTREEITEM it = (HTREEITEM)SendMessageA(g_tree, TVM_GETNEXTITEM, TVGN_CARET, 0);
            auto c = g_itemCmd.find(it);
            if (c != g_itemCmd.end()) { send(c->second); out_line("debugger -> game: " + c->second); return 1; }
        }
        break;
    }
    case WM_COMMAND:
        switch (LOWORD(w)) {
        case IDC_DSEND: send_from_box(); break;
        case IDC_DOVERLAY: send("dbg_overlay_toggle"); break;
        case IDC_DTPDOM: {
            HTREEITEM it = (HTREEITEM)SendMessageA(g_tree, TVM_GETNEXTITEM, TVGN_CARET, 0);
            auto c = g_itemCmd.find(it);
            if (c != g_itemCmd.end()) send(c->second);
            else MessageBoxA(h, "Select a domain or an entity in the tree first (double-click works too).", "Level Debugger", MB_ICONINFORMATION);
            break;
        }
        case IDC_DSPAWN: {
            char cls[64] = "";
            GetWindowTextA(g_spawnCls, cls, sizeof cls);
            if (cls[0]) send(std::string("dbg_spawn ") + cls);
            break;
        }
        case IDM_DTP_HERE: {

            send(fmt("dbg_tp %.2f %.2f %.2f", g_menuWorld[0], g_snap.pos[1] + 0.5f, g_menuWorld[1]));
            break;
        }
        case IDM_DSPAWN_HERE: {
            char cls[64] = "";
            GetWindowTextA(g_spawnCls, cls, sizeof cls);
            if (cls[0]) {
                send(fmt("dbg_spawn_at %s %.2f %.2f %.2f", cls, g_menuWorld[0], g_snap.pos[1] + 0.5f, g_menuWorld[1]));
            }
            break;
        }
        case IDM_DCOPY_POS: {
            std::string t = fmt("%.2f %.2f %.2f", g_menuWorld[0], g_snap.pos[1], g_menuWorld[1]);
            if (OpenClipboard(h)) {
                EmptyClipboard();
                HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, t.size() + 1);
                memcpy(GlobalLock(mem), t.c_str(), t.size() + 1);
                GlobalUnlock(mem);
                SetClipboardData(CF_TEXT, mem);
                CloseClipboard();
            }
            break;
        }
        case IDOK: send_from_box(); break;
        }
        return 0;
    case WM_CLOSE:
        send("dbg_live 0");
        KillTimer(h, 1);
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        g_wnd = nullptr;
        g_items.clear(); g_itemCmd.clear(); g_expanded = false;
        return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

static WNDPROC g_editOrig;
static LRESULT CALLBACK cmd_edit_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_KEYDOWN && w == VK_RETURN) { send_from_box(); return 0; }
    if (m == WM_CHAR && w == '\r') return 0;
    return CallWindowProcA(g_editOrig, h, m, w, l);
}

static void open()
{
    if (g_wnd) { ShowWindow(g_wnd, SW_RESTORE); SetForegroundWindow(g_wnd); return; }
    static bool registered;
    if (!registered) {
        WNDCLASSEXA wc = { sizeof wc };
        wc.lpfnWndProc = dbg_proc; wc.hInstance = g_inst; wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); wc.lpszClassName = "WRStudioDebugger";
        wc.hIcon = LoadIconA(g_inst, "APPICON"); wc.hIconSm = wc.hIcon;
        RegisterClassExA(&wc);
        WNDCLASSEXA mc = { sizeof mc };
        mc.style = CS_DBLCLKS; mc.lpfnWndProc = map_proc; mc.hInstance = g_inst;
        mc.hCursor = LoadCursor(nullptr, IDC_CROSS); mc.lpszClassName = "WRStudioMap";
        RegisterClassExA(&mc);
        registered = true;
    }
    g_wnd = CreateWindowExA(0, "WRStudioDebugger", "Level Debugger - WR Studio", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                            CW_USEDEFAULT, CW_USEDEFAULT, 1100, 700, nullptr, nullptr, g_inst, nullptr);
    g_stat = CreateWindowExA(0, "STATIC", "", WS_CHILD | WS_VISIBLE | SS_LEFTNOWORDWRAP, 0, 0, 10, 10, g_wnd, (HMENU)IDC_DSTATUS, g_inst, nullptr);
    g_tree = CreateWindowExA(WS_EX_CLIENTEDGE, WC_TREEVIEWA, "", WS_CHILD | WS_VISIBLE | TVS_HASBUTTONS | TVS_HASLINES |
                             TVS_LINESATROOT | TVS_SHOWSELALWAYS, 0, 0, 10, 10, g_wnd, (HMENU)IDC_DTREE, g_inst, nullptr);
    g_map = CreateWindowExA(WS_EX_CLIENTEDGE, "WRStudioMap", "", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, g_wnd, (HMENU)IDC_DMAP, g_inst, nullptr);
    g_cmd = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 10, 10, g_wnd, (HMENU)IDC_DCMD, g_inst, nullptr);
    SendMessageA(g_cmd, EM_SETCUEBANNER, 0, (LPARAM)L"console command for the game");
    g_editOrig = (WNDPROC)SetWindowLongPtrA(g_cmd, GWLP_WNDPROC, (LONG_PTR)cmd_edit_proc);
    CreateWindowExA(0, "BUTTON", "Send", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 10, 10, g_wnd, (HMENU)IDC_DSEND, g_inst, nullptr);
    CreateWindowExA(0, "BUTTON", "In-game overlay", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 10, 10, g_wnd, (HMENU)IDC_DOVERLAY, g_inst, nullptr);
    CreateWindowExA(0, "BUTTON", "Teleport to selected", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 10, 10, g_wnd, (HMENU)IDC_DTPDOM, g_inst, nullptr);
    g_spawnCls = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "ai_rat", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 10, 10, g_wnd, (HMENU)IDC_DSPAWNCLS, g_inst, nullptr);
    CreateWindowExA(0, "BUTTON", "Spawn", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 10, 10, g_wnd, (HMENU)IDC_DSPAWN, g_inst, nullptr);
    for (HWND c = GetWindow(g_wnd, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) SendMessageA(c, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    SendMessageA(g_tree, WM_SETFONT, (WPARAM)g_monoFont, TRUE);
    g_lastWrite = FILETIME{};
    g_lastKeepAlive = 0;
    layout_dbg();
    ShowWindow(g_wnd, SW_SHOW);
    refresh();
    SetTimer(g_wnd, 1, 250, nullptr);
}

}
