#define WIN32_LEAN_AND_MEAN
#define _WIN32_IE 0x0600
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shlobj.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cctype>

#include "Scintilla.h"
#include "SciLexer.h"
#include "ILexer.h"
#include "Lexilla.h"
#include "templates.h"
#include <cmath>
#include <cstdarg>

#define APP_NAME "WR Studio"
#define APP_VERSION "1.4"

enum {
    IDM_NEW = 100, IDM_OPEN, IDM_SAVE, IDM_SAVEAS, IDM_SAVEALL, IDM_CLOSE, IDM_EXIT,
    IDM_UNDO, IDM_REDO, IDM_CUT, IDM_COPY, IDM_PASTE, IDM_SELALL, IDM_FIND, IDM_FINDNEXT,
    IDM_REPLACE, IDM_GOTO, IDM_COMMENT, IDM_COMPILE, IDM_INSTALL, IDM_PLUGINSINI, IDM_CFG,
    IDM_GAMEDIR, IDM_OPENGAMEDIR, IDM_DARK, IDM_FONTUP, IDM_FONTDOWN, IDM_REFERENCE, IDM_ABOUT,
    IDM_DOCS, IDM_COMPLETE, IDM_DEBUGGER, IDM_SOURCE, IDM_START, IDM_STARTLEVEL, IDM_RESTORE, IDM_STANDALONE, IDM_TEMPLATE0 = 400, IDM_RECENT0 = 500,
    IDC_TABS = 1000, IDC_EDITOR, IDC_SEARCH, IDC_LIST, IDC_DOC, IDC_OUTPUT, IDC_STATUS, IDC_FUNCS = 990,
};

struct Doc { std::string path, title; HWND sci; bool dirty; };
static std::vector<Doc> g_docs;
static int g_cur = -1;
static HWND g_main, g_tabs, g_search, g_list, g_docView, g_output, g_status, g_findDlg;
static HINSTANCE g_inst;
static HFONT g_uiFont, g_monoFont;
static std::string g_exeDir, g_iniPath, g_gameDir, g_includeDir, g_compiler;
static bool g_dark = true;
static int g_fontSize = 10;
static FINDREPLACEA g_fr;
static char g_findWhat[256], g_replaceWith[256];
static UINT g_findMsg;
static int g_splitX = 260, g_splitY = 150;

struct RefItem { std::string kind, name, sig, doc, file; };
static std::vector<RefItem> g_ref;
static std::map<std::string, size_t> g_refByName;
static std::string g_kwFunctions, g_autoList;
static std::vector<int> g_listMap;

static const char *PAWN_KEYWORDS =
    "assert break case char const continue default defined do else enum exit for forward "
    "goto if native new operator public return sizeof sleep state static stock switch "
    "tagof while true false";
static const char *PAWN_TAGS = "Float bool any _ Fixed";

static sptr_t SS(HWND s, unsigned m, uptr_t w = 0, sptr_t l = 0) { return SendMessageA(s, m, w, l); }
static HWND cur_sci() { return g_cur >= 0 ? g_docs[(size_t)g_cur].sci : nullptr; }

