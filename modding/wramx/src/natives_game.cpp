#include <windows.h>
#include <set>
#include <map>
#include <cmath>
#include "wramx.h"
#include "wr_addr.h"

#define NATIVE(name) static cell AMX_NATIVE_CALL n_##name(AMX *amx, const cell *params)
#define P(i) params[i]
#define NUMPARAMS ((int)(params[0] / (cell)sizeof(cell)))
#define GV(T, a) (*(T *)(uintptr_t)(a))

static const uint32_t TAG_NPC = 0x244E5043u;

typedef void (WR_THISCALL *VecFn)(void *, WRML_V3 *);
typedef void (WR_THISCALL *CVecFn)(void *, const WRML_V3 *);
typedef void (WR_THISCALL *RotFn)(void *, float, int);
typedef void (WR_THISCALL *TransFn)(void *, const WRML_V3 *, int);
typedef void (WR_THISCALL *VoidFn)(void *);
typedef void (WR_THISCALL *IntIntFn)(void *, int, int);
typedef int  (WR_THISCALL *IntFloatFn)(void *, int, float);
typedef void (WR_THISCALL *FloatFn)(void *, float);
typedef void (WR_THISCALL *IntFn)(void *, int);
typedef void (WR_THISCALL *EntFn)(void *, void *);

static void *vfunc(void *obj, int slot) { return ((void **)WR_PTR(obj, 0))[slot]; }

static void *player() { return g_api->Player(); }
#define NEED_PLAYER(p) void *p = player(); if (!p) return 0

NATIVE(wr_player) { return (cell)(intptr_t)player(); }

NATIVE(wr_get_health) { NEED_PLAYER(p); return f2c(WR_F32(p, OFS_HEALTH)); }
NATIVE(wr_set_health) { NEED_PLAYER(p); WR_F32(p, OFS_HEALTH) = c2f(P(1)); return 1; }
NATIVE(wr_get_armor)  { NEED_PLAYER(p); return f2c(WR_F32(p, OFS_PLR_ARMOR)); }
NATIVE(wr_set_armor)  { NEED_PLAYER(p); WR_F32(p, OFS_PLR_ARMOR) = c2f(P(1)); return 1; }
NATIVE(wr_get_money)  { NEED_PLAYER(p); return f2c(WR_F32(p, OFS_PLR_MONEY)); }
NATIVE(wr_set_money)  { NEED_PLAYER(p); WR_F32(p, OFS_PLR_MONEY) = c2f(P(1)); return 1; }

static void get_vec(AMX *amx, cell addr, const float *src)
{
    cell *o = amx_Address(amx, addr);
    for (int i = 0; i < 3; ++i) o[i] = f2c(src[i]);
}
static void put_vec(AMX *amx, cell addr, float *dst)
{
    cell *o = amx_Address(amx, addr);
    for (int i = 0; i < 3; ++i) dst[i] = c2f(o[i]);
}

NATIVE(wr_get_velocity) { NEED_PLAYER(p); get_vec(amx, P(1), &WR_F32(p, OFS_PLR_VEL)); return 1; }
NATIVE(wr_set_velocity) { NEED_PLAYER(p); put_vec(amx, P(1), &WR_F32(p, OFS_PLR_VEL)); return 1; }
NATIVE(wr_add_velocity)
{
    NEED_PLAYER(p);
    float v[3];
    put_vec(amx, P(1), v);
    for (int i = 0; i < 3; ++i) (&WR_F32(p, OFS_PLR_VEL))[i] += v[i];
    return 1;
}

NATIVE(wr_get_origin)
{
    NEED_PLAYER(p);
    WRML_V3 v;
    if (!g_api->EntGetPos(p, &v)) return 0;
    get_vec(amx, P(1), &v.x);
    return 1;
}
NATIVE(wr_set_origin)
{
    NEED_PLAYER(p);
    WRML_V3 v;
    put_vec(amx, P(1), &v.x);
    return g_api->EntSetPos(p, &v);
}

NATIVE(wr_get_aim_vector)
{
    NEED_PLAYER(p);
    void *anim = WR_PTR(p, OFS_ENT_ANIM);
    if (!anim) return 0;
    WRML_V3 d;
    ((VecFn)(uintptr_t)F_ANIM_GET_DIR)(anim, &d);
    get_vec(amx, P(1), &d.x);
    return 1;
}

NATIVE(wr_get_shot)
{
    if (!g_shot) return 0;
    get_vec(amx, P(1), &g_shot->origin.x);
    get_vec(amx, P(2), &g_shot->dir.x);
    return 1;
}

NATIVE(wr_spawn_projectile)
{
    std::string cls = amx_string(amx, P(1)), tpl = amx_string(amx, P(2));
    WRML_V3 o, d;
    put_vec(amx, P(3), &o.x);
    put_vec(amx, P(4), &d.x);
    if (!g_api->SpawnProjectile) return 0;
    void *e = g_api->SpawnProjectileEx(cls.c_str(), tpl.c_str(), &o, &d, c2f(P(5)), c2f(P(6)),
                                       NUMPARAMS >= 7 ? (int)P(7) : 1,
                                       NUMPARAMS >= 8 ? c2f(P(8)) : 10.0f,
                                       NUMPARAMS >= 9 ? c2f(P(9)) : 1.5f);
    return (cell)(intptr_t)e;
}

static std::vector<int> g_made;
void game_level_end()
{
    for (int h : g_made) g_api->ModelRemove(h);
    g_made.clear();
}
NATIVE(wr_model_create)
{
    std::string t = amx_string(amx, P(1));
    WRML_V3 o, d;
    put_vec(amx, P(2), &o.x);
    put_vec(amx, P(3), &d.x);
    ents_hooks();
    int h = g_api->ModelCreate(t.c_str(), &o, &d);
    if (h) g_made.push_back(h);
    return h;
}
NATIVE(wr_model_move)
{
    WRML_V3 o, d;
    put_vec(amx, P(2), &o.x);
    put_vec(amx, P(3), &d.x);
    return g_api->ModelMove((int)P(1), &o, &d);
}
NATIVE(wr_model_remove) { return g_api->ModelRemove((int)P(1)); }
NATIVE(wr_model_attach)
{
    return g_api->ModelAttach((int)P(1), (void *)(intptr_t)P(2),
                              NUMPARAMS >= 3 ? c2f(P(3)) : 0.0f, NUMPARAMS >= 4 ? c2f(P(4)) : 0.0f);
}
NATIVE(wr_ent_set_hidden) { return g_api->EntSetHidden((void *)(intptr_t)P(1), (int)P(2)); }

