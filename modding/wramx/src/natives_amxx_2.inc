static int plugin_index(Plugin *p)
{
    for (size_t i = 0; i < g_plugins.size(); ++i) if (g_plugins[i] == p) return (int)i;
    return -1;
}
static Plugin *plugin_by_index(cell i, AMX *self)
{
    if (i == -1) return plugin_of(self);
    return (i >= 0 && i < (cell)g_plugins.size()) ? g_plugins[(size_t)i] : nullptr;
}
static Plugin *plugin_by_file(const std::string &f)
{
    for (Plugin *p : g_plugins)
        if (!_stricmp(p->file.c_str(), f.c_str()) || !_stricmp(p->file.c_str(), (f + ".wrx").c_str()) ||
            (p->file.size() > 4 && !_stricmp(p->file.substr(0, p->file.size() - 4).c_str(), f.c_str())))
            return p;
    return nullptr;
}

enum { ET_IGNORE, ET_STOP, ET_STOP2, ET_CONTINUE };
enum { FP_CELL, FP_FLOAT, FP_STRING, FP_STRINGEX, FP_ARRAY, FP_VAL_BYREF, FP_DONE = -1 };

struct Fwd {
    bool multi;
    std::string name;
    std::string oneFile;
    int stop;
    std::vector<int> types;
};
static Handles<Fwd> g_fwds;

struct Prep { AMX *amx; cell addr; int size; bool copyback; };
static std::vector<Prep> g_preps;
static int g_execDepth;

struct CallArg { int type; cell v; std::string s; AMX *src; cell srcAddr; int size; bool copyback; };

static bool build_args(AMX *amx, const cell *params, int first, const std::vector<int> &types, std::vector<CallArg> &out)
{
    const int n = NUMPARAMS;
    for (size_t i = 0; i < types.size(); ++i) {
        int pi = first + (int)i;
        if (pi > n) { amx_error(amx, "ExecuteForward: %d argument(s) given, the forward takes %d", n - first + 1, (int)types.size()); return false; }
        CallArg a{types[i], 0, {}, amx, P(pi), 1, false};
        switch (types[i]) {
        case FP_CELL: case FP_FLOAT: a.v = ref_val(amx, P(pi)); break;
        case FP_STRING: case FP_STRINGEX: a.s = amx_string(amx, P(pi)); a.copyback = types[i] == FP_STRINGEX; break;
        case FP_ARRAY: {
            cell h = ref_val(amx, P(pi)) - 1;
            if (h < 0 || h >= (cell)g_preps.size()) { amx_error(amx, "FP_ARRAY needs PrepareArray()"); return false; }
            const Prep &pr = g_preps[(size_t)h];
            a.src = pr.amx; a.srcAddr = pr.addr; a.size = pr.size; a.copyback = pr.copyback;
            break;
        }
        case FP_VAL_BYREF: a.v = ref_val(amx, P(pi)); a.copyback = true; break;
        default: amx_error(amx, "unknown forward parameter type %d", types[i]); return false;
        }
        out.push_back(a);
    }
    return true;
}

static int exec_args(Plugin *p, int fn, std::vector<CallArg> &args, cell *ret)
{
    if (!p->running) return AMX_ERR_INDEX;
    AMX *t = &p->amx;
    std::vector<cell *> phys(args.size(), nullptr);
    cell *first = nullptr;
    for (size_t k = args.size(); k-- > 0;) {
        CallArg &a = args[k];
        cell *ph = nullptr;
        switch (a.type) {
        case FP_CELL: case FP_FLOAT: amx_Push(t, a.v); break;
        case FP_STRING: case FP_STRINGEX: {
            std::vector<cell> buf(a.s.begin(), a.s.end());
            int sz = a.type == FP_STRINGEX ? std::max((int)a.s.size() + 1, a.size) : (int)a.s.size() + 1;
            buf.resize((size_t)sz, 0);
            amx_PushArray(t, &ph, buf.data(), sz);
            break;
        }
        case FP_ARRAY: {
            cell *src = amx_Address(a.src, a.srcAddr);
            std::vector<cell> buf((size_t)std::max(a.size, 1), 0);
            if (src && a.size > 0) memcpy(buf.data(), src, (size_t)a.size * sizeof(cell));
            amx_PushArray(t, &ph, buf.data(), (int)buf.size());
            break;
        }
        case FP_VAL_BYREF: amx_PushArray(t, &ph, &a.v, 1); break;
        }
        phys[k] = ph;
        if (ph && !first) first = ph;
    }
    cell r = 0;
    int err = amx_Exec(t, &r, fn);
    for (size_t k = 0; k < args.size(); ++k) {
        CallArg &a = args[k];
        if (!phys[k] || !a.copyback || err != AMX_ERR_NONE) continue;
        cell *dst = amx_Address(a.src, a.srcAddr);
        if (!dst) continue;
        if (a.type == FP_VAL_BYREF) *dst = phys[k][0];
        else if (a.type == FP_ARRAY) memcpy(dst, phys[k], (size_t)a.size * sizeof(cell));
    }
    if (first) amx_Release(t, first);
    if (err != AMX_ERR_NONE) {
        char name[64] = "?";
        amx_GetPublic(t, fn, name, nullptr);
        g_api->ConPrint("[WRAMX] %s: \"%s\" failed: %s (error %d)", p->file.c_str(), name, aux_StrError(err), err);
    }
    if (ret) *ret = r;
    return err;
}

