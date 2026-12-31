#pragma once
#include <stdint.h>
#include <wchar.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WRML_API_VERSION 2

enum {
    WRML_EV_PLAYER_FRAME_PRE = 1,
    WRML_EV_PLAYER_FRAME_POST,
    WRML_EV_PLAYER_INPUT_POST,
    WRML_EV_HUD_PRE,
    WRML_EV_HUD_POST,
    WRML_EV_NPC_DEATH,
    WRML_EV_PLAYER_DAMAGE,
    WRML_EV_PICK_HEALTH,
    WRML_EV_PICK_ARMOR,
    WRML_EV_PLAYER_RESET,
    WRML_EV_POWERUP_KEY,
    WRML_EV_SAVE,
    WRML_EV_LOAD,

    WRML_EV_RENDER_2D,
    WRML_EV_WEAPON_FIRE,
    WRML_EV_MESSAGE,
    WRML_EV_SOUND_PLAY,
    WRML_EV_PLAYER_JUMP,
    WRML_EV_PLAYER_LAND,
    WRML_EV_LEVEL_START,
    WRML_EV_WEAPON_SHOOT,
    WRML_EV_MUSIC,
    WRML_EV_COUNT
};

typedef struct { float x, y, z; } WRML_V3;

typedef struct {
    void  *player;
    float  realDt;
    float  worldDt;
    float  playerDt;
} WRML_FrameArgs;

typedef struct { void *hud; void *player; } WRML_HudArgs;

typedef struct {
    void   *npc;
    void   *damage;
    int     killedByPlayer;
    int     damageType;
} WRML_DeathArgs;

typedef struct {
    void  *player;
    void  *damage;
    int    type;
    float *amount;
    int    cancel;
} WRML_DamageArgs;

typedef struct {
    void  *player;
    float  amount;
    int    handled;
    int    result;
} WRML_PickArgs;

typedef struct { void *player; } WRML_PlayerArgs;

typedef struct {
    void *player;
    int   index;
    int   handled;
} WRML_PowerupArgs;

typedef struct { const char *path; int ok; } WRML_SaveArgs;

typedef struct { int screenW, screenH; } WRML_RenderArgs;

typedef struct {
    void *player;
    void *weapon;
    int   index;
    int   suppressKick;
} WRML_WeaponArgs;

typedef struct {
    const char *name;
    int         cancel;
} WRML_MusicArgs;

typedef struct {
    void    *player;
    void    *weapon;
    int      index;
    WRML_V3  origin;
    WRML_V3  dir;
    int      cancel;
} WRML_ShotArgs;

typedef struct {
    void *target;
    int   id;
    void *data;
    void *from;
    int   cancel;
} WRML_MsgArgs;

typedef struct {
    const char *name;
    void *channel;
    void *descr;
    int   cancel;
} WRML_SoundArgs;

typedef void (*WRML_CmdFn)(int argc, const char **argv, const char *args, void *user);

enum { WRML_BLOCK_NONE = 0, WRML_BLOCK_NUMBERS = 1, WRML_BLOCK_ALL = 2 };

enum { WRML_PHYS_GRAVITY,
       WRML_PHYS_GRAVITY_WATER,
       WRML_PHYS_WALK_SPEED,
       WRML_PHYS_WALK_ACCEL,
       WRML_PHYS_RUN_SPEED,
       WRML_PHYS_RUN_ACCEL,
       WRML_PHYS_JUMP_SPEED,
       WRML_PHYS_GROUND_FRICTION,
       WRML_PHYS_PITCH_MAX,
       WRML_PHYS_PITCH_MIN,
       WRML_PHYS_COUNT };

enum { WRML_TEXT_LEFT = 0, WRML_TEXT_CENTER = 1, WRML_TEXT_RIGHT = 2 };
enum { WRML_FONT_SMALL = 0, WRML_FONT_BIG = 1, WRML_FONT_HUGE = 2 };

typedef int (*WRML_Handler)(int event, void *args, void *user);