NATIVE(wr_spawn_ent)
{
    std::string cls = amx_string(amx, P(1)), tpl = amx_string(amx, P(2));
    WRML_V3 o, d = { 0, 0, 1 };
    put_vec(amx, P(3), &o.x);
    if (NUMPARAMS >= 4) put_vec(amx, P(4), &d.x);
    return (cell)(intptr_t)g_api->SpawnEntity(cls.c_str(), tpl.c_str(), &o, &d);
}
NATIVE(wr_get_ent_dir)
{
    WRML_V3 d;
    if (!g_api->EntGetDir((void *)(intptr_t)P(1), &d)) return 0;
    get_vec(amx, P(2), &d.x);
    return 1;
}
NATIVE(wr_set_ent_dir)
{
    WRML_V3 d;
    put_vec(amx, P(2), &d.x);
    return g_api->EntSetDir((void *)(intptr_t)P(1), &d);
}
NATIVE(wr_get_camera_origin)
{
    WRML_V3 o;
    g_api->CameraOrigin(&o);
    get_vec(amx, P(1), &o.x);
    return 1;
}

NATIVE(wr_music_play)
{
    std::string f = amx_string(amx, P(1));
    return g_api->MusicPlay(f.c_str(), NUMPARAMS >= 2 ? c2f(P(2)) : 0.0f, NUMPARAMS >= 3 ? (int)P(3) : 1);
}
NATIVE(wr_music_stop) { return g_api->MusicStop(); }
NATIVE(wr_music_current)
{
    const char *n = g_api->MusicCurrent();
    amx_set_string(amx, P(1), n ? n : "", (int)P(2));
    return n && *n;
}
NATIVE(wr_music_volume) { return g_api->MusicVolume(c2f(P(1))); }
NATIVE(wr_music_lock) { return g_api->MusicLock((int)P(1)); }

NATIVE(wr_register_class)
{
    std::string n = amx_string(amx, P(1)), b = amx_string(amx, P(2));
    std::string t = NUMPARAMS >= 3 ? amx_string(amx, P(3)) : std::string();
    return g_api->RegisterClass(n.c_str(), b.c_str(), t.c_str());
}
NATIVE(wr_class_exists) { return g_api->ClassExists(amx_string(amx, P(1)).c_str()); }

static void *E(cell c) { return (void *)(intptr_t)c; }
NATIVE(wr_anim_count) { return g_api->AnimCount(E(P(1))); }
NATIVE(wr_anim_name)
{
    const char *n = g_api->AnimName(E(P(1)), (int)P(2));
    amx_set_string(amx, P(3), n ? n : "", (int)P(4));
    return n && *n;
}
NATIVE(wr_anim_find) { return g_api->AnimFind(E(P(1)), amx_string(amx, P(2)).c_str()); }
NATIVE(wr_anim_get)
{
    float t = 0.0f;
    int s = g_api->AnimGet(E(P(1)), &t);
    if (NUMPARAMS >= 2) *amx_ref(amx, P(2)) = f2c(t);
    return s;
}
NATIVE(wr_anim_set)
{
    return g_api->AnimSet(E(P(1)), (int)P(2), NUMPARAMS >= 3 ? c2f(P(3)) : 0.0f, NUMPARAMS >= 4 ? (int)P(4) : 0);
}
NATIVE(wr_anim_release) { g_api->AnimRelease(E(P(1))); return 1; }

NATIVE(wr_revive) { return g_api->PlayerRevive(NUMPARAMS >= 1 ? c2f(P(1)) : 100.0f); }
NATIVE(wr_ent_sound_pitch) { return g_api->EntSoundPitch(E(P(1)), c2f(P(2))); }
NATIVE(wr_hide_weapon) { return g_api->WeaponHide((int)P(1)); }
NATIVE(wr_weapon_hidden) { return g_api->WeaponHidden(); }
NATIVE(wr_take_weapon) { return g_api->WeaponTake((int)P(1)); }

NATIVE(wr_trace_line)
{
    WRML_V3 a, b, h;
    put_vec(amx, P(1), &a.x);
    put_vec(amx, P(2), &b.x);
    void *skip = nullptr;
    cell sk = NUMPARAMS >= 5 ? P(5) : -1;
    if (sk == -1) skip = g_api->Player();
    else if (sk) skip = E(sk);
    void *he = nullptr;
    int r = g_api->Trace(&a, &b, skip, &h, &he);
    get_vec(amx, P(3), &h.x);
    if (NUMPARAMS >= 4) if (cell *o = amx_Address(amx, P(4))) *o = (cell)(intptr_t)he;
    return r;
}

NATIVE(wr_trace_normal)
{
    WRML_V3 a, b, h, n;
    put_vec(amx, P(1), &a.x);
    put_vec(amx, P(2), &b.x);
    void *skip = nullptr;
    cell sk = NUMPARAMS >= 6 ? P(6) : -1;
    if (sk == -1) skip = g_api->Player();
    else if (sk) skip = E(sk);
    void *he = nullptr;
    int r = g_api->TraceEx(&a, &b, skip, &h, &he, &n);
    get_vec(amx, P(3), &h.x);
    get_vec(amx, P(4), &n.x);
    if (NUMPARAMS >= 5) if (cell *o = amx_Address(amx, P(5))) *o = (cell)(intptr_t)he;
    return r;
}
NATIVE(wr_block_wheel) { return g_api->EatWheel((int)P(1)); }
NATIVE(wr_aim_target) { return (cell)(intptr_t)g_api->AimEnt(nullptr); }
NATIVE(wr_aim_point)  { WRML_V3 p; g_api->AimEnt(&p); get_vec(amx, P(1), &p.x); return 1; }
NATIVE(wr_time_record) { return g_api->TimeRecord((int)P(1)); }
NATIVE(wr_time_rewind) { return g_api->TimeRewind((int)P(1), NUMPARAMS >= 2 ? c2f(P(2)) : 0.0f); }
NATIVE(wr_time_recorded) { return f2c(g_api->TimeRecorded()); }
NATIVE(wr_time_rewinding) { return g_api->TimeRewinding(); }

