#include <cstdio>
#include <map>
#include "wramx.h"

#define NATIVE(name) static cell AMX_NATIVE_CALL n_##name(AMX *amx, const cell *params)
#define P(i) params[i]
#define NUMPARAMS ((int)(params[0] / (cell)sizeof(cell)))

std::vector<int> g_pluginCvars;
static std::map<int, std::pair<std::string, std::string>> g_cvarInfo;

const char *cvar_name(int h) { auto it = g_cvarInfo.find(h); return it == g_cvarInfo.end() ? "" : it->second.first.c_str(); }
const char *cvar_help(int h) { auto it = g_cvarInfo.find(h); return it == g_cvarInfo.end() ? "" : it->second.second.c_str(); }

void cvars_save_file(const std::string &path)
{
    FILE *f = fopen(path.c_str(), "w");
    if (!f) return;
    fputs("// WRAMX plugin settings. Edit and save: changes apply while the game runs.\n", f);
    for (int h : g_pluginCvars) {
        if (!cvar_help(h)[0]) fprintf(f, "\n");
        else {
            std::string s = cvar_help(h);
            for (char &c : s) if (c == ';') c = ',';
            fprintf(f, "\n// %s\n", s.c_str());
        }
        fprintf(f, "%s \"%s\"\n", cvar_name(h), g_api->CvarGetString(h));
    }
    fclose(f);
}

NATIVE(register_cvar)
{
    std::string name = amx_string(amx, P(1)), def = amx_string(amx, P(2));
    std::string help = NUMPARAMS >= 5 ? amx_string(amx, P(5)) : "";
    int h = g_api->CvarRegister(name.c_str(), def.c_str(), NUMPARAMS >= 3 ? (int)P(3) : 0, help.c_str());
    if (h && !g_cvarInfo.count(h)) {
        g_cvarInfo[h] = {name, help};
        g_pluginCvars.push_back(h);
    } else if (h && !help.empty()) {
        g_cvarInfo[h].second = help;
    }
    return h;
}

NATIVE(cvar_exists) { return g_api->CvarFind(amx_string(amx, P(1)).c_str()) != 0; }
NATIVE(get_cvar_pointer) { return g_api->CvarFind(amx_string(amx, P(1)).c_str()); }

NATIVE(get_pcvar_num)   { return (cell)g_api->CvarGetFloat((int)P(1)); }
NATIVE(get_pcvar_float) { return f2c(g_api->CvarGetFloat((int)P(1))); }
NATIVE(get_pcvar_string)
{
    std::string v = g_api->CvarGetString((int)P(1));
    amx_set_string(amx, P(2), v, (int)P(3));
    return (cell)v.size();
}
NATIVE(set_pcvar_num)    { char b[32]; snprintf(b, sizeof b, "%d", (int)P(2)); g_api->CvarSet((int)P(1), b); return 1; }
NATIVE(set_pcvar_float)  { char b[32]; snprintf(b, sizeof b, "%g", (double)c2f(P(2))); g_api->CvarSet((int)P(1), b); return 1; }
NATIVE(set_pcvar_string) { g_api->CvarSet((int)P(1), amx_string(amx, P(2)).c_str()); return 1; }

static int by_name(AMX *amx, cell a) { return g_api->CvarFind(amx_string(amx, a).c_str()); }
NATIVE(get_cvar_num)    { return (cell)g_api->CvarGetFloat(by_name(amx, P(1))); }
NATIVE(get_cvar_float)  { return f2c(g_api->CvarGetFloat(by_name(amx, P(1)))); }
NATIVE(get_cvar_string)
{
    std::string v = g_api->CvarGetString(by_name(amx, P(1)));
    amx_set_string(amx, P(2), v, (int)P(3));
    return (cell)v.size();
}
NATIVE(set_cvar_num)    { char b[32]; snprintf(b, sizeof b, "%d", (int)P(2)); g_api->CvarSet(by_name(amx, P(1)), b); return 1; }
NATIVE(set_cvar_float)  { char b[32]; snprintf(b, sizeof b, "%g", (double)c2f(P(2))); g_api->CvarSet(by_name(amx, P(1)), b); return 1; }
NATIVE(set_cvar_string) { g_api->CvarSet(by_name(amx, P(1)), amx_string(amx, P(2)).c_str()); return 1; }

