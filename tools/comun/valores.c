/* Copiar, asignar, soltar, restar y convertir valores de GML (16 bytes: dato, ?, tipo) en C directo. Solo los casos de
   todos los dias (numero, texto compartido, lista compartida, indefinido); lo demas sigue yendo a la funcion original.
   engine_over.sh las pone en lugar de las del juego. Con -DVARIABLES_PRUEBA cada resultado se compara con el original. */
#include "../x86rt.h"
extern uint32_t ca_graba; void ca_elem(uint32_t v, uint32_t i);  /* calma.c */
#define ORIG(a) extern uint64_t orig_##a(uint32_t, uint32_t, uint32_t)
ORIG(401070); ORIG(401570); ORIG(403700); ORIG(4091c0); ORIG(409070); ORIG(2998c70); ORIG(2997110);
uint64_t f_297a090(uint32_t, uint32_t, uint32_t), f_297b7d0(uint32_t, uint32_t, uint32_t), f_401070(uint32_t, uint32_t, uint32_t), f_4011d0(uint32_t, uint32_t, uint32_t);
#define KIND(v) (LD32((v) + 0xcu) & 0xffffffu)
#ifdef VARIABLES_PRUEBA
void h2_log(const char *f, ...); static uint32_t val_n, val_mal;
static void cuenta(int mal, const char *que) {
    if (mal && val_mal++ < 20) h2_log("valores: %s distinto\n", que);
    if (++val_n % 500000 == 0) h2_log("valores: %u comparados, %u distintos\n", (unsigned)val_n, (unsigned)val_mal);
}
typedef struct { uint32_t v[4], c; } foto;
static foto mira(uint32_t v, uint32_t cont) { foto f; for (int i = 0; i < 4; i++) f.v[i] = LD32(v + 4u * i); f.c = cont ? LD32(cont) : 0; return f; }
static void vuelve(uint32_t v, uint32_t cont, const foto *f) { for (int i = 0; i < 4; i++) ST32(v + 4u * i, f->v[i]); if (cont) ST32(cont, f->c); }
/* que: resultado de la version en C (ya hecha); repite desde el estado anterior con la original y compara */
#define COMPARA(v, cont, antes, llamada, que) do { foto n_ = mira(v, cont); vuelve(v, cont, &antes); llamada; foto o_ = mira(v, cont); \
    cuenta(__builtin_memcmp(&n_, &o_, sizeof n_) != 0, que); } while (0)
#define ANTES(v, cont) foto antes = mira(v, cont)
#else
#define ANTES(v, cont) ((void)0)
#define COMPARA(v, cont, antes, llamada, que) ((void)0)
#endif

uint32_t mem_toma(uint32_t n, uint32_t esp); uint32_t mem_cabe(uint32_t p); uint64_t f_29d2240(uint32_t, uint32_t, uint32_t);
static void suelta_bloque(uint32_t p, uint32_t esp) { ST32(esp, p); f_29d2240(esp - 4u, 0, 0); }
/* Listas que nacen, crecen de uno en uno y mueren en cada paso (terrain Step_0: 88 casillas): lo mismo que hace el motor
   (cabecera de 20 bytes: usos, filas, propietario, -, n. de filas; fila: largo, datos) pero con hueco de sobra al crecer. */
