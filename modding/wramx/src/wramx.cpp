#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <algorithm>
#include "wramx.h"
#include "wr_addr.h"
#include "pack.h"

extern "C" {
#include "amxaux.h"
#include "amxdbg.h"
int AMXAPI amx_CoreInit(AMX *amx);
int AMXAPI amx_CoreCleanup(AMX *amx);
int AMXAPI amx_FloatInit(AMX *amx);
int AMXAPI amx_FloatCleanup(AMX *amx);
}

const WRML_API *g_api;
std::vector<Plugin *> g_plugins;
std::string g_root;
std::string g_packNames;
static bool g_full;
static Plugin *g_current;
int g_timeToken;
bool  g_damageActive;
float g_damageValue;
int   g_drawActive;

static const char *FORWARD_NAMES[FWD_COUNT] = {
    "plugin_init", "plugin_cfg", "plugin_end",
    "wr_frame", "wr_postframe", "wr_level_start", "wr_player_reset",
    "wr_player_jump", "wr_player_land",
    "wr_weapon_fire", "wr_player_damage", "wr_npc_damage", "wr_npc_death",
    "wr_pickup_health", "wr_pickup_armor", "wr_sound", "wr_hud_draw", "wr_powerup_key",
    "wr_save", "wr_load", "wr_weapon_shoot", "wr_music", "wr_hud_update", "wr_bullet",
    "wr_ent_spawn", "wr_ent_removed", "wr_ent_use", "wr_level_end",
    "wr_pickup_weapon", "wr_pickup_ammo", "wr_pickup_key", "wr_pickup_money", "wr_pickup_treasure", "wr_pickup_powerup",
    "wr_weapon_switch", "wr_weapon_reload", "wr_weapon_empty", "wr_script_event", "wr_script_command",
    "wr_area_enter", "wr_area_leave", "wr_wave_start", "wr_wave_end", "wr_cutscene_start", "wr_cutscene_end", "wr_altar_use",
    "wr_npc_spotted", "wr_client_join", "wr_client_leave", "wr_client_spawn", "wr_client_kill", "wr_client_score",
    "wr_player_death", "wr_player_water", "wr_player_crouch", "wr_secret_found",
};

static const long USERTAG = 0x57524D58;

const std::string &file_root() { return g_current && !g_current->root.empty() ? g_current->root : g_root; }

Plugin *plugin_of(AMX *amx)
{
    void *p = nullptr;
    amx_GetUserData(amx, USERTAG, &p);
    return (Plugin *)p;
}

cell *amx_ref(AMX *amx, cell addr) { return amx_Address(amx, addr); }

std::string amx_string(AMX *amx, cell addr)
{
    cell *c = amx_Address(amx, addr);
    if (!c) return {};
    int len = 0;
    amx_StrLen(c, &len);
    std::string s((size_t)len, '\0');
    if (len) amx_GetString(&s[0], c, 0, (size_t)len + 1);
    return s;
}

void amx_set_string(AMX *amx, cell addr, const std::string &s, int maxchars)
{
    cell *c = amx_Address(amx, addr);
    if (!c || maxchars < 0) return;
    amx_SetString(c, s.c_str(), 0, 0, (size_t)maxchars + 1);
}

