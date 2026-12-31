#include "wrml_internal.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <ctype.h>

#define CON_LINES    256
#define CON_LINE_LEN 160
#define CON_HISTORY  32
#define MAX_CMDS     256
#define MAX_CVARS    512
#define MAX_BINDS    128

static char  g_lines[CON_LINES][CON_LINE_LEN];
static int   g_lineHead, g_lineCount, g_scroll;
static char  g_input[256];
static int   g_inputLen;
static char  g_hist[CON_HISTORY][256];
static int   g_histCount, g_histPos = -1;
static int   g_open;
static UINT  g_toggleVk = VK_OEM_3;
static WNDPROC g_oldProc;
static HWND  g_hwnd;
static char  g_bindFile[MAX_PATH];
static int   g_loadingBinds;

typedef struct { char name[48]; WRML_CmdFn fn; void *user; char help[96]; } Cmd;
static Cmd g_cmds[MAX_CMDS];
static int g_ncmds;

typedef struct { char name[48]; char value[128]; char def[128]; char help[96]; int flags; float f; } Cvar;
static Cvar g_cvars[MAX_CVARS];
static int  g_ncvars;

typedef struct { int key; char cmd[128]; } Bind;
static Bind g_binds[MAX_BINDS];
static int  g_nbinds;

static void add_line(const char *s)
{
    char *d = g_lines[(g_lineHead + g_lineCount) % CON_LINES];
    snprintf(d, CON_LINE_LEN, "%s", s);
    if (g_lineCount < CON_LINES) ++g_lineCount;
    else g_lineHead = (g_lineHead + 1) % CON_LINES;
}

void wrml_con_print(const char *fmt, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    wrml_log("con", "%s", buf);
    for (char *p = buf, *nl; p && *p; p = nl ? nl + 1 : NULL) {
        nl = strchr(p, '\n');
        if (nl) *nl = 0;
        add_line(p);
    }
}

int wrml_con_line_count(void) { return g_lineCount; }
const char *wrml_con_line(int i)
{
    if (i < 0 || i >= g_lineCount) return "";
    return g_lines[(g_lineHead + i) % CON_LINES];
}

static Cvar *cvar_by_name(const char *n)
{
    for (int i = 0; i < g_ncvars; ++i) if (!_stricmp(g_cvars[i].name, n)) return &g_cvars[i];
    return NULL;
}

int wrml_cvar_register(const char *name, const char *def, int flags, const char *help)
{
    if (!name || !*name) return 0;
    Cvar *c = cvar_by_name(name);
    if (c) {
        c->flags |= flags;
        if (help && *help) snprintf(c->help, sizeof c->help, "%s", help);
        return (int)(c - g_cvars) + 1;
    }
    if (g_ncvars >= MAX_CVARS) return 0;
    c = &g_cvars[g_ncvars++];
    snprintf(c->name, sizeof c->name, "%s", name);
    snprintf(c->def, sizeof c->def, "%s", def ? def : "");
    snprintf(c->value, sizeof c->value, "%s", c->def);
    snprintf(c->help, sizeof c->help, "%s", help ? help : "");
    c->flags = flags;
    c->f = (float)atof(c->value);
    return g_ncvars;
}

int wrml_cvar_find(const char *name)
{
    Cvar *c = cvar_by_name(name);
    return c ? (int)(c - g_cvars) + 1 : 0;
}

const char *wrml_cvar_string(int h) { return (h >= 1 && h <= g_ncvars) ? g_cvars[h - 1].value : ""; }
float wrml_cvar_float(int h)        { return (h >= 1 && h <= g_ncvars) ? g_cvars[h - 1].f : 0.0f; }

void wrml_cvar_set(int h, const char *v)
{
    if (h < 1 || h > g_ncvars || !v) return;
    Cvar *c = &g_cvars[h - 1];
    snprintf(c->value, sizeof c->value, "%s", v);
    c->f = (float)atof(c->value);
}

int wrml_cvar_count(void) { return g_ncvars; }
const char *wrml_cvar_name(int h) { return (h >= 1 && h <= g_ncvars) ? g_cvars[h - 1].name : ""; }