static std::string dir_of(const std::string &p) { size_t i = p.find_last_of("\\/"); return i == std::string::npos ? "." : p.substr(0, i); }
static std::string file_of(const std::string &p) { size_t i = p.find_last_of("\\/"); return i == std::string::npos ? p : p.substr(i + 1); }
static bool exists(const std::string &p) { return GetFileAttributesA(p.c_str()) != INVALID_FILE_ATTRIBUTES; }
static std::string trim(const std::string &s)
{
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
static bool read_file(const std::string &p, std::string &out)
{
    FILE *f = fopen(p.c_str(), "rb");
    if (!f) return false;
    char b[65536]; size_t n;
    out.clear();
    while ((n = fread(b, 1, sizeof b, f)) > 0) out.append(b, n);
    fclose(f);
    return true;
}
static bool write_file(const std::string &p, const std::string &s)
{
    FILE *f = fopen(p.c_str(), "wb");
    if (!f) return false;
    fwrite(s.data(), 1, s.size(), f);
    fclose(f);
    return true;
}
static void status(const char *fmt, ...)
{
    char b[512];
    va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    SendMessageA(g_status, SB_SETTEXTA, 0, (LPARAM)b);
}
static void out_clear() { SendMessageA(g_output, LB_RESETCONTENT, 0, 0); }
static void out_line(const std::string &s)
{
    int i = (int)SendMessageA(g_output, LB_ADDSTRING, 0, (LPARAM)s.c_str());
    SendMessageA(g_output, LB_SETTOPINDEX, (WPARAM)i, 0);
}

static void settings_load()
{
    char b[MAX_PATH];
    GetPrivateProfileStringA("studio", "game_dir", "", b, sizeof b, g_iniPath.c_str());
    g_gameDir = b;
    g_dark = GetPrivateProfileIntA("studio", "dark", 1, g_iniPath.c_str()) != 0;
    g_fontSize = GetPrivateProfileIntA("studio", "font_size", 10, g_iniPath.c_str());
    if (g_fontSize < 6 || g_fontSize > 32) g_fontSize = 10;
}
static void settings_save()
{
    WritePrivateProfileStringA("studio", "game_dir", g_gameDir.c_str(), g_iniPath.c_str());
    WritePrivateProfileStringA("studio", "dark", g_dark ? "1" : "0", g_iniPath.c_str());
    char b[16]; snprintf(b, sizeof b, "%d", g_fontSize);
    WritePrivateProfileStringA("studio", "font_size", b, g_iniPath.c_str());
}

static void locate_tools()
{
    g_compiler.clear();
    g_includeDir.clear();
    std::vector<std::string> cands = { g_exeDir };
    if (!g_gameDir.empty()) cands.push_back(g_gameDir + "\\wramx\\scripting");
    for (auto &d : cands)
        if (exists(d + "\\wrxcc.exe") && exists(d + "\\include\\wramx.inc")) {
            g_compiler = d + "\\wrxcc.exe";
            g_includeDir = d + "\\include";
            break;
        }

    if (g_gameDir.empty()) {
        std::string up = dir_of(dir_of(g_exeDir));
        if (exists(up + "\\WillRock.exe")) g_gameDir = up;
    }
}

static void add_ref(const std::string &kind, const std::string &name, const std::string &sig,
                    const std::string &doc, const std::string &file)
{
    if (name.empty() || g_refByName.count(name)) return;
    g_refByName[name] = g_ref.size();
    g_ref.push_back({kind, name, sig, doc, file});
}

static std::string clean_doc(const std::string &raw)
{
    std::string out, line;
    for (size_t i = 0; i <= raw.size(); ++i) {
        if (i == raw.size() || raw[i] == '\n') {
            std::string t = trim(line);
            while (!t.empty() && (t[0] == '*' || t[0] == '/')) t = trim(t.substr(1));
            if (!t.empty()) { if (!out.empty()) out += "\r\n"; out += t; }
            line.clear();
        } else line += raw[i];
    }
    return out;
}

static void parse_include(const std::string &path)
{
    std::string text;
    if (!read_file(path, text)) return;
    const std::string file = file_of(path);
    std::string pendingDoc;
    size_t i = 0;
    while (i < text.size()) {
        if (text.compare(i, 3, "/**") == 0) {
            size_t e = text.find("*/", i + 3);
            if (e == std::string::npos) break;
            pendingDoc = clean_doc(text.substr(i + 3, e - i - 3));
            i = e + 2;
            continue;
        }
        if (text.compare(i, 2, "/*") == 0) {
            size_t e = text.find("*/", i + 2);
            i = e == std::string::npos ? text.size() : e + 2;
            continue;
        }
        size_t eol = text.find('\n', i);
        if (eol == std::string::npos) eol = text.size();
        std::string line = trim(text.substr(i, eol - i));
        size_t cmt = line.find("//");
        std::string code = trim(cmt == std::string::npos ? line : line.substr(0, cmt));
        auto word_after = [](const std::string &s, size_t from) {
            size_t a = from;
            while (a < s.size() && isspace((unsigned char)s[a])) ++a;
            size_t b = a;
            while (b < s.size() && (isalnum((unsigned char)s[b]) || s[b] == '_' || s[b] == ':')) ++b;
            std::string w = s.substr(a, b - a);
            size_t colon = w.rfind(':');
            return colon == std::string::npos ? w : w.substr(colon + 1);
        };
        if (code.compare(0, 7, "native ") == 0 || code.compare(0, 8, "forward ") == 0 ||
            code.compare(0, 6, "stock ") == 0) {
            std::string kind = code.substr(0, code.find(' '));
            std::string name = word_after(code, kind.size());
            std::string sig = code;
            if (!sig.empty() && sig.back() == ';') sig.pop_back();
            if (name != "operator" && name.find("operator") != 0) add_ref(kind, name, sig, pendingDoc, file);
            pendingDoc.clear();
        } else if (code.compare(0, 6, "const ") == 0 && code.find('=') != std::string::npos &&
                   code.find('{') == std::string::npos) {
            std::string name = word_after(code, 6);
            add_ref("const", name, code, pendingDoc, file);
            pendingDoc.clear();
        } else if (code.compare(0, 8, "#define ") == 0) {
            std::string name = word_after(code, 8);
            size_t paren = name.find('(');
            if (paren != std::string::npos) name = name.substr(0, paren);
            if (name.size() > 1 && name[0] != '_') add_ref("define", name, code, pendingDoc, file);
            pendingDoc.clear();
        } else if (!code.empty() && code[0] != '#') {

            size_t eq = code.find('=');
            if (eq != std::string::npos && code.back() == ',') {
                std::string name = trim(code.substr(0, eq));
                bool ident = !name.empty();
                for (char c : name) if (!(isalnum((unsigned char)c) || c == '_')) ident = false;
                if (ident) add_ref("const", name, code, "", file);
            }
            if (code.find(';') != std::string::npos || code == "}") pendingDoc.clear();
        }
        i = eol + 1;
    }
}

static void load_reference()
{
    g_ref.clear();
    g_refByName.clear();
    if (g_includeDir.empty()) return;
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA((g_includeDir + "\\*.inc").c_str(), &fd);
    std::vector<std::string> files;
    if (h != INVALID_HANDLE_VALUE) {
        do files.push_back(fd.cFileName); while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    std::sort(files.begin(), files.end());
    for (auto &f : files) parse_include(g_includeDir + "\\" + f);
    std::sort(g_ref.begin(), g_ref.end(), [](const RefItem &a, const RefItem &b) { return _stricmp(a.name.c_str(), b.name.c_str()) < 0; });
    g_refByName.clear();
    g_kwFunctions.clear();
    g_autoList.clear();
    for (size_t i = 0; i < g_ref.size(); ++i) {
        g_refByName[g_ref[i].name] = i;
        if (g_ref[i].kind != "const" && g_ref[i].kind != "define") g_kwFunctions += g_ref[i].name + " ";
    }
}

struct Theme { COLORREF bg, fg, cur, sel, margin, marginFg, comment, keyword, func, number, string, chr, pre, op, tag, brace, bad; };
static const Theme DARK  = { RGB(30,30,30), RGB(220,220,220), RGB(40,40,40), RGB(38,79,120), RGB(37,37,38), RGB(133,133,133),
                             RGB(106,153,85), RGB(86,156,214), RGB(220,220,170), RGB(181,206,168), RGB(206,145,120),
                             RGB(206,145,120), RGB(197,134,192), RGB(212,212,212), RGB(78,201,176), RGB(255,215,0), RGB(244,71,71) };
static const Theme LIGHT = { RGB(255,255,255), RGB(0,0,0), RGB(245,245,250), RGB(173,214,255), RGB(240,240,240), RGB(120,120,120),
                             RGB(0,128,0), RGB(0,0,255), RGB(116,83,31), RGB(9,134,88), RGB(163,21,21),
                             RGB(163,21,21), RGB(175,0,219), RGB(0,0,0), RGB(38,127,153), RGB(200,0,0), RGB(255,0,0) };

static void style_editor(HWND s)
{
    const Theme &t = g_dark ? DARK : LIGHT;
    SS(s, SCI_STYLESETFONT, STYLE_DEFAULT, (sptr_t)"Consolas");
    SS(s, SCI_STYLESETSIZE, STYLE_DEFAULT, g_fontSize);
    SS(s, SCI_STYLESETBACK, STYLE_DEFAULT, t.bg);
    SS(s, SCI_STYLESETFORE, STYLE_DEFAULT, t.fg);
    SS(s, SCI_STYLECLEARALL);
    SS(s, SCI_STYLESETBACK, STYLE_LINENUMBER, t.margin);
    SS(s, SCI_STYLESETFORE, STYLE_LINENUMBER, t.marginFg);
    SS(s, SCI_STYLESETFORE, STYLE_BRACELIGHT, t.brace);
    SS(s, SCI_STYLESETBOLD, STYLE_BRACELIGHT, 1);
    SS(s, SCI_STYLESETFORE, STYLE_BRACEBAD, t.bad);
    SS(s, SCI_STYLESETBACK, STYLE_CALLTIP, g_dark ? RGB(50,50,55) : RGB(255,255,225));
    SS(s, SCI_STYLESETFORE, STYLE_CALLTIP, t.fg);
    SS(s, SCI_SETCARETFORE, g_dark ? RGB(240,240,240) : RGB(0,0,0));
    SS(s, SCI_SETCARETLINEVISIBLE, 1);
    SS(s, SCI_SETCARETLINEBACK, t.cur);
    SS(s, SCI_SETSELBACK, 1, t.sel);

    const int C[][2] = {
        {SCE_C_COMMENT, 0}, {SCE_C_COMMENTLINE, 0}, {SCE_C_COMMENTDOC, 0}, {SCE_C_COMMENTLINEDOC, 0},
        {SCE_C_COMMENTDOCKEYWORD, 0}, {SCE_C_WORD, 1}, {SCE_C_WORD2, 2}, {SCE_C_NUMBER, 3},
        {SCE_C_STRING, 4}, {SCE_C_CHARACTER, 5}, {SCE_C_PREPROCESSOR, 6}, {SCE_C_OPERATOR, 7},
        {SCE_C_GLOBALCLASS, 8}, {SCE_C_STRINGEOL, 4},
    };
    const COLORREF cols[] = { t.comment, t.keyword, t.func, t.number, t.string, t.chr, t.pre, t.op, t.tag };
    for (auto &c : C) SS(s, SCI_STYLESETFORE, (uptr_t)c[0], cols[c[1]]);
    SS(s, SCI_STYLESETBOLD, SCE_C_WORD, 1);
    SS(s, SCI_STYLESETITALIC, SCE_C_COMMENTDOC, 1);

    SS(s, SCI_SETMARGINTYPEN, 0, SC_MARGIN_NUMBER);
    SS(s, SCI_SETMARGINWIDTHN, 0, SS(s, SCI_TEXTWIDTH, STYLE_LINENUMBER, (sptr_t)"_99999"));
    SS(s, SCI_SETMARGINTYPEN, 2, SC_MARGIN_SYMBOL);
    SS(s, SCI_SETMARGINMASKN, 2, (sptr_t)SC_MASK_FOLDERS);
    SS(s, SCI_SETMARGINWIDTHN, 2, 14);
    SS(s, SCI_SETMARGINSENSITIVEN, 2, 1);
    SS(s, SCI_SETFOLDMARGINCOLOUR, 1, t.margin);
    SS(s, SCI_SETFOLDMARGINHICOLOUR, 1, t.margin);
    const int markers[][2] = { {SC_MARKNUM_FOLDEROPEN, SC_MARK_BOXMINUS}, {SC_MARKNUM_FOLDER, SC_MARK_BOXPLUS},
        {SC_MARKNUM_FOLDERSUB, SC_MARK_VLINE}, {SC_MARKNUM_FOLDERTAIL, SC_MARK_LCORNER},
        {SC_MARKNUM_FOLDEREND, SC_MARK_BOXPLUSCONNECTED}, {SC_MARKNUM_FOLDEROPENMID, SC_MARK_BOXMINUSCONNECTED},
        {SC_MARKNUM_FOLDERMIDTAIL, SC_MARK_TCORNER} };
    for (auto &m : markers) {
        SS(s, SCI_MARKERDEFINE, (uptr_t)m[0], m[1]);
        SS(s, SCI_MARKERSETFORE, (uptr_t)m[0], t.margin);
        SS(s, SCI_MARKERSETBACK, (uptr_t)m[0], t.marginFg);
    }

    SS(s, SCI_MARKERDEFINE, 1, SC_MARK_BACKGROUND);
    SS(s, SCI_MARKERSETBACK, 1, g_dark ? RGB(90,30,30) : RGB(255,210,210));
}

static void setup_editor(HWND s)
{
    SS(s, SCI_SETCODEPAGE, SC_CP_UTF8);
    SS(s, SCI_SETILEXER, 0, (sptr_t)CreateLexer("cpp"));
    SS(s, SCI_SETKEYWORDS, 0, (sptr_t)PAWN_KEYWORDS);
    SS(s, SCI_SETKEYWORDS, 1, (sptr_t)g_kwFunctions.c_str());
    SS(s, SCI_SETKEYWORDS, 3, (sptr_t)PAWN_TAGS);
    SS(s, SCI_SETPROPERTY, (uptr_t)"fold", (sptr_t)"1");
    SS(s, SCI_SETPROPERTY, (uptr_t)"fold.compact", (sptr_t)"0");
    SS(s, SCI_SETPROPERTY, (uptr_t)"fold.comment", (sptr_t)"1");
    SS(s, SCI_SETPROPERTY, (uptr_t)"styling.within.preprocessor", (sptr_t)"1");
    SS(s, SCI_SETAUTOMATICFOLD, SC_AUTOMATICFOLD_SHOW | SC_AUTOMATICFOLD_CLICK | SC_AUTOMATICFOLD_CHANGE);
    SS(s, SCI_SETTABWIDTH, 4);
    SS(s, SCI_SETUSETABS, 0);
    SS(s, SCI_SETINDENT, 4);
    SS(s, SCI_SETINDENTATIONGUIDES, SC_IV_LOOKBOTH);
    SS(s, SCI_AUTOCSETIGNORECASE, 1);
    SS(s, SCI_AUTOCSETMAXHEIGHT, 12);
    SS(s, SCI_AUTOCSETSEPARATOR, ' ');
    SS(s, SCI_SETMOUSEDWELLTIME, 600);
    SS(s, SCI_SETSCROLLWIDTHTRACKING, 1);
    style_editor(s);
}

static void update_title()
{
    std::string t = APP_NAME;
    if (g_cur >= 0) t = g_docs[(size_t)g_cur].title + (g_docs[(size_t)g_cur].dirty ? " *" : "") + " - " + APP_NAME;
    SetWindowTextA(g_main, t.c_str());
    for (size_t i = 0; i < g_docs.size(); ++i) {
        std::string label = g_docs[i].title + (g_docs[i].dirty ? " *" : "");
        TCITEMA it = {};
        it.mask = TCIF_TEXT;
        it.pszText = (char *)label.c_str();
        SendMessageA(g_tabs, TCM_SETITEMA, i, (LPARAM)&it);
    }
    if (g_cur >= 0) InvalidateRect(g_docs[(size_t)g_cur].sci, nullptr, FALSE);
}

static void layout();
static void choose_game_dir();
static void backup_before_save(const std::string &path, const std::string &text);
static void recent_add(const std::string &path);
static void funcs_changed();

static void select_doc(int i)
{
    if (i < 0 || i >= (int)g_docs.size()) return;
    for (size_t k = 0; k < g_docs.size(); ++k) ShowWindow(g_docs[k].sci, (int)k == i ? SW_SHOW : SW_HIDE);
    g_cur = i;
    SendMessageA(g_tabs, TCM_SETCURSEL, (WPARAM)i, 0);
    layout();
    RedrawWindow(g_docs[(size_t)i].sci, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
    SetFocus(g_docs[(size_t)i].sci);
    funcs_changed();
    update_title();
}

static int new_doc(const std::string &path, const std::string &title, const std::string &text)
{
    Doc d;
    d.path = path;
    d.title = title;
    d.dirty = false;
    d.sci = CreateWindowExA(0, "Scintilla", "", WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, 0, 0, 10, 10, g_main,
                            (HMENU)(INT_PTR)(IDC_EDITOR + (int)g_docs.size()), g_inst, nullptr);
    setup_editor(d.sci);
    SS(d.sci, SCI_SETTEXT, 0, (sptr_t)text.c_str());
    SS(d.sci, SCI_EMPTYUNDOBUFFER);
    SS(d.sci, SCI_SETSAVEPOINT);
    g_docs.push_back(d);
    TCITEMA it = {};
    it.mask = TCIF_TEXT;
    it.pszText = (char *)title.c_str();
    SendMessageA(g_tabs, TCM_INSERTITEMA, g_docs.size() - 1, (LPARAM)&it);
    select_doc((int)g_docs.size() - 1);
    return (int)g_docs.size() - 1;
}

static int find_doc(const std::string &path)
{
    for (size_t i = 0; i < g_docs.size(); ++i) if (!_stricmp(g_docs[i].path.c_str(), path.c_str())) return (int)i;
    return -1;
}

static bool open_path(const std::string &path)
{
    int i = find_doc(path);
    if (i >= 0) { select_doc(i); return true; }
    std::string text;
    if (!read_file(path, text)) { MessageBoxA(g_main, ("Couldn't open " + path).c_str(), APP_NAME, MB_ICONERROR); return false; }

    if (g_docs.size() == 1 && g_docs[0].path.empty() && !g_docs[0].dirty && SS(g_docs[0].sci, SCI_GETLENGTH) == 0) {
        DestroyWindow(g_docs[0].sci);
        g_docs.clear();
        SendMessageA(g_tabs, TCM_DELETEALLITEMS, 0, 0);
        g_cur = -1;
    }
    new_doc(path, file_of(path), text);
    recent_add(path);
    return true;
}

static bool save_doc(int i, bool as)
{
    if (i < 0) return false;
    Doc &d = g_docs[(size_t)i];
    if (d.path.empty() || as) {
        char buf[MAX_PATH];
        snprintf(buf, sizeof buf, "%s", d.path.empty() ? d.title.c_str() : d.path.c_str());
        OPENFILENAMEA of = {};
        of.lStructSize = sizeof of;
        of.hwndOwner = g_main;
        of.lpstrFilter = "Pawn plugin (*.sma)\0*.sma\0Include (*.inc)\0*.inc\0All files\0*.*\0";
        of.lpstrFile = buf;
        of.nMaxFile = sizeof buf;
        of.lpstrDefExt = "sma";
        std::string initial = g_gameDir.empty() ? g_exeDir : g_gameDir + "\\wramx\\scripting";
        of.lpstrInitialDir = initial.c_str();
        of.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
        if (!GetSaveFileNameA(&of)) return false;
        d.path = buf;
        d.title = file_of(d.path);
    }
    int len = (int)SS(d.sci, SCI_GETLENGTH);
    std::string text((size_t)len, '\0');
    SS(d.sci, SCI_GETTEXT, (uptr_t)len + 1, (sptr_t)&text[0]);
    backup_before_save(d.path, text);
    if (!write_file(d.path, text)) { MessageBoxA(g_main, ("Couldn't write " + d.path).c_str(), APP_NAME, MB_ICONERROR); return false; }
    SS(d.sci, SCI_SETSAVEPOINT);
    d.dirty = false;
    update_title();
    recent_add(d.path);
    status("Saved %s", d.path.c_str());
    return true;
}

static bool close_doc(int i)
{
    if (i < 0) return true;
    if (g_docs[(size_t)i].dirty) {
        int r = MessageBoxA(g_main, ("Save changes to " + g_docs[(size_t)i].title + "?").c_str(), APP_NAME, MB_YESNOCANCEL | MB_ICONQUESTION);
        if (r == IDCANCEL) return false;
        if (r == IDYES && !save_doc(i, false)) return false;
    }
    DestroyWindow(g_docs[(size_t)i].sci);
    g_docs.erase(g_docs.begin() + i);
    SendMessageA(g_tabs, TCM_DELETEITEM, (WPARAM)i, 0);
    if (g_docs.empty()) { g_cur = -1; new_doc("", "untitled.sma", ""); }
    else select_doc(std::min(i, (int)g_docs.size() - 1));
    return true;
}

struct Diag { std::string file; int line; std::string text; };
static std::vector<Diag> g_diags;

static std::string run_capture(const std::string &cmd, const std::string &cwd, DWORD *exitCode)
{
    SECURITY_ATTRIBUTES sa = { sizeof sa, nullptr, TRUE };
    HANDLE rd, wr;
    CreatePipe(&rd, &wr, &sa, 0);
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOA si = {};
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.hStdOutput = wr;
    si.hStdError = wr;
    si.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION pi = {};
    std::string c = cmd, out;
    if (!CreateProcessA(nullptr, &c[0], nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, cwd.c_str(), &si, &pi)) {
        CloseHandle(rd); CloseHandle(wr);
        *exitCode = (DWORD)-1;
        return "could not start the compiler";
    }
    CloseHandle(wr);
    char b[4096]; DWORD n;
    while (ReadFile(rd, b, sizeof b, &n, nullptr) && n) out.append(b, n);
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, exitCode);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread); CloseHandle(rd);
    return out;
}

static void clear_error_marks()
{
    for (auto &d : g_docs) SS(d.sci, SCI_MARKERDELETEALL, 1);
}

static void jump_to(const std::string &file, int line)
{
    std::string path = file;
    if (!exists(path) && g_cur >= 0) path = dir_of(g_docs[(size_t)g_cur].path) + "\\" + file;
    if (!open_path(path)) return;
    HWND s = cur_sci();
    SS(s, SCI_ENSUREVISIBLEENFORCEPOLICY, (uptr_t)(line - 1));
    SS(s, SCI_GOTOLINE, (uptr_t)(line - 1));
    SS(s, SCI_VERTICALCENTRECARET);
    SetFocus(s);
}

static bool add_to_plugins_ini(const std::string &wrx)
{
    std::string ini = g_gameDir + "\\wramx\\configs\\plugins.ini", text;
    read_file(ini, text);
    std::string lower = text;
    for (auto &c : lower) c = (char)tolower((unsigned char)c);
    std::string want = wrx;
    for (auto &c : want) c = (char)tolower((unsigned char)c);
    size_t p = 0;
    while ((p = lower.find(want, p)) != std::string::npos) {
        size_t ls = lower.rfind('\n', p);
        ls = ls == std::string::npos ? 0 : ls + 1;
        if (trim(lower.substr(ls, p - ls)).empty()) return false;
        p += want.size();
    }
    if (!text.empty() && text.back() != '\n') text += "\r\n";
    text += wrx + "\r\n";
    CreateDirectoryA((g_gameDir + "\\wramx").c_str(), nullptr);
    CreateDirectoryA((g_gameDir + "\\wramx\\configs").c_str(), nullptr);
    write_file(ini, text);
    return true;
}

static bool compile(bool install)
{
    if (g_cur < 0) return false;
    if (g_compiler.empty()) {
        MessageBoxA(g_main, "wrxcc.exe was not found. Put WR Studio in <game>\\wramx\\scripting, or set the game folder (Tools > Game folder).",
                    APP_NAME, MB_ICONWARNING);
        return false;
    }
    if (g_docs[(size_t)g_cur].dirty || g_docs[(size_t)g_cur].path.empty())
        if (!save_doc(g_cur, false)) return false;
    const Doc &d = g_docs[(size_t)g_cur];
    std::string base = d.title.substr(0, d.title.find_last_of('.'));
    std::string outDir = dir_of(d.path);
    if (install) {
        if (g_gameDir.empty()) { MessageBoxA(g_main, "Set the game folder first (Tools > Game folder).", APP_NAME, MB_ICONWARNING); return false; }
        outDir = g_gameDir + "\\wramx\\plugins";
        CreateDirectoryA((g_gameDir + "\\wramx").c_str(), nullptr);
        CreateDirectoryA(outDir.c_str(), nullptr);
    }
    std::string out = outDir + "\\" + base + ".wrx";
    std::string cmd = "\"" + g_compiler + "\" \"" + d.path + "\" -i\"" + g_includeDir + "\" -o\"" + out + "\"";
    out_clear();
    g_diags.clear();
    clear_error_marks();
    out_line("> wrxcc " + d.title + " -> " + out);
    g_diags.push_back({"", 0, ""});
    DWORD code = 0;
    std::string text = run_capture(cmd, dir_of(d.path), &code);
    int errors = 0, warnings = 0;
    size_t s = 0;
    while (s < text.size()) {
        size_t e = text.find('\n', s);
        std::string line = trim(text.substr(s, e == std::string::npos ? std::string::npos : e - s));
        s = e == std::string::npos ? text.size() : e + 1;
        if (line.empty() || line.find("WRAMX compiler") == 0) continue;
        Diag dg{"", 0, line};

        size_t lp = line.find('('), rp = line.find(')');
        if (lp != std::string::npos && rp != std::string::npos && rp > lp && line.find(" : ", rp) == rp + 1) {
            dg.file = line.substr(0, lp);
            dg.line = atoi(line.c_str() + lp + 1);
            if (line.find("error", rp) != std::string::npos) ++errors;
            else if (line.find("warning", rp) != std::string::npos) ++warnings;
            int di = find_doc(dg.file);
            if (di < 0 && !_stricmp(file_of(dg.file).c_str(), d.title.c_str())) di = g_cur;
            if (di >= 0 && line.find("error", rp) != std::string::npos)
                SS(g_docs[(size_t)di].sci, SCI_MARKERADD, (uptr_t)(dg.line - 1), 1);
        }
        out_line(line);
        g_diags.push_back(dg);
    }
    bool ok = code == 0 && errors == 0 && exists(out);
    if (ok && install) {
        if (add_to_plugins_ini(base + ".wrx")) out_line("added " + base + ".wrx to wramx\\configs\\plugins.ini");
        out_line("installed: the game reloads it automatically if it is running");
        g_diags.push_back({"", 0, ""});
        g_diags.push_back({"", 0, ""});
    }
    status(ok ? "%s: compiled, %d warning(s)%s" : "%s: %d error(s), %d warning(s)", d.title.c_str(),
           ok ? warnings : errors, ok ? (install ? ", installed" : "") : "", warnings);
    if (!ok) MessageBeep(MB_ICONWARNING);
    return ok;
}

static void fill_reference(const char *filter)
{
    SendMessageA(g_list, LB_RESETCONTENT, 0, 0);
    g_listMap.clear();
    std::string f = filter ? filter : "";
    for (auto &c : f) c = (char)tolower((unsigned char)c);
    for (size_t i = 0; i < g_ref.size(); ++i) {
        std::string n = g_ref[i].name;
        std::string l = n;
        for (auto &c : l) c = (char)tolower((unsigned char)c);
        if (!f.empty() && l.find(f) == std::string::npos) continue;
        std::string row = n + "   (" + g_ref[i].kind + ")";
        SendMessageA(g_list, LB_ADDSTRING, 0, (LPARAM)row.c_str());
        g_listMap.push_back((int)i);
    }
    char b[64];
    snprintf(b, sizeof b, "%d functions and constants", (int)g_listMap.size());
    status("%s", b);
}

static void show_reference(int row)
{
    if (row < 0 || row >= (int)g_listMap.size()) return;
    const RefItem &r = g_ref[(size_t)g_listMap[(size_t)row]];
    std::string t = r.sig + "\r\n\r\n" + (r.doc.empty() ? "(no description)" : r.doc) + "\r\n\r\n" + r.file;
    SetWindowTextA(g_docView, t.c_str());
}

static void insert_reference(int row)
{
    HWND s = cur_sci();
    if (!s || row < 0 || row >= (int)g_listMap.size()) return;
    const RefItem &r = g_ref[(size_t)g_listMap[(size_t)row]];
    std::string ins = r.name;
    if (r.kind == "native" || r.kind == "stock") ins += "(";
    SS(s, SCI_REPLACESEL, 0, (sptr_t)ins.c_str());
    SetFocus(s);
}

static std::string word_before(HWND s, sptr_t pos)
{
    sptr_t start = SS(s, SCI_WORDSTARTPOSITION, (uptr_t)pos, 1);
    if (pos - start <= 0) return {};
    std::string w((size_t)(pos - start), '\0');
    Sci_TextRangeFull tr;
    tr.chrg.cpMin = start;
    tr.chrg.cpMax = pos;
    std::vector<char> buf((size_t)(pos - start) + 1);
    tr.lpstrText = buf.data();
    SS(s, SCI_GETTEXTRANGEFULL, 0, (sptr_t)&tr);
    return std::string(buf.data());
}

static void autocomplete(HWND s, size_t minLen = 3)
{
    sptr_t pos = SS(s, SCI_GETCURRENTPOS);
    std::string w = word_before(s, pos);
    if (w.size() < minLen) return;
    std::string list;
    int n = 0;
    for (auto &r : g_ref)
        if (!_strnicmp(r.name.c_str(), w.c_str(), w.size())) { list += r.name + " "; if (++n > 60) break; }
    if (!list.empty()) { list.pop_back(); SS(s, SCI_AUTOCSHOW, w.size(), (sptr_t)list.c_str()); }
}

static void calltip(HWND s)
{

    sptr_t pos = SS(s, SCI_GETCURRENTPOS) - 1;
    std::string w = word_before(s, pos);
    auto it = g_refByName.find(w);
    if (it == g_refByName.end()) return;
    const RefItem &r = g_ref[it->second];
    std::string tip = r.sig;
    if (!r.doc.empty()) {
        std::string first = r.doc.substr(0, r.doc.find('\r'));
        tip += "\n" + first;
    }
    SS(s, SCI_CALLTIPSHOW, (uptr_t)pos, (sptr_t)tip.c_str());
}

static void auto_indent(HWND s, int ch)
{
    sptr_t line = SS(s, SCI_LINEFROMPOSITION, (uptr_t)SS(s, SCI_GETCURRENTPOS));
    if (ch == '\n' || ch == '\r') {
        if (line == 0) return;
        int ind = (int)SS(s, SCI_GETLINEINDENTATION, (uptr_t)(line - 1));

        sptr_t end = SS(s, SCI_GETLINEENDPOSITION, (uptr_t)(line - 1));
        sptr_t p = end - 1;
        while (p >= 0 && (SS(s, SCI_GETCHARAT, (uptr_t)p) == ' ' || SS(s, SCI_GETCHARAT, (uptr_t)p) == '\t')) --p;
        if (p >= 0 && SS(s, SCI_GETCHARAT, (uptr_t)p) == '{') ind += 4;
        SS(s, SCI_SETLINEINDENTATION, (uptr_t)line, ind);
        SS(s, SCI_GOTOPOS, (uptr_t)SS(s, SCI_GETLINEINDENTPOSITION, (uptr_t)line));
    } else if (ch == '}') {
        int ind = (int)SS(s, SCI_GETLINEINDENTATION, (uptr_t)line);
        sptr_t start = SS(s, SCI_POSITIONFROMLINE, (uptr_t)line);
        if (SS(s, SCI_GETLINEINDENTPOSITION, (uptr_t)line) == SS(s, SCI_GETCURRENTPOS) - 1 && ind >= 4) {
            SS(s, SCI_SETLINEINDENTATION, (uptr_t)line, ind - 4);
            (void)start;
        }
    }
}

static void brace_match(HWND s)
{
    sptr_t pos = SS(s, SCI_GETCURRENTPOS);
    auto is_brace = [&](sptr_t p) { int c = (int)SS(s, SCI_GETCHARAT, (uptr_t)p); return c && strchr("(){}[]", c); };
    sptr_t at = -1;
    if (pos > 0 && is_brace(pos - 1)) at = pos - 1;
    else if (is_brace(pos)) at = pos;
    if (at < 0) { SS(s, SCI_BRACEHIGHLIGHT, (uptr_t)-1, -1); return; }
    sptr_t m = SS(s, SCI_BRACEMATCH, (uptr_t)at, 0);
    if (m < 0) SS(s, SCI_BRACEBADLIGHT, (uptr_t)at);
    else SS(s, SCI_BRACEHIGHLIGHT, (uptr_t)at, m);
}

static void toggle_comment(HWND s)
{
    sptr_t a = SS(s, SCI_LINEFROMPOSITION, (uptr_t)SS(s, SCI_GETSELECTIONSTART));
    sptr_t b = SS(s, SCI_LINEFROMPOSITION, (uptr_t)SS(s, SCI_GETSELECTIONEND));
    bool allCommented = true;
    for (sptr_t l = a; l <= b; ++l) {
        sptr_t p = SS(s, SCI_GETLINEINDENTPOSITION, (uptr_t)l);
        if (!(SS(s, SCI_GETCHARAT, (uptr_t)p) == '/' && SS(s, SCI_GETCHARAT, (uptr_t)p + 1) == '/')) allCommented = false;
    }
    SS(s, SCI_BEGINUNDOACTION);
    for (sptr_t l = a; l <= b; ++l) {
        sptr_t p = SS(s, SCI_GETLINEINDENTPOSITION, (uptr_t)l);
        if (allCommented) { SS(s, SCI_SETTARGETRANGE, (uptr_t)p, p + 2); SS(s, SCI_REPLACETARGET, 0, (sptr_t)""); }
        else { SS(s, SCI_INSERTTEXT, (uptr_t)p, (sptr_t)"//"); }
    }
    SS(s, SCI_ENDUNDOACTION);
}

static bool find_next(bool fromDialog, bool down, bool matchCase, bool whole)
{
    HWND s = cur_sci();
    if (!s || !g_findWhat[0]) return false;
    int flags = (matchCase ? SCFIND_MATCHCASE : 0) | (whole ? SCFIND_WHOLEWORD : 0);
    SS(s, SCI_SETSEARCHFLAGS, (uptr_t)flags);
    sptr_t len = SS(s, SCI_GETLENGTH);
    sptr_t from = down ? SS(s, SCI_GETSELECTIONEND) : SS(s, SCI_GETSELECTIONSTART);
    SS(s, SCI_SETTARGETRANGE, (uptr_t)from, down ? len : 0);
    sptr_t r = SS(s, SCI_SEARCHINTARGET, strlen(g_findWhat), (sptr_t)g_findWhat);
    if (r < 0) {
        SS(s, SCI_SETTARGETRANGE, down ? 0 : (uptr_t)len, down ? from : from);
        r = SS(s, SCI_SEARCHINTARGET, strlen(g_findWhat), (sptr_t)g_findWhat);
    }
    if (r < 0) { status("\"%s\" not found", g_findWhat); (void)fromDialog; return false; }
    SS(s, SCI_SETSEL, (uptr_t)SS(s, SCI_GETTARGETSTART), SS(s, SCI_GETTARGETEND));
    SS(s, SCI_SCROLLCARET);
    return true;
}

static void replace_all(bool matchCase, bool whole)
{
    HWND s = cur_sci();
    if (!s || !g_findWhat[0]) return;
    SS(s, SCI_SETSEARCHFLAGS, (uptr_t)((matchCase ? SCFIND_MATCHCASE : 0) | (whole ? SCFIND_WHOLEWORD : 0)));
    SS(s, SCI_BEGINUNDOACTION);
    int n = 0;
    sptr_t pos = 0;
    for (;;) {
        SS(s, SCI_SETTARGETRANGE, (uptr_t)pos, SS(s, SCI_GETLENGTH));
        if (SS(s, SCI_SEARCHINTARGET, strlen(g_findWhat), (sptr_t)g_findWhat) < 0) break;
        SS(s, SCI_REPLACETARGET, (uptr_t)-1, (sptr_t)g_replaceWith);
        pos = SS(s, SCI_GETTARGETEND);
        ++n;
    }
    SS(s, SCI_ENDUNDOACTION);
    status("Replaced %d occurrence(s)", n);
}

static std::string g_gotoText;
static INT_PTR CALLBACK goto_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m) {
    case WM_INITDIALOG: SetFocus(GetDlgItem(h, 10)); return FALSE;
    case WM_COMMAND:
        if (LOWORD(w) == IDOK) { char b[32]; GetDlgItemTextA(h, 10, b, sizeof b); g_gotoText = b; EndDialog(h, 1); return TRUE; }
        if (LOWORD(w) == IDCANCEL) { EndDialog(h, 0); return TRUE; }
        break;
    }
    return FALSE;
}

