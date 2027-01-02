#include "../wramx/src/pack.h"
#include "orig_files.h"
#include <functional>
#include <algorithm>

namespace sa {

struct Plug { std::string file, wrx, source; };
struct Res { std::string src, dest; bool used; };
struct Job {
    std::string name, version, author, extra;
    std::vector<Plug> plugs;
    std::vector<Res> files;
    bool settings = true, zip = true;
};

static std::string low(std::string s)
{
    for (auto &c : s) c = c == '/' ? '\\' : (char)tolower((unsigned char)c);
    return s;
}
static std::string stem(const std::string &f) { size_t d = f.find_last_of('.'); return d == std::string::npos ? f : f.substr(0, d); }

static void walk(const std::string &dir, const std::string &rel, const std::function<void(const std::string &)> &fn)
{
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA((dir + "\\" + rel + "*").c_str(), &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::string n = fd.cFileName;
        if (n == "." || n == "..") continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) walk(dir, rel + n + "\\", fn);
        else fn(rel + n);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}

static void make_dirs(const std::string &file)
{
    for (size_t i = 3; i < file.size(); ++i) if (file[i] == '\\') CreateDirectoryA(file.substr(0, i).c_str(), nullptr);
}

static std::vector<std::string> texts(const std::string &t)
{
    std::vector<std::string> out;
    for (size_t i = 0; i < t.size(); ++i) {
        if (t[i] == '/' && i + 1 < t.size() && t[i + 1] == '/') { while (i < t.size() && t[i] != '\n') ++i; continue; }
        if (t[i] == '/' && i + 1 < t.size() && t[i + 1] == '*') { i = t.find("*/", i + 2); if (i == std::string::npos) break; ++i; continue; }
        if (t[i] == '\'') { size_t e = i + 1; while (e < t.size() && e < i + 5 && t[e] != '\'') e += t[e] == '^' || t[e] == '\\' ? 2 : 1; i = e; continue; }
        if (t[i] != '"') continue;
        std::string s;
        for (++i; i < t.size() && t[i] != '"' && t[i] != '\n'; ++i) {
            if (t[i] == '^' && i + 1 < t.size()) { ++i; continue; }
            if (t[i] == '%') {
                while (i + 1 < t.size() && (isdigit((unsigned char)t[i + 1]) || strchr(".-+", t[i + 1]))) ++i;
                ++i;
                s += '*';
                continue;
            }
            s += t[i];
        }
        out.push_back(s);
    }
    return out;
}

static bool like(const char *p, const char *s)
{
    for (; *p; ++p, ++s) {
        if (*p == '*') {
            while (*p == '*') ++p;
            if (!*p) return true;
            for (; *s; ++s) if (like(p, s)) return true;
            return false;
        }
        if (*p != *s) return false;
    }
    return !*s;
}

static std::string source_of(const std::string &file)
{
    std::vector<std::string> dirs;
    if (g_cur >= 0 && !g_docs[(size_t)g_cur].path.empty()) dirs.push_back(dir_of(g_docs[(size_t)g_cur].path));
    dirs.push_back(g_gameDir + "\\wramx\\scripting");
    dirs.push_back(g_exeDir);
    for (auto &d : dirs) {
        std::string t;
        if (!read_file(d + "\\" + stem(file) + ".sma", t)) continue;

        for (size_t p = 0; (p = t.find("#include", p)) != std::string::npos; ++p) {
            size_t a = t.find_first_of("<\"", p), e = a == std::string::npos ? a : t.find_first_of(">\"", a + 1);
            if (e == std::string::npos || e - a > 80) continue;
            std::string n = t.substr(a + 1, e - a - 1), x;
            if (read_file(d + "\\" + n, x) || read_file(d + "\\" + n + ".inc", x)) { t += "\n"; t += x; }
            if (t.size() > 4u << 20) break;
        }
        return t;
    }
    return "";
}

static std::vector<Res> resources(const std::vector<Plug> &plugs, const std::string &name)
{
    std::vector<Res> r;
    const std::string mods = g_gameDir + "\\mods", lang = g_gameDir + "\\wramx\\data\\lang";
    for (const char *d : { "override", "sounds", "music" })
        walk(mods + "\\" + d, "", [&](const std::string &f) { r.push_back({ mods + "\\" + d + "\\" + f, std::string("bin\\mods\\") + d + "\\" + f, false }); });
    walk(lang, "", [&](const std::string &f) { r.push_back({ lang + "\\" + f, "bin\\mods\\" + name + "\\data\\lang\\" + f, false }); });

    const std::string game = dir_of(g_gameDir);
    for (const char *d : { "database", "textures", "scenes", "sounds" })
        walk(game + "\\" + d, "", [&](const std::string &f) {
            const std::string rel = std::string(d) + "\\" + f, l = low(rel);
            const size_t dot = l.find_last_of('.');
            const std::string ext = dot == std::string::npos ? "" : l.substr(dot);
            if (ext != ".tpl" && ext != ".pct" && ext != ".lg" && ext != ".wav" && ext != ".mp3") return;
            if (std::binary_search(std::begin(ORIG_FILES), std::end(ORIG_FILES), pack_sum(l.data(), l.size()))) return;
            const std::string dest = (d[0] == 'd' || d[0] == 't' ? "bin\\mods\\override\\" : "") + rel;
            for (auto &x : r) if (low(x.dest) == low(dest)) return;
            r.push_back({ game + "\\" + rel, dest, false });
        });
    std::set<std::string> pats;
    for (auto &p : plugs)
        for (auto &s : texts(p.source)) {
            std::string l = low(s);
            l = l.substr(l.find_last_of('\\') + 1);
            size_t solid = 0;
            for (char c : l) solid += c != '*';
            if (solid >= 3) pats.insert(l);
        }
    for (auto &f : r) {
        const std::string n = low(file_of(f.src));
        for (auto &p : pats) if (like(p.c_str(), n.c_str()) || like(p.c_str(), stem(n).c_str())) { f.used = true; break; }
    }

    for (size_t i = 0; i < r.size(); ++i) {
        const std::string n = low(r[i].src);
        if (!r[i].used || n.size() < 4 || (n.compare(n.size() - 4, 4, ".tpl") && n.compare(n.size() - 3, 3, ".lg"))) continue;
        std::string data;
        read_file(r[i].src, data);
        data = low(data);
        for (auto &t : r) {
            const std::string m = low(file_of(t.src));
            if (!t.used && m.size() > 6 && m.compare(m.size() - 4, 4, ".pct") == 0 && data.find(stem(m)) != std::string::npos) t.used = true;
        }
    }
    std::stable_sort(r.begin(), r.end(), [](const Res &a, const Res &b) { return a.used > b.used; });
    return r;
}

static std::string settings_for(const std::vector<Plug> &plugs)
{
    std::string cfg, out;
    read_file(g_gameDir + "\\wramx\\configs\\wramx.cfg", cfg);
    std::set<std::string> names;
    for (auto &p : plugs) for (auto &s : texts(p.source)) names.insert(low(s));
    size_t at = 0;
    while (at < cfg.size()) {
        size_t e = cfg.find('\n', at);
        std::string l = trim(cfg.substr(at, e == std::string::npos ? std::string::npos : e - at));
        at = e == std::string::npos ? cfg.size() : e + 1;
        size_t sp = l.find_first_of(" \t");
        if (sp != std::string::npos && l[0] != '/' && names.count(low(l.substr(0, sp)))) out += l + "\n";
    }
    return out;
}

static bool good_name(const std::string &n)
{
    if (n.empty() || n.size() > 32 || !_stricmp(n.c_str(), "wramx") || !_stricmp(n.c_str(), "override") || !_stricmp(n.c_str(), "sounds") || !_stricmp(n.c_str(), "music")) return false;
    for (char c : n) if (!isalnum((unsigned char)c) && c != '_' && c != '-') return false;
    return true;
}

static void wipe(const std::string &dir)
{
    std::vector<std::string> dirs;
    std::function<void(const std::string &)> go = [&](const std::string &d) {
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA((d + "\\*").c_str(), &fd);
        if (h == INVALID_HANDLE_VALUE) return;
        do {
            std::string n = fd.cFileName;
            if (n == "." || n == "..") continue;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) go(d + "\\" + n); else DeleteFileA((d + "\\" + n).c_str());
        } while (FindNextFileA(h, &fd));
        FindClose(h);
        RemoveDirectoryA(d.c_str());
    };
    go(dir);
}