int amx_error(AMX *amx, const char *fmt, ...)
{
    char b[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    Plugin *p = plugin_of(amx);
    g_api->ConPrint("[WRAMX] %s: %s", p ? p->file.c_str() : "?", b);
    amx_RaiseError(amx, AMX_ERR_NATIVE);
    return 0;
}

static std::string where(Plugin *p, ucell addr)
{
    AMX_DBG *d = (AMX_DBG *)p->dbg;
    if (!d) return "";
    const char *file = nullptr, *func = nullptr;
    long line = 0;
    if (dbg_LookupFile(d, addr, &file) != AMX_ERR_NONE) file = nullptr;
    if (dbg_LookupLine(d, addr, &line) != AMX_ERR_NONE) line = -1;
    if (dbg_LookupFunction(d, addr, &func) != AMX_ERR_NONE) func = nullptr;
    char b[400];
    const char *base = file ? file : "?";
    for (const char *c = base; *c; ++c) if (*c == '\\' || *c == '/') base = c + 1;
    snprintf(b, sizeof b, "%s(%ld)%s%s", base, line + 1, func ? ", function " : "", func ? func : "");
    return b;
}

static void log_amx_error(Plugin *p, int err, const char *what)
{

    AMX *amx = &p->amx;
    std::string at = where(p, (ucell)(amx->cip - (cell)sizeof(cell)));
    if (at.empty())
        g_api->ConPrint("[WRAMX] run time error %d (%s) in %s, %s", err, aux_StrError(err), p->file.c_str(), what);
    else
        g_api->ConPrint("[WRAMX] run time error %d (%s) at %s  [%s, called from %s]", err, aux_StrError(err),
                        at.c_str(), p->file.c_str(), what);
    if (!p->debug) return;
    if (!p->dbg) {
        g_api->ConPrint("[WRAMX]   no line info in %s: recompile without -d0/-d1", p->file.c_str());
        return;
    }

    AMX_HEADER *hdr = (AMX_HEADER *)amx->base;
    unsigned char *data = amx->data ? amx->data : amx->base + hdr->dat;
    cell frm = amx->frm;
    for (int depth = 0; depth < 16 && frm > 0 && frm < amx->stp; ++depth) {
        cell *f = (cell *)(data + frm);
        cell ret = f[1];
        if (ret <= 0) break;
        g_api->ConPrint("[WRAMX]   called from %s", where(p, (ucell)(ret - (cell)sizeof(cell))).c_str());
        if (f[0] <= frm) break;
        frm = f[0];
    }
}

int call_public(Plugin *p, int index, const std::vector<Arg> &args, cell *ret)
{
    if (!p->running || index < 0) return AMX_ERR_INDEX;
    cell *firstHeap = nullptr;

    for (auto it = args.rbegin(); it != args.rend(); ++it) {
        if (it->isString) {
            cell *phys = nullptr;
            if (amx_PushString(&p->amx, &phys, it->s.c_str(), 0, 0) == AMX_ERR_NONE && !firstHeap)
                firstHeap = phys;
        } else {
            amx_Push(&p->amx, it->v);
        }
    }
    cell r = 0;
    Plugin *caller = g_current;
    g_current = p;
    int err = amx_Exec(&p->amx, &r, index);
    g_current = caller;
    if (firstHeap) amx_Release(&p->amx, firstHeap);
    if (err != AMX_ERR_NONE) {
        char name[64] = "?";
        amx_GetPublic(&p->amx, index, name, nullptr);
        log_amx_error(p, err, name);
    }
    if (ret) *ret = r;
    return err;
}

int call_public_by_name(Plugin *p, const char *name, const std::vector<Arg> &args, cell *ret)
{
    int idx;
    if (amx_FindPublic(&p->amx, name, &idx) != AMX_ERR_NONE) return AMX_ERR_INDEX;
    return call_public(p, idx, args, ret);
}

static bool g_mpFrame;
bool plugin_awake(Plugin *p)
{
    void *mp = *(void **)(uintptr_t)G_SYS_MP;
    int mode = mp ? *(int *)((char *)mp + 0x28) : 0;
    return mode < 2 || (p->mp && (mode == 2 || mode == 4));
}

static bool awake_for(Plugin *p, Forward f) { return !(g_mpFrame || f >= FWD_PICK_WEAPON) || plugin_awake(p); }
cell forward_all(Forward f, const std::vector<Arg> &args)
{
    cell best = PLUGIN_CONTINUE;

    std::vector<Plugin *> list = g_plugins;
    for (Plugin *p : list) {
        if (!p->running || p->fwd[f] < 0 || !awake_for(p, f)) continue;
        cell r = 0;
        if (call_public(p, p->fwd[f], args, &r) == AMX_ERR_NONE && r > best) best = r;
    }
    return best;
}

bool any_plugin_has(Forward f)
{
    for (Plugin *p : g_plugins) if (p->running && p->fwd[f] >= 0 && awake_for(p, f)) return true;
    return false;
}

static uint64_t file_mtime(const std::string &path)
{
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &a)) return 0;
    return ((uint64_t)a.ftLastWriteTime.dwHighDateTime << 32) | a.ftLastWriteTime.dwLowDateTime;
}

static std::string plugin_path(const std::string &file) { return g_root + "\\plugins\\" + file; }

static void list_unresolved(Plugin *p)
{
    AMX_HEADER *hdr = (AMX_HEADER *)p->amx.base;
    int n = (int)((hdr->libraries - hdr->natives) / hdr->defsize);
    for (int i = 0; i < n; ++i) {
        AMX_FUNCSTUB *f = (AMX_FUNCSTUB *)((unsigned char *)hdr + hdr->natives + i * hdr->defsize);
        if (f->address == 0)
            g_api->ConPrint("[WRAMX]   native \"%s\" not found", (char *)hdr + f->nameofs);
    }
}

extern "C" WRML_EXPORT const char wramxRuntime[] = WRRUNTIME_MARK WRAMX_RUNTIME;

struct Pack { std::string name, root, settings; std::vector<PackEntry> plugins; };
static std::vector<Pack> g_packs;

static std::string read_all(const std::string &path)
{
    std::string s;
    HANDLE h = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return s;
    DWORD n = GetFileSize(h, nullptr), got = 0;
    if (n != INVALID_FILE_SIZE) {
        s.resize(n);
        if (n && (!ReadFile(h, &s[0], n, &got, nullptr) || got != n)) s.clear();
    }
    CloseHandle(h);
    return s;
}

static void add_pack(const std::string &dll, const std::vector<PackEntry> &list)
{
    Pack k;
    const size_t a = dll.find_last_of('\\') + 1;
    k.name = dll.substr(a, dll.find_last_of('.') - a);
    k.root = dll.substr(0, a) + k.name;
    for (auto &e : list) {
        if (e.name.compare(0, 7, "plugin/") == 0) k.plugins.push_back({ e.name.substr(7), e.data });
        else if (e.name == "settings.cfg") k.settings = e.data;
        else if (e.name == "game.txt" && g_packNames.empty()) g_packNames = e.data;
    }
    g_packs.push_back(k);
}

static bool find_packs()
{
    HMODULE me = nullptr;
    char path[MAX_PATH];
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)wramxRuntime, &me);
    GetModuleFileNameA(me, path, MAX_PATH);
    const std::string self = path, dir = self.substr(0, self.find_last_of('\\') + 1);
    std::vector<std::string> names;
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA((dir + "*.dll").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do names.push_back(fd.cFileName); while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    std::sort(names.begin(), names.end(), [](const std::string &a, const std::string &b) { return _stricmp(a.c_str(), b.c_str()) < 0; });
    std::string best;
    int bestVersion = 0;
    bool bestPlain = false;
    for (auto &n : names) {
        const std::string data = read_all(dir + n);
        const int v = pack_runtime(data);
        if (!v) continue;
        std::vector<PackEntry> list;
        const bool packed = pack_read(data, list);
        if (packed) add_pack(dir + n, list);
        else if (!data.compare(data.size() - 8, 8, WRPACK_MAGIC)) g_api->ConPrint("[WRAMX] %s is damaged, install it again", n.c_str());
        else g_full = true;
        if (v > bestVersion || (v == bestVersion && !packed && !bestPlain)) { best = dir + n; bestVersion = v; bestPlain = !packed; }
    }
    return best.empty() || !_stricmp(best.c_str(), self.c_str());
}

