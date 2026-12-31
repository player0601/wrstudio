#include "wrml.h"
#include "wr_addr.h"
#include "wp_logic.h"
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <stdarg.h>
#include <stddef.h>

#define MOD "willpayne"
#define INI "willpayne.ini"

static const WRML_API *api;
static wpConfig C;
static wpState  S;
static int tok;

static int kBT, kSD, kDodge, kRoll, kPK;
static int creditAllKills, comboMessages, pkMessages, protectAllDamage;
static float rollFriction;
static uint32_t tintARGB, btColor;
static int hudMeter, hudPainkillers;
static void *btIcon, *pkIcon;
static char btIconName[64], pkIconName[64];
static int iconsLoaded;

static int  pendingLoad;
static float loadedMeter;
static int  loadedPk;

static uint32_t rng = 0x2545F491u;
static float rand01(void)
{
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return (float)(rng & 0xFFFFFF) / 16777216.0f;
}

typedef void (WR_THISCALL *VecFn)(void *, WRML_V3 *);
typedef void (WR_THISCALL *VoidFn)(void *);
typedef void (WR_THISCALL *SetTextFn)(void *, const wchar_t *, int);

static float *health(void *p) { return &WR_F32(p, OFS_HEALTH); }
static WRML_V3 *vel(void *p)  { return (WRML_V3 *)((uint8_t *)p + OFS_PLR_VEL); }

static void *cur_weapon(void *p)
{
    void **arr = (void **)WR_PTR(p, OFS_PLR_WEAPONS);
    int i = WR_I32(p, OFS_PLR_CUR_WPN);
    return (arr && i >= 0 && i < 11) ? arr[i] : NULL;
}

static void reload_weapon(void *p)
{
    void *w = cur_weapon(p);
    if (!w) return;
    const int clip = WR_I32(w, OFS_WPN_CLIP), size = WR_I32(w, OFS_WPN_CLIPSIZE);
    if (clip < 0 || size <= 0 || clip >= size) return;
    ((VoidFn)(uintptr_t)F_WPN_RECHARGE)(w);
    api->Log(MOD, "shootdodge reload: clip %d -> %d", clip, WR_I32(w, OFS_WPN_CLIP));
}

static void facing(void *p, float *fx, float *fz, float *rx, float *rz)
{
    void *anim = WR_PTR(p, OFS_ENT_ANIM);
    WRML_V3 d = { 0, 0, 1 }, r = { 1, 0, 0 };
    if (anim) {
        ((VecFn)(uintptr_t)F_ANIM_GET_DIR)(anim, &d);
        ((VecFn)(uintptr_t)F_ANIM_GET_RIGHT)(anim, &r);
    }
    *fx = d.x; *fz = d.z; *rx = r.x; *rz = r.z;
}

static void msg(float secs, const wchar_t *fmt, ...)
{
    wchar_t b[128];
    va_list ap;
    va_start(ap, fmt);
    _vsnwprintf(b, 127, fmt, ap);
    va_end(ap);
    b[127] = 0;
    api->ShowMessage(b, secs);
}