static std::string make(const Job &j, std::string &out)
{
    if (!good_name(j.name)) return "Give the mod a name of letters, digits, - and _ (32 at most).";
    if (j.plugs.empty()) return "Pick at least one plugin.";
    std::string dll, loader, names;
    if (!read_file(g_gameDir + "\\mods\\wramx.dll", dll)) return "mods\\wramx.dll is not in the game folder.";
    if (pack_runtime(dll) < 104 || (dll.size() > 8 && !dll.compare(dll.size() - 8, 8, WRPACK_MAGIC)))
        return "The wramx.dll in the game folder is too old for standalone mods. Install the one that came with this WRStudio.";
    if (!read_file(g_gameDir + "\\dinput.dll", loader) || loader.size() < 1000) return "dinput.dll (the loader) is not in the game folder.";
    if (!read_file(g_gameDir + "\\wramx\\configs\\game_1.2.txt", names)) return "wramx\\configs\\game_1.2.txt is missing.";

    std::vector<PackEntry> list = { { "info", "name=" + j.name + "\nversion=" + j.version + "\nauthor=" + j.author + "\n" } };
    for (auto &p : j.plugs) {
        std::string w;
        int32_t size = 0;
        uint16_t magic = 0;
        if (!read_file(p.wrx, w) || w.size() < 60) return "Could not read " + p.wrx;
        memcpy(&size, w.data(), 4);
        memcpy(&magic, w.data() + 4, 2);
        if (magic != 0xF1E0 || size < 60 || (size_t)size > w.size()) return p.file + " is not a compiled plugin.";
        w.resize((size_t)size);
        list.push_back({ "plugin/" + p.file, w });
    }
    const std::string set = j.settings ? settings_for(j.plugs) : "";
    if (!set.empty()) list.push_back({ "settings.cfg", set });
    list.push_back({ "game.txt", names });

    const std::string root = g_gameDir + "\\wramx\\standalone";
    out = root + "\\" + j.name;
    if (exists(out)) {
        if (!exists(out + "\\" + j.name + "_readme.txt")) return "There is already a folder that was not made here: " + out;
        wipe(out);
    }
    auto put = [&](const std::string &rel, const std::string &data) { make_dirs(out + "\\" + rel); return write_file(out + "\\" + rel, data); };
    std::string lic, x, manifest;
    for (const char *f : { "Pawn-NOTICE.txt", "Pawn-LICENSE.txt" }) if (read_file(g_gameDir + "\\wramx\\licenses\\" + f, x)) lic += x + "\r\n\r\n";
    if (lic.empty()) return "wramx\\licenses is missing. It has to go with the mod (the Pawn licence asks for it).";
    std::vector<std::string> made = { "bin\\dinput.dll", "bin\\mods\\" + j.name + ".dll", "bin\\mods\\" + j.name + "_licenses.txt" };
    if (!put(made[0], loader) || !put(made[1], dll + pack_write(list)) || !put(made[2], lic)) return "Could not write in " + out;
    for (auto &f : j.files) {
        if (!f.used) continue;
        make_dirs(out + "\\" + f.dest);
        if (!CopyFileA(f.src.c_str(), (out + "\\" + f.dest).c_str(), FALSE)) return "Could not copy " + f.src;
        made.push_back(f.dest);
    }
    if (!j.extra.empty()) {
        std::string bad;
        walk(j.extra, "", [&](const std::string &f) {
            make_dirs(out + "\\" + f);
            if (!CopyFileA((j.extra + "\\" + f).c_str(), (out + "\\" + f).c_str(), TRUE)) bad = f;
            else made.push_back(f);
        });
        if (!bad.empty()) return "Could not copy " + bad + " (or the mod already has a file of that name).";
    }
    for (auto &f : made) manifest += "  " + f + "\r\n";
    std::string rd = j.name + (j.version.empty() ? "" : " " + j.version) + (j.author.empty() ? "" : " by " + j.author) +
        "\r\n\r\nA mod for Will Rock 1.2.\r\n\r\nINSTALL\r\n"
        "Copy the bin folder (and any other folder here) into your Will Rock folder, the one that already has bin and scenes in it.\r\n"
        "If Windows asks to replace dinput.dll, that is fine when it came from another mod like this one.\r\n\r\n"
        "REMOVE\r\nDelete bin\\mods\\" + j.name + ".dll. Without other mods, bin\\dinput.dll can go too.\r\n\r\n";
    if (!set.empty()) {
        rd += "SETTINGS\r\nThe mod has its settings built in. To change one, make a text file bin\\mods\\" + j.name + ".cfg with lines like these:\r\n\r\n";
        for (char c : set) { if (c == '\n') rd += '\r'; rd += c; }
        rd += "\r\n";
    }
    rd += "FILES\r\n" + manifest;
    if (!put(j.name + "_readme.txt", rd)) return "Could not write in " + out;
    if (j.zip) {
        char sys[MAX_PATH];
        GetSystemDirectoryA(sys, MAX_PATH);
        const std::string zip = root + "\\" + j.name + (j.version.empty() ? "" : "_" + j.version) + ".zip";
        for (char c : j.version) if (!isalnum((unsigned char)c) && !strchr(".-_", c)) return "The version can have letters, digits, dots, - and _.";
        DeleteFileA(zip.c_str());
        DWORD code = 1;
        std::string t = run_capture("\"" + std::string(sys) + "\\tar.exe\" -a -cf \"" + zip + "\" *", out, &code);
        if (code) return "The folder is ready, but the zip could not be made: " + t;
    }
    return "";
}