static int load_program(AMX *amx, void **mem, const std::string &data)
{
    AMX_HEADER h;
    if (data.size() < sizeof h) return AMX_ERR_FORMAT;
    memcpy(&h, data.data(), sizeof h);
    if (h.magic != AMX_MAGIC || h.size < (int)sizeof h || (size_t)h.size > data.size() || h.stp < h.size) return AMX_ERR_FORMAT;
    *mem = calloc(1, (size_t)h.stp);
    if (!*mem) return AMX_ERR_MEMORY;
    memcpy(*mem, data.data(), (size_t)h.size);
    memset(amx, 0, sizeof *amx);
    return amx_Init(amx, *mem);
}

static void apply_settings(const std::string &text)
{
    size_t at = 0;
    while (at < text.size()) {
        size_t e = text.find('\n', at);
        if (e == std::string::npos) e = text.size();
        char name[64], value[128];
        if (sscanf(text.substr(at, e - at).c_str(), " %63[A-Za-z0-9_] \"%127[^\"]\"", name, value) == 2)
            if (int c = g_api->CvarFind(name)) g_api->CvarSet(c, value);
        at = e + 1;
    }
}

static WNDPROC g_below;
static HWND g_quietWnd;
static LRESULT CALLBACK quiet_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    const bool was = g_api->ConsoleIsOpen();
    LRESULT r = CallWindowProcA(g_below, h, m, w, l);
    if (!was && g_api->ConsoleIsOpen()) CallWindowProcA(g_below, h, WM_KEYDOWN, VK_ESCAPE, 1);
    return r;
}
static void quiet_console()
{
    if (g_full) return;
    HWND h = *(HWND *)(uintptr_t)G_HWND;
    if (!h || h == g_quietWnd) return;
    LONG now = GetWindowLongA(h, GWL_WNDPROC);
    HMODULE m = nullptr;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)(LONG_PTR)now, &m);
    if (!m || m != GetModuleHandleA("dinput.dll")) return;
    g_quietWnd = h;
    g_below = (WNDPROC)(LONG_PTR)now;
    SetWindowLongA(h, GWL_WNDPROC, (LONG)(LONG_PTR)quiet_proc);
}

static Plugin *load_plugin(const std::string &file, bool debug, bool defer, const Pack *pack = nullptr, const std::string *data = nullptr)
{
    Plugin *p = new Plugin;
    p->file = file;
    p->path = plugin_path(file);
    p->debug = debug;
    p->name = file;
    for (int &f : p->fwd) f = -1;
    int err;
    if (pack) {
        p->pack = pack->name;
        p->root = pack->root;
        p->path.clear();
        err = load_program(&p->amx, &p->mem, *data);
    } else {
        p->mtime = file_mtime(p->path);
        size_t size = aux_ProgramSize(p->path.c_str());
        if (!size) { p->error = "file not found or not a Pawn program"; return p; }
        p->mem = calloc(1, size);
        err = aux_LoadProgram(&p->amx, p->path.c_str(), p->mem);
    }
    if (err != AMX_ERR_NONE) { p->error = std::string("load failed: ") + aux_StrError(err); return p; }

    if (FILE *fp = pack ? nullptr : fopen(p->path.c_str(), "rb")) {

        AMX_HEADER h{};
        int32_t dsize = 0;
        fseek(fp, 0, SEEK_END);
        long fsize = ftell(fp);
        fseek(fp, 0, SEEK_SET);
        bool sane = fread(&h, sizeof h, 1, fp) == 1 && (h.flags & AMX_FLAG_DEBUG) &&
                    h.size > 0 && h.size < fsize &&
                    fseek(fp, h.size, SEEK_SET) == 0 && fread(&dsize, 4, 1, fp) == 1 &&
                    dsize == fsize - h.size;
        if (sane) {
            AMX_DBG *d = (AMX_DBG *)calloc(1, sizeof(AMX_DBG));
            if (dbg_LoadInfo(d, fp) == AMX_ERR_NONE) p->dbg = d;
            else free(d);
        } else if (h.flags & AMX_FLAG_DEBUG) {
            g_api->ConPrint("[WRAMX] %s: line info ignored (built by an older wrxcc; recompile it)", file.c_str());
        }
        fclose(fp);
    }
    amx_SetUserData(&p->amx, USERTAG, p);
    amx_CoreInit(&p->amx);
    amx_FloatInit(&p->amx);
    register_core_natives(&p->amx);
    register_string_natives(&p->amx);
    register_cvar_natives(&p->amx);
    register_task_natives(&p->amx);
    register_menu_natives(&p->amx);
    register_hud_natives(&p->amx);
    register_damage_natives(&p->amx);
    register_file_natives(&p->amx);
    register_amxx_natives(&p->amx);
    register_engine_natives(&p->amx);
    register_ents_natives(&p->amx);
    register_world_natives(&p->amx);
    register_more_natives(&p->amx);
    register_game_natives(&p->amx);
    err = amxx_register_dynamic(&p->amx);
    if (err != AMX_ERR_NONE) {
        if (defer) {

            p->pending = true;
            amxx_stub_unresolved(&p->amx);
        } else {
            p->error = "unknown natives (see console)";
            g_api->ConPrint("[WRAMX] %s: plugin uses natives this runtime doesn't have:", file.c_str());
            list_unresolved(p);
            return p;
        }
    }
    for (int i = 0; i < FWD_COUNT; ++i) {
        int idx;
        if (amx_FindPublic(&p->amx, FORWARD_NAMES[i], &idx) == AMX_ERR_NONE) p->fwd[i] = idx;
    }
    p->running = true;
    return p;
}