static int on_frame_pre(int ev, void *args, void *user)
{
    WRML_FrameArgs *a = (WRML_FrameArgs *)args;
    void *p = a->player;

    if (pendingLoad) {
        S.meter = loadedMeter;
        S.painkillers = loadedPk;
        pendingLoad = 0;
    }

    const uint32_t mf = WR_U32(p, OFS_PLR_MOVEFLAGS);
    if (mf & 2u) {
        S.btOn = 0;
        S.move = WP_MV_NONE;
        api->RequestWorldScale(tok, 1.0f);
        api->RequestPlayerScale(tok, 0.0f);
        return 0;
    }

    const int active = api->GameplayActive();
    const int onGround = WR_F32(p, OFS_PLR_FLOOR_HEIGHT) < 0.05f;
    const int canMove = active && !(mf & 0xC00u);

    if (active) {
        if (api->KeyPressed(kBT)) {
            const int was = S.btOn;
            if (wp_toggle_bt(&S, &C) == was && !was)
                msg(1.5f, L"Bullet Time: not enough meter");
        }
        if (canMove) {
            const float fwd  = (float)(api->ActionOn(C_ACT_FORWARD) - api->ActionOn(C_ACT_BACK));
            const float side = (float)(api->ActionOn(C_ACT_RIGHT) - api->ActionOn(C_ACT_LEFT));
            float fx, fz, rx, rz;
            wpMove want = WP_MV_NONE;
            if      (api->KeyPressed(kSD))    want = WP_MV_SHOOTDODGE;
            else if (api->KeyPressed(kDodge)) want = WP_MV_DODGE;
            else if (api->KeyPressed(kRoll))  want = WP_MV_ROLL;
            if (want != WP_MV_NONE) {
                facing(p, &fx, &fz, &rx, &rz);
                wp_start_move(&S, &C, want, fwd, side, fx, fz, rx, rz);
            }
        }
        if (api->KeyPressed(kPK)) {
            if (wp_use_painkiller(&S, &C, *health(p))) {
                if (pkMessages) msg(1.5f, L"Painkiller  (%d left)", S.painkillers);
            } else if (pkMessages && S.painkillers <= 0) {
                msg(1.5f, L"No painkillers");
            }
        }
    } else {
        void *cin = *(void **)(uintptr_t)G_SYS_CINEMA;
        const int cutscene = (cin && (*((uint8_t *)cin + 0x80) & 1)) ||
                             (mf & 0x400000u) ||
                             (*(uint32_t *)(uintptr_t)G_APPSTATE & 0x1800u) ||
                             !api->IsSinglePlayer();
        if (cutscene) { S.btOn = 0; S.move = WP_MV_NONE; }
    }

    const float heal = wp_tick(&S, &C, a->realDt, onGround, *health(p));
    if (heal > 0.0f) *health(p) += heal;

    if (S.hopPending) {
        vel(p)->y = wp_hop_velocity(&C, S.move);
        S.hopPending = 0;
    }
    if (S.reloadPending) {
        reload_weapon(p);
        S.reloadPending = 0;
    }
    float vx, vz;
    if (wp_move_velocity(&S, &C, &vx, &vz)) {
        if (S.move == WP_MV_ROLL && onGround && rollFriction > 0.0f) {
            const float pdt = a->realDt * (C.btPlayerScale > 0 ? C.btPlayerScale : 1.0f);
            vx += S.dirX * rollFriction * pdt;
            vz += S.dirZ * rollFriction * pdt;
        }
        vel(p)->x = vx;
        vel(p)->z = vz;
    }

    api->RequestWorldScale(tok, wp_world_scale(&S, &C));
    api->RequestPlayerScale(tok, wp_player_scale(&S, &C));
    return 0;
}

static int on_frame_post(int ev, void *args, void *user)
{
    WRML_FrameArgs *a = (WRML_FrameArgs *)args;
    if (tintARGB && wp_world_scale(&S, &C) < 1.0f &&
        WR_F32(a->player, 0x347) < 0.0f)
        api->ScreenTint(tintARGB);
    return 0;
}

static int on_npc_death(int ev, void *args, void *user)
{
    WRML_DeathArgs *a = (WRML_DeathArgs *)args;
    if (!a->killedByPlayer && !creditAllKills) return 0;
    const float g = wp_on_kill(&S, &C);
    if (comboMessages && S.combo >= 2 && g > 0.0f)
        msg(1.2f, L"x%d  Bullet Time +%d", S.combo, (int)(g + 0.5f));
    return 0;
}

static int on_damage(int ev, void *args, void *user)
{
    WRML_DamageArgs *a = (WRML_DamageArgs *)args;
    if (S.move == WP_MV_NONE || S.move == WP_MV_RECOVER) return 0;
    if (a->type == 4 && !protectAllDamage) return 0;
    if (wp_evades(&S, &C, rand01())) { a->cancel = 1; return 0; }
    *a->amount *= wp_damage_mult(&S, &C);
    return 0;
}

