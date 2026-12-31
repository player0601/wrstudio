#include "wrml_internal.h"
#include <objbase.h>
#include <stdio.h>
#include <string.h>

#define GV(T, a) (*(T *)(uintptr_t)(a))

typedef void  (WR_THISCALL *PlayFn)(void *, void *, void *);
typedef char *(WR_FASTCALL *FindFn)(char *dir, char *name, char *ext);
typedef void  (WR_THISCALL *Ctor3DFn)(void *, const char *, int, int, float, unsigned long, float, float);
typedef int   (WR_THISCALL *LinkFn)(void *, const char *, int);
typedef void  (WR_THISCALL *Play3DFn)(void *, void *, const WRML_V3 *);
typedef void  (WR_THISCALL *VecFn)(void *, WRML_V3 *);

static PlayFn t_play;
static char   g_soundDir[MAX_PATH];

#define MAX_REMAP 128
static struct { char from[64], to[64]; } g_remap[MAX_REMAP];
static int g_nremap;

extern void wrml_fire(int ev, void *args);
extern int  wrml_event_count(int ev);

#define MAX_UNP 16
#define MAX_EXEMPT 32
static char g_unp[MAX_UNP][64];
static struct { void *buf; DWORD t; } g_exempt[MAX_EXEMPT];
static int g_inUnp;
static void buf_set_pitch(void *buf, float pitch);

int wrml_sound_unpitched(const char *name, int on)
{
    if (!name || !*name) return 0;
    int freeSlot = -1;
    for (int i = 0; i < MAX_UNP; ++i) {
        if (g_unp[i][0] && !_stricmp(g_unp[i], name)) { if (!on) g_unp[i][0] = 0; return 1; }
        if (!g_unp[i][0] && freeSlot < 0) freeSlot = i;
    }
    if (!on || freeSlot < 0) return 0;
    snprintf(g_unp[freeSlot], 64, "%s", name);
    return 1;
}

static int is_unpitched_name(const char *n)
{
    for (int i = 0; i < MAX_UNP; ++i)
        if (g_unp[i][0] && !_stricmp(g_unp[i], n)) return 1;
    return 0;
}

static int is_exempt(void *buf)
{
    const DWORD now = GetTickCount();
    for (int i = 0; i < MAX_EXEMPT; ++i)
        if (g_exempt[i].buf == buf) {
            if (now - g_exempt[i].t > 20000) { g_exempt[i].buf = NULL; return 0; }
            return 1;
        }
    return 0;
}

static void exempt_add(void *buf)
{
    if (!buf) return;
    int oldest = 0;
    for (int i = 0; i < MAX_EXEMPT; ++i) {
        if (g_exempt[i].buf == buf) { g_exempt[i].t = GetTickCount(); return; }
        if (g_exempt[i].t < g_exempt[oldest].t) oldest = i;
    }
    g_exempt[oldest].buf = buf;
    g_exempt[oldest].t = GetTickCount();
}

static void WR_THISCALL hk_play(void *chn, void *descr, void *next)
{
    if (descr && wrml_event_count(WRML_EV_SOUND_PLAY)) {
        WRML_SoundArgs a = { (const char *)descr + 4, chn, descr, 0 };
        wrml_fire(WRML_EV_SOUND_PLAY, &a);
        if (a.cancel) return;
    }
    const int unp = descr && is_unpitched_name((const char *)descr + 4);
    g_inUnp = unp;
    t_play(chn, descr, next);
    g_inUnp = 0;
    if (unp && chn) {
        void *buf = WR_PTR(chn, 0x68);
        if (buf) { exempt_add(buf); buf_set_pitch(buf, 1.0f); }
    }
}

int wrml_sound_remap(const char *from, const char *to)
{
    if (!from || !*from) return 0;
    for (int i = 0; i < g_nremap; ++i)
        if (!_stricmp(g_remap[i].from, from)) {
            if (!to || !*to) { g_remap[i] = g_remap[--g_nremap]; return 1; }
            snprintf(g_remap[i].to, 64, "%s", to);
            return 1;
        }
    if (!to || !*to || g_nremap >= MAX_REMAP) return 0;
    snprintf(g_remap[g_nremap].from, 64, "%s", from);
    snprintf(g_remap[g_nremap].to, 64, "%s", to);
    ++g_nremap;
    return 1;
}

