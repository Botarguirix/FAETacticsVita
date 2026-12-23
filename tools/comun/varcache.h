/* Leer una variable de GML sin buscarla cada vez. En este juego la tabla directa de cada instancia (self+4) esta siempre
   vacia, asi que cada lectura era una llamada virtual y una busqueda en un mapa. Aqui se recuerda donde esta cada valor:
   el motor no los mueve mientras existen. Cuando libera alguno (variables.c, vc_gen) lo recordado deja de valer.
   La usa el codigo que pasa por tools/aligera.py. */
#pragma once
#include "../x86rt.h"
typedef struct { uint32_t self, id, gen, p; } vc_e;
#define VC_N 32768u  /* en combate hay ~400 casillas con sus variables: con 4096 se pisaban */
#define VC_SITIO(self, id) ((((id) * 0x9e3779b1u) ^ ((self) * 0x85ebca6bu)) >> 17)
extern X86_TLS vc_e vc[VC_N];
extern volatile uint32_t vc_gen;
uint32_t vc_miss(vc_e *e, uint32_t t, uint32_t self, uint32_t esp);
/* calma.c: mientras un evento se graba (ca_graba: su objeto), todo lo que toca fuera de sus variables */
extern uint32_t ca_graba; void ca_toca(uint32_t p, uint32_t v, uint32_t a, uint32_t d), ca_elem(uint32_t v, uint32_t i), ca_raro(const char *que);
#ifdef VARCACHE_PRUEBA
void vc_check(uint32_t p, uint32_t t, uint32_t self, uint32_t esp);
#else
#define vc_check(p, t, self, esp) ((void)0)
#endif
/* --- casos comunes de valores.c y variables.c dentro del propio guion, sin llamada. esp: el del guion justo antes de
   llamar (los argumentos empiezan en [esp]). Lo que no es comun llama a la funcion de siempre. --- */
uint64_t f_4032e0(uint32_t, uint32_t, uint32_t), f_29afee0(uint32_t, uint32_t, uint32_t), f_2998c70(uint32_t, uint32_t, uint32_t), f_2997110(uint32_t, uint32_t, uint32_t);
#ifdef VARIABLES_PRUEBA
void vc_igual(int mal, const char *que);
#define VC_IGUAL(mal, que) vc_igual(mal, que)
#else
#define VC_IGUAL(mal, que) ((void)0)
#endif
/* En la Vita (VC_FUERA) estos casos van en funciones sueltas y compartidas (variables.c): metidos en cada guion eran algo
   mas cortos de camino, pero el codigo ocupaba el doble y el bucle de una casilla no cabia en la cache de 32 KiB. */
#ifdef VC_FUERA
uint32_t yyvar(uint32_t vt4, uint32_t self, uint32_t id, uint32_t esp), vc_lee(uint32_t ecx, uint32_t esp), vc_escribe(uint32_t esp), vc_compara(uint32_t esp);
double vc_numero(uint32_t esp);
void vc_vacia(uint32_t v, uint32_t esp);
#endif
#ifdef X86_TRACE_ON  /* arnes: avisa si alguna vez la tabla directa no esta vacia */
void vc_contabla(uint32_t t);
static inline int vc_sintabla(uint32_t t) { if (t) vc_contabla(t); return !t; }
#define VC_SINTABLA(zf, t) vc_sintabla(t)
#else
#define VC_SINTABLA(zf, t) 1
#endif
#define VC_KIND(v) (LD32((v) + 0xcu) & 0xffffffu)
#if !defined VC_FUERA || defined VC_AQUI
#ifdef VC_AQUI
#define VC_IN
#else
#define VC_IN static inline __attribute__((always_inline))
#endif
/* self y variable (en [esp]); vt4: donde esta la funcion del motor. Sale lo mismo que daria ella */
VC_IN uint32_t yyvar(uint32_t vt4, uint32_t self, uint32_t id, uint32_t esp) {
#ifdef VC_BANCO
    vc_n++; if (vc_graba < VC_TRAZA) { vc_tz[vc_graba][0] = self; vc_tz[vc_graba++][1] = id; }
#endif
    vc_e *e = &vc[VC_SITIO(self, id)];
    if (__builtin_expect(e->self == self && e->id == id && e->gen == vc_gen, 1)) { vc_check(e->p, LD32(vt4), self, esp); if (__builtin_expect(ca_graba, 0) && self != ca_graba) ca_toca(e->p, 0, 0, 0); return e->p; }
    const uint32_t p = vc_miss(e, LD32(vt4), self, esp); if (__builtin_expect(ca_graba, 0) && self != ca_graba) ca_toca(p, 0, 0, 0);
    return p;
}

