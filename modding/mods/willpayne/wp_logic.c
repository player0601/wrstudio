#include "wp_logic.h"
#include <math.h>

void wp_default_config(wpConfig *c)
{
    c->btWorldScale    = 0.30f;
    c->btPlayerScale   = 0.85f;
    c->meterMax        = 100.0f;
    c->meterStart      = 50.0f;
    c->drainPerSec     = 10.0f;
    c->minToActivate   = 10.0f;
    c->passiveRegen    = 0.0f;
    c->passiveRegenCap = 0.0f;
    c->killGain        = 12.0f;
    c->comboWindow     = 3.0f;
    c->comboBonus      = 0.5f;
    c->comboMaxMult    = 3.0f;
    c->armorToMeter    = 1.0f;

    c->sdSpeed         = 11.0f;
    c->sdHop           = 5.0f;
    c->sdMinTime       = 0.35f;
    c->sdMaxTime       = 1.25f;
    c->sdRecovery      = 0.40f;
    c->sdCooldown      = 0.50f;
    c->sdWorldScale    = 0.30f;
    c->sdDamageMult    = 0.40f;
    c->sdEvadeChance   = 0.35f;
    c->sdReload        = 1;

    c->dodgeSpeed      = 10.0f;
    c->dodgeHop        = 3.0f;
    c->dodgeTime       = 0.25f;
    c->dodgeCooldown   = 0.45f;
    c->dodgeDamageMult = 0.70f;
    c->dodgeAllowForward = 1;

    c->rollSpeed       = 8.0f;
    c->rollTime        = 0.55f;
    c->rollCooldown    = 0.60f;
    c->rollDamageMult  = 0.50f;

    c->pkEnabled       = 1;
    c->pkMax           = 8;
    c->pkStart         = 0;
    c->pkHeal          = 35.0f;
    c->pkHealTime      = 1.0f;
    c->pkCooldown      = 0.5f;
    c->healthCap       = 100.0f;
    c->pkSmallPasses   = 1;
    c->pkMegaPasses    = 1;
}

void wp_reset(wpState *s, const wpConfig *c)
{
    s->meter = c->meterStart > c->meterMax ? c->meterMax : c->meterStart;
    s->btOn = 0;
    s->combo = 0;
    s->comboTimer = 0.0f;
    s->move = WP_MV_NONE;
    s->moveT = 0.0f;
    s->dirX = 0.0f; s->dirZ = 1.0f;
    s->cooldown = 0.0f;
    s->hopPending = 0;
    s->reloadPending = 0;
    s->painkillers = c->pkStart;
    s->healLeft = 0.0f;
    s->pkCooldown = 0.0f;
    s->meterGained = 0;
}

int wp_toggle_bt(wpState *s, const wpConfig *c)
{
    if (s->btOn) s->btOn = 0;
    else if (s->meter >= c->minToActivate) s->btOn = 1;
    return s->btOn;
}

float wp_on_kill(wpState *s, const wpConfig *c)
{
    s->combo = s->comboTimer > 0.0f ? s->combo + 1 : 1;
    s->comboTimer = c->comboWindow;
    float mult = 1.0f + c->comboBonus * (float)(s->combo - 1);
    if (mult > c->comboMaxMult) mult = c->comboMaxMult;
    float gain = c->killGain * mult;
    const float room = c->meterMax - s->meter;
    if (gain > room) gain = room;
    if (gain < 0.0f) gain = 0.0f;
    s->meter += gain;
    if (gain > 0.0f) s->meterGained = 1;
    return gain;
}

static void norm2(float *x, float *z)
{
    const float l = sqrtf(*x * *x + *z * *z);
    if (l > 1e-6f) { *x /= l; *z /= l; }
}

int wp_start_move(wpState *s, const wpConfig *c, wpMove m,
                  float fwd, float side, float fx, float fz, float rx, float rz)
{
    if (s->move != WP_MV_NONE || s->cooldown > 0.0f) return 0;
    if (m != WP_MV_DODGE && m != WP_MV_ROLL && m != WP_MV_SHOOTDODGE) return 0;

    norm2(&fx, &fz);
    norm2(&rx, &rz);

    if (m == WP_MV_DODGE) {
        if (fwd > 0.0f && side == 0.0f && !c->dodgeAllowForward) fwd = 0.0f;
        if (fwd == 0.0f && side == 0.0f) fwd = -1.0f;
    } else if (fwd == 0.0f && side == 0.0f) {
        fwd = 1.0f;
    }

    float dx = fx * fwd + rx * side;
    float dz = fz * fwd + rz * side;
    norm2(&dx, &dz);
    if (dx == 0.0f && dz == 0.0f) return 0;

    s->move = m;
    s->moveT = 0.0f;
    s->dirX = dx;
    s->dirZ = dz;
    s->hopPending = (m != WP_MV_ROLL);
    s->reloadPending = (m == WP_MV_SHOOTDODGE && c->sdReload);
    return 1;
}

