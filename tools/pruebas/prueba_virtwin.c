/* Uso: prueba_virtwin data.win  -> recorre el archivo virtual y lo compara con el original */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../comun/virtwin.h"
static int rd(void *c, uint64_t o, void *d, uint32_t n) { return fseeko64(c, (int64_t)o, SEEK_SET) || fread(d, 1, n, c) != n; }
static uint32_t U(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
int main(int c, char **v) {
    FILE *f = fopen(v[1], "rb"); (void)c; fseeko64(f, 0, SEEK_END); uint32_t n = (uint32_t)ftello64(f); int bad = 0;
    for (int tex = 0; tex < 2; tex++) {
        vw_file w; int e = vw_open(&w, rd, f, n, tex); if (e) { printf("vw_open %d\n", e); return 1; }
        uint8_t *b = malloc(w.size), *r = malloc(w.cut), *t = malloc(w.size); uint32_t k = 0;
        while (k < w.size) { int g = vw_read(&w, k, b + k, 77777); if (g <= 0) return 2; k += g; }
        if (vw_read(&w, 0, t, w.size) != (int)w.size || memcmp(t, b, w.size)) bad++, puts("a trozos y de una vez no coinciden");
        rd(f, 0, r, w.cut); uint32_t d = 0; for (uint32_t i = 0; i < w.cut; i++) d += b[i] != r[i];
        uint32_t p = 8, nc = 0, ps = 0, tx = 0, au = 0; for (; p < w.size; p += 8 + U(b + p + 4)) { nc++; if (!memcmp(b + p, "TXTR", 4)) tx = p; if (!memcmp(b + p, "AUDO", 4)) au = p; ps = U(b + p + 4); }
        if (p != w.size || U(b + 4) != w.size - 8) bad++, puts("trozos mal encadenados");
        for (uint32_t i = 0; tex && i < w.npag; i++) { uint32_t q = U(b + w.patch[i].at); if (memcmp(b + q, "\x89PNG", 4)) bad++; }
        for (uint32_t i = 0; i < w.nsnd; i++) { uint32_t q = U(b + au + 12 + 4 * i); if (memcmp(b + q + 4, "RIFF", 4) || w.snd[i].off + w.snd[i].size > n) bad++; }
        printf("texturas %d: %u trozos, %.1f -> %.1f MiB, bytes parcheados %u de %u parches, %u paginas, %u sonidos, TXTR %x AUDO %x (%u)\n", tex, nc, n / 1048576.0, w.size / 1048576.0, d, w.npatch, w.npag, w.nsnd, tx, au, ps);
        free(b); free(r); free(t); vw_close(&w);
    }
    printf(bad ? "MAL: %d\n" : "BIEN\n", bad); return bad;
}
