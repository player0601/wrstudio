 
#include "../../mods/willpayne/wp_logic.h"

static int st_fail, st_checks;
#define ST(c) do { ++st_checks; if (!(c)) { ++st_fail; wrml_log("selftest", "FAIL line %d: %s", __LINE__, #c); } } while (0)
#define ST_NEAR(a, b) (((a) - (b)) < 1e-3f && ((b) - (a)) < 1e-3f)

static uint8_t fP[0x1000], fInput[0x100], fInp[0x2000], fTable[0x20], fCmds[0x40 * 0x9C];
static uint8_t fMP[0x100], fWpn[11][0x400], fNpc[0x800], fDmg[0x40];
static uint8_t fHud[0x200], fElArmor[0x200], fElKey[0x200], fReArmor[0x200], fReKey[0x200];
static uint16_t fKeyText[64];
static void *fWpnArr[11];
static void *fClientVT[32];
static void *fClient[4] = { fClientVT };

static int   st_notifyCount, st_notifyIdx, st_notifyOn, st_notifyId;
static float st_seenDt, st_seenWpnDt, st_seenArmor;
static int   st_frameCalls;

static void WR_THISCALL stub_send(void *self, void *ent, int id, void *data, int flags)
{
    (void)self; (void)ent; (void)flags;
    ++st_notifyCount;
    st_notifyId = id;
    st_notifyIdx = *(int32_t *)((uint8_t *)data + 8);
    st_notifyOn  = *(int32_t *)((uint8_t *)data + 12);
}
static void WR_FASTCALL stub_showmsg(char *id, float t) { (void)id; (void)t; }
static void WR_THISCALL stub_frame(void *self)
{
    ++st_frameCalls;
    st_seenDt = GV(float, G_ELAPSED);
    hk_update_timers(self);           
}
static void WR_THISCALL stub_wpn_frame(void *self) { (void)self; st_seenWpnDt = GV(float, G_ELAPSED); }
static int WR_THISCALL stub_hud(void *self, void *p) { (void)self; (void)p; st_seenArmor = WR_F32(fP, OFS_PLR_ARMOR); return 7; }

extern void *(*wrml_st_find_tpl)(const char *name);
static char st_tplSeen[64];
static void *st_find_tpl(const char *name)
{
    static uint8_t withModel[0x100], noModel[0x100], obj[0x40];
    strncpy(st_tplSeen, name, sizeof st_tplSeen - 1);
    WR_PTR(withModel, 0x88) = obj;
    WR_PTR(noModel, 0x88) = NULL;
    if (!strcmp(name, "st_missing")) return NULL;
    return strcmp(name, "st_nomodel") ? withModel : noModel;
}

static unsigned long st_freq;
static long __stdcall st_set_freq(void *self, unsigned long f) { (void)self; st_freq = f; return 0; }
static long __stdcall st_get_freq(void *self, unsigned long *f) { (void)self; *f = st_freq; return 0; }
 
static volatile LONG st_seekRefs, st_seekCalls;
static volatile double st_seekRate;
static long __stdcall st_seek_addref(void *s)  { (void)s; return InterlockedIncrement(&st_seekRefs); }
static long __stdcall st_seek_release(void *s) { (void)s; return InterlockedDecrement(&st_seekRefs); }
static long __stdcall st_seek_setrate(void *s, double r) { (void)s; st_seekRate = r; InterlockedIncrement(&st_seekCalls); Sleep(20); return 0; }

static void *st_instOut, *st_loaded;
static void WR_THISCALL st_inst_load(void *lvl, void *inst) { (void)lvl; st_loaded = inst; }
static void *WR_THISCALL st_create_inst(void *scene, void *tpl, void *cd, int n) { (void)scene; (void)tpl; (void)cd; (void)n; return st_instOut; }

static void set_action(int a, int on) { WR_U32(fCmds, a * 0x9C) = on ? 1u : 0u; }
static void set_key(int dik, int on)  { fInp[OFS_INP_KBSTATE + dik] = on ? 0x80 : 0; }

static void frame(float worldDt)
{
    GV(float, G_ELAPSED) = worldDt;
    ((VoidFn)((void **)(uintptr_t)VT_PLAYER)[VS_PLR_FRAME])(fP);
}

typedef void (__cdecl *WpDebugFn)(wpState **, wpConfig **);
typedef int  (WR_THISCALL *IsOnFn)(void *, int);
typedef int  (WR_THISCALL *PickHFn)(void *, float);

static uint32_t call_dest(uint32_t site)
{
    int32_t rel;
    memcpy(&rel, (void *)(uintptr_t)(site + 1), 4);
    return site + 5u + (uint32_t)rel;
}

typedef int (WR_THISCALL *IsActFn)(void *, int);
static IsActFn st_tramp;
static int WR_THISCALL st_detour(void *self, int i) { return st_tramp(self, i) + 10; }

 
typedef int  (__cdecl *WxCountFn)(void);
typedef int  (__cdecl *WxCallFn)(const char *, const char *, int, int *);
typedef void (__cdecl *WxVoidFn)(void);
typedef void (__cdecl *WxSelFn)(int);
static WxCallFn wx_call;
static int WR_THISCALL stub_shootfn(void *self, void *target, WRML_V3 *aim) { (void)self; (void)target; (void)aim; return 1; }

static int wx(const char *plugin, const char *pub, int arg)
{
    int r = -999;
    if (!wx_call || wx_call(plugin, pub, arg, &r) != 0) return -999;
    return r;
}

static int st_msgCount, st_msgType;
static void *st_msgTarget[8];
static float st_msgAmount;
static int st_on_msg(int ev, void *args, void *user)
{
    WRML_MsgArgs *a = (WRML_MsgArgs *)args;
    if (a->id != 0x4C5) return 0;
    if (st_msgCount < 8) st_msgTarget[st_msgCount] = a->target;
    st_msgCount++;
    st_msgAmount = *(float *)((uint8_t *)a->data + 8);
    st_msgType = *(int *)((uint8_t *)a->data + 4);
    a->cancel = 1;                      
    return 0;
}
static void WR_THISCALL stub_get_input(void *inp) { (void)inp; }

static uint8_t fEnt[3][0x600], fEntAnim[3][0x200], fPlrAnim[0x200], fCamCtrl[0x60];
static const char *fEntClass[3] = { "ai_mino", "ai_mino_atrium", "ai_cyclop" };

extern int wrml_st_snd_nomgr_ok, wrml_st_ent_sound_calls;
static void *st_chans[8];
static int   st_chnAdded;
static void *st_lastEnt;
static int32_t st_entIdx[3][8];
static uint8_t st_heap[4][0x100];
static void *__cdecl st_new(unsigned n) { static int k; return n <= 0x100 ? st_heap[k++ & 3] : NULL; }
static int WR_THISCALL st_add_chn(void *sys, void *chn, void *ent, void *obj)
{
    (void)sys; (void)obj;
    if (st_chnAdded >= 8) return 0;
    st_chans[st_chnAdded] = chn;
    WR_I32((uint8_t *)WR_PTR(sys, 0x30), 0x08) = st_chnAdded + 1;
    int e = ent == fEnt[0] ? 0 : ent == fEnt[1] ? 1 : 2;
    int n = WR_I32(ent, 0x34);
    st_entIdx[e][n] = st_chnAdded;
    WR_PTR(ent, 0x38) = st_entIdx[e];
    WR_I32(ent, 0x34) = n + 1;
    st_lastEnt = ent;
    ++st_chnAdded;
    return 1;
}

static void link_fake_ents(void)
{
    for (int i = 0; i < 3; ++i) {
        memset(fEnt[i], 0, sizeof fEnt[i]);
        memset(fEntAnim[i], 0, sizeof fEntAnim[i]);
        WR_U32(fEnt[i], 0x20) = 0x454E5424u;               
        WR_U32(fEnt[i], OFS_ENT_TAG) = 0x244E5043u;        
        WR_PTR(fEnt[i], OFS_ENT_ANIM) = fEntAnim[i];
        WR_PTR(fEntAnim[i], 0x1C) = (void *)fEntClass[i];
        WR_F32(fEnt[i], OFS_HEALTH) = 50.0f;
        WR_F32(fEnt[i], OFS_ENT_MAXHEALTH) = 100.0f;
        WR_F32(fEnt[i], OFS_NPC_ANIMRATE) = 1.0f;
        WR_PTR(fEnt[i], 8) = i < 2 ? (void *)(fEnt[i + 1] + 4) : NULL;    
    }
    WR_PTR((void *)(uintptr_t)G_MSG_SYSTEM, 0x20) = fEnt[0] + 4;        
    wrml_ent_invalidate();
}