static void go_to_line()
{
    HWND s = cur_sci();
    if (!s) return;
    struct { DLGTEMPLATE t; WORD menu, cls, title[16]; } *dt;
    std::vector<BYTE> buf(1024, 0);
    BYTE *p = buf.data();
    DLGTEMPLATE *t = (DLGTEMPLATE *)p;
    t->style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_SETFONT;
    t->cdit = 3;
    t->cx = 150; t->cy = 50;
    p += sizeof(DLGTEMPLATE);
    *(WORD *)p = 0; p += 2;
    *(WORD *)p = 0; p += 2;
    const wchar_t *title = L"Go to line";
    memcpy(p, title, (wcslen(title) + 1) * 2); p += (wcslen(title) + 1) * 2;
    *(WORD *)p = 9; p += 2;
    const wchar_t *font = L"Segoe UI";
    memcpy(p, font, (wcslen(font) + 1) * 2); p += (wcslen(font) + 1) * 2;
    auto item = [&](DWORD style, short x, short y, short cx, short cy, WORD id, WORD cls, const wchar_t *text) {
        p = (BYTE *)(((uintptr_t)p + 3) & ~(uintptr_t)3);
        DLGITEMTEMPLATE *it = (DLGITEMTEMPLATE *)p;
        it->style = style | WS_CHILD | WS_VISIBLE;
        it->x = x; it->y = y; it->cx = cx; it->cy = cy; it->id = id;
        p += sizeof(DLGITEMTEMPLATE);
        *(WORD *)p = 0xFFFF; p += 2; *(WORD *)p = cls; p += 2;
        memcpy(p, text, (wcslen(text) + 1) * 2); p += (wcslen(text) + 1) * 2;
        *(WORD *)p = 0; p += 2;
    };
    item(WS_BORDER | WS_TABSTOP | ES_NUMBER, 8, 8, 80, 14, 10, 0x0081, L"");
    item(WS_TABSTOP | BS_DEFPUSHBUTTON, 96, 7, 46, 15, IDOK, 0x0080, L"Go");
    item(WS_TABSTOP, 96, 26, 46, 15, IDCANCEL, 0x0080, L"Cancel");
    (void)dt;
    if (DialogBoxIndirectA(g_inst, t, g_main, goto_proc) == 1 && !g_gotoText.empty()) {
        int line = atoi(g_gotoText.c_str());
        SS(s, SCI_ENSUREVISIBLEENFORCEPOLICY, (uptr_t)(line - 1));
        SS(s, SCI_GOTOLINE, (uptr_t)(line - 1));
        SS(s, SCI_VERTICALCENTRECARET);
    }
}