static std::string compile_to(const std::string &sma, const std::string &wrx)
{
    DWORD code = 1;
    std::string t = run_capture("\"" + g_compiler + "\" \"" + sma + "\" -i\"" + g_includeDir + "\" -o\"" + wrx + "\"", dir_of(sma), &code);
    return code == 0 ? "" : t.empty() ? "the compiler failed" : t;
}

static void about(const std::string &src, std::string &ver, std::string &who)
{
    size_t p = src.find("register_plugin");
    if (p == std::string::npos) return;
    size_t e = src.find(')', p);
    auto t = texts(src.substr(p, e == std::string::npos ? 200 : e - p));
    if (t.size() >= 3) { ver = t[1]; who = t[2]; }
}

static int command(const std::vector<std::string> &a)
{
    Job j;
    std::string err, out;
    if (a.size() < 2) err = "usage: --standalone <name> <plugin.sma or .wrx>...";
    else j.name = a[0];
    for (size_t i = 1; i < a.size() && err.empty(); ++i) {
        Plug p;
        p.wrx = stem(a[i]) + ".wrx";
        p.file = file_of(p.wrx);
        if (low(a[i]) != low(p.wrx)) err = compile_to(a[i], p.wrx);
        std::string beside;
        p.source = read_file(stem(a[i]) + ".sma", beside) ? beside : source_of(p.file);
        if (j.author.empty()) about(p.source, j.version, j.author);
        j.plugs.push_back(p);
    }
    if (err.empty()) { j.files = resources(j.plugs, j.name); err = make(j, out); }
    std::string log = err.empty() ? "made " + out + "\r\n" : "NOT MADE: " + err + "\r\n";
    for (auto &f : j.files) if (f.used) log += "  " + f.dest + "\r\n";
    CreateDirectoryA((g_gameDir + "\\wramx\\standalone").c_str(), nullptr);
    write_file(g_gameDir + "\\wramx\\standalone\\log.txt", log);
    return err.empty() ? 0 : 1;
}

