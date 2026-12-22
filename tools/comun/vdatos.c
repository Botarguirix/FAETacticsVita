/* Ver vdatos.h */
#include <stdlib.h>
#include <string.h>
#include "vdatos.h"
vw_file vd_file; static uint32_t sond, shdr; static struct { uint8_t sum[16]; char name[40]; uint32_t src; } sh[16]; static int nsh;
static uint32_t u(uint32_t o) { uint32_t v = 0; vd_file.rd(vd_file.ctx, o, &v, 4); return v; }
static int str(uint32_t o, char *b, uint32_t max) { uint32_t n = o > 4 ? u(o - 4) : 0; if (n >= max) n = max - 1; if (n && vd_file.rd(vd_file.ctx, o, b, n)) n = 0; b[n] = 0; return (int)n; }
int vd_open(vw_read_fn rd, void *ctx, uint32_t size) {
    int e = vw_open(&vd_file, rd, ctx, size, 1); if (e) return e;
    for (uint32_t p = 8; p + 8 <= size; p += 8 + u(p + 4)) { uint32_t k = u(p); if (k == 0x444E4F53u) sond = p; if (k == 0x52444853u) shdr = p; }
    if (!sond || !shdr) return -20;
    uint32_t n = u(shdr + 8); uint8_t b[4096];
    for (uint32_t i = 0; i < n && i < 16; i++) {  /* entrada: nombre, tipo, GLSL ES (vertices, pixeles), GLSL, HLSL9 y DXBC (vertices, pixeles) */
        uint32_t en = u(shdr + 12 + 4 * i), dx = u(en + 36); str(u(en), sh[nsh].name, sizeof sh[nsh].name); sh[nsh].src = u(en + 12);
        if (dx < 8 || dx + sizeof b > size || rd(ctx, dx, b, sizeof b)) return -21;
        for (uint32_t k = 0; k + 20 < sizeof b; k += 4) if (!memcmp(b + k, "DXBC", 4)) { memcpy(sh[nsh].sum, b + k + 4, 16); nsh++; break; }  /* tras una tabla de GameMaker */
    }
    return (uint32_t)nsh == n ? 0 : -22;
}
int vd_shader_find(const uint8_t sum[16]) { for (int i = 0; i < nsh; i++) if (!memcmp(sh[i].sum, sum, 16)) return i; return -1; }
const char *vd_shader_name(int i) { return i >= 0 && i < nsh ? sh[i].name : "?"; }
char *vd_shader_source(int i) {
    if (i < 0 || i >= nsh) return NULL;
    uint32_t n = u(sh[i].src - 4); char *b = n < 65536 ? malloc(n + 1) : NULL; if (!b) return NULL;
    if (vd_file.rd(vd_file.ctx, sh[i].src, b, n)) { free(b); return NULL; }
    b[n] = 0; return b;
}
uint32_t vd_sounds(mz_snd **out, int *ext, char name[64]) {
    uint32_t n = u(sond + 8); mz_snd *s = n && n <= 1024 ? calloc(n, sizeof *s) : NULL; *ext = -1; *out = s; if (!s) return 0;
    for (uint32_t i = 0; i < n; i++) {  /* nombre, tipo, extension, archivo, efectos, volumen, tono, grupo, indice en AUDO */
        uint32_t w[9]; if (vd_file.rd(vd_file.ctx, u(sond + 12 + 4 * i), w, 36)) continue;
        memcpy(&s[i].gain, &w[5], 4); memcpy(&s[i].pitch, &w[6], 4); if (!(s[i].pitch > 0)) s[i].pitch = 1;  /* en la tabla es 0: sin cambio */
        if (w[8] < vd_file.nsnd) { const vw_snd *q = &vd_file.snd[w[8]]; s[i].off = q->off; s[i].size = q->size; s[i].rate = q->rate; s[i].ch = q->ch; if (q->bits != 16) s[i].size = 0; }
        else { s[i].ogg = 1; s[i].rate = MZ_RATE; s[i].ch = 2; *ext = (int)i; str(w[3], name, 64); }
    }
    return n;
}