static float lastRefuseMsg;

static int on_pick_health(int ev, void *args, void *user)
{
    WRML_PickArgs *a = (WRML_PickArgs *)args;
    const int r = wp_pick_health(&S, &C, a->amount);
    if (r == WP_PICK_VANILLA) return 0;
    a->handled = 1;
    a->result = r;
    if (r == WP_PICK_CONSUME) {
        WR_U32(a->player, 0xF8) |= 0x4000u;
        if (pkMessages) msg(2.0f, L"Painkillers  x%d", S.painkillers);
    } else if (pkMessages && lastRefuseMsg <= 0.0f) {
        msg(1.5f, L"Painkillers full (%d)", C.pkMax);
        lastRefuseMsg = 2.0f;
    }
    return 0;
}

static int on_pick_armor(int ev, void *args, void *user)
{
    WRML_PickArgs *a = (WRML_PickArgs *)args;
    const float before = S.meter;
    const int r = wp_pick_armor(&S, &C, a->amount);
    if (r == WP_PICK_VANILLA) return 0;
    a->handled = 1;
    a->result = r;
    if (r == WP_PICK_CONSUME) {
        WR_U32(a->player, 0xF8) |= 0x8000u;
        msg(2.0f, L"Bullet Time +%d", (int)(S.meter - before + 0.5f));
    }
    return 0;
}

static float savedArmor;
static int   savedPulse, shownBt = -1, shownPk = -1, forceRedraw;

static void *armor_elem(void *hud) { return WR_PTR(hud, OFS_HUD_ARMOR_BAR); }

static int on_hud_pre(int ev, void *args, void *user)
{
    WRML_HudArgs *a = (WRML_HudArgs *)args;
    if (!iconsLoaded) {
        iconsLoaded = 1;
        btIcon = btIconName[0] ? api->LoadTexture(btIconName) : NULL;
        pkIcon = pkIconName[0] ? api->LoadTexture(pkIconName) : NULL;
    }
    if (!hudMeter) return 0;
    void *el = armor_elem(a->hud);
    savedArmor = WR_F32(a->player, OFS_PLR_ARMOR);
    savedPulse = el ? WR_I32(el, OFS_UIEL_PULSE) : 0;
    WR_F32(a->player, OFS_PLR_ARMOR) = (float)(int)(S.meter + 0.5f);
    forceRedraw = (shownBt != S.btOn);
    if (forceRedraw)
        WR_I32(a->hud, OFS_HUD_ARMOR_CACHE) = -12345;
    return 0;
}

static int on_hud_post(int ev, void *args, void *user)
{
    WRML_HudArgs *a = (WRML_HudArgs *)args;
    if (hudMeter) {
        void *el = armor_elem(a->hud);
        WR_F32(a->player, OFS_PLR_ARMOR) = savedArmor;
        if (el) {
            void *re = WR_PTR(el, OFS_UIEL_RENDER);
            if (!S.meterGained && !forceRedraw) WR_I32(el, OFS_UIEL_PULSE) = savedPulse;
            if (re) {
                if (S.btOn && btColor) WR_U32(re, OFS_RELEM_COLOR) = btColor;
                if (btIcon) WR_PTR(re, OFS_RELEM_TEX) = btIcon;
            }
        }
        shownBt = S.btOn;
    }

    if (hudPainkillers && C.pkEnabled) {
        void *el = WR_PTR(a->hud, OFS_HUD_KEY_BAR);
        if (el) {
            void *re = WR_PTR(el, OFS_UIEL_RENDER);
            WR_U32(el, OFS_UIEL_FLAGS) &= ~0x2000u;
            if (re) {
                void *tex = pkIcon ? pkIcon : WR_PTR(a->hud, OFS_HUD_HEALTH_TEX);
                if (tex) WR_PTR(re, OFS_RELEM_TEX) = tex;
                if (S.painkillers != shownPk) {
                    wchar_t b[16];
                    _snwprintf(b, 15, L"%d", S.painkillers);
                    b[15] = 0;
                    WR_U32(re, OFS_RELEM_FLAGS) &= ~8u;
                    ((SetTextFn)(uintptr_t)F_RELEM_SET_TEXTW)(re, b, 0x7FFFFFFF);
                    if (shownPk >= 0 && WR_I32(el, OFS_UIEL_PULSE) >= 0) WR_I32(el, OFS_UIEL_PULSE) = 1;
                    shownPk = S.painkillers;
                }
            }
        }
    }
    if (lastRefuseMsg > 0.0f) lastRefuseMsg -= api->RealDt();
    return 0;
}

