#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <map>
#include "wrml.h"

static const WRML_API *A;
#define LOG(...) A->Log("floorlight", __VA_ARGS__)

struct INFO { uint32_t flags; void *inst; int objId, faceId; float point[3]; float dist; };
struct REFINE { const void *vtbl; uint32_t mode, query; void *exclude; };
struct COLOR { float r, g, b, a; };

static void **const g_scene = (void **)0x0098E81C;
typedef int (__thiscall *CreateInst_t)(void *, void *, void *, int);
typedef REFINE *(__thiscall *Refine_t)(REFINE *, int, void *);
typedef int (__thiscall *FloorPlace_t)(void *, WRML_V3 *, float, WRML_V3 *, float, float, int, REFINE *, INFO *);
typedef uint32_t (__fastcall *Envir_t)(INFO *, COLOR *, COLOR *);
typedef void (__thiscall *SetColor_t)(void *, uint32_t, int, int);
typedef int (__thiscall *GetInt_t)(void *, const char *, const char *, int *);
static const Refine_t     f_refine = (Refine_t)0x0040C520;
static const FloorPlace_t f_floor  = (FloorPlace_t)0x004DF2B0;
static const Envir_t      f_envir  = (Envir_t)0x005130E0;
static const SetColor_t   f_color  = (SetColor_t)0x004CBDC0;
static const GetInt_t     f_getint = (GetInt_t)0x004CE9B0;

static CreateInst_t n_create;
static int s_watch;
static void *s_made;

static int __fastcall hk_create(void *scene, void *, void *tpl, void *cd, int objId)
{
    int r = n_create(scene, tpl, cd, objId);
    if (s_watch && r) s_made = (void *)(intptr_t)r;
    return r;
}

struct LIT { void *inst; DWORD next; uint32_t color; };
static std::map<int, LIT> g_lit;
static std::map<int, void *> g_inst;
void *model_inst(int h) { std::map<int, void *>::iterator i = g_inst.find(h); return i == g_inst.end() ? 0 : i->second; }

static void light(LIT &m, const WRML_V3 *pos)
{
    void *root = *(void **)((char *)m.inst + 0x10);
    if (!*g_scene || !root) return;
    INFO ci;
    REFINE ref;
    COLOR col, dyn;
    WRML_V3 p = *pos, out;
    memset(&ci, 0, sizeof ci);
    memset(&col, 0, sizeof col);
    memset(&dyn, 0, sizeof dyn);
    f_refine(&ref, 2, m.inst);
    if (!f_floor(*g_scene, &p, 50.0f, &out, 0.5f, 0.0f, 0, &ref, &ci)) return;
    uint32_t c = f_envir(&ci, &col, &dyn) | 0xFF000000u;
    if (c == m.color) return;
    m.color = c;
    f_color(root, c, 2, 8);
}

static int (*o_create)(const char *, const WRML_V3 *, const WRML_V3 *);
static int (*o_move)(int, const WRML_V3 *, const WRML_V3 *);
static int (*o_remove)(int);

static int my_create(const char *tpl, const WRML_V3 *pos, const WRML_V3 *dir)
{
    s_watch = 1;
    s_made = 0;
    int h = o_create(tpl, pos, dir);
    s_watch = 0;
    if (!h) return 0;
    g_lit.erase(h);
    if (s_made) g_inst[h] = s_made; else g_inst.erase(h);
    int on = 0;
    if (s_made && f_getint(s_made, "LIGHTING", "floorLight", &on) && on) {
        LIT m = { s_made, GetTickCount() + 200, 0 };
        light(m, pos);
        g_lit[h] = m;
        if (A->CvarGetFloat(A->CvarFind("model_light_log")) > 0.0f)
            LOG("%s (%d) at %.2f %.2f %.2f: light %06X", tpl, h, pos->x, pos->y, pos->z, (unsigned)(m.color & 0xFFFFFF));
    }
    return h;
}

static int my_move(int h, const WRML_V3 *pos, const WRML_V3 *dir)
{
    int r = o_move(h, pos, dir);
    if (!r) g_inst.erase(h);
    std::map<int, LIT>::iterator i = g_lit.find(h);
    if (i == g_lit.end()) return r;
    if (!r) { g_lit.erase(i); return r; }
    DWORD now = GetTickCount();
    if ((int)(now - i->second.next) >= 0) {
        i->second.next = now + 200;
        light(i->second, pos);
    }
    return r;
}

static int my_remove(int h)
{
    g_lit.erase(h);
    g_inst.erase(h);
    return o_remove(h);
}

void floorlight_init(const WRML_API *api)
{
    A = api;
    static const uint8_t create[7] = { 0x8B, 0x54, 0x24, 0x0C, 0x83, 0xEC, 0x08 };
    static const uint8_t envir[7]  = { 0x83, 0xEC, 0x30, 0x53, 0x55, 0x56, 0x57 };
    static const uint8_t color[7]  = { 0x83, 0xEC, 0x10, 0x53, 0x55, 0x56, 0x57 };
    if (memcmp((void *)0x005130E0, envir, 7) || memcmp((void *)0x004CBDC0, color, 7) ||
        !A->Detour(0x004E6620, create, 7, 0, (void *)hk_create, (void **)&n_create)) {
        LOG("off: not Will Rock 1.2, or modellight.dll does it");
        return;
    }
    A->CvarRegister("model_light_log", "0", 0, "log the light every model gets");
    WRML_API *w = (WRML_API *)api;
    o_create = w->ModelCreate; w->ModelCreate = my_create;
    o_move = w->ModelMove;     w->ModelMove = my_move;
    o_remove = w->ModelRemove; w->ModelRemove = my_remove;
    LOG("ready: models with [LIGHTING] floorLight = 1 are lit by the floor under them");
}
