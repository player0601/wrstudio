#include "wrml.h"
#include "wr_addr.h"
#include <string.h>

static const WRML_API *api;
static int  tok;
static int  cfgToggle = 1, cfgKeepTime = 1, cfgRestore = 1;
static float cfgHourglassPlayer = 0.0f;

typedef struct { int state; float timer; } Powerup;

static Powerup *pwr(void *p, int i) { return (Powerup *)((uint8_t *)p + OFS_PLR_POWERUPS + i * 8); }

typedef void (WR_THISCALL *ActFn)(void *, int);
typedef void (WR_THISCALL *SendFn)(void *, void *, int, void *, int);

static void notify(void *player, int idx, int on)
{
    void *client = *(void **)(uintptr_t)G_SYS_CLIENT;
    if (!client) return;
    struct { uint8_t a, b; uint16_t c; uint32_t d; int32_t idx; int32_t on; } __attribute__((packed))
        m = { 0, 0x40, 0x10, 6, idx, on };
    SendFn fn = (SendFn)((void **)*(void **)client)[0x2C / 4];
    fn(client, player, C_MSG_PLR_NOTIFY, &m, 0x20000);
}

static int on_key(int ev, void *args, void *user)
{
    WRML_PowerupArgs *a = (WRML_PowerupArgs *)args;
    if (a->index < 0 || a->index > 2) return 0;
    Powerup *p = pwr(a->player, a->index);

    if (p->state == 2 && cfgToggle) {
        p->state = 1;
        if (!cfgKeepTime) p->timer = 0.0f;
        if (a->index == 2)
            *(float *)(uintptr_t)G_TIME_SCALE = 1.0f;
        notify(a->player, a->index, 0);
        a->handled = 1;
        api->Log("powerup_toggle", "powerup %d off, %.1fs left", a->index, p->timer);
        return 0;
    }
    if (p->state == 1 && p->timer > 0.0f && cfgKeepTime) {
        const float left = p->timer;
        ((ActFn)(uintptr_t)F_PLR_ACTIVATE_PWR)(a->player, a->index);
        if (p->state == 2) p->timer = left;
        a->handled = 1;
        api->Log("powerup_toggle", "powerup %d resumed with %.1fs", a->index, left);
    }
    return 0;
}

static int on_frame(int ev, void *args, void *user)
{
    WRML_FrameArgs *a = (WRML_FrameArgs *)args;
    const int hourglass = pwr(a->player, 2)->state == 2;
    if (cfgRestore)
        api->RequestWorldScale(tok, hourglass ? C_POWERUP_SLOWMO : 1.0f);
    api->RequestPlayerScale(tok, hourglass ? cfgHourglassPlayer : 0.0f);
    return 0;
}

WRML_EXPORT int __cdecl wrmlModInit(const WRML_API *a, WRML_MODINFO *info)
{
    if (a->version < 1) return 0;
    api = a;
    strcpy(info->name, "Powerup Toggle");
    strcpy(info->version, "1.0");
    strcpy(info->author, "WRML");

    const char *ini = "powerup_toggle.ini";
    cfgToggle          = api->IniInt(ini, "powerups", "toggle_off", 1);
    cfgKeepTime        = api->IniInt(ini, "powerups", "keep_remaining_time", 1);
    cfgRestore         = api->IniInt(ini, "powerups", "restore_hourglass_on_load", 1);
    cfgHourglassPlayer = api->IniFloat(ini, "powerups", "hourglass_player_speed", 0.0f);

    tok = api->NewTimeToken();
    api->Subscribe(WRML_EV_POWERUP_KEY, on_key, NULL);
    api->Subscribe(WRML_EV_PLAYER_FRAME_PRE, on_frame, NULL);
    return 1;
}
