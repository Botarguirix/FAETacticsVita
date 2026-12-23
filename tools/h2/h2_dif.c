/* Arnes: que variables cambia el terreno en sus tres Step y cuales vuelve a dejar otro como estaban antes del paso siguiente
   (H2_DIF=1, con H2_ATAJOS=0). Mira las variables recordadas en vc: las que han usado los guiones. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "../comun/varcache.h"
void h2_log(const char *f, ...); uint32_t var_hueco(uint32_t self, uint32_t id);
typedef struct { uint32_t self, id, k; uint64_t v; } fo;
static fo a[VC_N], b[VC_N]; static struct { uint32_t self, id, n, m; } vis[400]; static int nvis, on = -1; static uint32_t pasos, total;
static void foto(fo *f) {
    for (uint32_t i = 0; i < VC_N; i++) { const vc_e *e = &vc[i]; f[i].self = 0; if (e->self && e->gen == vc_gen) { f[i].self = e->self; f[i].id = e->id; f[i].k = VC_KIND(e->p); f[i].v = LD64(e->p); } }
}
static int igual(const fo *x, const fo *y) { return x->k == y->k && (x->k ? (uint32_t)x->v == (uint32_t)y->v : x->v == y->v); }
static const char *nombre(uint32_t id) {
    for (uint32_t p = D(0x2c1e000u); p < D(0x31e0000u); p += 4) if (LD32(p + 4) == id) {
        const uint32_t s = LD32(p); if (s < D(0x2c1d000u) || s > D(0x31e0000u)) continue;
        const char *c = P(s); int n = 0; while (n < 60 && ((c[n] >= 'a' && c[n] <= 'z') || (c[n] >= 'A' && c[n] <= 'Z') || c[n] == '_' || (c[n] >= '0' && c[n] <= '9'))) n++;
        if (n > 1 && !c[n]) return c;
    }
    static int una; if (una++ < 2) for (uint32_t p = D(0x2c1e000u), q = 0; p < D(0x31e0000u) && q < 6; p += 4) if (LD32(p) == id) { q++; h2_log("dif: %x en %x: %x %x %x [] %x %x %x\n", id, p - g_delta, LD32(p - 12) - g_delta, LD32(p - 8) - g_delta, LD32(p - 4) - g_delta, LD32(p + 4) - g_delta, LD32(p + 8) - g_delta, LD32(p + 12) - g_delta); }
    return "?";
}
/* H2_VUELCA=fotograma[,fotograma...]: todos los numeros de todos los objetos (sueltos y en listas) en vuelca_<fotograma>.txt, para comparar dos partidas */
static void vuelca_uno(FILE *f, uint32_t ob, uint32_t cual, uint32_t o) {
    const uint32_t m = LD32(o + 0x2cu); if (!m) return;
    for (uint32_t i = 0; i < LD32(m); i++) { const uint32_t el = LD32(m + 0x10u) + i * 12u; if (!LD32(el + 8u)) continue; const uint32_t v = LD32(el), id = LD32(el + 4u); if (!v) continue;
        if (VC_KIND(v) == 0u) fprintf(f, "%u.%u.%x - - %g\n", (unsigned)ob, (unsigned)cual, (unsigned)id, LDD(v));
        else if (VC_KIND(v) == 2u && LD32(v)) { const uint32_t a = LD32(v); for (uint32_t r = 0; r < LD32(a + 0x10u); r++) { const uint32_t q = LD32(a + 4u) + r * 8u, l = LD32(q + 4u); for (uint32_t c = 0; l && c < LD32(q); c++) if (VC_KIND(l + c * 16u) == 0u) fprintf(f, "%u.%u.%x %u %u %g\n", (unsigned)ob, (unsigned)cual, (unsigned)id, (unsigned)r, (unsigned)c, LDD(l + c * 16u)); } } }
}
static void vuelca(void) {
    long h2_frame(void); const uint32_t fo_ = (uint32_t)h2_frame(); const char *e = getenv("H2_VUELCA"), *sal = getenv("H2_SALIDA"); int si = 0;
    for (; e && *e; e = strchr(e, ',') ? strchr(e, ',') + 1 : "") if ((uint32_t)atoi(e) == fo_) si = 1;
    if (!si || !sal) return;  /* H2_SALIDA hace falta: el arnes corre en la carpeta de Steam y ahi no se escribe nunca */
    char n[400]; snprintf(n, sizeof n, "%s/vuelca_%u.txt", sal, (unsigned)fo_); FILE *f = fopen(n, "w"); if (!f) return;
    const uint32_t t = LD32(D(0x2f900b4u));
    for (uint32_t b = 0; b <= LD32(t + 4u); b++) for (uint32_t x = LD32(LD32(t) + b * 8u); x; x = LD32(x + 4u)) { const uint32_t ob = LD32(x + 0xcu); uint32_t cual = 0;
        for (uint32_t k = ob ? LD32(ob + 0x44u) : 0u; k; k = LD32(k)) { const uint32_t o = LD32(k + 8u); if (!o) break; vuelca_uno(f, LD32(x + 8u), cual++, o); } }
    fclose(f);
}
void dif_antes(uint32_t terreno) {
    if (on < 0) on = atoi(getenv("H2_DIF") ? getenv("H2_DIF") : "0");
    if (on != 1 || ++total < 700) return;
    static fo c[VC_N]; foto(c);
    if (pasos++) for (uint32_t i = 0; i < VC_N; i++) if (a[i].self && b[i].self == a[i].self && b[i].id == a[i].id && !igual(&a[i], &b[i])) {
        const int vuelve = c[i].self == a[i].self && c[i].id == a[i].id && !igual(&b[i], &c[i]); int j = 0;
        while (j < nvis && (vis[j].id != a[i].id || vis[j].self != a[i].self)) j++;
        if (j == nvis) { if (nvis == 400) continue; nvis++; vis[j].id = a[i].id; vis[j].self = a[i].self; vis[j].n = vis[j].m = 0; }
        vis[j].n++; vis[j].m += (uint32_t)vuelve;
        if ((vuelve && vis[j].m == 1) || (vuelve && vis[j].m == 200)) h2_log("dif: paso %u obj %x%s var %x %s: tipo %u, %g -> %g -> %g (%u veces, %u deshechas)\n", pasos, a[i].self, a[i].self == terreno ? " (terreno)" : "",
            a[i].id, nombre(a[i].id), b[i].k, *(double *)&a[i].v, *(double *)&b[i].v, *(double *)&c[i].v, vis[j].n, vis[j].m);
    }
    memcpy(a, c, sizeof a);
}
/* H2_DIF=2, con H2_ATAJOS=1: variables que alternan un paso si y otro no (donde: 0,1,2 antes de cada Step, 3 al acabar) */
void dif_alterna(int donde) {
    static fo h[4][3][VC_N]; static uint32_t n[4]; static struct { uint32_t self, id, donde, n; } r[600]; static int nr;
    if (on < 0) on = atoi(getenv("H2_DIF") ? getenv("H2_DIF") : "0");
    if (on != 2) return;
    if (n[donde]++ < 750) return;
    fo *c = h[donde][n[donde] % 3], *b1 = h[donde][(n[donde] + 2) % 3], *b2 = h[donde][(n[donde] + 1) % 3]; foto(c);
    if (n[donde] < 756) return;
    for (uint32_t i = 0; i < VC_N; i++) if (c[i].self && b1[i].self == c[i].self && b1[i].id == c[i].id && b2[i].self == c[i].self && b2[i].id == c[i].id && igual(&c[i], &b2[i]) && !igual(&c[i], &b1[i])) {
        int j = 0; while (j < nr && (r[j].id != c[i].id || r[j].self != c[i].self || r[j].donde != (uint32_t)donde)) j++;
        if (j == nr) { if (nr == 600) continue; nr++; r[j].id = c[i].id; r[j].self = c[i].self; r[j].donde = (uint32_t)donde; r[j].n = 0; }
        if (++r[j].n == 100) { extern int at_salta(void); h2_log("alterna(%d): obj %x var %x tipo %u: %g / %g, ahora salta %d\n", donde, c[i].self, c[i].id, c[i].k, *(double *)&c[i].v, *(double *)&b1[i].v, at_salta()); }
    }
}
/* H2_DIF=3: por evento, que variables cambia cada vez y cuales aparecen cambiadas por otro antes de la siguiente vez */
static const char *const EVN[8] = {"terreno1", "terreno0", "terreno2", "unidad0", "unidad2", "control0"};
static struct { uint32_t ev, self, id, k, cambia, fuera, vis; double d0, d1; uint64_t ult; int mismo; } ev3[6000]; static int nev3;
static uint32_t ev_n[8];
static int ev_busca(uint32_t ev, uint32_t self, uint32_t id) {
    static int cab[4096], sig[6000]; static int ini; if (!ini) { ini = 1; memset(cab, -1, sizeof cab); }
    const uint32_t h = (ev * 77u + self * 31u + id * 2654435761u) >> 20; int j = cab[h];
    while (j >= 0 && (ev3[j].ev != ev || ev3[j].self != self || ev3[j].id != id)) j = sig[j];
    if (j < 0 && nev3 < 6000) { j = nev3++; memset(&ev3[j], 0, sizeof ev3[j]); ev3[j].ev = ev; ev3[j].self = self; ev3[j].id = id; sig[j] = cab[h]; cab[h] = j; }
    return j;
}
void dif_evento(int ev, uint32_t self, int fin) {
    static fo p[VC_N], q[VC_N];
    if (on < 0) on = atoi(getenv("H2_DIF") ? getenv("H2_DIF") : "0");
    if (on != 3) return;
    extern volatile uint32_t at_paso; static uint32_t ini; if (!ini) ini = 800; if (at_paso < ini || at_paso > ini + 300) {
        static int ya; if (at_paso > ini + 300 && !ya) { ya = 1; for (int j = 0; j < nev3; j++) h2_log("ev3 %s obj %x var %x %s tipo %u: cambia %u de %u, tocada fuera %u; ultimo %g -> %g\n", EVN[ev3[j].ev], ev3[j].self, ev3[j].id, nombre(ev3[j].id), ev3[j].k, ev3[j].cambia, ev_n[ev3[j].ev], ev3[j].fuera, ev3[j].d0, ev3[j].d1); }
        return;
    }
    if (!fin) { foto(p); ev_n[ev]++; for (int j = 0; j < nev3; j++) if (ev3[j].ev == (uint32_t)ev && ev3[j].vis) { const uint32_t r = var_hueco(ev3[j].self, ev3[j].id); if (r && LD64(r) != ev3[j].ult) ev3[j].fuera++; } return; }
    foto(q);
    for (uint32_t i = 0; i < VC_N; i++) if (q[i].self && p[i].self == q[i].self && p[i].id == q[i].id && !igual(&p[i], &q[i])) {
        const int j = ev_busca((uint32_t)ev, q[i].self, q[i].id); if (j < 0) continue;
        ev3[j].cambia++; ev3[j].k = q[i].k; ev3[j].d0 = *(double *)&p[i].v; ev3[j].d1 = *(double *)&q[i].v; ev3[j].ult = q[i].v; ev3[j].vis = 1; (void)self;
    }
}
void dif_despues(void) { vuelca();  /* lo que vera el dibujo */ if (on == 1) foto(b); }
/* Lineas de GML por paso (work/h2/lineas: "guion:hueco ...", al construir): veces y tiempo de cada una entre dos pasos (H2_LN=desde:hasta) */
static struct { uint32_t n; uint64_t t; } ln[4][12000]; static uint64_t ln_t; static int ln_g = -1, ln_l, ln_on;
void ln_pasa(int g, unsigned l) {
    if (!ln_on) return;
    const uint64_t t = __builtin_ia32_rdtsc();
    if (ln_g >= 0) ln[ln_g][ln_l].t += t - ln_t;
    ln_g = g; ln_l = l < 12000 ? (int)l : 0; ln[g][ln_l].n++; ln_t = __builtin_ia32_rdtsc();
}
void ln_paso(uint32_t p) {
    static uint32_t a, b; if (!b) { const char *e = getenv("H2_LN"); b = 1; if (e) { a = (uint32_t)atoi(e); b = (uint32_t)atoi(strchr(e, ':') + 1); } }
    ln_g = -1; if (p == a && a) ln_on = 1;
    if (p == b && ln_on) { ln_on = 0; for (int g = 0; g < 4; g++) for (int i = 0; i < 12000; i++) if (ln[g][i].n) h2_log("ln %d %d %.2f %.3f\n", g, i, (double)ln[g][i].n / (b - a), (double)ln[g][i].t / (b - a) / 1000); }
}
