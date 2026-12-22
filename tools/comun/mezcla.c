/* Ver mezcla.h */
#include <stdlib.h>
#include <string.h>
#include "mezcla.h"
#define NV 48
#define RB 65536u        /* anillo de cada voz: 0,37 s en estereo */
#define CHUNK 16384u
typedef struct {
    int id, snd, loop, em, eof; float prio, g0, g1, last, pitch; int fade, fade_n;   /* fade: tramas que quedan */
    uint32_t rp, wp, frac; uint64_t pos, order; uint8_t *buf;
} voice;
static voice V[NV]; static mz_snd *S; static uint32_t nS; static mz_read rdf; static void *rctx;
static struct { float g0, g1; int fade, fade_n; } A[1024]; static float Em[256]; static int nem, next = MZ_HANDLE; static uint64_t order;
static uint8_t tmp[CHUNK]; uint32_t mz_starved;

int mz_init(const mz_snd *s, uint32_t n, mz_read rd, void *ctx) {
    if (n > 1024) return -1;
    S = malloc(n * sizeof *S); uint8_t *b = malloc(NV * RB); if (!S || !b) return -1;
    memcpy(S, s, n * sizeof *S); nS = n; rdf = rd; rctx = ctx;
    for (int i = 0; i < NV; i++) V[i].buf = b + (uint32_t)i * RB;
    for (uint32_t i = 0; i < n; i++) A[i].g0 = A[i].g1 = s[i].gain;
    return 0;
}
static float now(float g0, float g1, int fade, int n) { return fade > 0 && n > 0 ? g1 + (g0 - g1) * (float)fade / (float)n : g1; }
static voice *find(int id) { for (int i = 0; i < NV; i++) if (V[i].id == id) return &V[i]; return NULL; }
int mz_emitter(void) { if (nem >= 256) return -1; Em[nem] = 1; return nem++; }
void mz_emitter_gain(int e, float g) { if (e >= 0 && e < nem) Em[e] = g < 0 ? 0 : g; }
int mz_play(int em, int snd, int loop, float prio) {
    if (snd < 0 || (uint32_t)snd >= nS || em >= nem) return -1;
    mz_lock(); voice *v = NULL;
    for (int i = 0; i < NV && !v; i++) if (!V[i].id) v = &V[i];
    if (!v) { for (int i = 0; i < NV; i++) if (V[i].prio <= prio && (!v || V[i].prio < v->prio || (V[i].prio == v->prio && V[i].order < v->order))) v = &V[i]; }  /* llenas: la menos importante y mas vieja */
    int id = -1;
    if (v) { uint8_t *b = v->buf; memset(v, 0, sizeof *v); v->buf = b; v->id = id = next++; v->snd = snd; v->loop = loop; v->em = em; v->prio = prio;
        v->g0 = v->g1 = 1; v->last = -1; v->pitch = 1; v->order = ++order; }
    mz_unlock(); return id;
}
int mz_is_playing(int id) {
    int r = 0; mz_lock();
    for (int i = 0; i < NV; i++) if (V[i].id && (id >= MZ_HANDLE ? V[i].id == id : V[i].snd == id)) r = 1;
    mz_unlock(); return r;
}
void mz_stop(int id) { mz_lock(); for (int i = 0; i < NV; i++) if (V[i].id && (id >= MZ_HANDLE ? V[i].id == id : V[i].snd == id)) V[i].id = 0; mz_unlock(); }
void mz_gain(int id, float g, int ms) {
    if (g < 0) g = 0;
    int n = ms > 0 ? (int)((int64_t)ms * MZ_RATE / 1000) : 0; mz_lock();
    if (id >= MZ_HANDLE) { voice *v = find(id); if (v) { v->g0 = now(v->g0, v->g1, v->fade, v->fade_n); v->g1 = g; v->fade = v->fade_n = n; } }
    else if (id >= 0 && (uint32_t)id < nS) { A[id].g0 = now(A[id].g0, A[id].g1, A[id].fade, A[id].fade_n); A[id].g1 = g; A[id].fade = A[id].fade_n = n; }
    mz_unlock();
}
float mz_get_gain(int id) {
    float r = 0; mz_lock();
    if (id >= MZ_HANDLE) { voice *v = find(id); if (v) r = now(v->g0, v->g1, v->fade, v->fade_n); }
    else if (id >= 0 && (uint32_t)id < nS) r = now(A[id].g0, A[id].g1, A[id].fade, A[id].fade_n);
    mz_unlock(); return r;
}
void mz_pitch(int id, float p) {
    if (p < 0.01f) p = 0.01f;
    if (p > 16) p = 16;
    mz_lock(); if (id >= MZ_HANDLE) { voice *v = find(id); if (v) v->pitch = p; } else if (id >= 0 && (uint32_t)id < nS) S[id].pitch = p; mz_unlock();
}
int mz_io(void) {  /* solo un hilo la llama: la lectura va sin cerrojo y se comprueba despues que la voz sigue siendo la misma */
    mz_lock(); voice *v = NULL;
    for (int i = 0; i < NV; i++) if (V[i].id && !V[i].eof && RB - (V[i].wp - V[i].rp) >= CHUNK && (!v || V[i].wp - V[i].rp < v->wp - v->rp)) v = &V[i];
    if (!v) { mz_unlock(); return 0; }
    int id = v->id; const mz_snd *s = &S[v->snd]; uint64_t pos = v->pos; uint32_t n = CHUNK, snd = (uint32_t)v->snd, first = !v->wp; mz_unlock();
    if (first) n = CHUNK / 2;  /* que empiece cuanto antes */
    int got;
    if (s->ogg) got = mz_ogg_read((int)snd, pos, tmp, n);
    else { uint32_t fr = 2u * s->ch, sz = s->size - s->size % fr; if (n > sz - pos) n = (uint32_t)(sz - pos); got = !n ? 0 : rdf(rctx, s->off + pos, tmp, n) ? -1 : (int)n; }
    mz_lock();
    if (v->id == id) {
        if (got > 0) { for (int k = 0; k < got;) { uint32_t at = v->wp % RB, m = RB - at; if (m > (uint32_t)(got - k)) m = (uint32_t)(got - k); memcpy(v->buf + at, tmp + k, m); v->wp += m; k += (int)m; } v->pos = pos + (uint32_t)got; }
        if (got <= 0 || (!s->ogg && v->pos >= s->size - s->size % (2u * s->ch))) { if (v->loop && got >= 0 && v->pos) v->pos = 0; else v->eof = 1; }
    }
    mz_unlock(); return 1;
}
void mz_mix(int16_t *out, int frames) {
    static int32_t acc[2048]; int n = frames > 1024 ? 1024 : frames; memset(acc, 0, sizeof(int32_t) * 2 * (size_t)n); mz_lock();
    for (uint32_t i = 0; i < nS; i++) if (A[i].fade > 0 && (A[i].fade -= n) < 0) A[i].fade = 0;
    for (int i = 0; i < NV; i++) {
        voice *v = &V[i]; if (!v->id) continue;
        const mz_snd *s = &S[v->snd]; if (v->fade > 0 && (v->fade -= n) < 0) v->fade = 0;
        float g = now(v->g0, v->g1, v->fade, v->fade_n) * now(A[v->snd].g0, A[v->snd].g1, A[v->snd].fade, A[v->snd].fade_n) * (v->em >= 0 ? Em[v->em] : 1); if (g > 1) g = 1;
        if (!v->wp && !v->eof) continue;  /* aun sin el primer trozo: empieza entera en el siguiente bloque */
        if (v->last < 0) v->last = g;
        int32_t gq = (int32_t)(v->last * 32768 * 64), gd = (int32_t)((g - v->last) * 32768 * 64) / n; v->last = g;
        uint32_t fr = 2u * s->ch, step = (uint32_t)((double)v->pitch * s->pitch * s->rate / MZ_RATE * 65536 + 0.5), av = (v->wp - v->rp) / fr; int k = 0;
        const int16_t *b = (const int16_t *)(const void *)v->buf; uint32_t mask = RB / fr - 1, p = v->rp / fr & mask, st = s->ch == 2;
        if (step == 65536 && !v->frac) {
            int m = av < (uint32_t)n ? (int)av : n;
            for (; k < m; k++, gq += gd) { int q = gq >> 6, l = b[p << st], r = b[(p << st) + st]; p = (p + 1) & mask; acc[2 * k] += l * q >> 15; acc[2 * k + 1] += r * q >> 15; }
            v->rp += (uint32_t)m * fr; av -= (uint32_t)m;
        } else {
            uint32_t f = v->frac, used = 0;
            for (; k < n && used + (v->eof ? 0 : 1) < av; k++, gq += gd) {
                int q = gq >> 6; uint32_t p1 = used + 1 < av ? (p + 1) & mask : p; int w = (int)(f >> 1);
                int l = b[p << st], r = b[(p << st) + st]; l += (b[p1 << st] - l) * w >> 15; r += (b[(p1 << st) + st] - r) * w >> 15;
                acc[2 * k] += l * q >> 15; acc[2 * k + 1] += r * q >> 15; f += step; uint32_t j = f >> 16; f &= 65535; if (j > av - used) j = av - used; used += j; p = (p + j) & mask;
            }
            v->frac = f; v->rp += used * fr; av -= used;
        }
        if (k < n) { if (v->eof) v->id = 0; else mz_starved++; }
        else if (v->eof && !av) v->id = 0;
    }
    mz_unlock();
    for (int i = 0; i < 2 * n; i++) { int32_t x = acc[i]; out[i] = (int16_t)(x > 32767 ? 32767 : x < -32768 ? -32768 : x); }
    if (n < frames) memset(out + 2 * n, 0, 4 * (size_t)(frames - n));
}