NATIVE(wr_spawn_item)
{
    std::string t = amx_string(amx, P(1));
    WRML_V3 o, d = { 0, 0, 1 };
    put_vec(amx, P(2), &o.x);
    if (NUMPARAMS >= 3) put_vec(amx, P(3), &d.x);
    return (cell)(intptr_t)g_api->SpawnEntity("", t.c_str(), &o, &d);
}

NATIVE(wr_ent_sound)
{
    std::string n = amx_string(amx, P(2));
    return g_api->EntSound(E(P(1)), n.c_str(), NUMPARAMS >= 3 ? (int)P(3) : 0, NUMPARAMS >= 4 ? c2f(P(4)) : 0.0f);
}
NATIVE(wr_ent_sound_stop) { return g_api->EntSoundStop(E(P(1))); }
NATIVE(wr_ent_sound_playing) { return g_api->EntSoundPlaying(E(P(1))); }

NATIVE(wr_dom_kinds) { return g_api->DomKinds(); }

NATIVE(wr_dom_kind)
{
    const char *label = "";
    const char *key = g_api->DomKind((int)P(1), &label);
    amx_set_string(amx, P(2), key, (int)P(3));
    if (NUMPARAMS >= 5 && P(5) > 0) amx_set_string(amx, P(4), label, (int)P(5));
    return key[0] != 0;
}
NATIVE(wr_dom_count) { return g_api->DomCount((int)P(1)); }

NATIVE(wr_dom_info)
{
    const char *nm = "";
    WRML_V3 a = { 0, 0, 0 }, b = { 0, 0, 0 };
    int r = g_api->DomInfo((int)P(1), (int)P(2), &nm, &a, &b);
    amx_set_string(amx, P(3), nm ? nm : "", (int)P(4));
    if (NUMPARAMS >= 6) { get_vec(amx, P(5), &a.x); get_vec(amx, P(6), &b.x); }
    return r;
}

NATIVE(wr_dom_point)
{
    float x = 0, z = 0;
    int n = g_api->DomPoint((int)P(1), (int)P(2), (int)P(3), &x, &z);
    if (NUMPARAMS >= 5) { *amx_ref(amx, P(4)) = f2c(x); *amx_ref(amx, P(5)) = f2c(z); }
    return n;
}

NATIVE(wr_world_to_screen)
{
    WRML_V3 p; float x = 0, y = 0;
    put_vec(amx, P(1), &p.x);
    int r = g_api->WorldToScreen(&p, &x, &y);
    *amx_ref(amx, P(2)) = f2c(x);
    *amx_ref(amx, P(3)) = f2c(y);
    return r;
}

NATIVE(wr_draw_line3d)
{
    WRML_V3 a, b;
    put_vec(amx, P(1), &a.x);
    put_vec(amx, P(2), &b.x);
    return g_api->DrawLine3D(&a, &b, (uint32_t)P(3));
}
NATIVE(wr_engine_stat) { return f2c(g_api->EngineStat((int)P(1))); }
NATIVE(wr_level_name)
{
    amx_set_string(amx, P(1), g_api->LevelName(), (int)P(2));
    return 1;
}

NATIVE(wr_dbg_event)
{
    const char *c = ""; WRML_V3 p = { 0, 0, 0 }; float age = 0;
    int t = g_api->DebugEvent((int)P(1), &c, &p, &age);
    amx_set_string(amx, P(2), c ? c : "", (int)P(3));
    if (NUMPARAMS >= 4) get_vec(amx, P(4), &p.x);
    if (NUMPARAMS >= 5) *amx_ref(amx, P(5)) = f2c(age);
    return t;
}

NATIVE(wr_set_physics)
{
    if (!g_api->PhysSet((int)P(1), c2f(P(2))))
        return amx_error(amx, "wr_set_physics: property %d could not be set", (int)P(1));
    return 1;
}
NATIVE(wr_get_physics) { return f2c(g_api->PhysGet((int)P(1))); }
NATIVE(wr_reset_physics)
{
    static const float DEF[WRML_PHYS_COUNT] = { 30.0f, 2.0f, 5.0f, 30.0f, 10.0f, 90.0f, 10.0f, 200.0f, 175.0f, 5.0f };
    for (int i = 0; i < WRML_PHYS_COUNT; ++i) g_api->PhysSet(i, DEF[i]);
    return 1;
}

NATIVE(wr_get_player_flags) { NEED_PLAYER(p); return (cell)WR_U32(p, OFS_PLR_MOVEFLAGS); }
NATIVE(wr_is_alive)   { NEED_PLAYER(p); return !(WR_U32(p, OFS_PLR_MOVEFLAGS) & 2u); }
NATIVE(wr_is_jumping) { NEED_PLAYER(p); return (WR_U32(p, OFS_PLR_MOVEFLAGS) & 0x100u) != 0; }

NATIVE(wr_is_on_ground)
{
    NEED_PLAYER(p);
    return WR_F32(p, OFS_PLR_FLOOR_HEIGHT) < 0.2f && WR_F32(p, OFS_PLR_VEL + 4) <= 0.5f;
}
NATIVE(wr_set_godmode)
{
    NEED_PLAYER(p);
    if (P(1)) WR_U32(p, OFS_PLR_MOVEFLAGS) |= 4u; else WR_U32(p, OFS_PLR_MOVEFLAGS) &= ~4u;
    return 1;
}
NATIVE(wr_get_godmode) { NEED_PLAYER(p); return (WR_U32(p, OFS_PLR_MOVEFLAGS) & 4u) != 0; }

NATIVE(wr_player_jump)
{
    NEED_PLAYER(p);
    WR_F32(p, OFS_PLR_VEL + 4) = NUMPARAMS >= 1 ? c2f(P(1)) : C_JUMP_SPEED;
    WR_U32(p, OFS_PLR_MOVEFLAGS) |= 0x100u;
    return 1;
}