static void natives_phase(const std::vector<Plugin *> &ps)
{
    for (Plugin *p : ps)
        if (p->running) call_public_by_name(p, "plugin_natives", {});
    for (Plugin *p : ps) {
        if (!p->pending) continue;
        p->pending = false;
        amxx_clear_stubs(&p->amx);
        if (amxx_register_dynamic(&p->amx) != AMX_ERR_NONE && !amxx_filter_unresolved(p)) {
            p->running = false;
            p->error = "unknown natives (see console)";
            g_api->ConPrint("[WRAMX] %s: plugin uses natives that neither this runtime nor a plugin gives:", p->file.c_str());
            list_unresolved(p);
        }
    }
}
static Plugin *load_linked(const std::string &file, bool debug)
{
    Plugin *p = load_plugin(file, debug, true);
    natives_phase({p});
    return p;
}

static void free_plugin(Plugin *p)
{
    if (p->running && !p->pending && p->fwd[FWD_PLUGIN_END] >= 0) call_public(p, p->fwd[FWD_PLUGIN_END], {});
    amxx_remove_plugin(p);
    tasks_remove_plugin(p);
    menus_remove_plugin(p);
    cmds_remove_plugin(p);
    files_close_plugin(p);
    engine_remove_plugin(p);
    ents_remove_plugin(p);
    world_remove_plugin(p);
    more_remove_plugin(p);
    if (p->mem) {
        amx_FloatCleanup(&p->amx);
        amx_CoreCleanup(&p->amx);
        amx_Cleanup(&p->amx);
        free(p->mem);
    }
    if (p->dbg) { dbg_FreeInfo((AMX_DBG *)p->dbg); free(p->dbg); }
    delete p;
}

static void init_plugin(Plugin *p)
{
    if (!p->running) {
        g_api->ConPrint("[WRAMX] %s failed: %s", p->file.c_str(), p->error.c_str());
        return;
    }
    if (p->fwd[FWD_PLUGIN_INIT] >= 0) call_public(p, p->fwd[FWD_PLUGIN_INIT], {});
}

static std::string g_iniPath, g_cfgPath;
static uint64_t g_iniMtime, g_cfgMtime;

struct Entry { std::string file; bool debug; };

static std::vector<Entry> read_plugin_list()
{
    std::vector<Entry> out;
    FILE *f = fopen(g_iniPath.c_str(), "r");
    if (f) {
        char line[512];
        while (fgets(line, sizeof line, f)) {
            char *s = line;
            while (*s == ' ' || *s == '\t') ++s;
            if (*s == ';' || *s == '/' || *s == '#' || *s == '\r' || *s == '\n' || !*s) continue;
            char name[256] = "", opt[64] = "";
            if (sscanf(s, "%255s %63s", name, opt) < 1) continue;
            out.push_back({name, !_stricmp(opt, "debug")});
        }
        fclose(f);
    } else {

        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA((g_root + "\\plugins\\*.wrx").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do out.push_back({fd.cFileName, false}); while (FindNextFileA(h, &fd));
            FindClose(h);
        }
        std::sort(out.begin(), out.end(), [](const Entry &a, const Entry &b) { return _stricmp(a.file.c_str(), b.file.c_str()) < 0; });
    }
    return out;
}

static void exec_config()
{
    FILE *f = fopen(g_cfgPath.c_str(), "r");
    if (f) {
        fclose(f);
        std::string rel = g_cfgPath.substr(strlen(g_api->gameDir) + 1);
        g_api->ExecCommand(("exec \"" + rel + "\"").c_str());
    }
    g_cfgMtime = file_mtime(g_cfgPath);
}

extern std::vector<int> g_pluginCvars;
extern const char *cvar_help(int h);
extern const char *cvar_name(int h);
static void update_config_file()
{
    std::string text;
    if (FILE *f = fopen(g_cfgPath.c_str(), "r")) {
        char b[4096]; size_t n;
        while ((n = fread(b, 1, sizeof b, f)) > 0) text.append(b, n);
        fclose(f);
    }
    std::string add;
    for (int h : g_pluginCvars) {
        std::string n = cvar_name(h);
        if (n.empty()) continue;
        bool present = false;
        for (size_t pos = 0; (pos = text.find(n, pos)) != std::string::npos; pos += n.size())
            if ((pos == 0 || text[pos - 1] == '\n') && (pos + n.size() >= text.size() || text[pos + n.size()] == ' ' || text[pos + n.size()] == '\t'))
                { present = true; break; }
        if (present) continue;
        const char *help = cvar_help(h);
        if (help && *help) add += std::string("\n// ") + help + "\n";
        add += n + " \"" + g_api->CvarGetString(h) + "\"\n";
    }
    if (add.empty()) return;
    if (FILE *f = fopen(g_cfgPath.c_str(), "a")) {
        if (text.empty()) fputs("// WRAMX plugin settings. Edit and save: changes apply while the game runs.\n", f);
        fputs(add.c_str(), f);
        fclose(f);
    }
    g_cfgMtime = file_mtime(g_cfgPath);
}

