/* Pintar un texto letra a letra, en C (llegaba con la aritmetica SSE imitada: unas 400 operaciones por letra).
   f_2ab5e60: una linea de texto; f_2a86e80: los 6 vertices de una letra (u, v, color, x, y, z).
   Solo el caso normal: letra de imagen, sin girar. Lo demas, y todo si algo no cuadra, va a la funcion original.
   Con -DVARIABLES_PRUEBA (PC) cada letra se compara con la original. */
#include "../x86rt.h"
#define ORIG(a) extern uint64_t orig_##a(uint32_t, uint32_t, uint32_t); extern uint64_t f_##a(uint32_t, uint32_t, uint32_t)
ORIG(2ab5e60); ORIG(2a86e80); ORIG(2ab6eb0); extern uint64_t f_2ab65a0(uint32_t, uint32_t, uint32_t), f_2ab9850(uint32_t, uint32_t, uint32_t), f_2bef024(uint32_t, uint32_t, uint32_t), f_2ab0490(uint32_t, uint32_t, uint32_t);
#define S16(a) ((int32_t)(int16_t)LD16(a))
typedef struct { uint32_t tex; float x[4], y[4], u0, v0, u1, v1; uint32_t c[4]; } letra;

/* busca una letra en su tipo (busqueda binaria; si no esta, el cuadro 0x25af). 0x90: letras de archivo .ttf, a la original */
static uint32_t busca(uint32_t esp, uint32_t f, uint32_t ch) {
    if (!LD32(f + 0x90u)) for (int k = 0; k < 2; k++) {
        const uint32_t t = LD32(f + 0x48u); int32_t a = 0, b = (int32_t)LD32(f + 0x44u) - 1;
        while (a <= b) { const int32_t m = (b - a) / 2 + a; const uint32_t g = LD32(t + 4u * (uint32_t)m); const int32_t c = LD16(g); if (c == (int32_t)ch) return g; if ((int32_t)ch < c) b = m - 1; else a = m + 1; }
        if (ch == 0x25afu) return 0; ch = 0x25afu;
    }
    esp -= 8; ST32(esp + 4, ch); return (uint32_t)f_2ab65a0(esp, f, 0);
}
static void vert(uint32_t p, float u, float v, uint32_t c, float x, float y, uint32_t z) { STF(p, u); STF(p + 4, v); ST32(p + 8, c); STF(p + 12, x); STF(p + 16, y); ST32(p + 20, z); }
static void pinta(uint32_t esp, const letra *l) {
    const uint32_t z = LD32(D(0x31ad72cu)); esp -= 20; ST32(esp + 4, 4); ST32(esp + 8, l->tex); ST32(esp + 12, 0x18); ST32(esp + 16, 6);
    const uint32_t p = (uint32_t)f_2ab9850(esp, 0, 0);
    vert(p, l->u0, l->v0, l->c[0], l->x[0], l->y[0], z); vert(p + 24, l->u1, l->v0, l->c[1], l->x[1], l->y[1], z);
    vert(p + 48, l->u1, l->v1, l->c[2], l->x[2], l->y[2], z); vert(p + 72, l->u1, l->v1, l->c[2], l->x[2], l->y[2], z);
    vert(p + 96, l->u0, l->v1, l->c[3], l->x[3], l->y[3], z); vert(p + 120, l->u0, l->v0, l->c[0], l->x[0], l->y[0], z);
}
#ifdef VARIABLES_PRUEBA
void h2_log(const char *f, ...); static letra le_l[1024]; static int le_n, le_i, le_mira; static uint32_t le_si, le_no, le_casi;
/* la original del PC redondea con la FPU x87: se admite una milesima de pixel (y de textura, una millonesima) */
static int casi(const letra *a, const letra *b) {
    if (a->tex != b->tex || memcmp(a->c, b->c, 16)) return 0;
    for (int i = 0; i < 4; i++) if (!(__builtin_fabsf(a->x[i] - b->x[i]) < 1e-3f && __builtin_fabsf(a->y[i] - b->y[i]) < 1e-3f)) return 0;
    return __builtin_fabsf(a->u0 - b->u0) < 1e-6f && __builtin_fabsf(a->v0 - b->v0) < 1e-6f && __builtin_fabsf(a->u1 - b->u1) < 1e-6f && __builtin_fabsf(a->v1 - b->v1) < 1e-6f;
}
#define EMITE(l) (le_n < 1024 ? (void)(le_l[le_n++] = (l)) : (void)0)
#else
#define EMITE(l) pinta(esp, &(l))
#endif
static void lee(letra *l, uint32_t a) {
    l->tex = LD32(a); for (uint32_t i = 0; i < 4; i++) { l->x[i] = LDF(a + 4 + 8 * i); l->y[i] = LDF(a + 8 + 8 * i); l->c[i] = LD32(a + 52 + 4 * i); }
    l->u0 = LDF(a + 36); l->v0 = LDF(a + 40); l->u1 = LDF(a + 44); l->v1 = LDF(a + 48);
}
uint64_t f_2a86e80(uint32_t esp, uint32_t ecx, uint32_t edx) {
    (void)ecx; (void)edx; letra l; lee(&l, esp + 4); const uint32_t ret = LD32(esp);
#ifdef VARIABLES_PRUEBA
    if (le_mira) {
        if (le_i < le_n && !memcmp(&l, &le_l[le_i], sizeof l)) le_si++; else if (le_i < le_n && casi(&l, &le_l[le_i])) le_casi++;
        else if (le_no++ < 12) { const letra *q = &le_l[le_i < 1024 ? le_i : 0]; h2_log("letras: %d de %d distinta: x %g %g y %g %g u %g %g v %g %g c %x %x tex %x %x\n", le_i, le_n, l.x[0], q->x[0], l.y[2], q->y[2], l.u0, q->u0, l.v1, q->v1, (unsigned)l.c[1], (unsigned)q->c[1], (unsigned)l.tex, (unsigned)q->tex); }
        le_i++; if ((le_si + le_no + le_casi) % 50000 == 0) h2_log("letras: %u iguales, %u con otro redondeo, %u distintas\n", (unsigned)le_si, (unsigned)le_casi, (unsigned)le_no);
    }
#endif
    pinta(esp, &l); (void)ret; g_esp = esp + 4u; return 1;
}
static uint32_t ancho(uint32_t esp, uint32_t f, uint32_t s) {
    int32_t w = 0; uint32_t c; const float k = LDF(f + 0x4cu);
    if (s) for (; (c = LD32(s)); s += 4) { const uint32_t g = busca(esp, f, c); volatile float a = (float)(g ? S16(g + 0xa) : 0) * k; a = a + (float)w; w = CVTT((double)a); }
    return (uint32_t)w;
}
uint64_t f_2ab6eb0(uint32_t esp, uint32_t ecx, uint32_t edx) {
    const uint32_t r = ancho(esp, ecx, LD32(esp + 4));
#ifdef VARIABLES_PRUEBA
    { static int n; const uint32_t o = (uint32_t)orig_2ab6eb0(esp, ecx, edx); if (o != r && n++ < 9) h2_log("letras: ancho %u y %u\n", (unsigned)o, (unsigned)r); }
#endif
    (void)edx; g_esp = esp + 8u; return r;
}
static uint32_t mezcla(uint32_t esp, uint32_t a, uint32_t b, float t) { if (a == b && t >= 0.0f && t <= 1.0f) return a & 0xffffffu; esp -= 16; ST32(esp + 4, a); ST32(esp + 8, b); STF(esp + 12, t); return (uint32_t)f_2ab0490(esp, 0, 0); }

