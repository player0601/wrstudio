#include "wramx.h"

#define NATIVE(name) static cell AMX_NATIVE_CALL n_##name(AMX *amx, const cell *params)
#define P(i) params[i]
#define NUMPARAMS ((int)(params[0] / (cell)sizeof(cell)))

struct Task {
    Plugin *plugin;
    int     func;
    cell    id;
    float   interval, left;
    int     repeat;
    std::vector<cell> param;
    bool    hasParam;
    bool    dead;
};
static std::vector<Task> g_tasks;

static void run(Task &t)
{
    Plugin *p = t.plugin;
    if (!p->running) return;
    AMX *amx = &p->amx;
    cell *phys = nullptr;
    amx_Push(amx, t.id);
    if (t.hasParam) {

        amx_PushArray(amx, &phys, t.param.data(), (int)t.param.size());
    }
    cell r;
    int err = amx_Exec(amx, &r, t.func);
    if (phys) amx_Release(amx, phys);
    if (err != AMX_ERR_NONE) {
        char name[64] = "?";
        amx_GetPublic(amx, t.func, name, nullptr);
        g_api->ConPrint("[WRAMX] task \"%s\" in %s failed: error %d", name, p->file.c_str(), err);
    }
}

void tasks_frame(float dt)
{
    const size_t n = g_tasks.size();
    for (size_t i = 0; i < n && i < g_tasks.size(); ++i) {
        if (g_tasks[i].dead || !plugin_awake(g_tasks[i].plugin)) continue;
        g_tasks[i].left -= dt;
        if (g_tasks[i].left > 0.0f) continue;
        Task t = g_tasks[i];
        if (t.repeat == 1) g_tasks[i].dead = true;
        else {
            if (t.repeat > 1) g_tasks[i].repeat--;
            g_tasks[i].left += t.interval > 0.01f ? t.interval : 0.01f;
            if (g_tasks[i].left < 0.0f) g_tasks[i].left = t.interval;
        }
        run(t);
    }
    for (size_t i = 0; i < g_tasks.size();) {
        if (g_tasks[i].dead) g_tasks.erase(g_tasks.begin() + (long)i);
        else ++i;
    }
}

void tasks_remove_plugin(Plugin *p)
{
    for (auto &t : g_tasks) if (t.plugin == p) t.dead = true;
}

NATIVE(set_task)
{
    Plugin *p = plugin_of(amx);
    std::string fn = amx_string(amx, P(2));
    int idx;
    if (amx_FindPublic(amx, fn.c_str(), &idx) != AMX_ERR_NONE)
        return amx_error(amx, "set_task: public \"%s\" not found", fn.c_str());
    Task t{};
    t.plugin = p;
    t.func = idx;
    t.interval = c2f(P(1));
    if (t.interval < 0.0f) t.interval = 0.0f;
    t.left = t.interval;
    t.id = NUMPARAMS >= 3 ? P(3) : 0;
    const int len = NUMPARAMS >= 5 ? (int)P(5) : 0;
    if (len > 0) {
        cell *src = amx_Address(amx, P(4));
        t.param.assign(src, src + len);
        t.param.push_back(0);
        t.hasParam = true;
    }
    std::string flags = NUMPARAMS >= 6 ? amx_string(amx, P(6)) : "";
    const int rep = NUMPARAMS >= 7 ? (int)P(7) : 0;
    t.repeat = 1;
    if (flags.find('b') != std::string::npos) t.repeat = -1;
    else if (flags.find('a') != std::string::npos) t.repeat = rep > 0 ? rep : 1;
    g_tasks.push_back(t);
    return 1;
}

NATIVE(remove_task)
{
    Plugin *p = plugin_of(amx);
    const cell id = P(1);
    int n = 0;
    for (auto &t : g_tasks)
        if (!t.dead && t.plugin == p && t.id == id) { t.dead = true; ++n; }
    return n;
}

NATIVE(task_exists)
{
    Plugin *p = plugin_of(amx);
    for (auto &t : g_tasks) if (!t.dead && t.plugin == p && t.id == P(1)) return 1;
    return 0;
}

NATIVE(change_task)
{
    Plugin *p = plugin_of(amx);
    int n = 0;
    for (auto &t : g_tasks)
        if (!t.dead && t.plugin == p && t.id == P(1)) { t.interval = t.left = c2f(P(2)); ++n; }
    return n;
}

static const AMX_NATIVE_INFO LIST[] = {
    {"set_task", n_set_task},
    {"remove_task", n_remove_task},
    {"task_exists", n_task_exists},
    {"change_task", n_change_task},
    {nullptr, nullptr},
};

int register_task_natives(AMX *amx) { return amx_Register(amx, LIST, -1); }
