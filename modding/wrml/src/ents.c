#include "wrml_internal.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define GV(T, a) (*(T *)(uintptr_t)(a))

typedef void *(WR_FASTCALL *NextFn)(void *);
typedef char *(WR_THISCALL *NameFn)(void *);
typedef void  (WR_THISCALL *VecFn)(void *, WRML_V3 *);
typedef void  (WR_THISCALL *CVecFn)(void *, const WRML_V3 *);
typedef void  (WR_THISCALL *DmgCtorFn)(void *, int);
typedef int   (WR_THISCALL *SendFn)(void *, void *, int, void *, void *);

#define MAX_ENTS 4096
static uintptr_t g_ents[MAX_ENTS];
static int g_nents, g_cacheFrame = -1;
extern int wrml_frame_number(void);

void *wrml_ent_next(void *prev)
{
    return ((NextFn)(uintptr_t)F_ENT_FIND_NEXT)(prev);
}

static int cmp_ptr(const void *a, const void *b)
{
    uintptr_t x = *(const uintptr_t *)a, y = *(const uintptr_t *)b;
    return x < y ? -1 : x > y;
}

void wrml_ent_invalidate(void) { g_cacheFrame = -1; }

int wrml_ent_valid(void *e)
{
    if (!e) return 0;
    if (g_cacheFrame != wrml_frame_number()) {
        g_nents = 0;
        for (void *p = wrml_ent_next(NULL); p && g_nents < MAX_ENTS; p = wrml_ent_next(p))
            g_ents[g_nents++] = (uintptr_t)p;
        qsort(g_ents, (size_t)g_nents, sizeof g_ents[0], cmp_ptr);
        g_cacheFrame = wrml_frame_number();
    }
    uintptr_t k = (uintptr_t)e;
    return bsearch(&k, g_ents, (size_t)g_nents, sizeof k, cmp_ptr) != NULL &&
           !(WR_U32(e, OFS_ENT_FLAGS_C) & 4u);
}

const char *wrml_ent_class(void *e)
{
    if (!e) return "";
    void *anim = WR_PTR(e, OFS_ENT_ANIM);
    if (!anim) return "";
    const char *n = ((NameFn)(uintptr_t)F_ANIM_NAME_CLASS)(anim);
    return n ? n : "";
}

uint32_t wrml_ent_tag(void *e) { return e ? WR_U32(e, OFS_ENT_TAG) : 0; }

int wrml_ent_get_pos(void *e, WRML_V3 *out)
{
    void *anim = e ? WR_PTR(e, OFS_ENT_ANIM) : NULL;
    if (!anim || !out) return 0;
    ((VecFn)(uintptr_t)F_ANIM_GET_POS)(anim, out);
    return 1;
}

int wrml_ent_set_pos(void *e, const WRML_V3 *p)
{
    if (!e || !p) return 0;
    if (wrml_ent_tag(e) == 0x244E5043u) {
        ((CVecFn)(uintptr_t)F_NPC_SET_POS_ROOTED)(e, p);
        return 1;
    }
    void *anim = WR_PTR(e, OFS_ENT_ANIM);
    if (!anim) return 0;
    ((CVecFn)(uintptr_t)F_ANIM_SET_POS)(anim, p);
    return 1;
}

int wrml_ent_damage(void *e, float amount, int type, int byPlayer)
{
    if (!e) return 0;
    uint32_t d[4];
    memset(d, 0, sizeof d);
    ((DmgCtorFn)(uintptr_t)F_DMG_CTOR)(d, type);
    void *pl = GV(void *, G_PLAYER);
    ((float *)d)[2] = amount;
    d[3] = (byPlayer && pl) ? WR_U32(pl, OFS_ENT_ID) : 0xFFFFFFFFu;
    ((SendFn)(uintptr_t)F_MSG_SEND)((void *)(uintptr_t)G_MSG_SYSTEM, e, 0x4C5, d,
                                    byPlayer ? pl : NULL);
    return 1;
}

