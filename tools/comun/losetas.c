/* Ver losetas.h */
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "losetas.h"

/* LZ4 (formato de bloque) sencillo, de una pasada */
static uint32_t lz4(const uint8_t *s, uint32_t n, uint8_t *out, uint32_t *tab) {
    uint8_t *d = out; uint32_t i = 0, a = 0; memset(tab, 0xFF, 4u << 14);
    while (n > 16 && i < n - 12) {
        uint32_t v; memcpy(&v, s + i, 4); uint32_t h = v * 2654435761u >> 18, p = tab[h], w = ~v; tab[h] = i;
        if (p != ~0u && i - p < 65536) memcpy(&w, s + p, 4);
        if (w != v) { i += 1 + ((i - a) >> 6); continue; }
        uint32_t m = 4; while (i + m < n - 5 && s[p + m] == s[i + m]) m++;
        uint32_t l = i - a, k = m - 4; uint8_t *t = d++;
        *t = (uint8_t)((l < 15 ? l : 15) << 4 | (k < 15 ? k : 15));
        if (l >= 15) { uint32_t r = l - 15; for (; r >= 255; r -= 255) *d++ = 255; *d++ = (uint8_t)r; }
        memcpy(d, s + a, l); d += l; *d++ = (uint8_t)(i - p); *d++ = (uint8_t)((i - p) >> 8);
        if (k >= 15) { uint32_t r = k - 15; for (; r >= 255; r -= 255) *d++ = 255; *d++ = (uint8_t)r; }
        i += m; a = i;
    }
    uint32_t l = n - a; *d++ = (uint8_t)((l < 15 ? l : 15) << 4);
    if (l >= 15) { uint32_t r = l - 15; for (; r >= 255; r -= 255) *d++ = 255; *d++ = (uint8_t)r; }
    memcpy(d, s + a, l); return (uint32_t)(d + l - out);
}
uint32_t lt_unlz4(const uint8_t *s, uint32_t n, uint8_t *out, uint32_t cap) {
    const uint8_t *e = s + n; uint8_t *d = out, *de = out + cap;
    while (s < e) {
        uint32_t tk = *s++, l = tk >> 4, m = tk & 15, b;
        if (l == 15) do { if (s >= e) return 0; b = *s++; l += b; } while (b == 255);
        if (l > (uint32_t)(e - s) || l > (uint32_t)(de - d)) return 0;
        memcpy(d, s, l); d += l; s += l;
        if (s >= e) break;
        if (e - s < 2) return 0;
        uint32_t o = s[0] | (uint32_t)s[1] << 8; s += 2;
        if (m == 15) do { if (s >= e) return 0; b = *s++; m += b; } while (b == 255);
        m += 4;
        if (!o || o > (uint32_t)(d - out) || m > (uint32_t)(de - d)) return 0;
        if (o == 1) { memset(d, d[-1], m); d += m; }
        else while (m) { uint32_t k = m < o ? m : o; memcpy(d, d - o, k); d += k; m -= k; if (o < 4096) o += k; }
    }
    return (uint32_t)(d - out);
}

