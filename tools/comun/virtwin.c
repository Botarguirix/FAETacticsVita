/* Ver virtwin.h */
#include <stdlib.h>
#include <string.h>
#include "virtwin.h"

static uint32_t rd32(vw_file *f, uint32_t o, int *e) { uint32_t v = 0; if (f->rd(f->ctx, o, &v, 4)) *e = 1; return v; }
static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

typedef struct { uint8_t *p; uint32_t n, cap; } buf;
static int put(buf *b, const void *s, uint32_t n) {
    if (b->n + n > b->cap) {
        uint32_t c = (b->n + n) * 2 + 4096; uint8_t *q = realloc(b->p, c); if (!q) return -1;
        b->p = q; b->cap = c;
    }
    if (s) memcpy(b->p + b->n, s, n); else memset(b->p + b->n, 0, n);
    b->n += n; return 0;
}
static int put32(buf *b, uint32_t v) { return put(b, &v, 4); }

static uint32_t crc(const uint8_t *p, uint32_t n) {
    uint32_t c = 0xFFFFFFFFu;
    while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1))); }
    return ~c;
}
static int pchunk(buf *b, const char *k, const uint8_t *d, uint32_t n) {
    uint8_t h[4] = {n >> 24, n >> 16, n >> 8, n}; uint32_t at = b->n + 4; int e = put(b, h, 4) | put(b, k, 4) | put(b, d, n);
    if (e) return e;
    uint32_t c = crc(b->p + at, n + 4); uint8_t t[4] = {c >> 24, c >> 16, c >> 8, c}; return put(b, t, 4);
}
/* PNG de mentira: la cabecera lleva el tamano de verdad (de el salen las coordenadas de los sprites) y los datos, solo
   la marca 5A C3 y el numero de pagina. Descomprimirlo de verdad pediria hasta 256 MiB: la capa nativa sustituye esa
   funcion del motor y la grafica reconoce la marca. */
static int tiny_png(buf *b, uint32_t page, uint32_t w, uint32_t h) {
    static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
    uint8_t ih[13] = {w >> 24, w >> 16, w >> 8, w, h >> 24, h >> 16, h >> 8, h, 8, 6, 0, 0, 0}, mk[4] = {0x5A, 0xC3, (uint8_t)page, 255};
    return put(b, sig, 8) | pchunk(b, "IHDR", ih, 13) | pchunk(b, "IDAT", mk, 4) | pchunk(b, "IEND", NULL, 0);
}