static void suelta_lista(uint32_t a, uint32_t esp) {  /* ya sin usos */
    const int32_t filas = (int32_t)LD32(a + 0x10u); const uint32_t t = LD32(a + 4u);
    for (int32_t f = 0; f < filas; f++) {
        const uint32_t d = LD32(t + (uint32_t)f * 8u + 4u); const int32_t n = (int32_t)LD32(t + (uint32_t)f * 8u);
        for (int32_t i = 0; i < n; i++) { const uint32_t e = d + (uint32_t)i * 16u; if (!((LD32(e + 0xcu) + 0xffffffu) & 0xfffffcu)) { ST32(esp, e); f_401070(esp - 4u, 0, 0); } }
        suelta_bloque(d, esp);
    }
    suelta_bloque(t, esp); ST32(a + 4u, 0u); suelta_bloque(a, esp);
}
static uint32_t crece(uint32_t d, uint32_t antes, uint32_t n, uint32_t esp) {  /* bloque a cero de n bytes o mas; 0: que lo haga el motor */
    const uint32_t c = d ? mem_cabe(d) : 0u; if (d && !c) return 0;
    if (n <= c) return d;
    uint32_t q = n < 64u ? 64u : n; if (d && q < 2u * c) q = 2u * c;
    if (q > 512u) q = n; const uint32_t p = mem_toma(q, esp); if (!p) return 0;
    q = mem_cabe(p); __builtin_memset(P(p), 0, q); if (d) { __builtin_memcpy(P(p), P(d), antes); suelta_bloque(d, esp); }
    return p;
}
uint32_t val_listas;  /* elementos que hizo este camino */
/* elemento i (fila 0) de la lista v, creandola o alargandola; 0: que lo haga el motor */
static uint32_t alarga(uint32_t v, uint32_t i, uint32_t esp) {
    const uint32_t k = KIND(v), sp = esp - 96u; uint32_t a = k == 2u ? LD32(v) : 0u;
    if (i >= 31u || (k != 0u && k != 5u && k != 13u && !(k == 2u && a))) return 0;
    if (a) {
        if (LD32(a + 8u) != v && LD32(a) != 1u) return 0;
        if ((int32_t)LD32(a + 0x10u) < 1) return 0;
        const uint32_t r = LD32(a + 4u), n = LD32(r); if (i < n) return 0;
        const uint32_t d = crece(LD32(r + 4u), n * 16u, (i + 1u) * 16u, sp); if (!d) return 0;
        ST32(r + 4u, d); ST32(r, i + 1u); val_listas++; return d + i * 16u;
    }
    a = mem_toma(0x14u, sp); if (!a) return 0;
    const uint32_t r = mem_toma(8u, sp); if (!r) { suelta_bloque(a, sp); return 0; }
    const uint32_t d = crece(0u, 0u, (i + 1u) * 16u, sp); if (!d) { suelta_bloque(r, sp); suelta_bloque(a, sp); return 0; }
    __builtin_memset(P(a), 0, mem_cabe(a)); __builtin_memset(P(r), 0, mem_cabe(r));
    ST32(a, 1u); ST32(a + 4u, r); ST32(a + 8u, v); ST32(a + 0x10u, 1u); ST32(r, i + 1u); ST32(r + 4u, d);
    ST32(v + 8u, 0u); ST32(v, a); ST32(v + 0xcu, 2u); val_listas++; return d + i * 16u;
}
uint64_t f_401070(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* soltar(valor): solo si alguien mas lo sigue usando */
    const uint32_t v = LD32(esp + 4), k = KIND(v), p = LD32(v);
    if (k != 1u && k != 2u) { if (k == 3u) return orig_401070(esp, ecx, edx); g_r[10] = ecx; g_esp = esp + 4u; return 0; }
    if (k == 1u && p && LD32(p + 4u) == 1u) { f_4011d0(esp - 36u, p, 0); ST32(v, 0u); g_r[10] = ecx; g_esp = esp + 4u; return 0; }  /* el ultimo uso */
    if (k == 2u && p && LD32(p) == 1u) {  /* la ultima que usaba esa lista */
        const uint32_t r0 = g_r[0], r1 = g_r[1], r2 = g_r[2], r3 = g_r[3], r4 = g_r[4];
        ST32(p, 0u); if (LD32(p + 8u) == v) ST32(p + 8u, 0u);
        suelta_lista(p, esp - 64u); ST32(v, 0u);
        g_r[0] = r0; g_r[1] = r1; g_r[2] = r2; g_r[3] = r3; g_r[4] = r4; g_r[10] = ecx; g_esp = esp + 4u; return 0;
    }
    if (p) {
        const uint32_t cnt = k == 1u ? p + 4u : p; int ok = 0;
        const uint32_t r0 = g_r[0], r1 = g_r[1], r2 = g_r[2], r3 = g_r[3], r4 = g_r[4];  /* el cerrojo los pisa y quien llama los recupera */
        f_297a090(esp - 4u, ecx, edx);
        const int32_t n = (int32_t)LD32(cnt);
        if (n > 1) {
            ok = 1;
            const uint32_t due = k == 2u ? LD32(p + 8) : 0u; (void)due;
            ANTES(v, cnt);
            ST32(cnt, (uint32_t)n - 1u);
            if (k == 2u) { if (due == v) ST32(p + 8, 0u); } else ST32(v, 0u);
#ifdef VARIABLES_PRUEBA
            const uint32_t d1 = k == 2u ? LD32(p + 8) : 0u; if (k == 2u) ST32(p + 8, due);
            COMPARA(v, cnt, antes, orig_401070(esp, ecx, edx), "soltar"); if (k == 2u) cuenta(LD32(p + 8) != d1, "soltar, propietario");
#endif
        }
        f_297b7d0(esp - 4u, ecx, edx);
        g_r[0] = r0; g_r[1] = r1; g_r[2] = r2; g_r[3] = r3; g_r[4] = r4;
        if (!ok) return orig_401070(esp, ecx, edx);
    } else if (k == 1u) ST32(v, 0u);
    g_r[10] = ecx; g_esp = esp + 4u; return 0;
}
uint64_t f_403700(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* copiar en un hueco nuevo (ecx) */
    const uint32_t s = LD32(esp + 4), ty = LD32(s + 0xc), k = ty & 0xffffffu, p = LD32(s);
    if (k > 1u && k != 5u && k != 13u) return orig_403700(esp, ecx, edx);
    const uint32_t cnt = k == 1u && p ? p + 4u : 0u; (void)cnt;
    ANTES(ecx, cnt);
    const uint32_t f8 = LD32(s + 8); const uint64_t q = k == 0u || k == 13u ? LD64(s) : 0;
    ST32(ecx + 0xc, ty); ST32(ecx + 8, f8);
    if (k == 0u || k == 13u) ST64(ecx, q);
    else if (k == 1u) { if (p) ST32(cnt, LD32(cnt) + 1u); ST32(ecx, p); }
    COMPARA(ecx, cnt, antes, orig_403700(esp, ecx, edx), "copiar");
    g_esp = esp + 8u; return p;
}
uint64_t f_401570(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* asignar: ecx = valor */
    const uint32_t s = LD32(esp + 4);
    if (s != ecx) {
        const uint32_t ty = LD32(s + 0xc), k = ty & 0xffffffu, p = LD32(s), f8 = LD32(s + 8);
        if (k > 1u && k != 5u && k != 13u) return orig_401570(esp, ecx, edx);
        const uint64_t q = LD64(s);
        if (!((LD32(ecx + 0xc) + 0xffffffu) & 0xfffffcu)) {  /* lo que habia */
            ST32(esp - 0x40u, ecx); f_401070(esp - 0x44u, ecx, edx);
#ifdef VARIABLES_PRUEBA
            ST32(ecx + 0xc, 5u);  /* ya soltado: que la original no lo suelte otra vez */
#endif
        }
        const uint32_t cnt = k == 1u && p ? p + 4u : 0u; (void)cnt;
        ANTES(ecx, cnt);
        ST32(ecx + 0xc, ty); ST32(ecx + 8, f8);
        if (k == 0u || k == 13u) ST64(ecx, q);
        else if (k == 1u) { if (p) ST32(cnt, LD32(cnt) + 1u); ST32(ecx, p); }
        COMPARA(ecx, cnt, antes, orig_401570(esp, ecx, edx), "asignar");
    }
    g_esp = esp + 8u; return ecx;
}
#define CUENTA2(a, op, que) uint64_t f_##a(uint32_t esp, uint32_t ecx, uint32_t edx) { \
    const uint32_t b = LD32(esp + 4); \
    if (KIND(ecx) || KIND(b)) return orig_##a(esp, ecx, edx); \
    ANTES(ecx, 0u); STD(ecx, LDD(ecx) op LDD(b)); \
    COMPARA(ecx, 0u, antes, if (b == ecx) break; orig_##a(esp, ecx, edx), que); \
    g_esp = esp + 8u; return ecx; }