static void load_all()
{
    if (g_full) {
        g_iniMtime = file_mtime(g_iniPath);
        for (const Entry &e : read_plugin_list()) g_plugins.push_back(load_plugin(e.file, e.debug, true));
    }
    for (const Pack &k : g_packs)
        for (const PackEntry &e : k.plugins) {
            bool twice = false;
            for (Plugin *p : g_plugins) twice |= !_stricmp(p->file.c_str(), e.name.c_str());
            if (twice) { g_api->ConPrint("[WRAMX] %s of %s.dll is already running: not loaded twice", e.name.c_str(), k.name.c_str()); continue; }
            g_plugins.push_back(load_plugin(e.name, false, true, &k, &e.data));
        }
    natives_phase(g_plugins);
    for (Plugin *p : g_plugins) init_plugin(p);
    for (const Pack &k : g_packs) {
        apply_settings(k.settings);
        apply_settings(read_all(k.root + ".cfg"));
    }
    if (g_full) {
        exec_config();
        update_config_file();
    }
    for (Plugin *p : g_plugins)
        if (p->running && p->fwd[FWD_PLUGIN_CFG] >= 0) call_public(p, p->fwd[FWD_PLUGIN_CFG], {});
    int ok = 0;
    for (Plugin *p : g_plugins) ok += p->running;
    ents_plugins_loaded();
    world_plugins_loaded();
    g_api->ConPrint("[WRAMX] %d/%d plugins running", ok, (int)g_plugins.size());
}

static Plugin *find_plugin(const std::string &q)
{
    for (Plugin *p : g_plugins)
        if (!_stricmp(p->file.c_str(), q.c_str()) || !_stricmp(p->file.c_str(), (q + ".wrx").c_str()) ||
            !_stricmp(p->name.c_str(), q.c_str()))
            return p;
    return nullptr;
}

static void reload_plugin(Plugin *old)
{
    auto it = std::find(g_plugins.begin(), g_plugins.end(), old);
    if (it == g_plugins.end()) return;
    std::string file = old->file;
    if (!old->pack.empty()) { g_api->ConPrint("%s is part of %s.dll", file.c_str(), old->pack.c_str()); return; }
    bool debug = old->debug;
    auto data = old->data;
    free_plugin(old);
    Plugin *p = load_linked(file, debug);
    p->data = data;
    *it = p;
    init_plugin(p);
    update_config_file();
    if (p->running && p->fwd[FWD_PLUGIN_CFG] >= 0) call_public(p, p->fwd[FWD_PLUGIN_CFG], {});
    g_api->ConPrint("[WRAMX] reloaded %s%s", file.c_str(), p->running ? "" : " (FAILED)");
}

static void sync_with_ini()
{
    auto list = read_plugin_list();

    for (size_t i = 0; i < g_plugins.size();) {
        bool keep = !g_plugins[i]->pack.empty();
        for (auto &e : list) if (!_stricmp(e.file.c_str(), g_plugins[i]->file.c_str())) keep = true;
        if (keep) { ++i; continue; }
        g_api->ConPrint("[WRAMX] unloaded %s", g_plugins[i]->file.c_str());
        free_plugin(g_plugins[i]);
        g_plugins.erase(g_plugins.begin() + (long)i);
    }

    for (auto &e : list)
        if (!find_plugin(e.file)) {
            Plugin *p = load_linked(e.file, e.debug);
            g_plugins.push_back(p);
            init_plugin(p);
            if (p->running && p->fwd[FWD_PLUGIN_CFG] >= 0) call_public(p, p->fwd[FWD_PLUGIN_CFG], {});
            g_api->ConPrint("[WRAMX] loaded %s%s", e.file.c_str(), p->running ? "" : " (FAILED)");
        }
    update_config_file();
}

static float g_watchT;
static int   g_hotReload = 1;

static void watch_files(float dt)
{
    if (!g_hotReload || !g_full) return;
    g_watchT += dt;
    if (g_watchT < 0.5f) return;
    g_watchT = 0;
    if (file_mtime(g_iniPath) != g_iniMtime) { g_iniMtime = file_mtime(g_iniPath); sync_with_ini(); }
    if (file_mtime(g_cfgPath) != g_cfgMtime) { g_api->ConPrint("[WRAMX] wramx.cfg changed, re-executing"); exec_config(); }
    for (size_t i = 0; i < g_plugins.size(); ++i) {
        Plugin *p = g_plugins[i];
        uint64_t m = file_mtime(p->path);
        if (m && m != p->mtime) {
            Sleep(50);
            reload_plugin(p);
        }
    }
}

static void c_plugins(int argc, const char **argv, const char *args, void *u)
{
    g_api->ConPrint("Currently loaded plugins:");
    g_api->ConPrint("  %-3s %-24s %-8s %-16s %-20s %s", "#", "name", "version", "author", "file", "status");
    int i = 0;
    for (Plugin *p : g_plugins)
        g_api->ConPrint("  %-3d %-24.24s %-8.8s %-16.16s %-20.20s %s", ++i, p->name.c_str(), p->version.c_str(),
                        p->author.c_str(), p->file.c_str(), p->running ? "running" : p->error.c_str());
}

