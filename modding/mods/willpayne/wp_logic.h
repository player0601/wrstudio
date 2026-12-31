#pragma once

typedef struct {
    float btWorldScale;
    float btPlayerScale;
    float meterMax;
    float meterStart;
    float drainPerSec;
    float minToActivate;
    float passiveRegen;
    float passiveRegenCap;
    float killGain;
    float comboWindow;
    float comboBonus;
    float comboMaxMult;
    float armorToMeter;

    float sdSpeed, sdHop;
    float sdMinTime;
    float sdMaxTime;
    float sdRecovery;
    float sdCooldown;
    float sdWorldScale;
    float sdDamageMult;
    float sdEvadeChance;
    int   sdReload;

    float dodgeSpeed, dodgeHop, dodgeTime, dodgeCooldown, dodgeDamageMult;
    int   dodgeAllowForward;

    float rollSpeed, rollTime, rollCooldown, rollDamageMult;

    int   pkEnabled;
    int   pkMax, pkStart;
    float pkHeal;
    float pkHealTime;
    float pkCooldown;
    float healthCap;
    int   pkSmallPasses;
    int   pkMegaPasses;
} wpConfig;

typedef enum { WP_MV_NONE, WP_MV_DODGE, WP_MV_ROLL, WP_MV_SHOOTDODGE, WP_MV_RECOVER } wpMove;

typedef struct {
    float  meter;
    int    btOn;
    int    combo;
    float  comboTimer;

    wpMove move;
    float  moveT;
    float  dirX, dirZ;
    float  cooldown;
    int    hopPending;
    int    reloadPending;

    int    painkillers;
    float  healLeft;
    float  pkCooldown;

    int    meterGained;
} wpState;

enum { WP_PICK_VANILLA = -1, WP_PICK_REFUSE = 0, WP_PICK_CONSUME = 1 };

#ifdef __cplusplus
extern "C" {
#endif

void  wp_default_config(wpConfig *c);
void  wp_reset(wpState *s, const wpConfig *c);

int   wp_toggle_bt(wpState *s, const wpConfig *c);
float wp_on_kill(wpState *s, const wpConfig *c);

int   wp_start_move(wpState *s, const wpConfig *c, wpMove m,
                    float fwd, float side, float fx, float fz, float rx, float rz);

float wp_tick(wpState *s, const wpConfig *c, float realDt, int onGround,
              float health);

int   wp_move_velocity(const wpState *s, const wpConfig *c, float *vx, float *vz);
float wp_hop_velocity(const wpConfig *c, wpMove m);

float wp_world_scale(const wpState *s, const wpConfig *c);
float wp_player_scale(const wpState *s, const wpConfig *c);
float wp_damage_mult(const wpState *s, const wpConfig *c);
int   wp_evades(const wpState *s, const wpConfig *c, float rand01);

int   wp_pick_health(wpState *s, const wpConfig *c, float amount);
int   wp_pick_armor(wpState *s, const wpConfig *c, float amount);
int   wp_use_painkiller(wpState *s, const wpConfig *c, float health);

#ifdef __cplusplus
}
#endif
