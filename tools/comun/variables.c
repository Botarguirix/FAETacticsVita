/* Lo mas llamado al ejecutar GML, en C directo en vez de x86 traducido: la busqueda de una variable en el mapa de una
   instancia (tabla hash "Robin Hood" de 12 bytes por hueco: valor, clave, hash) la division con signo de la CRT (el
   traductor la hacia en 64 bits y la Vita no divide por hardware), leer un elemento de una lista y comparar dos numeros. Lo
   que no es el caso normal (errores, otros tipos, infinitos) sigue yendo a la funcion original. engine_over.sh las pone en lugar de las del motor.
   Con -DVARIABLES_PRUEBA (arnes de PC) cada respuesta se compara con la del motor. */
#include "../x86rt.h"
extern uint64_t orig_2978f80(uint32_t, uint32_t, uint32_t), orig_2979f90(uint32_t, uint32_t, uint32_t), orig_2be2bdb(uint32_t, uint32_t, uint32_t),
    orig_4032e0(uint32_t, uint32_t, uint32_t), orig_29afee0(uint32_t, uint32_t, uint32_t);
#ifdef VARIABLES_PRUEBA
void h2_log(const char *f, ...); static uint32_t var_n, var_mal;
static void cuenta(int mal, const char *que) {
    if (mal && var_mal++ < 20) h2_log("variables: %s distinta\n", que);
    if (++var_n % 500000 == 0) h2_log("variables: %u comparadas, %u distintas\n", (unsigned)var_n, (unsigned)var_mal);
}
#endif
static inline int32_t find(uint32_t map, uint32_t key) {
    const uint32_t h = (1u - key * 0x61c8864fu) & 0x7fffffffu, size = LD32(map), mask = LD32(map + 8), el = LD32(map + 0x10);
    uint32_t i = h & mask, e = LD32(el + i * 12 + 8);
    for (int32_t probe = 0; e; probe++) {
        if (e == h) return (int32_t)i;
        if (probe > (int32_t)((size - (e & mask) + i) & mask)) break;
        i = (i + 1) & mask; e = LD32(el + i * 12 + 8);
    }
    return -1;
}
uint64_t f_2978f80(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* mapa (ecx), puntero a la clave -> hueco o -1 */
    const int32_t r = find(ecx, LD32(LD32(esp + 4)));
#ifdef VARIABLES_PRUEBA
    cuenta((int32_t)(uint32_t)orig_2978f80(esp, ecx, edx) != r, "busqueda");
#endif
    (void)edx; g_esp = esp + 8u; return (uint32_t)r;
}
uint64_t f_2979f90(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* instancia (ecx), variable -> su valor */
    const uint32_t map = LD32(ecx + 0x2c);
    if (map) {
        const int32_t i = find(map, LD32(esp + 4));
        if (i >= 0) {
            const uint32_t p = LD32(map + 0x10) + (uint32_t)i * 12u;
            if (p) {
                const uint32_t v = LD32(p);
#ifdef VARIABLES_PRUEBA
                cuenta((uint32_t)orig_2979f90(esp, ecx, edx) != v, "variable");
#endif
                g_esp = esp + 8u; return v;
            }
        }
    }
    return orig_2979f90(esp, ecx, edx);  /* no existe todavia: la crea el motor */
}
uint64_t f_2be2bdb(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* cociente en eax y resto en edx */
    const int32_t n = (int32_t)LD32(esp + 4), d = (int32_t)LD32(esp + 8);
    if (!d || (d == -1 && n == INT32_MIN)) return orig_2be2bdb(esp, ecx, edx);
    const uint32_t q = (uint32_t)(n / d), r = (uint32_t)n - q * (uint32_t)d;
#ifdef VARIABLES_PRUEBA
    cuenta(orig_2be2bdb(esp, ecx, edx) != ((uint64_t)r << 32 | q), "division");
#endif
    g_esp = esp + 4u; return (uint64_t)r << 32 | q;
}
uint64_t f_4032e0(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* lista (ecx), indice fila*32000+columna -> elemento */
    const uint32_t a = (LD32(ecx + 0xc) & 0xffffffu) == 2u ? LD32(ecx) : 0u;
    const int32_t i = (int32_t)LD32(esp + 4);
    if (a && i >= 0) {
        const int32_t row = i / 32000, col = i % 32000;
        if (row < (int32_t)LD32(a + 0x10)) {
            const uint32_t r = LD32(a + 4) + (uint32_t)row * 8u;
            if (col < (int32_t)LD32(r)) {
                const uint32_t p = LD32(r + 4) + (uint32_t)col * 16u;
#ifdef VARIABLES_PRUEBA
                cuenta((uint32_t)orig_4032e0(esp, ecx, edx) != p, "lista");
#endif
                if (!LD32(a + 8)) ST32(a + 8, ecx);
                g_esp = esp + 8u; return p | ((uint64_t)p << 32);
            }
        }
    }
    return orig_4032e0(esp, ecx, edx);
}
uint64_t f_29afee0(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* comparar(a, b, margen) -> -1, 0 o 1; aqui, dos reales */
    const uint32_t a = LD32(esp + 4), b = LD32(esp + 8);
    if (!(LD32(a + 0xc) & 0xffffffu) && !(LD32(b + 0xc) & 0xffffffu)) {
        const double d = LDD(a) - LDD(b);
        if (d - d == 0.0) {  /* ni infinito ni NaN */
            const int32_t r = __builtin_fabs(d) <= LDD(esp + 0xc) ? 0 : d > 0.0 ? 1 : -1;
#ifdef VARIABLES_PRUEBA
            cuenta((int32_t)(uint32_t)orig_29afee0(esp, ecx, edx) != r || g_r[10] != 0u, "comparacion");
#endif
            g_r[10] = 0u;  /* el ecx que deja la original: el tipo de b */
            g_esp = esp + 4u; return (uint32_t)r | ((uint64_t)(uint32_t)r << 32);
        }
    }
    if ((LD32(a + 0xc) & 0xffffffu) == 1u && (LD32(b + 0xc) & 0xffffffu) == 1u && LD32(a) && LD32(b)) {  /* dos textos */
        const uint8_t *s = P(LD32(LD32(a))), *t = P(LD32(LD32(b)));
        if (s && t) {
            while (*s && *s == *t) { s++; t++; }
            const int32_t r = *s == *t ? 0 : *s < *t ? -1 : 1;
#ifdef VARIABLES_PRUEBA
            cuenta((int32_t)(uint32_t)orig_29afee0(esp, ecx, edx) != r, "comparacion de textos");
#endif
            g_esp = esp + 4u; return (uint32_t)r;
        }
    }
    return orig_29afee0(esp, ecx, edx);
}
/* --- memoria rapida de variables (varcache.h): las unicas funciones del motor que liberan el hueco de una variable --- */
#define VC_AQUI
#if 0  /* 1: banco de pruebas, cuantas variables se leen por paso y cuanto cuesta de verdad cada lectura (prof.c); gasta */
#define VC_BANCO
#define VC_TRAZA 20000u
static uint32_t vc_n, vc_graba = VC_TRAZA, vc_tz[VC_TRAZA][2];
#endif
#include "varcache.h"
X86_TLS vc_e vc[VC_N];
volatile uint32_t vc_gen = 1;
xfn dispatch(uint32_t);
void at_apunta(uint32_t self, uint32_t id, uint32_t p);  /* atajos.c */
uint32_t vc_miss(vc_e *e, uint32_t t, uint32_t self, uint32_t esp) {
    const uint32_t id = LD32(esp);
#ifdef X86_TRACE_ON  /* arnes: por que falla */
    { void h2_log(const char *f, ...); extern volatile uint32_t at_paso; static uint32_t n, nuevo, choca, viejo, g0, p0; n++;
      if (!e->gen) nuevo++; else if (e->self != self || e->id != id) choca++; else viejo++;
      if (n % 200000 == 0) { h2_log("vc_miss: %u (nuevas %u, choques %u, caducadas %u), vc_gen +%u, pasos %u\n", n, nuevo, choca, viejo, vc_gen - g0, at_paso - p0); nuevo = choca = viejo = 0; g0 = vc_gen; p0 = at_paso; } }
#endif
    const uint32_t p = (uint32_t)(t == D(0x2979f90u) ? f_2979f90 : dispatch(t))(esp - 4u, self, 0);
    e->self = self; e->id = id; e->gen = vc_gen; e->p = p; at_apunta(self, id, p); return p;
}
uint32_t var_hueco(uint32_t self, uint32_t id) {  /* donde esta la variable de esa instancia, o 0 si aun no existe */
    vc_e *e = &vc[VC_SITIO(self, id)];
    if (e->self == self && e->id == id && e->gen == vc_gen) return e->p;
    const uint32_t map = LD32(self + 0x2cu); if (!map) return 0;
    const int32_t i = find(map, id); if (i < 0) return 0;
    const uint32_t p = LD32(LD32(map + 0x10u) + (uint32_t)i * 12u);
    if (p) { e->self = self; e->id = id; e->gen = vc_gen; e->p = p; at_apunta(self, id, p); }
    return p;
}
#ifdef X86_TRACE_ON
void h2_log(const char *f, ...);
void vc_contabla(uint32_t t) { static uint32_t n; if (n++ < 20) h2_log("TABLA directa no vacia: %x\n", t); }
#endif
#ifdef VARIABLES_PRUEBA
void vc_igual(int mal, const char *que) { cuenta(mal, que); }
#endif
#ifdef VARCACHE_PRUEBA  /* ademas de -DVARIABLES_PRUEBA: cada variable recordada (muy lento) */
void vc_check(uint32_t p, uint32_t t, uint32_t self, uint32_t esp) { cuenta((uint32_t)dispatch(t)(esp - 4u, self, 0) != p, "variable recordada"); }
#endif
#define LIBERA(a) extern uint64_t orig_##a(uint32_t, uint32_t, uint32_t); \
    uint64_t f_##a(uint32_t esp, uint32_t ecx, uint32_t edx) { vc_gen++; uint64_t r = orig_##a(esp, ecx, edx); vc_gen++; return r; }