int wrml_npc_kill(void *n, int gib)
{
    if (!wrml_ent_valid(n) || wrml_ent_tag(n) != 0x244E5043u) return 0;
    if (WR_U32(n, OFS_NPC_AIFLAGS) & 0x200000u) return 0;
    WR_U32(n, OFS_NPC_AIFLAGS) &= ~0x800000u;
    const float hp = WR_F32(n, OFS_HEALTH), mx = WR_F32(n, OFS_ENT_MAXHEALTH);
    const float amount = gib ? hp + 3.0f * mx + 1.0f : hp + 1.0f;
    wrml_ent_damage(n, amount, 4, 1);
    if (WR_U32(n, OFS_NPC_AIFLAGS) & 0x200000u) return 1;
    uint32_t d[4];
    memset(d, 0, sizeof d);
    ((DmgCtorFn)(uintptr_t)F_DMG_CTOR)(d, 4);
    void *pl = GV(void *, G_PLAYER);
    ((float *)d)[2] = amount;
    d[3] = pl ? WR_U32(pl, OFS_ENT_ID) : 0xFFFFFFFFu;
    void **vt = (void **)WR_PTR(n, 0);
    if ((uintptr_t)vt < 0x005C0000u || (uintptr_t)vt > 0x00600000u) return 1;
    WR_F32(n, OFS_HEALTH) = gib ? -3.0f * mx : 0.0f;
    ((void (WR_THISCALL *)(void *, void *))vt[35])(n, d);
    wrml_log("wrml", "NpcKill: %s ignored the damage, killed through StartDeath", wrml_ent_class(n));
    return 2;
}

typedef void *(WR_FASTCALL *EntCreateFn)(void *scene, const char *cls, const char *tpl, void *cd, void *init, int);
typedef void  (WR_THISCALL *CtorFn)(void *);
typedef void  (WR_THISCALL *LcsFn)(void *, const WRML_V3 *, const WRML_V3 *);

typedef int (WR_FASTCALL *ClassTplFn)(char *cls, char *out);
int wrml_entity_tpl(const char *cls, const char *want, char *out, size_t n)
{
    char clsbuf[64], tmp[0x80] = "";
    if (!cls || !*cls || !out || n < 2) return 0;
    strncpy(clsbuf, cls, sizeof clsbuf - 1); clsbuf[sizeof clsbuf - 1] = 0;
    if (want && *want)
        strncpy(tmp, want, sizeof tmp - 1);
    else if (!((ClassTplFn)(uintptr_t)F_ENT_CLASS_TPL)(clsbuf, tmp) || !tmp[0])
        strncpy(tmp, clsbuf, sizeof tmp - 1);
    tmp[sizeof tmp - 1] = 0;
    strncpy(out, tmp, n - 1); out[n - 1] = 0;
    void *t = wrml_find_tpl(out);
    if (!t) { wrml_log("wrml", "spawn \"%s\": template \"%s\" not found", cls, out); return 0; }
    if (!WR_PTR(t, 0x88)) { wrml_log("wrml", "spawn \"%s\": template \"%s\" has no model", cls, out); return 0; }
    return 1;
}

void *wrml_spawn_projectile(const char *cls, const char *tpl, const WRML_V3 *origin,
                            const WRML_V3 *dir, float speed, float damage, int byPlayer)
{
    return wrml_spawn_projectile_ex(cls, tpl, origin, dir, speed, damage, byPlayer, 10.0f, 1.5f);
}

