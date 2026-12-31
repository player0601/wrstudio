#include "wrml_internal.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define GV(T, a) (*(T *)(uintptr_t)(a))

#define REC_ENTS   160
#define REC_STEP   0.05f
#define REC_MAXSEC 30

typedef struct { void *e; WRML_V3 pos, dir; float hp, at; int seq; uint32_t aif; } RecEnt;
typedef struct { int n; RecEnt ent[REC_ENTS]; WRML_V3 ppos, pdir, pvel; float php, ppitch; } RecFrame;

static RecFrame *g_ring;
static int   g_cap, g_head, g_count;
static float g_acc;
static int   g_rewinding, g_tok;
static float g_speed = 1.0f, g_cursor;
static int   g_cvPlayer, g_cvRevive;

extern int  wrml_dir_token(void);
extern void wrml_dir_world(int tok, float s);
extern void wrml_dir_player(int tok, float s);

int wrml_time_record(int seconds)
{
    if (seconds <= 0) {
        free(g_ring); g_ring = NULL;
        g_cap = g_head = g_count = 0;
        return 1;
    }
    if (seconds > REC_MAXSEC) seconds = REC_MAXSEC;
    int cap = (int)(seconds / REC_STEP);
    if (cap == g_cap && g_ring) return 1;
    RecFrame *r = (RecFrame *)calloc((size_t)cap, sizeof(RecFrame));
    if (!r) return 0;
    free(g_ring);
    g_ring = r; g_cap = cap; g_head = g_count = 0;
    return 1;
}

float wrml_time_recorded(void) { return g_count * REC_STEP; }
int   wrml_time_rewinding(void) { return g_rewinding; }

static int recorded_kind(void *e)
{
    if (wrml_ent_tag(e) == 0x244E5043u) return 1;
    const char *c = wrml_ent_class(e);
    return !strncmp(c, "pjl", 3) || !strncmp(c, "sfx_bsk_bullet", 14) || strstr(c, "_pjl") != NULL;
}

static void capture(RecFrame *f)
{
    f->n = 0;
    for (void *e = wrml_ent_next(NULL); e && f->n < REC_ENTS; e = wrml_ent_next(e)) {
        if (!recorded_kind(e)) continue;
        RecEnt *r = &f->ent[f->n++];
        r->e = e;
        wrml_ent_get_pos(e, &r->pos);
        r->dir.x = 0; r->dir.y = 0; r->dir.z = 1;
        wrml_ent_get_dir(e, &r->dir);
        r->hp = WR_F32(e, OFS_HEALTH);
        r->aif = wrml_ent_tag(e) == 0x244E5043u ? WR_U32(e, OFS_NPC_AIFLAGS) : 0;
        r->at = 0;
        r->seq = wrml_anim_get(e, &r->at);
    }
    void *p = GV(void *, G_PLAYER);
    if (p) {
        wrml_ent_get_pos(p, &f->ppos);
        wrml_ent_get_dir(p, &f->pdir);
        memcpy(&f->pvel, &WR_F32(p, OFS_PLR_VEL), 12);
        f->php = WR_F32(p, OFS_HEALTH);
        f->ppitch = WR_F32(p, OFS_PLR_PITCH);
    }
}

static RecFrame *frame_back(int back)
{
    if (back < 0 || back >= g_count) return NULL;
    int i = (g_head - 1 - back + g_cap * 2) % g_cap;
    return &g_ring[i];
}