NATIVE(wr_view_punch)
{
    NEED_PLAYER(p);
    void *anim = WR_PTR(p, OFS_ENT_ANIM);
    if (!anim) return 0;
    const float dp = c2f(P(1)), dy = NUMPARAMS >= 2 ? c2f(P(2)) : 0.0f;
    if (dp != 0.0f) {
        float pitch = WR_F32(p, OFS_PLR_PITCH);
        float np = pitch + dp;
        if (np < 5.0f) np = 5.0f;
        if (np > 175.0f) np = 175.0f;
        if (np != pitch) ((RotFn)(uintptr_t)F_ANIM_ROTATE_X)(anim, np - pitch, 1);
        WR_F32(p, OFS_PLR_PITCH) = np;
    }
    if (dy != 0.0f) {
        WRML_V3 pos;
        static const WRML_V3 zero = {0, 0, 0};
        ((VecFn)(uintptr_t)F_ANIM_GET_POS)(anim, &pos);
        ((TransFn)(uintptr_t)F_ANIM_TRANSLATE)(anim, &zero, 0);
        ((RotFn)(uintptr_t)F_ANIM_ROTATE_Y)(anim, dy, 2);
        ((CVecFn)(uintptr_t)F_ANIM_SET_POS)(anim, &pos);
    }
    return 1;
}

NATIVE(wr_camera_kick)
{
    NEED_PLAYER(p);
    void *cc = WR_PTR(p, OFS_PLR_CAMCTRL);
    if (!cc) return 0;
    WR_F32(cc, 0x10) = c2f(P(1));
    WR_F32(cc, 0x14) = c2f(P(2));
    WR_F32(cc, 0x18) = c2f(P(3));
    WR_F32(cc, 0x1C) = 0.0f;
    WR_F32(cc, 0x20) = c2f(P(4));
    return 1;
}

NATIVE(wr_get_powerup)
{
    NEED_PLAYER(p);
    int i = (int)P(1);
    if (i < 0 || i > 2) return -1;
    if (cell *t = amx_Address(amx, P(2))) *t = f2c(WR_F32(p, OFS_PLR_POWERUPS + i * 8 + 4));
    return WR_I32(p, OFS_PLR_POWERUPS + i * 8);
}
NATIVE(wr_set_powerup)
{
    NEED_PLAYER(p);
    int i = (int)P(1);
    if (i < 0 || i > 2) return 0;
    WR_I32(p, OFS_PLR_POWERUPS + i * 8) = (int)P(2);
    WR_F32(p, OFS_PLR_POWERUPS + i * 8 + 4) = c2f(P(3));
    return 1;
}

NATIVE(wr_key_id)         { return g_api->ParseKey(amx_string(amx, P(1)).c_str()); }
NATIVE(wr_key_down)       { return g_api->KeyDown((int)P(1)); }
NATIVE(wr_key_pressed)    { return g_api->KeyPressed((int)P(1)); }
NATIVE(wr_key_released)   { return g_api->KeyReleased((int)P(1)); }
NATIVE(wr_action_down)    { return g_api->ActionOn((int)P(1)); }
NATIVE(wr_action_pressed) { return g_api->ActionPressed((int)P(1)); }
NATIVE(wr_gameplay_active){ return g_api->GameplayActive(); }

static std::map<Plugin *, int> g_tokens;
NATIVE(wr_set_timescale)
{
    Plugin *pl = plugin_of(amx);
    int &t = g_tokens[pl];
    if (!t) t = g_api->NewTimeToken();
    g_api->RequestWorldScale(t, c2f(P(1)));
    g_api->RequestPlayerScale(t, NUMPARAMS >= 2 ? c2f(P(2)) : 0.0f);
    return 1;
}
NATIVE(wr_get_timescale) { return f2c(g_api->WorldScale()); }
NATIVE(wr_freeze_projectiles) { return g_api->FreezeProjectiles((int)P(1)) & 1; }
NATIVE(wr_force_action)       { return g_api->ForceAction ? g_api->ForceAction((int)P(1), (int)P(2)) : 0; }
NATIVE(wr_sound_unpitched)
{
    return g_api->SoundUnpitched ? g_api->SoundUnpitched(amx_string(amx, P(1)).c_str(), (int)P(2)) : 0;
}
NATIVE(wr_world_stopped)      { return (g_api->FreezeProjectiles(-1) >> 1) & 1; }

static void *weapon(int i)
{
    void *p = player();
    if (!p || i < 0 || i > 10) return nullptr;
    void **arr = (void **)WR_PTR(p, OFS_PLR_WEAPONS);
    return arr ? arr[i] : nullptr;
}
#define NEED_WEAPON(w, i) void *w = weapon((int)(i)); if (!w) return 0

NATIVE(wr_get_weapon) { NEED_PLAYER(p); return WR_I32(p, OFS_PLR_CUR_WPN); }
NATIVE(wr_set_weapon)
{
    NEED_PLAYER(p);
    NEED_WEAPON(w, P(1));
    if (!(WR_U32(w, OFS_WPN_FLAGS) & 1u)) return 0;
    ((IntIntFn)vfunc(p, VS_PLR_SET_CUR_WPN))(p, (int)P(1), NUMPARAMS >= 2 ? (int)P(2) : 1);
    return 1;
}
NATIVE(wr_has_weapon) { NEED_WEAPON(w, P(1)); return (WR_U32(w, OFS_WPN_FLAGS) & 1u) != 0; }
NATIVE(wr_give_weapon)
{
    NEED_PLAYER(p);
    if (P(1) < 0 || P(1) > 10) return 0;
    return ((IntFloatFn)vfunc(p, VS_PLR_PICK_WEAPON))(p, (int)P(1), NUMPARAMS >= 2 ? c2f(P(2)) : 0.0f);
}
NATIVE(wr_get_weapon_ammo) { NEED_WEAPON(w, P(1)); return f2c(WR_F32(w, OFS_WPN_AMMO)); }
NATIVE(wr_set_weapon_ammo) { NEED_WEAPON(w, P(1)); WR_F32(w, OFS_WPN_AMMO) = c2f(P(2)); return 1; }
NATIVE(wr_get_weapon_clip) { NEED_WEAPON(w, P(1)); return WR_I32(w, OFS_WPN_CLIP); }
NATIVE(wr_set_weapon_clip) { NEED_WEAPON(w, P(1)); WR_I32(w, OFS_WPN_CLIP) = (int)P(2); return 1; }
NATIVE(wr_get_weapon_clipsize) { NEED_WEAPON(w, P(1)); return WR_I32(w, OFS_WPN_CLIPSIZE); }
NATIVE(wr_set_weapon_clipsize) { NEED_WEAPON(w, P(1)); WR_I32(w, OFS_WPN_CLIPSIZE) = (int)P(2); return 1; }
NATIVE(wr_reload_weapon) { NEED_WEAPON(w, P(1)); if (WR_I32(w, OFS_WPN_CLIP) < 0) return 0; ((VoidFn)(uintptr_t)F_WPN_RECHARGE)(w); return 1; }