void *wrml_spawn_projectile_ex(const char *cls, const char *tpl, const WRML_V3 *origin,
                               const WRML_V3 *dir, float speed, float damage, int byPlayer,
                               float spin, float linger)
{
    void *scene = *(void **)(uintptr_t)G_SCENE;
    if (!scene) { wrml_log("wrml", "SpawnProjectile: no scene"); return NULL; }
    if (!cls || !*cls || !origin || !dir) { wrml_log("wrml", "SpawnProjectile: bad arguments"); return NULL; }
    WRML_V3 d = *dir;
    float len = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    if (len < 1e-6f) { wrml_log("wrml", "SpawnProjectile: zero direction"); return NULL; }
    d.x /= len; d.y /= len; d.z /= len;

    uint8_t buf[0x54 + 0x200];
    memset(buf, 0, sizeof buf);
    uint8_t *init = buf, *cd = buf + 0x54;
    init[0] = 0; init[1] = 0x40;
    *(uint16_t *)(init + 0x02) = 0x51;
    float *v = (float *)(init + 0x04);
    v[0] = v[3] = d.x * speed;
    v[1] = v[4] = d.y * speed;
    v[2] = v[5] = d.z * speed;
    *(float *)(init + 0x1C) = 0.2f;
    *(float *)(init + 0x20) = 25.0f;
    *(int32_t *)(init + 0x24) = 1000;
    *(float *)(init + 0x38) = damage;
    *(float *)(init + 0x3C) = 5.0f;
    *(int32_t *)(init + 0x40) = 6;
    *(int32_t *)(init + 0x44) = 0;
    void *pl = byPlayer ? *(void **)(uintptr_t)G_PLAYER : NULL;
    *(int32_t *)(init + 0x48) = pl ? WR_I32(pl, OFS_ENT_ID) : -1;
    *(float *)(init + 0x4C) = -1.0f;
    init[0x50] = 1;

    ((CtorFn)(uintptr_t)F_ANIM_CREATE_DATA)(cd);
    ((LcsFn)(uintptr_t)F_MATR_LCS2WCS_VZ)(cd + 0x12, origin, &d);

    char clsbuf[64], tplbuf[128];
    strncpy(clsbuf, cls, sizeof clsbuf - 1); clsbuf[sizeof clsbuf - 1] = 0;
    if (!wrml_entity_tpl(clsbuf, NULL, tplbuf, sizeof tplbuf)) return NULL;
    void *e = ((EntCreateFn)(uintptr_t)F_ENT_CREATE)(scene, clsbuf, tplbuf, cd, init, 0);
    if (!e) { wrml_log("wrml", "SpawnProjectile: entCreate(\"%s\") failed", cls); return NULL; }
    wrml_ent_invalidate();
    if (tpl && *tpl) {
        int h = wrml_model_create(tpl, origin, &d);
        if (h) {
            wrml_ent_set_hidden(e, 1);
            wrml_model_attach(h, e, spin, linger);
        } else {
            wrml_log("wrml", "SpawnProjectile: model \"%s\" unavailable, the projectile keeps its own", tpl);
        }
    }
    return e;
}

void *wrml_spawn_entity(const char *cls, const char *tpl, const WRML_V3 *origin, const WRML_V3 *dir)
{
    void *scene = *(void **)(uintptr_t)G_SCENE;
    if (!scene || !cls || !origin) { wrml_log("wrml", "SpawnEntity: no scene or bad arguments"); return NULL; }

    if (!*cls) {
        void *t = tpl && *tpl ? wrml_find_tpl(tpl) : NULL;
        const char *nc = t ? (const char *)t + 0x44 : "";
        if (!*nc) { wrml_log("wrml", "SpawnEntity: template \"%s\" names no class", tpl ? tpl : ""); return NULL; }
        cls = nc;
    }
    WRML_V3 d = dir ? *dir : (WRML_V3){ 0, 0, 1 };
    d.y = 0.0f;
    float len = sqrtf(d.x * d.x + d.z * d.z);
    if (len < 1e-6f) { d.x = 0; d.z = 1; } else { d.x /= len; d.z /= len; }
    uint8_t cd[0x200];
    memset(cd, 0, sizeof cd);
    ((CtorFn)(uintptr_t)F_ANIM_CREATE_DATA)(cd);
    ((LcsFn)(uintptr_t)F_MATR_LCS2WCS_VZ)(cd + 0x12, origin, &d);
    char clsbuf[64], tplbuf[128];
    strncpy(clsbuf, cls, sizeof clsbuf - 1); clsbuf[sizeof clsbuf - 1] = 0;
    if (!wrml_entity_tpl(clsbuf, tpl, tplbuf, sizeof tplbuf)) return NULL;
    void *e = ((EntCreateFn)(uintptr_t)F_ENT_CREATE)(scene, clsbuf, tplbuf, cd, NULL, 0);
    if (!e) wrml_log("wrml", "SpawnEntity: entCreate(\"%s\", \"%s\") failed (unknown class or template)", cls, tpl ? tpl : "");
    wrml_ent_invalidate();
    return e;
}

