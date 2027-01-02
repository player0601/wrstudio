#include <windows.h>
#include <map>
#include <string>
#include <cmath>
#include "wramx.h"
#include "wr_addr.h"

#define NATIVE(name) static cell AMX_NATIVE_CALL n_##name(AMX *amx, const cell *params)
#define P(i) params[i]
#define NUMPARAMS ((int)(params[0] / (cell)sizeof(cell)))
#define GV(T, a) (*(T *)(uintptr_t)(a))
#define SAY(...) g_api->ConPrint("[WRAMX] " __VA_ARGS__)


struct Func { uint32_t addr; char conv; int args, steal; uint32_t mask; std::string bytes, name, file; bool shared; };
struct Field { int ofs; std::string type; };
static std::map<std::string, Func> g_func;
static std::map<std::string, Field> g_field;
static std::map<std::string, std::string> g_base;
static std::map<std::string, Field> g_global;
static bool g_names;

static std::string unhex(const std::string &h)
{
    std::string o, d;
    for (char c : h) if (isxdigit((unsigned char)c)) d += c;
    for (size_t i = 0; i + 1 < d.size(); i += 2) o += (char)strtoul(d.substr(i, 2).c_str(), nullptr, 16);
    return o;
}

static void load_names()
{
    std::string path = g_root + "\\configs\\game_1.2.txt";
    FILE *f = fopen(path.c_str(), "rb");
    if (!f && g_packNames.empty()) { SAY("%s is missing: wr_func, wr_field and wr_global know no names", path.c_str()); return; }
    char line[512];
    int bad = 0, seen = 0;
    size_t at = 0;
    auto next = [&]() {
        if (f) return fgets(line, sizeof line, f) != nullptr;
        if (at >= g_packNames.size()) return false;
        size_t e = g_packNames.find('\n', at);
        if (e == std::string::npos) e = g_packNames.size();
        const size_t n = e - at < sizeof line - 1 ? e - at : sizeof line - 1;
        memcpy(line, g_packNames.data() + at, n);
        line[n] = 0;
        at = e + 1;
        return true;
    };
    while (next()) {
        std::vector<std::string> c(1);
        for (char *p = line; *p && *p != '\n' && *p != '\r'; ++p) if (*p == '\t') c.emplace_back(); else c.back() += *p;
        if (c[0] == "F" && c.size() >= 10) {
            Func n;
            n.name = c[1]; n.addr = strtoul(c[2].c_str(), nullptr, 16); n.conv = c[3][0]; n.args = atoi(c[4].c_str());
            n.steal = atoi(c[5].c_str()); n.mask = strtoul(c[6].c_str(), nullptr, 16); n.bytes = unhex(c[7]);
            n.shared = c[8] == "1"; n.file = c[9];
            if (n.steal && seen < 200) { ++seen; bad += memcmp((void *)(uintptr_t)n.addr, n.bytes.data(), n.steal) != 0; }
            g_func[n.name] = n;
        } else if (c[0] == "V" && c.size() >= 4) g_field[c[1]] = { (int)strtoul(c[2].c_str(), nullptr, 16), c[3] };
        else if (c[0] == "B" && c.size() >= 3) g_base[c[1]] = c[2];
        else if (c[0] == "G" && c.size() >= 4) g_global[c[1]] = { (int)strtoul(c[2].c_str(), nullptr, 16), c[3] };
    }
    if (f) fclose(f);
    if (bad > 20) {           
        SAY("the game's names are for Will Rock 1.2, this is another build: they are off");
        g_func.clear(); g_field.clear(); g_base.clear(); g_global.clear();
        return;
    }
    g_names = true;
    SAY("%d game functions, %d fields and %d globals by name", (int)g_func.size(), (int)g_field.size(), (int)g_global.size());
}

static const Func *find_func(const std::string &n)
{
    auto i = g_func.find(n);
    return i == g_func.end() ? nullptr : &i->second;
}

bool engine_detour(const char *name, void *fn, void **orig)
{
    const Func *f = find_func(name);
    return f && f->steal && !f->shared && !IsBadReadPtr((void *)(uintptr_t)f->addr, 16) &&
           g_api->Detour(f->addr, (const uint8_t *)f->bytes.data(), f->steal, f->mask, fn, orig);
}

static int find_field(std::string cls, const std::string &fld)
{
    for (int n = 0; n < 16; ++n) {
        auto i = g_field.find(cls + "." + fld);
        if (i != g_field.end()) return i->second.ofs;
        auto b = g_base.find(cls);
        if (b == g_base.end()) break;
        cls = b->second;
    }
    return -1;
}

NATIVE(wr_func)                             
{
    const Func *f = find_func(amx_string(amx, P(1)));
    return f ? (cell)f->addr : 0;
}
NATIVE(wr_field)                            
{
    return find_field(amx_string(amx, P(1)), amx_string(amx, P(2)));
}
NATIVE(wr_global)                           
{
    auto i = g_global.find(amx_string(amx, P(1)));
    return i == g_global.end() ? 0 : i->second.ofs;
}


static bool can(uint32_t a, int n, bool write)
{
    return a >= 0x10000u && !(write ? IsBadWritePtr((void *)(uintptr_t)a, n) : IsBadReadPtr((void *)(uintptr_t)a, n));
}
static bool can_run(uint32_t a)
{
    MEMORY_BASIC_INFORMATION m;
    return a >= 0x10000u && VirtualQuery((void *)(uintptr_t)a, &m, sizeof m) && m.State == MEM_COMMIT &&
           (m.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY));
}

NATIVE(wr_mem_ok)  { return can((uint32_t)P(1), NUMPARAMS >= 2 ? (int)P(2) : 4, false); }
NATIVE(wr_mem_get)                          
{
    uint32_t a = (uint32_t)P(1);
    int n = NUMPARAMS >= 2 ? (int)P(2) : 4;
    if (!can(a, n, false)) return 0;
    return n == 1 ? *(uint8_t *)(uintptr_t)a : n == 2 ? *(uint16_t *)(uintptr_t)a : *(cell *)(uintptr_t)a;
}
NATIVE(wr_mem_set)                          
{
    uint32_t a = (uint32_t)P(1);
    int n = NUMPARAMS >= 3 ? (int)P(3) : 4;
    if (!can(a, n, true)) return 0;
    if (n == 1) *(uint8_t *)(uintptr_t)a = (uint8_t)P(2);
    else if (n == 2) *(uint16_t *)(uintptr_t)a = (uint16_t)P(2);
    else *(cell *)(uintptr_t)a = P(2);
    return 1;
}
NATIVE(wr_mem_get_str)                      
{
    std::string s;
    for (uint32_t a = (uint32_t)P(1); (int)s.size() < (int)P(3) && can(a, 1, false) && *(char *)(uintptr_t)a; ++a) s += *(char *)(uintptr_t)a;
    amx_set_string(amx, P(2), s, (int)P(3));
    return (cell)s.size();
}
NATIVE(wr_cstr)                             
{
    static char ring[32][256];
    static int at;
    char *o = ring[at++ & 31];
    lstrcpynA(o, amx_string(amx, P(1)).c_str(), 256);
    return (cell)(intptr_t)o;
}
NATIVE(wr_ptr) { return (cell)(intptr_t)amx_Address(amx, P(1)); }   