typedef struct { uint32_t magic, ver; float meter; int32_t painkillers; } Blob;

static int on_reset(int ev, void *args, void *user)
{
    if (pendingLoad) return 0;
    wp_reset(&S, &C);
    shownPk = -1;
    api->Log(MOD, "new game: meter %.0f, painkillers %d", S.meter, S.painkillers);
    return 0;
}

static int on_save(int ev, void *args, void *user)
{
    Blob b = { 0x59415057u  , 1u, S.meter, S.painkillers };
    api->SidecarPut(MOD, &b, sizeof b);
    return 0;
}

static int on_load(int ev, void *args, void *user)
{
    Blob b;
    memset(&b, 0, sizeof b);
    if (api->SidecarGet(MOD, &b, sizeof b) == (int)sizeof b && b.magic == 0x59415057u && b.ver == 1u) {
        loadedMeter = b.meter;
        loadedPk = b.painkillers;
    } else {
        loadedMeter = C.meterStart;
        loadedPk = C.pkStart;
    }
    if (loadedPk < 0) loadedPk = 0;
    if (loadedPk > C.pkMax) loadedPk = C.pkMax;
    if (loadedMeter < 0) loadedMeter = 0;
    if (loadedMeter > C.meterMax) loadedMeter = C.meterMax;
    S.btOn = 0;
    S.move = WP_MV_NONE;
    pendingLoad = 1;
    shownPk = -1;
    return 0;
}

static int key(const char *name, const char *def)
{
    char b[32];
    api->IniString(INI, "keys", name, def, b, sizeof b);
    int k = api->ParseKey(b);
    if (k < 0 && b[0] && _stricmp(b, "none"))
        api->Log(MOD, "unknown key '%s' for %s", b, name);
    return k;
}

#define F(sec, k, field) C.field = api->IniFloat(INI, sec, k, C.field)
#define I(sec, k, field) C.field = api->IniInt(INI, sec, k, C.field)

