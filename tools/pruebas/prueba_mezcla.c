/* Uso: prueba_mezcla data.win -> suena sin tarjeta: compara la mezcla con el PCM original y mide el coste */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include "../comun/virtwin.h"
#include "../comun/mezcla.h"
static int lk; void mz_lock(void) { if (lk++) abort(); } void mz_unlock(void) { if (--lk) abort(); }
int mz_ogg_read(int s, uint64_t a, void *d, uint32_t n) { (void)s; (void)a; (void)d; (void)n; return 0; }
static int rd(void *c, uint64_t o, void *d, uint32_t n) { return fseeko64(c, (int64_t)o, SEEK_SET) || fread(d, 1, n, c) != n; }
static int bad; static void chk(const char *w, int ok) { printf("%s %s\n", ok ? "bien" : "MAL ", w); bad += !ok; }
static int16_t out[1 << 23];
static int run(int fr) { for (int i = 0; i < fr; i += 512) { while (mz_io()); mz_mix(out + 2 * i, 512); } return fr; }
int main(int c, char **v) {
    (void)c; FILE *f = fopen(v[1], "rb"); fseeko64(f, 0, SEEK_END); vw_file w; if (vw_open(&w, rd, f, (uint32_t)ftello64(f), 1)) return 1;
    mz_snd *s = calloc(w.nsnd, sizeof *s); int mono = -1, r = 0; uint32_t rates = 0;
    for (uint32_t i = 0; i < w.nsnd; i++) { s[i].off = w.snd[i].off; s[i].size = w.snd[i].size; s[i].rate = w.snd[i].rate; s[i].ch = w.snd[i].ch; s[i].gain = 1; s[i].pitch = 1; rates += s[i].rate != 44100; if (s[i].ch == 1) mono = (int)i; if (w.snd[i].bits != 16) return 2; }
    printf("%u sonidos, %u con otra frecuencia\n", w.nsnd, rates);
    mz_init(s, w.nsnd, rd, f); int e = mz_emitter(), A = 60, sm = 0; for (uint32_t i = 0; i < w.nsnd; i++) if (s[i].ch == 2 && s[i].size < s[sm].size && s[i].size > 40000) sm = (int)i;
    /* 1: un sonido entero, a volumen 1, es identico al original y termina */
    uint32_t n = s[sm].size / 4; int16_t *o = malloc(s[sm].size + 64); rd(f, s[sm].off, o, s[sm].size);
    int h = mz_play(e, sm, 0, 1); chk("suena", mz_is_playing(h) && mz_is_playing(sm) && !mz_is_playing(A)); run((int)n + 2048); chk("identico al original", !memcmp(out, o, n * 4)); r = 0; for (int i = 0; i < 4000; i++) r |= out[2 * n + i];
    chk("luego silencio y parado", !r && !mz_is_playing(h) && !mz_is_playing(sm));
    /* 2: en bucle no se corta en la union */
    h = mz_play(e, sm, 1, 1); run((int)n * 3); r = 0; for (uint32_t i = 0; i < n * 3; i++) r += out[2 * i] != o[2 * (i % n)] || out[2 * i + 1] != o[2 * (i % n) + 1]; chk("bucle exacto", !r); chk("bucle sigue", mz_is_playing(h)); mz_stop(sm); chk("parar por sonido", !mz_is_playing(h));
    /* 3: volumen 0,5 * 0,5 (sonido y emisor) y dos a la vez */
    mz_gain(sm, 0.5f, 0); mz_emitter_gain(e, 0.5f); mz_play(e, sm, 0, 1); mz_play(e, sm, 0, 1); run((int)n); r = 0; for (uint32_t i = 0; i < 2 * n; i++) if (abs(out[i] - o[i] / 2) > 2) r++; chk("volumen sonido*emisor, dos voces", !r); mz_emitter_gain(e, 1); mz_stop(sm);
    /* 4: subida de volumen en 100 ms */
    mz_gain(sm, 0, 0); h = mz_play(e, sm, 1, 1); mz_gain(sm, 1, 100); run(8192); chk("transicion", fabsf(mz_get_gain(sm) - 1) < 1e-6 && abs(out[2 * 6000] - o[2 * (6000 % n)]) < 2 && fabs(mz_get_gain(h) - 1) < 1e-6); r = 0; for (int i = 0; i < 2 * 500; i++) if (abs(out[i]) > abs(o[i]) / 4 + 2) r++; chk("empieza bajo", !r); mz_stop(h);
    /* 5: tono 1,5: dura dos tercios y coincide con la interpolacion */
    h = mz_play(e, sm, 0, 1); mz_pitch(h, 1.5f); run((int)n); r = 0; for (uint32_t i = 0; i < n * 2 / 3 - 4; i++) { double q = i * 1.5; uint32_t k = (uint32_t)q; double x = o[2 * k] + (o[2 * k + 2] - o[2 * k]) * (q - k); if (fabs(x - out[2 * i]) > 3) r++; } chk("tono 1,5", !r && !mz_is_playing(h));
    if (mono >= 0) { h = mz_play(-1, mono, 0, 1); run(4096); r = 0; for (int i = 0; i < 4096; i++) r += out[2 * i] != out[2 * i + 1]; int16_t q[4096]; rd(f, s[mono].off, q, 8192); for (int i = 0; i < 4096; i++) r += q[i] != out[2 * i]; chk("mono en los dos lados", !r); mz_stop(h); }
    int ids[60]; for (int i = 0; i < 60; i++) ids[i] = mz_play(e, i, 1, 1); chk("60 a la vez: quedan las 48 ultimas", !mz_is_playing(ids[0]) && mz_is_playing(ids[59]) && mz_is_playing(ids[12]));
    mz_starved = 0; clock_t t = clock(); run(44032); printf("48 voces: %.2f ms por fotograma de 1/60 s (lectura y mezcla), sin datos %u veces\n", (clock() - t) * 1000.0 / CLOCKS_PER_SEC / 60, mz_starved); chk("sin cortes", !mz_starved);
    printf(bad ? "MAL %d\n" : "BIEN\n", bad); return bad;
}
