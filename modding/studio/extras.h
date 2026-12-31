static const size_t KEEP_BACKUPS = 20;
static std::vector<std::string> g_recent;
static HMENU g_recentMenu;
static HWND g_funcs;
static std::vector<int> g_funcLine;
static bool g_funcStale = true;

static void split_name(const std::string &path, std::string &stem, std::string &ext)
{
    std::string n = file_of(path);
    size_t dot = n.rfind('.');
    stem = n.substr(0, dot);
    ext = dot == std::string::npos ? "" : n.substr(dot);
}

static std::vector<std::string> backups_of(const std::string &path)
{
    std::string dir = dir_of(path) + "\\backup\\", stem, ext;
    split_name(path, stem, ext);
    std::vector<std::string> v;
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA((dir + stem + ".*" + ext).c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return v;
    do {
        std::string n = fd.cFileName;
        if (n.size() != stem.size() + ext.size() + 16 || n[stem.size()] != '.' || n[stem.size() + 9] != '-') continue;
        std::string d = n.substr(stem.size() + 1, 8) + n.substr(stem.size() + 10, 6);
        if (d.find_first_not_of("0123456789") == std::string::npos) v.push_back(dir + n);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    std::sort(v.begin(), v.end());
    return v;
}

static void backup_before_save(const std::string &path, const std::string &text)
{
    std::string old, stem, ext;
    if (!read_file(path, old) || old.empty() || old == text) return;
    split_name(path, stem, ext);
    std::string dir = dir_of(path) + "\\backup";
    CreateDirectoryA(dir.c_str(), nullptr);
    SYSTEMTIME t;
    GetLocalTime(&t);
    char b[64];
    snprintf(b, sizeof b, ".%04d%02d%02d-%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    if (!write_file(dir + "\\" + stem + b + ext, old)) return;
    std::vector<std::string> v = backups_of(path);
    for (size_t i = 0; i + KEEP_BACKUPS < v.size(); ++i) DeleteFileA(v[i].c_str());
}

static void put_text(const std::string &text)
{
    HWND s = cur_sci();
    SS(s, SCI_BEGINUNDOACTION);
    SS(s, SCI_SETTARGETRANGE, 0, SS(s, SCI_GETLENGTH));
    SS(s, SCI_REPLACETARGET, text.size(), (sptr_t)text.c_str());
    SS(s, SCI_ENDUNDOACTION);
}

static void restore_backup()
{
    if (g_cur < 0) return;
    const std::string path = g_docs[(size_t)g_cur].path;
    std::vector<std::string> v;
    if (!path.empty()) v = backups_of(path);
    if (v.empty()) { MessageBoxA(g_main, "This file has no backups yet. One is made each time you save a change.", APP_NAME, MB_ICONINFORMATION); return; }
    std::string stem, ext, text;
    split_name(path, stem, ext);
    HMENU m = CreatePopupMenu();
    for (size_t i = 0; i < v.size(); ++i) {
        std::string s = file_of(v[v.size() - 1 - i]).substr(stem.size() + 1, 15);
        std::string label = s.substr(0, 4) + "-" + s.substr(4, 2) + "-" + s.substr(6, 2) + "   " + s.substr(9, 2) + ":" + s.substr(11, 2) + ":" + s.substr(13, 2);
        AppendMenuA(m, MF_STRING, i + 1, label.c_str());
    }
    POINT pt;
    GetCursorPos(&pt);
    int r = (int)TrackPopupMenu(m, TPM_RETURNCMD, pt.x, pt.y, 0, g_main, nullptr);
    DestroyMenu(m);
    if (r < 1 || !read_file(v[v.size() - (size_t)r], text)) return;
    put_text(text);
    status("Backup loaded, not saved yet. Ctrl+Z goes back to what you had.");
}

static void recent_menu()
{
    if (!g_recentMenu) return;
    while (GetMenuItemCount(g_recentMenu) > 0) DeleteMenu(g_recentMenu, 0, MF_BYPOSITION);
    for (size_t i = 0; i < g_recent.size(); ++i) {
        std::string l = "&" + std::to_string((i + 1) % 10) + "  " + file_of(g_recent[i]) + "    " + dir_of(g_recent[i]);
        AppendMenuA(g_recentMenu, MF_STRING, IDM_RECENT0 + i, l.c_str());
    }
    if (g_recent.empty()) AppendMenuA(g_recentMenu, MF_STRING | MF_GRAYED, 0, "(none)");
}

static void recent_load()
{
    for (int i = 0; i < 10; ++i) {
        char b[MAX_PATH];
        GetPrivateProfileStringA("recent", ("file" + std::to_string(i)).c_str(), "", b, sizeof b, g_iniPath.c_str());
        if (b[0]) g_recent.push_back(b);
    }
}

static void recent_save()
{
    for (size_t i = 0; i < 10; ++i)
        WritePrivateProfileStringA("recent", ("file" + std::to_string(i)).c_str(), i < g_recent.size() ? g_recent[i].c_str() : nullptr, g_iniPath.c_str());
    recent_menu();
}

static void recent_add(const std::string &path)
{
    char full[MAX_PATH];
    if (path.empty() || !GetFullPathNameA(path.c_str(), sizeof full, full, nullptr)) return;
    for (size_t i = 0; i < g_recent.size(); ++i)
        if (!_stricmp(g_recent[i].c_str(), full)) { g_recent.erase(g_recent.begin() + (long)i); break; }
    g_recent.insert(g_recent.begin(), full);
    if (g_recent.size() > 10) g_recent.resize(10);
    recent_save();
}

static void recent_open(size_t i)
{
    if (i >= g_recent.size()) return;
    std::string p = g_recent[i];
    if (exists(p)) { open_path(p); return; }
    g_recent.erase(g_recent.begin() + (long)i);
    recent_save();
    MessageBoxA(g_main, (p + "\n\nis no longer there.").c_str(), APP_NAME, MB_ICONINFORMATION);
}

static void funcs_parse()
{
    g_funcStale = false;
    SendMessageA(g_funcs, WM_SETREDRAW, FALSE, 0);
    SendMessageA(g_funcs, CB_RESETCONTENT, 0, 0);
    g_funcLine.clear();
    HWND s = cur_sci();
    if (s) {
        sptr_t len = SS(s, SCI_GETLENGTH);
        std::string t((size_t)len + 1, 0);
        SS(s, SCI_GETTEXT, (uptr_t)len + 1, (sptr_t)&t[0]);
        t.resize((size_t)len);
        bool comment = false;
        int line = 0;
        for (size_t p = 0; p < t.size(); ++line) {
            size_t e = t.find('\n', p);
            if (e == std::string::npos) e = t.size();
            std::string l = t.substr(p, e - p);
            p = e + 1;
            bool was = comment;
            for (size_t i = 0; i + 1 < l.size(); ++i) {
                if (comment) { if (l[i] == '*' && l[i + 1] == '/') { comment = false; ++i; } }
                else if (l[i] == '/' && l[i + 1] == '/') break;
                else if (l[i] == '"') { while (++i < l.size() && l[i] != '"') if (l[i] == '^' || l[i] == '\\') ++i; }
                else if (l[i] == '/' && l[i + 1] == '*') { comment = true; ++i; }
            }
            if (was || l.empty() || !(isalpha((unsigned char)l[0]) || l[0] == '_' || l[0] == '@')) continue;
            size_t q = l.find('(');
            if (q == std::string::npos || l.find_first_of("=;\"{") < q) continue;
            std::string head = trim(l.substr(0, q)), first = head.substr(0, head.find_first_of(" \t:"));
            if (first == "new" || first == "const" || first == "native" || first == "forward" || first == "enum") continue;
            size_t a = head.find_last_of(" \t:");
            std::string name = a == std::string::npos ? head : head.substr(a + 1);
            if (name.empty()) continue;
            if (first == "public") name += "   (public)";
            SendMessageA(g_funcs, CB_ADDSTRING, 0, (LPARAM)name.c_str());
            g_funcLine.push_back(line);
        }
    }
    SendMessageA(g_funcs, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_funcs, nullptr, TRUE);
}

static void funcs_follow()
{
    HWND s = cur_sci();
    if (!g_funcs || !s || SendMessageA(g_funcs, CB_GETDROPPEDSTATE, 0, 0)) return;
    if (g_funcStale) funcs_parse();
    int ln = (int)SS(s, SCI_LINEFROMPOSITION, (uptr_t)SS(s, SCI_GETCURRENTPOS)), at = -1;
    for (size_t i = 0; i < g_funcLine.size() && g_funcLine[i] <= ln; ++i) at = (int)i;
    if ((int)SendMessageA(g_funcs, CB_GETCURSEL, 0, 0) != at) SendMessageA(g_funcs, CB_SETCURSEL, (WPARAM)at, 0);
}
static void funcs_changed() { g_funcStale = true; funcs_follow(); }

static void funcs_go()
{
    HWND s = cur_sci();
    int i = (int)SendMessageA(g_funcs, CB_GETCURSEL, 0, 0);
    if (!s || i < 0 || i >= (int)g_funcLine.size()) return;
    int line = g_funcLine[(size_t)i];
    SS(s, SCI_ENSUREVISIBLE, (uptr_t)line);
    SS(s, SCI_GOTOLINE, (uptr_t)line);
    SS(s, SCI_SETFIRSTVISIBLELINE, (uptr_t)SS(s, SCI_VISIBLEFROMDOCLINE, (uptr_t)(line > 3 ? line - 3 : 0)));
    SetFocus(s);
}

static bool start_game(const std::string &level)
{
    if (g_gameDir.empty()) choose_game_dir();
    if (g_gameDir.empty()) return false;
    if (FindWindowA("WR_WIN_CLASS", nullptr)) {
        MessageBoxA(g_main, "Will Rock is already running. It takes new plugins by itself (F8). Close it to start another level.", APP_NAME, MB_ICONINFORMATION);
        return false;
    }
    std::string exe = g_gameDir + "\\willrock.exe", cmd = "\"" + exe + "\"";
    if (!exists(exe)) { MessageBoxA(g_main, ("No willrock.exe in " + g_gameDir).c_str(), APP_NAME, MB_ICONERROR); return false; }
    SetEnvironmentVariableA("WR_START_LEVEL", level.empty() ? nullptr : ("..\\scenes\\" + level).c_str());
    STARTUPINFOA si = {};
    si.cb = sizeof si;
    PROCESS_INFORMATION pi = {};
    BOOL ok = CreateProcessA(exe.c_str(), &cmd[0], nullptr, nullptr, FALSE, 0, nullptr, g_gameDir.c_str(), &si, &pi);
    SetEnvironmentVariableA("WR_START_LEVEL", nullptr);
    if (!ok) { MessageBoxA(g_main, "Windows could not start the game.", APP_NAME, MB_ICONERROR); return false; }
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    status("The game is starting%s%s", level.empty() ? "" : " in ", level.c_str());
    return true;
}

static HWND g_pick, g_pickFind, g_pickList;
static std::vector<std::string> g_levels;

static void pick_fill()
{
    char b[80], last[MAX_PATH];
    GetWindowTextA(g_pickFind, b, sizeof b);
    std::string f = srcv::low(b);
    GetPrivateProfileStringA("studio", "last_level", "", last, sizeof last, g_iniPath.c_str());
    SendMessageA(g_pickList, LB_RESETCONTENT, 0, 0);
    int sel = 0;
    for (auto &n : g_levels) {
        if (!f.empty() && srcv::low(n).find(f) == std::string::npos) continue;
        int i = (int)SendMessageA(g_pickList, LB_ADDSTRING, 0, (LPARAM)n.c_str());
        if (!_stricmp(n.c_str(), last)) sel = i;
    }
    SendMessageA(g_pickList, LB_SETCURSEL, (WPARAM)sel, 0);
}

static void pick_start()
{
    int i = (int)SendMessageA(g_pickList, LB_GETCURSEL, 0, 0);
    char b[MAX_PATH] = "";
    if (i < 0 || SendMessageA(g_pickList, LB_GETTEXTLEN, (WPARAM)i, 0) >= MAX_PATH) return;
    SendMessageA(g_pickList, LB_GETTEXT, (WPARAM)i, (LPARAM)b);
    WritePrivateProfileStringA("studio", "last_level", b, g_iniPath.c_str());
    if (start_game(b)) ShowWindow(g_pick, SW_HIDE);
}

static LRESULT CALLBACK pick_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_CLOSE) { ShowWindow(h, SW_HIDE); return 0; }
    if (m == WM_COMMAND) {
        if (l && (HWND)l == g_pickFind) { if (HIWORD(w) == EN_CHANGE) pick_fill(); }
        else if (l && (HWND)l == g_pickList) { if (HIWORD(w) == LBN_DBLCLK) pick_start(); }
        else if (LOWORD(w) == IDOK) pick_start();
        else if (LOWORD(w) == IDCANCEL) ShowWindow(h, SW_HIDE);
        return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

static void pick_level()
{
    if (g_gameDir.empty()) choose_game_dir();
    if (g_gameDir.empty()) return;
    g_levels.clear();
    WIN32_FIND_DATAA fd;
    HANDLE f = FindFirstFileA((dir_of(g_gameDir) + "\\scenes\\*.lg").c_str(), &fd);
    if (f != INVALID_HANDLE_VALUE) {
        do {
            std::string n = fd.cFileName;
            if (n.size() > 3 && !_stricmp(n.c_str() + n.size() - 3, ".lg")) g_levels.push_back(n);
        } while (FindNextFileA(f, &fd));
        FindClose(f);
    }
    std::sort(g_levels.begin(), g_levels.end(), [](const std::string &a, const std::string &b) { return _stricmp(a.c_str(), b.c_str()) < 0; });
    if (g_levels.empty()) { MessageBoxA(g_main, "No levels in the game's scenes folder.", APP_NAME, MB_ICONINFORMATION); return; }
    if (!g_pick) {
        WNDCLASSEXA wc = { sizeof wc };
        wc.lpfnWndProc = pick_proc;
        wc.hInstance = g_inst;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = "WRStudioLevels";
        RegisterClassExA(&wc);
        const DWORD st = WS_POPUP | WS_CAPTION | WS_SYSMENU;
        RECT r = { 0, 0, 380, 460 }, mr;
        AdjustWindowRect(&r, st, FALSE);
        GetWindowRect(g_main, &mr);
        g_pick = CreateWindowExA(WS_EX_DLGMODALFRAME, "WRStudioLevels", "Start the game in a level", st,
                                 mr.left + 200, mr.top + 100, r.right - r.left, r.bottom - r.top, g_main, nullptr, g_inst, nullptr);
        const DWORD c = WS_CHILD | WS_VISIBLE | WS_TABSTOP;
        g_pickFind = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", c | ES_AUTOHSCROLL, 8, 8, 364, 24, g_pick, (HMENU)10, g_inst, nullptr);
        g_pickList = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", "", c | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, 8, 38, 364, 376, g_pick, (HMENU)11, g_inst, nullptr);
        HWND a = CreateWindowExA(0, "BUTTON", "Start", c | BS_DEFPUSHBUTTON, 188, 424, 88, 28, g_pick, (HMENU)IDOK, g_inst, nullptr);
        HWND q = CreateWindowExA(0, "BUTTON", "Cancel", c, 284, 424, 88, 28, g_pick, (HMENU)IDCANCEL, g_inst, nullptr);
        for (HWND x : { g_pickFind, g_pickList, a, q }) SendMessageA(x, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        SendMessageA(g_pickFind, EM_SETCUEBANNER, 1, (LPARAM)L"Level...");
    }
    SetWindowTextA(g_pickFind, "");
    pick_fill();
    ShowWindow(g_pick, SW_SHOW);
    SetFocus(g_pickList);
}