struct Patch { Plugin *p; uint32_t addr; std::string was, now; };
static std::map<int, Patch> g_patch;
static int g_patchId;
static bool unpatch(int id)
{
    auto i = g_patch.find(id);
    if (i == g_patch.end()) return false;
    Patch x = i->second;
    g_patch.erase(i);
    return g_api->Patch(x.addr, x.now.data(), x.was.data(), (int)x.was.size()) != 0;
}
NATIVE(wr_mem_patch)                        
{
    std::string a = unhex(amx_string(amx, P(2))), b = unhex(amx_string(amx, P(3)));
    if (a.empty() || a.size() != b.size() || !can((uint32_t)P(1), (int)a.size(), false)) return 0;
    if (!g_api->Patch((uint32_t)P(1), a.data(), b.data(), (int)a.size())) return 0;
    g_patch[++g_patchId] = { plugin_of(amx), (uint32_t)P(1), a, b };
    return g_patchId;
}
NATIVE(wr_mem_unpatch) { return unpatch((int)P(1)); }



extern "C" int wx_call(uint32_t fn, int ecx, int edx, const int *args, int n) __asm__("wx_call");
__asm__(".text\n.globl wx_call\nwx_call:\n"
        "pushl %ebp\nmovl %esp,%ebp\npushl %ebx\npushl %esi\npushl %edi\n"
        "movl 20(%ebp),%esi\nmovl 24(%ebp),%ebx\n"
        "1: testl %ebx,%ebx\njz 2f\ndecl %ebx\npushl (%esi,%ebx,4)\njmp 1b\n"
        "2: movl 12(%ebp),%ecx\nmovl 16(%ebp),%edx\ncall *8(%ebp)\n"
        "leal -12(%ebp),%esp\npopl %edi\npopl %esi\npopl %ebx\npopl %ebp\nret\n");
typedef float (*CallF)(uint32_t, int, int, const int *, int);

static cell do_call(uint32_t fn, int conv, const int *a, int n, bool flt)
{
    int r = conv < n ? conv : n, ecx = r > 0 ? a[0] : 0, edx = r > 1 ? a[1] : 0;
    if (flt) return f2c(((CallF)wx_call)(fn, ecx, edx, a + r, n - r));
    return wx_call(fn, ecx, edx, a + r, n - r);
}
static cell call_native(AMX *amx, const cell *params, bool flt)   
{
    int a[16], n = NUMPARAMS - 2;
    uint32_t fn = (uint32_t)P(1);
    if (n < 0 || n > 16 || !can_run(fn)) { amx_error(amx, "wr_call: %08X is not a function", fn); return 0; }
    for (int i = 0; i < n; ++i) { cell *v = amx_Address(amx, P(3 + i)); a[i] = v ? (int)*v : 0; }
    return do_call(fn, (int)P(2), a, n, flt);
}
NATIVE(wr_call)   { return call_native(amx, params, false); }
NATIVE(wr_call_f) { return call_native(amx, params, true); }


struct Listener { Plugin *p; int pub; std::string handler; };
struct Hook {
    Func f;
    void *tramp = nullptr;
    uint8_t *leave = nullptr;       
    float fret = 0;
    std::vector<Listener> to;
    bool watch = false;
    int calls = 0;
    DWORD said = 0;
};
struct Frame { uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax, flags, go, ret, arg[16]; };
struct Ctx { Hook *h; Frame *f; cell result; bool isFloat; Ctx *up; };
static std::vector<Hook *> g_hooks;
static Ctx *g_ctx;

static int nargs(const Hook *h) { return (h->f.conv == 't' ? 1 : h->f.conv == 'f' ? 2 : 0) + (h->f.args > 0 ? h->f.args : 0); }
static uint32_t *arg_at(Ctx *c, int i)
{
    int r = c->h->f.conv == 't' ? 1 : c->h->f.conv == 'f' ? 2 : 0;
    if (i < 0 || i >= 16) return nullptr;
    return i < r ? (i ? &c->f->edx : &c->f->ecx) : &c->f->arg[i - r];
}

extern "C" void wx_enter(void) __asm__("wx_enter");
extern "C" void __cdecl wx_dispatch(Frame *f) __asm__("wx_dispatch");
__asm__(".text\n.globl wx_enter\nwx_enter:\n"          
        "pushfl\npushal\ncld\npushl %esp\ncall wx_dispatch\naddl $4,%esp\npopal\npopfl\nret\n");

extern "C" void __cdecl wx_dispatch(Frame *f)
{
    Hook *h = g_hooks[f->go];
    Ctx c = { h, f, 0, false, g_ctx };
    g_ctx = &c;
    cell best = PLUGIN_CONTINUE;
    int n = nargs(h);
    ++h->calls;
    if (h->watch) {
        DWORD now = GetTickCount();
        if (now - h->said >= 250) {
            char s[256];
            int k = _snprintf(s, sizeof s, "%s(", h->f.name.c_str());
            for (int i = 0; i < n && k < 220; ++i) {
                uint32_t v = *arg_at(&c, i);
                float x = c2f((cell)v);
                k += fabsf(x) > 1e-3f && fabsf(x) < 1e6f ? _snprintf(s + k, 30, "%s%.3f", i ? ", " : "", x)
                                                         : _snprintf(s + k, 30, "%s%s%X", i ? ", " : "", v > 9 ? "0x" : "", v);
            }
            s[sizeof s - 1] = 0;
            SAY("%s)  x%d", s, h->calls);
            h->said = now;
            h->calls = 0;
        }
    }
    if (!h->to.empty()) {
        std::vector<Arg> a;
        for (int i = 0; i < n; ++i) a.push_back(A((cell)*arg_at(&c, i)));
        std::vector<Listener> to = h->to;          
        for (Listener &l : to) {
            cell r = 0;
            if (l.p->running && call_public(l.p, l.pub, a, &r) == AMX_ERR_NONE && r > best) best = r;
        }
    }
    g_ctx = c.up;
    if (best >= PLUGIN_HANDLED) {                  
        if (c.isFloat) h->fret = c2f(c.result);
        f->eax = (uint32_t)c.result;
        f->go = (uint32_t)(uintptr_t)(h->leave + (c.isFloat ? 0 : 6));
    } else f->go = (uint32_t)(uintptr_t)h->tramp;
}