LIBERA(29732f0) LIBERA(2979200) LIBERA(2993e00)
#ifndef VC_BANCO
void vc_banco(uint32_t f) { (void)f; }
#else
unsigned sceKernelGetProcessTimeLow(void); void vr_log(const char *f, ...);
void vc_banco(uint32_t fotogramas) {
    static uint8_t otra[1u << 20]; static int turno; const uint32_t n = vc_graba; volatile uint32_t x = 0; uint32_t t[7], s = 0, bien = 0;
    vr_log("variables: %u lecturas por fotograma\n", (unsigned)(vc_n / fotogramas)); vc_n = 0;
    if (n == VC_TRAZA && turno) {
#define LIMPIA for (uint32_t i = 0; i < sizeof otra; i += 32) s += otra[i]++; s += 0
        for (uint32_t i = 0; i < n; i++) { const vc_e *e = &vc[VC_SITIO(vc_tz[i][0], vc_tz[i][1])]; bien += e->self == vc_tz[i][0] && e->id == vc_tz[i][1] && e->gen == vc_gen; }
        LIMPIA; t[0] = sceKernelGetProcessTimeLow();
        for (uint32_t i = 0; i < n; i++) s += vc_tz[i][0] ^ vc_tz[i][1];
        t[1] = sceKernelGetProcessTimeLow();
        for (uint32_t i = 0; i < n; i++) { const vc_e *e = &vc[VC_SITIO(vc_tz[i][0], vc_tz[i][1])]; s += e->self == vc_tz[i][0] ? e->p : 0; }
        t[2] = sceKernelGetProcessTimeLow();
        for (uint32_t i = 0; i < n; i++) { const vc_e *e = &vc[VC_SITIO(vc_tz[i][0], vc_tz[i][1])]; if (e->self == vc_tz[i][0] && e->gen == vc_gen) s += LD32(e->p + 0xcu) + LD32(e->p); }
        t[3] = sceKernelGetProcessTimeLow();
        for (uint32_t i = 0; i < n; i++) { const vc_e *e = &vc[VC_SITIO(vc_tz[i][0], vc_tz[i][1])]; if (e->self == vc_tz[i][0] && e->gen == vc_gen) s += LD32(e->p + 0xcu) + LD32(e->p); }
        t[4] = sceKernelGetProcessTimeLow();
        for (uint32_t i = 0; i < 2000000u; i++) x = i;
        t[5] = sceKernelGetProcessTimeLow();
        vr_log("banco: %u lecturas (%u recordadas): traza %u us, tabla %u us, tabla y valor %u us, otra vez %u us; 2 M vueltas %u us (%u)\n", (unsigned)n, (unsigned)bien, (unsigned)(t[1] - t[0]),
               (unsigned)(t[2] - t[1]), (unsigned)(t[3] - t[2]), (unsigned)(t[4] - t[3]), (unsigned)(t[5] - t[4]), (unsigned)(s & 1u)); (void)x;
    }
    turno ^= 1; if (turno) vc_graba = 0;
}
#endif