#include "debugger.h"
#include "srcview.h"
#include "extras.h"
#include "standalone.h"

static HMENU build_menu()
{
    HMENU bar = CreateMenu(), file = CreatePopupMenu(), tmpl = CreatePopupMenu(), edit = CreatePopupMenu(),
          build = CreatePopupMenu(), tools = CreatePopupMenu(), view = CreatePopupMenu(), help = CreatePopupMenu();
    for (size_t i = 0; i < sizeof TEMPLATES / sizeof TEMPLATES[0]; ++i)
        AppendMenuA(tmpl, MF_STRING, IDM_TEMPLATE0 + i, TEMPLATES[i].menu);
    AppendMenuA(file, MF_STRING, IDM_NEW, "&New\tCtrl+N");
    AppendMenuA(file, MF_POPUP, (UINT_PTR)tmpl, "New from &template");
    AppendMenuA(file, MF_STRING, IDM_OPEN, "&Open...\tCtrl+O");
    g_recentMenu = CreatePopupMenu();
    recent_menu();
    AppendMenuA(file, MF_POPUP, (UINT_PTR)g_recentMenu, "&Recent files");
    AppendMenuA(file, MF_STRING, IDM_SAVE, "&Save\tCtrl+S");
    AppendMenuA(file, MF_STRING, IDM_SAVEAS, "Save &as...");
    AppendMenuA(file, MF_STRING, IDM_SAVEALL, "Save a&ll\tCtrl+Shift+S");
    AppendMenuA(file, MF_STRING, IDM_RESTORE, "Go back to a &backup...");
    AppendMenuA(file, MF_STRING, IDM_CLOSE, "&Close\tCtrl+W");
    AppendMenuA(file, MF_SEPARATOR, 0, nullptr);
    AppendMenuA(file, MF_STRING, IDM_EXIT, "E&xit");
    AppendMenuA(edit, MF_STRING, IDM_UNDO, "&Undo\tCtrl+Z");
    AppendMenuA(edit, MF_STRING, IDM_REDO, "&Redo\tCtrl+Y");
    AppendMenuA(edit, MF_SEPARATOR, 0, nullptr);
    AppendMenuA(edit, MF_STRING, IDM_CUT, "Cu&t\tCtrl+X");
    AppendMenuA(edit, MF_STRING, IDM_COPY, "&Copy\tCtrl+C");
    AppendMenuA(edit, MF_STRING, IDM_PASTE, "&Paste\tCtrl+V");
    AppendMenuA(edit, MF_STRING, IDM_SELALL, "Select &all\tCtrl+A");
    AppendMenuA(edit, MF_SEPARATOR, 0, nullptr);
    AppendMenuA(edit, MF_STRING, IDM_FIND, "&Find...\tCtrl+F");
    AppendMenuA(edit, MF_STRING, IDM_FINDNEXT, "Find &next\tF3");
    AppendMenuA(edit, MF_STRING, IDM_REPLACE, "R&eplace...\tCtrl+H");
    AppendMenuA(edit, MF_STRING, IDM_GOTO, "&Go to line...\tCtrl+G");
    AppendMenuA(edit, MF_STRING, IDM_COMMENT, "Toggle co&mment\tCtrl+/");
    AppendMenuA(edit, MF_STRING, IDM_COMPLETE, "Complete &word\tCtrl+Space");
    AppendMenuA(build, MF_STRING, IDM_COMPILE, "&Compile\tF7");
    AppendMenuA(build, MF_STRING, IDM_INSTALL, "Compile && &install to the game\tF8");
    AppendMenuA(build, MF_SEPARATOR, 0, nullptr);
    AppendMenuA(build, MF_STRING, IDM_STANDALONE, "&Make a standalone mod...\tF9");
    AppendMenuA(build, MF_SEPARATOR, 0, nullptr);
    AppendMenuA(build, MF_STRING, IDM_START, "&Start the game\tF5");
    AppendMenuA(build, MF_STRING, IDM_STARTLEVEL, "Start in a &level...\tShift+F5");
    AppendMenuA(build, MF_SEPARATOR, 0, nullptr);
    AppendMenuA(build, MF_STRING, IDM_PLUGINSINI, "Open &plugins.ini");
    AppendMenuA(build, MF_STRING, IDM_CFG, "Open wramx.&cfg (plugin settings)");
    AppendMenuA(tools, MF_STRING, IDM_GAMEDIR, "&Game folder...");
    AppendMenuA(tools, MF_STRING, IDM_OPENGAMEDIR, "&Open the game folder");
    AppendMenuA(tools, MF_SEPARATOR, 0, nullptr);
    AppendMenuA(tools, MF_STRING, IDM_DEBUGGER, "&Level debugger (live)\tF11");
    AppendMenuA(tools, MF_STRING, IDM_SOURCE, "Game &source (C++ files)\tF10");
    AppendMenuA(view, MF_STRING | (g_dark ? MF_CHECKED : 0), IDM_DARK, "&Dark theme");
    AppendMenuA(view, MF_STRING, IDM_FONTUP, "&Bigger text\tCtrl++");
    AppendMenuA(view, MF_STRING, IDM_FONTDOWN, "&Smaller text\tCtrl+-");
    AppendMenuA(help, MF_STRING, IDM_REFERENCE, "Function &reference\tF1");
    AppendMenuA(help, MF_STRING, IDM_DOCS, "Scripting &guide");
    AppendMenuA(help, MF_STRING, IDM_ABOUT, "&About");
    AppendMenuA(bar, MF_POPUP, (UINT_PTR)file, "&File");
    AppendMenuA(bar, MF_POPUP, (UINT_PTR)edit, "&Edit");
    AppendMenuA(bar, MF_POPUP, (UINT_PTR)build, "&Build");
    AppendMenuA(bar, MF_POPUP, (UINT_PTR)tools, "&Tools");
    AppendMenuA(bar, MF_POPUP, (UINT_PTR)view, "&View");
    AppendMenuA(bar, MF_POPUP, (UINT_PTR)help, "&Help");
    return bar;
}