static Hook *hook_on(const Func &fn, const char **why)
{
    for (Hook *h : g_hooks) if (h->f.addr == fn.addr) return h;
    *why = "it cannot be hooked (too short, or it jumps back into its start)";
    if (!fn.steal) return nullptr;
    *why = "it is not known how many arguments it takes: give it in wr_hook_at";
    if (fn.args < 0) return nullptr;
    static uint8_t *code, *end;
    if (!code || code + 32 > end) {
        code = (uint8_t *)VirtualAlloc(nullptr, 0x4000, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        end = code + 0x4000;
    }
    *why = "out of memory";
    if (!code) return nullptr;
    Hook *h = new Hook;
    h->f = fn;
    uint8_t *in = code;
    code += 32;
    in[0] = 0x68; *(uint32_t *)(in + 1) = (uint32_t)g_hooks.size();                      
    in[5] = 0xE9; *(int32_t *)(in + 6) = (int32_t)((uint8_t *)wx_enter - (in + 10));     
    h->leave = in + 12;
    in[12] = 0xD9; in[13] = 0x05; *(uint32_t *)(in + 14) = (uint32_t)(uintptr_t)&h->fret; 
    in[18] = 0xC2; *(uint16_t *)(in + 19) = (uint16_t)(fn.conv == 'c' ? 0 : fn.args * 4); 
    *why = "the loader refused it (already changed by a mod dll, or another build of the game)";
    if (!g_api->Detour(fn.addr, (const uint8_t *)fn.bytes.data(), fn.steal, fn.mask, in, &h->tramp)) { delete h; return nullptr; }
    g_hooks.push_back(h);
    return h;
}

static cell add_hook(AMX *amx, const Func &fn, const std::string &handler)
{
    int pub;
    const char *why = "";
    if (amx_FindPublic(amx, handler.c_str(), &pub) != AMX_ERR_NONE) { SAY("wr_hook %s: public \"%s\" not found", fn.name.c_str(), handler.c_str()); return 0; }
    Hook *h = hook_on(fn, &why);
    if (!h) { SAY("wr_hook %s: %s", fn.name.c_str(), why); return 0; }
    if (fn.shared) SAY("note: %s shares its code with other functions, the hook sees them too", fn.name.c_str());
    Plugin *p = plugin_of(amx);
    for (Listener &l : h->to) if (l.p == p && l.pub == pub) return (cell)fn.addr;
    h->to.push_back({ p, pub, handler });
    return (cell)fn.addr;
}
NATIVE(wr_hook)                             
{
    std::string n = amx_string(amx, P(1));
    const Func *f = find_func(n);
    if (!f) { SAY("wr_hook: the game has no function \"%s\" (wr_find %s lists near ones)", n.c_str(), n.c_str()); return 0; }
    return add_hook(amx, *f, amx_string(amx, P(2)));
}
NATIVE(wr_hook_at)                          
{
    Func f;
    char nm[16];
    f.addr = (uint32_t)P(1);
    f.conv = "ctf"[P(3) < 0 || P(3) > 2 ? 0 : P(3)];
    f.args = (int)P(4);
    f.bytes = unhex(amx_string(amx, P(5)));
    f.steal = (int)f.bytes.size();
    f.mask = NUMPARAMS >= 6 ? (uint32_t)P(6) : 0;
    f.shared = false;
    _snprintf(nm, sizeof nm, "%08X", f.addr);
    f.name = nm;
    if (f.steal < 5 || f.args < 0 || f.args > 14 || !can_run(f.addr)) return 0;
    return add_hook(amx, f, amx_string(amx, P(2)));
}
static void drop_listeners(Plugin *p, uint32_t addr, int pub)
{
    for (Hook *h : g_hooks)
        if (!addr || h->f.addr == addr)
            for (size_t i = h->to.size(); i-- > 0;) if (h->to[i].p == p && (pub < 0 || h->to[i].pub == pub)) h->to.erase(h->to.begin() + i);
}
NATIVE(wr_unhook) { drop_listeners(plugin_of(amx), (uint32_t)P(1), -1); return 1; }   


NATIVE(wr_hook_arg)     { uint32_t *a = g_ctx ? arg_at(g_ctx, (int)P(1)) : nullptr; return a ? (cell)*a : 0; }
NATIVE(wr_hook_set_arg) { uint32_t *a = g_ctx ? arg_at(g_ctx, (int)P(1)) : nullptr; if (!a) return 0; *a = (uint32_t)P(2); return 1; }
static cell orig(bool flt)
{
    if (!g_ctx) return 0;
    int a[18], n = nargs(g_ctx->h);
    if (n > 16) n = 16;
    for (int i = 0; i < n; ++i) a[i] = (int)*arg_at(g_ctx, i);
    char c = g_ctx->h->f.conv;
    return do_call((uint32_t)(uintptr_t)g_ctx->h->tramp, c == 't' ? 1 : c == 'f' ? 2 : 0, a, n, flt);
}
NATIVE(wr_hook_orig)     { return orig(false); }     
NATIVE(wr_hook_orig_f)   { return orig(true); }
NATIVE(wr_hook_return)   { if (!g_ctx) return PLUGIN_HANDLED; g_ctx->result = P(1); g_ctx->isFloat = false; return PLUGIN_HANDLED; }
NATIVE(wr_hook_return_f) { if (!g_ctx) return PLUGIN_HANDLED; g_ctx->result = P(1); g_ctx->isFloat = true; return PLUGIN_HANDLED; }


NATIVE(wr_tip)                              
{
    std::string s = amx_format(amx, params, 2);
    std::wstring w(s.begin(), s.end());
    g_api->ShowMessage(w.c_str(), c2f(P(1)));
    return 1;
}





enum { I_FLAGS = 4, I_ROOT = 0x10, I_TIME = 0x24, I_BLEND = 0x30, I_MATR = 0x60, I_SEQ = 0xE0, I_TPL = 0x138, W_TIP = 0x197, W_SPEED = 0x1C3 };
typedef void *(WR_THISCALL *FindTplF)(void *, const char *);
typedef void *(WR_THISCALL *CreateF)(void *, void *, void *, int);
typedef void (WR_THISCALL *PtrF)(void *, void *);
typedef void (WR_THISCALL *VoidF)(void *);
typedef void (WR_THISCALL *IntF)(void *, int);
typedef void (WR_THISCALL *SeqF)(void *, int, float);
typedef void (WR_THISCALL *BlendF)(void *, int, float, int, float, float);
typedef void (WR_THISCALL *ColF)(void *, uint32_t, int, int);
typedef void (WR_THISCALL *TipF)(void *, WRML_V3 *, WRML_V3 *);
typedef int (WR_THISCALL *ShootF)(void *, void *, void *);
#define FN(T, a) ((T)(uintptr_t)(a))
static struct Hand { void *inst, *root; Plugin *owner; int weapon, map[16], nmap; uint32_t color; } g_hand;
static bool g_handsOk, g_handHooks, g_posed;
static int g_fire, g_fired;                 
static float g_speed;                       
static void *g_speedOn;
static int g_wantSpeed;
static struct Still { int on; uint8_t *seq; float was; } g_still[11];
static TipF o_tip;
static PtrF o_shot;
static ShootF o_shoot;
static IntF o_shells;
static WRML_V3 g_bfrom, g_bto;

static void *weapon(int i)
{
    void *p = g_api->Player();
    if (!p) return nullptr;
    if (i < 0) i = WR_I32(p, OFS_PLR_CUR_WPN);
    void **a = (void **)WR_PTR(p, OFS_PLR_WEAPONS);
    return a && i >= 0 && i <= 10 ? a[i] : nullptr;
}
static uint8_t *winst(void *w) { return w ? (uint8_t *)WR_PTR(w, OFS_ENT_ANIM) : nullptr; }
static uint8_t *seq_of(void *inst, int s)
{
    uint8_t *t = (uint8_t *)WR_PTR(inst, I_TPL);
    return t && s >= 0 && s < WR_I32(t, 0x8C) ? (uint8_t *)WR_PTR(t, 0x90) + s * 0x88 : nullptr;
}
static float seq_len(void *inst, int s) { uint8_t *q = seq_of(inst, s); return q ? WR_F32(q, 0x50) * 0.001f : 0; }
static int seq_named(void *inst, const std::string &want)
{
    int tail = -1;
    for (int i = 0; uint8_t *q = seq_of(inst, i); ++i) {
        if (WR_I32(q, 0x80) == 2) continue;                      
        const char *n = (const char *)q;
        if (!_stricmp(n, want.c_str())) return i;
        const char *s = strstr(n, "_SEQ_");
        if (s && !_stricmp(s + 5, want.c_str())) tail = i;       
    }
    return tail;
}



static bool hand_live()
{
    if (g_hand.inst && WR_PTR(g_hand.inst, I_ROOT) != g_hand.root) { g_hand = {}; g_fire = g_fired = 0; }
    return g_hand.inst && winst(weapon(g_hand.weapon));
}
static void *g_swapW, *g_swapInst, *g_swapTip;
static void swap_in(void *w)                                    
{
    static void *tipFor, *tip;
    if (tipFor != g_hand.inst) {
        tipFor = g_hand.inst;
        tip = nullptr;
        int n = WR_I32(g_hand.inst, 0x128);
        void **t = (void **)WR_PTR(g_hand.inst, 0x12C);
        for (int i = 0; t && i < n; ++i) if (t[i] && WR_PTR(t[i], 0x18) && !_stricmp((char *)WR_PTR(t[i], 0x18), "tip")) tip = t[i];
    }
    g_swapW = w; g_swapInst = WR_PTR(w, OFS_ENT_ANIM); g_swapTip = WR_PTR(w, W_TIP);
    WR_PTR(w, OFS_ENT_ANIM) = g_hand.inst;
    if (tip) WR_PTR(w, W_TIP) = tip;
}
static void swap_out() { WR_PTR(g_swapW, OFS_ENT_ANIM) = g_swapInst; WR_PTR(g_swapW, W_TIP) = g_swapTip; g_swapW = nullptr; }
static bool left(void *w) { return g_fired && !g_swapW && hand_live() && w == weapon(g_hand.weapon); }

static void __fastcall hk_tip(void *w, void *, WRML_V3 *o, WRML_V3 *d)
{
    if (!left(w)) { o_tip(w, o, d); return; }
    swap_in(w); o_tip(w, o, d); swap_out();
}
static void __fastcall hk_shells(void *w, void *, int n)
{
    if (!left(w)) { o_shells(w, n); return; }
    swap_in(w); o_shells(w, n); swap_out();
}
static int __fastcall hk_shoot(void *w, void *, void *target, void *aim)
{
    int was = g_fired;
    if (hand_live() && w == weapon(g_hand.weapon)) g_fired = g_fire;
    int r = o_shoot(w, target, aim);
    if (!r) g_fired = was;
    return r;
}
static void __fastcall hk_shot(void *w, void *, void *msg)
{
    o_shot(w, msg);
    if (!any_plugin_has(FWD_BULLET)) return;
    uint8_t *m = (uint8_t *)msg;
    WRML_V3 from;
    hk_tip(w, nullptr, &from, nullptr);
    int n = m[5] > 20 ? 20 : m[5];
    for (int i = 0; i < n; ++i) {
        uint8_t *r = m + 6 + i * 0x15;
        if (r[0] & 4) continue;                                  
        g_bfrom = from;
        memcpy(&g_bto, r + 7, 12);
        forward_all(FWD_BULLET, { A(WR_I32(w, 0x98)), A(r[0] >> 4) });
    }
}

static void __fastcall hk_body(void *, void *);
static VoidF o_body;
static bool hands_ready()
{
    if (!g_handsOk || g_handHooks) return g_handsOk;
    static const uint8_t t[] = { 0x56, 0x8B, 0xF1, 0x6A, 0x04 }, s[] = { 0x83, 0xEC, 0x18, 0x55, 0x8B, 0x6C, 0x24, 0x20 },
                         f[] = { 0x81, 0xEC, 0x60, 0x03, 0, 0 }, e[] = { 0x81, 0xEC, 0xAC, 0, 0, 0 };
    g_handHooks = true;
    g_handsOk = g_api->Detour(0x00544050, t, 5, 0, (void *)hk_tip, (void **)&o_tip) &&
                g_api->Detour(0x0040ADC0, s, 8, 0, (void *)hk_shot, (void **)&o_shot) &&
                g_api->Detour(0x0040A8B0, f, 6, 0, (void *)hk_shoot, (void **)&o_shoot) &&
                g_api->Detour(0x0040B0A0, e, 6, 0, (void *)hk_shells, (void **)&o_shells);
    static const uint8_t b[] = { 0x81, 0xEC, 0x90, 0x00, 0x00, 0x00 };
    if (g_handsOk && !g_api->Detour(0x0042AF30, b, 6, 0, (void *)hk_body, (void **)&o_body)) SAY("the body shows one pistol only: the loader refused its hook");
    if (!g_handsOk) SAY("hand models and wr_bullet are off: the loader refused a hook");
    return g_handsOk;
}

static void hand_drop()
{
    void *scene = GV(void *, G_SCENE), *lvl = GV(void *, G_SYS_LEVEL);
    hand_live();
    if (g_hand.inst && scene) {
        if (lvl) ((PtrF)(*(void ***)lvl)[0x34 / 4])(lvl, g_hand.inst);
        FN(PtrF, F_SCN_DESTROY_INST)(scene, g_hand.inst);
    }
    g_hand.inst = nullptr;
    g_fire = g_fired = 0;
}

static void copy_light(void *from, void *to, uint32_t &was)      
{
    int n = WR_I32(from, 0x128);
    void **t = (void **)WR_PTR(from, 0x12C);
    for (int i = 0; t && i < n; ++i)
        if (t[i] && WR_PTR(t[i], 0x28)) {
            uint32_t c = WR_U32(WR_PTR(t[i], 0x28), 0x5E);
            if (c != was) { was = c; FN(ColF, 0x004CBDC0)(WR_PTR(to, I_ROOT), c, 2, 8); }
            break;
        }
}





enum { O_LTM = 0x3C, O_LOCAL = 0x7C, I_TPLNAME = 0x20, I_ENT = 0x13C };
typedef void *(__fastcall *FindObjF)(void *, const char *);
struct Bone { float *r, *l; uint32_t *st; };
static struct Body { void *inst, *root, *gun; float w; uint32_t color; int n; Bone bone[40]; float *hr, *hl, *up; } g_body;

struct M4 { float m[4][4]; };
static M4 load(const float *p) { M4 a; memcpy(&a, p, 64); return a; }
static M4 mul(const M4 &a, const M4 &b)                          
{
    M4 o;
    for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) {
        float s = 0;
        for (int k = 0; k < 4; ++k) s += a.m[i][k] * b.m[k][j];
        o.m[i][j] = s;
    }
    return o;
}
static bool inverse(const M4 &a, M4 &o)
{
    const float (*m)[4] = a.m;
    float c00 = m[1][1] * m[2][2] - m[1][2] * m[2][1], c01 = m[1][2] * m[2][0] - m[1][0] * m[2][2], c02 = m[1][0] * m[2][1] - m[1][1] * m[2][0];
    float d = m[0][0] * c00 + m[0][1] * c01 + m[0][2] * c02;
    if (!(fabsf(d) > 1e-12f)) return false;
    d = 1 / d;
    o.m[0][0] = c00 * d; o.m[1][0] = c01 * d; o.m[2][0] = c02 * d;
    o.m[0][1] = (m[0][2] * m[2][1] - m[0][1] * m[2][2]) * d;
    o.m[1][1] = (m[0][0] * m[2][2] - m[0][2] * m[2][0]) * d;
    o.m[2][1] = (m[0][1] * m[2][0] - m[0][0] * m[2][1]) * d;
    o.m[0][2] = (m[0][1] * m[1][2] - m[0][2] * m[1][1]) * d;
    o.m[1][2] = (m[0][2] * m[1][0] - m[0][0] * m[1][2]) * d;
    o.m[2][2] = (m[0][0] * m[1][1] - m[0][1] * m[1][0]) * d;
    for (int j = 0; j < 3; ++j) o.m[3][j] = -(m[3][0] * o.m[0][j] + m[3][1] * o.m[1][j] + m[3][2] * o.m[2][j]);
    o.m[0][3] = o.m[1][3] = o.m[2][3] = 0; o.m[3][3] = 1;
    return true;
}
static M4 flip(int ax) { M4 a = {}; for (int i = 0; i < 4; ++i) a.m[i][i] = i == ax ? -1.0f : 1.0f; return a; }
static float len3(const float *v) { return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
static void ease(float *was, const M4 &to, float w)              
{
    if (w >= 1) { memcpy(was, &to, 64); return; }
    M4 a = load(was);
    float len[3], l;
    for (int i = 0; i < 3; ++i) len[i] = len3(to.m[i]);
    for (int i = 0; i < 4; ++i) for (int j = 0; j < 3; ++j) a.m[i][j] += (to.m[i][j] - a.m[i][j]) * w;
    if (!((l = len3(a.m[0])) > 1e-6f)) return;
    for (int j = 0; j < 3; ++j) a.m[0][j] /= l;
    float d = a.m[0][0] * a.m[1][0] + a.m[0][1] * a.m[1][1] + a.m[0][2] * a.m[1][2];
    for (int j = 0; j < 3; ++j) a.m[1][j] -= a.m[0][j] * d;
    if (!((l = len3(a.m[1])) > 1e-6f)) return;
    for (int j = 0; j < 3; ++j) a.m[1][j] /= l;
    for (int j = 0; j < 3; ++j) a.m[2][j] = a.m[0][(j + 1) % 3] * a.m[1][(j + 2) % 3] - a.m[0][(j + 2) % 3] * a.m[1][(j + 1) % 3];
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) a.m[i][j] *= len[i];
    memcpy(was, &a, 64);
}