int wrml_ent_get_dir(void *e, WRML_V3 *out)
{
    if (!wrml_ent_valid(e) || !out) return 0;
    void *inst = WR_PTR(e, OFS_ENT_ANIM);
    if (!inst) return 0;
    ((void (WR_THISCALL *)(void *, WRML_V3 *))(uintptr_t)F_ANIM_GET_DIR)(inst, out);
    return 1;
}

int wrml_ent_set_dir(void *e, const WRML_V3 *dir)
{
    if (!wrml_ent_valid(e) || !dir) return 0;
    void *inst = WR_PTR(e, OFS_ENT_ANIM);
    if (!inst) return 0;
    WRML_V3 d = *dir;
    ((void (WR_THISCALL *)(void *, WRML_V3 *))(uintptr_t)F_ANIM_SET_DIR_XZ)(inst, &d);
    return 1;
}

static float g_phys[WR_PHYS_COUNT];
static int   g_physInit;

static void phys_init(void)
{
    if (g_physInit) return;
    for (int i = 0; i < WR_PHYS_COUNT; ++i) g_phys[i] = WR_PHYS[i].value;
    g_physInit = 1;
}

static int g_physRepointed[WR_PHYS_COUNT];

int wrml_phys_set(int which, float v)
{
    phys_init();
    if (which < 0 || which >= WR_PHYS_COUNT) return 0;
    if (g_phys[which] == v) return 1;
    if (WR_PHYS[which].operand) {

        if (!g_physRepointed[which]) {
            uint32_t mine = (uint32_t)(uintptr_t)&g_phys[which];
            if (!wrml_patch(WR_PHYS[which].addr, &WR_PHYS[which].operand, &mine, 4)) return 0;
            g_physRepointed[which] = 1;
        }
        g_phys[which] = v;
        return 1;
    }
    if (!wrml_patch(WR_PHYS[which].addr, &g_phys[which], &v, 4)) return 0;
    g_phys[which] = v;
    return 1;
}

float wrml_phys_get(int which)
{
    phys_init();
    return (which >= 0 && which < WR_PHYS_COUNT) ? g_phys[which] : 0.0f;
}

#define CLASS_REC   0x90
#define CLASS_MAX   200
#define MAX_PENDING 16
typedef int (WR_FASTCALL *RegClassFn)(const char *, int, int, void *, const char *, int);

static struct { char name[64], base[64], tpl[64]; } g_pendingCls[MAX_PENDING];
static int g_npending, g_classesReady;

static uint8_t *class_rec(const char *name)
{
    int n = *(int *)(uintptr_t)G_ENT_CLASS_COUNT;
    for (int i = 0; i < n && i < CLASS_MAX; ++i) {
        uint8_t *r = (uint8_t *)(uintptr_t)G_ENT_CLASS_TABLE + i * CLASS_REC;
        if (!_stricmp((const char *)r, name)) return r;
    }
    return NULL;
}

static int class_apply(const char *name, const char *base, const char *tpl)
{
    if (class_rec(name)) { wrml_log("wrml", "RegisterClass: \"%s\" already exists", name); return 1; }
    uint8_t *b = class_rec(base);
    if (!b) { wrml_log("wrml", "RegisterClass: base class \"%s\" not found", base); return 0; }
    if (*(int *)(uintptr_t)G_ENT_CLASS_COUNT >= CLASS_MAX) { wrml_log("wrml", "RegisterClass: class table full"); return 0; }
    char nm[64], tp[64];
    snprintf(nm, sizeof nm, "%s", name);
    snprintf(tp, sizeof tp, "%s", (tpl && *tpl) ? tpl : (const char *)(b + 0x4C));
    int ok = ((RegClassFn)(uintptr_t)F_ENT_REGISTER_CLASS)(nm, *(int *)(b + 0x40), *(int *)(b + 0x44),
                                                           *(void **)(b + 0x48), tp, 1);
    wrml_log("wrml", "class \"%s\" registered as a copy of \"%s\" (template \"%s\")%s", name, base, tp, ok ? "" : " -- FAILED");
    return ok;
}