static HWND g_win, g_name, g_ver, g_who, g_plugs, g_files, g_extra, g_set, g_zip, g_note;
static std::vector<Plug> g_all;
static std::vector<Res> g_res;
enum { ID_PLUGS = 20, ID_BROWSE, ID_FILES };

static std::string text_of(HWND h) { char b[MAX_PATH]; GetWindowTextA(h, b, sizeof b); return trim(b); }
static std::vector<Plug> picked()
{
    std::vector<Plug> r;
    for (size_t i = 0; i < g_all.size(); ++i) if (SendMessageA(g_plugs, LB_GETSEL, i, 0) > 0) r.push_back(g_all[i]);
    return r;
}
static void refill()
{
    const auto p = picked();
    g_res = resources(p, "x");
    SendMessageA(g_files, WM_SETREDRAW, FALSE, 0);
    SendMessageA(g_files, LB_RESETCONTENT, 0, 0);
    int n = 0;
    std::string nosrc;
    for (auto &f : g_res) {
        int i = (int)SendMessageA(g_files, LB_ADDSTRING, 0, (LPARAM)(f.dest.compare(0, 9, "bin\\mods\\") ? f.dest : f.dest.substr(9)).c_str());
        if (f.used) { SendMessageA(g_files, LB_SETSEL, TRUE, i); ++n; }
    }
    SendMessageA(g_files, LB_SETTOPINDEX, 0, 0);
    SendMessageA(g_files, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_files, nullptr, TRUE);
    for (auto &x : p) if (x.source.empty()) nosrc += " " + x.file;
    SetWindowTextA(g_note, nosrc.empty() ? (std::to_string(n) + (n == 1 ? " file" : " files") + " named by the plugins picked. Check the list, then click to add or leave out a file.").c_str()
                                         : ("No .sma found for" + nosrc + ": pick its files by hand.").c_str());
}