int wrml_cvar_write(const char *path, int mask, const char *header)
{
    FILE *f = fopen(path, "w");
    if (!f) return 0;
    if (header) fprintf(f, "%s", header);
    for (int i = 0; i < g_ncvars; ++i) {
        if (mask && !(g_cvars[i].flags & mask)) continue;
        if (g_cvars[i].help[0]) fprintf(f, "\n// %s (default \"%s\")\n", g_cvars[i].help, g_cvars[i].def);
        fprintf(f, "%s \"%s\"\n", g_cvars[i].name, g_cvars[i].value);
    }
    fclose(f);
    return 1;
}

int wrml_cmd_register(const char *name, WRML_CmdFn fn, void *user, const char *help)
{
    if (!name || !*name || !fn) return 0;
    for (int i = 0; i < g_ncmds; ++i)
        if (!_stricmp(g_cmds[i].name, name)) {
            g_cmds[i].fn = fn; g_cmds[i].user = user;
            snprintf(g_cmds[i].help, sizeof g_cmds[i].help, "%s", help ? help : "");
            return 1;
        }
    if (g_ncmds >= MAX_CMDS) return 0;
    Cmd *c = &g_cmds[g_ncmds++];
    snprintf(c->name, sizeof c->name, "%s", name);
    c->fn = fn; c->user = user;
    snprintf(c->help, sizeof c->help, "%s", help ? help : "");
    return 1;
}

int wrml_cmd_unregister(const char *name)
{
    for (int i = 0; i < g_ncmds; ++i)
        if (!_stricmp(g_cmds[i].name, name)) {
            g_cmds[i] = g_cmds[--g_ncmds];
            return 1;
        }
    return 0;
}

static int tokenize(char *s, char **argv, int max)
{
    int n = 0;
    while (*s && n < max) {
        while (*s && isspace((unsigned char)*s)) ++s;
        if (!*s) break;
        if (*s == '"') {
            argv[n++] = ++s;
            while (*s && *s != '"') ++s;
        } else {
            argv[n++] = s;
            while (*s && !isspace((unsigned char)*s)) ++s;
        }
        if (*s) *s++ = 0;
    }
    return n;
}

static int exec_one(const char *line)
{
    char buf[512], raw[512];
    snprintf(buf, sizeof buf, "%s", line);
    snprintf(raw, sizeof raw, "%s", line);
    char *argv[32];
    int argc = tokenize(buf, argv, 32);
    if (!argc) return 1;

    const char *args = raw;
    while (*args && isspace((unsigned char)*args)) ++args;
    if (*args == '"') { ++args; while (*args && *args != '"') ++args; if (*args) ++args; }
    else while (*args && !isspace((unsigned char)*args)) ++args;
    while (*args && isspace((unsigned char)*args)) ++args;

    for (int i = 0; i < g_ncmds; ++i)
        if (!_stricmp(g_cmds[i].name, argv[0])) {
            g_cmds[i].fn(argc, (const char **)argv, args, g_cmds[i].user);
            return 1;
        }
    Cvar *c = cvar_by_name(argv[0]);
    if (c) {
        if (argc >= 2) wrml_cvar_set((int)(c - g_cvars) + 1, argv[1]);
        else wrml_con_print("\"%s\" is \"%s\" (default \"%s\")%s%s", c->name, c->value, c->def,
                            c->help[0] ? " - " : "", c->help);
        return 1;
    }
    wrml_con_print("Unknown command \"%s\"", argv[0]);
    return 0;
}

int wrml_exec(const char *line)
{
    if (!line) return 0;
    char buf[1024];
    snprintf(buf, sizeof buf, "%s", line);
    int ok = 1, q = 0;
    char *start = buf;
    for (char *p = buf; ; ++p) {
        if (*p == '"') q = !q;
        if ((*p == ';' && !q) || *p == 0 || *p == '\n' || *p == '\r') {
            const char end = *p;
            *p = 0;
            char *s = start;
            while (*s && isspace((unsigned char)*s)) ++s;
            if (*s && !(s[0] == '/' && s[1] == '/')) ok &= exec_one(s);
            if (!end) break;
            start = p + 1;
        }
    }
    return ok;
}

int wrml_exec_file(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    char line[512];
    while (fgets(line, sizeof line, f)) wrml_exec(line);
    fclose(f);
    return 1;
}

extern int wrml_parse_key(const char *s);
extern const char *wrml_key_name(int k);