NATIVE(CreateMultiForward)
{
    Fwd *f = new Fwd{true, amx_string(amx, P(1)), {}, (int)P(2), {}};
    for (int i = 3; i <= NUMPARAMS; ++i) f->types.push_back((int)ref_val(amx, P(i)));
    return g_fwds.add(f, plugin_of(amx));
}

NATIVE(CreateOneForward)
{
    Plugin *p = plugin_by_index(P(1), amx);
    std::string name = amx_string(amx, P(2));
    int idx;
    if (!p || !p->running || amx_FindPublic(&p->amx, name.c_str(), &idx) != AMX_ERR_NONE) return -1;
    Fwd *f = new Fwd{false, name, p->file, ET_IGNORE, {}};
    for (int i = 3; i <= NUMPARAMS; ++i) f->types.push_back((int)ref_val(amx, P(i)));
    return g_fwds.add(f, plugin_of(amx));
}

NATIVE(PrepareArray)
{
    g_preps.push_back(Prep{amx, P(1), (int)P(2), NUMPARAMS >= 3 && P(3)});
    return (cell)g_preps.size();
}

NATIVE(ExecuteForward)
{
    Fwd *f = g_fwds.get(P(1));
    if (!f) return amx_error(amx, "invalid forward handle %d", (int)P(1));
    std::vector<CallArg> args;
    ++g_execDepth;
    bool ok = build_args(amx, params, 3, f->types, args);
    cell result = 0;
    if (ok) {
        std::vector<Plugin *> targets;
        if (f->multi) targets = g_plugins;
        else if (Plugin *p = plugin_by_file(f->oneFile)) targets.push_back(p);
        for (Plugin *p : targets) {
            int fn;
            if (!p->running || amx_FindPublic(&p->amx, f->name.c_str(), &fn) != AMX_ERR_NONE) continue;
            std::vector<CallArg> a = args;
            cell r = 0;
            if (exec_args(p, fn, a, &r) != AMX_ERR_NONE) continue;
            if (!f->multi) { result = r; continue; }
            if (f->stop == ET_IGNORE) continue;
            if (f->stop == ET_STOP) { result = r; if (r == PLUGIN_HANDLED) break; }
            else { if (r > result) result = r; if (f->stop == ET_STOP2 && r == PLUGIN_HANDLED) break; }
        }
    }
    if (--g_execDepth == 0) g_preps.clear();
    if (!ok) return 0;
    if (NUMPARAMS >= 2) ref_set(amx, P(2), result);
    return 1;
}
NATIVE(DestroyForward) { return g_fwds.del(P(1)); }

struct DynNative { std::string name, file, handler; };
static std::vector<DynNative> g_dyn;
static std::vector<std::string> g_libraries;
struct NativeCall { AMX *amx; const cell *params; };
static std::vector<NativeCall> g_ncalls;
#define DYN_MAX 512