static void inst_free(void *in)                                  
{
    void *scene = GV(void *, G_SCENE), *lvl = GV(void *, G_SYS_LEVEL);
    if (!in || !scene) return;
    if (lvl) ((PtrF)(*(void ***)lvl)[0x34 / 4])(lvl, in);
    FN(PtrF, F_SCN_DESTROY_INST)(scene, in);
}
static void body_drop()
{
    inst_free(g_body.gun);
    g_body = {};
}
static bool body_bones(void *in)
{
    static const char *B[] = { "RARM1", "RARM2", "RARMeff", "RHANDchn", "RHAND", "RHANDeff&mmlod",
        "R1Froot", "R1F1", "R1F2", "R1F3", "R1Feff", "R2Froot", "R2F1", "R2F2", "R2Feff", "R3Froot", "R3F1", "R3F2", "R3Feff",
        "R4Froot", "R4F1", "R4F2", "R4Feff", "R5Froot", "R5F1", "R5F2", "R5Feff" };
    void *root = WR_PTR(in, I_ROOT);
    if (g_body.inst == in && g_body.root == root) return g_body.n > 0;
    g_body.inst = in; g_body.root = root; g_body.n = 0;
    FindObjF find = FN(FindObjF, 0x004CCB00);
    for (const char *s : B) {
        char l[32];
        lstrcpynA(l, s, sizeof l);
        l[0] = 'L';
        uint8_t *a = (uint8_t *)find(root, s), *b = (uint8_t *)find(root, l);
        if (!a || !b) {
            if (g_body.n < 5) { g_body.n = 0; return false; }    
            continue;
        }
        if (g_body.n == 4) { g_body.hr = (float *)(a + O_LTM); g_body.hl = (float *)(b + O_LTM); }
        g_body.bone[g_body.n++] = { (float *)(a + O_LOCAL), (float *)(b + O_LOCAL), (uint32_t *)b };
    }
    uint8_t *up = (uint8_t *)find(root, "LARMchn");
    if (!up) { g_body.n = 0; return false; }
    g_body.up = (float *)(up + O_LTM);
    return true;
}