int wrml_register_class(const char *name, const char *base, const char *tpl)
{
    if (!name || !*name || !base || !*base || strlen(name) > 62) return 0;
    if (g_classesReady) return class_apply(name, base, tpl);
    if (g_npending >= MAX_PENDING) return 0;
    for (int i = 0; i < g_npending; ++i) if (!_stricmp(g_pendingCls[i].name, name)) return 1;
    snprintf(g_pendingCls[g_npending].name, 64, "%s", name);
    snprintf(g_pendingCls[g_npending].base, 64, "%s", base);
    snprintf(g_pendingCls[g_npending].tpl, 64, "%s", tpl ? tpl : "");
    ++g_npending;
    return 1;
}

void wrml_classes_ready(void)
{
    g_classesReady = 1;
    for (int i = 0; i < g_npending; ++i)
        class_apply(g_pendingCls[i].name, g_pendingCls[i].base, g_pendingCls[i].tpl);
    g_npending = 0;
}

int wrml_class_exists(const char *name) { return name && class_rec(name) != NULL; }

typedef void (WR_THISCALL *SetSeqFn)(void *, int, float);
typedef int  (WR_THISCALL *FindSeqFn)(void *, const char *);

static uint8_t *anim_of(void *e) { return wrml_ent_valid(e) ? (uint8_t *)WR_PTR(e, OFS_ENT_ANIM) : NULL; }
static uint8_t *tpl_of(uint8_t *inst) { return inst ? *(uint8_t **)(inst + 0x138) : NULL; }

int wrml_anim_count(void *e)
{
    uint8_t *t = tpl_of(anim_of(e));
    return t ? *(int *)(t + 0x8C) : 0;
}

const char *wrml_anim_name(void *e, int seq)
{
    uint8_t *t = tpl_of(anim_of(e));
    if (!t || seq < 0 || seq >= *(int *)(t + 0x8C)) return "";
    uint8_t *tab = *(uint8_t **)(t + 0x90);
    return tab ? (const char *)(tab + seq * 0x88) : "";
}

int wrml_anim_find(void *e, const char *name)
{
    uint8_t *t = tpl_of(anim_of(e));
    if (!t || !name) return -1;
    char n[64];
    snprintf(n, sizeof n, "%s", name);
    return ((FindSeqFn)(uintptr_t)F_TPL_FIND_SEQ)(t, n);
}

int wrml_anim_get(void *e, float *time)
{
    uint8_t *i = anim_of(e);
    if (!i) return -1;
    if (time) *time = *(float *)(i + 0x24);
    return *(int *)(i + 0xE0);
}

#define MAX_HOLDS 32
static struct { void *ent; int seq; } g_holds[MAX_HOLDS];

int wrml_anim_set(void *e, int seq, float time, int hold)
{
    uint8_t *i = anim_of(e);
    if (!i || seq < -1 || seq >= wrml_anim_count(e)) return 0;
    ((SetSeqFn)(uintptr_t)F_ANIM_SET_SEQ)(i, seq, time);
    int slot = -1;
    for (int k = 0; k < MAX_HOLDS; ++k) if (g_holds[k].ent == e) { slot = k; break; }
    if (hold) {
        if (slot < 0) for (int k = 0; k < MAX_HOLDS; ++k) if (!g_holds[k].ent) { slot = k; break; }
        if (slot >= 0) { g_holds[slot].ent = e; g_holds[slot].seq = seq; }
    } else if (slot >= 0) {
        g_holds[slot].ent = NULL;
    }
    return 1;
}

void wrml_anim_release(void *e)
{
    for (int k = 0; k < MAX_HOLDS; ++k) if (g_holds[k].ent == e || !e) g_holds[k].ent = NULL;
}

void wrml_anim_frame(void)
{
    for (int k = 0; k < MAX_HOLDS; ++k) {
        if (!g_holds[k].ent) continue;
        uint8_t *i = anim_of(g_holds[k].ent);
        if (!i) { g_holds[k].ent = NULL; continue; }
        if (*(int *)(i + 0xE0) != g_holds[k].seq)
            ((SetSeqFn)(uintptr_t)F_ANIM_SET_SEQ)(i, g_holds[k].seq, 0.0f);
    }
}