static HACCEL build_accels()
{
    ACCEL a[] = {
        {FCONTROL | FVIRTKEY, 'N', IDM_NEW}, {FCONTROL | FVIRTKEY, 'O', IDM_OPEN},
        {FCONTROL | FVIRTKEY, 'S', IDM_SAVE}, {FCONTROL | FSHIFT | FVIRTKEY, 'S', IDM_SAVEALL},
        {FCONTROL | FVIRTKEY, 'W', IDM_CLOSE}, {FCONTROL | FVIRTKEY, 'F', IDM_FIND},
        {FVIRTKEY, VK_F3, IDM_FINDNEXT}, {FCONTROL | FVIRTKEY, 'H', IDM_REPLACE},
        {FCONTROL | FVIRTKEY, 'G', IDM_GOTO}, {FCONTROL | FVIRTKEY, VK_OEM_2, IDM_COMMENT},
        {FVIRTKEY, VK_F11, IDM_DEBUGGER}, {FVIRTKEY, VK_F10, IDM_SOURCE},
        {FVIRTKEY, VK_F5, IDM_START}, {FSHIFT | FVIRTKEY, VK_F5, IDM_STARTLEVEL},
        {FVIRTKEY, VK_F7, IDM_COMPILE}, {FVIRTKEY, VK_F8, IDM_INSTALL}, {FVIRTKEY, VK_F9, IDM_STANDALONE}, {FVIRTKEY, VK_F1, IDM_REFERENCE},
        {FCONTROL | FVIRTKEY, VK_SPACE, IDM_COMPLETE},
        {FCONTROL | FVIRTKEY, VK_OEM_PLUS, IDM_FONTUP}, {FCONTROL | FVIRTKEY, VK_OEM_MINUS, IDM_FONTDOWN},
    };
    return CreateAcceleratorTableA(a, sizeof a / sizeof a[0]);
}