struct CmdReg { Plugin *plugin; std::string name, func; };
static std::vector<CmdReg> g_cmds;
static std::vector<std::string> g_argv;
static std::string g_args;

static void cmd_dispatch(int argc, const char **argv, const char *args, void *user)
{
    const std::string name = argv[0];
    std::vector<std::string> saveArgv = g_argv;
    std::string saveArgs = g_args;
    g_argv.assign(argv, argv + argc);
    g_args = args ? args : "";
    cell best = 0;
    for (size_t i = 0; i < g_cmds.size(); ++i) {
        if (_stricmp(g_cmds[i].name.c_str(), name.c_str())) continue;
        cell r = 0;
        call_public_by_name(g_cmds[i].plugin, g_cmds[i].func.c_str(), {A(0)}, &r);
        if (r > best) best = r;
        if (best >= PLUGIN_HANDLED) break;
    }
    g_argv = saveArgv;
    g_args = saveArgs;
}

NATIVE(register_concmd)
{
    Plugin *p = plugin_of(amx);
    std::string cmd = amx_string(amx, P(1)), fn = amx_string(amx, P(2));
    std::string info = NUMPARAMS >= 4 ? amx_string(amx, P(4)) : "";
    int idx;
    if (amx_FindPublic(amx, fn.c_str(), &idx) != AMX_ERR_NONE)
        return amx_error(amx, "register_concmd: public \"%s\" not found", fn.c_str());
    g_cmds.push_back({p, cmd, fn});
    g_api->RegisterCommand(cmd.c_str(), cmd_dispatch, nullptr, info.c_str());
    return (cell)g_cmds.size();
}

void cmds_remove_plugin(Plugin *p)
{
    for (size_t i = 0; i < g_cmds.size();) {
        if (g_cmds[i].plugin != p) { ++i; continue; }
        std::string name = g_cmds[i].name;
        g_cmds.erase(g_cmds.begin() + (long)i);
        bool still = false;
        for (auto &c : g_cmds) if (!_stricmp(c.name.c_str(), name.c_str())) still = true;
        if (!still) g_api->UnregisterCommand(name.c_str());
    }
}

NATIVE(read_argc) { return (cell)g_argv.size(); }
NATIVE(read_argv)
{
    int i = (int)P(1);
    std::string v = (i >= 0 && i < (int)g_argv.size()) ? g_argv[(size_t)i] : "";
    amx_set_string(amx, P(2), v, (int)P(3));
    return (cell)v.size();
}
NATIVE(read_argv_int)   { int i = (int)P(1); return (i >= 0 && i < (int)g_argv.size()) ? (cell)atoi(g_argv[(size_t)i].c_str()) : 0; }
NATIVE(read_argv_float) { int i = (int)P(1); return f2c((i >= 0 && i < (int)g_argv.size()) ? (float)atof(g_argv[(size_t)i].c_str()) : 0.0f); }
NATIVE(read_args)
{
    amx_set_string(amx, P(1), g_args, (int)P(2));
    return (cell)g_args.size();
}

std::vector<std::string> g_cmdQueue;
void runtime_exec_queued()
{
    std::vector<std::string> q;
    q.swap(g_cmdQueue);
    for (auto &c : q) g_api->ExecCommand(c.c_str());
}
NATIVE(server_cmd)  { g_cmdQueue.push_back(amx_format(amx, params, 1)); return 1; }
NATIVE(server_exec) { runtime_exec_queued(); return 1; }

NATIVE(wr_bind)
{
    std::string k = amx_string(amx, P(1)), c = amx_string(amx, P(2));
    if (g_api->ParseKey(k.c_str()) < 0) return amx_error(amx, "wr_bind: unknown key \"%s\"", k.c_str());
    g_api->ExecCommand(("bind " + k + " \"" + c + "\"").c_str());
    return 1;
}