static cell dyn_dispatch(int i, AMX *amx, const cell *params)
{
    if (i >= (int)g_dyn.size()) return amx_error(amx, "dynamic native #%d is not defined", i);
    const DynNative &d = g_dyn[(size_t)i];
    Plugin *prov = plugin_by_file(d.file);
    int fn;
    if (!prov || !prov->running)
        return amx_error(amx, "native %s: its plugin %s is not running", d.name.c_str(), d.file.c_str());
    if (amx_FindPublic(&prov->amx, d.handler.c_str(), &fn) != AMX_ERR_NONE)
        return amx_error(amx, "native %s: %s has no public %s", d.name.c_str(), d.file.c_str(), d.handler.c_str());
    g_ncalls.push_back(NativeCall{amx, params});

    amx_Push(&prov->amx, NUMPARAMS);
    amx_Push(&prov->amx, plugin_index(plugin_of(amx)));
    cell r = 0;
    int err = amx_Exec(&prov->amx, &r, fn);
    g_ncalls.pop_back();
    if (err != AMX_ERR_NONE) {
        g_api->ConPrint("[WRAMX] native %s (%s, %s) failed: %s", d.name.c_str(), d.file.c_str(), d.handler.c_str(), aux_StrError(err));
        return amx_error(amx, "native %s failed", d.name.c_str());
    }
    return r;
}

template <int I> static cell AMX_NATIVE_CALL dyn_thunk(AMX *amx, const cell *params) { return dyn_dispatch(I, amx, params); }
template <int... I> static constexpr std::array<AMX_NATIVE, sizeof...(I)> make_thunks(std::integer_sequence<int, I...>)
{
    return {{ &dyn_thunk<I>... }};
}
static const std::array<AMX_NATIVE, DYN_MAX> g_thunks = make_thunks(std::make_integer_sequence<int, DYN_MAX>{});

int amxx_register_dynamic(AMX *amx)
{
    std::vector<AMX_NATIVE_INFO> list;
    for (size_t i = 0; i < g_dyn.size(); ++i) list.push_back({g_dyn[i].name.c_str(), g_thunks[i]});
    list.push_back({nullptr, nullptr});
    return amx_Register(amx, list.data(), (int)list.size() - 1);
}

static cell AMX_NATIVE_CALL n_not_yet(AMX *amx, const cell *params)
{
    return amx_error(amx, "a native given by another plugin was called from plugin_natives (call it from plugin_init)");
}
void amxx_stub_unresolved(AMX *amx)
{
    AMX_HEADER *hdr = (AMX_HEADER *)amx->base;
    int n = (int)((hdr->libraries - hdr->natives) / hdr->defsize);
    for (int i = 0; i < n; ++i) {
        AMX_FUNCSTUB *f = (AMX_FUNCSTUB *)((unsigned char *)hdr + hdr->natives + i * hdr->defsize);
        if (f->address == 0) f->address = (ucell)(uintptr_t)n_not_yet;
    }
}
void amxx_clear_stubs(AMX *amx)
{
    AMX_HEADER *hdr = (AMX_HEADER *)amx->base;
    int n = (int)((hdr->libraries - hdr->natives) / hdr->defsize);
    for (int i = 0; i < n; ++i) {
        AMX_FUNCSTUB *f = (AMX_FUNCSTUB *)((unsigned char *)hdr + hdr->natives + i * hdr->defsize);
        if (f->address == (ucell)(uintptr_t)n_not_yet) f->address = 0;
    }
    amx->flags &= ~AMX_FLAG_NTVREG;
}

static std::map<Plugin *, std::string> g_nativeFilter;
static cell AMX_NATIVE_CALL n_filtered_missing(AMX *amx, const cell *params)
{
    return amx_error(amx, "a native that no loaded plugin gives was called (check LibraryExists first)");
}
NATIVE(set_native_filter)
{
    std::string fn = amx_string(amx, P(1));
    int idx;
    if (amx_FindPublic(amx, fn.c_str(), &idx) != AMX_ERR_NONE) return amx_error(amx, "set_native_filter: no public %s", fn.c_str());
    g_nativeFilter[plugin_of(amx)] = fn;
    return 1;
}
bool amxx_filter_unresolved(Plugin *p)
{
    auto it = g_nativeFilter.find(p);
    if (it == g_nativeFilter.end()) return false;
    std::string fn = it->second;
    AMX_HEADER *hdr = (AMX_HEADER *)p->amx.base;
    int n = (int)((hdr->libraries - hdr->natives) / hdr->defsize);
    bool all = true;
    for (int i = 0; i < n; ++i) {
        AMX_FUNCSTUB *f = (AMX_FUNCSTUB *)((unsigned char *)hdr + hdr->natives + i * hdr->defsize);
        if (f->address != 0) continue;
        f->address = (ucell)(uintptr_t)n_filtered_missing;
    }
    for (int i = 0; i < n; ++i) {
        AMX_FUNCSTUB *f = (AMX_FUNCSTUB *)((unsigned char *)hdr + hdr->natives + i * hdr->defsize);
        if (f->address != (ucell)(uintptr_t)n_filtered_missing) continue;
        cell r = 0;
        if (call_public_by_name(p, fn.c_str(), { As((char *)hdr + f->nameofs), A(i), A(0) }, &r) != AMX_ERR_NONE || r != PLUGIN_HANDLED) {
            g_api->ConPrint("[WRAMX]   native \"%s\" not found", (char *)hdr + f->nameofs);
            all = false;
        }
    }
    return all;
}