static void binds_save(void)
{
    if (!g_bindFile[0]) return;
    FILE *f = fopen(g_bindFile, "w");
    if (!f) return;
    fprintf(f, "// key binds, written by the WRML console (bind / unbind)\n");
    for (int i = 0; i < g_nbinds; ++i)
        fprintf(f, "bind %s \"%s\"\n", wrml_key_name(g_binds[i].key), g_binds[i].cmd);
    fclose(f);
}

int wrml_bind(int key, const char *cmd, int save)
{
    if (key < 0) return 0;
    for (int i = 0; i < g_nbinds; ++i)
        if (g_binds[i].key == key) {
            if (!cmd || !*cmd) g_binds[i] = g_binds[--g_nbinds];
            else snprintf(g_binds[i].cmd, sizeof g_binds[i].cmd, "%s", cmd);
            if (save) binds_save();
            return 1;
        }
    if (!cmd || !*cmd || g_nbinds >= MAX_BINDS) return 0;
    g_binds[g_nbinds].key = key;
    snprintf(g_binds[g_nbinds].cmd, sizeof g_binds[g_nbinds].cmd, "%s", cmd);
    ++g_nbinds;
    if (save) binds_save();
    return 1;
}

const char *wrml_bind_get(int key)
{
    for (int i = 0; i < g_nbinds; ++i) if (g_binds[i].key == key) return g_binds[i].cmd;
    return NULL;
}

void wrml_binds_frame(int (*pressed)(int))
{
    if (g_open) return;
    for (int i = 0; i < g_nbinds; ++i)
        if (pressed(g_binds[i].key)) wrml_exec(g_binds[i].cmd);
}

static int cmp_cmd(const void *a, const void *b) { return _stricmp(((const Cmd *)a)->name, ((const Cmd *)b)->name); }

static void c_help(int argc, const char **argv, const char *args, void *u)
{
    qsort(g_cmds, (size_t)g_ncmds, sizeof g_cmds[0], cmp_cmd);
    for (int i = 0; i < g_ncmds; ++i)
        if (argc < 2 || strstr(g_cmds[i].name, argv[1]))
            wrml_con_print("  %-22s %s", g_cmds[i].name, g_cmds[i].help);
    wrml_con_print("%d commands. \"cvarlist\" lists variables.", g_ncmds);
}

static void c_cvarlist(int argc, const char **argv, const char *args, void *u)
{
    for (int i = 0; i < g_ncvars; ++i)
        if (argc < 2 || strstr(g_cvars[i].name, argv[1]))
            wrml_con_print("  %-26s \"%s\"", g_cvars[i].name, g_cvars[i].value);
    wrml_con_print("%d cvars", g_ncvars);
}

static void c_echo(int argc, const char **argv, const char *args, void *u) { wrml_con_print("%s", args); }
static void c_clear(int argc, const char **argv, const char *args, void *u) { g_lineCount = 0; g_scroll = 0; }

static void c_exec(int argc, const char **argv, const char *args, void *u)
{
    if (argc < 2) { wrml_con_print("usage: exec <file relative to the game folder>"); return; }
    char p[MAX_PATH];
    snprintf(p, sizeof p, "%s\\%s", wrml_game_dir(), argv[1]);
    if (!wrml_exec_file(p)) wrml_con_print("couldn't exec %s", argv[1]);
}

static void c_bind(int argc, const char **argv, const char *args, void *u)
{
    if (argc < 2) { wrml_con_print("usage: bind <key> [\"command\"]"); return; }
    int k = wrml_parse_key(argv[1]);
    if (k < 0) { wrml_con_print("unknown key \"%s\"", argv[1]); return; }
    if (argc < 3) {
        const char *c = wrml_bind_get(k);
        wrml_con_print("%s = \"%s\"", wrml_key_name(k), c ? c : "");
        return;
    }
    const char *cmd = args;
    while (*cmd && !isspace((unsigned char)*cmd)) ++cmd;
    while (*cmd && isspace((unsigned char)*cmd)) ++cmd;
    char tmp[128];
    snprintf(tmp, sizeof tmp, "%s", cmd);
    size_t n = strlen(tmp);
    if (n >= 2 && tmp[0] == '"' && tmp[n - 1] == '"') { tmp[n - 1] = 0; memmove(tmp, tmp + 1, n - 1); }
    wrml_bind(k, tmp, !g_loadingBinds);
}