enum { WPROP_FIRERATE, WPROP_DAMAGE, WPROP_MAXAMMO, WPROP_COOLDOWN };
static int prop_ofs(int prop)
{
    switch (prop) {
    case WPROP_FIRERATE: return OFS_WPN_RATE;
    case WPROP_DAMAGE:   return OFS_WPN_DAMAGE;
    case WPROP_MAXAMMO:  return OFS_WPN_MAXAMMO;
    case WPROP_COOLDOWN: return OFS_WPN_COOLDOWN;
    default: return -1;
    }
}
NATIVE(wr_get_weapon_prop)
{
    NEED_WEAPON(w, P(1));
    int o = prop_ofs((int)P(2));
    return o < 0 ? 0 : f2c(WR_F32(w, o));
}
NATIVE(wr_set_weapon_prop)
{
    NEED_WEAPON(w, P(1));
    int o = prop_ofs((int)P(2));
    if (o < 0) return 0;
    if (P(2) == WPROP_FIRERATE) ((FloatFn)vfunc(w, 40))(w, c2f(P(3)));
    else WR_F32(w, o) = c2f(P(3));
    return 1;
}

static float g_projSpeed[WR_PROJ_SPEED_COUNT];
static bool  g_projPatched[WR_PROJ_SPEED_COUNT];
static int proj_index(int weapon)
{
    for (int i = 0; i < WR_PROJ_SPEED_COUNT; ++i) if (WR_PROJ_SPEED[i].weapon == weapon) return i;
    return -1;
}
NATIVE(wr_set_projectile_speed)
{
    int i = proj_index((int)P(1));
    if (i < 0) return amx_error(amx, "wr_set_projectile_speed: weapon %d has no tunable projectile", (int)P(1));
    g_projSpeed[i] = c2f(P(2));
    if (!g_projPatched[i]) {
        const wrProjSpeed &ps = WR_PROJ_SPEED[i];
        uint32_t mine = (uint32_t)(uintptr_t)&g_projSpeed[i];
        bool ok = true;
        for (int k = 0; k < ps.count; ++k)
            ok &= g_api->Patch(ps.operand[k], &ps.constant, &mine, 4) != 0;
        g_projPatched[i] = ok;
        if (!ok) return amx_error(amx, "wr_set_projectile_speed: code did not match, not patched");
    }
    return 1;
}
NATIVE(wr_get_projectile_speed)
{
    int i = proj_index((int)P(1));
    if (i < 0) return f2c(0.0f);
    return f2c(g_projPatched[i] ? g_projSpeed[i] : WR_PROJ_SPEED[i].speed);
}

static void *ent(cell e) { void *p = (void *)(intptr_t)e; return (p && g_api->EntIsValid(p)) ? p : nullptr; }
static void *npc(cell e) { void *p = ent(e); return (p && g_api->EntTag(p) == TAG_NPC) ? p : nullptr; }
#define NEED_ENT(v, e) void *v = ent(e); if (!v) return 0
#define NEED_NPC(v, e) void *v = npc(e); if (!v) return 0

static bool class_match(const char *cls, const std::string &pat)
{
    if (pat.empty()) return true;
    if (pat.back() == '*') return _strnicmp(cls, pat.c_str(), pat.size() - 1) == 0;
    return _stricmp(cls, pat.c_str()) == 0;
}

static bool npc_alive(void *n)
{
    return !(WR_U32(n, OFS_NPC_AIFLAGS) & 0x200000u) && WR_F32(n, OFS_HEALTH) > 0.0f;
}

NATIVE(is_valid_ent) { return ent(P(1)) != nullptr; }

static void *g_lastFound, *g_lastNext;
NATIVE(find_ent_by_class)
{
    std::string pat = amx_string(amx, P(2));
    void *start = P(1) ? ent(P(1)) : nullptr;
    void *e;
    if (P(1) && !start) {
        if ((void *)(intptr_t)P(1) != g_lastFound) return 0;
        e = g_lastNext;
        if (e && !g_api->EntIsValid(e)) return 0;
    } else
        e = g_api->EntNext(start);
    for (; e; e = g_api->EntNext(e))
        if (class_match(g_api->EntClassName(e), pat)) {
            g_lastFound = e;
            g_lastNext = g_api->EntNext(e);
            return (cell)(intptr_t)e;
        }
    g_lastFound = g_lastNext = nullptr;
    return 0;
}

NATIVE(wr_ent_classname)
{
    NEED_ENT(e, P(1));
    std::string c = g_api->EntClassName(e);
    amx_set_string(amx, P(2), c, (int)P(3));
    return (cell)c.size();
}
NATIVE(wr_ent_tag) { NEED_ENT(e, P(1)); return (cell)g_api->EntTag(e); }
NATIVE(wr_is_npc) { return npc(P(1)) != nullptr; }
NATIVE(wr_get_ent_health) { NEED_ENT(e, P(1)); return f2c(WR_F32(e, OFS_HEALTH)); }
NATIVE(wr_set_ent_health) { NEED_ENT(e, P(1)); WR_F32(e, OFS_HEALTH) = c2f(P(2)); return 1; }
NATIVE(wr_get_ent_maxhealth) { NEED_ENT(e, P(1)); return f2c(WR_F32(e, OFS_ENT_MAXHEALTH)); }
NATIVE(wr_get_ent_origin)
{
    NEED_ENT(e, P(1));
    WRML_V3 v;
    if (!g_api->EntGetPos(e, &v)) return 0;
    get_vec(amx, P(2), &v.x);
    return 1;
}
NATIVE(wr_set_ent_origin)
{
    NEED_ENT(e, P(1));
    WRML_V3 v;
    put_vec(amx, P(2), &v.x);
    return g_api->EntSetPos(e, &v);
}