CUENTA2(4091c0, -, "restar")
CUENTA2(409070, +, "sumar")
uint64_t f_2998c70(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* a numero: queda en la pila de la FPU */
    const uint32_t v = LD32(esp + 4), k = KIND(v);
    if (k != 0u && k != 13u) return orig_2998c70(esp, ecx, edx);
#ifdef VARIABLES_PRUEBA
    orig_2998c70(esp, ecx, edx); { const double o = ST(0), n = LDD(v); cuenta(__builtin_memcmp(&o, &n, 8) != 0 || g_r[10] != k, "a numero"); } FPOP();
#endif
    FPUSH(LDD(v)); g_r[10] = k; g_esp = esp + 4u; return 0;
}
uint64_t f_2997110(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* elemento de una lista para escribir en el; si hay que crecer o duplicar, la original */
    const uint32_t v = LD32(esp + 4); const int32_t i = (int32_t)LD32(esp + 8);
    if (KIND(v) == 2u && i >= 0) {
        const uint32_t a = LD32(v);
        if (a && (LD32(a + 8) == v || LD32(a) == 1u)) {
            const int32_t row = i / 32000, col = i % 32000;
            if (row < (int32_t)LD32(a + 0x10)) {
                const uint32_t r = LD32(a + 4) + (uint32_t)row * 8u;
                if (col < (int32_t)LD32(r)) {
                    const uint32_t p = LD32(r + 4) + (uint32_t)col * 16u;
#ifdef VARIABLES_PRUEBA
                    cuenta((uint32_t)orig_2997110(esp, ecx, edx) != p, "escribir en lista");
#endif
                    g_esp = esp + 4u; return p;
                }
            }
        }
    }
    if (i >= 0) {
        const uint32_t r0 = g_r[0], r1 = g_r[1], r2 = g_r[2], r3 = g_r[3], r4 = g_r[4], p = alarga(v, (uint32_t)i, esp);
        g_r[0] = r0; g_r[1] = r1; g_r[2] = r2; g_r[3] = r3; g_r[4] = r4;
        if (p) { g_esp = esp + 4u; return p; }
    }
    return orig_2997110(esp, ecx, edx);
}
ORIG(2998db0);
uint64_t f_2998db0(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* guardar(donde, valor, indice): numeros en variables sin indice */
    const uint32_t v = LD32(esp + 4), s = LD32(esp + 8), k = KIND(v), q = KIND(s);
    if (__builtin_expect(ca_graba, 0) && LD32(esp + 12) != 0x80000000u) ca_elem(v, LD32(esp + 12));
    if (LD32(esp + 12) != 0x80000000u || (k != 0u && k != 5u && k != 13u) || (q != 0u && q != 13u)) return orig_2998db0(esp, ecx, edx);
#ifdef VARIABLES_PRUEBA
    foto n = mira(s, 0u); orig_2998db0(esp, ecx, edx); foto o = mira(v, 0u); cuenta(__builtin_memcmp(&n, &o, sizeof n) != 0, "guardar"); return 0;
#endif
    const uint64_t x = LD64(s), y = LD64(s + 8u); ST64(v, x); ST64(v + 8u, y); g_esp = esp + 4u; return 0;
}
/* --- sale = a (op) b, en un hueco nuevo: solo entre numeros --- */
ORIG(42b480); ORIG(4093e0); ORIG(4033a0); ORIG(409300); ORIG(409370); ORIG(42b3e0); ORIG(403410); ORIG(29b57a0);
static inline void pon(uint32_t v, double x, uint32_t f8, uint32_t ty) { STD(v, x); ST32(v + 8u, f8); ST32(v + 0xcu, ty); }
#ifdef VARIABLES_PRUEBA
#define VALE(a, x, que) do { orig_##a(esp, ecx, edx); const double o_ = LDD(LD32(esp + 4)), n_ = (x); cuenta(__builtin_memcmp(&o_, &n_, 8) != 0 || KIND(LD32(esp + 4)), que); } while (0)
#else
#define VALE(a, x, que) ((void)0)
#endif
#define OPERA(f, sa, expr, que) uint64_t f_##f(uint32_t esp, uint32_t ecx, uint32_t edx) { \
    const uint32_t v = LD32(esp + 4), a = LD32(esp + 8), b = LD32(esp + 12); (void)b; \
    if (sa) return orig_##f(esp, ecx, edx); \
    const double x = (expr); const uint32_t f8 = LD32(a + 8u), ty = LD32(a + 0xcu); \
    VALE(f, x, que); pon(v, x, f8, ty); g_esp = esp + 4u; return v; }