static void c_bind_default(int argc, const char **argv, const char *args, void *u)
{
    if (argc < 3) return;
    int k = wrml_parse_key(argv[1]);
    if (k < 0 || wrml_bind_get(k)) return;
    wrml_bind(k, argv[2], !g_loadingBinds);
    wrml_con_print("bound %s to \"%s\"", wrml_key_name(k), argv[2]);
}

static void c_unbind(int argc, const char **argv, const char *args, void *u)
{
    if (argc < 2) return;
    wrml_bind(wrml_parse_key(argv[1]), NULL, 1);
}

static void c_bindlist(int argc, const char **argv, const char *args, void *u)
{
    for (int i = 0; i < g_nbinds; ++i)
        wrml_con_print("  %-10s \"%s\"", wrml_key_name(g_binds[i].key), g_binds[i].cmd);
}

static void c_reset(int argc, const char **argv, const char *args, void *u)
{
    if (argc < 2) return;
    Cvar *c = cvar_by_name(argv[1]);
    if (c) wrml_cvar_set((int)(c - g_cvars) + 1, c->def);
}

void wrml_con_toggle(int open)
{
    g_open = open;
    g_histPos = -1;
    wrml_input_block_console(open);
}

int wrml_con_is_open(void) { return g_open; }
const char *wrml_con_input(void) { return g_input; }
int wrml_con_scroll(void) { return g_scroll; }
void wrml_con_scroll_by(int lines)
{
    g_scroll += lines;
    if (g_scroll > g_lineCount - 1) g_scroll = g_lineCount - 1;
    if (g_scroll < 0) g_scroll = 0;
}

static void submit(void)
{
    if (!g_inputLen) return;
    wrml_con_print("] %s", g_input);
    if (!g_histCount || strcmp(g_hist[(g_histCount - 1) % CON_HISTORY], g_input))
        snprintf(g_hist[g_histCount++ % CON_HISTORY], 256, "%s", g_input);
    wrml_exec(g_input);
    g_input[0] = 0; g_inputLen = 0; g_histPos = -1; g_scroll = 0;
}

static void history(int dir)
{
    if (!g_histCount) return;
    const int n = g_histCount < CON_HISTORY ? g_histCount : CON_HISTORY;
    if (g_histPos < 0) g_histPos = n;
    g_histPos += dir;
    if (g_histPos < 0) g_histPos = 0;
    if (g_histPos >= n) { g_histPos = -1; g_input[0] = 0; g_inputLen = 0; return; }
    snprintf(g_input, sizeof g_input, "%s", g_hist[(g_histCount - n + g_histPos) % CON_HISTORY]);
    g_inputLen = (int)strlen(g_input);
}

static void complete(void)
{
    const char *hit = NULL; int hits = 0;
    for (int i = 0; i < g_ncmds; ++i)
        if (!_strnicmp(g_cmds[i].name, g_input, (size_t)g_inputLen)) { hit = g_cmds[i].name; ++hits; }
    for (int i = 0; i < g_ncvars; ++i)
        if (!_strnicmp(g_cvars[i].name, g_input, (size_t)g_inputLen)) { hit = g_cvars[i].name; ++hits; }
    if (hits == 1) { snprintf(g_input, sizeof g_input, "%s ", hit); g_inputLen = (int)strlen(g_input); }
    else if (hits > 1) {
        for (int i = 0; i < g_ncmds; ++i)
            if (!_strnicmp(g_cmds[i].name, g_input, (size_t)g_inputLen)) wrml_con_print("  %s", g_cmds[i].name);
        for (int i = 0; i < g_ncvars; ++i)
            if (!_strnicmp(g_cvars[i].name, g_input, (size_t)g_inputLen)) wrml_con_print("  %s", g_cvars[i].name);
    }
}

