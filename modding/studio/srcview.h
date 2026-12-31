namespace srcv {

enum { IDC_FILTER = 3000, IDC_TREE, IDC_STABS, IDC_FIND, IDC_HITS, IDC_SSTATUS,
       IDM_SCLOSE = 3100, IDM_SFILE, IDM_SDEF, IDM_SBACK, IDM_SFINDALL, IDM_SNEXT, IDM_SHOOK, IDM_SCOPY };

struct File { std::string rel, text; };
struct Def { int file, line; };
struct Fn { std::string addr; char conv; int args; bool hook; };
struct Tab { int file; HWND sci; };
struct Spot { int file, line; };

static HWND g_wnd, g_filter, g_tree, g_stabs, g_find, g_hits, g_stat;
static std::vector<File> g_files;
static std::map<std::string, Def> g_defs;
static std::vector<std::vector<std::pair<int, std::string>>> g_fileDefs;
static std::map<std::string, Fn> g_fns;
static std::vector<Tab> g_tabv;
static std::vector<Spot> g_hitv, g_backv;
static std::string g_types, g_dir;
static int g_tab = -1;
static bool g_loaded;

static const char *CPP_WORDS =
    "break case char class const const_cast continue default delete do double dynamic_cast else enum explicit extern false "
    "float for friend goto if inline int long namespace new operator private protected public register reinterpret_cast return "
    "short signed sizeof static static_cast struct switch template this throw true try catch typedef typename union unsigned "
    "using virtual void volatile while bool static_assert offsetof __fastcall __thiscall __stdcall __cdecl";

static int exe_build()
{
    FILE *f = fopen((g_gameDir + "\\willrock.exe").c_str(), "rb");
    if (!f) return 0;
    unsigned char b[0x400] = {};
    size_t n = fread(b, 1, sizeof b, f);
    fclose(f);
    unsigned o = n > 0x40 ? *(unsigned *)(b + 0x3C) : 0;
    if (!o || o + 12 > n) return 4;
    unsigned t = *(unsigned *)(b + o + 8);
    return t == 0x3F2811C7 ? 3 : t == 0x3EEE1F68 ? 2 : t == 0x3E563825 ? 1 : 4;
}

static void scan_dir(const std::string &base, const std::string &rel)
{
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA((base + "\\" + rel + "*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    std::vector<std::string> dirs;
    do {
        std::string n = fd.cFileName;
        if (n[0] == '.') continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { dirs.push_back(n); continue; }
        size_t d = n.rfind('.');
        std::string x = d == std::string::npos ? "" : n.substr(d);
        if (x != ".cpp" && x != ".h" && x != ".c") continue;
        File f;
        f.rel = rel + n;
        if (read_file(base + "\\" + f.rel, f.text)) g_files.push_back(f);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    for (auto &d : dirs) scan_dir(base, rel + d + "\\");
}

static void index_file(int fi)
{
    const std::string &t = g_files[(size_t)fi].text;
    int line = 0;
    std::string l;
    for (size_t p = 0; p < t.size(); ++line) {
        size_t e = t.find('\n', p);
        if (e == std::string::npos) e = t.size();
        if (isalpha((unsigned char)t[p]) || t[p] == '_') {
            l.assign(t, p, e - p);
            size_t q = l.find('('), semi = l.find(';');
            if (q != std::string::npos && (semi == std::string::npos || l.find('{') < semi) && l.find('=') >= q) {
                size_t a = q;
                while (a > 0 && (isalnum((unsigned char)l[a - 1]) || strchr("_:~", l[a - 1]))) --a;
                std::string n = l.substr(a, q - a);
                if (!n.empty() && n != "static_assert" && (a > 0 || n.find("::") != std::string::npos)) {
                    g_fileDefs[(size_t)fi].push_back({ line, n });
                    if (!g_defs.count(n)) g_defs[n] = { fi, line };
                }
            }
            if (!l.compare(0, 6, "class ") || !l.compare(0, 7, "struct ")) {
                size_t a = l.find(' ') + 1, b = a;
                while (b < l.size() && (isalnum((unsigned char)l[b]) || l[b] == '_')) ++b;
                std::string n = l.substr(a, b - a);
                if (!n.empty() && semi == std::string::npos) {
                    g_types += n + " ";
                    g_defs[n] = { fi, line };
                }
            }
        }
        p = e + 1;
    }
}
static void load_names(const std::string &path)
{
    std::string t;
    if (!read_file(path, t)) return;
    for (size_t p = 0; p < t.size();) {
        size_t e = t.find('\n', p);
        if (e == std::string::npos) e = t.size();
        if (t[p] == 'F' && t[p + 1] == '\t') {
            std::vector<std::string> v;
            for (size_t a = p; a <= e;) { size_t b = std::min(t.find('\t', a), e); v.push_back(t.substr(a, b - a)); a = b + 1; }
            if (v.size() >= 6) g_fns[v[1]] = { v[2], v[3][0], atoi(v[4].c_str()), atoi(v[5].c_str()) > 0 && atoi(v[4].c_str()) >= 0 };
        }
        p = e + 1;
    }
}

static void load()
{
    if (g_loaded) return;
    g_loaded = true;
    char b[MAX_PATH];
    GetPrivateProfileStringA("studio", "source_dir", "", b, sizeof b, g_iniPath.c_str());
    g_dir = b[0] ? b : g_exeDir + "\\game_source_cpp";
    g_types = "u8 u16 u32 s8 s16 s32 BOOL32 DWORD HWND ";
    scan_dir(g_dir, "");
    g_fileDefs.resize(g_files.size());
    for (int pass = 0; pass < 2; ++pass)
        for (size_t i = 0; i < g_files.size(); ++i)
            if ((g_files[i].rel.back() == 'h') == (pass == 1)) index_file((int)i);
    std::string names = g_gameDir + "\\wramx\\configs\\game_1.2.txt";
    load_names(names);
}

static void place();
static HWND ed() { return g_tab >= 0 ? g_tabv[(size_t)g_tab].sci : nullptr; }

static void setup(HWND s)
{
    setup_editor(s);
    SS(s, SCI_SETKEYWORDS, 0, (sptr_t)CPP_WORDS);
    SS(s, SCI_SETKEYWORDS, 1, (sptr_t)"");
    SS(s, SCI_SETKEYWORDS, 3, (sptr_t)g_types.c_str());
}

static void show_status()
{
    HWND s = ed();
    if (!s) return;
    int fi = g_tabv[(size_t)g_tab].file, ln = (int)SS(s, SCI_LINEFROMPOSITION, (uptr_t)SS(s, SCI_GETCURRENTPOS));
    std::string fn;
    for (auto &d : g_fileDefs[(size_t)fi]) if (d.first <= ln) fn = d.second;
    std::string t = g_files[(size_t)fi].rel + "    Ln " + std::to_string(ln + 1);
    if (!fn.empty()) {
        t += "    " + fn;
        auto it = g_fns.find(fn);
        if (it != g_fns.end()) t += "    at " + it->second.addr + (it->second.hook ? "    F9 hooks it" : "    cannot be hooked");
    }
    SendMessageA(g_stat, SB_SETTEXTA, 0, (LPARAM)t.c_str());
}

static void pick_tab(int i)
{
    if (i < 0 || i >= (int)g_tabv.size()) return;
    for (size_t k = 0; k < g_tabv.size(); ++k) ShowWindow(g_tabv[k].sci, (int)k == i ? SW_SHOW : SW_HIDE);
    g_tab = i;
    SendMessageA(g_stabs, TCM_SETCURSEL, (WPARAM)i, 0);
    place();
    show_status();
}

static void go(int file, int line, bool remember = true)
{
    if (file < 0 || file >= (int)g_files.size()) return;
    if (remember && ed()) {
        HWND s = ed();
        g_backv.push_back({ g_tabv[(size_t)g_tab].file, (int)SS(s, SCI_LINEFROMPOSITION, (uptr_t)SS(s, SCI_GETCURRENTPOS)) });
    }
    int t = -1;
    for (size_t i = 0; i < g_tabv.size(); ++i) if (g_tabv[i].file == file) t = (int)i;
    if (t < 0) {
        HWND s = CreateWindowExA(0, "Scintilla", "", WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, 0, 0, 10, 10, g_wnd, nullptr, g_inst, nullptr);
        setup(s);
        SS(s, SCI_SETTEXT, 0, (sptr_t)g_files[(size_t)file].text.c_str());
        SS(s, SCI_EMPTYUNDOBUFFER);
        SS(s, SCI_SETREADONLY, 1);
        g_tabv.push_back({ file, s });
        std::string n = file_of(g_files[(size_t)file].rel);
        TCITEMA it = {};
        it.mask = TCIF_TEXT;
        it.pszText = (char *)n.c_str();
        t = (int)g_tabv.size() - 1;
        SendMessageA(g_stabs, TCM_INSERTITEMA, (WPARAM)t, (LPARAM)&it);
    }
    pick_tab(t);
    HWND s = ed();
    SS(s, SCI_ENSUREVISIBLE, (uptr_t)line);
    SS(s, SCI_GOTOLINE, (uptr_t)line);
    int top = line - 5;
    SS(s, SCI_SETFIRSTVISIBLELINE, (uptr_t)SS(s, SCI_VISIBLEFROMDOCLINE, (uptr_t)(top < 0 ? 0 : top)));
    SetFocus(s);
    show_status();
}

static void close_tab()
{
    if (g_tab < 0) return;
    int i = g_tab;
    DestroyWindow(g_tabv[(size_t)i].sci);
    g_tabv.erase(g_tabv.begin() + i);
    SendMessageA(g_stabs, TCM_DELETEITEM, (WPARAM)i, 0);
    g_tab = -1;
    if (!g_tabv.empty()) pick_tab(std::min(i, (int)g_tabv.size() - 1));
    else SendMessageA(g_stat, SB_SETTEXTA, 0, (LPARAM)"");
}

static std::string word_here(bool scoped)
{
    HWND s = ed();
    if (!s) return "";
    sptr_t p = SS(s, SCI_GETCURRENTPOS), a = SS(s, SCI_WORDSTARTPOSITION, (uptr_t)p, 1), b = SS(s, SCI_WORDENDPOSITION, (uptr_t)p, 1);
    const std::string &t = g_files[(size_t)g_tabv[(size_t)g_tab].file].text;
    if (b > (sptr_t)t.size() || b <= a) return "";
    if (scoped) while (a > 2 && t[(size_t)a - 1] == ':' && t[(size_t)a - 2] == ':') {
        a -= 2;
        while (a > 0 && (isalnum((unsigned char)t[(size_t)a - 1]) || t[(size_t)a - 1] == '_')) --a;
    }
    return t.substr((size_t)a, (size_t)(b - a));
}

static void list_hits(const std::string &head)
{
    SendMessageA(g_hits, LB_RESETCONTENT, 0, 0);
    SendMessageA(g_hits, WM_SETREDRAW, FALSE, 0);
    for (auto &h : g_hitv) {
        const std::string &t = g_files[(size_t)h.file].text;
        size_t p = 0;
        for (int i = 0; i < h.line; ++i) p = t.find('\n', p) + 1;
        std::string l = trim(t.substr(p, std::min(t.find('\n', p), t.size()) - p));
        l = g_files[(size_t)h.file].rel + ":" + std::to_string(h.line + 1) + "   " + l.substr(0, 200);
        SendMessageA(g_hits, LB_ADDSTRING, 0, (LPARAM)l.c_str());
    }
    SendMessageA(g_hits, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_hits, nullptr, TRUE);
    SendMessageA(g_stat, SB_SETTEXTA, 0, (LPARAM)head.c_str());
}

static std::string low(std::string s) { for (char &c : s) c = (char)tolower((unsigned char)c); return s; }

static void find_all()
{
    char b[200];
    GetWindowTextA(g_find, b, sizeof b);
    std::string w = low(b);
    if (w.empty()) return;
    g_hitv.clear();
    std::vector<int> order;
    if (g_tab >= 0) order.push_back(g_tabv[(size_t)g_tab].file);
    for (int i = 0; i < (int)g_files.size(); ++i) if (order.empty() || order[0] != i) order.push_back(i);
    size_t files = 0;
    for (int fi : order) {
        std::string t = low(g_files[(size_t)fi].text);
        int line = 0, last = -1;
        size_t at = 0;
        bool any = false;
        for (size_t p = t.find(w); p != std::string::npos && g_hitv.size() < 2000; p = t.find(w, p + w.size())) {
            line += (int)std::count(t.begin() + (long)at, t.begin() + (long)p, '\n');
            at = p;
            any = true;
            if (line != last) g_hitv.push_back({ fi, line });
            last = line;
        }
        files += any;
    }
    list_hits(std::to_string(g_hitv.size()) + (g_hitv.size() >= 2000 ? "+" : "") + " lines in " + std::to_string(files) + " files: " + b);
}

static void find_next_here()
{
    HWND s = ed();
    char b[200];
    GetWindowTextA(g_find, b, sizeof b);
    if (!s || !b[0]) return;
    sptr_t end = SS(s, SCI_GETLENGTH), from = SS(s, SCI_GETCURRENTPOS);
    for (int k = 0; k < 2; ++k) {
        SS(s, SCI_SETTARGETSTART, (uptr_t)(k ? 0 : from));
        SS(s, SCI_SETTARGETEND, (uptr_t)end);
        SS(s, SCI_SETSEARCHFLAGS, 0);
        sptr_t p = SS(s, SCI_SEARCHINTARGET, strlen(b), (sptr_t)b);
        if (p < 0) continue;
        SS(s, SCI_SETSEL, (uptr_t)p, p + (sptr_t)strlen(b));
        SS(s, SCI_SCROLLCARET);
        return;
    }
}

static void go_definition()
{
    std::string full = word_here(true), w = word_here(false);
    if (w.empty()) return;
    auto it = g_defs.find(full);
    if (it == g_defs.end()) it = g_defs.find(w);
    if (it != g_defs.end()) { go(it->second.file, it->second.line); return; }
    g_hitv.clear();
    std::string tail = "::" + w;
    for (auto &d : g_defs)
        if (d.first.size() > tail.size() && !d.first.compare(d.first.size() - tail.size(), tail.size(), tail)) g_hitv.push_back({ d.second.file, d.second.line });
    if (g_hitv.size() == 1) { go(g_hitv[0].file, g_hitv[0].line); return; }
    list_hits(g_hitv.empty() ? "no definition of " + w + " here" : std::to_string(g_hitv.size()) + " classes have " + w + ": double-click one");
}

static void go_back()
{
    if (g_backv.empty()) return;
    Spot s = g_backv.back();
    g_backv.pop_back();
    go(s.file, s.line, false);
}

static std::string hook_text(const std::string &fn, const Fn &f, std::string *handler)
{
    size_t c = fn.rfind("::");
    std::string n = "on_" + (c == std::string::npos ? fn : fn.substr(c + 2));
    n = n.substr(0, 31);
    *handler = n;
    int args = (f.conv == 't' ? 1 : f.conv == 'f' ? 2 : 0) + f.args;
    std::string t = "\npublic " + n + "()\n{\n";
    if (f.conv == 't') t += "    new self = wr_hook_arg(0);\n";
    for (int i = f.conv == 't' ? 1 : 0; i < args; ++i) t += "    new a" + std::to_string(i) + " = wr_hook_arg(" + std::to_string(i) + ");\n";
    t += "    log_amx(\"" + fn + "\");\n    return PLUGIN_CONTINUE;      // PLUGIN_HANDLED: the game's own function does not run\n}\n";
    return t;
}

static void hook_function()
{
    HWND s = ed(), d = cur_sci();
    if (!s) return;
    int fi = g_tabv[(size_t)g_tab].file, ln = (int)SS(s, SCI_LINEFROMPOSITION, (uptr_t)SS(s, SCI_GETCURRENTPOS));
    std::string fn = word_here(true);
    auto it = g_fns.find(fn);
    if (it == g_fns.end()) {
        fn.clear();
        for (auto &x : g_fileDefs[(size_t)fi]) if (x.first <= ln) fn = x.second;
        it = g_fns.find(fn);
    }
    if (it == g_fns.end() || !it->second.hook) {
        MessageBoxA(g_wnd, fn.empty() ? "Put the cursor in a function first." : (fn + " cannot be hooked: the exe has no copy of its own, or its start is too short.").c_str(), APP_NAME, MB_ICONINFORMATION);
        return;
    }
    if (!d) { MessageBoxA(g_wnd, "Open a plugin in the main window first.", APP_NAME, MB_ICONINFORMATION); return; }
    std::string h, body = hook_text(fn, it->second, &h);
    sptr_t len = SS(d, SCI_GETLENGTH);
    std::string text((size_t)len + 1, 0);
    SS(d, SCI_GETTEXT, (uptr_t)len + 1, (sptr_t)&text[0]);
    text.resize((size_t)len);
    std::string line = "    wr_hook(\"" + fn + "\", \"" + h + "\");\n";
    size_t p = text.find("public plugin_init()");
    p = p == std::string::npos ? p : text.find('{', p);
    p = p == std::string::npos ? p : text.find('\n', p);
    SS(d, SCI_BEGINUNDOACTION);
    if (text.find("public " + h + "(") == std::string::npos) SS(d, SCI_INSERTTEXT, (uptr_t)len, (sptr_t)body.c_str());
    if (text.find(line.substr(4, line.size() - 5)) != std::string::npos) ;
    else if (p != std::string::npos) SS(d, SCI_INSERTTEXT, p + 1, (sptr_t)line.c_str());
    else SS(d, SCI_INSERTTEXT, 0, (sptr_t)("// put this into plugin_init:\n//" + line).c_str());
    SS(d, SCI_ENDUNDOACTION);
    sptr_t at = SS(d, SCI_GETLENGTH) - (sptr_t)body.size() + 1;
    SS(d, SCI_GOTOPOS, (uptr_t)(at < 0 ? 0 : at));
    SendMessageA(g_stat, SB_SETTEXTA, 0, (LPARAM)("written into the plugin: " + h).c_str());
}

static HTREEITEM add(HTREEITEM up, const std::string &s, LPARAM v)
{
    TVINSERTSTRUCTA t = {};
    t.hParent = up;
    t.hInsertAfter = TVI_LAST;
    t.item.mask = TVIF_TEXT | TVIF_PARAM;
    t.item.pszText = (char *)s.c_str();
    t.item.lParam = v;
    return (HTREEITEM)SendMessageA(g_tree, TVM_INSERTITEMA, 0, (LPARAM)&t);
}
static std::vector<Spot> g_node;

static void fill_tree()
{
    char b[128];
    GetWindowTextA(g_filter, b, sizeof b);
    std::string f = low(b);
    SendMessageA(g_tree, WM_SETREDRAW, FALSE, 0);
    SendMessageA(g_tree, TVM_DELETEITEM, 0, (LPARAM)TVI_ROOT);
    g_node.clear();
    std::map<std::string, HTREEITEM> dir;
    for (size_t i = 0; i < g_files.size(); ++i) {
        const std::string &r = g_files[i].rel;
        if (!f.empty() && low(file_of(r)).find(f) == std::string::npos) continue;
        HTREEITEM up = TVI_ROOT;
        for (size_t a = 0, e; (e = r.find('\\', a)) != std::string::npos; a = e + 1) {
            std::string key = r.substr(0, e);
            if (!dir.count(key)) dir[key] = add(up, r.substr(a, e - a), 0);
            up = dir[key];
        }
        g_node.push_back({ (int)i, 0 });
        add(up, file_of(r), (LPARAM)g_node.size());
    }
    if (f.size() >= 3) {
        HTREEITEM fn = nullptr;
        int n = 0;
        for (auto &d : g_defs) {
            if (low(d.first).find(f) == std::string::npos) continue;
            if (!fn) fn = add(TVI_ROOT, "functions and classes", 0);
            if (++n > 400) { add(fn, "...", 0); break; }
            g_node.push_back({ d.second.file, d.second.line });
            add(fn, d.first, (LPARAM)g_node.size());
        }
        if (fn) SendMessageA(g_tree, TVM_EXPAND, TVE_EXPAND, (LPARAM)fn);
    }
    if (!f.empty()) for (auto &d : dir) SendMessageA(g_tree, TVM_EXPAND, TVE_EXPAND, (LPARAM)d.second);
    else if (dir.count("src")) SendMessageA(g_tree, TVM_EXPAND, TVE_EXPAND, (LPARAM)dir["src"]);
    SendMessageA(g_tree, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_tree, nullptr, TRUE);
}

static void open_selected()
{
    TVITEMA it = {};
    it.mask = TVIF_PARAM;
    it.hItem = (HTREEITEM)SendMessageA(g_tree, TVM_GETNEXTITEM, TVGN_CARET, 0);
    if (!it.hItem || !SendMessageA(g_tree, TVM_GETITEMA, 0, (LPARAM)&it) || it.lParam < 1) return;
    Spot s = g_node[(size_t)it.lParam - 1];
    go(s.file, s.line);
}

static void place()
{
    RECT rc;
    GetClientRect(g_wnd, &rc);
    SendMessageA(g_stat, WM_SIZE, 0, 0);
    RECT sr;
    GetWindowRect(g_stat, &sr);
    const int W = rc.right, H = rc.bottom - (sr.bottom - sr.top), left = 270, bottom = 150;
    MoveWindow(g_filter, 4, 4, left - 8, 22, TRUE);
    MoveWindow(g_tree, 4, 30, left - 8, H - 34, TRUE);
    MoveWindow(g_stabs, left, 4, W - left - 4, 24, TRUE);
    for (auto &t : g_tabv) SetWindowPos(t.sci, HWND_TOP, left, 28, W - left - 4, H - 28 - bottom - 30, 0);
    MoveWindow(g_find, left, H - bottom - 26, W - left - 4, 22, TRUE);
    MoveWindow(g_hits, left, H - bottom, W - left - 4, bottom - 4, TRUE);
}

static void theme()
{
    const Theme &t = g_dark ? DARK : LIGHT;
    SendMessageA(g_tree, TVM_SETBKCOLOR, 0, (LPARAM)t.margin);
    SendMessageA(g_tree, TVM_SETTEXTCOLOR, 0, (LPARAM)t.fg);
    for (auto &x : g_tabv) style_editor(x.sci);
}

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
    case WM_SIZE: if (g_stat) place(); return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO *)l)->ptMinTrackSize = { 700, 450 }; return 0;
    case WM_CLOSE: ShowWindow(h, SW_HIDE); return 0;
    case WM_CTLCOLORLISTBOX: case WM_CTLCOLOREDIT: {
        const Theme &t = g_dark ? DARK : LIGHT;
        static HBRUSH br[2] = { CreateSolidBrush(LIGHT.margin), CreateSolidBrush(DARK.margin) };
        SetTextColor((HDC)w, t.fg);
        SetBkColor((HDC)w, t.margin);
        return (LRESULT)br[g_dark];
    }
    case WM_NOTIFY: {
        NMHDR *n = (NMHDR *)l;
        if (n->hwndFrom == g_stabs && n->code == TCN_SELCHANGE) pick_tab((int)SendMessageA(g_stabs, TCM_GETCURSEL, 0, 0));
        else if (n->hwndFrom == g_tree && n->code == NM_DBLCLK) open_selected();
        else if (n->hwndFrom == ed() && n->code == SCN_UPDATEUI) { brace_match(ed()); show_status(); }
        return 0;
    }
    case WM_COMMAND:
        if ((HWND)l == g_filter && HIWORD(w) == EN_CHANGE) { fill_tree(); return 0; }
        if ((HWND)l == g_hits && HIWORD(w) == LBN_DBLCLK) {
            size_t i = (size_t)SendMessageA(g_hits, LB_GETCURSEL, 0, 0);
            if (i < g_hitv.size()) go(g_hitv[i].file, g_hitv[i].line);
            return 0;
        }
        switch (LOWORD(w)) {
        case IDM_SCLOSE: close_tab(); break;
        case IDM_SFILE: SetFocus(g_filter); SendMessageA(g_filter, EM_SETSEL, 0, -1); break;
        case IDM_SDEF: go_definition(); break;
        case IDM_SBACK: go_back(); break;
        case IDM_SFINDALL: {
            std::string x = word_here(false);
            if (!x.empty()) SetWindowTextA(g_find, x.c_str());
            SetFocus(g_find);
            SendMessageA(g_find, EM_SETSEL, 0, -1);
            break;
        }
        case IDM_SNEXT: find_next_here(); break;
        case IDM_SHOOK: hook_function(); break;
        case IDM_SCOPY: if (ed()) SS(ed(), SCI_COPY); break;
        }
        return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

static bool key(MSG *msg)
{
    if (!g_wnd || GetAncestor(msg->hwnd, GA_ROOT) != g_wnd) return false;
    if (msg->message == WM_KEYDOWN || msg->message == WM_SYSKEYDOWN) {
        bool ctrl = GetKeyState(VK_CONTROL) < 0;
        int c = 0;
        switch (msg->wParam) {
        case 'W': if (ctrl) c = IDM_SCLOSE; break;
        case 'P': if (ctrl) c = IDM_SFILE; break;
        case 'F': if (ctrl) c = IDM_SFINDALL; break;
        case VK_F12: c = IDM_SDEF; break;
        case VK_F3: c = IDM_SNEXT; break;
        case VK_F9: c = IDM_SHOOK; break;
        case VK_LEFT: if (GetKeyState(VK_MENU) < 0) c = IDM_SBACK; break;
        case VK_RETURN:
            if (msg->hwnd == g_find) { find_all(); return true; }
            if (msg->hwnd == g_tree) { open_selected(); return true; }
            if (msg->hwnd == g_filter && !g_node.empty()) { go(g_node[0].file, g_node[0].line); return true; }
        }
        if (c) { SendMessageA(g_wnd, WM_COMMAND, (WPARAM)c, 0); return true; }
    }
    TranslateMessage(msg);
    DispatchMessageA(msg);
    return true;
}

static void open()
{
    if (g_wnd) { ShowWindow(g_wnd, SW_SHOW); if (IsIconic(g_wnd)) ShowWindow(g_wnd, SW_RESTORE); SetForegroundWindow(g_wnd); theme(); return; }
    static const char *BUILD[] = { "", "February 2003", "1.0", "1.2", "an unknown build" };
    int v = exe_build();
    if (v != 3) {
        std::string t = v ? std::string("The game folder has Will Rock ") + BUILD[v] + ".\n\nThe C++ files are those of 1.2: their names and addresses do not fit it. Open them anyway?"
                          : "No willrock.exe in the game folder (Tools > Game folder).\n\nOpen the C++ files of 1.2 anyway?";
        if (MessageBoxA(g_main, t.c_str(), APP_NAME, MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    }
    SetCursor(LoadCursor(nullptr, IDC_WAIT));
    load();
    if (g_files.empty()) { g_loaded = false; MessageBoxA(g_main, ("No C++ files in " + g_dir).c_str(), APP_NAME, MB_ICONINFORMATION); return; }

    WNDCLASSEXA wc = { sizeof wc };
    wc.lpfnWndProc = proc;
    wc.hInstance = g_inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "WRStudioSource";
    wc.hIcon = wc.hIconSm = LoadIconA(g_inst, "APPICON");
    RegisterClassExA(&wc);
    HMENU bar = CreateMenu(), a = CreatePopupMenu(), p = CreatePopupMenu();
    AppendMenuA(a, MF_STRING, IDM_SFILE, "&File or function...\tCtrl+P");
    AppendMenuA(a, MF_STRING, IDM_SDEF, "&Definition\tF12");
    AppendMenuA(a, MF_STRING, IDM_SBACK, "&Back\tAlt+Left");
    AppendMenuA(a, MF_SEPARATOR, 0, nullptr);
    AppendMenuA(a, MF_STRING, IDM_SFINDALL, "Find in &all files...\tCtrl+F");
    AppendMenuA(a, MF_STRING, IDM_SNEXT, "Find &next in this file\tF3");
    AppendMenuA(a, MF_SEPARATOR, 0, nullptr);
    AppendMenuA(a, MF_STRING, IDM_SCLOSE, "&Close tab\tCtrl+W");
    AppendMenuA(p, MF_STRING, IDM_SHOOK, "&Hook this function in my plugin\tF9");
    AppendMenuA(bar, MF_POPUP, (UINT_PTR)a, "&Go");
    AppendMenuA(bar, MF_POPUP, (UINT_PTR)p, "&Plugin");
    std::string title = std::string("Will Rock 1.2 source - ") + std::to_string(g_files.size()) + " files - " + APP_NAME;
    g_wnd = CreateWindowExA(0, "WRStudioSource", title.c_str(), WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, 1250, 820, nullptr, bar, g_inst, nullptr);
    g_filter = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 10, 10, g_wnd, (HMENU)IDC_FILTER, g_inst, nullptr);
    g_tree = CreateWindowExA(0, WC_TREEVIEWA, "", WS_CHILD | WS_VISIBLE | TVS_HASBUTTONS | TVS_LINESATROOT | TVS_SHOWSELALWAYS | TVS_FULLROWSELECT, 0, 0, 10, 10, g_wnd, (HMENU)IDC_TREE, g_inst, nullptr);
    g_stabs = CreateWindowExA(0, WC_TABCONTROLA, "", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | TCS_FOCUSNEVER, 0, 0, 10, 10, g_wnd, (HMENU)IDC_STABS, g_inst, nullptr);
    g_find = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 10, 10, g_wnd, (HMENU)IDC_FIND, g_inst, nullptr);
    g_hits = CreateWindowExA(0, "LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, 0, 0, 10, 10, g_wnd, (HMENU)IDC_HITS, g_inst, nullptr);
    g_stat = CreateWindowExA(0, STATUSCLASSNAMEA, "", WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP, 0, 0, 0, 0, g_wnd, (HMENU)IDC_SSTATUS, g_inst, nullptr);
    for (HWND c : { g_filter, g_tree, g_stabs, g_find, g_stat }) SendMessageA(c, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    SendMessageA(g_hits, WM_SETFONT, (WPARAM)g_monoFont, TRUE);
    SendMessageA(g_filter, EM_SETCUEBANNER, 1, (LPARAM)L"File, function or class...");
    SendMessageA(g_find, EM_SETCUEBANNER, 1, (LPARAM)L"Find in all files: type and press Enter");
    theme();
    fill_tree();
    place();
    ShowWindow(g_wnd, SW_SHOW);
    SetFocus(g_filter);
}

}