int vw_open(vw_file *f, vw_read_fn rd, void *ctx, uint32_t real_size, int opt_tex) {
    memset(f, 0, sizeof *f); f->rd = rd; f->ctx = ctx; f->real_size = real_size;
    int e = 0; uint32_t txtr = 0, audo = 0, last = 0;
    if (rd32(f, 0, &e) != 0x4D524F46u || e || rd32(f, 4, &e) + 8 != real_size) return -1;  /* FORM */
    for (uint32_t p = 8; p + 8 <= real_size && !e;) {
        uint32_t k = rd32(f, p, &e); last = p;
        if (k == 0x52545854u) txtr = p; else if (k == 0x4F445541u) audo = p;
        p += 8 + rd32(f, p + 4, &e);
    }
    if (e || !txtr || !audo || last != audo || txtr + 8 + rd32(f, txtr + 4, &e) != audo) return -2;  /* los dos ultimos */
    /* paginas: entradas de 12 bytes con el desplazamiento del PNG en la ultima palabra (bytecode 17) */
    f->npag = rd32(f, txtr + 8, &e); f->nsnd = rd32(f, audo + 8, &e);
    if (e || !f->npag || f->npag > 255 || f->nsnd > 4096) return -3;
    f->pag = calloc(f->npag, sizeof *f->pag); f->snd = calloc(f->nsnd, sizeof *f->snd);
    f->patch = calloc(f->npag + 2, sizeof *f->patch);
    if (!f->pag || !f->snd || !f->patch) return -4;
    for (uint32_t i = 0; i < f->npag; i++) {
        uint32_t ent = rd32(f, txtr + 12 + 4 * i, &e), o = rd32(f, ent + 8, &e), o1 = rd32(f, ent + 4, &e); uint8_t h[24]; uint32_t slot = ent + 8;
        if (e || o >= audo || rd(ctx, o, h, 24) || be32(h) != 0x89504E47u) { o = o1; slot = ent + 4; if (o >= audo || rd(ctx, o, h, 24) || be32(h) != 0x89504E47u) return -5; }
        f->pag[i].off = o; f->pag[i].w = be32(h + 16); f->pag[i].h = be32(h + 20); f->patch[i].at = slot;
    }
    for (uint32_t i = 0; i < f->npag; i++) f->pag[i].size = (i + 1 < f->npag ? f->pag[i + 1].off : audo) - f->pag[i].off;
    buf b = {0};
    if (opt_tex) {
        f->cut = f->pag[0].off;
        for (uint32_t i = 0; i < f->npag; i++) {
            if (put(&b, NULL, (0u - (f->cut + b.n)) & 127u)) return -4;
            f->patch[i].v = f->cut + b.n; if (tiny_png(&b, i, f->pag[i].w, f->pag[i].h)) return -4;
        }
        if (put(&b, NULL, (0u - (f->cut + b.n)) & 15u)) return -4;
        f->npatch = f->npag; f->patch[f->npatch].at = txtr + 4; f->patch[f->npatch++].v = f->cut + b.n - txtr - 8;
    } else f->cut = audo;
    /* AUDO: mismo indice, cada WAV con 16 bloques de silencio */
    uint32_t a2 = b.n, base = f->cut;
    if (put32(&b, 0x4F445541u) | put32(&b, 0) | put32(&b, f->nsnd) | put(&b, NULL, 4 * f->nsnd)) return -4;
    for (uint32_t i = 0; i < f->nsnd; i++) {
        uint32_t p = rd32(f, audo + 12 + 4 * i, &e), n = rd32(f, p, &e), q = p + 4 + 12, end = p + 4 + n; uint8_t fmt[16] = {0}; int ok = 0;
        while (q + 8 <= end && !e) {
            uint32_t k = rd32(f, q, &e), m = rd32(f, q + 4, &e);
            if (k == 0x20746D66u) { if (m < 16 || rd(ctx, q + 8, fmt, 16)) return -6; }
            if (k == 0x61746164u) { f->snd[i].off = q + 8; f->snd[i].size = m > end - q - 8 ? end - q - 8 : m; ok = 1; break; }
            q += 8 + m + (m & 1);
        }
        if (!ok || e) return -6;
        uint16_t al; memcpy(&f->snd[i].ch, fmt + 2, 2); memcpy(&f->snd[i].rate, fmt + 4, 4); memcpy(&al, fmt + 12, 2); memcpy(&f->snd[i].bits, fmt + 14, 2);
        uint32_t d = 16u * al;
        if (put(&b, NULL, (0u - (base + b.n)) & 3u)) return -4;
        uint32_t at = base + b.n; memcpy(b.p + a2 + 12 + 4 * i, &at, 4);
        if (put32(&b, 44 + d) | put(&b, "RIFF", 4) | put32(&b, 36 + d) | put(&b, "WAVEfmt ", 8) | put32(&b, 16) | put(&b, fmt, 16) |
            put(&b, "data", 4) | put32(&b, d) | put(&b, NULL, d)) return -4;
    }
    if (put(&b, NULL, (0u - (base + b.n)) & 3u)) return -4;
    uint32_t sz = b.n - a2 - 8; memcpy(b.p + a2 + 4, &sz, 4);
    f->tail = b.p; f->ntail = b.n; f->size = f->cut + b.n;
    f->patch[f->npatch].at = 4; f->patch[f->npatch++].v = f->size - 8;
    return e ? -7 : 0;
}

int vw_read(vw_file *f, uint32_t off, void *dst, uint32_t n) {
    if (off >= f->size) return 0;
    if (n > f->size - off) n = f->size - off;
    uint32_t a = off < f->cut ? (n < f->cut - off ? n : f->cut - off) : 0;
    if (a) {
        if (f->rd(f->ctx, off, dst, a)) return -1;
        for (uint32_t i = 0; i < f->npatch; i++) for (int k = 0; k < 4; k++) {
            uint32_t p = f->patch[i].at + (uint32_t)k;
            if (p >= off && p < off + a) ((uint8_t *)dst)[p - off] = (uint8_t)(f->patch[i].v >> (8 * k));
        }
    }
    if (n > a) memcpy((uint8_t *)dst + a, f->tail + (off + a - f->cut), n - a);
    return (int)n;
}
void vw_close(vw_file *f) { free(f->tail); free(f->pag); free(f->snd); free(f->patch); memset(f, 0, sizeof *f); }