NATIVE(wr_npc_alive) { NEED_NPC(n, P(1)); return npc_alive(n); }

NATIVE(wr_npc_count)
{
    std::string pat = NUMPARAMS >= 1 ? amx_string(amx, P(1)) : "";
    int c = 0;
    for (void *e = g_api->EntNext(nullptr); e; e = g_api->EntNext(e))
        if (g_api->EntTag(e) == TAG_NPC && npc_alive(e) && class_match(g_api->EntClassName(e), pat)) ++c;
    return c;
}

NATIVE(wr_kill_npc)
{
    NEED_NPC(n, P(1));
    if (!npc_alive(n)) return 0;

    return g_api->NpcKill(n, NUMPARAMS >= 2 && P(2)) != 0;
}

NATIVE(wr_damage_ent)
{
    NEED_ENT(e, P(1));
    return g_api->DamageEntity(e, c2f(P(2)), NUMPARAMS >= 3 ? (int)P(3) : 1, NUMPARAMS >= 4 ? (int)P(4) : 1);
}

NATIVE(wr_npc_freeze)
{
    NEED_NPC(n, P(1));
    if (P(2)) WR_U32(n, OFS_NPC_AIFLAGS) |= 0x800000u; else WR_U32(n, OFS_NPC_AIFLAGS) &= ~0x800000u;
    return 1;
}
NATIVE(wr_npc_frozen) { NEED_NPC(n, P(1)); return (WR_U32(n, OFS_NPC_AIFLAGS) & 0x800000u) != 0; }

NATIVE(wr_npc_set_speed) { NEED_NPC(n, P(1)); WR_F32(n, OFS_NPC_ANIMRATE) = c2f(P(2)); return 1; }
NATIVE(wr_npc_get_speed) { NEED_NPC(n, P(1)); return f2c(WR_F32(n, OFS_NPC_ANIMRATE)); }

NATIVE(wr_npc_set_target)
{
    NEED_NPC(n, P(1));
    void *t = P(2) ? ent(P(2)) : nullptr;
    ((EntFn)(uintptr_t)F_NPC_ENEMY_ASSIGN)((uint8_t *)n + OFS_NPC_ENEMY, t);
    return 1;
}
NATIVE(wr_npc_get_target) { NEED_NPC(n, P(1)); return (cell)(intptr_t)WR_PTR(n, OFS_NPC_ENEMY + 8); }

static std::set<void *> g_passive;
NATIVE(wr_npc_set_passive)
{
    NEED_NPC(n, P(1));
    if (P(2)) g_passive.insert(n);
    else { g_passive.erase(n); WR_I32(n, OFS_NPC_DECIDE_TMR) = 0; }
    return 1;
}
NATIVE(wr_npc_is_passive) { NEED_NPC(n, P(1)); return g_passive.count(n) != 0; }

extern void game_frame_post_hud();
extern void game_level_reset_hud();

void game_frame_post()
{
    game_frame_post_hud();
    for (auto it = g_passive.begin(); it != g_passive.end();) {
        void *n = *it;
        if (!g_api->EntIsValid(n) || g_api->EntTag(n) != TAG_NPC) { it = g_passive.erase(it); continue; }

        ((EntFn)(uintptr_t)F_NPC_ENEMY_ASSIGN)((uint8_t *)n + OFS_NPC_ENEMY, nullptr);
        WR_I32(n, OFS_NPC_DECIDE_TMR) = 0x7FFFFFFF;
        ++it;
    }
}

void game_level_reset()
{
    g_passive.clear();
    game_level_reset_hud();
}