OPERA(42b480, KIND(a), LDD(a) - (double)(int32_t)b, "valor menos entero")
OPERA(4033a0, KIND(a), LDD(a) + (double)(int32_t)b, "valor mas entero")
OPERA(4093e0, KIND(a) || KIND(b), LDD(a) + LDD(b), "suma")
OPERA(409300, KIND(a) || KIND(b), LDD(a) - LDD(b), "resta")
OPERA(409370, KIND(a) || KIND(b), LDD(a) * LDD(b), "producto")
uint64_t f_42b3e0(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* sale = entero * valor */
    const uint32_t v = LD32(esp + 4), b = LD32(esp + 12); if (KIND(b)) return orig_42b3e0(esp, ecx, edx);
    const double x = (double)(int32_t)LD32(esp + 8) * LDD(b); VALE(42b3e0, x, "entero por valor");
    pon(v, x, 0u, 0u); g_esp = esp + 4u; return v;
}
uint64_t f_403410(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* ecx += entero */
    if (LD32(ecx + 0xcu)) return orig_403410(esp, ecx, edx);
    const double x = (double)(int32_t)LD32(esp + 4) + LDD(ecx);
#ifdef VARIABLES_PRUEBA
    orig_403410(esp, ecx, edx); { const double o = LDD(ecx); cuenta(__builtin_memcmp(&o, &x, 8) != 0, "mas entero"); }
#endif
    STD(ecx, x); g_esp = esp + 8u; return ecx;
}
uint64_t f_29b57a0(uint32_t esp, uint32_t ecx, uint32_t edx) { (void)ecx; (void)edx; FPUSH(__builtin_fabs(LDD(esp + 4))); g_esp = esp + 4u; return 0; }