static void body_frame(float dt)
{
    void *pl = g_api->Player(), *body = pl ? WR_PTR(pl, OFS_PLR_BODY) : nullptr;
    uint8_t *in = winst(body), *wi = nullptr;
    void **ws = body ? (void **)WR_PTR(body, OFS_PLR_WEAPONS) : nullptr;
    if (!in || !ws || !WR_PTR(in, I_ROOT)) return;
    int cur = WR_I32(body, OFS_PLR_CUR_WPN);
    if (cur == g_hand.weapon) wi = winst(ws[cur]);
    if (!wi || (WR_U32(in, I_FLAGS) & 1u) || !body_bones(in)) {
        if (g_body.gun) WR_U32(g_body.gun, I_FLAGS) |= 1u;
        g_body.w = 0;
        return;
    }
    if (!g_body.gun) {
        void *scene = GV(void *, G_SCENE), *lvl = GV(void *, G_SYS_LEVEL);
        uint8_t cd[0x200] = {};
        FN(VoidF, F_ANIM_CREATE_DATA)(cd);
        memcpy(cd + 0x12, wi + I_MATR, 64);
        void *g = FN(CreateF, F_SCN_CREATE_INST)(scene, WR_PTR(wi, I_TPL), cd, -1);
        if (!g) return;
        WR_U32(g, I_FLAGS) |= 0x10u;
        ((PtrF)(*(void ***)lvl)[0x2C / 4])(lvl, g);
        if (void *shd = GV(void *, 0x00994550)) FN(PtrF, 0x00517580)(shd, g);
        g_body.gun = g;
        g_body.color = 0;
    }
    const uint8_t *q = seq_of(in, WR_I32(in, I_SEQ));
    const char *n = q ? (const char *)q : "", *s = strstr(n, "_SEQ_");
    if (s) n = s + 5;
    bool aims = true;                                            
    for (const char *x : { "DEATH", "SWIM", "DROWN", "GET_POWER" }) if (!strncmp(n, x, strlen(x))) aims = false;
    g_body.w += (aims ? 6.0f : -6.0f) * dt;
    g_body.w = g_body.w < 0 ? 0 : g_body.w > 1 ? 1 : g_body.w;
    const M4 C = flip(2);
    IntF validate = FN(IntF, 0x004CD830);
    validate(in, 4);
    M4 gun = load((float *)(wi + I_MATR)), hi, up;
    if (!inverse(load(g_body.hr), hi)) return;
    M4 grip = mul(mul(mul(flip(0), gun), hi), C);                
    const float *z = gun.m[2];
    float h = sqrtf(z[0] * z[0] + z[2] * z[2]);
    if (g_body.w > 0 && h > len3(z) * 0.2f && inverse(load(g_body.up), up)) {
        float nx = z[2] / h, nz = -z[0] / h;                     
        M4 m = flip(-1);
        m.m[0][0] -= 2 * nx * nx; m.m[2][2] -= 2 * nz * nz;
        m.m[0][2] = m.m[2][0] = -2 * nx * nz;
        const float *ra = (float *)((uint8_t *)g_body.bone[0].r - O_LOCAL + O_LTM);
        M4 arm = mul(mul(mul(C, load(ra)), m), up);
        memcpy(arm.m[3], g_body.bone[0].l + 12, 16);             
        for (int i = 0; i < g_body.n; ++i) {
            *g_body.bone[i].st &= ~0x1000u;                      
            ease(g_body.bone[i].l, i ? mul(mul(C, load(g_body.bone[i].r)), C) : arm, g_body.w);
        }
        FN(IntF, F_ANIM_INVALIDATE)(in, 4);
        validate(in, 4);
    }
    M4 lg = mul(grip, load(g_body.hl));
    memcpy((uint8_t *)g_body.gun + I_MATR, &lg, 64);
    uint8_t *k0 = (uint8_t *)WR_PTR(WR_PTR(wi, I_ROOT), 0x38), *k1 = (uint8_t *)WR_PTR(WR_PTR(g_body.gun, I_ROOT), 0x38);
    if (k0 && k1) memcpy(k1 + O_LOCAL, k0 + O_LOCAL, 64);         
    const uint32_t same = 0x2100003u;                            
    WR_U32(g_body.gun, I_FLAGS) = (WR_U32(g_body.gun, I_FLAGS) & ~same) | (WR_U32(wi, I_FLAGS) & same) | 0x10u;
    FN(IntF, F_ANIM_INVALIDATE)(g_body.gun, 0xC4);
    copy_light(wi, g_body.gun, g_body.color);
}