#define HAS(fn) WRML_HAS(g_api, fn)
static WRML_V3 v3_at(AMX *amx, cell a) { cell *o = amx_Address(amx, a); return WRML_V3{ c2f(o[0]), c2f(o[1]), c2f(o[2]) }; }
static void v3_to(AMX *amx, cell a, const WRML_V3 &v) { if (cell *o = amx_Address(amx, a)) { o[0] = f2c(v.x); o[1] = f2c(v.y); o[2] = f2c(v.z); } }
NATIVE(wr_camera_set)
{
    if (!HAS(CameraSet)) return 0;
    WRML_V3 o = v3_at(amx, P(1)), t = v3_at(amx, P(2));
    return g_api->CameraSet(&o, &t);
}
NATIVE(wr_camera_release)   { return HAS(CameraSet) ? g_api->CameraSet(nullptr, nullptr) : 0; }
NATIVE(wr_demo_record)      { return HAS(DemoRecord) ? g_api->DemoRecord(amx_string(amx, P(1)).c_str()) : 0; }
NATIVE(wr_demo_stop)        { return HAS(DemoStop) ? g_api->DemoStop() : 0; }
NATIVE(wr_demo_recording)   { return HAS(DemoRecording) ? g_api->DemoRecording() : 0; }
NATIVE(wr_fog_supported)    { return HAS(FogSupported) ? g_api->FogSupported() : 0; }
NATIVE(wr_fog)
{
    const int n = NUMPARAMS;
    if (!HAS(Fog)) return 0;
    return g_api->Fog((int)P(1), n >= 2 ? (uint32_t)P(2) : 0x808080u, n >= 3 ? c2f(P(3)) : 5.0f, n >= 4 ? c2f(P(4)) : 40.0f,
                      n >= 5 ? c2f(P(5)) : 1.0f);
}
NATIVE(wr_model_anim)
{
    if (!HAS(ModelAnim)) return -1;
    return g_api->ModelAnim((int)P(1), amx_string(amx, P(2)).c_str(), NUMPARAMS >= 3 ? (int)P(3) : 1, NUMPARAMS >= 4 ? c2f(P(4)) : 1.0f);
}
NATIVE(wr_weapon_anim)
{
    if (!HAS(WeaponAnim)) return -1;
    return g_api->WeaponAnim(amx_string(amx, P(1)).c_str(), (int)P(2), NUMPARAMS >= 3 ? c2f(P(3)) : 0.0f);
}
NATIVE(wr_weapon_anim_has)  { return HAS(WeaponAnimFind) && g_api->WeaponAnimFind(amx_string(amx, P(1)).c_str()) >= 0; }
NATIVE(wr_weapon_anim_time)
{
    if (!HAS(WeaponAnimTime)) return f2c(-1.0f);
    float len = 0, t = g_api->WeaponAnimTime(&len);
    if (NUMPARAMS >= 1) if (cell *o = amx_Address(amx, P(1))) *o = f2c(len);
    return f2c(t);
}
NATIVE(wr_scene_dom_count)  { return HAS(SceneDomCount) ? g_api->SceneDomCount(amx_string(amx, P(1)).c_str()) : 0; }
NATIVE(wr_scene_dom_info)
{
    if (!HAS(SceneDomInfo)) return 0;
    const char *nm = ""; WRML_V3 a = {}, b = {};
    int r = g_api->SceneDomInfo(amx_string(amx, P(1)).c_str(), (int)P(2), &nm, &a, &b);
    amx_set_string(amx, P(3), nm ? nm : "", (int)P(4));
    v3_to(amx, P(5), a);
    v3_to(amx, P(6), b);
    return r;
}
NATIVE(wr_scene_dom_prop)
{
    char buf[256] = "";
    int r = HAS(SceneDomProp) ? g_api->SceneDomProp(amx_string(amx, P(1)).c_str(), (int)P(2), amx_string(amx, P(3)).c_str(),
                                                    amx_string(amx, P(4)).c_str(), buf, sizeof buf) : 0;
    amx_set_string(amx, P(5), r ? buf : "", (int)P(6));
    return r;
}
NATIVE(wr_scene_prop)
{
    char buf[256] = "";
    int r = HAS(SceneProp) ? g_api->SceneProp(amx_string(amx, P(1)).c_str(), amx_string(amx, P(2)).c_str(), buf, sizeof buf) : 0;
    amx_set_string(amx, P(3), r ? buf : "", (int)P(4));
    return r;
}