NATIVE(register_native)
{
    Plugin *p = plugin_of(amx);
    std::string name = amx_string(amx, P(1)), handler = amx_string(amx, P(2));
    if (NUMPARAMS >= 3 && P(3) != 0)
        return amx_error(amx, "register_native(%s): style 1 natives are not supported, use style 0 with get_param/get_string", name.c_str());
    int fn;
    if (amx_FindPublic(amx, handler.c_str(), &fn) != AMX_ERR_NONE)
        return amx_error(amx, "register_native(%s): no public %s", name.c_str(), handler.c_str());
    for (DynNative &d : g_dyn)
        if (d.name == name) {
            Plugin *owner = plugin_by_file(d.file);
            if (owner && owner != p && owner->running && _stricmp(d.file.c_str(), p->file.c_str()))
                return amx_error(amx, "native %s is already given by %s", name.c_str(), d.file.c_str());
            d.file = p->file;
            d.handler = handler;
            return 1;
        }
    if (g_dyn.size() >= DYN_MAX) return amx_error(amx, "too many dynamic natives (%d)", DYN_MAX);
    g_dyn.push_back(DynNative{name, p->file, handler});
    return 1;
}
NATIVE(register_library)
{
    std::string n = amx_string(amx, P(1));
    for (auto &l : g_libraries) if (!_stricmp(l.c_str(), n.c_str())) return 1;
    g_libraries.push_back(n);
    return 1;
}
NATIVE(LibraryExists)
{
    std::string n = amx_string(amx, P(1));
    for (auto &l : g_libraries) if (!_stricmp(l.c_str(), n.c_str())) return 1;
    return 0;
}

static const NativeCall *ncall(AMX *amx, int param)
{
    if (g_ncalls.empty()) { amx_error(amx, "get_param and friends work only inside a native's handler"); return nullptr; }
    const NativeCall &c = g_ncalls.back();
    if (param < 1 || param > (int)(c.params[0] / (cell)sizeof(cell))) {
        amx_error(amx, "parameter %d does not exist (the native got %d)", param, (int)(c.params[0] / (cell)sizeof(cell)));
        return nullptr;
    }
    return &c;
}
NATIVE(get_param)         { const NativeCall *c = ncall(amx, (int)P(1)); return c ? c->params[P(1)] : 0; }
NATIVE(get_param_f)       { const NativeCall *c = ncall(amx, (int)P(1)); return c ? c->params[P(1)] : 0; }
NATIVE(get_param_byref)   { const NativeCall *c = ncall(amx, (int)P(1)); return c ? ref_val(c->amx, c->params[P(1)]) : 0; }
NATIVE(get_float_byref)   { const NativeCall *c = ncall(amx, (int)P(1)); return c ? ref_val(c->amx, c->params[P(1)]) : 0; }
NATIVE(set_param_byref)   { const NativeCall *c = ncall(amx, (int)P(1)); if (c) ref_set(c->amx, c->params[P(1)], P(2)); return c != nullptr; }
NATIVE(set_float_byref)   { const NativeCall *c = ncall(amx, (int)P(1)); if (c) ref_set(c->amx, c->params[P(1)], P(2)); return c != nullptr; }
NATIVE(get_string)
{
    const NativeCall *c = ncall(amx, (int)P(1));
    if (!c) return 0;
    std::string s = amx_string(c->amx, c->params[P(1)]);
    amx_set_string(amx, P(2), s, (int)P(3));
    return (cell)std::min((int)s.size(), (int)P(3));
}
NATIVE(set_string)
{
    const NativeCall *c = ncall(amx, (int)P(1));
    if (!c) return 0;
    std::string s = amx_string(amx, P(2));
    amx_set_string(c->amx, c->params[P(1)], s, (int)P(3));
    return (cell)std::min((int)s.size(), (int)P(3));
}
NATIVE(get_array)
{
    const NativeCall *c = ncall(amx, (int)P(1));
    if (!c) return 0;
    cell *s = ref(c->amx, c->params[P(1)]), *d = ref(amx, P(2));
    if (s && d && P(3) > 0) memcpy(d, s, (size_t)P(3) * sizeof(cell));
    return 1;
}
NATIVE(set_array)
{
    const NativeCall *c = ncall(amx, (int)P(1));
    if (!c) return 0;
    cell *d = ref(c->amx, c->params[P(1)]), *s = ref(amx, P(2));
    if (s && d && P(3) > 0) memcpy(d, s, (size_t)P(3) * sizeof(cell));
    return 1;
}
NATIVE(param_convert) { return 1; }