static float g_bodyDt;
static void __fastcall hk_body(void *e, void *)                  
{
    o_body(e);
    void *pl = g_api->Player();
    if (pl && e == WR_PTR(pl, OFS_PLR_BODY) && hand_live()) body_frame(g_bodyDt);
}





static int g_strays;
void engine_level_end()
{
    if (g_hand.inst) hand_drop();
    body_drop();
    void *scene = GV(void *, G_SCENE);
    if (!scene) return;
    typedef void *(WR_THISCALL *NextF)(void *, void *);
    NextF next = FN(NextF, 0x004E6E20);
    std::vector<void *> v;
    for (void *i = next(scene, nullptr); i && v.size() < 4096; i = next(scene, i))
        if (!WR_PTR(i, I_ENT) && !(WR_U32(i, I_FLAGS) & 0x10000u)) v.push_back(i);
    for (void *i : v) inst_free(i);
    g_strays = 20;
}
static void strays()                                             
{
    if (!g_strays || --g_strays) return;
    std::vector<void *> v;
    for (void *e = g_api->EntNext(nullptr); e; e = g_api->EntNext(e)) {
        const char *c = g_api->EntClassName(e);
        void *in = winst(e);
        const char *t = in ? (const char *)WR_PTR(in, I_TPLNAME) : nullptr;
        if (c && t && !strncmp(c, "pwp_", 4) && !_strnicmp(t, "wr_", 3)) v.push_back(e);
    }
    for (void *e : v) FN(void (WR_THISCALL *)(void *, void *, int, void *), 0x004D0410)((void *)(uintptr_t)G_MSG_SYSTEM, e, 2, nullptr);
    if (!v.empty()) SAY("%d leftover hand models taken away", (int)v.size());
}

NATIVE(wr_hand_model)                       
{
    std::string t = amx_string(amx, P(1));
    if (t.empty()) { hand_drop(); body_drop(); return 1; }
    if (!hands_ready()) return 0;
    ents_hooks();
    int wi = NUMPARAMS >= 2 && P(2) >= 0 ? (int)P(2) : WR_I32(g_api->Player(), OFS_PLR_CUR_WPN);
    void *scene = GV(void *, G_SCENE), *lvl = GV(void *, G_SYS_LEVEL);
    uint8_t *wi_ = winst(weapon(wi));
    if (!scene || !lvl || !wi_) return 0;
    hand_drop();
    char nm[128];
    lstrcpynA(nm, t.c_str(), sizeof nm);
    void *tpl = FN(FindTplF, F_LVL_FIND_TPL)(lvl, nm);
    if (!tpl) { SAY("wr_hand_model: no model \"%s\"", nm); return 0; }
    uint8_t cd[0x200] = {};
    FN(VoidF, F_ANIM_CREATE_DATA)(cd);
    memcpy(cd + 0x12, wi_ + I_MATR, 64);
    void *in = FN(CreateF, F_SCN_CREATE_INST)(scene, tpl, cd, -1);
    if (!in) return 0;
    WR_U32(in, I_FLAGS) |= 0x10u;                                
    ((PtrF)(*(void ***)lvl)[0x2C / 4])(lvl, in);
    if (void *shd = GV(void *, 0x00994550)) FN(PtrF, 0x00517580)(shd, in);
    WR_U32(in, I_FLAGS) |= 0x11u;                                
    FN(IntF, 0x004CC190)(WR_PTR(in, I_ROOT), 0x1000000);
    g_hand = {};
    g_hand.inst = in;
    g_hand.root = WR_PTR(in, I_ROOT);
    g_hand.owner = plugin_of(amx);
    g_hand.weapon = wi;
    for (int i = 0; i < 16; ++i) {                               
        uint8_t *q = seq_of(wi_, i);
        g_hand.map[i] = -1;
        if (!q) break;
        const char *s = strstr((const char *)q, "_SEQ_");
        std::string n = s ? s + 5 : (const char *)q;
        int k = seq_named(in, n);
        if (k < 0) k = seq_named(in, n.compare(0, 8, "TAKE_OFF") ? n.find("RECHARGE") != std::string::npos ? "RECHARGE" : "IDLE" : "TAKE_OFF");
        g_hand.map[i] = k < 0 ? 0 : k;
        g_hand.nmap = i + 1;
    }
    return 1;
}
NATIVE(wr_has_hand_model) { return hand_live(); }

static float at_of(void *inst, int s, float frac) { float l = seq_len(inst, s); return l * (frac < 0 ? 0 : frac > 0.999f ? 0.999f : frac); }
NATIVE(wr_hand_pose)                        
{
    if (!g_handsOk) return 0;
    std::string q = amx_string(amx, P(2));
    if (P(1)) {
        if (!hand_live()) return 0;
        int s = seq_named(g_hand.inst, q);
        if (s < 0) return 0;
        VoidF stop = FN(VoidF, 0x004D16E0);
        stop(g_hand.inst);
        FN(SeqF, 0x004D13A0)(g_hand.inst, s, at_of(g_hand.inst, s, c2f(P(3))));
        return 1;
    }
    uint8_t *in = winst(weapon(-1));
    int s = in ? seq_named(in, q) : -1;
    if (s < 0) return 0;
    float t = at_of(in, s, c2f(P(3)));
    FN(BlendF, 0x004D1690)(in, s, t, s, t, 0.0f);                
    FN(IntF, F_ANIM_INVALIDATE)(in, 0x18);
    g_posed = true;
    return 1;
}
NATIVE(wr_hand_fire)  { g_fire = P(1) ? 1 : 0; return hands_ready(); }   
NATIVE(wr_hand_fired) { return g_fired; }
NATIVE(wr_muzzle)                           
{
    void *w = weapon(-1);
    if (!w || !hands_ready() || !WR_PTR(w, W_TIP)) return 0;
    WRML_V3 o, d;
    hk_tip(w, nullptr, &o, &d);
    memcpy(amx_Address(amx, P(1)), &o, 12);
    memcpy(amx_Address(amx, P(2)), &d, 12);
    return 1;
}
NATIVE(wr_get_bullet)                       
{
    memcpy(amx_Address(amx, P(1)), &g_bfrom, 12);
    memcpy(amx_Address(amx, P(2)), &g_bto, 12);
    return 1;
}