static void go()
{
    Job j;
    j.name = text_of(g_name); j.version = text_of(g_ver); j.author = text_of(g_who); j.extra = text_of(g_extra);
    if (!j.extra.empty() && !exists(j.extra)) { MessageBoxA(g_win, "That folder is not there.", APP_NAME, MB_ICONWARNING); return; }
    j.plugs = picked();
    j.settings = SendMessageA(g_set, BM_GETCHECK, 0, 0) == BST_CHECKED;
    j.zip = SendMessageA(g_zip, BM_GETCHECK, 0, 0) == BST_CHECKED;
    for (size_t i = 0; i < g_res.size(); ++i) {
        Res f = g_res[i];
        f.used = SendMessageA(g_files, LB_GETSEL, i, 0) > 0;
        const std::string own = "bin\\mods\\x\\";
        if (!f.dest.compare(0, own.size(), own)) f.dest = "bin\\mods\\" + j.name + "\\" + f.dest.substr(own.size());
        j.files.push_back(f);
    }
    SetCursor(LoadCursor(nullptr, IDC_WAIT));
    std::string out, err = make(j, out);
    SetCursor(LoadCursor(nullptr, IDC_ARROW));
    if (!err.empty()) { MessageBoxA(g_win, err.c_str(), APP_NAME, MB_ICONWARNING); return; }
    ShowWindow(g_win, SW_HIDE);
    out_line("standalone mod: " + out);
    g_diags.push_back({"", 0, ""});
    status("%s is ready", j.name.c_str());
    if (MessageBoxA(g_main, (j.name + " is ready. To test it, unpack it into a copy of the game that has no wramx folder.\n\nOpen the folder?").c_str(), APP_NAME, MB_YESNO | MB_ICONINFORMATION) == IDYES)
        ShellExecuteA(nullptr, "open", dir_of(out).c_str(), nullptr, nullptr, SW_SHOW);
}

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_CLOSE) { ShowWindow(h, SW_HIDE); return 0; }
    if (m == WM_COMMAND) {
        if (LOWORD(w) == ID_PLUGS && HIWORD(w) == LBN_SELCHANGE) refill();
        else if (LOWORD(w) == ID_BROWSE) {
            BROWSEINFOA bi = {};
            bi.hwndOwner = h;
            bi.lpszTitle = "A folder laid out like the game's (bin, database, scenes, textures...). Everything in it goes with the mod.";
            bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
            if (LPITEMIDLIST id = SHBrowseForFolderA(&bi)) {
                char b[MAX_PATH];
                if (SHGetPathFromIDListA(id, b)) SetWindowTextA(g_extra, b);
                CoTaskMemFree(id);
            }
        }
        else if (LOWORD(w) == IDOK) go();
        else if (LOWORD(w) == IDCANCEL) ShowWindow(h, SW_HIDE);
        return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

static void open()
{
    if (g_gameDir.empty()) choose_game_dir();
    if (g_gameDir.empty()) return;
    g_all.clear();
    std::string first, ver, who;
    const bool script = g_cur >= 0 && low(g_docs[(size_t)g_cur].title).find(".sma") != std::string::npos;
    if (script) {
        if (!compile(false)) return;
        const Doc &d = g_docs[(size_t)g_cur];
        first = stem(d.title) + ".wrx";
        g_all.push_back({ first, stem(d.path) + ".wrx", source_of(first) });
        about(g_all[0].source, ver, who);
    }
    walk(g_gameDir + "\\wramx\\plugins", "", [&](const std::string &f) {
        if (f.find('\\') != std::string::npos || low(f).size() < 5 || low(f).substr(low(f).size() - 4) != ".wrx" || low(f) == low(first)) return;
        g_all.push_back({ f, g_gameDir + "\\wramx\\plugins\\" + f, source_of(f) });
    });
    if (g_all.empty()) { MessageBoxA(g_main, "Open your script first.", APP_NAME, MB_ICONINFORMATION); return; }
    if (!g_win) {
        WNDCLASSEXA wc = { sizeof wc };
        wc.lpfnWndProc = proc;
        wc.hInstance = g_inst;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = "WRStudioStandalone";
        RegisterClassExA(&wc);
        const DWORD st = WS_POPUP | WS_CAPTION | WS_SYSMENU, c = WS_CHILD | WS_VISIBLE, t = c | WS_TABSTOP;
        RECT r = { 0, 0, 720, 520 }, mr;
        AdjustWindowRect(&r, st, FALSE);
        GetWindowRect(g_main, &mr);
        g_win = CreateWindowExA(WS_EX_DLGMODALFRAME, "WRStudioStandalone", "Make a standalone mod", st,
                                mr.left + 120, mr.top + 70, r.right - r.left, r.bottom - r.top, g_main, nullptr, g_inst, nullptr);
        auto add = [&](const char *cls, const char *s, DWORD style, int x, int y, int w, int h, int id, DWORD ex = 0) {
            HWND n = CreateWindowExA(ex, cls, s, style, x, y, w, h, g_win, (HMENU)(INT_PTR)id, g_inst, nullptr);
            SendMessageA(n, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
            return n;
        };
        add("STATIC", "Name", c, 14, 15, 50, 20, 0);
        g_name = add("EDIT", "", t | ES_AUTOHSCROLL, 66, 12, 210, 24, 11, WS_EX_CLIENTEDGE);
        add("STATIC", "Version", c, 292, 15, 54, 20, 0);
        g_ver = add("EDIT", "", t | ES_AUTOHSCROLL, 348, 12, 70, 24, 12, WS_EX_CLIENTEDGE);
        add("STATIC", "Author", c, 434, 15, 50, 20, 0);
        g_who = add("EDIT", "", t | ES_AUTOHSCROLL, 486, 12, 220, 24, 13, WS_EX_CLIENTEDGE);
        add("STATIC", "Plugins (click to pick)", c, 14, 48, 240, 20, 0);
        g_plugs = add("LISTBOX", "", t | WS_VSCROLL | LBS_NOTIFY | LBS_MULTIPLESEL | LBS_NOINTEGRALHEIGHT, 14, 70, 240, 300, ID_PLUGS, WS_EX_CLIENTEDGE);
        add("STATIC", "Sounds, music, textures and models", c, 268, 48, 430, 20, 0);
        g_files = add("LISTBOX", "", t | WS_VSCROLL | LBS_NOTIFY | LBS_MULTIPLESEL | LBS_NOINTEGRALHEIGHT, 268, 70, 438, 300, ID_FILES, WS_EX_CLIENTEDGE);
        g_note = add("STATIC", "", c, 14, 378, 692, 20, 0);
        add("STATIC", "Extra folder", c, 14, 411, 96, 20, 0);
        g_extra = add("EDIT", "", t | ES_AUTOHSCROLL, 112, 408, 512, 24, 14, WS_EX_CLIENTEDGE);
        add("BUTTON", "Browse...", t, 632, 407, 74, 26, ID_BROWSE);
        g_set = add("BUTTON", "Build in my current settings (from wramx.cfg)", t | BS_AUTOCHECKBOX, 14, 444, 340, 22, 15);
        g_zip = add("BUTTON", "Make a zip too", t | BS_AUTOCHECKBOX, 372, 444, 160, 22, 16);
        SendMessageA(g_set, BM_SETCHECK, BST_CHECKED, 0);
        SendMessageA(g_zip, BM_SETCHECK, BST_CHECKED, 0);
        add("BUTTON", "Make it", t | BS_DEFPUSHBUTTON, 506, 480, 96, 28, IDOK);
        add("BUTTON", "Cancel", t, 610, 480, 96, 28, IDCANCEL);
    }
    SetWindowTextA(g_name, script ? stem(first).c_str() : "");
    SetWindowTextA(g_ver, ver.c_str());
    SetWindowTextA(g_who, who.c_str());
    SendMessageA(g_plugs, LB_RESETCONTENT, 0, 0);
    for (auto &p : g_all) SendMessageA(g_plugs, LB_ADDSTRING, 0, (LPARAM)p.file.c_str());
    if (script) SendMessageA(g_plugs, LB_SETSEL, TRUE, 0);
    refill();
    ShowWindow(g_win, SW_SHOW);
    SetFocus(g_name);
}

}