const char *wrml_sound_mapped(const char *name)
{
    for (int i = 0; i < g_nremap; ++i)
        if (!_stricmp(g_remap[i].from, name)) return g_remap[i].to;
    return name;
}

static char g_found[MAX_PATH];

const char *wrml_sound_local(const char *name)
{
    if (!g_soundDir[0] || !name) return NULL;
    if (snprintf(g_found, sizeof g_found, "%s\\%s.wav", g_soundDir, name) >= 259) return NULL;
    DWORD a = GetFileAttributesA(g_found);
    return (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY)) ? g_found : NULL;
}

static char *WR_FASTCALL hk_find(char *dir, char *name, char *ext)
{
    const char *n = wrml_sound_mapped(name);
    const char *local = wrml_sound_local(n);
    if (local) return (char *)local;
    return ((FindFn)(uintptr_t)F_FIND_DISC)(dir, (char *)n, ext);
}

#define MAX_DESCR 128
typedef struct { char name[64]; float vol; int flags; uint8_t d[0x80]; int linked; } Descr;
static Descr g_descr[MAX_DESCR];
static int   g_ndescr;

static Descr *descr_for(const char *name, float vol, int flags)
{
    Descr *d = NULL;
    for (int i = 0; i < g_ndescr; ++i)
        if (g_descr[i].flags == flags && g_descr[i].vol == vol && !_stricmp(g_descr[i].name, name)) { d = &g_descr[i]; break; }
    if (!d) {

        if (g_ndescr >= MAX_DESCR) {
            if (g_descr[g_ndescr - 1].flags & 0x40000) return NULL;
            d = &g_descr[g_ndescr - 1];
        }
        else d = &g_descr[g_ndescr++];
        memset(d, 0, sizeof *d);
        snprintf(d->name, sizeof d->name, "%s", name);
        d->vol = vol;
        d->flags = flags;

        ((Ctor3DFn)(uintptr_t)F_SND_DESCR3D_CTOR)(d->d, d->name, 0, flags, vol, 0, 40.0f,
                                                    (flags & 1) ? 1.0e9f : 140.0f);
    }
    if (!d->linked) d->linked = ((LinkFn)(uintptr_t)F_SND_LINK)(d->d, NULL, 0);
    return d->linked ? d : NULL;
}

int wrml_play_sound(const char *name, const WRML_V3 *pos, float vol)
{
    void *snd = GV(void *, G_SYS_SOUND);
    if (!name || !*name || !snd || !GV(void *, G_SNM_MANAGER)) return 0;
    Descr *d = descr_for(name, vol, pos == NULL ? 1 : 0);
    if (!d) return 0;
    WRML_V3 p;
    if (!pos) {
        void *cam = GV(void *, G_CAMERA);
        if (!cam) return 0;
        ((VecFn)(uintptr_t)F_CAM_GET_ORIGIN)(cam, &p);
        pos = &p;
    }
    ((Play3DFn)(uintptr_t)F_SND_PLAY3D)(snd, d->d, pos);
    return 1;
}

typedef void  (WR_THISCALL *ThisFn)(void *);
typedef void  (WR_THISCALL *ChnPlayFn)(void *, void *, void *);
typedef int   (WR_THISCALL *ChnIsPlayFn)(void *, void *);

static void buf_set_pitch(void *buf, float pitch);
static float g_pitch;
static int g_entPitched;

#define MAX_ENT_SND 64
static struct { void *ent, *chn; float pitch; } g_entSnd[MAX_ENT_SND];

NewFn    wrml_snd_new = (NewFn)(uintptr_t)F_OPERATOR_NEW;
AddChnFn wrml_snd_add_channel = (AddChnFn)(uintptr_t)F_SND_ADD_CHANNEL;
#ifdef WRML_SELFTEST
int wrml_st_snd_nomgr_ok, wrml_st_ent_sound_calls;
#define SND_MGR_OK() (GV(void *, G_SNM_MANAGER) || wrml_st_snd_nomgr_ok)
#else
#define SND_MGR_OK() (GV(void *, G_SNM_MANAGER) != NULL)
#endif

