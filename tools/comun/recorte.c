/* Ver recorte.h */
#include <math.h>
#include "losetas.h"
#include "recorte.h"
static rc_vtx mid(const rc_vtx *a, const rc_vtx *b, float k) {
    rc_vtx r = *a; for (int i = 0; i < 3; i++) r.p[i] = a->p[i] + (b->p[i] - a->p[i]) * k;
    for (int i = 0; i < 2; i++) r.t[i] = a->t[i] + (b->t[i] - a->t[i]) * k;
    if (a->c != b->c) { r.c = 0; for (int s = 0; s < 32; s += 8) { float x = (float)(a->c >> s & 255), y = (float)(b->c >> s & 255); r.c |= (uint32_t)(x + (y - x) * k + 0.5f) << s; } }
    return r;
}
/* corta el poligono por t[ax] >= v (s = 1) o <= v (s = -1). La cuenta de cada cruce va siempre del vertice menor al mayor, para que
   las dos losetas vecinas den el mismo punto y no quede rendija */
static int clip(const rc_vtx *in, int n, int ax, float v, float s, rc_vtx *out) {
    int m = 0;
    for (int i = 0; i < n; i++) {
        const rc_vtx *a = &in[i], *b = &in[(i + 1) % n]; float da = (a->t[ax] - v) * s, db = (b->t[ax] - v) * s;
        if (da >= 0) out[m++] = *a;
        if ((da > 0 && db < 0) || (da < 0 && db > 0)) { const rc_vtx *l = a->t[ax] < b->t[ax] ? a : b, *g = l == a ? b : a; out[m] = mid(l, g, (v - l->t[ax]) / (g->t[ax] - l->t[ax])); out[m++].t[ax] = v; }
    }
    return m;
}
int rc_cut(const rc_vtx *in, int n, uint32_t w, uint32_t h, uint32_t cols, uint32_t rows, float pad, float atlas, rc_slot f, void *ctx, rc_vtx *out, int max) {
    const float W = (float)w, H = (float)h; int m = 0; uint32_t lt = ~0u; float lx = 0, ly = 0; int lok = 0;  /* ultima loseta */
#define SLOT(tile) do { if ((tile) != lt) { int ax_, ay_; lt = (tile); lok = f(ctx, lt, &ax_, &ay_); \
        if (lok) { lx = ((float)ax_ + LT_M - (float)(lt % cols * LT_P)) / atlas; ly = ((float)ay_ + LT_M - (float)(lt / cols * LT_P)) / atlas; } } } while (0)
    for (int i = 0; i + 2 < n; i += 3, in += 3) {
        float a[2], b[2];
        for (int k = 0; k < 2; k++) { a[k] = fminf(in[0].t[k], fminf(in[1].t[k], in[2].t[k])); b[k] = fmaxf(in[0].t[k], fmaxf(in[1].t[k], in[2].t[k])); }
        float x0 = a[0] * W - pad, x1 = b[0] * W + pad, y0 = a[1] * H - pad, y1 = b[1] * H + pad;
        /* los bordes de la pagina estan repetidos en el margen: mas alla, se recorta (igual que CLAMP) */
        if (!(x1 > -1e6f && x1 < 1e6f && y1 > -1e6f && y1 < 1e6f)) continue;
        int tx = (int)floorf((x0 + LT_M) / LT_P), ty = (int)floorf((y0 + LT_M) / LT_P);  /* la ultima que aun incluye la esquina */
        if (tx < 0) tx = 0; if (ty < 0) ty = 0; if (tx >= (int)cols) tx = (int)cols - 1; if (ty >= (int)rows) ty = (int)rows - 1;
        if (x0 >= (float)(tx * LT_P - LT_M) && x1 <= (float)(tx * LT_P + LT_P + LT_M) && y0 >= (float)(ty * LT_P - LT_M) && y1 <= (float)(ty * LT_P + LT_P + LT_M)) {
            SLOT((uint32_t)ty * cols + (uint32_t)tx); if (!lok) continue;
            if (m + 3 > max) return -1;
            for (int k = 0; k < 3; k++) { out[m] = in[k]; out[m].o[0] = lx; out[m++].o[1] = ly; }
            continue;
        }
        int cx0 = (int)floorf(a[0] * W / LT_P), cx1 = (int)floorf(b[0] * W / LT_P), cy0 = (int)floorf(a[1] * H / LT_P), cy1 = (int)floorf(b[1] * H / LT_P);
#define CL(v, hi) ((v) < 0 ? 0 : (v) > (int)(hi) - 1 ? (int)(hi) - 1 : (v))
        cx0 = CL(cx0, cols); cx1 = CL(cx1, cols); cy0 = CL(cy0, rows); cy1 = CL(cy1, rows);
        for (int y = cy0; y <= cy1; y++) for (int x = cx0; x <= cx1; x++) {
            rc_vtx A[10], B[10]; int k = 3; A[0] = in[0]; A[1] = in[1]; A[2] = in[2];
            if (x > cx0) { k = clip(A, k, 0, (float)(x * LT_P) / W, 1, B); for (int q = 0; q < k; q++) A[q] = B[q]; }
            if (k > 2 && x < cx1) { k = clip(A, k, 0, (float)((x + 1) * LT_P) / W, -1, B); for (int q = 0; q < k; q++) A[q] = B[q]; }
            if (k > 2 && y > cy0) { k = clip(A, k, 1, (float)(y * LT_P) / H, 1, B); for (int q = 0; q < k; q++) A[q] = B[q]; }
            if (k > 2 && y < cy1) { k = clip(A, k, 1, (float)((y + 1) * LT_P) / H, -1, B); for (int q = 0; q < k; q++) A[q] = B[q]; }
            if (k < 3) continue;
            SLOT((uint32_t)y * cols + (uint32_t)x); if (!lok) continue;
            if (m + 3 * (k - 2) > max) return -1;
            for (int q = 0; q < k; q++) { A[q].o[0] = lx; A[q].o[1] = ly; }
            for (int q = 2; q < k; q++) { out[m++] = A[0]; out[m++] = A[q - 1]; out[m++] = A[q]; }
        }
    }
    return m;
}