static void layout()
{
    RECT rc;
    GetClientRect(g_main, &rc);
    SendMessageA(g_status, WM_SIZE, 0, 0);
    RECT sr;
    GetWindowRect(g_status, &sr);
    const int statusH = sr.bottom - sr.top;
    const int W = rc.right, H = rc.bottom - statusH;
    const int left = g_splitX, outH = g_splitY, gap = 4;

    MoveWindow(g_search, 4, 4, left - 8, 22, TRUE);
    const int docH = 150;
    MoveWindow(g_list, 4, 30, left - 8, H - 30 - docH - 8, TRUE);
    MoveWindow(g_docView, 4, H - docH - 4, left - 8, docH, TRUE);

    const int x = left + gap, edW = W - x - 4, edH = H - outH - gap;
    MoveWindow(g_tabs, x, 2, edW, edH - 2, TRUE);
    RECT tr = { 0, 0, edW, edH - 2 };
    SendMessageA(g_tabs, TCM_ADJUSTRECT, FALSE, (LPARAM)&tr);

    const int fw = std::min(280, edW / 3);
    MoveWindow(g_tabs, x, 2, edW - fw - 6, tr.top, TRUE);
    MoveWindow(g_funcs, W - fw - 4, 1, fw, 420, TRUE);
    for (size_t i = 0; i < g_docs.size(); ++i)
        SetWindowPos(g_docs[i].sci, HWND_TOP, x + tr.left, 2 + tr.top, tr.right - tr.left, tr.bottom - tr.top, 0);
    MoveWindow(g_output, x, H - outH, edW, outH - 2, TRUE);
}

static void apply_theme_all()
{
    for (auto &d : g_docs) style_editor(d.sci);
    HMENU m = GetMenu(g_main);
    CheckMenuItem(m, IDM_DARK, g_dark ? MF_CHECKED : MF_UNCHECKED);
}