static void c_reload(int argc, const char **argv, const char *args, void *u)
{
    if (argc < 2) {
        for (size_t i = 0; i < g_plugins.size(); ++i) reload_plugin(g_plugins[i]);
        return;
    }
    Plugin *p = find_plugin(argv[1]);
    if (!p) g_api->ConPrint("no plugin \"%s\"", argv[1]);
    else reload_plugin(p);
}

static void c_unload(int argc, const char **argv, const char *args, void *u)
{
    Plugin *p = argc > 1 ? find_plugin(argv[1]) : nullptr;
    if (!p) { g_api->ConPrint("usage: wr_unload <plugin>"); return; }
    g_plugins.erase(std::find(g_plugins.begin(), g_plugins.end(), p));
    g_api->ConPrint("[WRAMX] unloaded %s", p->file.c_str());
    free_plugin(p);
}

static void c_load(int argc, const char **argv, const char *args, void *u)
{
    if (argc < 2) { g_api->ConPrint("usage: wr_load <file.wrx>"); return; }
    std::string f = argv[1];
    if (f.size() < 4 || _stricmp(f.c_str() + f.size() - 4, ".wrx")) f += ".wrx";
    if (find_plugin(f)) { g_api->ConPrint("%s is already loaded", f.c_str()); return; }
    Plugin *p = load_linked(f, false);
    g_plugins.push_back(p);
    init_plugin(p);
    if (p->running && p->fwd[FWD_PLUGIN_CFG] >= 0) call_public(p, p->fwd[FWD_PLUGIN_CFG], {});
    g_api->ConPrint("[WRAMX] %s %s", p->running ? "loaded" : "FAILED", f.c_str());
}

static void c_version(int argc, const char **argv, const char *args, void *u)
{
    g_api->ConPrint("WRAMX %s -- Pawn scripting for Will Rock (%s)", WRAMX_VERSION, g_api->gameBuild);
}

extern void cvars_save_file(const std::string &path);
static void c_cvars_save(int argc, const char **argv, const char *args, void *u)
{
    cvars_save_file(g_cfgPath);
    g_cfgMtime = file_mtime(g_cfgPath);
    g_api->ConPrint("[WRAMX] saved %s", g_cfgPath.c_str());
}

extern std::vector<std::string> g_cmdQueue;

float g_frameTime[3];
static float g_lastPlayerDt = -1.0f;

static int ev_frame_pre(int ev, void *args, void *u)
{
    WRML_FrameArgs *a = (WRML_FrameArgs *)args;
    quiet_console();

    g_frameTime[0] = g_lastPlayerDt >= 0.0f ? g_lastPlayerDt : a->worldDt;
    g_frameTime[1] = a->worldDt;
    g_frameTime[2] = a->realDt;
    engine_frame_pre();
    ents_frame_pre(a->worldDt);
    world_frame_pre(a->worldDt);
    more_frame_pre();
    tasks_frame(a->realDt);
    amxx_frame(a->realDt);
    if (any_plugin_has(FWD_FRAME)) forward_all(FWD_FRAME, {Af(a->realDt)});
    menus_frame();
    hud_frame(a->realDt);
    return 0;
}

static int ev_frame_post(int ev, void *args, void *u)
{
    WRML_FrameArgs *a = (WRML_FrameArgs *)args;
    g_lastPlayerDt = a->playerDt;
    g_frameTime[0] = a->playerDt;
    engine_frame_post(a->worldDt);
    ents_frame_post();
    world_frame_post();
    if (any_plugin_has(FWD_POSTFRAME)) forward_all(FWD_POSTFRAME, {Af(a->realDt)});
    game_frame_post();
    runtime_exec_queued();
    watch_files(a->realDt);
    return 0;
}

static int ev_level(int ev, void *args, void *u)
{
    game_level_reset();
    engine_level_reset();
    world_level_reset();
    more_level_reset();
    amxx_flush();
    forward_all(FWD_LEVEL_START, {});
    return 0;
}

void world_mp_frame(int msg)
{
    g_mpFrame = true;
    if (msg == 0x3F4) {
        world_level_reset();
        more_level_reset();
        forward_all(FWD_LEVEL_START, {});
    } else {
        LARGE_INTEGER q, f;
        static LONGLONG was;
        QueryPerformanceCounter(&q);
        QueryPerformanceFrequency(&f);
        float dt = was ? (float)((double)(q.QuadPart - was) / (double)f.QuadPart) : 0.0f;
        if (dt > 0.25f) dt = 0.25f;
        was = q.QuadPart;
        g_frameTime[0] = g_frameTime[1] = g_frameTime[2] = dt;
        world_frame_pre(dt);
        more_frame_pre();
        tasks_frame(dt);
        if (any_plugin_has(FWD_FRAME)) forward_all(FWD_FRAME, {Af(dt)});
        world_frame_post();
        if (any_plugin_has(FWD_POSTFRAME)) forward_all(FWD_POSTFRAME, {Af(dt)});
        runtime_exec_queued();
    }
    g_mpFrame = false;
}

static int ev_reset(int ev, void *args, void *u) { forward_all(FWD_PLAYER_RESET, {}); return 0; }
static int ev_jump(int ev, void *args, void *u)  { forward_all(ev == WRML_EV_PLAYER_JUMP ? FWD_JUMP : FWD_LAND, {}); return 0; }

const WRML_ShotArgs *g_shot;
static int ev_shoot(int ev, void *args, void *u)
{
    WRML_ShotArgs *a = (WRML_ShotArgs *)args;
    const WRML_ShotArgs *prev = g_shot;
    g_shot = a;
    if (forward_all(FWD_WEAPON_SHOOT, {A(a->index)}) >= PLUGIN_HANDLED) a->cancel = 1;
    g_shot = prev;
    return 0;
}

