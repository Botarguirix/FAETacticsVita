/* Uso: prueba_losetas data.win salida.fal  -> convierte y comprueba cada pixel (parte util y margen) contra el PNG, con el descompresor de verdad */
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <zlib.h>
#include "../comun/losetas.h"
static int rd(void *c, uint64_t o, void *d, uint32_t n) { return fseeko64(c, (int64_t)o, SEEK_SET) || fread(d, 1, n, c) != n; }
static uint32_t be(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
/* segundo descodificador, independiente: todo en memoria */
static uint32_t *whole(FILE *f, vw_pag *p) {
    uint8_t *b = malloc(p->size), *z = malloc(p->size); rd(f, p->off, b, p->size); uint32_t q = 8, nz = 0, nb = p->w * 4;
    for (;;) { uint32_t n = be(b + q); if (!memcmp(b + q + 4, "IDAT", 4)) { memcpy(z + nz, b + q + 8, n); nz += n; } if (!memcmp(b + q + 4, "IEND", 4)) break; q += n + 12; }
    uLongf m = (uLongf)(nb + 1) * p->h; uint8_t *r = malloc(m); if (uncompress(r, &m, z, nz) != Z_OK) puts("zlib"), exit(3);
    free(b); free(z); uint8_t *o = malloc((size_t)nb * p->h);
    for (uint32_t y = 0; y < p->h; y++) for (uint32_t x = 0; x < nb; x++) {
        int s = r[y * (size_t)(nb + 1) + 1 + x], ft = r[y * (size_t)(nb + 1)], A = x > 3 ? o[y * (size_t)nb + x - 4] : 0, B = y ? o[(y - 1) * (size_t)nb + x] : 0, C = y && x > 3 ? o[(y - 1) * (size_t)nb + x - 4] : 0;
        int P = A + B - C, a = abs(P - A), bb = abs(P - B), c = abs(P - C), pr = a <= bb && a <= c ? A : bb <= c ? B : C;
        o[y * (size_t)nb + x] = (uint8_t)(s + (ft == 1 ? A : ft == 2 ? B : ft == 3 ? (A + B) / 2 : ft == 4 ? pr : 0));
    }
    free(r); return (uint32_t *)o;
}
int main(int c, char **v) {
    (void)c; FILE *f = fopen(v[1], "rb"), *o = fopen(v[2], "wb+"); fseeko64(f, 0, SEEK_END); uint32_t n = (uint32_t)ftello64(f); vw_file w;
    if (vw_open(&w, rd, f, n, 1)) return 1;
    clock_t t0 = clock(); int e = lt_build(&w, o, NULL, NULL); printf("lt_build %d en %.1f s\n", e, (double)(clock() - t0) / CLOCKS_PER_SEC); if (e) return 1;
    lt_head h; fseek(o, 0, SEEK_SET); fread(&h, sizeof h, 1, o); lt_page *p = malloc(h.npag * sizeof *p); lt_tile *t = malloc(h.ntile * sizeof *t);
    fread(p, sizeof *p, h.npag, o); fread(t, sizeof *t, h.ntile, o);
    uint32_t k[3] = {0}, big = 0; uint64_t cz[3] = {0}, bad = 0, px = 0; for (uint32_t i = 0; i < h.ntile; i++) { k[t[i].fmt]++; cz[t[i].fmt] += t[i].n; if (t[i].n > big) big = t[i].n; }
    printf("%u paginas, %u losetas: vacias %u, P8 %u (%.1f MiB), RGBA %u (%.1f MiB); la mayor %u KiB\n", h.npag, h.ntile, k[0], k[1], cz[1] / 1048576.0, k[2], cz[2] / 1048576.0, big >> 10);
    uint8_t *z = malloc(big), *r = malloc(4 * LT_S * LT_S); clock_t td = 0;
    for (uint32_t i = 0; i < h.npag; i++) {
        uint32_t *g = whole(f, &w.pag[i]), rg = 0;
        for (uint32_t j = 0; j < p[i].cols * p[i].rows; j++) {
            lt_tile *q = &t[p[i].first + j]; rg += q->fmt == LT_RGBA;
            if (q->fmt) { fseek(o, q->off, SEEK_SET); fread(z, 1, q->n, o); clock_t a = clock(); if (lt_unlz4(z, q->n, r, LT_RAW(q->fmt)) != LT_RAW(q->fmt)) bad++; td += clock() - a; }
            int x0 = (int)(j % p[i].cols * LT_P) - LT_M, y0 = (int)(j / p[i].cols * LT_P) - LT_M;
            for (int y = 0; y < LT_S; y++) for (int x = 0; x < LT_S; x++) {
                int X = x0 + x, Y = y0 + y; X = X < 0 ? 0 : X >= (int)p[i].w ? (int)p[i].w - 1 : X; Y = Y < 0 ? 0 : Y >= (int)p[i].h ? (int)p[i].h - 1 : Y;
                uint32_t a = g[(size_t)Y * p[i].w + X], b = !q->fmt ? 0 : q->fmt == LT_P8 ? ((uint32_t *)r)[r[1024 + y * LT_S + x]] : ((uint32_t *)r)[y * LT_S + x]; bad += a != b; px++;
            }
        }
        if (p[i].w > 1000) printf("  pagina %u: %ux%u, %u losetas, %u en RGBA\n", i, p[i].w, p[i].h, p[i].cols * p[i].rows, rg);
        free(g);
    }
    printf("%s: %llu pixeles comparados, %llu distintos; descomprimir todo %.2f s\n", bad ? "MAL" : "BIEN", (unsigned long long)px, (unsigned long long)bad, (double)td / CLOCKS_PER_SEC); return bad != 0;
}