void *model_inst(int h);                    
NATIVE(wr_model_aim)                        
{
    WRML_V3 o, z;
    memcpy(&o, amx_Address(amx, P(2)), 12);
    memcpy(&z, amx_Address(amx, P(3)), 12);
    if (!g_api->ModelMove((int)P(1), &o, &z)) return 0;          
    uint8_t *in = (uint8_t *)model_inst((int)P(1));
    float l = sqrtf(z.x * z.x + z.y * z.y + z.z * z.z);
    if (!in || l < 1e-6f) return 1;
    z.x /= l; z.y /= l; z.z /= l;
    float *r = (float *)(in + I_MATR);                           
    WRML_V3 x = { r[0], r[1], r[2] };
    float dz = x.x * z.x + x.y * z.y + x.z * z.z;
    x.x -= z.x * dz; x.y -= z.y * dz; x.z -= z.z * dz;
    l = sqrtf(x.x * x.x + x.y * x.y + x.z * x.z);
    if (!(l > 0.1f)) {                                           
        x.x = 1 - z.x * z.x; x.y = -z.y * z.x; x.z = -z.z * z.x;
        l = sqrtf(x.x * x.x + x.y * x.y + x.z * x.z);
    }
    x.x /= l; x.y /= l; x.z /= l;
    WRML_V3 y = { z.y * x.z - z.z * x.y, z.z * x.x - z.x * x.z, z.x * x.y - z.y * x.x };
    if (y.y < 0) { x.x = -x.x; x.y = -x.y; x.z = -x.z; y.x = -y.x; y.y = -y.y; y.z = -y.z; }
    r[0] = x.x; r[1] = x.y; r[2] = x.z;
    r[4] = y.x; r[5] = y.y; r[6] = y.z;
    r[8] = z.x; r[9] = z.y; r[10] = z.z;
    FN(IntF, F_ANIM_INVALIDATE)(in, 0xC4);
    return 1;
}
NATIVE(wr_weapon_state)                     
{
    uint8_t *in = winst(weapon(-1));
    if (!in) return -1;
    int s = WR_I32(in, I_SEQ);
    float l = seq_len(in, s);
    if (NUMPARAMS >= 1) if (cell *o = amx_Address(amx, P(1))) *o = f2c(l > 0 ? WR_F32(in, I_TIME) / l : 0.0f);
    return s;
}
NATIVE(wr_weapon_speed) { g_speed = c2f(P(1)); g_wantSpeed = 1; return g_handsOk; }   
NATIVE(wr_weapon_still)                     
{
    if (P(1) < 0 || P(1) > 10 || !g_handsOk) return 0;
    g_still[P(1)].on = P(2) ? 1 : 0;
    return 1;
}

static void still_frame()
{
    for (int i = 0; i < 11; ++i) {
        Still &s = g_still[i];
        if (!s.on && !s.seq) continue;
        uint8_t *in = winst(weapon(i)), *q = in ? seq_of(in, 1) : nullptr;
        if (!q || WR_I32(q, 0x80) == 2) continue;
        if (s.on && s.seq != q) { s.seq = q; s.was = WR_F32(q, 0x4C); WR_F32(q, 0x4C) = 0; }
        else if (!s.on && s.seq) { if (s.seq == q) WR_F32(q, 0x4C) = s.was; s.seq = nullptr; }
    }
}

void engine_frame_pre()
{
    if (!g_handsOk) return;
    uint8_t *in = winst(weapon(-1));
    if (g_posed && in) FN(VoidF, 0x004D16E0)(in);                
    g_posed = false;
    still_frame();
    void *w = weapon(-1);
    if (g_speedOn && (g_speedOn != w || g_speed <= 0)) { if (g_speedOn == w) WR_F32(w, W_SPEED) = 1.0f; g_speedOn = nullptr; }
    if (w && g_speed > 0) { WR_F32(w, W_SPEED) = g_speed; g_speedOn = w; }
}

void engine_frame_post(float worldDt)
{
    static bool bul;
    if (!bul && g_handsOk && any_plugin_has(FWD_BULLET)) { bul = true; hands_ready(); }
    strays();
    if (!hand_live()) { if (g_body.gun) body_drop(); return; }
    g_bodyDt = worldDt;
    void *w = weapon(g_hand.weapon), *h = g_hand.inst;
    uint8_t *in = winst(w);
    bool shown = w == weapon(-1) && !(WR_U32(in, I_FLAGS) & 1u);
    if (!shown) { WR_U32(h, I_FLAGS) |= 1u; return; }
    WR_U32(h, I_FLAGS) &= ~1u;
    memcpy((uint8_t *)h + I_MATR, in + I_MATR, 64);
    FN(IntF, F_ANIM_INVALIDATE)(h, 0xC4);
    int s = WR_I32(in, I_SEQ);
    if (s >= 0 && s < g_hand.nmap) {
        int k = g_hand.map[s];
        float l = seq_len(in, s), fr = l > 0 ? WR_F32(in, I_TIME) / l : 0;
        if (s == 1 && g_still[g_hand.weapon].on) fr = 0;
        FN(VoidF, 0x004D16E0)(h);
        FN(SeqF, 0x004D13A0)(h, k, at_of(h, k, fr));
        if (WR_U32(in, I_FLAGS) & 0x200u) {                      
            int a = WR_I32(in, I_BLEND), b = WR_I32(in, I_BLEND + 4);
            if (a >= 0 && a < g_hand.nmap && b >= 0 && b < g_hand.nmap) {
                float la = seq_len(in, a), lb = seq_len(in, b), fa = la > 0 ? WR_F32(in, I_BLEND + 8) / la : 0, fb = lb > 0 ? WR_F32(in, I_BLEND + 12) / lb : 0;
                if (g_still[g_hand.weapon].on) { if (a == 1) fa = 0; if (b == 1) fb = 0; }
                a = g_hand.map[a]; b = g_hand.map[b];
                FN(BlendF, 0x004D1690)(h, a, at_of(h, a, fa), b, at_of(h, b, fb), WR_F32(in, 0x48));
            }
        }
    }
    copy_light(in, h, g_hand.color);
}

void engine_level_reset()                   
{
    g_hand = {};
    g_body = {};
    g_fire = g_fired = 0;
    g_posed = false;
    g_speed = 0;
    g_speedOn = nullptr;
    for (Still &s : g_still) s.seq = nullptr;
}

void engine_remove_plugin(Plugin *p)
{
    drop_listeners(p, 0, -1);
    std::vector<int> mine;
    for (auto &x : g_patch) if (x.second.p == p) mine.push_back(x.first);
    for (size_t i = mine.size(); i-- > 0;) unpatch(mine[i]);
    if (g_hand.inst && g_hand.owner == p) { hand_drop(); body_drop(); g_speed = 0; }
}