static int ev_music(int ev, void *args, void *u)
{
    WRML_MusicArgs *a = (WRML_MusicArgs *)args;
    if (forward_all(FWD_MUSIC, {As(a->name ? a->name : "")}) >= PLUGIN_HANDLED) a->cancel = 1;
    return 0;
}

static int ev_fire(int ev, void *args, void *u)
{
    WRML_WeaponArgs *a = (WRML_WeaponArgs *)args;
    if (forward_all(FWD_WEAPON_FIRE, {A(a->index)}) >= PLUGIN_HANDLED) a->suppressKick = 1;
    return 0;
}

void *g_damageSource, *g_lastDamageSource;
float g_lastDamageTime;
static void *damage_source(void *dmg)
{
    if (!dmg) return nullptr;
    const int32_t id = WR_I32(dmg, OFS_DMG_SRC);
    if (id == -1) return nullptr;
    void *p = g_api->Player();
    if (p && WR_I32(p, OFS_ENT_ID) == id) return p;
    for (void *e = g_api->EntNext(nullptr); e; e = g_api->EntNext(e))
        if (WR_I32(e, OFS_ENT_ID) == id) return e;
    return nullptr;
}

static int ev_player_damage(int ev, void *args, void *u)
{
    WRML_DamageArgs *a = (WRML_DamageArgs *)args;
    if (!any_plugin_has(FWD_PLAYER_DAMAGE)) return 0;
    g_damageActive = true;
    g_damageValue = *a->amount;
    g_damageSource = damage_source(a->damage);
    g_lastDamageSource = g_damageSource;
    g_lastDamageTime = (float)GetTickCount() / 1000.0f;
    cell r = forward_all(FWD_PLAYER_DAMAGE, {Af(*a->amount), A(a->type)});
    g_damageActive = false;
    if (r >= PLUGIN_HANDLED) a->cancel = 1;
    else *a->amount = g_damageValue;
    return 0;
}

static int ev_message(int ev, void *args, void *u)
{
    WRML_MsgArgs *a = (WRML_MsgArgs *)args;
    world_message(a);
    if (a->id != 0x4C6 || !a->data || !a->target || !any_plugin_has(FWD_NPC_DAMAGE)) return 0;
    if (g_api->EntTag(a->target) != 0x244E5043u) return 0;
    float *amount = (float *)((uint8_t *)a->data + 6);
    int type = *((uint8_t *)a->data + 4);
    void *pl = g_api->Player();
    cell attacker = (cell)(intptr_t)a->from;
    if (pl && *(uint32_t *)((uint8_t *)a->data + 0xA) == WR_U32(pl, OFS_ENT_ID)) attacker = (cell)(intptr_t)pl;
    g_damageActive = true;
    g_damageValue = *amount;
    cell r = forward_all(FWD_NPC_DAMAGE, {A((cell)(intptr_t)a->target), Af(*amount), A(attacker), A(type)});
    g_damageActive = false;
    if (r >= PLUGIN_HANDLED) a->cancel = 1;
    else *amount = g_damageValue;
    return 0;
}

static int ev_death(int ev, void *args, void *u)
{
    WRML_DeathArgs *a = (WRML_DeathArgs *)args;
    forward_all(FWD_NPC_DEATH, {A((cell)(intptr_t)a->npc), A(a->killedByPlayer)});
    return 0;
}

static int ev_pick(int ev, void *args, void *u)
{
    WRML_PickArgs *a = (WRML_PickArgs *)args;
    if (a->handled) return 0;
    cell r = forward_all(ev == WRML_EV_PICK_HEALTH ? FWD_PICK_HEALTH : FWD_PICK_ARMOR, {Af(a->amount)});
    if (r == PLUGIN_HANDLED) { a->handled = 1; a->result = 1; }
    else if (r >= PLUGIN_HANDLED_MAIN) { a->handled = 1; a->result = 0; }
    return 0;
}

static int ev_hud_post(int ev, void *args, void *u)
{
    if (any_plugin_has(FWD_HUD_UPDATE)) forward_all(FWD_HUD_UPDATE, {});
    return 0;
}

static int ev_sound(int ev, void *args, void *u)
{
    WRML_SoundArgs *a = (WRML_SoundArgs *)args;
    if (!any_plugin_has(FWD_SOUND)) return 0;
    if (forward_all(FWD_SOUND, {As(a->name ? a->name : "")}) >= PLUGIN_HANDLED) a->cancel = 1;
    return 0;
}

static int ev_render(int ev, void *args, void *u)
{
    quiet_console();
    g_drawActive = 1;
    if (any_plugin_has(FWD_HUD_DRAW)) forward_all(FWD_HUD_DRAW, {});
    hud_draw();
    menus_draw();
    g_drawActive = 0;
    return 0;
}

static int ev_powerup(int ev, void *args, void *u)
{
    WRML_PowerupArgs *a = (WRML_PowerupArgs *)args;
    if (forward_all(FWD_POWERUP_KEY, {A(a->index)}) >= PLUGIN_HANDLED) a->handled = 1;
    return 0;
}

