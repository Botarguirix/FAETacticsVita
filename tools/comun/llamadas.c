/* Llamar a una funcion integrada, leer una variable de otra instancia y crear, copiar o soltar textos, en C directo. Solo
   los casos de todos los dias; lo raro sigue yendo a la funcion original. engine_over.sh las pone en su lugar.
   Con -DVARIABLES_PRUEBA (arnes) se comprueba que el resultado es el que habria dejado la original. */
#include <string.h>
#include "varcache.h"
#define ORIG(a) extern uint64_t orig_##a(uint32_t, uint32_t, uint32_t)
ORIG(2996150); ORIG(29c1ac0); ORIG(29980f0); ORIG(4011d0); ORIG(29968d0); ORIG(297a090); ORIG(297b7d0);
extern uint64_t f_401070(uint32_t, uint32_t, uint32_t), f_29d2240(uint32_t, uint32_t, uint32_t), f_2bfa5ea(uint32_t, uint32_t, uint32_t),
    f_29d20b0(uint32_t, uint32_t, uint32_t), f_2c0fade(uint32_t, uint32_t, uint32_t);
uint64_t f_29980f0(uint32_t, uint32_t, uint32_t);
void ca_llama(const char *nombre);  /* calma.c */
uint32_t mem_toma(uint32_t n, uint32_t esp); uint32_t var_hueco(uint32_t self, uint32_t id); xfn dispatch(uint32_t);
#ifdef VARIABLES_PRUEBA
void h2_log(const char *f, ...); static uint32_t lla_n, lla_mal;
static void cuenta(int mal, const char *que) {
    if (mal && lla_mal++ < 20) h2_log("llamadas: %s distinto\n", que);
    if (++lla_n % 500000 == 0) h2_log("llamadas: %u comparadas, %u distintas\n", (unsigned)lla_n, (unsigned)lla_mal);
}
#endif
#define GUARDA const uint32_t r0_ = g_r[0], r1_ = g_r[1], r2_ = g_r[2], r3_ = g_r[3], r4_ = g_r[4]
#define REPONE (g_r[0] = r0_, g_r[1] = r1_, g_r[2] = r2_, g_r[3] = r3_, g_r[4] = r4_)
uint64_t f_297a090(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* cerrojo de los valores: en la Vita no hace falta */
#ifdef __vita__
    if (LD32(D(0x2f87cbcu))) { g_esp = esp + 4u; return 1; }
#endif
    return orig_297a090(esp, ecx, edx);
}
uint64_t f_297b7d0(uint32_t esp, uint32_t ecx, uint32_t edx) {
#ifdef __vita__
    (void)ecx; (void)edx; g_esp = esp + 4u; return 0;
#else
    return orig_297b7d0(esp, ecx, edx);
#endif
}
uint64_t f_4011d0(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* un texto compartido (ecx: letras, usos, largo) pierde un uso */
    (void)edx; const uint32_t t = ecx, sp = esp - 32u; GUARDA;
    f_297a090(sp - 4u, 0, 0);
    const uint32_t n = LD32(t + 4u) - 1u; ST32(t + 4u, n);
    if (!n) {
        ST32(sp, LD32(t)); f_29d2240(sp - 4u, 0, 0);
        ST32(t, 0); ST32(t + 8u, 0); ST32(sp, t); f_2bfa5ea(sp - 4u, 0, 0);
    }
    f_297b7d0(sp - 4u, 0, 0); REPONE; g_esp = esp + 4u; return 0;
}
uint64_t f_29968d0(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* valor (sale) = texto nuevo con estas letras */
    const uint32_t v = LD32(esp + 4), s = LD32(esp + 8), sp = esp - 64u; GUARDA; (void)ecx; (void)edx;
    ST32(sp, 12u); const uint32_t t = (uint32_t)f_2c0fade(sp - 4u, 0, 0);
    if (t) {
        const uint32_t n = s ? (uint32_t)strlen(P(s)) : 0u; uint32_t p = 0;
        if (s) {
            ST32(sp, n + 1u); ST32(sp + 4u, D(0x2c5a9c8u)); ST32(sp + 8u, 0x2ebau); ST32(sp + 12u, 0);
            p = (uint32_t)f_29d20b0(sp - 4u, 0, 0); memcpy(P(p), P(s), n + 1u);
        }
        ST32(t, p); ST32(t + 4u, 1u); ST32(t + 8u, n);
    }
    ST32(v, t); ST32(v + 0xcu, 1u); REPONE; g_esp = esp + 4u; return v;
}
uint64_t f_2996150(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* integrada(self, other, sale, cuantos, cual, valores) */
    const uint32_t v = LD32(esp + 12), n = LD32(esp + 16), av = LD32(esp + 24), k = VC_KIND(v);
    if (k == 3u || n > 64u) return orig_2996150(esp, ecx, edx);
    const uint32_t f = LD32(D(0x31a5804u)) + LD32(esp + 20) * 0x4cu, a = (esp - 0x60u - n * 16u) & ~15u, sp = a - 32u;
    if (__builtin_expect(ca_graba, 0)) ca_llama(P(f));
    for (uint32_t i = 0; i < n; i++) memcpy(P(a + i * 16u), P(LD32(av + i * 4u)), 16);
    if (k == 1u || k == 2u) { ST32(sp, v); f_401070(sp - 4u, 0, 0); }
    const uint32_t antes = LD32(D(0x2f88ea8u)), t = LD32(f + 0x40u);
    ST32(v + 8u, 0); ST32(v + 0xcu, 5u); ST32(v, 0); ST32(D(0x2f88ea8u), f);
    ST32(sp, v); ST32(sp + 4u, LD32(esp + 4)); ST32(sp + 8u, LD32(esp + 8)); ST32(sp + 12u, n); ST32(sp + 16u, a);
    dispatch(t)(sp - 4u, t, 0);
    ST32(D(0x2f88ea8u), antes); g_esp = esp + 4u; return v;
}
uint64_t f_29980f0(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* sale = valor, o el elemento idx si es una lista */
    const uint32_t v = LD32(esp + 4), idx = LD32(esp + 12); uint32_t s = LD32(esp + 8), a = 0;
    if (VC_KIND(s) == 2u) {
        const int32_t i = (int32_t)idx; if (i < 0 || !(a = LD32(s))) return orig_29980f0(esp, ecx, edx);
        const int32_t row = i / 32000, col = i % 32000; if (row >= (int32_t)LD32(a + 0x10u)) return orig_29980f0(esp, ecx, edx);
        const uint32_t r = LD32(a + 4u) + (uint32_t)row * 8u, l = LD32(r + 4u); if (!l || col >= (int32_t)LD32(r)) return orig_29980f0(esp, ecx, edx);
        if (!LD32(a + 8u)) ST32(a + 8u, s);
        s = l + (uint32_t)col * 16u;
    } else if (idx != 0x80000000u) return orig_29980f0(esp, ecx, edx);
    const uint32_t ty = LD32(s + 0xcu), k = ty & 0xffffffu, f8 = LD32(s + 8u), old = VC_KIND(v), p = LD32(s), hi = LD32(s + 4u);
    if (s == v || (k > 1u && k != 5u && k != 13u)) return orig_29980f0(esp, ecx, edx);
#ifdef VARIABLES_PRUEBA
    orig_29980f0(esp, ecx, edx);
    cuenta(LD32(v + 0xcu) != ty || LD32(v + 8u) != f8 || (k != 5u && LD32(v) != p) || ((k == 0u || k == 13u) && LD32(v + 4u) != hi), "leer valor"); (void)old; return 1;
#endif
    if (k == 1u && p) ST32(p + 4u, LD32(p + 4u) + 1u);
    if (old == 1u || old == 2u) { GUARDA; ST32(esp - 32u, v); f_401070(esp - 36u, 0, 0); REPONE; }
    ST32(v + 0xcu, ty); ST32(v + 8u, f8);
    if (k == 5u) ST32(v, 0); else { ST32(v, p); if (k != 1u) ST32(v + 4u, hi); }
    g_esp = esp + 4u; return 1;
}
static uint32_t quien(uint32_t id) {  /* numero de instancia u objeto -> la instancia, o 0 si no es un caso simple */
    if ((int32_t)id < 0) return 0;
    if (id >= 100000u) {
        for (uint32_t e = LD32(LD32(D(0x2efc328u)) + (LD32(D(0x2efc32cu)) & id) * 8u); e; e = LD32(e + 4u))
            if (LD32(e + 8u) == id) { const uint32_t o = LD32(e + 0xcu); return o && !(LD8(o + 0x74u) & 1u) ? o : 0u; }
        return 0;
    }
    const uint32_t t = LD32(D(0x2f900b4u));
    for (uint32_t e = LD32(LD32(t) + (LD32(t + 4u) & id) * 8u); e; e = LD32(e + 4u)) if (LD32(e + 8u) == id) {
        const uint32_t ob = LD32(e + 0xcu); if (!ob) return 0;
        for (uint32_t n = LD32(ob + 0x44u); n; n = LD32(n)) { const uint32_t o = LD32(n + 8u); if (!o) return 0; if (!(LD8(o + 0x74u) & 3u)) return o; }
        return 0;
    }
    return 0;
}
ORIG(29c1a40); void ca_gm(uint32_t o, uint32_t cual, uint32_t i, uint32_t esp);
uint64_t f_29c1a40(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* poner una variable de las de GameMaker (x, depth...): instancia, cual, indice, valor */
    if (__builtin_expect(!ca_graba, 1)) return orig_29c1a40(esp, ecx, edx);
    ca_gm(LD32(esp + 4), LD32(esp + 8), LD32(esp + 12), esp); return orig_29c1a40(esp, ecx, edx);
}
ORIG(29c1cc0); extern uint64_t f_2998db0(uint32_t, uint32_t, uint32_t);
uint64_t f_29c1cc0(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* poner(instancia u objeto, variable, indice, valor) */
    const uint32_t q = LD32(esp + 4), id = LD32(esp + 8), i = LD32(esp + 12), x = LD32(esp + 16), sp = esp - 64u;
    if ((int32_t)q < 0 || (q < 100000u && LD32(D(0x31a0858u)))) { if (ca_graba) ca_raro("variables de todos"); return orig_29c1cc0(esp, ecx, edx); }  /* todas, o hay instancias por nacer */
    GUARDA;
#define PONE(o) do { const uint32_t p_ = LD32((o) + 4u) ? LD32((o) + 4u) + id * 16u : var_hueco(o, id); if (!p_) { REPONE; if (ca_graba) ca_raro("variable de otro"); return orig_29c1cc0(esp, ecx, edx); } \
        if (__builtin_expect(ca_graba, 0) && (o) != ca_graba) ca_toca(p_, 0, 0, 0); ST32(sp, p_); ST32(sp + 4u, x); ST32(sp + 8u, i); f_2998db0(sp - 4u, 0, 0); } while (0)
    if (q >= 100000u) { const uint32_t o = quien(q); if (!o) { if (ca_graba) ca_raro("variable de otro"); return orig_29c1cc0(esp, ecx, edx); } PONE(o); REPONE; g_esp = esp + 4u; return 1; }
    const uint32_t t = LD32(D(0x2f900b4u)); uint32_t ob = 0;
    for (uint32_t e = LD32(LD32(t) + (LD32(t + 4u) & q) * 8u); e; e = LD32(e + 4u)) if (LD32(e + 8u) == q) { ob = LD32(e + 0xcu); break; }
    for (uint32_t n = ob ? LD32(ob + 0x44u) : 0u; n; n = LD32(n)) { const uint32_t o = LD32(n + 8u); if (!o) break; if (!(LD8(o + 0x74u) & 3u)) PONE(o); }
    REPONE; g_esp = esp + 4u; return 1;
}
uint64_t f_29c1ac0(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* leer(instancia, variable, indice, sale) */
    const uint32_t o = quien(LD32(esp + 4)), id = LD32(esp + 8);
    const uint32_t p = !o ? 0u : LD32(o + 4u) ? LD32(o + 4u) + id * 16u : var_hueco(o, id);
    if (!p) return orig_29c1ac0(esp, ecx, edx);
#ifdef VARIABLES_PRUEBA  /* lo que deja el motor tiene que ser lo que hay en p */
    if (VC_KIND(p) != 2u) {
        const uint32_t v = LD32(esp + 16), k = VC_KIND(p), a = LD32(p), b = LD32(p + 4u), c = LD32(p + 0xcu); const uint64_t r = orig_29c1ac0(esp, ecx, edx);
        cuenta(LD32(v + 0xcu) != c || (k != 5u && LD32(v) != a) || (k == 0u && LD32(v + 4u) != b), "leer de otra instancia"); return r;
    }
#endif
    ST32(esp - 32u, LD32(esp + 16)); ST32(esp - 28u, p); ST32(esp - 24u, LD32(esp + 12));
    f_29980f0(esp - 36u, 0, 0); g_esp = esp + 4u; return 1;
}
/* --- ajustes de un efecto (shader_set_uniform_f) en nativo ---
   Las casillas hacen ~1500 por fotograma dibujado. La original vacia lo pendiente, rehace el efecto si hace falta, convierte los valores
   y los copia pasando por cuatro funciones; aqui es lo mismo de una vez. Ajustes en tabla, matrices o valores que no son reales: la original. */
