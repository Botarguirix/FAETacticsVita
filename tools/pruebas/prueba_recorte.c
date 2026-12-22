/* Triangulos al azar: cada punto del triangulo original debe quedar cubierto una vez, con la misma posicion, color y pixel de la pagina */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "../comun/losetas.h"
#include "../comun/recorte.h"
static int slot(void *c, uint32_t t, int *x, int *y) { (void)c; *x = (int)(t * 7 % 16) * LT_S; *y = (int)(t * 3 % 16) * LT_S; return 1; }
static float R(float a, float b) { return a + (b - a) * (float)rand() / (float)RAND_MAX; }
static int bary(const rc_vtx *v, float x, float y, double *k) {
    double d = (double)(v[1].p[0] - v[0].p[0]) * (v[2].p[1] - v[0].p[1]) - (double)(v[2].p[0] - v[0].p[0]) * (v[1].p[1] - v[0].p[1]); if (fabs(d) < 1e-9) return 0;
    k[1] = ((double)(x - v[0].p[0]) * (v[2].p[1] - v[0].p[1]) - (double)(v[2].p[0] - v[0].p[0]) * (y - v[0].p[1])) / d; k[2] = ((double)(v[1].p[0] - v[0].p[0]) * (y - v[0].p[1]) - (double)(x - v[0].p[0]) * (v[1].p[1] - v[0].p[1])) / d; k[0] = 1 - k[1] - k[2];
    return k[0] >= 0 && k[1] >= 0 && k[2] >= 0;
}
int main(void) {
    static rc_vtx out[60000]; long bad = 0, pts = 0, whole = 0, cut = 0; const uint32_t W = 4096, H = 8192, cols = (W + LT_P - 1) / LT_P, rows = (H + LT_P - 1) / LT_P;
    for (int it = 0; it < 4000; it++) {
        rc_vtx v[3]; float s = it % 4 ? R(4, 250) : R(200, 1500), ox = R(0, (float)W - s), oy = R(0, (float)H - s), pad = (float)(it % 3 * 4);
        for (int i = 0; i < 3; i++) { v[i].p[0] = R(0, 1000); v[i].p[1] = R(0, 1000); v[i].p[2] = 0; v[i].c = 0x01010101u * (uint32_t)(rand() & 255); v[i].t[0] = (ox + R(0, s)) / (float)W; v[i].t[1] = (oy + R(0, s)) / (float)H; }
        int n = rc_cut(v, 3, W, H, cols, rows, pad, 4096, slot, NULL, out, 60000); if (n < 3) { bad++; continue; } if (n == 3) whole++; else cut++;
        for (int q = 0; q < 200; q++) {
            double a = R(0, 1), b = R(0, 1); if (a + b > 1) { a = 1 - a; b = 1 - b; } double c = 1 - a - b; double x = a * v[0].p[0] + b * v[1].p[0] + c * v[2].p[0], y = a * v[0].p[1] + b * v[1].p[1] + c * v[2].p[1];
            double u = (a * v[0].t[0] + b * v[1].t[0] + c * v[2].t[0]) * W, w = (a * v[0].t[1] + b * v[1].t[1] + c * v[2].t[1]) * H; int hit = 0, good = 0; pts++;
            for (int t = 0; t < n; t += 3) { double k[3]; if (!bary(out + t, (float)x, (float)y, k)) continue; hit++;
                double fx = 0, fy = 0; for (int i = 0; i < 3; i++) { fx += k[i] * ((double)out[t + i].t[0] * W + (double)out[t + i].o[0] * 4096); fy += k[i] * ((double)out[t + i].t[1] * H + (double)out[t + i].o[1] * 4096); }
                int sx = (int)(fx / LT_S), sy = (int)(fy / LT_S), found = 0; double lx = fx - sx * LT_S, ly = fy - sy * LT_S;
                for (uint32_t tl = 0; tl < cols * rows && !found; tl++) { int ax, ay; slot(NULL, tl, &ax, &ay); if (ax != sx * LT_S || ay != sy * LT_S) continue;
                    double px = tl % cols * (double)LT_P - LT_M + lx, py = tl / cols * (double)LT_P - LT_M + ly; if (fabs(px - u) < 0.6 && fabs(py - w) < 0.6 && lx >= pad - 0.6 && lx <= LT_S - pad + 0.6 && ly >= pad - 0.6 && ly <= LT_S - pad + 0.6) found = 1; }
                good += found; }
            if (!hit || !good) { double d = fmin(a, fmin(b, c)); if (d > 0.002) bad++; }  /* justo en el borde el redondeo puede dejarlo fuera */
        }
    }
    printf("%ld puntos, %ld triangulos enteros, %ld cortados, %ld fallos\n%s\n", pts, whole, cut, bad, bad ? "MAL" : "BIEN"); return bad != 0;
}