int wrml_player_revive(float health)
{
    void *p = GV(void *, G_PLAYER);
    if (!p) return 0;
    if (!(WR_U32(p, OFS_PLR_MOVEFLAGS) & 2u)) return 0;
    WR_U32(p, OFS_PLR_MOVEFLAGS) &= ~(2u | 0x10000u);
    WR_F32(p, OFS_HEALTH) = health > 0.0f ? health : 100.0f;
    float *v = &WR_F32(p, OFS_PLR_VEL);
    v[0] = v[1] = v[2] = 0.0f;
    uint8_t *cc = (uint8_t *)WR_PTR(p, OFS_PLR_CAMCTRL);
    if (cc) { WR_F32(cc, 0x3C) = 0.0f; WR_F32(cc, 0x40) = 0.0f; }
    wrml_log("wrml", "player revived with %.0f health", WR_F32(p, OFS_HEALTH));
    return 1;
}

typedef int (WR_THISCALL *ShootRayFn)(void *scene, const WRML_V3 *from, const WRML_V3 *dir, float dist,
                                      int flags, void *refine, void *info);

int wrml_trace_ex(const WRML_V3 *from, const WRML_V3 *to, void *skip, WRML_V3 *hit, void **hitEnt, WRML_V3 *normal);
int wrml_trace(const WRML_V3 *from, const WRML_V3 *to, void *skip, WRML_V3 *hit, void **hitEnt)
{
    return wrml_trace_ex(from, to, skip, hit, hitEnt, NULL);
}

int wrml_trace_ex(const WRML_V3 *from, const WRML_V3 *to, void *skip, WRML_V3 *hit, void **hitEnt, WRML_V3 *normal)
{
    if (normal) { normal->x = 0.0f; normal->y = 1.0f; normal->z = 0.0f; }
    if (hitEnt) *hitEnt = NULL;
    if (hit && to) *hit = *to;
    void *scene = GV(void *, G_SCENE);
    if (!scene || !from || !to) return 0;
    WRML_V3 d = { to->x - from->x, to->y - from->y, to->z - from->z };
    float len = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    if (len < 0.01f) return 0;
    d.x /= len; d.y /= len; d.z /= len;
    uint32_t refine[4] = { VT_REFINE_EXCL, 0, 0, 1 };
    if (skip && wrml_ent_valid(skip)) refine[2] = (uint32_t)(uintptr_t)WR_PTR(skip, OFS_ENT_ANIM);
    uint8_t info[0x40];
    memset(info, 0, sizeof info);
    if (!((ShootRayFn)(uintptr_t)F_SCN_SHOOT_RAY)(scene, from, &d, len, 0, refine, info)) return 0;
    if (hit) memcpy(hit, info + 0x10, 12);
    if (normal) {
        ((void (WR_THISCALL *)(void *, void *, void *, WRML_V3 *))(uintptr_t)F_SCN_GET_CDT_FACE)(scene, info, NULL, normal);
        float l = sqrtf(normal->x * normal->x + normal->y * normal->y + normal->z * normal->z);
        if (l > 1e-6f) { normal->x /= l; normal->y /= l; normal->z /= l; }
        else { normal->x = 0.0f; normal->y = 1.0f; normal->z = 0.0f; }
    }
    if (hitEnt) {
        uint8_t *inst = *(uint8_t **)(info + 4);
        void *e = inst ? *(void **)(inst + 0x13C) : NULL;
        *hitEnt = (e && wrml_ent_valid(e)) ? e : NULL;
    }
    return 1;
}

void *wrml_aim_ent(WRML_V3 *point)
{
    if (point) memcpy(point, (void *)(uintptr_t)G_AIM_POINT, 12);
    void *e = GV(void *, G_AIM_ENT);
    return (e && wrml_ent_valid(e)) ? e : NULL;
}

int wrml_mp_mode(void)
{
    void *mp = GV(void *, G_SYS_MP);
    return mp ? WR_I32(mp, 0x28) : 0;
}
void *wrml_mp_next_player(void *prev)
{
    void *mp = GV(void *, G_SYS_MP);
    if (!mp || WR_I32(mp, 0x28) < 2) {
        void *p = GV(void *, G_PLAYER);
        return prev ? NULL : p;
    }
    return ((void *(WR_THISCALL *)(void *, void *))(uintptr_t)F_MP_NEXT_PLAYER)(mp, prev);
}