NATIVE(vdformat)
{
    if (g_ncalls.empty()) return amx_error(amx, "vdformat works only inside a native's handler");
    const NativeCall &c = g_ncalls.back();
    int n = (int)(c.params[0] / (cell)sizeof(cell));
    if (P(3) < 1 || P(3) > n) return amx_error(amx, "vdformat: format parameter %d does not exist", (int)P(3));
    std::string s = amx_format_ex(c.amx, c.params, (int)P(3), (int)P(4));
    amx_set_string(amx, P(1), s, (int)P(2));
    return (cell)std::min((int)s.size(), (int)P(2));
}

static struct {
    bool active;
    Plugin *target;
    int fn;
    AMX *caller;
    std::vector<CallArg> args;
} g_cf;

static int cf_begin(AMX *amx, Plugin *p, int fn)
{
    if (g_cf.active) amx_error(amx, "callfunc_begin while another call is being built (it is dropped)");
    g_cf.active = true;
    g_cf.target = p;
    g_cf.fn = fn;
    g_cf.caller = amx;
    g_cf.args.clear();
    return 1;
}

NATIVE(callfunc_begin)
{
    std::string pf = NUMPARAMS >= 2 ? amx_string(amx, P(2)) : "";
    Plugin *p = pf.empty() ? plugin_of(amx) : plugin_by_file(pf);
    if (!p || !p->running) return -1;
    int fn;
    if (amx_FindPublic(&p->amx, amx_string(amx, P(1)).c_str(), &fn) != AMX_ERR_NONE) return -2;
    return cf_begin(amx, p, fn);
}
NATIVE(callfunc_begin_i)
{
    Plugin *p = plugin_by_index(NUMPARAMS >= 2 ? P(2) : -1, amx);
    if (!p || !p->running) return -1;
    char name[64];
    if (P(1) < 0 || amx_GetPublic(&p->amx, (int)P(1), name, nullptr) != AMX_ERR_NONE) return -2;
    return cf_begin(amx, p, (int)P(1));
}
NATIVE(get_func_id)
{
    Plugin *p = plugin_by_index(NUMPARAMS >= 2 ? P(2) : -1, amx);
    int fn;
    if (!p || !p->running || amx_FindPublic(&p->amx, amx_string(amx, P(1)).c_str(), &fn) != AMX_ERR_NONE) return -1;
    return fn;
}
static bool cf_ok(AMX *amx)
{
    if (!g_cf.active) { amx_error(amx, "callfunc_push without callfunc_begin"); return false; }
    return true;
}
NATIVE(callfunc_push_int)     { if (cf_ok(amx)) g_cf.args.push_back(CallArg{FP_CELL, P(1), {}, amx, 0, 1, false}); return 1; }
NATIVE(callfunc_push_float)   { if (cf_ok(amx)) g_cf.args.push_back(CallArg{FP_CELL, P(1), {}, amx, 0, 1, false}); return 1; }
NATIVE(callfunc_push_intrf)   { if (cf_ok(amx)) g_cf.args.push_back(CallArg{FP_VAL_BYREF, ref_val(amx, P(1)), {}, amx, P(1), 1, true}); return 1; }
NATIVE(callfunc_push_floatrf) { if (cf_ok(amx)) g_cf.args.push_back(CallArg{FP_VAL_BYREF, ref_val(amx, P(1)), {}, amx, P(1), 1, true}); return 1; }
NATIVE(callfunc_push_str)
{
    if (!cf_ok(amx)) return 0;
    std::string s = amx_string(amx, P(1));
    int len = (int)s.size() + 1;
    g_cf.args.push_back(CallArg{FP_ARRAY, 0, {}, amx, P(1), len, NUMPARAMS < 2 || P(2)});
    return 1;
}
NATIVE(callfunc_push_array)
{
    if (!cf_ok(amx)) return 0;
    g_cf.args.push_back(CallArg{FP_ARRAY, 0, {}, amx, P(1), (int)P(2), NUMPARAMS < 3 || P(3)});
    return 1;
}
NATIVE(callfunc_end)
{
    if (!g_cf.active) return amx_error(amx, "callfunc_end without callfunc_begin");
    g_cf.active = false;
    std::vector<CallArg> args = std::move(g_cf.args);
    cell r = 0;
    if (exec_args(g_cf.target, g_cf.fn, args, &r) != AMX_ERR_NONE) return 0;
    return r;
}