static int chn_alive(void *ent, void *chn)
{
    void *sys = GV(void *, G_SYS_SOUND);
    if (!sys || !wrml_ent_valid(ent)) return 0;
    uint8_t *list = (uint8_t *)WR_PTR(sys, 0x30);
    int n = WR_I32(ent, 0x34), total = list ? WR_I32(list, 0x08) : 0;
    int32_t *idx = (int32_t *)WR_PTR(ent, 0x38);
    void **chans = list ? (void **)WR_PTR(list, 0x0C) : NULL;
    if (!idx || !chans || n <= 0 || n > 64) return 0;
    for (int i = 0; i < n; ++i)
        if (idx[i] >= 0 && idx[i] < total && chans[idx[i]] == chn) return 1;
    return 0;
}

static int ent_snd_slot(void *ent, int create)
{
    int freeSlot = -1;
    for (int i = 0; i < MAX_ENT_SND; ++i) {
        if (g_entSnd[i].ent && !chn_alive(g_entSnd[i].ent, g_entSnd[i].chn))
            g_entSnd[i].ent = g_entSnd[i].chn = NULL, g_entSnd[i].pitch = 0;
        if (g_entSnd[i].ent == ent && ent) return i;
        if (!g_entSnd[i].ent && freeSlot < 0) freeSlot = i;
    }
    if (!create || freeSlot < 0) return -1;
    void *sys = GV(void *, G_SYS_SOUND);
    uint8_t *c = (uint8_t *)wrml_snd_new(0xBC);
    if (!c) return -1;
    memset(c, 0, 0xBC);
    ((ThisFn)(uintptr_t)F_SND_CHN_CTOR)(c);
    WR_F32(c, 0x84) = 15.0f;
    WR_F32(c, 0x88) = 100.0f;
    WR_PTR(c, 0) = (void *)(uintptr_t)VT_SND_CHN_3D;
    WR_F32(c, 0x8C) = 360.0f;
    WR_F32(c, 0x90) = 360.0f;
    WR_F32(c, 0xB8) = 1.0f;
    WR_PTR(c, 0) = (void *)(uintptr_t)VT_SND_CHN_SPH;
    if (!wrml_snd_add_channel(sys, c, ent, NULL)) {
        ((void (WR_THISCALL *)(void *, int))(*(void ***)c)[0])(c, 1);
        return -1;
    }
    g_entSnd[freeSlot].ent = ent;
    g_entSnd[freeSlot].chn = c;
    g_entSnd[freeSlot].pitch = 1.0f;
    return freeSlot;
}

static Descr *descr_for(const char *name, float vol, int flags);

int wrml_ent_sound(void *ent, const char *name, int mode, float vol)
{
    if (!ent || !name || !*name || !GV(void *, G_SYS_SOUND) || !SND_MGR_OK()) return 0;
    if (!wrml_ent_valid(ent) || mode < 0 || mode > 2) return 0;
#ifdef WRML_SELFTEST
    ++wrml_st_ent_sound_calls;
#endif
    Descr *d = descr_for(name, vol, mode == 0 ? 0 : mode == 1 ? 0x40000 : 0x40002);
    if (!d) return 0;
    int i = ent_snd_slot(ent, 1);
    if (i < 0) { wrml_log("wrml", "EntSound: no channel for the entity"); return 0; }
    void *c = g_entSnd[i].chn;
    ((ChnPlayFn)((*(void ***)c)[VS_CHN_PLAY]))(c, d->d, NULL);
    if (g_entSnd[i].pitch != 0.0f && g_entSnd[i].pitch != 1.0f)
        buf_set_pitch(WR_PTR(c, 0x68), g_entSnd[i].pitch * g_pitch);
    return 1;
}

int wrml_ent_sound_pitch(void *ent, float pitch)
{
    int i = ent_snd_slot(ent, 1);
    if (i < 0) return 0;
    if (pitch < 0.05f) pitch = 0.05f;
    if (pitch > 4.0f) pitch = 4.0f;
    g_entSnd[i].pitch = pitch;
    if (pitch != 1.0f) g_entPitched = 1;
    buf_set_pitch(WR_PTR(g_entSnd[i].chn, 0x68), pitch * g_pitch);
    return 1;
}