ORIG(29c3200); extern uint64_t f_2ab9b30(uint32_t, uint32_t, uint32_t), f_29c2a10(uint32_t, uint32_t, uint32_t);
uint32_t aj_nativos, aj_raros; extern volatile int at_calma;  /* bit 0x100000: por la original, para medir */
#define REAL(p) (!(LD32((p) + 0xcu) & 0xffffffu))
uint64_t f_29c3200(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* (cuantos, lista de valores): el primero es el ajuste */
    const uint32_t n = LD32(esp + 4u), l = LD32(esp + 8u); float v[4]; uint32_t i;
    if (n < 2u || n > 5u || at_calma >> 20 & 1) { aj_raros++; return orig_29c3200(esp, ecx, edx); }
    for (i = 0; i < n; i++) if (!REAL(LD32(l + i * 4u))) { aj_raros++; return orig_29c3200(esp, ecx, edx); }
    const double cual = LDD(LD32(l)); if (!(cual >= 0.0 && cual < 4096.0) || cual != (double)(uint32_t)cual) { aj_raros++; return orig_29c3200(esp, ecx, edx); }
    for (i = 1; i < n; i++) v[i - 1u] = (float)LDD(LD32(l + i * 4u));
    const uint32_t sp = ((esp - 0x100u) & ~15u) - 4u; GUARDA;
    f_2ab9b30(sp, 0, 0); if (LD8(D(0x2f8eff8u)) == 1u) f_29c2a10(sp, 0, 0);
    REPONE;
    const uint32_t ef = LD32(D(0x2f8eff0u)); uint32_t k, t, a, dst, tam, sucio;
    if (!ef || (int32_t)(k = LD32(ef + 0x64u)) < 0 || (int32_t)k >= (int32_t)LD32(D(0x31c2258u)) || !(t = LD32(LD32(D(0x31c225cu)) + k * 4u)) || (int32_t)(uint32_t)cual >= (int32_t)LD32(t + 0x24u)) { g_esp = esp + 4u; return 0; }
    a = LD32(t + 0x28u) + (uint32_t)cual * 36u;
    if (LD32(a + 0x18u) == 4u ? LD32(a + 0x1cu) == 4u && LD32(a + 0x14u) == 5u : LD32(a + 0x20u) != 0u && LD32(a + 0x1cu) == 1u) { aj_raros++; return orig_29c3200(esp, ecx, edx); }
    dst = LD32(a + 4u); tam = LD32(a + 0x10u); if ((int32_t)tam < 0) { aj_raros++; return orig_29c3200(esp, ecx, edx); }
    if (tam > (n - 1u) * 4u) tam = (n - 1u) * 4u;
    sucio = LD32(t + 0x18u) + LD32(a + 8u) * 24u + 0x14u; aj_nativos++;
#ifdef VARIABLES_PRUEBA
    const uint64_t r = orig_29c3200(esp, ecx, edx); cuenta(memcmp(P(dst), v, tam) != 0 || LD8(sucio) != 1u, "ajuste de efecto");
    if (aj_nativos % 100000u == 0) h2_log("ajustes de efecto: %u nativos, %u por la original\n", (unsigned)aj_nativos, (unsigned)aj_raros);
    return r;
#else
    memcpy(P(dst), v, tam); ST8(sucio, 1u); g_esp = esp + 4u; return 1;
#endif
}
/* copiar valores al ajuste de un efecto (tabla, cual, valores, bytes): aqui acaban tambien las matrices de cada cambio de efecto */
ORIG(2abd880); uint32_t aj_copias;
uint64_t f_2abd880(uint32_t esp, uint32_t ecx, uint32_t edx) {
    const uint32_t t = LD32(esp + 4u), a = LD32(t + 0x28u) + LD32(esp + 8u) * 36u, s = LD32(esp + 12u), n = LD32(esp + 16u), col = LD32(a + 0x18u), d = LD32(a + 4u);
    const int matriz = LD32(LD32(D(0x2f8eff0u)) + 8u) == 1u && col == 4u && LD32(a + 0x1cu) == 4u && LD32(a + 0x14u) == 5u; uint32_t m = LD32(a + 0x10u);
    if (at_calma >> 20 & 1 || (int32_t)n < 0 || (int32_t)m < 0 || n > 512u || (col != 4u && LD32(a + 0x20u) && LD32(a + 0x1cu) == 1u)) return orig_2abd880(esp, ecx, edx);
    const uint32_t sucio = LD32(t + 0x18u) + LD32(a + 8u) * 24u + 0x14u; if (m > n) m = n; if (matriz) m = n & ~63u;
    float v[128]; const float *o = P(s); aj_copias++;
    if (matriz) for (uint32_t k = 0; k < m / 4u; k += 16u) for (uint32_t i = 0; i < 4u; i++) for (uint32_t j = 0; j < 4u; j++) v[k + i * 4u + j] = o[k + j * 4u + i];
    else memcpy(v, o, m);
#ifdef VARIABLES_PRUEBA
    const uint64_t r = orig_2abd880(esp, ecx, edx); cuenta(memcmp(P(d), v, m) != 0 || LD8(sucio) != 1u, matriz ? "matriz de efecto" : "copia de ajuste");
    if (aj_copias % 200000u == 0) h2_log("copias de ajustes: %u nativas\n", (unsigned)aj_copias);
    return r;
#else
    memcpy(P(d), v, m); ST8(sucio, 1u); g_esp = esp + 4u; return 1;
#endif
}