/* PNG RGBA de 8 bits, leido por filas del original */
typedef struct { vw_file *v; uint32_t pos, end, left; z_stream z; uint8_t in[32768]; } png;
static uint32_t be(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static int png_open(png *g, vw_file *v, const vw_pag *p) {
    uint8_t h[33]; memset(g, 0, sizeof *g); g->v = v; g->pos = p->off + 33; g->end = p->off + p->size;
    if (v->rd(v->ctx, p->off, h, 33) || h[24] != 8 || h[25] != 6 || h[28]) return -1;
    return inflateInit(&g->z) == Z_OK ? 0 : -1;
}
static int png_fill(png *g) {
    while (!g->left) {  /* siguiente IDAT; 4 de CRC tras el anterior ya saltados */
        uint8_t h[8]; if (g->pos + 8 > g->end || g->v->rd(g->v->ctx, g->pos, h, 8)) return -1;
        uint32_t n = be(h); g->pos += 8; if (!memcmp(h + 4, "IEND", 4)) return -1;
        if (!memcmp(h + 4, "IDAT", 4)) g->left = n; else g->pos += n + 4;
    }
    uint32_t n = g->left < sizeof g->in ? g->left : sizeof g->in;
    if (g->v->rd(g->v->ctx, g->pos, g->in, n)) return -1;
    g->pos += n; g->left -= n; if (!g->left) g->pos += 4;
    g->z.next_in = g->in; g->z.avail_in = n; return 0;
}
static int png_row(png *g, uint8_t *raw, const uint8_t *up, uint8_t *o, uint32_t nb) {
    g->z.next_out = raw; g->z.avail_out = nb + 1;
    while (g->z.avail_out) {
        if (!g->z.avail_in && png_fill(g)) return -1;
        int r = inflate(&g->z, Z_NO_FLUSH); if (r == Z_STREAM_END ? g->z.avail_out != 0 : r != Z_OK) return -1;
    }
    const uint8_t *s = raw + 1; uint32_t i;
    switch (raw[0]) {
    case 0: memcpy(o, s, nb); break;
    case 1: memcpy(o, s, 4); for (i = 4; i < nb; i++) o[i] = (uint8_t)(s[i] + o[i - 4]); break;
    case 2: for (i = 0; i < nb; i++) o[i] = (uint8_t)(s[i] + up[i]); break;
    case 3: for (i = 0; i < 4; i++) o[i] = (uint8_t)(s[i] + up[i] / 2); for (; i < nb; i++) o[i] = (uint8_t)(s[i] + (o[i - 4] + up[i]) / 2); break;
    case 4: for (i = 0; i < 4; i++) o[i] = (uint8_t)(s[i] + up[i]);
        for (; i < nb; i++) { int a = o[i - 4], b = up[i], c = up[i - 4], pa = abs(b - c), pb = abs(a - c), pc = abs(a + b - 2 * c);
            o[i] = (uint8_t)(s[i] + (pa <= pb && pa <= pc ? a : pb <= pc ? b : c)); } break;
    default: return -1;
    }
    return 0;
}

static int p8(const uint32_t *px, uint8_t *o) {  /* 1 si cabe en 256 colores: paleta en orden de aparicion e indices */
    uint32_t pal[256], key[1024], n = 0; int16_t val[1024]; memset(val, 0xFF, sizeof val); memset(pal, 0, sizeof pal);
    uint32_t last = ~px[0]; uint8_t li = 0; uint8_t *q = o + 1024;
    for (uint32_t i = 0; i < LT_S * LT_S; i++) {
        uint32_t c = px[i];
        if (c != last) {
            uint32_t h = c * 2654435761u >> 22; while (val[h] >= 0 && key[h] != c) h = (h + 1) & 1023;
            if (val[h] < 0) { if (n == 256) return 0; key[h] = c; val[h] = (int16_t)n; pal[n++] = c; }
            last = c; li = (uint8_t)val[h];
        }
        q[i] = li;
    }
    memcpy(o, pal, 1024); return 1;
}

int lt_build(vw_file *v, FILE *out, lt_prog prog, void *ctx) {
    lt_head hd = {LT_MAGIC, v->npag, 0, v->real_size}; uint32_t maxw = 0, total = 0, done = 0; int err = -1;
    lt_page *pg = calloc(v->npag, sizeof *pg);
    for (uint32_t i = 0; pg && i < v->npag; i++) {
        pg[i].w = v->pag[i].w; pg[i].h = v->pag[i].h; pg[i].cols = (pg[i].w + LT_P - 1) / LT_P; pg[i].rows = (pg[i].h + LT_P - 1) / LT_P;
        pg[i].first = hd.ntile; hd.ntile += pg[i].cols * pg[i].rows; total += pg[i].h; if (pg[i].w > maxw) maxw = pg[i].w;
    }
    lt_tile *ti = calloc(hd.ntile, sizeof *ti); png *g = malloc(sizeof *g);
    uint8_t *band = malloc((size_t)maxw * 4 * LT_S), *raw = malloc(maxw * 4 + 1), *zero = calloc(maxw, 4);  /* 16 MiB para 8192 de ancho */
    uint32_t *t = malloc(4 * LT_S * LT_S), *tab = malloc(4u << 14); uint8_t *r = malloc(1024 + LT_S * LT_S), *z = malloc(4 * LT_S * LT_S + 65536);
    lt_head none = {0, 0, 0, 0}; uint32_t at = sizeof hd + v->npag * sizeof *pg + hd.ntile * sizeof *ti;
    if (!pg || !ti || !g || !band || !raw || !zero || !t || !tab || !r || !z) goto fin;
    if (fwrite(&none, sizeof none, 1, out) != 1 || fseek(out, (long)at, SEEK_SET)) goto fin;
    for (uint32_t i = 0; i < v->npag; i++) {
        const lt_page *p = &pg[i]; uint32_t nb = p->w * 4, have = 0;  /* have: filas leidas; la fila y esta en band[y % LT_S] */
        if (png_open(g, v, &v->pag[i])) goto fin;
        for (uint32_t ty = 0; ty < p->rows; ty++) {
            int y0 = (int)(ty * LT_P) - LT_M; uint32_t need = (uint32_t)(y0 + LT_S); if (need > p->h) need = p->h;
            for (; have < need; have++) if (png_row(g, raw, have ? band + (size_t)((have - 1) % LT_S) * nb : zero, band + (size_t)(have % LT_S) * nb, nb)) { inflateEnd(&g->z); goto fin; }
            for (uint32_t tx = 0; tx < p->cols; tx++) {
                int x0 = (int)(tx * LT_P) - LT_M; uint32_t any = 0;
                for (int y = 0; y < LT_S; y++) {
                    int yy = y0 + y; yy = yy < 0 ? 0 : yy >= (int)p->h ? (int)p->h - 1 : yy;
                    const uint32_t *s = (const uint32_t *)(const void *)(band + (size_t)((uint32_t)yy % LT_S) * nb); uint32_t *o = t + y * LT_S;
                    int a = x0 < 0 ? -x0 : 0, b = (int)p->w - x0; if (b > LT_S) b = LT_S;
                    for (int x = 0; x < a; x++) o[x] = s[0];
                    memcpy(o + a, s + x0 + a, 4 * (size_t)(b - a));
                    for (int x = b; x < LT_S; x++) o[x] = s[p->w - 1];
                    for (int x = 0; x < LT_S; x++) any |= o[x];
                }
                lt_tile *k = &ti[p->first + ty * p->cols + tx]; if (!any) continue;
                k->fmt = p8(t, r) ? LT_P8 : LT_RGBA; k->off = at; k->n = lz4(k->fmt == LT_P8 ? r : (uint8_t *)t, LT_RAW(k->fmt), z, tab);
                if (fwrite(z, 1, k->n, out) != k->n) { inflateEnd(&g->z); goto fin; }
                at += k->n;
            }
            if (prog && prog(ctx, done + have, total)) { inflateEnd(&g->z); err = -2; goto fin; }
        }
        inflateEnd(&g->z); done += p->h;
    }
    if (fseek(out, (long)sizeof hd, SEEK_SET) || fwrite(pg, sizeof *pg, v->npag, out) != v->npag || fwrite(ti, sizeof *ti, hd.ntile, out) != hd.ntile || fflush(out) ||
        fseek(out, 0, SEEK_SET) || fwrite(&hd, sizeof hd, 1, out) != 1 || fflush(out)) goto fin;
    err = 0;
fin:
    free(pg); free(ti); free(g); free(band); free(raw); free(zero); free(t); free(tab); free(r); free(z); return err;
}