int wrml_ent_sound_stop(void *ent)
{
    int i = ent_snd_slot(ent, 0);
    if (i < 0) return 0;
    void *c = g_entSnd[i].chn;
    ((ThisFn)((*(void ***)c)[VS_CHN_STOP]))(c);
    return 1;
}

int wrml_ent_sound_playing(void *ent)
{
    int i = ent_snd_slot(ent, 0);
    if (i < 0) return 0;
    void *c = g_entSnd[i].chn;
    return ((ChnIsPlayFn)((*(void ***)c)[VS_CHN_ISPLAY]))(c, NULL) != 0;
}

void wrml_ent_sound_reset(void)
{
    memset(g_entSnd, 0, sizeof g_entSnd);
}

typedef int   (WR_THISCALL *SetMusicFn)(void *, void *, int);
typedef void  (WR_THISCALL *StopMusicFn)(void *, void *);
typedef void *(WR_THISCALL *GetMusicFn)(void *);
typedef void  (WR_THISCALL *MusicVolFn)(void *, float);
typedef void  (WR_THISCALL *SetNameFn)(void *, const char *);

static SetMusicFn o_set_music;
static uint8_t g_mus[2][0x50];
static int     g_musSlot, g_musLock, g_musOurs;
static char    g_musicDir[MAX_PATH], g_musFound[MAX_PATH];
static char    g_musPending[64];
static float   g_musVolume;

static void **snd_vt(void *sys) { return *(void ***)sys; }

static char *WR_FASTCALL hk_mus_find(char *dir, char *name, char *ext)
{
    static const char *exts[] = { "", ".mp3", ".wav", ".ogg", ".wma" };
    if (name && *name && g_musicDir[0])
        for (int i = 0; i < 5; ++i) {
            if (snprintf(g_musFound, sizeof g_musFound, "%s\\%s%s", g_musicDir, name, exts[i]) >= (int)sizeof g_musFound) break;
            DWORD a = GetFileAttributesA(g_musFound);
            if (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY)) return g_musFound;
        }
    return ((FindFn)(uintptr_t)F_FIND_DISC)(dir, name, ext);
}

const char *wrml_music_resolve(const char *name)
{
    static char out[MAX_PATH];
    if (!name || !*name) return NULL;
    DWORD a = GetFileAttributesA(name);
    if (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY) && strchr(name, ':')) {
        snprintf(out, sizeof out, "%s", name);
        return out;
    }
    void *sys = GV(void *, G_SND_LOW);
    char nm[MAX_PATH];
    snprintf(nm, sizeof nm, "%s", name);
    char *r = sys ? hk_mus_find((char *)sys + 0x14, nm, NULL) : NULL;
    if (!r && g_musicDir[0]) {
        static const char *exts[] = { "", ".mp3", ".wav", ".ogg", ".wma" };
        for (int i = 0; i < 5 && !r; ++i) {
            snprintf(out, sizeof out, "%s\\%s%s", g_musicDir, name, exts[i]);
            DWORD b = GetFileAttributesA(out);
            if (b != INVALID_FILE_ATTRIBUTES && !(b & FILE_ATTRIBUTE_DIRECTORY)) return out;
        }
    }
    if (!r) return NULL;
    snprintf(out, sizeof out, "%s", r);
    DWORD c = GetFileAttributesA(out);
    return (c != INVALID_FILE_ATTRIBUTES) ? out : NULL;
}

static float g_musRate = 1.0f;
static void music_apply_rate(void);

static int is_our_record(const void *mus) { return mus == g_mus[0] || mus == g_mus[1]; }

static int WR_THISCALL hk_set_music(void *sys, void *mus, int fade)
{

    if (!g_musOurs && mus && !is_our_record(mus)) {
        WRML_MusicArgs a = { (const char *)mus + 4, 0 };
        if (g_musLock) {
            snprintf(g_musPending, sizeof g_musPending, "%s", a.name);
            return 1;
        }
        wrml_fire(WRML_EV_MUSIC, &a);
        if (a.cancel) return 1;
    }
    int r = o_set_music(sys, mus, fade);
    music_apply_rate();
    return r;
}

void *hk_set_music_addr(void) { return (void *)hk_set_music; }
#ifdef WRML_SELFTEST
void *wrml_st_music_rec(int i) { return g_mus[i & 1]; }
const char *wrml_st_music_pending(void) { return g_musPending; }
#endif