typedef struct {
    char name[32];
    char version[16];
    char author[32];
} WRML_MODINFO;

typedef struct WRML_API {
    uint32_t size;
    uint32_t version;
    const char *gameBuild;
    const char *gameDir;

    void (*Log)(const char *mod, const char *fmt, ...);

    int  (*Subscribe)(int event, WRML_Handler fn, void *user);

    int  (*HookVTable)(uint32_t vtbl, int slot, uint32_t expect, void *fn, void **orig);
    int  (*RedirectCall)(uint32_t site, uint32_t expectTarget, void *fn);
    int  (*Detour)(uint32_t addr, const uint8_t *expect, int stealLen, uint32_t relMask,
                    void *fn, void **trampoline);
    int  (*Patch)(uint32_t addr, const void *expect, const void *bytes, int len);

    int   (*NewTimeToken)(void);
    void  (*RequestWorldScale)(int token, float scale);
    void  (*RequestPlayerScale)(int token, float scale);
    float (*WorldScale)(void);
    float (*RealDt)(void);

    int  (*KeyDown)(int dik);
    int  (*KeyPressed)(int dik);
    int  (*KeyReleased)(int dik);
    int  (*ParseKey)(const char *name);
    int  (*ActionOn)(int action);
    int  (*GameplayActive)(void);

    int   (*IniInt)(const char *ini, const char *sec, const char *key, int def);
    float (*IniFloat)(const char *ini, const char *sec, const char *key, float def);
    int   (*IniString)(const char *ini, const char *sec, const char *key,
                       const char *def, char *out, int outLen);

    void *(*Player)(void);
    int   (*IsSinglePlayer)(void);
    void  (*ShowMessage)(const wchar_t *text, float seconds);
    void *(*LoadTexture)(const char *name);
    void  (*ScreenTint)(uint32_t argb);

    int  (*SidecarPut)(const char *key, const void *data, int len);
    int  (*SidecarGet)(const char *key, void *data, int len);

    void        (*ConPrint)(const char *fmt, ...);
    int         (*RegisterCommand)(const char *name, WRML_CmdFn fn, void *user, const char *help);
    int         (*UnregisterCommand)(const char *name);
    int         (*ExecCommand)(const char *line);
    int         (*CvarRegister)(const char *name, const char *def, int flags, const char *help);
    int         (*CvarFind)(const char *name);
    const char *(*CvarGetString)(int cvar);
    float       (*CvarGetFloat)(int cvar);
    void        (*CvarSet)(int cvar, const char *value);
    int         (*ConsoleIsOpen)(void);

    void (*BlockGameInput)(int token, int level);
    int  (*ActionPressed)(int action);

    int  (*DrawText)(float x, float y, uint32_t argb, const wchar_t *text, int flags, float scale, int font);
    int  (*DrawImage)(void *texture, float x, float y, float w, float h, uint32_t argb);
    void (*ScreenSize)(int *w, int *h);
    int  (*TextWidth)(const wchar_t *text, float scale, int font);

    int  (*PlaySound)(const char *name, const WRML_V3 *pos, float volumeDb);
    int  (*RemapSound)(const char *from, const char *to);

    void       *(*EntNext)(void *prev);
    int         (*EntIsValid)(void *ent);
    const char *(*EntClassName)(void *ent);
    uint32_t    (*EntTag)(void *ent);
    int         (*DamageEntity)(void *ent, float amount, int type, int byPlayer);
    int         (*EntGetPos)(void *ent, WRML_V3 *out);
    int         (*EntSetPos)(void *ent, const WRML_V3 *pos);
    int         (*TextHeight)(float scale, int font);
    void       *(*SpawnProjectile)(const char *cls, const char *tpl, const WRML_V3 *origin,
                                   const WRML_V3 *dir, float speed, float damage, int byPlayer);

    void       *(*SpawnProjectileEx)(const char *cls, const char *tpl, const WRML_V3 *origin,
                                     const WRML_V3 *dir, float speed, float damage, int byPlayer,
                                     float spin, float linger);

    int         (*ModelCreate)(const char *tpl, const WRML_V3 *pos, const WRML_V3 *dir);
    int         (*ModelMove)(int model, const WRML_V3 *pos, const WRML_V3 *dir);
    int         (*ModelRemove)(int model);
    int         (*ModelAttach)(int model, void *ent, float spin, float linger);
    int         (*EntSetHidden)(void *ent, int hide);

    void       *(*SpawnEntity)(const char *cls, const char *tpl, const WRML_V3 *origin, const WRML_V3 *dir);
    int         (*EntGetDir)(void *ent, WRML_V3 *out);
    int         (*EntSetDir)(void *ent, const WRML_V3 *dir);

    int         (*PhysSet)(int which, float value);
    float       (*PhysGet)(int which);
    void        (*CameraOrigin)(WRML_V3 *out);

    int         (*MusicPlay)(const char *file, float volumeDb, int fade);
    int         (*MusicStop)(void);
    const char *(*MusicCurrent)(void);
    int         (*MusicVolume)(float db);
    int         (*MusicLock)(int lock);

    int         (*RegisterClass)(const char *name, const char *base, const char *tpl);
    int         (*ClassExists)(const char *name);

    int         (*AnimCount)(void *ent);
    const char *(*AnimName)(void *ent, int seq);
    int         (*AnimFind)(void *ent, const char *name);
    int         (*AnimGet)(void *ent, float *time);
    int         (*AnimSet)(void *ent, int seq, float time, int hold);
    void        (*AnimRelease)(void *ent);

    int         (*EntSound)(void *ent, const char *name, int mode, float volumeDb);
    int         (*EntSoundStop)(void *ent);
    int         (*EntSoundPlaying)(void *ent);

    int         (*DomKinds)(void);
    const char *(*DomKind)(int kind, const char **label);
    int         (*DomCount)(int kind);
    int         (*DomInfo)(int kind, int i, const char **name, WRML_V3 *mins, WRML_V3 *maxs);
    int         (*DomPoint)(int kind, int i, int j, float *x, float *z);
    int         (*WorldToScreen)(const WRML_V3 *pos, float *x, float *y);
    int         (*DrawLine3D)(const WRML_V3 *a, const WRML_V3 *b, uint32_t argb);
    float       (*EngineStat)(int which);
    const char *(*LevelName)(void);
    int         (*DebugEvent)(int i, const char **cls, WRML_V3 *pos, float *age);

    int         (*NpcKill)(void *npc, int gib);
    int         (*PlayerRevive)(float health);
    int         (*EntSoundPitch)(void *ent, float pitch);
    int         (*SoundPitch)(float pitch);
    float       (*SoundGetPitch)(void);
    int         (*SoundRescan)(void);
    int         (*MusicRate)(float rate);
    float       (*MusicGetRate)(void);
    float       (*MusicGetVolume)(void);
    int         (*ViewFov)(float degrees);
    float       (*ViewGetFov)(void);
    int         (*ViewWidescreen)(int on);
    int         (*ViewIsWidescreen)(void);
    int         (*HudSet)(const char *element, int what, uint32_t value);
    int         (*HudTexture)(const char *element, void *texture);
    int         (*HudVisible)(const char *element);
    int         (*PainColors)(uint32_t normal, uint32_t shield);
    int         (*DamageFlash)(uint32_t color, float seconds);
    int         (*ShowPain)(uint32_t color, float seconds);
    int         (*WeaponHide)(int hide);
    int         (*WeaponHidden)(void);
    int         (*WeaponTake)(int index);
    int         (*TimeRecord)(int seconds);
    int         (*TimeRewind)(int on, float speed);
    float       (*TimeRecorded)(void);
    int         (*TimeRewinding)(void);
    float       (*ViewMapFov)(float degrees, int cinematic);

    int         (*Trace)(const WRML_V3 *from, const WRML_V3 *to, void *skip, WRML_V3 *hit, void **hitEnt);
    void       *(*AimEnt)(WRML_V3 *point);

    int         (*HudText)(const char *element, const wchar_t *text);
    int         (*HudIcon)(const char *element, void *texture, uint32_t textColor);
    int         (*HudPulse)(const char *element);

    int         (*UiWidescreen)(int mode);
    int         (*ClearVoid)(int on);
    int         (*UiRefresh)(void);
    int         (*UiInfo)(int i, const char **name, const char **cls, float box[4], uint32_t *flags, int *parent, int *depth);
    int         (*HudMove)(const char *element, float dx, float dy, float scale);
    void        (*HudMoveReset)(void);
    int         (*HudScreenBox)(const char *element, float out[4]);
    const char *(*RttiName)(const void *object);
    int         (*MpMode)(void);
    void       *(*MpNextPlayer)(void *prev);

    int         (*TraceEx)(const WRML_V3 *from, const WRML_V3 *to, void *skip, WRML_V3 *hit, void **hitEnt, WRML_V3 *normal);
    int         (*EatWheel)(int on);

    int         (*LayerPlay)(int slot, const char *file, float db, int loop);
    int         (*LayerStop)(int slot);
    int         (*LayerVolume)(int slot, float db, float fadeSeconds);
    float       (*LayerGetVolume)(int slot);
    int         (*LayerPlaying)(int slot);
    int         (*LayerRate)(int slot, float rate);
    int         (*MusicFade)(float db, float seconds);

    int         (*FreezeProjectiles)(int on);

    int         (*ForceAction)(int action, int on);

    int         (*SoundUnpitched)(const char *name, int on);

    int         (*DrawImageUV)(void *texture, float x, float y, float w, float h, float u0, float v0, float u1, float v1, uint32_t argb);
    int         (*ModelAnim)(int model, const char *seq, int loop, float speed);
    int         (*CameraSet)(const WRML_V3 *origin, const WRML_V3 *target);
    int         (*WeaponAnim)(const char *seq, int mode, float time);
    int         (*WeaponAnimFind)(const char *seq);
    float       (*WeaponAnimTime)(float *len);
    int         (*HudHidden)(void);
    int         (*DemoRecord)(const char *name);
    int         (*DemoStop)(void);
    int         (*DemoRecording)(void);
    int         (*SceneDomCount)(const char *sub);
    int         (*SceneDomInfo)(const char *sub, int i, const char **name, WRML_V3 *mins, WRML_V3 *maxs);
    int         (*SceneDomProp)(const char *sub, int i, const char *sec, const char *key, char *out, int len);
    int         (*SceneProp)(const char *sec, const char *key, char *out, int len);
    int         (*Fog)(int on, uint32_t color, float nearZ, float farZ, float intensity);
    int         (*FogSupported)(void);
} WRML_API;
#include <stddef.h>
#define WRML_HAS(api, fn) ((api)->size >= offsetof(WRML_API, fn) + 4 && (api)->fn)

enum { WRML_STAT_ENTITIES, WRML_STAT_SOUND_CHANNELS, WRML_STAT_MODELS, WRML_STAT_CLASSES,
       WRML_STAT_FPS, WRML_STAT_FRAME_MS, WRML_STAT_DOMAINS };

#ifdef __cplusplus
}
#endif

#if defined(__GNUC__) || defined(__clang__)
#  define WR_THISCALL __attribute__((thiscall))
#  define WR_FASTCALL __attribute__((fastcall))
#  define WRML_EXPORT __declspec(dllexport)
#else
#  define WR_THISCALL __thiscall
#  define WR_FASTCALL __fastcall
#  define WRML_EXPORT __declspec(dllexport)
#endif

#define WR_F32(p, ofs)  (*(float    *)((uint8_t *)(p) + (ofs)))
#define WR_I32(p, ofs)  (*(int32_t  *)((uint8_t *)(p) + (ofs)))
#define WR_U32(p, ofs)  (*(uint32_t *)((uint8_t *)(p) + (ofs)))
#define WR_PTR(p, ofs)  (*(void    **)((uint8_t *)(p) + (ofs)))