static inline __attribute__((always_inline)) uint32_t vc_hueco(uint32_t a, uint32_t i) {  /* elemento i de la fila 0, o 0 */
    if (i < 32000u && (int32_t)LD32(a + 0x10u) > 0) { const uint32_t r = LD32(a + 4u); if ((int32_t)i < (int32_t)LD32(r)) return LD32(r + 4u) + i * 16u; }
    return 0u;
}
VC_IN uint32_t vc_lee(uint32_t ecx, uint32_t esp) {  /* f_4032e0 */
    if (__builtin_expect(VC_KIND(ecx) == 2u, 1)) {
        const uint32_t a = LD32(ecx);
        if (a && LD32(a + 8u)) { const uint32_t p = vc_hueco(a, LD32(esp)); if (__builtin_expect(p != 0u, 1)) { VC_IGUAL((uint32_t)f_4032e0(esp - 4u, ecx, 0) != p, "leer lista"); return p; } }
    }
    return (uint32_t)f_4032e0(esp - 4u, ecx, 0);
}
VC_IN uint32_t vc_escribe(uint32_t esp) {  /* f_2997110 */
    const uint32_t v = LD32(esp);
    if (__builtin_expect(ca_graba, 0)) { const uint32_t p = (uint32_t)f_2997110(esp - 4u, 0, 0); ca_elem(v, LD32(esp + 4u)); return p; }
    if (__builtin_expect(VC_KIND(v) == 2u, 1)) {
        const uint32_t a = LD32(v);
        if (a && LD32(a + 8u) == v) { const uint32_t p = vc_hueco(a, LD32(esp + 4u)); if (__builtin_expect(p != 0u, 1)) { VC_IGUAL((uint32_t)f_2997110(esp - 4u, 0, 0) != p, "escribir lista"); return p; } }
    }
    return (uint32_t)f_2997110(esp - 4u, 0, 0);
}
VC_IN uint32_t vc_compara(uint32_t esp) {  /* f_29afee0 */
    const uint32_t a = LD32(esp), b = LD32(esp + 4u);
    if (__builtin_expect(!(VC_KIND(a) | VC_KIND(b)), 1)) {
        const double d = LDD(a) - LDD(b), m = LDD(esp + 8u);
        /* con infinito o NaN ninguna de las tres se cumple con seguridad: a la funcion */
        if (__builtin_expect(__builtin_fabs(d) <= 1.7976931348623157e308, 1)) {
            const uint32_t r = __builtin_fabs(d) <= m ? 0u : d > 0.0 ? 1u : 0xffffffffu;
            VC_IGUAL((uint32_t)f_29afee0(esp - 4u, 0, 0) != r, "comparar"); return r;
        }
    }
    return (uint32_t)f_29afee0(esp - 4u, 0, 0);
}
VC_IN double vc_numero(uint32_t esp) {  /* f_2998c70, ya fuera de la pila de la FPU */
    const uint32_t v = LD32(esp);
    if (__builtin_expect(!VC_KIND(v), 1)) return LDD(v);
    f_2998c70(esp - 4u, 0, 0); const double r = ST(0); FPOP(); return r;
}
uint64_t f_401070(uint32_t, uint32_t, uint32_t);
VC_IN void vc_vacia(uint32_t v, uint32_t esp) {  /* soltar un valor temporal y dejarlo indefinido */
    if (!((LD32(v + 0xcu) + 0xffffffu) & 0xfffffcu)) { ST32(esp, v); f_401070(esp - 4u, 0, 0); }
    ST32(v + 8u, 0u); ST32(v + 0xcu, 5u); ST32(v, 0u);
}
#endif