int wrml_music_play(const char *name, float volumeDb, int fade)
{
    void *sys = GV(void *, G_SND_LOW);
    if (!sys || !name || !*name) return 0;
    g_musSlot ^= 1;
    uint8_t *m = g_mus[g_musSlot];
    memset(m, 0, sizeof g_mus[0]);
    ((SetNameFn)(uintptr_t)F_APNAME_SET)(m + 4, name);
    memcpy(m + 0x44, &volumeDb, 4);
    g_musOurs = 1;
    int r = ((SetMusicFn)snd_vt(sys)[0x48 / 4])(sys, m, fade ? 1 : 0);
    g_musOurs = 0;
    if (!r) wrml_log("wrml", "music \"%s\" could not be played (not found in mods\\music or the game)", name);
    return r;
}

int wrml_music_stop(void)
{
    void *sys = GV(void *, G_SND_LOW);
    if (!sys) return 0;
    void *cur = ((GetMusicFn)snd_vt(sys)[0x50 / 4])(sys);
    if (cur) ((StopMusicFn)snd_vt(sys)[0x4C / 4])(sys, cur);
    return 1;
}

const char *wrml_music_current(void)
{
    void *sys = GV(void *, G_SND_LOW);
    if (!sys) return "";
    uint8_t *cur = (uint8_t *)((GetMusicFn)snd_vt(sys)[0x50 / 4])(sys);
    return cur ? (const char *)cur + 4 : "";
}

int wrml_music_volume(float db)
{
    void *sys = GV(void *, G_SND_LOW);
    if (!sys) return 0;
    if (db > 0.0f) db = 0.0f;
    if (db < -100.0f) db = -100.0f;
    g_musVolume = db;
    ((MusicVolFn)snd_vt(sys)[0x5C / 4])(sys, db);
    return 1;
}

float wrml_music_get_volume(void) { return g_musVolume; }

typedef long (__stdcall *ComFn)(void *);
typedef long (__stdcall *SetRateFn)(void *, double);
#define RATE_JOBS 8
static struct { void *seek; double rate; } g_rateJob[RATE_JOBS];
static CRITICAL_SECTION g_rateCs;
static HANDLE g_rateEv;
static volatile LONG g_rateInit;

static DWORD WINAPI rate_worker(LPVOID unused)
{
    (void)unused;
    CoInitializeEx(NULL, 0  );
    for (;;) {
        WaitForSingleObject(g_rateEv, INFINITE);
        for (;;) {
            void *seek = NULL;
            double rate = 1.0;
            EnterCriticalSection(&g_rateCs);
            for (int i = 0; i < RATE_JOBS && !seek; ++i)
                if (g_rateJob[i].seek) { seek = g_rateJob[i].seek; rate = g_rateJob[i].rate; g_rateJob[i].seek = NULL; }
            LeaveCriticalSection(&g_rateCs);
            if (!seek) break;
            ((SetRateFn)((void **)*(void ***)seek)[0x44 / 4])(seek, rate);
            ((ComFn)((void **)*(void ***)seek)[2])(seek);
        }
    }
    return 0;
}

void wrml_async_set_rate(void *seek, double rate)
{
    if (!seek) return;
    if (InterlockedCompareExchange(&g_rateInit, 1, 0) == 0) {
        InitializeCriticalSection(&g_rateCs);
        g_rateEv = CreateEventA(NULL, FALSE, FALSE, NULL);
        HANDLE t = g_rateEv ? CreateThread(NULL, 0, rate_worker, NULL, 0, NULL) : NULL;
        if (t) { CloseHandle(t); g_rateInit = 2; }
        else g_rateInit = 3;
    }
    while (g_rateInit == 1) Sleep(0);
    if (g_rateInit != 2) { ((SetRateFn)((void **)*(void ***)seek)[0x44 / 4])(seek, rate); return; }
    ((ComFn)((void **)*(void ***)seek)[1])(seek);
    void *drop = NULL;
    EnterCriticalSection(&g_rateCs);
    int slot = -1;
    for (int i = 0; i < RATE_JOBS; ++i)
        if (g_rateJob[i].seek == seek) { slot = i; drop = seek; break; }
    for (int i = 0; i < RATE_JOBS && slot < 0; ++i)
        if (!g_rateJob[i].seek) slot = i;
    if (slot >= 0) { g_rateJob[slot].seek = seek; g_rateJob[slot].rate = rate; }
    else drop = seek;
    LeaveCriticalSection(&g_rateCs);
    if (drop) ((ComFn)((void **)*(void ***)drop)[2])(drop);
    SetEvent(g_rateEv);
}