static int __stdcall selftest_main(HINSTANCE a, HINSTANCE b, LPSTR c, int d)
{
    (void)a; (void)b; (void)c; (void)d;
    wrml_log("selftest", "---- WRML integration self-test ----");
    const uint32_t lo = (uint32_t)(uintptr_t)GetModuleHandleA("dinput.dll");

     
    {
        const int slots[] = { VS_PLR_FRAME, VS_PLR_CDT_FIREABLE, VS_PLR_PICK_HEALTH,
                              VS_PLR_PICK_ARMOR, VS_PLR_SET_DEFAULTS };
        for (unsigned i = 0; i < sizeof slots / sizeof slots[0]; ++i) {
            uint32_t v = ((uint32_t *)(uintptr_t)VT_PLAYER)[slots[i]];
            ST(v > lo && v < lo + 0x100000u);
        }
        ST(((uint32_t *)(uintptr_t)VT_HUD_WINDOW)[VS_HUD_UPDATE] == (uint32_t)(uintptr_t)hk_hud);
        for (int i = 0; i < WR_WEAPON_VTABLE_COUNT; ++i)
            ST(((uint32_t *)(uintptr_t)WR_WEAPON_VTABLES[i].vtbl)[VS_WPN_FRAME] == (uint32_t)(uintptr_t)hk_wpn_frame);
        const uint32_t sites[] = { CS_PROCESS_INPUT, CS_UPDATE_TIMERS, CS_PWR_KEY_0, CS_PWR_KEY_1,
                                   CS_PWR_KEY_2, CS_NPC_DEATH, CS_GSL_SAVE, CS_GSL_LOAD };
        for (unsigned i = 0; i < sizeof sites / sizeof sites[0]; ++i) {
            uint32_t d = call_dest(sites[i]);
            ST(d > lo && d < lo + 0x100000u);
        }
        ST(call_dest(CS_PWR_RESTORE) == F_PLR_ACTIVATE_PWR);    
         
        ST(!wrml_redirect_call(CS_PWR_KEY_0, F_PLR_ACTIVATE_PWR, (void *)stub_frame));
        ST(!wrml_hook_vtable(VT_PLAYER, VS_PLR_FRAME, 0x0041B550u, (void *)stub_frame, NULL));
    }

     
    GV(uint32_t, G_APPSTATE) = 0x40000u;
    GV(void *, G_SYS_MP) = fMP;             WR_I32(fMP, 0x28) = 1;
    GV(void *, G_SYS_CLIENT) = fClient;     fClientVT[0x2C / 4] = (void *)stub_send;
    GV(void *, G_SYS_INPUT) = fInput;
    WR_PTR(fInput, 0x3C) = fInp;
    WR_PTR(fInput, 0x40) = fTable;
    WR_PTR(fTable, 4) = fCmds; WR_I32(fTable, 8) = 0; WR_I32(fTable, 0xC) = 0x40;
    GV(void *, G_PLAYER) = fP;
    GV(float, G_TIME_SCALE) = 1.0f;
    WR_F32(fP, OFS_HEALTH) = 50.0f;
    WR_F32(fP, 0x347) = -1.0f;
    WR_U32(fP, OFS_ENT_ID) = 0x1234;
    for (int i = 0; i < 11; ++i) fWpnArr[i] = fWpn[i];
    WR_PTR(fP, OFS_PLR_WEAPONS) = fWpnArr;
    WR_I32(fP, OFS_PLR_CUR_WPN) = 1;
    WR_PTR(fWpn[1], 0) = (void *)(uintptr_t)0x005CF458u;    
    WR_F32(fWpn[1], OFS_WPN_AMMO) = 40.0f;
    WR_I32(fWpn[1], OFS_WPN_CLIPSIZE) = 12;
    WR_I32(fWpn[1], OFS_WPN_CLIP) = 3;

     
    ST(wrml_redirect_call(0x0042221Bu, 0x0049E340u, (void *)stub_showmsg));

    wrml_load_mods();
     
    ST(wrml_exec("wp_enabled 0"));
    HMODULE wp = GetModuleHandleA("willpayne.dll");
    ST(wp != NULL && GetModuleHandleA("powerup_toggle.dll") != NULL);
    wpState *S = NULL; wpConfig *C = NULL;
    WpDebugFn dbg = wp ? (WpDebugFn)(void *)GetProcAddress(wp, "wpDebug") : NULL;
    ST(dbg != NULL);
    if (!dbg) goto done;
    dbg(&S, &C);

     
    {
        uint8_t w[0x400] = {0};
        WR_F32(w, OFS_WPN_AMMO) = 30.0f; WR_I32(w, OFS_WPN_CLIPSIZE) = 12; WR_I32(w, OFS_WPN_CLIP) = 5;
        ((VoidFn)(uintptr_t)F_WPN_RECHARGE)(w);
        ST(WR_I32(w, OFS_WPN_CLIP) == 12);
        WR_F32(w, OFS_WPN_AMMO) = 8.0f; WR_I32(w, OFS_WPN_CLIP) = 5;
        ((VoidFn)(uintptr_t)F_WPN_RECHARGE)(w);
        ST(WR_I32(w, OFS_WPN_CLIP) == 8);
    }

     
    {
        set_action(1, 1); set_action(9, 1); set_action(0x22, 1);
        WR_U32(fCmds, 5 * 0x9C) = 2u;      
        int agree = 1;
        for (int a = -2; a < 0x44; ++a)
            if (((IsOnFn)(uintptr_t)0x00422670u)(fInput, a) != api_action_on(a)) agree = 0;
        ST(agree);
        ST(api_action_on(1) && api_action_on(9) && !api_action_on(2) && !api_action_on(5));
        set_action(1, 0); set_action(9, 0); set_action(0x22, 0);
    }

     
    {
        ActFn key2 = (ActFn)(uintptr_t)call_dest(CS_PWR_KEY_2);
        WR_I32(fP, OFS_PLR_POWERUPS + 16) = 2;
        WR_F32(fP, OFS_PLR_POWERUPS + 20) = 12.5f;
        GV(float, G_TIME_SCALE) = 0.25f;
        key2(fP, 2);                                          
        ST(WR_I32(fP, OFS_PLR_POWERUPS + 16) == 1);
        ST(ST_NEAR(WR_F32(fP, OFS_PLR_POWERUPS + 20), 12.5f));
        ST(GV(float, G_TIME_SCALE) == 1.0f);
        ST(st_notifyCount == 1 && st_notifyId == 0x40C && st_notifyIdx == 2 && st_notifyOn == 0);
        key2(fP, 2);                                          
        ST(WR_I32(fP, OFS_PLR_POWERUPS + 16) == 2);
        ST(ST_NEAR(WR_F32(fP, OFS_PLR_POWERUPS + 20), 12.5f));  
        ST(GV(float, G_TIME_SCALE) == 0.25f);                 
        ST(st_notifyCount == 2 && st_notifyOn == 1);
         
        WR_I32(fP, OFS_PLR_POWERUPS + 0) = 1;
        WR_F32(fP, OFS_PLR_POWERUPS + 4) = 0.0f;
        ((ActFn)(uintptr_t)call_dest(CS_PWR_KEY_0))(fP, 0);
        ST(WR_I32(fP, OFS_PLR_POWERUPS + 0) == 2 && ST_NEAR(WR_F32(fP, OFS_PLR_POWERUPS + 4), 30.0f));
         
        GV(float, G_ELAPSED) = 0.025f;
        hk_update_timers(fP);
        ST(ST_NEAR(WR_F32(fP, OFS_PLR_POWERUPS + 20), 12.4f));
        ST(ST_NEAR(WR_F32(fP, OFS_PLR_POWERUPS + 4), 29.9f));
         
        memset(fP + OFS_PLR_POWERUPS, 0, 24);
        GV(float, G_TIME_SCALE) = 1.0f;
    }

     
    {
        PickHFn pick = (PickHFn)((void **)(uintptr_t)VT_PLAYER)[VS_PLR_PICK_HEALTH];
        ST(S->painkillers == C->pkStart);
        const int before = S->painkillers;
        ST(pick(fP, 25.0f) == 1);
        ST(S->painkillers == before + 1 && ST_NEAR(WR_F32(fP, OFS_HEALTH), 50.0f));
        ST(WR_U32(fP, 0xF8) & 0x4000u);
        while (S->painkillers < C->pkMax) pick(fP, 25.0f);
        ST(pick(fP, 25.0f) == 0);                           
        S->painkillers = 2;
         
        S->meter = 10.0f;
        ST(((PickHFn)((void **)(uintptr_t)VT_PLAYER)[VS_PLR_PICK_ARMOR])(fP, 25.0f) == 1);
        ST(ST_NEAR(S->meter, 35.0f) && WR_F32(fP, OFS_PLR_ARMOR) == 0.0f);
    }

     
    {
        DmgFn death = (DmgFn)(uintptr_t)call_dest(CS_NPC_DEATH);
        WR_U32(fDmg, OFS_DMG_SRC) = 0x1234;                  
        WR_F32(fNpc, OFS_HEALTH) = 20.0f;
        S->meter = 0.0f; S->combo = 0; S->comboTimer = 0;
        death(fNpc, fDmg);
        ST(WR_F32(fNpc, OFS_HEALTH) == 0.0f && (WR_U32(fNpc, OFS_NPC_AIFLAGS) & 0x200000u));
        ST(ST_NEAR(S->meter, C->killGain));
        death(fNpc, fDmg);                                    
        ST(ST_NEAR(S->meter, C->killGain));
        memset(fNpc, 0, sizeof fNpc);
        death(fNpc, fDmg);                                    
        ST(ST_NEAR(S->meter, C->killGain * 2.5f) && S->combo == 2);
        memset(fNpc, 0, sizeof fNpc);
        WR_U32(fDmg, OFS_DMG_SRC) = 0x999;                   
        const float m = S->meter;
        death(fNpc, fDmg);
        ST(ST_NEAR(S->meter, m));
    }

     
    o_plr_frame = stub_frame;
    for (int i = 0; i < WR_WEAPON_VTABLE_COUNT; ++i)
        if (WR_WEAPON_VTABLES[i].vtbl == 0x005CF458u) o_wpn_frame[i] = (void *)stub_wpn_frame;
    {
        S->meter = 50.0f; S->btOn = 0;
        set_key(0x10  , 1);
        frame(0.016f);
        ST(S->btOn == 1);
        ST(ST_NEAR(GV(float, G_TIME_SCALE), C->btWorldScale));    
        ST(ST_NEAR(st_seenDt, 0.016f));
        frame(0.016f * C->btWorldScale);                          
        ST(S->btOn == 1);
        ST(ST_NEAR(st_seenDt, 0.016f * C->btPlayerScale));        
        ST(ST_NEAR(GV(float, G_ELAPSED), 0.016f * C->btWorldScale));  
        ST(ST_NEAR(S->meter, 50.0f - 2 * 0.016f * C->drainPerSec));
         
        GV(float, G_ELAPSED) = 0.016f * C->btWorldScale;
        ((VoidFn)((void **)(uintptr_t)0x005CF458u)[VS_WPN_FRAME])(fWpn[1]);
        ST(ST_NEAR(st_seenWpnDt, 0.016f * C->btPlayerScale));
         
        uint8_t other[0x400] = {0};
        WR_PTR(other, 0) = (void *)(uintptr_t)0x005CF458u;
        ((VoidFn)((void **)(uintptr_t)0x005CF458u)[VS_WPN_FRAME])(other);
        ST(ST_NEAR(st_seenWpnDt, 0.016f * C->btWorldScale));
         
        HudFn saved = o_hud;
        o_hud = stub_hud;
        WR_PTR(fHud, OFS_HUD_ARMOR_BAR) = fElArmor;
        WR_PTR(fElArmor, OFS_UIEL_RENDER) = fReArmor;
        WR_PTR(fHud, OFS_HUD_KEY_BAR) = fElKey;
        WR_PTR(fElKey, OFS_UIEL_RENDER) = fReKey;
        WR_U32(fElKey, OFS_UIEL_FLAGS) = 0x2000u;
        WR_PTR(fReKey, 0x94) = fKeyText; WR_I32(fReKey, 0x98) = 64;    
        WR_F32(fP, OFS_PLR_ARMOR) = 7.0f;
        ST(((HudFn)((void **)(uintptr_t)VT_HUD_WINDOW)[VS_HUD_UPDATE])(fHud, NULL) == 7);
        ST(ST_NEAR(st_seenArmor, (float)(int)(S->meter + 0.5f)));
        ST(WR_F32(fP, OFS_PLR_ARMOR) == 7.0f);
        ST(WR_U32(fReArmor, OFS_RELEM_COLOR) == 0xFFFFC040u);      
        ST(!(WR_U32(fElKey, OFS_UIEL_FLAGS) & 0x2000u));           
        ST(fKeyText[0] == L'2' && fKeyText[1] == 0);                
        o_hud = saved;
         
        set_key(0x10, 0); frame(0.0048f);
        set_key(0x10, 1); frame(0.0048f);
        ST(S->btOn == 0);
        ST(GV(float, G_TIME_SCALE) == 1.0f);
        set_key(0x10, 0);
        frame(0.016f);
        ST(ST_NEAR(st_seenDt, 0.016f));
    }

     
    {
        WR_F32(fP, OFS_HEALTH) = 40.0f;
        S->painkillers = 2; S->pkCooldown = 0;
        set_key(0x23  , 1);
        for (int i = 0; i < 30; ++i) frame(0.016f);
        set_key(0x23, 0);
        ST(S->painkillers == 1);
        ST(WR_F32(fP, OFS_HEALTH) > 55.0f && WR_F32(fP, OFS_HEALTH) < 60.0f);    
        for (int i = 0; i < 60; ++i) frame(0.016f);
        ST(ST_NEAR(WR_F32(fP, OFS_HEALTH), 75.0f));
    }

     
    {
        WR_F32(fP, OFS_PLR_FLOOR_HEIGHT) = 0.0f;
        S->cooldown = 0; S->move = WP_MV_NONE; S->btOn = 0;
        const float m = S->meter;
        set_action(10, 1);                                 
        set_key(0x38  , 1);
        frame(0.016f);
        set_key(0x38, 0); set_action(10, 0);
        ST(S->move == WP_MV_SHOOTDODGE);
        ST(ST_NEAR(WR_F32(fP, OFS_PLR_VEL + 0), C->sdSpeed));   
        ST(ST_NEAR(WR_F32(fP, OFS_PLR_VEL + 4), C->sdHop));
        ST(WR_I32(fWpn[1], OFS_WPN_CLIP) == 12);                
        ST(ST_NEAR(GV(float, G_TIME_SCALE), C->sdWorldScale));
        WR_F32(fP, OFS_PLR_FLOOR_HEIGHT) = 0.3f;                     
        for (int i = 0; i < 30; ++i) frame(0.016f * C->sdWorldScale);
        ST(S->move == WP_MV_SHOOTDODGE && ST_NEAR(S->meter, m));   
        WR_F32(fP, OFS_PLR_FLOOR_HEIGHT) = 0.0f;                     
        frame(0.016f * C->sdWorldScale);
        ST(S->move == WP_MV_RECOVER);
        for (int i = 0; i < 40; ++i) frame(0.016f * C->sdWorldScale);
        ST(S->move == WP_MV_NONE && GV(float, G_TIME_SCALE) == 1.0f);
    }

     
    {
        S->move = WP_MV_SHOOTDODGE;
        const float ev = C->sdEvadeChance;
        C->sdEvadeChance = 1.0f;
        WR_F32(fDmg, OFS_DMG_AMOUNT) = 30.0f;
        WR_I32(fDmg, OFS_DMG_TYPE) = 0;
        ((DmgFn)((void **)(uintptr_t)VT_PLAYER)[VS_PLR_CDT_FIREABLE])(fP, fDmg);
        ST(ST_NEAR(WR_F32(fP, OFS_HEALTH), 75.0f));
        ST(ST_NEAR(WR_F32(fDmg, OFS_DMG_AMOUNT), 30.0f));       
        C->sdEvadeChance = ev;
        S->move = WP_MV_NONE;
    }

     
    {
        S->meter = 64.0f; S->painkillers = 5;
        g_nsc = 0;
        WRML_SaveArgs sa = { "selftest.sav", 1 };
        fire(WRML_EV_SAVE, &sa);
        sc_write("selftest.sav");
        S->meter = 1.0f; S->painkillers = 0;
        sc_read("selftest.sav");
        fire(WRML_EV_LOAD, &sa);
        frame(0.016f);
        ST(ST_NEAR(S->meter, 64.0f) && S->painkillers == 5);
    }

     
    {
        S->btOn = 1;
        frame(0.016f);
        WR_U32(fP, OFS_PLR_MOVEFLAGS) |= 2u;
        frame(0.016f);
        ST(S->btOn == 0 && GV(float, G_TIME_SCALE) == 1.0f);
    }

     
    {
        static const uint8_t bytes[5] = {0x8B, 0x54, 0x24, 0x04, 0x56};
        static const uint8_t wrong[5] = {0x8B, 0x54, 0x24, 0x04, 0x57};
        ST(!wrml_detour(0x00425CC0u, wrong, 5, 0, (void *)st_detour, (void **)&st_tramp));
        ST(wrml_detour(0x00425CC0u, bytes, 5, 0, (void *)st_detour, (void **)&st_tramp));
        ST(!wrml_detour(0x00425CC0u, bytes, 5, 0, (void *)st_detour, (void **)&st_tramp));  
        WR_I32(fP, OFS_PLR_POWERUPS + 8) = 2;
        ST(((IsActFn)(uintptr_t)0x00425CC0u)(fP, 1) == 11);
        ST(((IsActFn)(uintptr_t)0x00425CC0u)(fP, 0) == 10);
    }

     
    {
        typedef int (WR_FASTCALL *ExistFn)(char *);
        typedef int (WR_THISCALL *FioInit)(void *, char *, int);
        ExistFn exist = (ExistFn)(uintptr_t)F_FIO_IS_EXIST;
        ST(exist((char *)"data\\selftest_override.txt") == 1);
        ST(exist((char *)"DATA/SelfTest_Override.TXT") == 1);          
        ST(exist((char *)"data\\definitely_missing.txt") == 0);       
        ST(exist((char *)"wrml.ini") == 1);                             
        uint8_t fio[0x200];
        memset(fio, 0, sizeof fio);
        WR_PTR(fio, 0) = (void *)(uintptr_t)0x005DA000u;   
        ST(((FioInit)(uintptr_t)F_FIO_DISK_INIT)(fio, (char *)"data\\selftest_override.txt", 5) == 1);
        ST(strstr((char *)fio + 8, "mods\\override\\data\\selftest_override.txt") != NULL);
        ((VoidFn)(uintptr_t)F_FIO_DISK_TERM)(fio);
        ST(wrml_overrides_hits() == 1);
    }

     
    {
        HMODULE wxm = GetModuleHandleA("wramx.dll");
        ST(wxm != NULL);
        if (!wxm) goto done;
        WxCountFn count = (WxCountFn)(void *)GetProcAddress(wxm, "wramxPluginCount");
        wx_call = (WxCallFn)(void *)GetProcAddress(wxm, "wramxCallPublic");
        WxCountFn menuOpen = (WxCountFn)(void *)GetProcAddress(wxm, "wramxMenuOpen");
        WxSelFn menuSel = (WxSelFn)(void *)GetProcAddress(wxm, "wramxMenuSelect");
        WxVoidFn watch = (WxVoidFn)(void *)GetProcAddress(wxm, "wramxWatch");
        ST(count && wx_call && menuOpen && menuSel && watch);
        if (!count || !wx_call || !menuOpen || !menuSel || !watch) goto done;
        WR_U32(fP, OFS_PLR_MOVEFLAGS) = 0;
        WR_F32(fP, OFS_HEALTH) = 80.0f;
        GV(float, G_TIME_SCALE) = 1.0f;

        ST(count() == 32);                                   

         
        {
            ST(((uint32_t *)(uintptr_t)0x005CFF90u)[VS_WPN_SHOOT] == (uint32_t)(uintptr_t)hk_wpn_shoot);
            ST(((uint32_t *)(uintptr_t)0x005CFF90u)[VS_WPN_SHOOTFN] == (uint32_t)(uintptr_t)hk_wpn_shootfn);
            WR_PTR(fWpn[0], 0) = (void *)(uintptr_t)0x005CFF90u;
             
            int shovelIdx = 0;
            for (int i = 0; i < WR_WEAPON_VTABLE_COUNT; ++i) if (WR_WEAPON_VTABLES[i].vtbl == 0x005CFF90u) shovelIdx = i;
            void *savedShootFn = o_wpn_shootfn[shovelIdx];
            o_wpn_shootfn[shovelIdx] = (void *)stub_shootfn;
            WRML_V3 aim = { 0.0f, 3.0f, 4.0f };
            ST(((ShootFnFn)((void **)(uintptr_t)0x005CFF90u)[VS_WPN_SHOOTFN])(fWpn[0], NULL, &aim) == 1);
            o_wpn_shootfn[shovelIdx] = savedShootFn;
             
            uint8_t msg[0x60];
            memset(msg, 0xCD, sizeof msg);
            void *savedScene = GV(void *, G_SCENE), *savedCam = GV(void *, G_CAMERA);
            GV(void *, G_SCENE) = NULL;                       
            GV(void *, G_CAMERA) = NULL;                      
            ((ShootFn)((void **)(uintptr_t)0x005CFF90u)[VS_WPN_SHOOT])(fWpn[0], msg);   
            ST(wx("selftest.wrx", "t_shot", 0) == 1000 + 0 + 0 + 1);    
            ST(wx("selftest.wrx", "t_dir_y100", 0) == 60);               
            ST(wx("selftest.wrx", "t_spawned", 0) == 0);
            WRML_V3 o0 = { 0, 0, 0 }, d0 = { 0, 0, 1 };
            ST(wrml_model_create("pwp_svl_item", &o0, &d0) == 0);    
            {
                 
                static uint8_t fScn[0x400], fInst[0x200];
                memset(fInst, 0, sizeof fInst);
                extern void *(WR_THISCALL *wrml_create_inst)(void *, void *, void *, int);
                void *(WR_THISCALL *savedCI)(void *, void *, void *, int) = wrml_create_inst;
                wrml_create_inst = st_create_inst;
                st_instOut = fInst;
                wrml_st_find_tpl = st_find_tpl;
                GV(void *, G_SCENE) = fScn;
                 
                static void *lvlVT[16];
                static void *fLvl[1] = { lvlVT };
                lvlVT[0x2C / 4] = (void *)st_inst_load;
                void *savedLvl = GV(void *, G_SYS_LEVEL);
                const uint32_t savedApp2 = GV(uint32_t, G_APPSTATE);
                GV(void *, G_SYS_LEVEL) = fLvl;
                GV(uint32_t, G_APPSTATE) |= 0x40000u;
                st_loaded = NULL;
                int mh = wrml_model_create("st_model", &o0, &d0);
                ST(mh != 0 && (WR_U32(fInst, 4) & 0x10u));
                ST(st_loaded == fInst);
                GV(void *, G_SYS_LEVEL) = savedLvl;
                GV(uint32_t, G_APPSTATE) = savedApp2;
                wrml_models_level_reset();
                GV(void *, G_SCENE) = NULL;
                wrml_st_find_tpl = NULL;
                wrml_create_inst = savedCI;
            }
            ST(wrml_models_count() == 0);
            ST(wx("selftest.wrx", "t_spawn_none", 0) == 0);            
            GV(void *, G_SCENE) = savedScene;
            GV(void *, G_CAMERA) = savedCam;
        }

         
        wrml_exec("arena_reset");
        ST(wx("arena.wrx", "arena_t_kill", 0) == 10);        
        ST(wx("arena.wrx", "arena_t_kill", 0) == 20);        
        ST(wx("arena.wrx", "arena_t_kill", 0) == 40);        
        ST(wx("arena.wrx", "arena_t_state", 0) == 3052);     
        wrml_exec("arena_rage");
        ST(wx("arena.wrx", "arena_t_state", 0) == 3100);
        wrml_exec("arena_reset");
        ST(wx("arena.wrx", "arena_t_state", 0) == 0);

         
        {
            static const char *mods[] = { "gungame.wrx", "announcer.wrx", "jetpack.wrx", "survival.wrx", "xp_levels.wrx" };
            for (int i = 0; i < 5; ++i) {
                int r = wx(mods[i], "wr_hud_draw", 0);
                wrml_log("selftest", "mod %s: wr_hud_draw -> %d", mods[i], r);
                ST(r == 0);                                   
            }
             
            int xp = wx("xp_levels.wrx", "xp_t_state", 0);
            wrml_log("selftest", "xp_levels state %d", xp);
            ST(xp > 0);
            char xpPath[MAX_PATH];
            snprintf(xpPath, sizeof xpPath, "%s\\wramx\\data\\xp.txt", g_gameDir);
            ST(GetFileAttributesA(xpPath) != INVALID_FILE_ATTRIBUTES);
             
            float savedFloor = WR_F32(fP, OFS_PLR_FLOOR_HEIGHT);
            WR_F32(fP, OFS_PLR_FLOOR_HEIGHT) = 3.0f;
            WR_F32(fP, OFS_PLR_VEL + 4) = 0.0f;
            wx("arena.wrx", "task_slowmo_end", 0);            
            frame(0.016f); frame(0.016f);                     
            WR_F32(fP, OFS_PLR_VEL + 4) = 0.0f;
            set_action(14, 1);
            for (int i = 0; i < 5; ++i) frame(0.016f);
            float vy = WR_F32(fP, OFS_PLR_VEL + 4);
            wrml_log("selftest", "jetpack: vel.y after 5 frames = %.3f", vy);
            ST(vy > 3.4f && vy < 3.8f);                       
            set_action(14, 0);
            WR_F32(fP, OFS_PLR_FLOOR_HEIGHT) = savedFloor;
            WR_F32(fP, OFS_PLR_VEL + 4) = 0.0f;
             
            void *sc = GV(void *, G_SCENE);
            GV(void *, G_SCENE) = NULL;
            ST(wrml_exec("survival_start"));
            GV(void *, G_SCENE) = sc;
            int gaveUp = 0, rtErr = 0;
            for (int i = 0; i < wrml_con_line_count(); ++i) {
                const char *l = wrml_con_line(i);
                if (strstr(l, "nothing could be spawned")) gaveUp = 1;
                if (strstr(l, "run time error") && (strstr(l, "gungame") || strstr(l, "announcer") ||
                    strstr(l, "jetpack") || strstr(l, "survival") || strstr(l, "xp_levels"))) {
                    rtErr = 1; wrml_log("selftest", "mod error: %s", l);
                }
            }
            ST(gaveUp);
             
            ST(wrml_exec("xp_menu"));
            int m1 = menuOpen();
            ST(m1 >= 0);
            menuSel(1);                                       
            ST(menuOpen() == m1);                             
            menuSel(10);
            ST(menuOpen() < 0);
            for (int i = 0; i < wrml_con_line_count(); ++i) {
                const char *l = wrml_con_line(i);
                if (strstr(l, "run time error") && (strstr(l, "gungame") || strstr(l, "announcer") ||
                    strstr(l, "jetpack") || strstr(l, "survival") || strstr(l, "xp_levels"))) {
                    rtErr = 1; wrml_log("selftest", "mod error: %s", l);
                }
            }
            ST(!rtErr);
        }
        ST(wx("bad.wrx", "anything", 0) == -999);            
        ST(wx("selftest.wrx", "t_strings", 0) == 1);
         
        {
            static const char *amxx[] = { "t_vformat", "t_arrays", "t_tries", "t_packs", "t_plugins_api", "t_vault", "t_regex", "t_json", "t_lang" };
            for (int i = 0; i < (int)(sizeof amxx / sizeof *amxx); ++i) {
                int r = wx("selftest.wrx", amxx[i], 0);
                if (r != 1) wrml_log("selftest", "%s -> %d", amxx[i], r);
                ST(r == 1);
            }
            ST(wx("st_api.wrx", "st_total", 0) == 5);
        }
        ST(wx("selftest.wrx", "t_files", 0) == 1);
        ST(wx("selftest.wrx", "t_vectors", 0) == 1);
        {    
            float g15 = 15.0f;
            int bits15; memcpy(&bits15, &g15, 4);
            ST(*(uint32_t *)(uintptr_t)0x0041ECACu == 0x41F00000u);
            ST(wx("selftest.wrx", "t_phys_set", 0x41700000) == 15);        
            ST(*(int32_t *)(uintptr_t)0x0041ECACu == bits15);
            ST(*(uint32_t *)(uintptr_t)0x0041FBA0u == 0x41600000u);      
            ST(wx("selftest.wrx", "t_phys_reset", 0) == 3010);
            ST(*(uint32_t *)(uintptr_t)0x0041ECACu == 0x41F00000u && *(uint32_t *)(uintptr_t)0x0041FBA0u == 0x41200000u);
            ST(GetFileAttributesA("escape.txt") == INVALID_FILE_ATTRIBUTES);
        }

         
        {
            int found = 0, caller = 0;
            ST(wx("selftest.wrx", "t_deep", 2) == 1);            
            ST(wx("selftest.wrx", "t_deep", 9) == -999);         
            char oobAt[96], deepAt[96];
            snprintf(oobAt, sizeof oobAt, "wramx_selftest.sma(%d), function t_oob", wx("selftest.wrx", "t_oob_line", 0));
            snprintf(deepAt, sizeof deepAt, "called from wramx_selftest.sma(%d), function t_deep", wx("selftest.wrx", "t_deep_line", 0));
            for (int i = 0; i < wrml_con_line_count(); ++i) {     
                const char *l = wrml_con_line(i);
                if (strstr(l, oobAt)) found = 1;
                if (strstr(l, deepAt)) caller = 1;
            }
            ST(found);
            ST(caller);
            ST(wx("selftest.wrx", "t_strings", 0) == 1);          
        }

         
        ST(wrml_exec("st_value 42"));
        ST(wx("selftest.wrx", "t_cvar_is", 42) == 1);
        {
            char path[MAX_PATH], text[4096] = {0};
            snprintf(path, sizeof path, "%s\\wramx\\configs\\wramx.cfg", g_gameDir);
            FILE *f = fopen(path, "r");
            ST(f != NULL);
            if (f) { fread(text, 1, sizeof text - 1, f); fclose(f); }
            ST(strstr(text, "st_value \"5\"") != NULL);         
            ST(strstr(text, "wr_killmenu_announce") != NULL);
        }

         
        ST(wrml_exec("st_cmd hello 7"));
        ST(wx("selftest.wrx", "t_cmd_ok", 0) == 1);
        extern const char *wrml_bind_get(int key);
        ST(wrml_bind_get(0x3F) && !strcmp(wrml_bind_get(0x3F), "wr_killmenu"));    

         
        ST(wx("selftest.wrx", "t_cvar_hook_start", 0) == 1);
        ST(wx("selftest.wrx", "t_task_start", 0) == 1);
        int f0 = wx("selftest.wrx", "t_frames", 0);
        for (int i = 0; i < 12; ++i) frame(0.1f);
        ST(wx("selftest.wrx", "t_frames", 0) == f0 + 12);
        ST(wx("selftest.wrx", "t_tasks_result", 0) == 1);
        ST(wx("selftest.wrx", "t_cvar_hook_result", 0) == 1);

         
        wx("selftest.wrx", "t_slowmo", 1);
        frame(0.016f);
        ST(ST_NEAR(GV(float, G_TIME_SCALE), 0.5f));
        wx("selftest.wrx", "t_slowmo", 0);
        frame(0.008f);
        ST(GV(float, G_TIME_SCALE) == 1.0f);

         
        void *savedFirst = WR_PTR((void *)(uintptr_t)G_MSG_SYSTEM, 0x20);
        link_fake_ents();
        ST(wx("selftest.wrx", "t_ents", 0) == 231);
        ST(wx("selftest.wrx", "t_npc_ctl", 0) == 1);
        ST(ST_NEAR(WR_F32(fEnt[2], OFS_NPC_ANIMRATE), 1.75f));

         
        api_subscribe(WRML_EV_MESSAGE, st_on_msg, NULL);
        GetInputFn realGI = t_get_input;
        t_get_input = stub_get_input;
        ST(wrml_exec("wr_killmenu"));
        ST(menuOpen() >= 0);
        float *keys = (float *)(fInp + OFS_INP_KEYS);
        keys[0x02] = 1.0f; keys[0x10] = 1.0f;
        hk_get_input(fInp);
        ST(keys[0x02] == 0.0f && keys[0x10] == 1.0f);        
        wrml_exec("st_double_npc_damage 1");
        st_msgCount = 0;
        menuSel(1);                                           
        ST(menuOpen() < 0);
        ST(st_msgCount == 2 && st_msgTarget[0] == fEnt[0] && st_msgTarget[1] == fEnt[1]);
        ST(st_msgType == 4 && ST_NEAR(st_msgAmount, 102.0f));  
        keys[0x02] = 1.0f;
        hk_get_input(fInp);
        ST(keys[0x02] == 1.0f);                               
        t_get_input = realGI;
        wrml_exec("st_double_npc_damage 0");

         
        WR_U32(fDmg, OFS_DMG_SRC) = 0x1234;
        const int deathsBefore = wx("selftest.wrx", "t_deaths", 0) / 10;    
        ((DmgFn)(uintptr_t)call_dest(CS_NPC_DEATH))(fEnt[0], fDmg);
        ST(wx("selftest.wrx", "t_deaths", 0) == (deathsBefore + 1) * 10 + 1);
        WR_PTR((void *)(uintptr_t)G_MSG_SYSTEM, 0x20) = savedFirst;
        wrml_ent_invalidate();

         
        WR_PTR(fP, OFS_PLR_CAMCTRL) = fCamCtrl;
        memset(fCamCtrl, 0, sizeof fCamCtrl);
        hk_shoot_notify(fCamCtrl, 2);                         
        ST(ST_NEAR(WR_F32(fCamCtrl, 0x20), 0.35f));
        memset(fCamCtrl, 0, sizeof fCamCtrl);
        wrml_exec("st_block_kick 1");
        hk_shoot_notify(fCamCtrl, 2);
        ST(WR_F32(fCamCtrl, 0x20) == 0.0f);
        ST(wx("selftest.wrx", "t_fires", 0) == 201);          
        wrml_exec("st_block_kick 0");

         
        ST(wx("selftest.wrx", "t_weapon", 0) == 1);
        ST(*(uint32_t *)(uintptr_t)0x00408507u != 0x005CF16Cu);         
        ST(**(float **)(uintptr_t)0x00408507u == 80.0f);

         
        ST(wx("selftest.wrx", "t_player", 0) == 1);
        WR_U32(fP, OFS_PLR_MOVEFLAGS) = 0;
        memset(fP + OFS_PLR_VEL, 0, 12);

         
        WR_PTR(fP, OFS_ENT_ANIM) = fPlrAnim;
        WR_F32(fP, OFS_PLR_PITCH) = 90.0f;
        ST(wx("selftest.wrx", "t_punch", 0) == 1);
        ST(ST_NEAR(WR_F32(fP, OFS_PLR_PITCH), 80.0f));
        WR_PTR(fP, OFS_ENT_ANIM) = NULL;

         
        g_nsc = 0;
        WRML_SaveArgs sa2 = { "selftest2.sav", 1 };
        fire(WRML_EV_SAVE, &sa2);
        sc_write("selftest2.sav");
        sc_read("selftest2.sav");
        fire(WRML_EV_LOAD, &sa2);
        ST(wx("selftest.wrx", "t_loaded", 0) == 42);

         
        {
            char path[MAX_PATH];
            snprintf(path, sizeof path, "%s\\wramx\\plugins\\selftest.wrx", g_gameDir);
            HANDLE h = CreateFileA(path, FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
            FILETIME ft;
            SYSTEMTIME now;
            GetSystemTime(&now);
            now.wYear += 1;
            SystemTimeToFileTime(&now, &ft);
            ST(h != INVALID_HANDLE_VALUE && SetFileTime(h, NULL, NULL, &ft));
            if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
            watch();
            ST(count() == 32);
            ST(wx("selftest.wrx", "t_inits", 0) == 2);        
            ST(wx("selftest.wrx", "t_cvar_is", 42) == 1);     
        }

         
        {
            link_fake_ents();
            GetInputFn realGI3 = t_get_input;

             
            typedef int (WR_FASTCALL *RegFn)(const char *, int, int, void *, const char *, int);
            ST(((RegFn)(uintptr_t)F_ENT_REGISTER_CLASS)("ai_rat", 0x244E5043, 0x32, (void *)(uintptr_t)0x0044CC50u, "ai_rat", 0) == 1);
            ST(!wrml_class_exists("ai_kamikaze"));                  
            wrml_classes_ready();
            ST(wrml_class_exists("ai_kamikaze"));
            {
                uint8_t *rec = NULL;
                int n = *(int *)(uintptr_t)G_ENT_CLASS_COUNT;
                for (int i = 0; i < n; ++i)
                    if (!strcmp((char *)(uintptr_t)(G_ENT_CLASS_TABLE + i * 0x90), "ai_kamikaze"))
                        rec = (uint8_t *)(uintptr_t)(G_ENT_CLASS_TABLE + i * 0x90);
                ST(rec != NULL);
                if (rec) {
                    ST(*(uint32_t *)(rec + 0x48) == 0x0044CC50u);    
                    ST(*(int *)(rec + 0x44) == 0x32 && *(uint32_t *)(rec + 0x40) == 0x244E5043u);
                    ST(!strcmp((char *)rec + 0x4C, "ai_rat") && *(int *)(rec + 0x8C) == 1);
                }
                char tplName[64] = "";
                typedef int (WR_FASTCALL *TplNameFn)(const char *, char *);
                ST(((TplNameFn)(uintptr_t)0x004F5F80u)("ai_kamikaze", tplName) == 1 && !strcmp(tplName, "ai_rat"));
                ST(wrml_register_class("st_late", "ai_rat", "st_model") && wrml_class_exists("st_late"));
                ST(!wrml_register_class("st_bad", "no_such_base", "") );

                 
                ST(((RegFn)(uintptr_t)F_ENT_REGISTER_CLASS)("sfx_bsk_bullet", 0x5042534B, 0x2D, (void *)(uintptr_t)0x00407F20u, NULL, 1) == 1);
                char used[128];
                st_tplSeen[0] = 0;
                wrml_st_find_tpl = st_find_tpl;
                ST(wrml_entity_tpl("sfx_bsk_bullet", NULL, used, sizeof used) == 1);
                ST(!strcmp(used, "sfx_bsk_bullet") && !strcmp(st_tplSeen, "sfx_bsk_bullet"));
                ST(wrml_entity_tpl("ai_kamikaze", NULL, used, sizeof used) == 1 && !strcmp(used, "ai_rat"));
                ST(wrml_entity_tpl("ai_rat", "st_model", used, sizeof used) == 1 && !strcmp(used, "st_model"));
                ST(wrml_entity_tpl("sfx_bsk_bullet", "st_nomodel", used, sizeof used) == 0);    
                ST(wrml_entity_tpl("sfx_bsk_bullet", "st_missing", used, sizeof used) == 0);    
                wrml_st_find_tpl = NULL;
            }

             
            WR_PTR(fEntAnim[2], 0x1C) = (void *)"ai_kamikaze";
            wrml_ent_invalidate();
            void *savedScene2 = GV(void *, G_SCENE);
            GV(void *, G_SCENE) = NULL;                             
            st_msgCount = 0;
            WR_U32(fP, OFS_PLR_MOVEFLAGS) = 0;
            frame(0.016f);
            int kamiKilled = 0;
            for (int i = 0; i < st_msgCount && i < 8; ++i) if (st_msgTarget[i] == fEnt[2]) kamiKilled = 1;
            wrml_log("selftest", "kamikaze: %d message(s), killed %d, tracked %d", st_msgCount, kamiKilled,
                     wx("kamikaze.wrx", "kami_t_count", 0));
            ST(kamiKilled && st_msgType == 4);
            GV(void *, G_SCENE) = savedScene2;
            WR_PTR(fEntAnim[2], 0x1C) = (void *)fEntClass[2];
            wrml_ent_invalidate();
            wx("kamikaze.wrx", "wr_level_start", 0);                

             
            static uint8_t fTpl[0x100], fSeqs[3 * 0x88];
            memset(fSeqs, 0, sizeof fSeqs);
            strcpy((char *)fSeqs, "IDLE"); strcpy((char *)fSeqs + 0x88, "TROT"); strcpy((char *)fSeqs + 0x110, "JUMP");
            WR_I32(fTpl, 0x8C) = 3; WR_PTR(fTpl, 0x90) = fSeqs;
            WR_PTR(fEntAnim[0], 0x138) = fTpl;
            ST(wrml_anim_count(fEnt[0]) == 3);
            ST(!strcmp(wrml_anim_name(fEnt[0], 1), "TROT"));
            ST(wrml_anim_find(fEnt[0], "JUMP") == 2 && wrml_anim_find(fEnt[0], "SWIM") == -1);
            ST(wrml_anim_set(fEnt[0], 1, 0.25f, 1));                
            float at = 0;
            ST(wrml_anim_get(fEnt[0], &at) == 1 && at == 0.25f);
            WR_I32(fEntAnim[0], 0xE0) = 0;                          
            wrml_anim_frame();
            ST(wrml_anim_get(fEnt[0], NULL) == 1);                  
            wrml_anim_release(fEnt[0]);
            WR_I32(fEntAnim[0], 0xE0) = 2;
            wrml_anim_frame();
            ST(wrml_anim_get(fEnt[0], NULL) == 2);
            ST(wx("selftest.wrx", "t_anim", (int)(intptr_t)fEnt[0]) == 321);
            ST(!wrml_anim_set(fEnt[0], 7, 0, 0));                   

             
            {
                static uint8_t fSndSys[0x100], fChnList[0x40];
                memset(fSndSys, 0, sizeof fSndSys); memset(fChnList, 0, sizeof fChnList);
                memset(st_chans, 0, sizeof st_chans);
                st_chnAdded = 0;
                WR_PTR(fSndSys, 0x30) = fChnList;
                WR_PTR(fChnList, 0x0C) = st_chans;
                void *savedSys = GV(void *, G_SYS_SOUND);
                GV(void *, G_SYS_SOUND) = fSndSys;
                NewFn savedNew = wrml_snd_new; AddChnFn savedAdd = wrml_snd_add_channel;
                wrml_snd_new = st_new; wrml_snd_add_channel = st_add_chn;
                wrml_st_snd_nomgr_ok = 1;
                wrml_ent_sound_reset();
                wrml_ent_invalidate();

                ST(wrml_ent_sound(fEnt[1], "st_scream", 1, 0.0f) == 1);
                ST(st_chnAdded == 1 && st_chans[0] && (uint32_t)(uintptr_t)WR_PTR(st_chans[0], 0) == VT_SND_CHN_SPH);
                ST(st_chans[0] && WR_F32(st_chans[0], 0x88) == 100.0f && WR_F32(st_chans[0], 0x8C) == 360.0f);
                ST(st_lastEnt == fEnt[1]);
                ST(wrml_ent_sound(fEnt[1], "st_scream", 1, 0.0f) == 1 && st_chnAdded == 1);    
                ST(!wrml_ent_sound_playing(fEnt[1]));
                ST(wrml_ent_sound_stop(fEnt[1]) == 1);
                WR_I32(fEnt[1], 0x34) = 0;                      
                ST(wrml_ent_sound_stop(fEnt[1]) == 0);          
                ST(wrml_ent_sound(fEnt[1], "st_scream", 2, 0.0f) == 1 && st_chnAdded == 2);
                ST(wrml_ent_sound((void *)(uintptr_t)0x1234, "x", 0, 0.0f) == 0);    
                ST(wrml_ent_sound(fEnt[1], "x", 5, 0.0f) == 0);                      

                 
                WR_PTR(fEntAnim[0], 0x1C) = (void *)"ai_kamikaze";
                wrml_ent_invalidate();
                wrml_exec("kamikaze_range 0");
                int before = wrml_st_ent_sound_calls, added = st_chnAdded;
                WR_U32(fP, OFS_PLR_MOVEFLAGS) = 0;
                frame(0.016f); frame(0.016f); frame(0.016f);
                wrml_log("selftest", "kamikaze scream: %d EntSound call(s), %d channel(s) made",
                         wrml_st_ent_sound_calls - before, st_chnAdded - added);
                ST(wrml_st_ent_sound_calls - before >= 2 && st_chnAdded - added == 1);
                wrml_exec("kamikaze_range 1.6");
                WR_PTR(fEntAnim[0], 0x1C) = (void *)fEntClass[0];
                wrml_ent_invalidate();
                wx("kamikaze.wrx", "wr_level_start", 0);

                wrml_snd_new = savedNew; wrml_snd_add_channel = savedAdd;
                wrml_st_snd_nomgr_ok = 0;
                GV(void *, G_SYS_SOUND) = savedSys;
                wrml_ent_sound_reset();
            }

             
            {
                static uint8_t fList[0x240], fDom[2][0x100], fObj[2][0x40];
                static float pts[6] = { 0, 0, 2, 3, 4, 5 };
                memset(fList, 0, sizeof fList); memset(fDom, 0, sizeof fDom); memset(fObj, 0, sizeof fObj);
                WR_PTR(fList, 0) = (void *)(uintptr_t)VT_DOM_ACT;
                WR_I32(fList, 0x9C) = 2;
                for (int i = 0; i < 2; ++i) {
                    WR_PTR(fList, 0xA0 + 4 * i) = fDom[i];
                    WR_PTR(fDom[i], 0xC8) = fObj[i];
                    float *lo = (float *)(fDom[i] + 0x94 + 0x18), *hi = (float *)(fDom[i] + 0x94 + 0x24);
                    lo[0] = 1.0f; lo[1] = 0.0f; lo[2] = 2.0f; hi[0] = 3.0f; hi[1] = 4.0f; hi[2] = 6.0f;
                }
                WR_PTR(fObj[0], 0x18) = (void *)"&dom_act_gate";
                WR_PTR(fObj[1], 0x18) = (void *)"&dom_act_door";
                WR_U32(fDom[1], 0xD0) = 1;                       
                WR_I32(fDom[1], 0x94 + 4) = 1;                   
                WR_PTR(fDom[1], 0x94 + 0x30) = pts;
                extern void *wrml_st_dom_lists[];
                wrml_st_dom_lists[5] = fList;
                static uint8_t fWrongList[0x240];
                memset(fWrongList, 0, sizeof fWrongList);
                WR_PTR(fWrongList, 0) = (void *)(uintptr_t)VT_DOM_ACT;     
                WR_I32(fWrongList, 0x9C) = 3;
                wrml_st_dom_lists[9] = fWrongList;

                ST(wrml_dom_kinds() == 11 && wrml_dom_count(5) == 2 && wrml_dom_count(9) == 0);
                const char *nm = NULL; WRML_V3 a, b;
                ST(wrml_dom_info(5, 1, &nm, &a, &b) == 3 && !strcmp(nm, "&dom_act_door") && a.x == 1.0f && b.z == 6.0f);
                ST(wrml_dom_info(5, 0, &nm, NULL, NULL) == 1);
                float px = 0, pz = 0;
                ST(wrml_dom_point(5, 1, 2, &px, &pz) == 3 && px == 4.0f && pz == 5.0f);
                ST(wrml_dom_point(5, 1, 3, &px, &pz) == 0 && wrml_dom_point(5, 0, 0, &px, &pz) == 0);
                ST(wx("selftest.wrx", "t_dom", 0) == 111111);
                ST(wx("selftest.wrx", "t_parse", 0) == 1);
                ST(wrml_exec("dbg_domains") && wrml_exec("dbg_domains dom_act") && wrml_exec("dbg_where"));
                ST(wrml_exec("dbg_ents"));

                 
                static __attribute__((aligned(16))) uint8_t fCam[0x200];
                memset(fCam, 0, sizeof fCam);
                WR_F32(fCam, 0x40) = 1.0f; WR_F32(fCam, 0x54) = 1.0f; WR_F32(fCam, 0x68) = 1.0f; WR_F32(fCam, 0x7C) = 1.0f;
                WR_F32(fCam, 0x80) = 1.0f;
                WR_F32(fCam, 0x158) = 100.0f; WR_F32(fCam, 0x13C) = 320.0f;
                WR_F32(fCam, 0x15C) = 100.0f; WR_F32(fCam, 0x140) = 240.0f;
                void *savedCam2 = GV(void *, G_CAMERA);
                GV(void *, G_CAMERA) = fCam;
                int w2s = wx("selftest.wrx", "t_w2s", 0);
                wrml_log("selftest", "world_to_screen (1,2,10) -> %d", w2s);
                ST(w2s == 330 * 1000 + 220);                     
                GV(void *, G_CAMERA) = savedCam2;

                 
                char path[MAX_PATH];
                snprintf(path, sizeof path, "%s\\wrml_cmd.txt", wrml_game_dir());
                FILE *cf = fopen(path, "w");
                if (cf) { fputs("st_tool_cmd_marker 1\necho from-a-tool\n", cf); fclose(cf); }
                wrml_exec("dbg_live 1");
                wrml_exec("dbg_live_rate 0.05");
                for (int i = 0; i < 20; ++i) { Sleep(15); frame(0.016f); }
                wrml_exec("dbg_live 0");
                ST(GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES);     
                int sawEcho = 0;
                for (int i = 0; i < wrml_con_line_count(); ++i) if (!strcmp(wrml_con_line(i), "from-a-tool")) sawEcho = 1;
                ST(sawEcho);
                snprintf(path, sizeof path, "%s\\wrml_live.txt", wrml_game_dir());
                FILE *lf = fopen(path, "r");
                int sawHead = 0, sawDom = 0, sawEnd = 0, sawEnt = 0, sawList = 0;
                if (lf) {
                    char line[512];
                    while (fgets(line, sizeof line, lf)) {
                        if (!strncmp(line, "WRML_LIVE 1", 11)) sawHead = 1;
                        if (strstr(line, "dom 5 1 1 1.000 0.000 2.000 3.000 4.000 6.000 &dom_act_door")) sawDom = 1;
                        if (!strncmp(line, "domlist 5 dom_act 2", 19)) sawList = 1;
                        if (!strncmp(line, "ent ", 4) && strstr(line, "ai_mino")) sawEnt = 1;
                        if (!strncmp(line, "end", 3)) sawEnd = 1;
                    }
                    fclose(lf);
                }
                wrml_log("selftest", "live file: head %d domlist %d dom %d ent %d end %d", sawHead, sawList, sawDom, sawEnt, sawEnd);
                ST(lf && sawHead && sawList && sawDom && sawEnt && sawEnd);
                DeleteFileA(path);

                 
                {
                    float age = -1; const char *cls = NULL; WRML_V3 p;
                    wrml_dbg_event(0, NULL, NULL, NULL);         
                    frame(0.016f);
                    WR_PTR(fEnt[1], 8) = NULL;                   
                    wrml_ent_invalidate();
                    frame(0.016f);
                    int t = wrml_dbg_event(0, &cls, &p, &age);
                    wrml_log("selftest", "spawn log: %d %s", t, cls ? cls : "-");
                    ST(t == -1 && cls && !strcmp(cls, "ai_cyclop"));
                    WR_PTR(fEnt[1], 8) = fEnt[2] + 4;
                    wrml_ent_invalidate();
                    frame(0.016f);
                    t = wrml_dbg_event(0, &cls, &p, &age);
                    ST(t == 1 && cls && !strcmp(cls, "ai_cyclop"));
                }
                 
                {
                    extern void wrml_render_test_enter(int on);
                    wrml_exec("dbg_overlay 1");
                    int errs = 0, n0 = wrml_con_line_count();
                    wrml_render_test_enter(1);
                    int r = wx("level_debugger.wrx", "wr_hud_draw", 0);
                    wrml_render_test_enter(0);
                    for (int i = n0; i < wrml_con_line_count(); ++i) if (strstr(wrml_con_line(i), "error")) ++errs;
                    wrml_log("selftest", "level_debugger overlay: %d, %d error line(s), gameplay %d", r, errs,
                             wx("selftest.wrx", "t_gameplay", 0));
                    ST(r == 0 && errs == 0);
                    wrml_exec("dbg_overlay 0");
                }
                wrml_st_dom_lists[5] = NULL;
                wrml_st_dom_lists[9] = NULL;
            }

             
            static uint8_t fSnd[0x2000];
            memset(fSnd, 0, sizeof fSnd);
            WR_PTR(fSnd, 0) = (void *)(uintptr_t)VT_SND_LOW;
            void *savedSnd = GV(void *, G_SND_LOW);
            GV(void *, G_SND_LOW) = fSnd;
            ST(((uint32_t *)(uintptr_t)VT_SND_LOW)[VS_SND_SET_MUSIC] == (uint32_t)(uintptr_t)hk_set_music_addr());
            ST(wrml_music_play("st_track", -3.0f, 1) == 1);
            typedef int (WR_THISCALL *SetMusFn)(void *, void *, int);
            static uint8_t lvl[0x50], lvl2[0x50];
            strcpy((char *)lvl + 4, "level_soft.mp3");
            strcpy((char *)lvl2 + 4, "level_fight.mp3");
            ST(((SetMusFn)((void **)(uintptr_t)VT_SND_LOW)[VS_SND_SET_MUSIC])(fSnd, lvl, 1) == 1);
            ST(wrml_music_lock(1));
            ST(((SetMusFn)((void **)(uintptr_t)VT_SND_LOW)[VS_SND_SET_MUSIC])(fSnd, lvl2, 1) == 1);
            ST(wrml_music_lock(0) == 1);                            
            int sawSoft = 0, sawFight = 0;
            for (int i = 0; i < wrml_con_line_count(); ++i) {
                if (strstr(wrml_con_line(i), "the level switches to level_soft.mp3")) sawSoft = 1;
                if (strstr(wrml_con_line(i), "the level switches to level_fight.mp3")) sawFight = 1;
            }
            ST(sawSoft && !sawFight);                               
            GV(void *, G_SND_LOW) = savedSnd;
            {
                char dir[MAX_PATH], file[MAX_PATH];
                snprintf(dir, sizeof dir, "%s\\mods\\music", g_gameDir);
                CreateDirectoryA(dir, NULL);
                snprintf(file, sizeof file, "%s\\st_song.mp3", dir);
                FILE *f = fopen(file, "wb"); if (f) { fputs("x", f); fclose(f); }
                typedef char *(WR_FASTCALL *FindFn2)(char *, char *, char *);
                char *r = ((FindFn2)(uintptr_t)call_dest(CS_MUS_FIND_DISC))((char *)"nowhere", (char *)"st_song", NULL);
                ST(r && strstr(r, "mods\\music\\st_song.mp3"));
            }

             
            {
                extern void *wrml_st_music_rec(int);
                extern const char *wrml_st_music_pending(void);
                GV(void *, G_SND_LOW) = fSnd;
                ST(wrml_music_lock(1));
                ((SetMusFn)((void **)(uintptr_t)VT_SND_LOW)[VS_SND_SET_MUSIC])(fSnd, wrml_st_music_rec(0), 0);
                ((SetMusFn)((void **)(uintptr_t)VT_SND_LOW)[VS_SND_SET_MUSIC])(fSnd, wrml_st_music_rec(1), 0);
                ST(wrml_st_music_pending()[0] == 0);               
                ((SetMusFn)((void **)(uintptr_t)VT_SND_LOW)[VS_SND_SET_MUSIC])(fSnd, lvl, 1);
                ST(!strcmp(wrml_st_music_pending(), "level_soft.mp3"));    
                wrml_music_lock(0);
                 
                WR_U32(fSnd, 4) = 0;                                
                ST(wrml_music_volume(35.0f) && wrml_music_get_volume() == 0.0f);
                ST(wrml_music_volume(-250.0f) && wrml_music_get_volume() == -100.0f);
                ST(wrml_music_volume(-12.0f) && wrml_music_get_volume() == -12.0f);
                ST(wrml_music_rate(9.0f) && wrml_music_get_rate() == 4.0f);
                ST(wrml_music_rate(1.0f));
                 
                {
                    extern void wrml_async_set_rate(void *seek, double rate);
                    static void *seekVT[32];
                    static void *seek[1] = { seekVT };
                    seekVT[1] = (void *)st_seek_addref;
                    seekVT[2] = (void *)st_seek_release;
                    seekVT[0x44 / 4] = (void *)st_seek_setrate;
                    st_seekRefs = 1;
                    DWORD t0 = GetTickCount();
                    for (int i = 1; i <= 6; ++i) wrml_async_set_rate(seek, 0.25 * i);
                    ST(GetTickCount() - t0 < 60);                       
                    for (int i = 0; i < 100 && (st_seekRefs != 1 || st_seekRate != 1.5); ++i) Sleep(10);
                    wrml_log("selftest", "async SetRate: %ld call(s), last %.2f, refs %ld", st_seekCalls, st_seekRate, st_seekRefs);
                    ST(st_seekRate == 1.5 && st_seekRefs == 1 && st_seekCalls >= 1 && st_seekCalls < 6);
                }
                GV(void *, G_SND_LOW) = savedSnd;
            }
             
            {
                extern int wrml_st_pitch_ok(void);
                ST(wrml_st_pitch_ok());
                ST(*(uint32_t *)(uintptr_t)SITE_SND_BUF_CAPS == 0x000200B2u);
                ST(((uint32_t *)(uintptr_t)VT_SND_BUFFER)[VS_SBUF_PLAY] != 0x004A9FA0u &&
                   ((uint32_t *)(uintptr_t)VT_SND_STR_BUFFER)[VS_SSBUF_PLAY] != 0x004A9FA0u);
                ST(wrml_sound_pitch(0.5f) && wrml_sound_get_pitch() == 0.5f);
                ST(wrml_sound_pitch(1.0f));
                 
                {
                    extern void wrml_st_buf_played(void *);
                    static void *dsbVT[32];
                    static void *dsb[1] = { dsbVT };
                    static uint8_t buf[0x80];
                    dsbVT[0x44 / 4] = (void *)st_set_freq;
                    memset(buf, 0, sizeof buf);
                    WR_U32(buf, 0) = VT_SND_BUFFER;
                    WR_PTR(buf, 0x42) = dsb;
                    WR_U32(buf, 0x0C) = 22050;
                    st_freq = 12345;
                    wrml_st_buf_played(buf);                        
                    ST(st_freq == 0);
                    ST(wrml_sound_pitch(0.5f) && st_freq == 11025);   
                    wrml_st_buf_played(buf);
                    ST(st_freq == 11025);
                    ST(wrml_sound_pitch(1.0f) && st_freq == 0);       

                     
                    extern int wrml_chn_scale_ms(void *chn, int ms);
                    ST(((uint32_t *)(uintptr_t)VT_SND_CHN)[VS_CHN_ADVANCE] != 0x004A2800u &&
                       ((uint32_t *)(uintptr_t)VT_SND_CHN_SPH)[VS_CHN_ADVANCE] != 0x004A2800u &&
                       ((uint32_t *)(uintptr_t)VT_SND_CHN_3D)[VS_CHN_ADVANCE] != 0x004A2800u);
                    static uint8_t chn[0xBC];
                    memset(chn, 0, sizeof chn);
                    WR_PTR(chn, 0x68) = buf;
                    dsbVT[0x20 / 4] = (void *)st_get_freq;
                    ST(wrml_chn_scale_ms(chn, 16) == 16);              
                    ST(wrml_sound_pitch(0.5f) && st_freq == 11025);
                    int sum = 0;
                    for (int i = 0; i < 4; ++i) sum += wrml_chn_scale_ms(chn, 15);
                    ST(sum == 30);                                      
                    ST(wrml_sound_pitch(2.0f));
                    ST(wrml_chn_scale_ms(chn, 16) == 32);
                    WR_PTR(chn, 0x68) = NULL;                           
                    ST(wrml_chn_scale_ms(chn, 10) == 20);
                    ST(wrml_sound_pitch(1.0f) && st_freq == 0);
                }
            }

             
            {
                void *savedCam = GV(void *, G_CAMERA);
                GV(void *, G_CAMERA) = NULL;
                int sw = GV(int, G_SCREEN_DX), sh = GV(int, G_SCREEN_DX + 4);
                GV(int, G_SCREEN_DX) = 1920; GV(int, G_SCREEN_DX + 4) = 1080;
                ST(wrml_view_widescreen(0) && wrml_view_fov(75.0f));
                ST(ST_NEAR(wrml_view_map_fov(75.0f, 0), 75.0f));
                ST(wrml_view_widescreen(1));
                float f1 = wrml_view_map_fov(75.0f, 0);
                ST(f1 > 91.0f && f1 < 91.6f);                       
                ST(wrml_view_fov(90.0f));
                float f2 = wrml_view_map_fov(75.0f, 0), f3 = wrml_view_map_fov(75.0f, 1);
                wrml_log("selftest", "view: 16:9 fov %.2f, base 90 -> %.2f, cutscene %.2f", f1, f2, f3);
                ST(f2 > 106.0f && f2 < 106.5f);
                ST(ST_NEAR(f3, f1));                                 
                ST(wrml_view_map_fov(40.0f, 0) < f2);               
                ST(wrml_view_fov(75.0f));
                GV(int, G_SCREEN_DX) = sw; GV(int, G_SCREEN_DX + 4) = sh;
                GV(void *, G_CAMERA) = savedCam;

                 
                ST(wrml_phys_get(WRML_PHYS_PITCH_MAX) == 175.0f && wrml_phys_get(WRML_PHYS_PITCH_MIN) == 5.0f);
                ST(wrml_phys_set(WRML_PHYS_PITCH_MAX, 179.0f) && wrml_phys_get(WRML_PHYS_PITCH_MAX) == 179.0f);
                ST(wrml_phys_set(WRML_PHYS_PITCH_MAX, 175.0f));

                 
                ST(*(uint32_t *)(uintptr_t)SITE_PAIN_NORMAL == 0xFFFF0000u && *(uint32_t *)(uintptr_t)SITE_PAIN_SHIELD == 0x800050C8u);
                ST(wrml_pain_colors(0xFFFFFFFFu, 0xFF2080FFu));
                ST(*(uint32_t *)(uintptr_t)SITE_PAIN_NORMAL == 0xFFFFFFFFu && *(uint32_t *)(uintptr_t)SITE_PAIN_SHIELD == 0xFF2080FFu);
                ST(wrml_damage_flash(0x40FFFFFFu, 0.5f));
                ST(*(float *)(uintptr_t)SITE_PAIN_FLASH_TIME == 0.5f);
                ST(wrml_pain_colors(0xFFFF0000u, 0x800050C8u) && wrml_damage_flash(0x28FF1414u, 0.2f));
                ST(*(uint32_t *)(uintptr_t)SITE_PAIN_FLASH_COLOR == 0x28FF1414u);

                 
                void *savedUi = GV(void *, G_UI_SYSTEM);
                GV(void *, G_UI_SYSTEM) = NULL;
                ST(!wrml_hud_set("blood_pic", 0, 0) && wrml_hud_visible("blood_pic") == -1 && !wrml_show_pain(0xFFFFFFFFu, 1.0f));
                GV(void *, G_UI_SYSTEM) = savedUi;

                 
                static uint8_t wInst[0x40], wInst2[0x40];
                void *savedWA = WR_PTR(fWpn[1], OFS_ENT_ANIM);
                void *savedWA2 = WR_PTR(fWpn[2], OFS_ENT_ANIM);
                fWpnArr[1] = fWpn[1]; fWpnArr[2] = fWpn[2];
                WR_PTR(fWpn[1], OFS_ENT_ANIM) = wInst;
                WR_PTR(fWpn[2], OFS_ENT_ANIM) = wInst2;
                WR_I32(fP, OFS_PLR_CUR_WPN) = 1;
                ST(wrml_weapon_hide(1) && wrml_weapon_hidden());
                wrml_view_frame();
                ST(wInst[4] & 1);
                WR_I32(fP, OFS_PLR_CUR_WPN) = 2;                    
                wrml_view_frame();
                ST(!(wInst[4] & 1) && (wInst2[4] & 1));
                wrml_weapon_hide(0);
                wrml_view_frame();
                ST(!(wInst2[4] & 1));
                WR_PTR(fWpn[1], OFS_ENT_ANIM) = savedWA; WR_PTR(fWpn[2], OFS_ENT_ANIM) = savedWA2;
                WR_I32(fP, OFS_PLR_CUR_WPN) = 1;
                {
                    uint32_t fl = WR_U32(fWpn[3], OFS_WPN_FLAGS); float am = WR_F32(fWpn[3], OFS_WPN_AMMO);
                    void *sv = fWpnArr[3];
                    fWpnArr[3] = fWpn[3];
                    WR_U32(fWpn[3], OFS_WPN_FLAGS) |= 1u; WR_F32(fWpn[3], OFS_WPN_AMMO) = 30.0f;
                    ST(wrml_weapon_take(3) && !(WR_U32(fWpn[3], OFS_WPN_FLAGS) & 1u) && WR_F32(fWpn[3], OFS_WPN_AMMO) == 0.0f);
                    ST(!wrml_weapon_take(11));
                    WR_U32(fWpn[3], OFS_WPN_FLAGS) = fl; WR_F32(fWpn[3], OFS_WPN_AMMO) = am; fWpnArr[3] = sv;
                }

                 
                WR_PTR(fP, OFS_PLR_CAMCTRL) = fCamCtrl;
                WR_U32(fP, OFS_PLR_MOVEFLAGS) = 0;
                ST(!wrml_player_revive(50.0f));
                WR_U32(fP, OFS_PLR_MOVEFLAGS) = 2u | 0x10000u;
                WR_F32(fCamCtrl, 0x3C) = 1.0f;
                WR_F32(fP, OFS_HEALTH) = 0.0f;
                ST(wrml_player_revive(50.0f));
                ST(WR_U32(fP, OFS_PLR_MOVEFLAGS) == 0 && WR_F32(fP, OFS_HEALTH) == 50.0f && WR_F32(fCamCtrl, 0x3C) == 0.0f);

                 
                WR_U32(fEnt[0], OFS_NPC_AIFLAGS) |= 0x200000u;
                ST(!wrml_npc_kill(fEnt[0], 0));
                WR_U32(fEnt[0], OFS_NPC_AIFLAGS) &= ~0x200000u;
                ST(!wrml_npc_kill(fP, 0) && !wrml_npc_kill(NULL, 0));

                 
                WR_PTR((void *)(uintptr_t)G_MSG_SYSTEM, 0x20) = NULL;   
                wrml_ent_invalidate();
                memset(fPlrAnim, 0, sizeof fPlrAnim);
                WR_PTR(fP, OFS_ENT_ANIM) = fPlrAnim;
                WR_F32(fPlrAnim, 0x60 + 0x28) = 1.0f;
                int cvp = wrml_cvar_find("rewind_player");
                ST(cvp != 0);
                wrml_cvar_set(cvp, "1");
                ST(wrml_time_record(2));
                ST(!wrml_time_rewind(1, 1.0f));                      
                for (int i = 0; i < 10; ++i) {
                    WRML_V3 v = { (float)i, 0.0f, 0.0f };
                    wrml_ent_set_pos(fP, &v);
                    wrml_time_frame(0.05f);
                }
                ST(wrml_time_recorded() > 0.45f && wrml_time_recorded() < 0.55f);
                ST(wrml_time_rewind(1, 1.0f) && wrml_time_rewinding());
                wrml_time_frame(0.2f);                               
                WRML_V3 pp = { -1, -1, -1 };
                wrml_ent_get_pos(fP, &pp);
                wrml_log("selftest", "rewind: player x %.2f after 0.2 s back", pp.x);
                ST(ST_NEAR(pp.x, 5.0f));
                ST(wrml_time_rewind(0, 0) && !wrml_time_rewinding());
                ST(wrml_time_recorded() > 0.25f && wrml_time_recorded() < 0.35f);   
                ST(wrml_time_rewind(1, 8.0f));
                wrml_time_frame(1.0f);                               
                ST(!wrml_time_rewinding());
                wrml_ent_get_pos(fP, &pp);
                ST(ST_NEAR(pp.x, 0.0f));
                wrml_cvar_set(cvp, "0");
                wrml_time_record(0);
                WR_PTR(fP, OFS_ENT_ANIM) = NULL;
                link_fake_ents();
            }

             
            {
                static uint8_t cam[0x220], uicam[0x220], ui[0x200], cc[0x20];
                void *savedCam = GV(void *, G_CAMERA), *savedUi = GV(void *, G_UI_SYSTEM);
                int sw = GV(int, G_SCREEN_DX), sh = GV(int, G_SCREEN_DX + 4);
                const uint32_t savedApp = GV(uint32_t, G_APPSTATE);
                memset(cam, 0, sizeof cam); memset(uicam, 0, sizeof uicam); memset(ui, 0, sizeof ui); memset(cc, 0, sizeof cc);
                GV(int, G_SCREEN_DX) = 1920; GV(int, G_SCREEN_DX + 4) = 1080;
                WR_F32(ui, 0xEC) = 1024.0f; WR_F32(ui, 0xF0) = 768.0f;
                WR_PTR(ui, OFS_UI_CAMERA) = uicam;
                GV(void *, G_UI_SYSTEM) = ui;
                GV(void *, G_CAMERA) = cam;
                ST(wrml_view_widescreen(1) && wrml_view_fov(75.0f));
                typedef void (WR_THISCALL *SetFovFn)(void *, float);
                SetFovFn winFov = (SetFovFn)(uintptr_t)call_dest(CS_FOV_WINDOW);
                SetFovFn unzoom = (SetFovFn)(uintptr_t)call_dest(CS_FOV_UNZOOM);
                typedef void (WR_THISCALL *ZNFn)(void *, int);
                ZNFn notify = (ZNFn)(uintptr_t)call_dest(CS_ZOOM_NOTIFY_1);
                winFov(cam, 75.0f);
                const float wide = WR_F32(cam, OFS_CAM_FOV);
                for (int i = 0; i < 3; ++i) {                  
                    notify(cc, 1);
                    ST(WR_I32(cc, 0) == 1 && WR_F32(cc, 8) == 75.0f && WR_F32(cc, 4) == 20.0f);
                    unzoom(cam, WR_F32(cc, 8));
                    WR_I32(cc, 0) = 0;
                }
                wrml_log("selftest", "zoom: fov %.3f before, %.3f after three zooms", wide, WR_F32(cam, OFS_CAM_FOV));
                ST(ST_NEAR(WR_F32(cam, OFS_CAM_FOV), wide) && wide > 91.0f);
                winFov(uicam, 75.0f);                            
                ST(WR_F32(uicam, OFS_CAM_FOV) == 75.0f);
                GV(void *, G_CAMERA) = uicam;                    
                WR_PTR(ui, OFS_UI_CAMERA + 4) = cam;
                ST(wrml_view_fov(90.0f));                        
                ST(WR_F32(uicam, OFS_CAM_FOV) == 75.0f && WR_F32(cam, OFS_CAM_FOV) > 106.0f);
                ST(wrml_view_fov(75.0f));
                ST(wrml_ui_widescreen(2));                       
                 
                float k = 0, off = 0;
                ST(wrml_ui_squeeze(&k, &off) && ST_NEAR(k, 0.75f) && ST_NEAR(off, 240.0f));
                typedef void (WR_FASTCALL *UcFn)(const float *, float *);
                UcFn uc = (UcFn)(uintptr_t)call_dest(CS_UI_UCOORD);
                float in[2] = { 0.5f, 0.5f }, out[2];
                GV(uint32_t, G_APPSTATE) = savedApp | 0x1000u;
                uc(in, out); ST(ST_NEAR(out[0], 512.0f) && ST_NEAR(out[1], 384.0f));
                in[0] = 240.0f / 1920.0f; uc(in, out); ST(ST_NEAR(out[0], 0.0f));
                in[0] = 0.0f; uc(in, out); ST(out[0] == 0.0f);
                in[0] = 1680.0f / 1920.0f; uc(in, out); ST(ST_NEAR(out[0], 1024.0f));
                GV(uint32_t, G_APPSTATE) = savedApp & ~0x1000u;
                in[0] = 0.25f; uc(in, out); ST(ST_NEAR(out[0], 256.0f));    
                 
                {
                    static uint8_t elR[0x140], elA[0x140], elB[0x140];
                    memset(elR, 0, sizeof elR); memset(elA, 0, sizeof elA); memset(elB, 0, sizeof elB);
                    static uint8_t elTop[0x140];
                    memset(elTop, 0, sizeof elTop);
                    strcpy((char *)elTop + 0x18, "frm_grp");
                    WR_PTR(elTop, 0x14) = elR;
                    WR_U32(elR, 0) = VT_HUD_WINDOW; strcpy((char *)elR + 0x18, "hud_wnd");
                    WR_F32(elR, 0x60) = 1024.0f; WR_F32(elR, 0x64) = 768.0f;
                    WR_PTR(elR, 0x14) = elA;
                    strcpy((char *)elA + 0x18, "armor_bar");
                    WR_F32(elA, 0x58) = 20.0f; WR_F32(elA, 0x5C) = 700.0f; WR_F32(elA, 0x60) = 120.0f; WR_F32(elA, 0x64) = 740.0f;
                    WR_PTR(elA, 0x10) = elB;
                    strcpy((char *)elB + 0x18, "ammo_bar");
                    WR_F32(elB, 0x58) = 900.0f; WR_F32(elB, 0x5C) = 700.0f; WR_F32(elB, 0x60) = 1000.0f; WR_F32(elB, 0x64) = 740.0f;
                    WR_PTR(ui, 0x12C) = elTop;
                    WR_F32(ui, OFS_UI_SCALE) = 1920.0f / 1024.0f; WR_F32(ui, OFS_UI_SCALE + 4) = 1080.0f / 768.0f;
                    ST(wrml_ui_refresh() == 4);
                    const char *nm = NULL, *ty = NULL; float bx[4]; uint32_t fl; int par = 9, dep = 9;
                    ST(wrml_ui_info(1, &nm, &ty, bx, &fl, &par, &dep) && !strcmp(nm, "hud_wnd") && par == 0 && dep == 1);
                    wrml_log("selftest", "ui tree: %s is a %s", nm, ty);
                    ST(!strcmp(ty, "wrUIHUD_WINDOW"));
                    ST(wrml_ui_info(3, &nm, &ty, bx, &fl, &par, &dep) && !strcmp(nm, "ammo_bar") && par == 1 && dep == 2);
                    ST(!strcmp(wrml_rtti_name(fP), "plrPLAYER") || !strcmp(wrml_rtti_name(fP), ""));
                    float sb[4];
                    GV(uint32_t, G_APPSTATE) = savedApp & ~0x1000u;           
                    ST(wrml_hud_screen_box("armor_bar", sb) && ST_NEAR(sb[0], 28.125f));           
                    ST(wrml_hud_screen_box("ammo_bar", sb) && ST_NEAR(sb[0], 900.0f * 1.875f * 0.75f + 480.0f));
                    ST(wrml_hud_screen_box("hud_wnd", sb) && ST_NEAR(sb[0], 0.0f) && ST_NEAR(sb[2], 1920.0f));  
                    ST(wrml_hud_move("armor_bar", 10.0f, -5.0f, 2.0f));
                    ST(wrml_hud_screen_box("armor_bar", sb) && ST_NEAR(sb[0], -20.0f * 1.875f * 0.75f));
                    ST(ST_NEAR(sb[1], (700.0f - 20.0f - 5.0f) * 1080.0f / 768.0f));
                    ST(wrml_hud_move("armor_bar", 0.0f, 0.0f, 1.0f));         
                    ST(wrml_hud_screen_box("armor_bar", sb) && ST_NEAR(sb[0], 28.125f));
                    GV(uint32_t, G_APPSTATE) = savedApp | 0x1000u;            
                    ST(wrml_hud_screen_box("armor_bar", sb) && ST_NEAR(sb[0], 28.125f + 240.0f));
                    GV(uint32_t, G_APPSTATE) = savedApp;
                    wrml_exec("ui_tree");
                    WR_PTR(ui, 0x12C) = NULL;
                    wrml_ui_refresh();
                }
                ST(wrml_ui_widescreen(0) && !wrml_ui_squeeze(NULL, NULL));
                ST(wrml_ui_widescreen(0));                       
                GV(uint32_t, G_APPSTATE) = savedApp;
                GV(void *, G_CAMERA) = savedCam; GV(void *, G_UI_SYSTEM) = savedUi;
                GV(int, G_SCREEN_DX) = sw; GV(int, G_SCREEN_DX + 4) = sh;
                 
                ST(*(uint8_t *)(uintptr_t)SITE_CLEAR_FLAGS == 3);
                ST(wrml_clear_void(0) && *(uint8_t *)(uintptr_t)SITE_CLEAR_FLAGS == 2);
                ST(wrml_clear_void(1) && *(uint8_t *)(uintptr_t)SITE_CLEAR_FLAGS == 3);
                ST(*(uint32_t *)(uintptr_t)(VT_D3D_REND + VS_REND_DRAWPOLY * 4) != 0x004AC730u);
                ST(*(uint8_t *)(uintptr_t)DT_UI_ACTION == 0xE9);
            }

             
            {
                void *savedSnd2 = GV(void *, G_SND_LOW);
                GV(void *, G_SND_LOW) = NULL;
                ST(!wrml_layer_play(0, "no_such_track_st.mp3", 0.0f, 1));
                ST(!wrml_layer_volume(1, -10.0f, 1.0f) && !wrml_layer_playing(2) && wrml_layer_get_volume(3) == -100.0f);
                ST(!wrml_layer_play(9, "x.mp3", 0.0f, 1));
                wrml_layers_frame(0.016f);
                GV(void *, G_SND_LOW) = savedSnd2;
            }

             
            {
                WR_I32(fEnt[1], OFS_ENT_ID) = 0x777;
                WR_I32(fDmg, OFS_DMG_SRC) = 0x777;
                WR_F32(fDmg, OFS_DMG_AMOUNT) = 1.0f;
                WR_I32(fDmg, OFS_DMG_TYPE) = 0;
                WR_F32(fP, OFS_HEALTH) = 100.0f;
                WR_U32(fP, OFS_PLR_MOVEFLAGS) = 0;
                float amt = 1.0f;
                WRML_DamageArgs da = { fP, fDmg, 0, &amt, 0 };
                fire(WRML_EV_PLAYER_DAMAGE, &da);                
                ST(wx("selftest.wrx", "t_dmgsrc", 0) == (int)(intptr_t)fEnt[1]);
                WR_I32(fDmg, OFS_DMG_SRC) = 0x12345;                     
                fire(WRML_EV_PLAYER_DAMAGE, &da);
                ST(wx("selftest.wrx", "t_dmgsrc", 0) == 0);
                WR_F32(fP, OFS_HEALTH) = 100.0f;
            }

             
            {
                WRML_V3 a = { 0, 0, 0 }, b = { 0, 0, 10 }, h = { 9, 9, 9 };
                void *he = (void *)1;
                void *savedScene = GV(void *, G_SCENE);
                GV(void *, G_SCENE) = NULL;
                ST(!wrml_trace(&a, &b, NULL, &h, &he) && he == NULL && h.z == 10.0f);
                GV(void *, G_SCENE) = savedScene;
                void *savedAim = GV(void *, G_AIM_ENT);
                GV(void *, G_AIM_ENT) = NULL;
                ST(wrml_aim_ent(NULL) == NULL);
                GV(void *, G_AIM_ENT) = fEnt[1];
                ST(wrml_aim_ent(NULL) == fEnt[1]);
                GV(void *, G_AIM_ENT) = savedAim;
                ST(!wrml_hud_text("armor_bar", L"1") || GV(void *, G_UI_SYSTEM) != NULL);
            }

             
            {
                WR_U32(fP, OFS_PLR_MOVEFLAGS) = 0;
                GV(float, G_TIME_SCALE) = 1.0f;
                ST(wrml_exec("ts_fast"));
                frame(0.016f); frame(0.016f);
                wrml_log("selftest", "timeshift fast: scale %.4f, pitch %.3f", GV(float, G_TIME_SCALE), wrml_sound_get_pitch());
                ST(GV(float, G_TIME_SCALE) == 2.0f);
                for (int i = 0; i < 4; ++i) frame(0.016f);
                ST(wrml_sound_get_pitch() > 1.3f);                   
                ST(wrml_exec("ts_stop"));
                frame(0.016f); frame(0.016f);
                wrml_log("selftest", "timeshift stop: scale %.5f", GV(float, G_TIME_SCALE));
                ST(GV(float, G_TIME_SCALE) < 0.001f);
                 
                {
                    typedef void (WR_THISCALL *PhysFn)(void *);
                    PhysFn pm = (PhysFn)((void **)(uintptr_t)VT_PHYS_MATH)[VS_PHYS_PROCESS];
                    PhysFn pd = (PhysFn)((void **)(uintptr_t)VT_PHYS_DRIFT_MATH)[VS_PHYS_PROCESS];
                    ST((uintptr_t)pm != 0x004F6F20u && (uintptr_t)pd != 0x004F6F20u);
                    ST((g_api.FreezeProjectiles(-1) & 2) != 0);
                    static uint8_t phys[0x80];
                    WR_U32(phys, 4) = 1;
                    pm(phys); pd(phys);
                    ST(WR_U32(phys, 4) == 1);                        
                    ST(((uint32_t *)(uintptr_t)VT_PLAYER_MP)[VS_PLRMP_FRAME] != 0x004268F0u);    
                }
                ST(wrml_exec("ts_normal"));
                for (int i = 0; i < 40; ++i) frame(0.016f);
                ST(GV(float, G_TIME_SCALE) == 1.0f && wrml_sound_get_pitch() == 1.0f);
                {
                    typedef void (WR_THISCALL *PhysFn)(void *);
                    PhysFn pm = (PhysFn)((void **)(uintptr_t)VT_PHYS_MATH)[VS_PHYS_PROCESS];
                    static uint8_t phys2[0x80];
                    WR_U32(phys2, 4) = 1;
                    ST(g_api.FreezeProjectiles(-1) == 0);
                    pm(phys2);
                    ST(WR_U32(phys2, 4) == 0);                       
                    ST(g_api.FreezeProjectiles(1) == 1);             
                    WR_U32(phys2, 4) = 1;
                    pm(phys2);
                    ST(WR_U32(phys2, 4) == 1);
                    ST(g_api.FreezeProjectiles(0) == 0);
                }
            }

             
            {
                ST(wx("gamemodes.wrx", "n_count", 0) == 2);            
                ST(wx("shop.wrx", "native_filter", 0) != -999 && wx("spells.wrx", "n_clear", 0) == 1);
                ST(wrml_exec("gm_start collector"));
                frame(0.016f);
                ST(wx("gamemodes.wrx", "n_current", 0) == 0 && wx("gamemodes.wrx", "n_state", 0) == 1);    
                for (int i = 0; i < 360; ++i) frame(0.016f);
                int st = wx("gamemodes.wrx", "n_state", 0), rd = wx("gamemodes.wrx", "n_round", 0);
                wrml_log("selftest", "game mode: state %d round %d", st, rd);
                ST(st == 2 && rd == 1);                                  
                ST(wrml_exec("gm_start lava"));                          
                for (int i = 0; i < 360; ++i) frame(0.016f);
                ST(wx("gamemodes.wrx", "n_current", 0) == 1 && wx("gamemodes.wrx", "n_state", 0) == 2);
                ST(wrml_exec("gm_stop"));
                frame(0.016f);
                ST(wx("gamemodes.wrx", "n_current", 0) == -1);
                ST(wrml_exec("fx haste 0.1") && wrml_exec("panic"));
                for (int i = 0; i < 20; ++i) frame(0.016f);
                ST(wrml_exec("fx_clear"));
            }

             
            {
                ST(wrml_exec("wp_key_bt K") && wrml_exec("wp_reload") && wrml_exec("wp_enabled 1"));
                frame(0.016f);
                set_key(0x25  , 1); frame(0.016f); set_key(0x25, 0); frame(0.016f);
                wrml_log("selftest", "willpayne.sma bullet time: scale %.3f pitch %.3f", GV(float, G_TIME_SCALE), wrml_sound_get_pitch());
                 
                ST(GV(float, G_TIME_SCALE) < 1.0f && GV(float, G_TIME_SCALE) > 0.2f);
                for (int i = 0; i < 20; ++i) frame(0.016f);
                wrml_log("selftest", "willpayne.sma bullet time: scale %.3f pitch %.3f", GV(float, G_TIME_SCALE), wrml_sound_get_pitch());
                ST(ST_NEAR(GV(float, G_TIME_SCALE), 0.2f));
                ST(ST_NEAR(wrml_sound_get_pitch(), 0.65f));
                set_key(0x25, 1); frame(0.016f); set_key(0x25, 0); frame(0.016f); frame(0.016f);
                ST(GV(float, G_TIME_SCALE) > 0.2f && GV(float, G_TIME_SCALE) < 1.0f);      
                for (int i = 0; i < 60; ++i) frame(0.016f);
                ST(GV(float, G_TIME_SCALE) == 1.0f && wrml_sound_get_pitch() == 1.0f);
                 
                ST(g_api.ForceAction(15, 1) == 1 && g_api.ForceAction(15, -1) == 1);
                ST(g_api.ForceAction(15, 0) == 0);
                ST(g_api.SoundUnpitched("Slow_Motion_Start", -1) == 1);
                ST(wrml_exec("wp_enabled 0") && wrml_exec("wp_key_bt Q") && wrml_exec("wp_reload"));
            }

             
            {
                ST(wrml_exec("pt_look_down 89") && wrml_exec("pt_pain_color 0xFF00FF00"));
                wx("player_tweaks.wrx", "task_apply", 0);
                ST(wrml_phys_get(WRML_PHYS_PITCH_MAX) == 179.0f);
                ST(*(uint32_t *)(uintptr_t)SITE_PAIN_NORMAL == 0xFF00FF00u);
                ST(wrml_exec("pt_look_down 85") && wrml_exec("pt_pain_color 0xFFFF0000"));
                wx("player_tweaks.wrx", "task_apply", 0);
                ST(wrml_phys_get(WRML_PHYS_PITCH_MAX) == 175.0f && *(uint32_t *)(uintptr_t)SITE_PAIN_NORMAL == 0xFFFF0000u);
            }

             
            t_get_input = stub_get_input;
            ST(wrml_exec("gs_movement 1"));
            WR_U32(fP, OFS_PLR_MOVEFLAGS) = 0;
            WR_F32(fP, OFS_PLR_FLOOR_HEIGHT) = 0.0f;
            memset(&WR_F32(fP, OFS_PLR_VEL), 0, 12);
            frame(0.016f);
            ST(wx("goldsrc_movement.wrx", "gs_t_active", 0) == 1);
            ST(*(uint32_t *)(uintptr_t)0x0041C977u == 0 && *(uint32_t *)(uintptr_t)0x0041CA1Du == 0);   
            ST(*(uint32_t *)(uintptr_t)0x0041E78Eu != 0x005D0908u);                                  
            set_action(1, 1);                                       
            for (int i = 0; i < 20; ++i) frame(0.016f);
            int sp = wx("goldsrc_movement.wrx", "gs_t_speed", 0);
            wrml_log("selftest", "goldsrc: ground speed after 20 frames %d (x1000), vel.z %.3f", sp, WR_F32(fP, OFS_PLR_VEL + 8));
            ST(sp > 9990 && sp < 10010);                            
            set_action(1, 0);
            for (int i = 0; i < 80; ++i) frame(0.016f);
            ST(wx("goldsrc_movement.wrx", "gs_t_speed", 0) == 0);   
            WR_F32(fP, OFS_PLR_FLOOR_HEIGHT) = 3.0f;                
            WR_F32(fP, OFS_PLR_VEL + 8) = 10.0f;
            set_action(10, 1);                                      
            for (int i = 0; i < 10; ++i) frame(0.016f);
            sp = wx("goldsrc_movement.wrx", "gs_t_speed", 0);
            wrml_log("selftest", "goldsrc: strafe without turning %d", sp);
            ST(sp >= 10042 && sp <= 10046);                         
             
            WR_PTR(fP, OFS_ENT_ANIM) = fPlrAnim;
            memset(fPlrAnim, 0, sizeof fPlrAnim);
            memset(&WR_F32(fP, OFS_PLR_VEL), 0, 12);
            WR_F32(fP, OFS_PLR_VEL + 8) = 10.0f;
            for (int i = 1; i <= 30; ++i) {
                float a = -i * 4.0f * 3.14159265f / 180.0f;      
                WR_F32(fPlrAnim, 0x60 + 0x20) = sinf(a);            
                WR_F32(fPlrAnim, 0x60 + 0x24) = 0.0f;
                WR_F32(fPlrAnim, 0x60 + 0x28) = cosf(a);
                frame(0.016f);
            }
            sp = wx("goldsrc_movement.wrx", "gs_t_speed", 0);
            wrml_log("selftest", "goldsrc: air strafe while turning 120 deg: %d", sp);
            ST(sp > 11000);                                         
            memset(&WR_F32(fP, OFS_PLR_VEL), 0, 12);                
            WR_F32(fP, OFS_PLR_VEL + 8) = 10.0f;                    
            for (int i = 1; i <= 30; ++i) {
                float a = i * 4.0f * 3.14159265f / 180.0f;
                WR_F32(fPlrAnim, 0x60 + 0x20) = sinf(a);
                WR_F32(fPlrAnim, 0x60 + 0x28) = cosf(a);
                frame(0.016f);
            }
            sp = wx("goldsrc_movement.wrx", "gs_t_speed", 0);
            wrml_log("selftest", "goldsrc: strafing right while turning left: %d", sp);
            ST(sp < 10500);
            WR_PTR(fP, OFS_ENT_ANIM) = NULL;
            set_action(10, 0);
            WR_F32(fP, OFS_PLR_FLOOR_HEIGHT) = 0.0f;                
            memset(&WR_F32(fP, OFS_PLR_VEL), 0, 12);
            WR_F32(fP, OFS_PLR_VEL + 8) = 12.0f;
            WR_U32(fP, OFS_PLR_MOVEFLAGS) = 0;
            set_action(14, 1);
            frame(0.016f);
            sp = wx("goldsrc_movement.wrx", "gs_t_speed", 0);
            wrml_log("selftest", "goldsrc: bhop speed %d, vel.y %.2f", sp, WR_F32(fP, OFS_PLR_VEL + 4));
            ST(sp == 12000 && WR_F32(fP, OFS_PLR_VEL + 4) == 10.0f);   
            set_action(14, 0);
            WR_U32(fP, OFS_PLR_MOVEFLAGS) = 0;
             
            {
                WR_PTR(fP, OFS_ENT_ANIM) = fPlrAnim;
                memset(fPlrAnim, 0, sizeof fPlrAnim);
                WR_F32(fPlrAnim, 0x60 + 0x28) = 1.0f;               
                memset(&WR_F32(fP, OFS_PLR_VEL), 0, 12);
                WR_U32(fP, OFS_PLR_MOVEFLAGS) = 0x800u;             
                WR_F32(fP, OFS_PLR_FLOOR_HEIGHT) = 3.0f;
                set_action(1, 1);
                for (int i = 0; i < 120; ++i) frame(0.016f);
                set_action(1, 0);
                int ws = wx("goldsrc_movement.wrx", "gs_t_speed", 0);
                wrml_log("selftest", "goldsrc: swimming speed %d (x1000), max 8000", ws);
                ST(ws > 7000 && ws <= 8010);
                WR_U32(fP, OFS_PLR_MOVEFLAGS) = 0;
                 
                memset(&WR_F32(fP, OFS_PLR_VEL), 0, 12);
                WR_F32(fP, OFS_PLR_FLOOR_HEIGHT) = 0.0f;
                frame(0.016f);
                set_action(15, 1);
                frame(0.016f);
                wrml_log("selftest", "goldsrc: ducktap vel.y %.3f", WR_F32(fP, OFS_PLR_VEL + 4));
                ST(WR_F32(fP, OFS_PLR_VEL + 4) > 5.7f && WR_F32(fP, OFS_PLR_VEL + 4) < 5.9f);
                set_action(15, 0);
                memset(&WR_F32(fP, OFS_PLR_VEL), 0, 12);
                frame(0.016f);
                WR_PTR(fP, OFS_ENT_ANIM) = NULL;
            }
            ST(wrml_exec("gs_movement 0"));
            frame(0.016f);
            ST(*(uint32_t *)(uintptr_t)0x0041C977u == 0x40A00000u && *(uint32_t *)(uintptr_t)0x0041CA1Du == 0x41200000u);
            memset(&WR_F32(fP, OFS_PLR_VEL), 0, 12);
            t_get_input = realGI3;
        }

         
        ST(wrml_exec("wr_plugins"));
        ST(!wrml_con_is_open());
        wrml_con_key(WM_KEYDOWN, VK_OEM_3);
        ST(wrml_con_is_open());
        wrml_con_key(WM_CHAR, 'e'); wrml_con_key(WM_CHAR, 'c'); wrml_con_key(WM_CHAR, 'h');
        wrml_con_key(WM_CHAR, 'o'); wrml_con_key(WM_CHAR, ' '); wrml_con_key(WM_CHAR, 'h'); wrml_con_key(WM_CHAR, 'i');
        wrml_con_key(WM_KEYDOWN, VK_RETURN);
        ST(!strcmp(wrml_con_line(wrml_con_line_count() - 1), "hi"));
         
        {
            extern void wrml_con_scroll_by(int);
            extern int wrml_con_scroll(void);
            for (int i = 0; i < 30; ++i) wrml_con_print("scroll test %d", i);
            int base = wrml_con_scroll();
            wrml_con_key(WM_KEYDOWN, VK_PRIOR);
            ST(wrml_con_scroll() == base + 8);
            wrml_con_key(WM_KEYDOWN, VK_NEXT);
            ST(wrml_con_scroll() == base);
            GetInputFn realGI2 = t_get_input;
            t_get_input = stub_get_input;
            float *k = (float *)(fInp + OFS_INP_KEYS);
            memset(k, 0, 0x154 * sizeof(float));
            k[0x130] = 120.0f;                                
            hk_get_input(fInp);
            ST(wrml_con_scroll() == base + 3);
            ST(k[0x130] == 0.0f);                             
            k[0x131] = 120.0f;                                
            hk_get_input(fInp);
            ST(wrml_con_scroll() == base);
            t_get_input = realGI2;
        }
        ST(block_level() == WRML_BLOCK_ALL);
        wrml_con_key(WM_KEYDOWN, VK_OEM_3);
        ST(!wrml_con_is_open() && block_level() == WRML_BLOCK_NONE);
    }

done:
    wrml_log("selftest", "%d/%d checks passed", st_checks - st_fail, st_checks);
    ExitProcess((UINT)st_fail);
    return 0;
}

 
static void selftest_arm(void)
{
    if (wrml_redirect_call(CS_WINMAIN, CS_WINMAIN_TARGET, (void *)selftest_main))
        wrml_log("selftest", "armed: WinMain redirected");
}