NATIVE(get_plugin)
{
    Plugin *p = plugin_by_index(P(1), amx);
    if (!p) return -1;
    const std::string *s[5] = { &p->file, &p->name, &p->version, &p->author, nullptr };
    std::string status = p->running ? "running" : "error";
    for (int i = 0; i < 5; ++i) {
        int bi = 2 + i * 2, li = bi + 1;
        if (li > NUMPARAMS) break;
        if (P(li) > 0) amx_set_string(amx, P(bi), s[i] ? *s[i] : status, (int)P(li));
    }
    return plugin_index(p);
}
NATIVE(find_plugin_byfile)
{
    Plugin *p = plugin_by_file(amx_string(amx, P(1)));
    return p ? plugin_index(p) : -1;
}

struct CvarHook { Plugin *plugin; int cvar; std::string fn; std::string last; bool on; };
static Handles<CvarHook> g_cvhooks;
struct CvarBind { Plugin *plugin; int cvar; cell addr; int type; int len; std::string last; };
static std::vector<CvarBind> g_binds;

static void bind_write(CvarBind &b)
{
    if (!b.plugin->running) return;
    AMX *amx = &b.plugin->amx;
    if (b.type == 0) ref_set(amx, b.addr, (cell)g_api->CvarGetFloat(b.cvar));
    else if (b.type == 1) ref_set(amx, b.addr, f2c(g_api->CvarGetFloat(b.cvar)));
    else amx_set_string(amx, b.addr, g_api->CvarGetString(b.cvar), b.len - 1);
}

NATIVE(hook_cvar_change)
{
    if (!g_api->CvarGetString((int)P(1))) return amx_error(amx, "invalid cvar pointer %d", (int)P(1));
    std::string fn = amx_string(amx, P(2));
    int idx;
    if (amx_FindPublic(amx, fn.c_str(), &idx) != AMX_ERR_NONE) return amx_error(amx, "hook_cvar_change: no public %s", fn.c_str());
    return g_cvhooks.add(new CvarHook{plugin_of(amx), (int)P(1), fn, g_api->CvarGetString((int)P(1)), true}, plugin_of(amx));
}
NATIVE(disable_cvar_hook) { CvarHook *h = g_cvhooks.get(P(1)); if (h) h->on = false; return h != nullptr; }
NATIVE(enable_cvar_hook)  { CvarHook *h = g_cvhooks.get(P(1)); if (h) { h->on = true; h->last = g_api->CvarGetString(h->cvar); } return h != nullptr; }
static int bind_impl(AMX *amx, const cell *params, int type)
{
    if (!g_api->CvarGetString((int)P(1))) return amx_error(amx, "invalid cvar pointer %d", (int)P(1));
    CvarBind b{plugin_of(amx), (int)P(1), P(2), type, type == 2 ? (int)P(3) : 1, g_api->CvarGetString((int)P(1))};
    bind_write(b);
    g_binds.push_back(b);
    return 1;
}
NATIVE(bind_pcvar_num)    { return bind_impl(amx, params, 0); }
NATIVE(bind_pcvar_float)  { return bind_impl(amx, params, 1); }
NATIVE(bind_pcvar_string) { return bind_impl(amx, params, 2); }

static void cvars_poll()
{
    for (CvarBind &b : g_binds) {
        std::string v = g_api->CvarGetString(b.cvar);
        if (v != b.last) { b.last = v; bind_write(b); }
    }
    for (size_t i = 0; i < g_cvhooks.v.size(); ++i) {
        CvarHook *h = g_cvhooks.v[i].obj.get();
        if (!h || !h->on) continue;
        std::string v = g_api->CvarGetString(h->cvar);
        if (v == h->last) continue;
        std::string old = h->last;
        h->last = v;
        Plugin *p = h->plugin;
        call_public_by_name(p, h->fn.c_str(), { A(h->cvar), As(old), As(v) });
    }
}

#include "natives_amxx_3.inc"