NATIVE(wr_bind_default)
{
    std::string k = amx_string(amx, P(1)), c = amx_string(amx, P(2));
    int key = g_api->ParseKey(k.c_str());
    if (key < 0) return amx_error(amx, "wr_bind_default: unknown key \"%s\"", k.c_str());
    g_api->ExecCommand(("bind_default " + k + " \"" + c + "\"").c_str());
    return 1;
}

static std::string *data_slot(AMX *amx, const std::string &key, bool create)
{
    Plugin *p = plugin_of(amx);
    if (!p) return nullptr;
    for (auto &kv : p->data) if (kv.first == key) return &kv.second;
    if (!create) return nullptr;
    p->data.push_back({key, ""});
    return &p->data.back().second;
}

NATIVE(wr_data_set_num)   { char b[32]; snprintf(b, sizeof b, "%d", (int)P(2)); *data_slot(amx, amx_string(amx, P(1)), true) = b; return 1; }
NATIVE(wr_data_set_float) { char b[32]; snprintf(b, sizeof b, "%.6g", (double)c2f(P(2))); *data_slot(amx, amx_string(amx, P(1)), true) = b; return 1; }
NATIVE(wr_data_set_str)   { *data_slot(amx, amx_string(amx, P(1)), true) = amx_string(amx, P(2)); return 1; }
NATIVE(wr_data_get_num)   { auto *s = data_slot(amx, amx_string(amx, P(1)), false); return s ? (cell)atoi(s->c_str()) : P(2); }
NATIVE(wr_data_get_float) { auto *s = data_slot(amx, amx_string(amx, P(1)), false); return s ? f2c((float)atof(s->c_str())) : P(2); }
NATIVE(wr_data_get_str)
{
    auto *s = data_slot(amx, amx_string(amx, P(1)), false);
    amx_set_string(amx, P(2), s ? *s : "", (int)P(3));
    return s != nullptr;
}

static const AMX_NATIVE_INFO LIST[] = {
    {"register_cvar", n_register_cvar},
    {"cvar_exists", n_cvar_exists},
    {"get_cvar_pointer", n_get_cvar_pointer},
    {"get_pcvar_num", n_get_pcvar_num},
    {"get_pcvar_float", n_get_pcvar_float},
    {"get_pcvar_string", n_get_pcvar_string},
    {"set_pcvar_num", n_set_pcvar_num},
    {"set_pcvar_float", n_set_pcvar_float},
    {"set_pcvar_string", n_set_pcvar_string},
    {"get_cvar_num", n_get_cvar_num},
    {"get_cvar_float", n_get_cvar_float},
    {"get_cvar_string", n_get_cvar_string},
    {"set_cvar_num", n_set_cvar_num},
    {"set_cvar_float", n_set_cvar_float},
    {"set_cvar_string", n_set_cvar_string},
    {"register_concmd", n_register_concmd},
    {"register_clcmd", n_register_concmd},
    {"read_argc", n_read_argc},
    {"read_argv", n_read_argv},
    {"read_argv_int", n_read_argv_int},
    {"read_argv_float", n_read_argv_float},
    {"read_args", n_read_args},
    {"server_cmd", n_server_cmd},
    {"server_exec", n_server_exec},
    {"wr_bind", n_wr_bind},
    {"wr_bind_default", n_wr_bind_default},
    {"wr_data_set_num", n_wr_data_set_num},
    {"wr_data_set_float", n_wr_data_set_float},
    {"wr_data_set_str", n_wr_data_set_str},
    {"wr_data_get_num", n_wr_data_get_num},
    {"wr_data_get_float", n_wr_data_get_float},
    {"wr_data_get_str", n_wr_data_get_str},
    {nullptr, nullptr},
};

int register_cvar_natives(AMX *amx) { return amx_Register(amx, LIST, -1); }