static void apply(const RecFrame *f)
{
    const int revive = g_cvRevive && wrml_cvar_float(g_cvRevive) != 0.0f;
    for (int i = 0; i < f->n; ++i) {
        const RecEnt *r = &f->ent[i];
        if (!wrml_ent_valid(r->e)) continue;
        const int npc = wrml_ent_tag(r->e) == 0x244E5043u;
        if (npc) {
            const int deadNow = (WR_U32(r->e, OFS_NPC_AIFLAGS) & 0x200000u) != 0;
            const int deadThen = (r->aif & 0x200000u) != 0;
            if (deadNow && !deadThen) {
                if (!revive) continue;
                WR_U32(r->e, OFS_NPC_AIFLAGS) &= ~0x200000u;
            }
            WR_F32(r->e, OFS_HEALTH) = r->hp;
        }
        wrml_ent_set_pos(r->e, &r->pos);
        wrml_ent_set_dir(r->e, &r->dir);
        if (r->seq >= 0) wrml_anim_set(r->e, r->seq, r->at, 0);
    }
    if (g_cvPlayer && wrml_cvar_float(g_cvPlayer) != 0.0f) {
        void *p = GV(void *, G_PLAYER);
        if (p) {
            wrml_ent_set_pos(p, &f->ppos);
            wrml_ent_set_dir(p, &f->pdir);
            memset(&WR_F32(p, OFS_PLR_VEL), 0, 12);
            WR_F32(p, OFS_PLR_PITCH) = f->ppitch;
            if (!(WR_U32(p, OFS_PLR_MOVEFLAGS) & 2u)) WR_F32(p, OFS_HEALTH) = f->php;
        }
    }
}

int wrml_time_rewind(int on, float speed)
{
    if (speed > 0.0f) g_speed = speed > 8.0f ? 8.0f : speed;
    if (!g_tok) g_tok = wrml_dir_token();
    if (on && !g_rewinding) {
        if (!g_ring || g_count < 2) return 0;
        g_rewinding = 1;
        g_cursor = 0.0f;
        const int withPlayer = g_cvPlayer && wrml_cvar_float(g_cvPlayer) != 0.0f;
        wrml_dir_world(g_tok, 0.0f);
        wrml_dir_player(g_tok, withPlayer ? 0.0f : 1.0f);
    } else if (!on && g_rewinding) {
        g_rewinding = 0;

        int back = (int)g_cursor;
        if (back > g_count - 1) back = g_count - 1;
        g_head = (g_head - back + g_cap) % g_cap;
        g_count -= back;
        g_acc = 0.0f;
        wrml_dir_world(g_tok, 1.0f);
        wrml_dir_player(g_tok, 0.0f);
    }
    return 1;
}

void wrml_time_frame(float realDt)
{
    if (!g_ring) return;
    if (g_rewinding) {
        g_cursor += realDt * g_speed / REC_STEP;
        if (g_cursor >= (float)(g_count - 1)) {
            g_cursor = (float)(g_count - 1);
            apply(frame_back(g_count - 1));
            wrml_time_rewind(0, 0);
            wrml_con_print("rewind: the start of the recording");
            return;
        }
        apply(frame_back((int)g_cursor));
        return;
    }
    g_acc += realDt;
    if (g_acc < REC_STEP) return;
    g_acc -= REC_STEP;
    if (g_acc > REC_STEP) g_acc = 0.0f;
    capture(&g_ring[g_head]);
    g_head = (g_head + 1) % g_cap;
    if (g_count < g_cap) ++g_count;
}

void wrml_time_level_reset(void)
{
    if (g_rewinding) wrml_time_rewind(0, 0);
    g_head = g_count = 0;
    g_acc = 0.0f;
}

static void c_rewind(int argc, const char **argv, const char *args, void *u)
{
    if (argc > 1 && !_stricmp(argv[1], "record")) {
        int s = argc > 2 ? atoi(argv[2]) : 10;
        wrml_time_record(s);
        wrml_con_print(s > 0 ? "recording the last %d s" : "recording off", s);
        return;
    }
    int on = argc > 1 ? atoi(argv[1]) : !g_rewinding;
    float sp = argc > 2 ? (float)atof(argv[2]) : 0.0f;
    if (!g_ring) wrml_time_record(10);
    if (!wrml_time_rewind(on, sp)) wrml_con_print("rewind: nothing recorded yet");
}

void wrml_time_init(void)
{
    g_cvPlayer = wrml_cvar_register("rewind_player", "0", 1, "rewind the player too");
    g_cvRevive = wrml_cvar_register("rewind_revive", "0", 1, "enemies that died come back when rewound past their death");
    wrml_cmd_register("rewind", c_rewind, NULL, "rewind [0|1] [speed] | rewind record <seconds>");
}
