#pragma once

#define WR_DIR_MAX_TOKENS 32
#define WR_DIR_MIN_SCALE  0.0005f
#define WR_DIR_MAX_SCALE  8.0f

typedef struct {
    int   used;
    float world;
    float player;
} wrTimeReq;

typedef struct {
    wrTimeReq req[WR_DIR_MAX_TOKENS];
    int       owns;
} wrDirector;

#ifdef __cplusplus
extern "C" {
#endif

int   dir_new_token(wrDirector *d);
void  dir_request_world(wrDirector *d, int tok, float scale);
void  dir_request_player(wrDirector *d, int tok, float scale);
float dir_world_request(const wrDirector *d);
float dir_player_request(const wrDirector *d);

int   dir_decide(wrDirector *d, float current, float vanillaBase, float *out);

float dir_player_dt(const wrDirector *d, float realDt, float worldDt);

float dir_real_dt(float elapsed, float scale);

#ifdef __cplusplus
}
#endif
