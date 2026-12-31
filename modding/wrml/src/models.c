#include "wrml_internal.h"
#include <math.h>
#include <string.h>

#define GV(T, a) (*(T *)(uintptr_t)(a))
#define MAX_MODELS 64

typedef void *(WR_THISCALL *FindTplFn)(void *lvl, const char *name);
typedef void *(WR_THISCALL *CreateInstFn)(void *scene, void *tpl, void *cd, int);
typedef void  (WR_THISCALL *DestroyInstFn)(void *scene, void *inst);

void *(WR_THISCALL *wrml_create_inst)(void *scene, void *tpl, void *cd, int) =
    (void *(WR_THISCALL *)(void *, void *, void *, int))(uintptr_t)F_SCN_CREATE_INST;
typedef void  (WR_THISCALL *CtorFn)(void *);
typedef void  (WR_THISCALL *LcsFn)(void *, const WRML_V3 *, const WRML_V3 *);
typedef void  (WR_THISCALL *InvalidateFn)(void *, int);
typedef void  (WR_THISCALL *GetPosFn)(void *, WRML_V3 *);

typedef struct {
    int      used, gen;
    void    *inst, *scene;
    void    *ent;
    float    spin, angle;
    float    linger;
    WRML_V3  pos, dir;
    int      hasPos;
} Model;

static Model g_models[MAX_MODELS];

typedef void (WR_THISCALL *InstNotifyFn)(void *lvl, void *inst);
static void inst_notify(void *inst, int load)
{
    void *lvl = GV(void *, G_SYS_LEVEL);
    if (!lvl || !inst || !(GV(uint32_t, G_APPSTATE) & 0x40000u)) return;
    ((InstNotifyFn)((*(void ***)lvl)[load ? 0x2C / 4 : 0x34 / 4]))(lvl, inst);

    void *shd = GV(void *, 0x0094DCCCu);
    if (load && shd) ((InstNotifyFn)(uintptr_t)0x005021D0u)(shd, inst);
}
static void destroy_inst(Model *m)
{
    inst_notify(m->inst, 0);
    ((DestroyInstFn)(uintptr_t)F_SCN_DESTROY_INST)(m->scene, m->inst);
    m->used = 0;
}

static void *scene_now(void) { return GV(void *, G_SCENE); }

static int norm(WRML_V3 *v)
{
    float l = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    if (l < 1e-6f) return 0;
    v->x /= l; v->y /= l; v->z /= l;
    return 1;
}

static void place(void *inst, const WRML_V3 *pos, const WRML_V3 *dir)
{
    WRML_V3 d = *dir;
    if (!norm(&d)) { d.x = 0; d.y = 0; d.z = 1; }
    ((LcsFn)(uintptr_t)F_MATR_LCS2WCS_VZ)((uint8_t *)inst + 0x60, pos, &d);
    ((InvalidateFn)(uintptr_t)F_ANIM_INVALIDATE)(inst, 0xC4);
}

static Model *get(int h)
{
    int i = (h & 0xFFFF) - 1, gen = (h >> 16) & 0x7FFF;
    if (i < 0 || i >= MAX_MODELS) return NULL;
    Model *m = &g_models[i];
    if (!m->used || m->gen != gen) return NULL;
    if (m->scene != scene_now()) { m->used = 0; return NULL; }
    return m;
}

#ifdef WRML_SELFTEST
void *(*wrml_st_find_tpl)(const char *name);
#endif

void *wrml_find_tpl(const char *name)
{
#ifdef WRML_SELFTEST
    if (wrml_st_find_tpl) return wrml_st_find_tpl(name);
#endif
    void *lvl = GV(void *, G_SYS_LEVEL);
    if (!lvl || !name || !*name) return NULL;
    char buf[128];
    strncpy(buf, name, sizeof buf - 1);
    buf[sizeof buf - 1] = 0;
    return ((FindTplFn)(uintptr_t)F_LVL_FIND_TPL)(lvl, buf);
}