float wp_tick(wpState *s, const wpConfig *c, float dt, int onGround, float health)
{
    if (dt < 0.0f) dt = 0.0f;
    s->meterGained = 0;

    if (s->comboTimer > 0.0f) {
        s->comboTimer -= dt;
        if (s->comboTimer <= 0.0f) { s->comboTimer = 0.0f; s->combo = 0; }
    }

    if (s->btOn) {
        s->meter -= c->drainPerSec * dt;
        if (s->meter <= 0.0f) { s->meter = 0.0f; s->btOn = 0; }
    } else if (c->passiveRegen > 0.0f && s->meter < c->passiveRegenCap) {
        s->meter += c->passiveRegen * dt;
        if (s->meter > c->passiveRegenCap) s->meter = c->passiveRegenCap;
    }

    if (s->cooldown > 0.0f) s->cooldown -= dt;
    if (s->pkCooldown > 0.0f) s->pkCooldown -= dt;

    if (s->move != WP_MV_NONE) {
        s->moveT += dt;
        switch (s->move) {
        case WP_MV_DODGE:
            if (s->moveT >= c->dodgeTime) { s->move = WP_MV_NONE; s->cooldown = c->dodgeCooldown; }
            break;
        case WP_MV_ROLL:
            if (s->moveT >= c->rollTime) { s->move = WP_MV_NONE; s->cooldown = c->rollCooldown; }
            break;
        case WP_MV_SHOOTDODGE:
            if ((s->moveT >= c->sdMinTime && onGround) || s->moveT >= c->sdMaxTime) {
                s->move = WP_MV_RECOVER;
                s->moveT = 0.0f;
            }
            break;
        case WP_MV_RECOVER:
            if (s->moveT >= c->sdRecovery) { s->move = WP_MV_NONE; s->cooldown = c->sdCooldown; }
            break;
        default: break;
        }
    }

    float heal = 0.0f;
    if (s->healLeft > 0.0f) {
        heal = c->pkHealTime > 0.0f ? c->pkHeal / c->pkHealTime * dt : s->healLeft;
        if (heal > s->healLeft) heal = s->healLeft;
        s->healLeft -= heal;
        if (health + heal > c->healthCap) {
            heal = c->healthCap - health;
            if (heal < 0.0f) heal = 0.0f;
            s->healLeft = 0.0f;
        }
    }
    return heal;
}

int wp_move_velocity(const wpState *s, const wpConfig *c, float *vx, float *vz)
{
    float sp;
    switch (s->move) {
    case WP_MV_DODGE:      sp = c->dodgeSpeed; break;
    case WP_MV_ROLL: {
        float k = 1.0f - 0.5f * (s->moveT / (c->rollTime > 0.0f ? c->rollTime : 1.0f));
        sp = c->rollSpeed * (k < 0.5f ? 0.5f : k);
        break;
    }
    case WP_MV_SHOOTDODGE: sp = c->sdSpeed; break;
    default: return 0;
    }
    *vx = s->dirX * sp;
    *vz = s->dirZ * sp;
    return 1;
}

float wp_hop_velocity(const wpConfig *c, wpMove m)
{
    return m == WP_MV_SHOOTDODGE ? c->sdHop : m == WP_MV_DODGE ? c->dodgeHop : 0.0f;
}

float wp_world_scale(const wpState *s, const wpConfig *c)
{
    float w = 1.0f;
    if (s->btOn && c->btWorldScale < w) w = c->btWorldScale;
    if ((s->move == WP_MV_SHOOTDODGE || s->move == WP_MV_RECOVER) && c->sdWorldScale < w)
        w = c->sdWorldScale;
    return w;
}

float wp_player_scale(const wpState *s, const wpConfig *c)
{
    return wp_world_scale(s, c) < 1.0f ? c->btPlayerScale : 0.0f;
}

float wp_damage_mult(const wpState *s, const wpConfig *c)
{
    switch (s->move) {
    case WP_MV_DODGE:      return c->dodgeDamageMult;
    case WP_MV_ROLL:       return c->rollDamageMult;
    case WP_MV_SHOOTDODGE: return c->sdDamageMult;
    default:               return 1.0f;
    }
}

int wp_evades(const wpState *s, const wpConfig *c, float r)
{
    return s->move == WP_MV_SHOOTDODGE && r < c->sdEvadeChance;
}

int wp_pick_health(wpState *s, const wpConfig *c, float amount)
{
    if (!c->pkEnabled) return WP_PICK_VANILLA;
    if (amount < 11.0f && c->pkSmallPasses)  return WP_PICK_VANILLA;
    if (amount >= 150.0f && c->pkMegaPasses) return WP_PICK_VANILLA;
    if (s->painkillers >= c->pkMax) return WP_PICK_REFUSE;
    s->painkillers++;
    return WP_PICK_CONSUME;
}

int wp_pick_armor(wpState *s, const wpConfig *c, float amount)
{
    if (c->armorToMeter <= 0.0f) return WP_PICK_VANILLA;
    if (s->meter >= c->meterMax) return WP_PICK_REFUSE;
    s->meter += amount * c->armorToMeter;
    if (s->meter > c->meterMax) s->meter = c->meterMax;
    s->meterGained = 1;
    return WP_PICK_CONSUME;
}

int wp_use_painkiller(wpState *s, const wpConfig *c, float health)
{
    if (!c->pkEnabled || s->painkillers <= 0 || s->pkCooldown > 0.0f) return 0;
    if (health + s->healLeft >= c->healthCap) return 0;
    s->painkillers--;
    s->healLeft += c->pkHeal;
    s->pkCooldown = c->pkCooldown;
    return 1;
}
