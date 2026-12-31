#define COBJMACROS
#include "wrml_internal.h"
#include <dshow.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#define GV(T, a) (*(T *)(uintptr_t)(a))
#define LAYERS 4

typedef struct {
    IGraphBuilder *graph;
    IMediaControl *ctl;
    IMediaSeeking *seek;
    IBasicAudio   *audio;
    int    loop, playing;
    float  db, from, to, t, dur;
    char   file[MAX_PATH];
} Layer;

static Layer g_layers[LAYERS];
static int   g_com;
static struct { int on; float from, to, t, dur; } g_mainFade;

extern const char *wrml_music_resolve(const char *name);
extern void wrml_async_set_rate(void *seek, double rate);

static long db_to_ds(float db)
{
    if (db > 0.0f) db = 0.0f;
    if (db < -100.0f) db = -100.0f;
    return (long)(db * 100.0f);
}

static void release(Layer *l)
{
    if (l->ctl) { IMediaControl_Stop(l->ctl); IMediaControl_Release(l->ctl); }
    if (l->seek) IMediaSeeking_Release(l->seek);
    if (l->audio) IBasicAudio_Release(l->audio);
    if (l->graph) IGraphBuilder_Release(l->graph);
    memset(l, 0, sizeof *l);
}

int wrml_layer_stop(int slot)
{
    if (slot < 0 || slot >= LAYERS) return 0;
    release(&g_layers[slot]);
    return 1;
}

int wrml_layer_play(int slot, const char *file, float db, int loop)
{
    if (slot < 0 || slot >= LAYERS || !file || !*file) return 0;
    Layer *l = &g_layers[slot];
    release(l);
    if (!g_com) { CoInitialize(NULL); g_com = 1; }
    const char *path = wrml_music_resolve(file);
    if (!path) { wrml_log("wrml", "MusicLayer: %s not found (mods\\music, the game's music)", file); return 0; }
    if (FAILED(CoCreateInstance(&CLSID_FilterGraph, NULL, CLSCTX_INPROC_SERVER, &IID_IGraphBuilder, (void **)&l->graph))) {
        wrml_log("wrml", "MusicLayer: no DirectShow");
        memset(l, 0, sizeof *l);
        return 0;
    }
    WCHAR w[MAX_PATH];
    MultiByteToWideChar(CP_ACP, 0, path, -1, w, MAX_PATH);
    if (FAILED(IGraphBuilder_RenderFile(l->graph, w, NULL))) {
        wrml_log("wrml", "MusicLayer: cannot play %s", path);
        release(l);
        return 0;
    }
    IGraphBuilder_QueryInterface(l->graph, &IID_IMediaControl, (void **)&l->ctl);
    IGraphBuilder_QueryInterface(l->graph, &IID_IMediaSeeking, (void **)&l->seek);
    IGraphBuilder_QueryInterface(l->graph, &IID_IBasicAudio, (void **)&l->audio);
    snprintf(l->file, sizeof l->file, "%s", path);
    l->loop = loop;
    l->db = l->from = l->to = db;
    l->dur = 0.0f;
    if (l->audio) IBasicAudio_put_Volume(l->audio, db_to_ds(db));
    if (l->ctl) IMediaControl_Run(l->ctl);
    l->playing = 1;
    wrml_log("wrml", "music layer %d: %s at %.0f dB%s", slot, path, db, loop ? ", looped" : "");
    return 1;
}

int wrml_layer_volume(int slot, float db, float seconds)
{
    if (slot < 0 || slot >= LAYERS || !g_layers[slot].graph) return 0;
    Layer *l = &g_layers[slot];
    if (db > 0.0f) db = 0.0f;
    if (db < -100.0f) db = -100.0f;
    l->from = l->db; l->to = db; l->t = 0.0f; l->dur = seconds > 0.0f ? seconds : 0.0f;
    if (l->dur == 0.0f) { l->db = db; if (l->audio) IBasicAudio_put_Volume(l->audio, db_to_ds(db)); }
    return 1;
}

float wrml_layer_get_volume(int slot)
{
    return (slot >= 0 && slot < LAYERS && g_layers[slot].graph) ? g_layers[slot].db : -100.0f;
}
int wrml_layer_playing(int slot) { return slot >= 0 && slot < LAYERS && g_layers[slot].playing; }

int wrml_layer_rate(int slot, float rate)
{
    if (slot < 0 || slot >= LAYERS || !g_layers[slot].seek) return 0;
    if (rate < 0.25f) rate = 0.25f;
    if (rate > 4.0f) rate = 4.0f;
    wrml_async_set_rate(g_layers[slot].seek, rate);
    return 1;
}

int wrml_music_fade(float db, float seconds)
{
    if (seconds <= 0.0f) { g_mainFade.on = 0; return wrml_music_volume(db); }
    g_mainFade.on = 1;
    g_mainFade.from = wrml_music_get_volume();
    g_mainFade.to = db;
    g_mainFade.t = 0.0f;
    g_mainFade.dur = seconds;
    return 1;
}

static float smooth(float a, float b, float k)
{
    if (k > 1.0f) k = 1.0f;

    return a + (b - a) * k;
}

void wrml_layers_frame(float realDt)
{
    if (g_mainFade.on) {
        g_mainFade.t += realDt;
        float k = g_mainFade.t / g_mainFade.dur;
        wrml_music_volume(smooth(g_mainFade.from, g_mainFade.to, k));
        if (k >= 1.0f) g_mainFade.on = 0;
    }
    for (int i = 0; i < LAYERS; ++i) {
        Layer *l = &g_layers[i];
        if (!l->graph) continue;
        if (l->dur > 0.0f) {
            l->t += realDt;
            float k = l->t / l->dur;
            l->db = smooth(l->from, l->to, k);
            if (l->audio) IBasicAudio_put_Volume(l->audio, db_to_ds(l->db));
            if (k >= 1.0f) l->dur = 0.0f;
        }
        if (l->seek && l->playing) {
            LONGLONG cur = 0, len = 0;
            if (SUCCEEDED(IMediaSeeking_GetCurrentPosition(l->seek, &cur)) &&
                SUCCEEDED(IMediaSeeking_GetDuration(l->seek, &len)) && len > 0 && cur >= len) {
                if (l->loop) {
                    LONGLONG zero = 0;
                    IMediaSeeking_SetPositions(l->seek, &zero, AM_SEEKING_AbsolutePositioning, NULL, AM_SEEKING_NoPositioning);
                } else l->playing = 0;
            }
        }
    }
}