static void choose_game_dir()
{
    BROWSEINFOA bi = {};
    bi.hwndOwner = g_main;
    bi.lpszTitle = "Select the Will Rock folder (the one with WillRock.exe)";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    LPITEMIDLIST id = SHBrowseForFolderA(&bi);
    if (!id) return;
    char path[MAX_PATH];
    if (SHGetPathFromIDListA(id, path)) {
        if (!exists(std::string(path) + "\\WillRock.exe") &&
            MessageBoxA(g_main, "WillRock.exe is not in that folder. Use it anyway?", APP_NAME, MB_YESNO | MB_ICONQUESTION) != IDYES)
            return;
        g_gameDir = path;
        settings_save();
        locate_tools();
        load_reference();
        fill_reference("");
        for (auto &d : g_docs) SS(d.sci, SCI_SETKEYWORDS, 1, (sptr_t)g_kwFunctions.c_str());
        status("Game folder: %s", g_gameDir.c_str());
    }
    CoTaskMemFree(id);
}

static LRESULT CALLBACK main_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == g_findMsg) {
        FINDREPLACEA *fr = (FINDREPLACEA *)l;
        if (fr->Flags & FR_DIALOGTERM) { g_findDlg = nullptr; return 0; }
        const bool mc = (fr->Flags & FR_MATCHCASE) != 0, ww = (fr->Flags & FR_WHOLEWORD) != 0;
        if (fr->Flags & FR_FINDNEXT) find_next(true, (fr->Flags & FR_DOWN) != 0, mc, ww);
        else if (fr->Flags & FR_REPLACE) {
            HWND s = cur_sci();
            if (s && SS(s, SCI_GETSELECTIONEMPTY) == 0) SS(s, SCI_REPLACESEL, 0, (sptr_t)g_replaceWith);
            find_next(true, true, mc, ww);
        } else if (fr->Flags & FR_REPLACEALL) replace_all(mc, ww);
        return 0;
    }
    switch (m) {
    case WM_CREATE: return 0;
    case WM_SIZE: layout(); return 0;
    case WM_GETMINMAXINFO: ((MINMAXINFO *)l)->ptMinTrackSize = { 700, 450 }; return 0;
    case WM_CLOSE:
        while (!g_docs.empty()) {
            if (g_docs[0].dirty) { select_doc(0); if (!close_doc(0)) return 0; }
            else { DestroyWindow(g_docs[0].sci); g_docs.erase(g_docs.begin()); }
        }
        settings_save();
        DestroyWindow(h);
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_DROPFILES: {
        HDROP d = (HDROP)w;
        char p[MAX_PATH];
        UINT n = DragQueryFileA(d, 0xFFFFFFFF, nullptr, 0);
        for (UINT i = 0; i < n; ++i) if (DragQueryFileA(d, i, p, sizeof p)) open_path(p);
        DragFinish(d);
        return 0;
    }
    case WM_NOTIFY: {
        NMHDR *nh = (NMHDR *)l;
        if (nh->hwndFrom == g_tabs && nh->code == TCN_SELCHANGE) { select_doc((int)SendMessageA(g_tabs, TCM_GETCURSEL, 0, 0)); return 0; }
        for (size_t i = 0; i < g_docs.size(); ++i) {
            if (nh->hwndFrom != g_docs[i].sci) continue;
            SCNotification *n = (SCNotification *)l;
            HWND s = g_docs[i].sci;
            switch (n->nmhdr.code) {
            case SCN_MODIFIED: g_funcStale = true; break;
            case SCN_SAVEPOINTLEFT: g_docs[i].dirty = true; update_title(); break;
            case SCN_SAVEPOINTREACHED: g_docs[i].dirty = false; update_title(); break;
            case SCN_CHARADDED:
                if (n->ch == '(') calltip(s);
                else if (n->ch == ')') SS(s, SCI_CALLTIPCANCEL);
                else if (n->ch == '\n' || n->ch == '}') auto_indent(s, n->ch);
                else if (isalnum(n->ch) || n->ch == '_') autocomplete(s);
                break;
            case SCN_UPDATEUI: {
                brace_match(s);
                funcs_follow();
                sptr_t pos = SS(s, SCI_GETCURRENTPOS);
                status("Ln %d, Col %d    %s", (int)SS(s, SCI_LINEFROMPOSITION, (uptr_t)pos) + 1,
                       (int)SS(s, SCI_GETCOLUMN, (uptr_t)pos) + 1, g_docs[i].path.empty() ? "(not saved)" : g_docs[i].path.c_str());
                break;
            }
            case SCN_DWELLSTART: {
                if (n->position < 0) break;
                sptr_t a = SS(s, SCI_WORDSTARTPOSITION, (uptr_t)n->position, 1);
                sptr_t b = SS(s, SCI_WORDENDPOSITION, (uptr_t)n->position, 1);
                if (b <= a) break;
                std::string w = word_before(s, b);
                auto it = g_refByName.find(w);
                if (it != g_refByName.end()) {
                    const RefItem &r = g_ref[it->second];
                    std::string tip = r.sig + (r.doc.empty() ? "" : "\n" + r.doc.substr(0, r.doc.find('\r')));
                    SS(s, SCI_CALLTIPSHOW, (uptr_t)a, (sptr_t)tip.c_str());
                }
                break;
            }
            case SCN_DWELLEND: SS(s, SCI_CALLTIPCANCEL); break;
            }
            return 0;
        }
        break;
    }
    case WM_COMMAND: {
        const int id = LOWORD(w), code = HIWORD(w);
        if ((HWND)l == g_search && code == EN_CHANGE) {
            char b[128]; GetWindowTextA(g_search, b, sizeof b); fill_reference(b); return 0;
        }
        if ((HWND)l == g_list && code == LBN_SELCHANGE) { show_reference((int)SendMessageA(g_list, LB_GETCURSEL, 0, 0)); return 0; }
        if ((HWND)l == g_list && code == LBN_DBLCLK) { insert_reference((int)SendMessageA(g_list, LB_GETCURSEL, 0, 0)); return 0; }
        if ((HWND)l == g_output && code == LBN_DBLCLK) {
            int row = (int)SendMessageA(g_output, LB_GETCURSEL, 0, 0);
            if (row >= 0 && row < (int)g_diags.size() && g_diags[(size_t)row].line > 0) jump_to(g_diags[(size_t)row].file, g_diags[(size_t)row].line);
            return 0;
        }
        if (id >= IDM_TEMPLATE0 && id < IDM_TEMPLATE0 + (int)(sizeof TEMPLATES / sizeof TEMPLATES[0])) {
            const Template &t = TEMPLATES[id - IDM_TEMPLATE0];
            new_doc("", t.file, t.text);
            g_docs.back().dirty = true;
            update_title();
            return 0;
        }
        if (l && (HWND)l == g_funcs) {
            if (code == CBN_DROPDOWN && g_funcStale) funcs_parse();
            if (code == CBN_SELENDOK) funcs_go();
            return 0;
        }
        if (id >= IDM_RECENT0 && id < IDM_RECENT0 + 10) { recent_open((size_t)(id - IDM_RECENT0)); return 0; }
        HWND s = cur_sci();
        switch (id) {
        case IDM_NEW: new_doc("", "untitled.sma", TEMPLATES[0].text); g_docs.back().dirty = true; update_title(); break;
        case IDM_OPEN: {
            char buf[4096] = "";
            OPENFILENAMEA of = {};
            of.lStructSize = sizeof of;
            of.hwndOwner = h;
            of.lpstrFilter = "Pawn sources (*.sma;*.inc;*.p)\0*.sma;*.inc;*.p;*.pwn\0Configs (*.ini;*.cfg)\0*.ini;*.cfg\0All files\0*.*\0";
            of.lpstrFile = buf;
            of.nMaxFile = sizeof buf;
            std::string initial = g_gameDir.empty() ? g_exeDir : g_gameDir + "\\wramx\\scripting";
            of.lpstrInitialDir = initial.c_str();
            of.Flags = OFN_FILEMUSTEXIST | OFN_EXPLORER;
            if (GetOpenFileNameA(&of)) open_path(buf);
            break;
        }
        case IDM_SAVE: save_doc(g_cur, false); break;
        case IDM_SAVEAS: save_doc(g_cur, true); break;
        case IDM_SAVEALL: for (size_t i = 0; i < g_docs.size(); ++i) if (g_docs[i].dirty) save_doc((int)i, false); break;
        case IDM_CLOSE: close_doc(g_cur); break;
        case IDM_EXIT: SendMessageA(h, WM_CLOSE, 0, 0); break;
        case IDM_UNDO: SS(s, SCI_UNDO); break;
        case IDM_REDO: SS(s, SCI_REDO); break;
        case IDM_CUT: SS(s, SCI_CUT); break;
        case IDM_COPY: SS(s, SCI_COPY); break;
        case IDM_PASTE: SS(s, SCI_PASTE); break;
        case IDM_SELALL: SS(s, SCI_SELECTALL); break;
        case IDM_FIND: case IDM_REPLACE: {
            if (g_findDlg) { SetFocus(g_findDlg); break; }
            if (s && SS(s, SCI_GETSELECTIONEMPTY) == 0) {
                sptr_t n = SS(s, SCI_GETSELTEXT, 0, 0);
                if (n < (sptr_t)sizeof g_findWhat) SS(s, SCI_GETSELTEXT, 0, (sptr_t)g_findWhat);
            }
            memset(&g_fr, 0, sizeof g_fr);
            g_fr.lStructSize = sizeof g_fr;
            g_fr.hwndOwner = h;
            g_fr.lpstrFindWhat = g_findWhat;
            g_fr.wFindWhatLen = sizeof g_findWhat;
            g_fr.lpstrReplaceWith = g_replaceWith;
            g_fr.wReplaceWithLen = sizeof g_replaceWith;
            g_fr.Flags = FR_DOWN;
            g_findDlg = id == IDM_FIND ? FindTextA(&g_fr) : ReplaceTextA(&g_fr);
            break;
        }
        case IDM_FINDNEXT: find_next(false, true, false, false); break;
        case IDM_GOTO: go_to_line(); break;
        case IDM_COMMENT: if (s) toggle_comment(s); break;
        case IDM_COMPLETE: if (s) autocomplete(s, 1); break;
        case IDM_COMPILE: compile(false); break;
        case IDM_INSTALL: compile(true); break;
        case IDM_PLUGINSINI: case IDM_CFG:
            if (g_gameDir.empty()) choose_game_dir();
            if (!g_gameDir.empty()) {
                std::string p = g_gameDir + (id == IDM_PLUGINSINI ? "\\wramx\\configs\\plugins.ini" : "\\wramx\\configs\\wramx.cfg");
                if (!exists(p)) write_file(p, "");
                open_path(p);
            }
            break;
        case IDM_GAMEDIR: choose_game_dir(); break;
        case IDM_DEBUGGER: dbg::open(); break;
        case IDM_SOURCE: srcv::open(); break;
        case IDM_STANDALONE: sa::open(); break;
        case IDM_START: start_game(""); break;
        case IDM_STARTLEVEL: pick_level(); break;
        case IDM_RESTORE: restore_backup(); break;
        case IDM_OPENGAMEDIR:
            if (!g_gameDir.empty()) ShellExecuteA(h, "open", g_gameDir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            break;
        case IDM_DARK: g_dark = !g_dark; apply_theme_all(); break;
        case IDM_FONTUP: if (g_fontSize < 32) { ++g_fontSize; apply_theme_all(); } break;
        case IDM_FONTDOWN: if (g_fontSize > 6) { --g_fontSize; apply_theme_all(); } break;
        case IDM_REFERENCE: {

            if (s) {
                sptr_t pos = SS(s, SCI_GETCURRENTPOS);
                sptr_t b = SS(s, SCI_WORDENDPOSITION, (uptr_t)pos, 1);
                std::string word = word_before(s, b);
                SetWindowTextA(g_search, word.c_str());
                if (SendMessageA(g_list, LB_GETCOUNT, 0, 0) > 0) { SendMessageA(g_list, LB_SETCURSEL, 0, 0); show_reference(0); }
            }
            SetFocus(g_search);
            break;
        }
        case IDM_DOCS: {
            std::string doc = g_exeDir + "\\SCRIPTING.md";
            if (!exists(doc)) doc = dir_of(g_exeDir) + "\\SCRIPTING.md";
            if (!exists(doc) && !g_gameDir.empty()) doc = g_gameDir + "\\wramx\\SCRIPTING.md";
            ShellExecuteA(h, "open", doc.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            break;
        }
        case IDM_ABOUT:
            MessageBoxA(h, APP_NAME " " APP_VERSION "\n\nThe editor for WRAMX plugins -- Pawn scripting for Will Rock.\n\n"
                           "Pawn compiler and abstract machine (c) CompuPhase, Apache 2.0.\n"
                           "Scintilla and Lexilla (c) Neil Hodgson.", APP_NAME, MB_ICONINFORMATION);
            break;
        }
        return 0;
    }
    }
    return DefWindowProcA(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE, LPSTR, int show)
{
    g_inst = inst;
    INITCOMMONCONTROLSEX icc = { sizeof icc, ICC_TAB_CLASSES | ICC_BAR_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);
    CoInitialize(nullptr);
    Scintilla_RegisterClasses(inst);
    g_findMsg = RegisterWindowMessageA(FINDMSGSTRINGA);

    char exe[MAX_PATH];
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    g_exeDir = dir_of(exe);
    g_iniPath = g_exeDir + "\\WRStudio.ini";
    settings_load();
    recent_load();
    locate_tools();
    if (__argc > 1 && !strcmp(__argv[1], "--standalone")) return sa::command(std::vector<std::string>(__argv + 2, __argv + __argc));
    load_reference();

    WNDCLASSEXA wc = { sizeof wc };
    wc.lpfnWndProc = main_proc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "WRStudioMain";
    wc.hIcon = LoadIconA(inst, "APPICON");
    wc.hIconSm = wc.hIcon;
    RegisterClassExA(&wc);

    g_main = CreateWindowExA(WS_EX_ACCEPTFILES, "WRStudioMain", APP_NAME, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                             CW_USEDEFAULT, CW_USEDEFAULT, 1200, 800, nullptr, build_menu(), inst, nullptr);
    NONCLIENTMETRICSA ncm = { sizeof ncm };
    SystemParametersInfoA(SPI_GETNONCLIENTMETRICS, sizeof ncm, &ncm, 0);
    g_uiFont = CreateFontIndirectA(&ncm.lfMessageFont);
    g_monoFont = CreateFontA(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, FIXED_PITCH, "Consolas");

    g_search = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 10, 10, g_main, (HMENU)IDC_SEARCH, inst, nullptr);
    SendMessageA(g_search, EM_SETCUEBANNER, 0, (LPARAM)L"Search functions...");
    g_list = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, 0, 0, 10, 10, g_main, (HMENU)IDC_LIST, inst, nullptr);
    g_docView = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL, 0, 0, 10, 10, g_main, (HMENU)IDC_DOC, inst, nullptr);
    g_tabs = CreateWindowExA(0, WC_TABCONTROLA, "", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | TCS_FOCUSNEVER, 0, 0, 10, 10, g_main, (HMENU)IDC_TABS, inst, nullptr);
    g_output = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, 0, 0, 10, 10, g_main, (HMENU)IDC_OUTPUT, inst, nullptr);
    g_funcs = CreateWindowExA(0, "COMBOBOX", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST, 0, 0, 10, 420, g_main, (HMENU)IDC_FUNCS, inst, nullptr);
    g_status = CreateWindowExA(0, STATUSCLASSNAMEA, "", WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP, 0, 0, 0, 0, g_main, (HMENU)IDC_STATUS, inst, nullptr);
    for (HWND c : { g_search, g_list, g_docView, g_tabs, g_funcs, g_status }) SendMessageA(c, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
    SendMessageA(g_output, WM_SETFONT, (WPARAM)g_monoFont, TRUE);
    SendMessageA(g_output, LB_SETHORIZONTALEXTENT, 2000, 0);
    SendMessageA(g_docView, WM_SETFONT, (WPARAM)g_monoFont, TRUE);

    fill_reference("");

    int argc = 0;
    LPWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    for (int i = 1; i < argc; ++i) {
        char p[MAX_PATH];
        WideCharToMultiByte(CP_ACP, 0, argv[i], -1, p, sizeof p, nullptr, nullptr);
        if (p[0] == '-' && p[1] == '-') continue;
        open_path(p);
    }
    bool openDebugger = false, openSource = false;
    for (int i = 1; i < argc; ++i) if (!lstrcmpiW(argv[i], L"--debugger")) openDebugger = true; else if (!lstrcmpiW(argv[i], L"--source")) openSource = true;
    LocalFree(argv);
    if (g_docs.empty()) new_doc("", "untitled.sma", TEMPLATES[0].text);

    out_line(g_compiler.empty() ? "wrxcc.exe not found: set the game folder in Tools > Game folder"
                                : "compiler: " + g_compiler);
    out_line(g_gameDir.empty() ? "game folder: not set (Tools > Game folder)" : "game folder: " + g_gameDir);
    g_diags.assign(2, Diag{"", 0, ""});
    char b[64];
    snprintf(b, sizeof b, "%d functions and constants loaded", (int)g_ref.size());
    out_line(b);
    g_diags.push_back({"", 0, ""});

    ShowWindow(g_main, show);
    layout();
    UpdateWindow(g_main);
    if (openDebugger) dbg::open();
    if (openSource) srcv::open();

    HACCEL acc = build_accels();
    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        if (g_findDlg && IsDialogMessageA(g_findDlg, &msg)) continue;
        if (srcv::key(&msg)) continue;
        if (sa::g_win && IsWindowVisible(sa::g_win) && IsDialogMessageA(sa::g_win, &msg)) continue;
        if (g_pick && IsWindowVisible(g_pick) && IsDialogMessageA(g_pick, &msg)) continue;
        if (TranslateAcceleratorA(g_main, acc, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    Scintilla_ReleaseResources();
    return 0;
}