static int linea(uint32_t esp, uint32_t f) {
    const uint32_t s = LD32(esp + 12), c1 = LD32(esp + 32 - 4), c2 = LD32(esp + 32), c3 = LD32(esp + 36), c4 = LD32(esp + 40), pag = LD32(f + 0x40u);
    if ((int32_t)LD32(f + 0x24u) >= 0 || !pag || (LD32(esp + 24) << 1) || LD8(D(0x31c1fa0u))) return 0;
    const int32_t nt = S16(pag + 0x14u); if (nt < 0 || nt >= (int32_t)LD32(D(0x31af4ccu))) return 0;
    const uint32_t te = LD32(LD32(D(0x31af4c8u)) + 4u * (uint32_t)nt); if (!LD8(te + 0x10u)) return 0;
    const float xs = LDF(esp + 16), ys = LDF(esp + 20), k = LDF(f + 0x4cu), su = LDF(te + 8), sv = LDF(te + 12);
    const float px = (float)S16(pag + 8), py = (float)S16(pag + 0xa), pw = (float)S16(pag + 0xc), ph = (float)S16(pag + 0xe), pu = (float)S16(pag), pv = (float)S16(pag + 2);
    const float mas = LDF(D(0x2c5a8a0u)), menos = LDF(D(0x2c5a89cu));
    float al = LDF(esp + 44) * 255.0f; al = al < 0.0f ? 0.0f : al > 255.0f ? 255.0f : al;
    esp -= 12; STD(esp + 4, (double)al); const uint32_t A = (uint32_t)f_2bef024(esp, 0, 0) << 24; esp += 12;
    float x = LDF(esp + 4), y = LDF(esp + 8), acc = 0.0f; const float tot = (float)(int32_t)ancho(esp, f, s);
    x = x - 0.0f * ys * (float)(int32_t)LD32(f + 0xcu); y = y - ys * (float)(int32_t)LD32(f + 0xcu);
    for (uint32_t i = 0, ch; (ch = LD32(s + 4 * i)); i++) {
        const uint32_t g = busca(esp, f, ch); if (!g) continue;
        const float adv = (float)S16(g + 0xa), t = acc / tot, fin = adv * k + acc, t2 = fin / tot;
        letra l; l.tex = LD32(te);
        l.c[0] = mezcla(esp, c1, c2, t) & 0xffffffu; l.c[1] = mezcla(esp, c1, c2, t2) & 0xffffffu; l.c[2] = mezcla(esp, c4, c3, t2) & 0xffffffu; l.c[3] = mezcla(esp, c4, c3, t) & 0xffffffu;
        for (int j = 0; j < 4; j++) l.c[j] |= A;
        float sx = (float)S16(g + 2) - menos, sy = (float)S16(g + 4) - menos, w = (float)S16(g + 6) + mas, h = (float)S16(g + 8) + mas;
        float gx = (float)(S16(g + 0xc) - 1) * xs + x, gy = y - (float)(S16(g + 0xc) - 1) * 0.0f * xs;
        if (px > sx) { const float d = px - sx; sx = 0.0f; w = w - d; gx = (float)CVTT((double)(d * xs)) + gx; gy = gy - (float)CVTT((double)(d * 0.0f * ys)); } else sx = sx - px;
        if (py > sy) { const float d = py - sy; sy = 0.0f; gx = gx + (float)CVTT((double)(d * 0.0f * xs)); gy = gy + (float)CVTT((double)(d * ys)); h = h - d; } else sy = sy - py;
        w = pw < w ? pw : w; h = ph < h ? ph : h;
        const float W = w * xs + 0.0f, H = h * ys + 0.0f, x2 = W + (gx + 0.0f), y2 = H + gy, u = pu + sx, v = pv + sy;
        gx = gx + 0.0f; gy = gy + 0.0f;
        l.x[0] = l.x[3] = gx; l.x[1] = l.x[2] = x2; l.y[0] = l.y[1] = gy; l.y[2] = l.y[3] = y2;
        l.u0 = su * u; l.v0 = sv * v; l.u1 = (u + w) * su; l.v1 = (v + h) * sv; EMITE(l);
        x = adv * xs + x; y = y - adv * 0.0f * xs; acc = fin;
    }
    return 1;
}
uint64_t f_2ab5e60(uint32_t esp, uint32_t ecx, uint32_t edx) {
#ifdef VARIABLES_PRUEBA
    le_n = le_i = 0; le_mira = linea(esp, ecx); const uint64_t r = orig_2ab5e60(esp, ecx, edx);
    if (le_mira && le_i != le_n && le_no++ < 12) h2_log("letras: %d pintadas, %d pensadas\n", le_i, le_n);
    le_mira = 0; return r;
#else
    if (!linea(esp, ecx)) return orig_2ab5e60(esp, ecx, edx);
    g_esp = esp + 48u; return 0;
#endif
}