LRESULT wrml_con_key(UINT msg, WPARAM w)
{
    if (msg == WM_KEYDOWN && w == g_toggleVk) { wrml_con_toggle(!g_open); return 1; }
    if (!g_open) return 0;
    if (msg == WM_KEYDOWN) {
        switch (w) {
        case VK_RETURN: submit(); break;
        case VK_ESCAPE: wrml_con_toggle(0); break;
        case VK_BACK:   if (g_inputLen) g_input[--g_inputLen] = 0; break;
        case VK_UP:     history(-1); break;
        case VK_DOWN:   history(+1); break;
        case VK_PRIOR:  wrml_con_scroll_by(+8); break;
        case VK_NEXT:   wrml_con_scroll_by(-8); break;
        case VK_HOME:   if (GetKeyState(VK_CONTROL) & 0x8000) wrml_con_scroll_by(1 << 20); break;
        case VK_END:    if (GetKeyState(VK_CONTROL) & 0x8000) g_scroll = 0; break;
        case VK_TAB:    complete(); break;
        default: break;
        }
        return 1;
    }
    if (msg == WM_CHAR) {
        if (w >= 32 && w < 127 && w != '`' && w != '~' && g_inputLen < (int)sizeof g_input - 1) {
            g_input[g_inputLen++] = (char)w;
            g_input[g_inputLen] = 0;
        }
        return 1;
    }
    if (msg == WM_KEYUP || msg == WM_SYSKEYDOWN || msg == WM_SYSKEYUP) return 1;
    return 0;
}

static LRESULT CALLBACK con_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_MOUSEWHEEL && g_open) {
        wrml_con_scroll_by(GET_WHEEL_DELTA_WPARAM(w) > 0 ? 3 : -3);
        return 0;
    }
    if ((m == WM_KEYDOWN || m == WM_CHAR || m == WM_KEYUP || m == WM_SYSKEYDOWN || m == WM_SYSKEYUP) &&
        wrml_con_key(m, w))
        return 0;
    return CallWindowProcA(g_oldProc, h, m, w, l);
}

void wrml_con_attach(void)
{
    HWND h = *(HWND *)(uintptr_t)G_HWND;
    if (!h || h == g_hwnd) return;
    g_hwnd = h;
    g_oldProc = (WNDPROC)(LONG_PTR)SetWindowLongA(h, GWL_WNDPROC, (LONG)(LONG_PTR)con_proc);
    wrml_log("wrml", "console attached to the game window");
}

static UINT vk_from_name(const char *s)
{
    if (!_stricmp(s, "GRAVE") || !_stricmp(s, "TILDE")) return VK_OEM_3;
    if ((s[0] == 'F' || s[0] == 'f') && isdigit((unsigned char)s[1])) return (UINT)(VK_F1 + atoi(s + 1) - 1);
    if (!_stricmp(s, "INSERT")) return VK_INSERT;
    if (!_stricmp(s, "HOME")) return VK_HOME;
    if (!_stricmp(s, "END")) return VK_END;
    if (!_stricmp(s, "PAUSE")) return VK_PAUSE;
    if (!_stricmp(s, "SCROLL")) return VK_SCROLL;
    return VK_OEM_3;
}

void wrml_console_init(const char *cfg, const char *modsDir)
{
    char key[32];
    GetPrivateProfileStringA("wrml", "console_key", "GRAVE", key, sizeof key, cfg);
    { extern void wrml_render_cvars(void); wrml_render_cvars(); }
    g_toggleVk = vk_from_name(key);
    snprintf(g_bindFile, sizeof g_bindFile, "%s\\wrml_binds.cfg", modsDir);

    wrml_cmd_register("help",     c_help,     NULL, "list commands (help <filter>)");
    wrml_cmd_register("cmdlist",  c_help,     NULL, "list commands");
    wrml_cmd_register("cvarlist", c_cvarlist, NULL, "list variables (cvarlist <filter>)");
    wrml_cmd_register("echo",     c_echo,     NULL, "print text");
    wrml_cmd_register("clear",    c_clear,    NULL, "clear the console");
    wrml_cmd_register("exec",     c_exec,     NULL, "run a config file");
    wrml_cmd_register("bind",     c_bind,     NULL, "bind <key> \"command\"");
    wrml_cmd_register("unbind",   c_unbind,   NULL, "unbind <key>");
    wrml_cmd_register("bind_default", c_bind_default, NULL, "bind_default <key> \"command\" - bind if the key is free");
    wrml_cmd_register("bindlist", c_bindlist, NULL, "list key binds");
    wrml_cmd_register("reset",    c_reset,    NULL, "reset <cvar> to its default");
    wrml_con_print("WRML console. \"help\" lists commands. Toggle with %s.", key);
}

void wrml_console_load_binds(void)
{
    g_loadingBinds = 1;
    wrml_exec_file(g_bindFile);
    g_loadingBinds = 0;
}
