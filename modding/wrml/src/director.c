#include "director.h"

int dir_new_token(wrDirector *d)
{
    for (int i = 0; i < WR_DIR_MAX_TOKENS; ++i)
        if (!d->req[i].used) {
            d->req[i].used = 1;
            d->req[i].world = 1.0f;
            d->req[i].player = 0.0f;
            return i + 1;
        }
    return 0;
}

static wrTimeReq *slot(wrDirector *d, int tok)
{
    if (tok < 1 || tok > WR_DIR_MAX_TOKENS || !d->req[tok - 1].used) return 0;
    return &d->req[tok - 1];
}

void dir_request_world(wrDirector *d, int tok, float scale)
{
    wrTimeReq *r = slot(d, tok);
    if (!r) return;
    if (scale < 0.0f) scale = 0.0f;
    if (scale > WR_DIR_MAX_SCALE) scale = WR_DIR_MAX_SCALE;
    r->world = scale;
}

void dir_request_player(wrDirector *d, int tok, float scale)
{
    wrTimeReq *r = slot(d, tok);
    if (!r) return;
    if (scale < 0.0f) scale = 0.0f;
    if (scale > 4.0f) scale = 4.0f;
    r->player = scale;
}

float dir_world_request(const wrDirector *d)
{
    float lo = 1.0f, hi = 1.0f;
    for (int i = 0; i < WR_DIR_MAX_TOKENS; ++i) {
        if (!d->req[i].used) continue;
        if (d->req[i].world < lo) lo = d->req[i].world;
        if (d->req[i].world > hi) hi = d->req[i].world;
    }
    return lo < 1.0f ? lo : hi;
}

float dir_player_request(const wrDirector *d)
{
    float m = 0.0f;
    for (int i = 0; i < WR_DIR_MAX_TOKENS; ++i)
        if (d->req[i].used && d->req[i].player > m)
            m = d->req[i].player;
    return m;
}

int dir_decide(wrDirector *d, float current, float vanillaBase, float *out)
{
    const float req = dir_world_request(d);
    if (req != 1.0f) {

        float want = req < 1.0f ? (req < vanillaBase ? req : vanillaBase)
                                : (vanillaBase < 1.0f ? vanillaBase : req);
        if (want < WR_DIR_MIN_SCALE) want = WR_DIR_MIN_SCALE;
        d->owns = 1;
        if (current != want) { *out = want; return 1; }
        return 0;
    }
    if (d->owns) {
        d->owns = 0;
        if (current != vanillaBase) { *out = vanillaBase; return 1; }
    }
    return 0;
}

float dir_player_dt(const wrDirector *d, float realDt, float worldDt)
{
    const float p = dir_player_request(d);
    if (p <= 0.0f) return worldDt;
    const float pd = realDt * p;

    if (dir_world_request(d) < 1.0f && pd < worldDt) return worldDt;
    return pd;
}

float dir_real_dt(float elapsed, float scale)
{
    if (scale <= 0.0f) scale = 1.0f;
    float r = elapsed / scale;
    if (r < 0.0f) r = 0.0f;
    if (r > 0.1f) r = 0.1f;
    return r;
}
