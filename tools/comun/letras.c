/* Ver letras.h. Lector minimo de TrueType: cmap 4, loca/glyf (simples y compuestos), sin hinting; relleno por area cubierta. */
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "letras.h"
#define TAKE 32768
static uint8_t *T; static uint32_t nT, cmap, loca, glyf, locl, ngl;   /* el .ttf */
static le_raster R;
static float cap_u;                                                   /* alto de la H en unidades del .ttf */
static struct { uint32_t page, sx, sy, n; float em; uint8_t *g; } F[8]; static int nF, loaded;
static uint32_t B(uint32_t o) { return o < nT ? T[o] : 0; }
static uint32_t U(uint32_t o) { return B(o) << 8 | B(o + 1); }
static int I(uint32_t o) { return (int16_t)U(o); }
static uint32_t L(uint32_t o) { return U(o) << 16 | U(o + 2); }
static uint32_t table(const char *t) { for (uint32_t i = 0, n = U(4); i < n && i < 64; i++) if (12 + 16 * i + 16 <= nT && !memcmp(T + 12 + 16 * i, t, 4)) return L(20 + 16 * i); return 0; }
static uint32_t glyph(uint32_t c) {
    uint32_t s2 = U(cmap + 6), e = cmap + 14, s = e + s2 + 2, d = s + s2, r = d + s2;
    for (uint32_t i = 0; i < s2; i += 2) if (c <= U(e + i)) {
        uint32_t a = U(s + i), ro = U(r + i), g; if (c < a) return 0;
        if (!ro) return (c + U(d + i)) & 0xFFFF;
        g = U(r + i + ro + 2 * (c - a)); return g ? (g + U(d + i)) & 0xFFFF : 0;
    }
    return 0;
}
/* contornos en segmentos rectos */
static float (*sg)[4]; static int nsg;
static void seg(float x0, float y0, float x1, float y1) { if (nsg < TAKE) { sg[nsg][0] = x0; sg[nsg][1] = y0; sg[nsg][2] = x1; sg[nsg][3] = y1; nsg++; } }
static void quad(float x0, float y0, float cx, float cy, float x1, float y1) {
    float px = x0, py = y0; for (int i = 1; i <= 6; i++) { float t = i / 6.f, k = 1 - t, x = k * k * x0 + 2 * k * t * cx + t * t * x1, y = k * k * y0 + 2 * k * t * cy + t * t * y1; seg(px, py, x, y); px = x; py = y; }
}
static void outline(uint32_t g, const float m[6], int depth) {
    if (g >= ngl || depth > 5) return;
    uint32_t a = locl ? L(loca + 4 * g) : 2 * U(loca + 2 * g), b = locl ? L(loca + 4 * g + 4) : 2 * U(loca + 2 * g + 2); if (b <= a || glyf + b > nT) return;
    uint32_t o = glyf + a; int nc = I(o); o += 10;
    if (nc < 0) for (int k = 0; k < 512; k++) {
        uint32_t f = U(o), gi = U(o + 2); o += 4; float q[6] = {1, 0, 0, 1, 0, 0};
        if (f & 1) { if (f & 2) { q[4] = I(o); q[5] = I(o + 2); } o += 4; } else { if (f & 2) { q[4] = (int8_t)B(o); q[5] = (int8_t)B(o + 1); } o += 2; }
        if (f & 8) { q[0] = q[3] = I(o) / 16384.f; o += 2; } else if (f & 0x40) { q[0] = I(o) / 16384.f; q[3] = I(o + 2) / 16384.f; o += 4; }
        else if (f & 0x80) { for (int i = 0; i < 4; i++) q[i] = I(o + 2 * (uint32_t)i) / 16384.f; o += 8; }
        const float r[6] = {m[0] * q[0] + m[2] * q[1], m[1] * q[0] + m[3] * q[1], m[0] * q[2] + m[2] * q[3], m[1] * q[2] + m[3] * q[3], m[0] * q[4] + m[2] * q[5] + m[4], m[1] * q[4] + m[3] * q[5] + m[5]};
        outline(gi, r, depth + 1); if (!(f & 0x20)) return;
    }
    if (nc <= 0 || nc > 256) return;
    uint32_t ends = o, np = U(o + 2 * (uint32_t)nc - 2) + 1; o += 2 * (uint32_t)nc; o += 2 + U(o); if (np > 2048) return;
    static uint8_t fl[2048]; static float X[2048], Y[2048];
    for (uint32_t i = 0; i < np;) { uint8_t f = (uint8_t)B(o++); uint32_t r = f & 8 ? B(o++) : 0; do fl[i++] = f; while (r-- && i < np); }
    int v = 0; for (uint32_t i = 0; i < np; i++) { if (fl[i] & 2) { int d = (int)B(o++); v += fl[i] & 16 ? d : -d; } else if (!(fl[i] & 16)) { v += I(o); o += 2; } X[i] = (float)v; }
    v = 0; for (uint32_t i = 0; i < np; i++) { if (fl[i] & 4) { int d = (int)B(o++); v += fl[i] & 32 ? d : -d; } else if (!(fl[i] & 32)) { v += I(o); o += 2; } Y[i] = (float)v; }
    for (uint32_t i = 0; i < np; i++) { float x = X[i], y = Y[i]; X[i] = m[0] * x + m[2] * y + m[4]; Y[i] = m[1] * x + m[3] * y + m[5]; }
    for (uint32_t c = 0, s = 0; c < (uint32_t)nc; c++) {
        uint32_t e = U(ends + 2 * c); if (e >= np || e < s) return;
        uint32_t n = e - s + 1; if (n < 2) { s = e + 1; continue; }
        #define PT(i) (s + (i) % n)
        float sx, sy; uint32_t st = 0; while (st < n && !(fl[s + st] & 1)) st++;
        if (st == n) { st = 0; sx = (X[s] + X[e]) / 2; sy = (Y[s] + Y[e]) / 2; } else { sx = X[s + st]; sy = Y[s + st]; st++; }
        float cx = sx, cy = sy; const float x0 = sx, y0 = sy; uint32_t left = n - (fl[PT(st + n - 1)] & 1 ? 1 : 0);
        for (uint32_t i = 0; i < left; i++) {
            uint32_t p = PT(st + i); if (fl[p] & 1) { seg(cx, cy, X[p], Y[p]); cx = X[p]; cy = Y[p]; continue; }
            uint32_t q = PT(st + i + 1); float nx, ny; if (i + 1 >= left) { nx = x0; ny = y0; } else if (fl[q] & 1) { nx = X[q]; ny = Y[q]; i++; } else { nx = (X[p] + X[q]) / 2; ny = (Y[p] + Y[q]) / 2; }
            quad(cx, cy, X[p], Y[p], nx, ny); cx = nx; cy = ny;
        }
        if (cx != x0 || cy != y0) seg(cx, cy, x0, y0);
        s = e + 1;
    }
}
/* area con signo de un segmento en cada pixel (luego se suma por filas) */
static void cover(float *A, int w, int h, float x0, float y0, float x1, float y1) {
    if (y0 == y1) return;
    float dir = 1; if (y0 > y1) { float t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; dir = -1; }
    const float dx = (x1 - x0) / (y1 - y0); float x = x0; if (y0 < 0) { x -= y0 * dx; y0 = 0; }
    for (int y = (int)y0; y < h && y < (int)ceilf(y1); y++) {
        float *r = A + y * (w + 2), dy = fminf(y + 1.f, y1) - fmaxf((float)y, y0), xn = x + dx * dy, d = dy * dir, a = fminf(x, xn), b = fmaxf(x, xn); x = xn;
        a = fminf(fmaxf(a, 0), (float)w); b = fminf(fmaxf(b, 0), (float)w); int i = (int)a, j = (int)ceilf(b);
        if (j <= i + 1) { float m = (a + b) / 2 - i; r[i] += d * (1 - m); r[i + 1] += d * m; }
        else {
            float s = 1 / (b - a), f = a - i, a0 = .5f * s * (1 - f) * (1 - f), q = b - j + 1, am = .5f * s * q * q; r[i] += d * a0;
            if (j == i + 2) r[i + 1] += d * (1 - a0 - am);
            else { float a1 = s * (1.5f - f); r[i + 1] += d * (a1 - a0); for (int k = i + 2; k < j - 1; k++) r[k] += d * s; float a2 = a1 + (j - i - 3) * s; r[j - 1] += d * (1 - a2 - am); }
            r[j] += d * am;
        }
    }
}
static uint32_t r32(vw_file *v, uint32_t o) { uint32_t k = 0; v->rd(v->ctx, o, &k, 4); return k; }
static void load(vw_file *v) {  /* bloque FONT: letra, x, y, ancho, alto, avance, desplazamiento */
    loaded = 1; uint32_t p = 8; while (p + 8 < v->real_size && r32(v, p) != 0x544E4F46u) p += 8 + r32(v, p + 4);
    if (p + 8 >= v->real_size) return;
    uint32_t n = r32(v, p + 8);
    for (uint32_t i = 0; i < n && nF < 8; i++) {
        uint32_t h[12], q = r32(v, p + 12 + 4 * i); uint16_t t[11]; float em; if (v->rd(v->ctx, q, h, 48) || v->rd(v->ctx, h[7], t, 22)) continue;
        memcpy(&em, &h[2], 4); uint32_t a = r32(v, q + 48), k = h[11]; if (!k || k > 20000 || r32(v, q + 48 + 4 * (k - 1)) != a + 16 * (k - 1)) continue;
        uint8_t *g = malloc(16 * k); if (!g || v->rd(v->ctx, a, g, 16 * k)) { free(g); continue; }
        F[nF].page = t[10]; F[nF].sx = t[0]; F[nF].sy = t[1]; F[nF].n = k; F[nF].em = fabsf(em) * 4 / 3; F[nF].g = g; nF++;
    }
}
int le_set_raster(vw_file *v, le_raster r) {
    free(T); T = NULL; nT = 0; R = r; if (!r) return 0;
    if (!loaded) load(v);
    if (!nF) { R = NULL; return -2; }
    return 0;
}
int le_set(vw_file *v, uint8_t *ttf, uint32_t n) {
    free(T); T = NULL; nT = 0; R = NULL; if (!ttf) return 0;
    if (!loaded) load(v);
    if (!sg && !(sg = malloc(TAKE * sizeof *sg))) { free(ttf); return -1; }
    T = ttf; nT = n; loca = table("loca"); glyf = table("glyf"); uint32_t c = table("cmap"), hd = table("head"), mx = table("maxp"); locl = U(hd + 50); ngl = U(mx + 4); cmap = 0;
    for (uint32_t i = 0, k = U(c + 2); c && i < k; i++) { uint32_t s = c + L(c + 8 + 8 * i); if (U(c + 4 + 8 * i) != 1 && U(s) == 4) cmap = s; }
    if (loca && glyf && cmap && hd && nF) {
        static const float id[6] = {1, 0, 0, 1, 0, 0}; nsg = 0; outline(glyph('H'), id, 0); cap_u = 0; for (int i = 0; i < nsg; i++) cap_u = fmaxf(cap_u, sg[i][1]);
        if (cap_u > 1) return 0;
    }
    free(T); T = NULL; nT = 0; return -2;
}
int le_page(uint32_t page) { if (T || R) for (int i = 0; i < nF; i++) if (F[i].page == page) return 1; return 0; }
void le_tile(uint32_t page, int x0, int y0, uint32_t *px, uint32_t pitch, int side) {
    static float A[(128 + 2) * 96]; static const float id[6] = {1, 0, 0, 1, 0, 0};
    static uint8_t bm[128 * 96];
    if (T || R) for (int f = 0; f < nF; f++) if (F[f].page == page) for (uint32_t i = 0; i < F[f].n; i++) {
        uint16_t g[5]; memcpy(g, F[f].g + 16 * i, 10); int gx = (int)F[f].sx + g[1] - x0, gy = (int)F[f].sy + g[2] - y0, w = g[3], h = g[4];
        if (gx >= side || gy >= side || gx + w <= 0 || gy + h <= 0 || w > 128 || h > 96 || g[0] <= ' ') continue;
        if (R) {
            int bw = 0, bh = 0, top = 0; if (R(g[0], .733f * F[f].em, bm, 128, 96, &bw, &bh, &top) || bw <= 0 || bh <= 0 || bw > 128 || bh > 96) continue;
            const int dw = bw < w ? bw : w, ox = (w - dw) / 2, oy = (int)floorf(1.151f * F[f].em + .5f) - top;
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
                int X = gx + x, Y = gy + y; if (X < 0 || Y < 0 || X >= side || Y >= side) continue;
                uint32_t a = 0; int i = x - ox, j = y - oy; if (i >= 0 && i < dw && j >= 0 && j < bh) a = bm[j * 128 + i * bw / dw];
                px[(uint32_t)Y * pitch + (uint32_t)X] = 0xFFFFFFu | a << 24;
            }
            continue;
        }
        uint32_t k = glyph(g[0]); if (!k) continue;
        nsg = 0; outline(k, id, 0); if (!nsg) continue;
        float lo = 1e9f, hi = -1e9f; for (int s = 0; s < nsg; s++) { lo = fminf(lo, sg[s][0]); hi = fmaxf(hi, sg[s][0]); } if (hi <= lo) continue;
        /* Noto Serif: linea base a 1,151 y mayusculas de 0,733 veces el cuerpo */
        const float sy = .733f * F[f].em / cap_u, sx = fminf(sy, (float)w / (hi - lo)), ox = ((float)w - sx * (hi - lo)) / 2, base = floorf(1.151f * F[f].em + .5f);
        memset(A, 0, sizeof(float) * (size_t)(w + 2) * (size_t)h);
        for (int s = 0; s < nsg; s++) cover(A, w, h, (sg[s][0] - lo) * sx + ox, base - sg[s][1] * sy, (sg[s][2] - lo) * sx + ox, base - sg[s][3] * sy);
        for (int y = 0; y < h; y++) { float a = 0; for (int x = 0; x < w; x++) { a += A[y * (w + 2) + x]; int X = gx + x, Y = gy + y; if (X >= 0 && Y >= 0 && X < side && Y < side) px[(uint32_t)Y * pitch + (uint32_t)X] = 0xFFFFFFu | (uint32_t)(fminf(fabsf(a), 1) * 255 + .5f) << 24; } }
    }
}