static float g_musRateSent = 1.0f;
static void *g_musRateGraph;
static void music_apply_rate(void)
{
    void *sys = GV(void *, G_SND_LOW);
    if (!sys || !(WR_U32(sys, 4) & 0x10u)) return;
    void **seek = (void **)WR_PTR(sys, 0x165E);
    if (!seek) return;

    if (seek == g_musRateGraph && g_musRate == g_musRateSent) return;
    if (seek != g_musRateGraph && g_musRate == 1.0f) { g_musRateGraph = seek; g_musRateSent = 1.0f; return; }
    g_musRateGraph = seek;
    g_musRateSent = g_musRate;
    wrml_async_set_rate(seek, (double)g_musRate);
}

int wrml_music_rate(float rate)
{
    if (rate < 0.1f) rate = 0.1f;
    if (rate > 4.0f) rate = 4.0f;
    g_musRate = rate;
    music_apply_rate();
    return 1;
}
float wrml_music_get_rate(void) { return g_musRate; }

int wrml_music_lock(int lock)
{
    g_musLock = lock ? 1 : 0;
    if (!lock && g_musPending[0]) {
        char n[64];
        snprintf(n, sizeof n, "%s", g_musPending);
        g_musPending[0] = 0;
        return wrml_music_play(n, 0.0f, 1);
    }
    return 1;
}

typedef void (WR_THISCALL *BufPlayFn)(void *, int);
static BufPlayFn o_buf_play, o_sbuf_play;
static float g_pitch = 1.0f;
static int   g_pitchOk;

static void buf_set_pitch(void *buf, float pitch)
{
    if (!g_pitchOk || !buf) return;
    void **dsb = (void **)WR_PTR(buf, 0x42);
    const uint32_t rate = WR_U32(buf, 0x0C);
    if (!dsb || rate < 1000 || rate > 200000) return;
    typedef long (__stdcall *SetFreqFn)(void *, unsigned long);
    if (pitch == 1.0f) { ((SetFreqFn)((void **)*dsb)[0x44 / 4])(dsb, 0); return; }
    float f = (float)rate * pitch;
    if (f < 100.0f) f = 100.0f;
    if (f > 200000.0f) f = 200000.0f;
    ((SetFreqFn)((void **)*dsb)[0x44 / 4])(dsb, (unsigned long)f);
}

#define RECENT_BUF 64
static struct { void *buf; DWORD t; } g_recent[RECENT_BUF];
static int g_recentAt;

static void remember(void *buf)
{
    for (int i = 0; i < RECENT_BUF; ++i)
        if (g_recent[i].buf == buf) { g_recent[i].t = GetTickCount(); return; }
    g_recent[g_recentAt].buf = buf;
    g_recent[g_recentAt].t = GetTickCount();
    g_recentAt = (g_recentAt + 1) % RECENT_BUF;
}

static void WR_THISCALL hk_buf_play(void *buf, int loop)
{
    if (g_inUnp) exempt_add(buf);
    buf_set_pitch(buf, is_exempt(buf) ? 1.0f : g_pitch);
    o_buf_play(buf, loop);
    remember(buf);
}
static void WR_THISCALL hk_sbuf_play(void *buf, int loop)
{
    if (g_inUnp) exempt_add(buf);
    buf_set_pitch(buf, is_exempt(buf) ? 1.0f : g_pitch);
    o_sbuf_play(buf, loop);
    remember(buf);
}

typedef int (WR_THISCALL *AdvanceFn)(void *, int, int *);
static AdvanceFn o_adv_base, o_adv_sph, o_adv_3d;
#define ADV_FRAC 128
static struct { void *chn; float frac; } g_advFrac[ADV_FRAC];