static const AMX_NATIVE_INFO LIST[] = {
    {"wr_camera_set", n_wr_camera_set},
    {"wr_camera_release", n_wr_camera_release},
    {"wr_demo_record", n_wr_demo_record},
    {"wr_demo_stop", n_wr_demo_stop},
    {"wr_demo_recording", n_wr_demo_recording},
    {"wr_fog_supported", n_wr_fog_supported},
    {"wr_fog", n_wr_fog},
    {"wr_model_anim", n_wr_model_anim},
    {"wr_weapon_anim", n_wr_weapon_anim},
    {"wr_weapon_anim_has", n_wr_weapon_anim_has},
    {"wr_weapon_anim_time", n_wr_weapon_anim_time},
    {"wr_scene_dom_count", n_wr_scene_dom_count},
    {"wr_scene_dom_info", n_wr_scene_dom_info},
    {"wr_scene_dom_prop", n_wr_scene_dom_prop},
    {"wr_scene_prop", n_wr_scene_prop},
    {"wr_player", n_wr_player},
    {"wr_get_health", n_wr_get_health}, {"wr_set_health", n_wr_set_health},
    {"wr_get_armor", n_wr_get_armor}, {"wr_set_armor", n_wr_set_armor},
    {"wr_get_money", n_wr_get_money}, {"wr_set_money", n_wr_set_money},
    {"wr_get_velocity", n_wr_get_velocity}, {"wr_set_velocity", n_wr_set_velocity},
    {"wr_add_velocity", n_wr_add_velocity},
    {"wr_get_origin", n_wr_get_origin}, {"wr_set_origin", n_wr_set_origin},
    {"wr_get_aim_vector", n_wr_get_aim_vector},
    {"wr_get_shot", n_wr_get_shot}, {"wr_spawn_projectile", n_wr_spawn_projectile},
    {"wr_model_create", n_wr_model_create}, {"wr_model_move", n_wr_model_move},
    {"wr_model_remove", n_wr_model_remove}, {"wr_model_attach", n_wr_model_attach},
    {"wr_ent_set_hidden", n_wr_ent_set_hidden},
    {"wr_spawn_ent", n_wr_spawn_ent}, {"wr_get_ent_dir", n_wr_get_ent_dir}, {"wr_set_ent_dir", n_wr_set_ent_dir},
    {"wr_get_camera_origin", n_wr_get_camera_origin},
    {"wr_music_play", n_wr_music_play}, {"wr_music_stop", n_wr_music_stop},
    {"wr_music_current", n_wr_music_current}, {"wr_music_volume", n_wr_music_volume},
    {"wr_music_lock", n_wr_music_lock},
    {"wr_register_class", n_wr_register_class}, {"wr_class_exists", n_wr_class_exists},
    {"wr_anim_count", n_wr_anim_count}, {"wr_anim_name", n_wr_anim_name}, {"wr_anim_find", n_wr_anim_find},
    {"wr_anim_get", n_wr_anim_get}, {"wr_anim_set", n_wr_anim_set}, {"wr_anim_release", n_wr_anim_release},
    {"wr_ent_sound", n_wr_ent_sound}, {"wr_ent_sound_stop", n_wr_ent_sound_stop},
    {"wr_revive", n_wr_revive}, {"wr_ent_sound_pitch", n_wr_ent_sound_pitch},
    {"wr_hide_weapon", n_wr_hide_weapon}, {"wr_weapon_hidden", n_wr_weapon_hidden}, {"wr_take_weapon", n_wr_take_weapon},
    {"wr_trace_line", n_wr_trace_line}, {"wr_aim_target", n_wr_aim_target},
    {"wr_trace_normal", n_wr_trace_normal}, {"wr_block_wheel", n_wr_block_wheel}, {"wr_aim_point", n_wr_aim_point},
    {"wr_time_record", n_wr_time_record}, {"wr_time_rewind", n_wr_time_rewind},
    {"wr_time_recorded", n_wr_time_recorded}, {"wr_time_rewinding", n_wr_time_rewinding},
    {"wr_spawn_item", n_wr_spawn_item},
    {"wr_ent_sound_playing", n_wr_ent_sound_playing},
    {"wr_dom_kinds", n_wr_dom_kinds}, {"wr_dom_kind", n_wr_dom_kind}, {"wr_dom_count", n_wr_dom_count},
    {"wr_dom_info", n_wr_dom_info}, {"wr_dom_point", n_wr_dom_point},
    {"wr_world_to_screen", n_wr_world_to_screen}, {"wr_draw_line3d", n_wr_draw_line3d},
    {"wr_engine_stat", n_wr_engine_stat}, {"wr_level_name", n_wr_level_name}, {"wr_dbg_event", n_wr_dbg_event},
    {"wr_set_physics", n_wr_set_physics}, {"wr_get_physics", n_wr_get_physics}, {"wr_reset_physics", n_wr_reset_physics},
    {"wr_get_player_flags", n_wr_get_player_flags},
    {"wr_is_alive", n_wr_is_alive}, {"wr_is_jumping", n_wr_is_jumping},
    {"wr_is_on_ground", n_wr_is_on_ground},
    {"wr_set_godmode", n_wr_set_godmode}, {"wr_get_godmode", n_wr_get_godmode},
    {"wr_force_jump", n_wr_player_jump},
    {"wr_view_punch", n_wr_view_punch}, {"wr_camera_kick", n_wr_camera_kick},
    {"wr_get_powerup", n_wr_get_powerup}, {"wr_set_powerup", n_wr_set_powerup},
    {"wr_key_id", n_wr_key_id}, {"wr_key_down", n_wr_key_down},
    {"wr_key_pressed", n_wr_key_pressed}, {"wr_key_released", n_wr_key_released},
    {"wr_action_down", n_wr_action_down}, {"wr_action_pressed", n_wr_action_pressed},
    {"wr_gameplay_active", n_wr_gameplay_active},
    {"wr_set_timescale", n_wr_set_timescale}, {"wr_get_timescale", n_wr_get_timescale},
    {"wr_freeze_projectiles", n_wr_freeze_projectiles}, {"wr_world_stopped", n_wr_world_stopped},
    {"wr_force_action", n_wr_force_action}, {"wr_sound_unpitched", n_wr_sound_unpitched},
    {"wr_get_weapon", n_wr_get_weapon}, {"wr_set_weapon", n_wr_set_weapon},
    {"wr_has_weapon", n_wr_has_weapon}, {"wr_give_weapon", n_wr_give_weapon},
    {"wr_get_weapon_ammo", n_wr_get_weapon_ammo}, {"wr_set_weapon_ammo", n_wr_set_weapon_ammo},
    {"wr_get_weapon_clip", n_wr_get_weapon_clip}, {"wr_set_weapon_clip", n_wr_set_weapon_clip},
    {"wr_get_weapon_clipsize", n_wr_get_weapon_clipsize}, {"wr_set_weapon_clipsize", n_wr_set_weapon_clipsize},
    {"wr_reload_weapon", n_wr_reload_weapon},
    {"wr_get_weapon_prop", n_wr_get_weapon_prop}, {"wr_set_weapon_prop", n_wr_set_weapon_prop},
    {"wr_set_projectile_speed", n_wr_set_projectile_speed}, {"wr_get_projectile_speed", n_wr_get_projectile_speed},
    {"is_valid_ent", n_is_valid_ent},
    {"find_ent_by_class", n_find_ent_by_class},
    {"wr_ent_classname", n_wr_ent_classname}, {"wr_ent_tag", n_wr_ent_tag},
    {"wr_is_npc", n_wr_is_npc},
    {"wr_get_ent_health", n_wr_get_ent_health}, {"wr_set_ent_health", n_wr_set_ent_health},
    {"wr_get_ent_maxhealth", n_wr_get_ent_maxhealth},
    {"wr_get_ent_origin", n_wr_get_ent_origin}, {"wr_set_ent_origin", n_wr_set_ent_origin},
    {"wr_npc_alive", n_wr_npc_alive}, {"wr_npc_count", n_wr_npc_count},
    {"wr_kill_npc", n_wr_kill_npc}, {"wr_damage_ent", n_wr_damage_ent},
    {"wr_npc_freeze", n_wr_npc_freeze}, {"wr_npc_frozen", n_wr_npc_frozen},
    {"wr_npc_set_speed", n_wr_npc_set_speed}, {"wr_npc_get_speed", n_wr_npc_get_speed},
    {"wr_npc_set_target", n_wr_npc_set_target}, {"wr_npc_get_target", n_wr_npc_get_target},
    {"wr_npc_set_passive", n_wr_npc_set_passive}, {"wr_npc_is_passive", n_wr_npc_is_passive},
    {nullptr, nullptr},
};

int register_game_natives(AMX *amx) { return amx_Register(amx, LIST, -1); }

NATIVE(wr_set_damage)
{
    if (!g_damageActive) return amx_error(amx, "wr_set_damage outside a damage forward");
    g_damageValue = c2f(P(1));
    return 1;
}
NATIVE(wr_get_damage) { return f2c(g_damageActive ? g_damageValue : 0.0f); }

NATIVE(wr_get_damage_source) { return g_damageActive ? (cell)(intptr_t)g_damageSource : 0; }

NATIVE(wr_last_damage_source)
{
    if (NUMPARAMS >= 1) if (cell *o = amx_Address(amx, P(1)))
        *o = f2c(g_lastDamageTime > 0.0f ? (float)GetTickCount() / 1000.0f - g_lastDamageTime : 9999.0f);
    void *e = g_lastDamageSource;
    return (e && g_api->EntIsValid(e)) ? (cell)(intptr_t)e : 0;
}
static const AMX_NATIVE_INFO DMG[] = { {"wr_set_damage", n_wr_set_damage}, {"wr_get_damage", n_wr_get_damage},
    {"wr_get_damage_source", n_wr_get_damage_source}, {"wr_last_damage_source", n_wr_last_damage_source}, {nullptr, nullptr} };
int register_damage_natives(AMX *amx) { return amx_Register(amx, DMG, -1); }