static void load_config(void)
{
    wp_default_config(&C);
    kBT    = key("bullet_time", "Q");
    kSD    = key("shootdodge",  "LALT");
    kDodge = key("dodge",       "V");
    kRoll  = key("roll",        "X");
    kPK    = key("painkiller",  "H");

    F("bullet_time", "world_speed", btWorldScale);
    F("bullet_time", "player_speed", btPlayerScale);
    F("bullet_time", "meter_max", meterMax);
    F("bullet_time", "meter_start", meterStart);
    F("bullet_time", "drain_per_second", drainPerSec);
    F("bullet_time", "min_to_activate", minToActivate);
    F("bullet_time", "passive_regen", passiveRegen);
    F("bullet_time", "passive_regen_cap", passiveRegenCap);
    F("bullet_time", "kill_gain", killGain);
    F("bullet_time", "combo_window", comboWindow);
    F("bullet_time", "combo_bonus", comboBonus);
    F("bullet_time", "combo_max_mult", comboMaxMult);
    F("bullet_time", "armor_to_meter", armorToMeter);
    creditAllKills = api->IniInt(INI, "bullet_time", "credit_all_kills", 0);
    comboMessages  = api->IniInt(INI, "bullet_time", "combo_messages", 1);
    tintARGB       = (uint32_t)api->IniInt(INI, "bullet_time", "screen_tint", (int)0x30402810);

    F("shootdodge", "speed", sdSpeed);
    F("shootdodge", "hop", sdHop);
    F("shootdodge", "min_time", sdMinTime);
    F("shootdodge", "max_time", sdMaxTime);
    F("shootdodge", "recovery", sdRecovery);
    F("shootdodge", "cooldown", sdCooldown);
    F("shootdodge", "world_speed", sdWorldScale);
    F("shootdodge", "damage_mult", sdDamageMult);
    F("shootdodge", "evade_chance", sdEvadeChance);
    I("shootdodge", "reload", sdReload);

    F("dodge", "speed", dodgeSpeed);
    F("dodge", "hop", dodgeHop);
    F("dodge", "time", dodgeTime);
    F("dodge", "cooldown", dodgeCooldown);
    F("dodge", "damage_mult", dodgeDamageMult);
    I("dodge", "allow_forward", dodgeAllowForward);

    F("roll", "speed", rollSpeed);
    F("roll", "time", rollTime);
    F("roll", "cooldown", rollCooldown);
    F("roll", "damage_mult", rollDamageMult);
    rollFriction = api->IniFloat(INI, "roll", "friction_compensation", 200.0f);

    I("painkillers", "enabled", pkEnabled);
    I("painkillers", "max", pkMax);
    I("painkillers", "start", pkStart);
    F("painkillers", "heal", pkHeal);
    F("painkillers", "heal_time", pkHealTime);
    F("painkillers", "cooldown", pkCooldown);
    F("painkillers", "health_cap", healthCap);
    I("painkillers", "small_health_vanilla", pkSmallPasses);
    I("painkillers", "mega_health_vanilla", pkMegaPasses);
    pkMessages = api->IniInt(INI, "painkillers", "messages", 1);

    protectAllDamage = api->IniInt(INI, "dodge", "protect_all_damage_types", 0);

    hudMeter       = api->IniInt(INI, "hud", "meter_in_armor_slot", 1);
    hudPainkillers = api->IniInt(INI, "hud", "painkillers_in_key_slot", 1);
    btColor        = (uint32_t)api->IniInt(INI, "hud", "meter_color_active", (int)0xFFFFC040);
    api->IniString(INI, "hud", "meter_icon", "", btIconName, sizeof btIconName);
    api->IniString(INI, "hud", "painkiller_icon", "", pkIconName, sizeof pkIconName);
}

WRML_EXPORT int __cdecl wrmlModInit(const WRML_API *a, WRML_MODINFO *info)
{
    if (a->version < 1 || a->size < offsetof(WRML_API, ConPrint)) return 0;
    api = a;
    strcpy(info->name, "WILL PAYNE");
    strcpy(info->version, "0.1");
    strcpy(info->author, "WRML");

    load_config();
    wp_reset(&S, &C);
    tok = api->NewTimeToken();

    api->Subscribe(WRML_EV_PLAYER_FRAME_PRE, on_frame_pre, NULL);
    api->Subscribe(WRML_EV_PLAYER_FRAME_POST, on_frame_post, NULL);
    api->Subscribe(WRML_EV_NPC_DEATH, on_npc_death, NULL);
    api->Subscribe(WRML_EV_PLAYER_DAMAGE, on_damage, NULL);
    api->Subscribe(WRML_EV_PICK_HEALTH, on_pick_health, NULL);
    api->Subscribe(WRML_EV_PICK_ARMOR, on_pick_armor, NULL);
    api->Subscribe(WRML_EV_HUD_PRE, on_hud_pre, NULL);
    api->Subscribe(WRML_EV_HUD_POST, on_hud_post, NULL);
    api->Subscribe(WRML_EV_PLAYER_RESET, on_reset, NULL);
    api->Subscribe(WRML_EV_SAVE, on_save, NULL);
    api->Subscribe(WRML_EV_LOAD, on_load, NULL);

    api->Log(MOD, "keys: BT %d, shootdodge %d, dodge %d, roll %d, painkiller %d",
             kBT, kSD, kDodge, kRoll, kPK);
    return 1;
}

WRML_EXPORT void __cdecl wpDebug(wpState **state, wpConfig **config)
{
    if (state) *state = &S;
    if (config) *config = &C;
}
