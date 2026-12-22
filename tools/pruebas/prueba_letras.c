/* prueba_letras data.win fuente.ttf|- salida.pgm : pinta la pagina de la primera fuente del juego con otra letra (alfa) y mide la original */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../comun/vdatos.h"
#include "../comun/letras.h"
void mz_lock(void) {} void mz_unlock(void) {}
int mz_ogg_read(int s, uint64_t a, void *d, uint32_t n) { (void)s; (void)a; (void)d; (void)n; return 0; }
static int rd(void *c, uint64_t o, void *d, uint32_t n) { return fseeko64(c, (int64_t)o, SEEK_SET) || fread(d, 1, n, c) != n; }
int main(int c, char **v) {
    if (c < 4) return 2;
    FILE *f = fopen(v[1], "rb"); fseeko64(f, 0, SEEK_END); if (vd_open(rd, f, (uint32_t)ftello64(f))) return 1;
    FILE *t = fopen(v[2], "rb"); if (!t) return 3; fseek(t, 0, SEEK_END); uint32_t n = (uint32_t)ftell(t); rewind(t); uint8_t *b = malloc(n); if (fread(b, 1, n, t) != n) return 3;
    int e = le_set(&vd_file, b, n); printf("%s: %d, paginas de letras:", v[2], e); for (uint32_t p = 0; p < vd_file.npag; p++) if (le_page(p)) printf(" %u", p); puts(""); if (e) return 1;
    static uint32_t px[512 * 512]; le_tile(68, 0, 0, px, 512, 512);
    int mal = 0; static uint32_t s[256 * 256]; for (int y = -16; y < 512; y += 224) for (int x = -16; x < 512; x += 224) { memset(s, 0, sizeof s); le_tile(68, x, y, s, 256, 256); for (int j = 0; j < 256; j++) for (int i = 0; i < 256; i++) if (x + i >= 0 && y + j >= 0 && x + i < 512 && y + j < 512) mal += s[j * 256 + i] != px[(y + j) * 512 + x + i]; }
    printf("pixeles distintos por losetas: %d\n", mal); FILE *o = fopen(v[3], "wb"); fprintf(o, "P5 512 256 255\n"); for (int i = 0; i < 512 * 256; i++) fputc((int)(px[i] >> 24), o); fclose(o);
    return mal != 0;
}