static int ev_save(int ev, void *args, void *u)
{
    forward_all(FWD_SAVE, {});
    for (Plugin *p : g_plugins) {
        if (p->data.empty()) continue;
        std::string blob;
        for (auto &kv : p->data) {
            std::string line = kv.first + "=" + kv.second + "\n";
            if (blob.size() + line.size() > 1024) break;
            blob += line;
        }
        g_api->SidecarPut(("wramx:" + p->file).substr(0, 31).c_str(), blob.data(), (int)blob.size());
    }
    return 0;
}

static int ev_load(int ev, void *args, void *u)
{
    for (Plugin *p : g_plugins) {
        char buf[1025];
        int n = g_api->SidecarGet(("wramx:" + p->file).substr(0, 31).c_str(), buf, 1024);
        p->data.clear();
        if (n <= 0) continue;
        buf[n] = 0;
        for (char *line = strtok(buf, "\n"); line; line = strtok(nullptr, "\n")) {
            char *eq = strchr(line, '=');
            if (!eq) continue;
            *eq = 0;
            p->data.push_back({line, eq + 1});
        }
    }
    forward_all(FWD_LOAD, {});
    return 0;
}

extern "C" WRML_EXPORT int __cdecl wrmlModInit(const WRML_API *api, WRML_MODINFO *info)
{
    if (api->version < 2 || api->size < offsetof(WRML_API, DrawImageUV)) return 0;
    g_api = api;
    snprintf(info->name, sizeof info->name, "WRAMX");
    snprintf(info->version, sizeof info->version, WRAMX_VERSION);
    snprintf(info->author, sizeof info->author, "WRML");

    g_root = std::string(api->gameDir) + "\\wramx";
    if (!find_packs()) {
        snprintf(info->name, sizeof info->name, "WRAMX (run by another dll)");
        return 1;
    }
    if (g_full) {
        CreateDirectoryA(g_root.c_str(), nullptr);
        CreateDirectoryA((g_root + "\\configs").c_str(), nullptr);
        CreateDirectoryA((g_root + "\\plugins").c_str(), nullptr);
        CreateDirectoryA((g_root + "\\data").c_str(), nullptr);
    }
    g_iniPath = g_root + "\\configs\\plugins.ini";
    g_cfgPath = g_root + "\\configs\\wramx.cfg";
    g_timeToken = api->NewTimeToken();
    g_hotReload = api->IniInt("..\\wramx\\configs\\core.ini", "wramx", "hot_reload", 1);
    atexit(amxx_flush);

    if (g_full) {
    api->RegisterCommand("wr_plugins", c_plugins, nullptr, "list WRAMX plugins");
    api->RegisterCommand("wr_reload", c_reload, nullptr, "wr_reload [plugin] - reload one or all plugins");
    api->RegisterCommand("wr_load", c_load, nullptr, "wr_load <file.wrx>");
    api->RegisterCommand("wr_unload", c_unload, nullptr, "wr_unload <plugin>");
    api->RegisterCommand("wr_version", c_version, nullptr, "WRAMX version");
    api->RegisterCommand("wr_cvars_save", c_cvars_save, nullptr, "write plugin cvars to wramx.cfg");
    }

    api->Subscribe(WRML_EV_PLAYER_FRAME_PRE, ev_frame_pre, nullptr);
    api->Subscribe(WRML_EV_PLAYER_FRAME_POST, ev_frame_post, nullptr);
    api->Subscribe(WRML_EV_LEVEL_START, ev_level, nullptr);
    api->Subscribe(WRML_EV_PLAYER_RESET, ev_reset, nullptr);
    api->Subscribe(WRML_EV_PLAYER_JUMP, ev_jump, nullptr);
    api->Subscribe(WRML_EV_PLAYER_LAND, ev_jump, nullptr);
    api->Subscribe(WRML_EV_WEAPON_FIRE, ev_fire, nullptr);
    api->Subscribe(WRML_EV_WEAPON_SHOOT, ev_shoot, nullptr);
    api->Subscribe(WRML_EV_MUSIC, ev_music, nullptr);
    api->Subscribe(WRML_EV_PLAYER_DAMAGE, ev_player_damage, nullptr);
    api->Subscribe(WRML_EV_MESSAGE, ev_message, nullptr);
    api->Subscribe(WRML_EV_NPC_DEATH, ev_death, nullptr);
    api->Subscribe(WRML_EV_PICK_HEALTH, ev_pick, nullptr);
    api->Subscribe(WRML_EV_PICK_ARMOR, ev_pick, nullptr);
    api->Subscribe(WRML_EV_SOUND_PLAY, ev_sound, nullptr);
    api->Subscribe(WRML_EV_RENDER_2D, ev_render, nullptr);
    api->Subscribe(WRML_EV_HUD_POST, ev_hud_post, nullptr);
    api->Subscribe(WRML_EV_POWERUP_KEY, ev_powerup, nullptr);
    api->Subscribe(WRML_EV_SAVE, ev_save, nullptr);
    api->Subscribe(WRML_EV_LOAD, ev_load, nullptr);

    engine_init();
    start_level_init();
    load_all();
    return 1;
}

extern "C" WRML_EXPORT int __cdecl wramxPluginCount(void) { return (int)g_plugins.size(); }
extern "C" WRML_EXPORT int __cdecl wramxCallPublic(const char *plugin, const char *pub, int arg, int *ret)
{
    Plugin *p = find_plugin(plugin);
    if (!p) return -1;
    cell r = 0;
    int e = call_public_by_name(p, pub, {A(arg)}, &r);
    if (ret) *ret = r;
    return e;
}
extern "C" WRML_EXPORT void __cdecl wramxWatch(void) { g_watchT = 10.0f; watch_files(0.0f); }