static float chn_pitch(void *chn)
{
    void *buf = WR_PTR(chn, 0x68);
    if (!buf || !g_pitchOk) return g_pitchOk ? g_pitch : 1.0f;
    void **dsb = (void **)WR_PTR(buf, 0x42);
    const uint32_t rate = WR_U32(buf, 0x0C);
    if (!dsb || rate < 1000 || rate > 200000) return 1.0f;
    typedef long (__stdcall *GetFreqFn)(void *, unsigned long *);
    unsigned long f = 0;
    if (((GetFreqFn)((void **)*dsb)[0x20 / 4])(dsb, &f) != 0 || !f) return 1.0f;
    return (float)f / (float)rate;
}

int wrml_chn_scale_ms(void *chn, int ms)
{
    if ((g_pitch == 1.0f && !g_entPitched) || ms <= 0) return ms;
    const float p = chn_pitch(chn);
    unsigned h = ((uintptr_t)chn >> 3) % ADV_FRAC;
    if (g_advFrac[h].chn != chn) { g_advFrac[h].chn = chn; g_advFrac[h].frac = 0.0f; }
    float t = (float)ms * p + g_advFrac[h].frac;
    int whole = (int)t;
    g_advFrac[h].frac = t - (float)whole;
    return whole;
}

static int WR_THISCALL hk_adv_base(void *c, int ms, int *pl) { return o_adv_base(c, wrml_chn_scale_ms(c, ms), pl); }
static int WR_THISCALL hk_adv_sph(void *c, int ms, int *pl)  { return o_adv_sph(c, wrml_chn_scale_ms(c, ms), pl); }
static int WR_THISCALL hk_adv_3d(void *c, int ms, int *pl)   { return o_adv_3d(c, wrml_chn_scale_ms(c, ms), pl); }

#ifdef WRML_SELFTEST
void wrml_st_buf_played(void *buf) { buf_set_pitch(buf, g_pitch); remember(buf); }
#endif

int wrml_sound_pitch(float pitch)
{
    if (pitch < 0.05f) pitch = 0.05f;
    if (pitch > 4.0f) pitch = 4.0f;
    if (pitch == g_pitch) return g_pitchOk;
    g_pitch = pitch;
    const DWORD now = GetTickCount();
    for (int i = 0; i < RECENT_BUF; ++i) {
        void *b = g_recent[i].buf;
        if (!b || now - g_recent[i].t > 5000) continue;
        const uint32_t vt = *(uint32_t *)b;
        if (vt != VT_SND_BUFFER && vt != VT_SND_STR_BUFFER) { g_recent[i].buf = NULL; continue; }
        if (is_exempt(b)) continue;
        buf_set_pitch(b, pitch);
    }
    return g_pitchOk;
}
float wrml_sound_get_pitch(void) { return g_pitch; }

static FILETIME g_sndDirStamp;
static int      g_sndDirCount = -1;
static float    g_sndScanTimer;
static int      g_sndRetry;

int wrml_sound_rescan(void)
{
    uint8_t *mgr = (uint8_t *)GV(void *, G_SNM_MANAGER);
    if (!mgr) return 0;
    void **tab = (void **)WR_PTR(mgr, 0x14C);
    if (!tab) return 0;
    int changed = 0;
    g_sndRetry = 0;
    for (int i = 0; i < 400; ++i) {
        uint8_t *e = (uint8_t *)tab[i];
        if (!e || !(WR_U32(e, 0) & 0x2000u)) continue;
        const char *name = (const char *)e + 4;
        const char *mapped = wrml_sound_mapped(name);
        const char *p = wrml_sound_local(mapped);
        char found[MAX_PATH];
        if (p) snprintf(found, sizeof found, "%s", p);
        else {
            char nb[64];
            snprintf(nb, sizeof nb, "%s", mapped);
            const char *g = ((FindFn)(uintptr_t)F_FIND_DISC)((char *)mgr + 4, nb, (char *)mgr + 0x108);
            if (!g) continue;
            snprintf(found, sizeof found, "%s", g);
        }
        char *path = (char *)e + 0x44;
        WIN32_FILE_ATTRIBUTE_DATA fa;
        if (!_stricmp(path, found)) continue;

        int busy = 0;
        for (int k = 0; k < 4; ++k) if (WR_U32(e, 0x148 + 12 * k) & 1u) busy = 1;
        if (busy) { ++g_sndRetry; continue; }
        ((void (WR_THISCALL *)(void *))(uintptr_t)F_SND_INVALIDATE)(e);
        snprintf(path, MAX_PATH, "%s", found);
        if (GetFileAttributesExA(found, GetFileExInfoStandard, &fa))
            WR_I32(e, 0x178) = (int32_t)((float)fa.nFileSizeLow * 0.02267573f);
        wrml_log("wrml", "sound \"%s\" now from %s", name, found);
        ++changed;
    }
    return changed;
}