static bool has(const std::string &a, const char *b)
{
    std::string x = a, y = b;
    for (char &c : x) c = (char)tolower(c);
    for (char &c : y) c = (char)tolower(c);
    return x.find(y) != std::string::npos;
}
static void c_hand(int, const char **, const char *, void *)
{
    void *w = weapon(-1);
    uint8_t *in = winst(w), *h = (uint8_t *)g_hand.inst;
    for (uint8_t *p : { in, h }) {
        if (!p) { SAY("hand: none"); continue; }
        float *r = (float *)(p + I_MATR);
        void *root = WR_PTR(p, I_ROOT);
        SAY("%s: %p flags %X seq %d time %.2f at %.2f %.2f %.2f colour %X, root %p: %08X %08X %08X", p == h ? "left" : "right", p, WR_U32(p, I_FLAGS), WR_I32(p, I_SEQ),
            WR_F32(p, I_TIME), r[12], r[13], r[14], g_hand.color, root, root ? WR_U32(root, 0) : 0, root ? WR_U32(root, 4) : 0, root ? WR_U32(root, 8) : 0);
    }
}static void c_files(int argc, const char **argv, const char *args, void *)
{
    std::map<std::string, int> f;
    for (auto &x : g_func) ++f[x.second.file];
    std::string line;
    int n = 0;
    for (auto &x : f) {
        if (argc > 1 && !has(x.first, argv[1])) continue;
        line += x.first + " (" + std::to_string(x.second) + ")  ";
        if (++n % 6 == 0) { g_api->ConPrint("%s", line.c_str()); line.clear(); }
    }
    if (!line.empty()) g_api->ConPrint("%s", line.c_str());
    g_api->ConPrint("%d C++ files; wr_find <file or part of a name> lists functions", n);
}
static void c_find(int argc, const char **argv, const char *args, void *)
{
    if (argc < 2) { g_api->ConPrint("usage: wr_find <file, or part of a function, field or global name>"); return; }
    int n = 0;
    for (auto &x : g_func)
        if ((has(x.first, argv[1]) || !_stricmp(x.second.file.c_str(), argv[1])) && ++n <= 40)
            g_api->ConPrint("  %s  (%s.cpp, %d arguments)%s", x.first.c_str(), x.second.file.c_str(),
                            (x.second.conv == 't' ? 1 : 0) + (x.second.args > 0 ? x.second.args : 0), x.second.steal && x.second.args >= 0 ? "" : "  no hook");
    for (auto &x : g_field) if (has(x.first, argv[1]) && ++n <= 40) g_api->ConPrint("  %s  +0x%X  %s", x.first.c_str(), x.second.ofs, x.second.type.c_str());
    for (auto &x : g_global) if (has(x.first, argv[1]) && ++n <= 40) g_api->ConPrint("  %s  %08X  %s", x.first.c_str(), x.second.ofs, x.second.type.c_str());
    if (n > 40) g_api->ConPrint("  ... and %d more", n - 40);
    if (!n) g_api->ConPrint("  nothing");
}
static void c_watch(int argc, const char **argv, const char *args, void *)
{
    if (argc < 2) {
        for (Hook *h : g_hooks) g_api->ConPrint("  %s%s%s", h->f.name.c_str(), h->watch ? "  watched" : "", h->to.empty() ? "" : "  hooked by a plugin");
        g_api->ConPrint("usage: wr_watch <function> - print its calls (again: stop)");
        return;
    }
    const Func *f = find_func(argv[1]);
    if (!f) { g_api->ConPrint("the game has no function \"%s\"; try wr_find", argv[1]); return; }
    const char *why = "";
    Hook *h = hook_on(*f, &why);
    if (!h) { g_api->ConPrint("%s: %s", argv[1], why); return; }
    h->watch = !h->watch;
    h->calls = 0;
    g_api->ConPrint("%s: %s", argv[1], h->watch ? "watching" : "no longer watched");
}

void floorlight_init(const WRML_API *api);



static void fix_quit_timer()
{
    static const uint8_t old[24] = { 0xC7,0x06,0x00,0x4E,0x60,0x00, 0x8B,0xC6,0x5E,0xC3, 0x33,0xC0,0x5E,0xC3,
                                     0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90,0x90 };
    static const uint8_t now[18] = { 0xC7,0x06,0x00,0x4E,0x60,0x00, 0x83,0x66,0x70,0x00, 0x8B,0xC6,0x5E,0xC3,
                                     0x33,0xC0,0x5E,0xC3 };
    uint8_t *p = (uint8_t *)0x0048F788, *je = (uint8_t *)0x0048F77F;
    if (memcmp(p, old, sizeof old) || je[0] != 0x74 || je[1] != 0x11) return;
    DWORD o;
    if (!VirtualProtect(je, 0x21, PAGE_EXECUTE_READWRITE, &o)) return;
    memcpy(p, now, sizeof now);
    je[1] = 0x15;
    VirtualProtect(je, 0x21, o, &o);
    FlushInstructionCache(GetCurrentProcess(), je, 0x21);
    g_api->Log("wramx", "fixed: the game's hidden quit picture could end the game by itself");
}
void engine_init()
{
    fix_quit_timer();
    load_names();
    floorlight_init(g_api);
    static const uint8_t seq[] = { 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x0C }, blend[] = { 0x8B, 0x44, 0x24, 0x04, 0x83, 0xF8, 0xFF };
    g_handsOk = !IsBadReadPtr((void *)0x00544050, 16) && !memcmp((void *)0x004D13A0, seq, 6) && !memcmp((void *)0x004D1690, blend, 7);
    g_api->RegisterCommand("wr_hand", c_hand, nullptr, "wr_hand - the models in both hands");
    g_api->RegisterCommand("wr_files", c_files, nullptr, "wr_files [part] - the game's C++ files");
    g_api->RegisterCommand("wr_find", c_find, nullptr, "wr_find <file or part of a name> - the game's functions, fields and globals");
    g_api->RegisterCommand("wr_watch", c_watch, nullptr, "wr_watch <function> - print each call of a game function");
}

static const AMX_NATIVE_INFO LIST[] = {
    {"wr_func", n_wr_func}, {"wr_field", n_wr_field}, {"wr_global", n_wr_global},
    {"wr_mem_ok", n_wr_mem_ok}, {"wr_mem_get", n_wr_mem_get}, {"wr_mem_get_f", n_wr_mem_get}, {"wr_mem_set", n_wr_mem_set},
    {"wr_mem_get_str", n_wr_mem_get_str}, {"wr_cstr", n_wr_cstr}, {"wr_ptr", n_wr_ptr},
    {"wr_mem_patch", n_wr_mem_patch}, {"wr_mem_unpatch", n_wr_mem_unpatch},
    {"wr_call", n_wr_call}, {"wr_call_f", n_wr_call_f},
    {"wr_hook", n_wr_hook}, {"wr_hook_at", n_wr_hook_at}, {"wr_unhook", n_wr_unhook},
    {"wr_hook_arg", n_wr_hook_arg}, {"wr_hook_arg_f", n_wr_hook_arg}, {"wr_hook_set_arg", n_wr_hook_set_arg},
    {"wr_hook_orig", n_wr_hook_orig}, {"wr_hook_orig_f", n_wr_hook_orig_f},
    {"wr_hook_return", n_wr_hook_return}, {"wr_hook_return_f", n_wr_hook_return_f},
    {"wr_tip", n_wr_tip},
    {"wr_hand_model", n_wr_hand_model}, {"wr_has_hand_model", n_wr_has_hand_model}, {"wr_hand_pose", n_wr_hand_pose},
    {"wr_hand_fire", n_wr_hand_fire}, {"wr_hand_fired", n_wr_hand_fired}, {"wr_muzzle", n_wr_muzzle},
    {"wr_get_bullet", n_wr_get_bullet}, {"wr_weapon_state", n_wr_weapon_state}, {"wr_weapon_speed", n_wr_weapon_speed},
    {"wr_weapon_still", n_wr_weapon_still}, {"wr_model_aim", n_wr_model_aim},
    {nullptr, nullptr},
};
int register_engine_natives(AMX *amx) { return amx_Register(amx, LIST, -1); }