int wrml_model_create(const char *tpl, const WRML_V3 *pos, const WRML_V3 *dir)
{
    void *scene = scene_now();
    if (!scene || !pos || !dir) return 0;
    void *t = wrml_find_tpl(tpl);
    if (!t) { wrml_log("wrml", "ModelCreate: template \"%s\" not found", tpl ? tpl : ""); return 0; }
    int i;
    for (i = 0; i < MAX_MODELS && g_models[i].used && g_models[i].scene == scene; ++i) {}
    if (i == MAX_MODELS) { wrml_log("wrml", "ModelCreate: %d models already exist", MAX_MODELS); return 0; }

    uint8_t cd[0x200];
    memset(cd, 0, sizeof cd);
    ((CtorFn)(uintptr_t)F_ANIM_CREATE_DATA)(cd);
    WRML_V3 d = *dir;
    if (!norm(&d)) { d.x = 0; d.y = 0; d.z = 1; }
    ((LcsFn)(uintptr_t)F_MATR_LCS2WCS_VZ)(cd + 0x12, pos, &d);
    void *inst = wrml_create_inst(scene, t, cd, -1);
    if (!inst) { wrml_log("wrml", "ModelCreate: CreateInst(\"%s\") failed", tpl); return 0; }

    *(uint32_t *)((uint8_t *)inst + 4) |= 0x10u;
    inst_notify(inst, 1);
    *(uint32_t *)((uint8_t *)inst + 4) |= 0x10u;

    Model *m = &g_models[i];
    int gen = (m->gen + 1) & 0x7FFF;
    if (!gen) gen = 1;
    memset(m, 0, sizeof *m);
    m->used = 1; m->gen = gen; m->inst = inst; m->scene = scene;
    m->pos = *pos; m->dir = d; m->hasPos = 1;
    return (gen << 16) | (i + 1);
}

int wrml_model_move(int h, const WRML_V3 *pos, const WRML_V3 *dir)
{
    Model *m = get(h);
    if (!m || !pos || !dir) return 0;
    m->pos = *pos; m->dir = *dir;
    place(m->inst, pos, dir);
    return 1;
}

int wrml_model_remove(int h)
{
    Model *m = get(h);
    if (!m) return 0;
    destroy_inst(m);
    return 1;
}

int wrml_model_attach(int h, void *ent, float spin, float linger)
{
    Model *m = get(h);
    if (!m) return 0;
    m->ent = ent; m->spin = spin; m->linger = linger; m->angle = 0;
    return 1;
}

int wrml_ent_set_hidden(void *ent, int hide)
{
    if (!wrml_ent_valid(ent)) return 0;
    uint8_t *inst = (uint8_t *)WR_PTR(ent, OFS_ENT_ANIM);
    if (!inst) return 0;
    if (hide) *(uint32_t *)(inst + 4) |= 1u;
    else      *(uint32_t *)(inst + 4) &= ~1u;
    return 1;
}

void wrml_models_frame(float dt)
{
    void *scene = scene_now();
    wrml_ent_invalidate();
    for (int i = 0; i < MAX_MODELS; ++i) {
        Model *m = &g_models[i];
        if (!m->used) continue;
        if (m->scene != scene) { m->used = 0; continue; }
        if (!m->ent) continue;
        if (wrml_ent_valid(m->ent)) {
            WRML_V3 p;
            void *inst = WR_PTR(m->ent, OFS_ENT_ANIM);
            if (!inst) continue;
            ((GetPosFn)(uintptr_t)F_ANIM_GET_POS)(inst, &p);
            WRML_V3 v = { p.x - m->pos.x, p.y - m->pos.y, p.z - m->pos.z };
            if (m->hasPos && norm(&v)) m->dir = v;
            m->pos = p; m->hasPos = 1;
            m->angle += m->spin * dt;

            WRML_V3 f = m->dir, up = { 0, 1, 0 };
            WRML_V3 r = { f.y * up.z - f.z * up.y, f.z * up.x - f.x * up.z, f.x * up.y - f.y * up.x };
            if (!norm(&r)) { r.x = 1; r.y = 0; r.z = 0; }
            WRML_V3 u = { r.y * f.z - r.z * f.y, r.z * f.x - r.x * f.z, r.x * f.y - r.y * f.x };
            float c = cosf(m->angle), s = sinf(m->angle);
            WRML_V3 z = { f.x * c + u.x * s, f.y * c + u.y * s, f.z * c + u.z * s };
            place(m->inst, &p, &z);
        } else {
            m->ent = NULL;
            if (m->linger <= 0.0f) destroy_inst(m);
        }
    }

    for (int i = 0; i < MAX_MODELS; ++i) {
        Model *m = &g_models[i];
        if (!m->used || m->ent || m->linger <= 0.0f || m->scene != scene) continue;
        m->linger -= dt;
        if (m->linger <= 0.0f) destroy_inst(m);
    }
}

void wrml_models_level_reset(void)
{
    for (int i = 0; i < MAX_MODELS; ++i) g_models[i].used = 0;
}

int wrml_models_count(void)
{
    int n = 0;
    for (int i = 0; i < MAX_MODELS; ++i) n += g_models[i].used && g_models[i].scene == scene_now();
    return n;
}