void wrml_sound_frame(float realDt)
{
    g_sndScanTimer += realDt;
    if (g_sndScanTimer < 1.5f || !g_soundDir[0]) return;
    g_sndScanTimer = 0.0f;
    char pat[MAX_PATH];
    snprintf(pat, sizeof pat, "%s\\*.wav", g_soundDir);
    WIN32_FIND_DATAA fd;
    FILETIME newest = { 0, 0 };
    int n = 0;
    HANDLE h = FindFirstFileA(pat, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            ++n;
            if (CompareFileTime(&fd.ftLastWriteTime, &newest) > 0) newest = fd.ftLastWriteTime;
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    const int first = g_sndDirCount < 0;
    const int moved = n != g_sndDirCount || CompareFileTime(&newest, &g_sndDirStamp) != 0;
    g_sndDirCount = n;
    g_sndDirStamp = newest;
    if (first || (!moved && !g_sndRetry)) return;
    int c = wrml_sound_rescan();
    if (c) wrml_con_print("mods\\sounds changed: %d sound(s) reloaded", c);
}

#ifdef WRML_SELFTEST
int wrml_st_pitch_ok(void) { return g_pitchOk; }
#endif

int wrml_sound_init(const char *modsDir)
{
    snprintf(g_soundDir, sizeof g_soundDir, "%s\\sounds", modsDir);
    snprintf(g_musicDir, sizeof g_musicDir, "%s\\music", modsDir);
    int ok = wrml_detour(DT_SND_PLAY, DT_SND_PLAY_BYTES, DT_SND_PLAY_STEAL, DT_SND_PLAY_RELOC,
                         (void *)hk_play, (void **)&t_play);
    ok &= wrml_redirect_call(CS_SND_FIND_DISC, CS_SND_FIND_DISC_TARGET, (void *)hk_find);
    ok &= wrml_redirect_call(CS_MUS_FIND_DISC, CS_MUS_FIND_DISC_TARGET, (void *)hk_mus_find);
    ok &= wrml_hook_vtable(VT_SND_LOW, VS_SND_SET_MUSIC, 0x004AAD30u, (void *)hk_set_music, (void **)&o_set_music);
    if (GetPrivateProfileIntA("wrml", "sound_pitch", 1, wrml_ini_path())) {
        static const uint32_t caps = 0x00020092u, pitched = 0x000200B2u;
        g_pitchOk = wrml_patch(SITE_SND_BUF_CAPS, &caps, &pitched, 4)
                 && wrml_hook_vtable(VT_SND_BUFFER, VS_SBUF_PLAY, 0x004A9FA0u, (void *)hk_buf_play, (void **)&o_buf_play)
                 && wrml_hook_vtable(VT_SND_STR_BUFFER, VS_SSBUF_PLAY, 0x004A9FA0u, (void *)hk_sbuf_play, (void **)&o_sbuf_play);
        if (!g_pitchOk) wrml_log("wrml", "sound pitch unavailable");
        else if (!(wrml_hook_vtable(VT_SND_CHN, VS_CHN_ADVANCE, 0x004A2800u, (void *)hk_adv_base, (void **)&o_adv_base)
                && wrml_hook_vtable(VT_SND_CHN_SPH, VS_CHN_ADVANCE, 0x004A2800u, (void *)hk_adv_sph, (void **)&o_adv_sph)
                && wrml_hook_vtable(VT_SND_CHN_3D, VS_CHN_ADVANCE, 0x004A2800u, (void *)hk_adv_3d, (void **)&o_adv_3d)))
            wrml_log("wrml", "sound clocks not hooked: pitched sounds may end early or repeat");
    }
    return ok;
}
