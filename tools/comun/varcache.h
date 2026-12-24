/* Leer una variable de GML sin buscarla cada vez. En este juego la tabla directa de cada instancia (self+4) esta siempre
   vacia, asi que cada lectura era una llamada virtual y una busqueda en un mapa. Aqui se recuerda donde esta cada valor:
   el motor no los mueve mientras existen. Cuando libera alguno (variables.c, vc_gen) lo recordado deja de valer.
   La usa el codigo que pasa por tools/aligera.py. */
#pragma once
#include "../x86rt.h"
/* clave = numero de variable | generacion << 13: con una sola comparacion se sabe si es la variable y si sigue valiendo. Mientras un
   evento se graba (ca_graba), vc_clave es una que no tiene nadie: todas las lecturas pasan por vc_lento, que apunta lo que toca */
typedef struct { uint32_t self, clave, p, id; } vc_e;
#define VC_IDS 0x2000u
#define VC_GMAX 0x7ffffu
#define VC_CLAVE(id) ((id) | vc_gen << 13)
#define VC_VALE(e) ((e)->self && (e)->id < VC_IDS && (e)->clave == VC_CLAVE((e)->id))
#define VC_N 32768u  /* en combate hay ~400 casillas con sus variables: con 4096 se pisaban */
#define VC_SITIO(self, id) (((((self) * 0x85ebca6bu) >> 17) + (id)) & (VC_N - 1u))  /* las de un objeto, seguidas */
extern X86_TLS vc_e vc[VC_N];
extern volatile uint32_t vc_gen, vc_clave;  /* vc_clave: vc_gen << 13, o ninguna mientras se graba */
void vc_pon_clave(void);
uint32_t vc_lento(uint32_t vt4, uint32_t self, uint32_t nada, uint32_t esp);  /* el numero de variable, en [esp] */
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
uint32_t yyvar2(uint32_t self, uint32_t id, uint32_t esp), vc_lee2(uint32_t v, uint32_t i, uint32_t esp), vc_escribe2(uint32_t i, uint32_t esp), vc_compara2(uint32_t a, uint32_t b, uint32_t esp);
#endif
#ifdef X86_TRACE_ON  /* arnes: avisa si alguna vez la tabla directa no esta vacia */
void vc_contabla(uint32_t t);
static inline int vc_sintabla(uint32_t t) { if (t) vc_contabla(t); return !t; }
#define VC_SINTABLA(zf, t) vc_sintabla(t)
#else
#define VC_SINTABLA(zf, t) 1
#endif
#define VC_KIND(v) (LD32((v) + 0xcu) & 0xffffffu)
#ifdef __vita__
#define VC_D(p) (*(const double *)(uintptr_t)(p))
#else
#define VC_D(p) LDD(p)
#endif
#if !defined VC_FUERA || defined VC_AQUI
#ifdef VC_AQUI
#define VC_IN
#else
#define VC_IN static inline __attribute__((always_inline))
#endif
/* self y variable (en [esp]); vt4: donde esta la funcion del motor. Sale lo mismo que daria ella */
#if defined VC_AQUI && defined __vita__ && !defined VC_BANCO
/* ~60.000 lecturas por fotograma: lo mismo que la de abajo, a mano, sin guardar registros (r0 vt4, r1 self, r2 id, r3 esp) */
__attribute__((naked)) uint32_t yyvar(uint32_t vt4, uint32_t self, uint32_t id, uint32_t esp) {
    __asm__ volatile(
        "movw r0, #0xca6b\n movt r0, #0x85eb\n mul r0, r1, r0\n"
        "movw ip, #:lower16:vc\n movt ip, #:upper16:vc\n"
        "add r0, r2, r0, lsr #17\n ubfx r0, r0, #0, #15\n add ip, ip, r0, lsl #4\n"
        "ldr r0, [ip]\n cmp r0, r1\n bne 1f\n"
        "movw r0, #:lower16:vc_clave\n movt r0, #:upper16:vc_clave\n ldr r0, [r0]\n orr r2, r2, r0\n"
        "ldr r0, [ip, #4]\n cmp r0, r2\n bne 1f\n"
        "ldr r0, [ip, #8]\n bx lr\n"
        "1: ldr r0, [r1]\n adds r0, r0, #4\n b.w vc_lento\n");  /* r2 ya no es el numero: vc_lento lo lee de [esp] */
}
#else
VC_IN uint32_t yyvar(uint32_t vt4, uint32_t self, uint32_t id, uint32_t esp) {
#ifdef VC_BANCO
    vc_n++; if (vc_graba < VC_TRAZA) { vc_tz[vc_graba][0] = self; vc_tz[vc_graba++][1] = id; }
#endif
    vc_e *e = &vc[VC_SITIO(self, id)];
    if (__builtin_expect(e->self == self && e->clave == (id | vc_clave), 1)) { vc_check(e->p, LD32(vt4), self, esp); return e->p; }
    return vc_lento(vt4, self, id, esp);
}
#endif

#if defined VC_AQUI && defined __vita__ && !defined VC_BANCO
__attribute__((naked)) uint32_t yyvar2(uint32_t self, uint32_t id, uint32_t esp) {  /* r0 self, r1 id, r2 esp */
    __asm__ volatile(
        "movw r3, #0xca6b\n movt r3, #0x85eb\n mul r3, r0, r3\n"
        "movw ip, #:lower16:vc\n movt ip, #:upper16:vc\n"
        "add r3, r1, r3, lsr #17\n ubfx r3, r3, #0, #15\n add ip, ip, r3, lsl #4\n"
        "ldr r3, [ip]\n cmp r3, r0\n bne 1f\n"
        "movw r3, #:lower16:vc_clave\n movt r3, #:upper16:vc_clave\n ldr r3, [r3]\n orr r1, r1, r3\n"
        "ldr r3, [ip, #4]\n cmp r3, r1\n bne 1f\n"
        "ldr r0, [ip, #8]\n bx lr\n"
        "1: ubfx r1, r1, #0, #13\n str r1, [r2]\n mov r3, r2\n mov r1, r0\n ldr r0, [r0]\n adds r0, r0, #4\n b.w vc_lento\n");  /* (vt4, self, nada, esp) */
}
#else
VC_IN uint32_t yyvar2(uint32_t self, uint32_t id, uint32_t esp) { ST32(esp, id); return yyvar(LD32(self) + 4u, self, id, esp); }
#endif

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
        /* los valores estan alineados: leerlos directamente en la FPU ahorra pasarlos por los registros */
        const double d = VC_D(a) - VC_D(b), m = VC_D(esp + 8u); uint32_t r = 0u; uint64_t q = 0;
        if (!(__builtin_fabs(d) <= m)) { memcpy(&q, &d, 8); r = (int64_t)q < 0 ? 0xffffffffu : 1u; }
        /* con infinito o NaN ninguna de las tres se cumple con seguridad: a la funcion */
        if (__builtin_expect(((uint32_t)(q >> 32) & 0x7ff00000u) != 0x7ff00000u, 1)) {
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
/* Los de tools/aligera.py (junta): lo mismo, con los valores en registros. Lo raro se pone en la pila como antes y sigue el camino de siempre */
VC_IN uint32_t vc_lee2(uint32_t v, uint32_t i, uint32_t esp) {  /* lista v, elemento el numero que hay en i */
#if defined __vita__ && !defined VARIABLES_PRUEBA
    if (__builtin_expect(!VC_KIND(i) && VC_KIND(v) == 2u, 1)) {
        const double d = VC_D(i); const uint32_t a = LD32(v);
        if (d >= 0.0 && d < 32000.0 && a && LD32(a + 8u)) { const uint32_t p = vc_hueco(a, (uint32_t)(int32_t)d); if (__builtin_expect(p != 0u, 1)) return p; }
    }
#endif
    ST32(esp, i); const uint32_t n = (uint32_t)CVTT(__builtin_expect(!VC_KIND(i), 1) ? VC_D(i) : vc_numero(esp));
    ST32(esp, n); return vc_lee(v, esp);
}
VC_IN uint32_t vc_escribe2(uint32_t i, uint32_t esp) {  /* la lista, en [esp] */
    if (__builtin_expect(!VC_KIND(i), 1)) ST32(esp + 4u, (uint32_t)CVTT(VC_D(i)));
    else { const uint32_t v = LD32(esp); ST32(esp, i); const uint32_t n = (uint32_t)CVTT(vc_numero(esp)); ST32(esp, v); ST32(esp + 4u, n); }
    return vc_escribe(esp);
}
VC_IN uint32_t vc_compara2(uint32_t a, uint32_t b, uint32_t esp) {  /* el margen es siempre el del motor (0x2efc440) */
#if defined __vita__ && !defined VARIABLES_PRUEBA
    if (__builtin_expect(!(VC_KIND(a) | VC_KIND(b)), 1)) {
        const double d = VC_D(a) - VC_D(b), m = VC_D(D(0x2efc440u)); if (__builtin_fabs(d) <= m) return 0u;
        if (__builtin_expect(__builtin_fabs(d) <= 1.7976931348623157e308, 1)) return d < 0.0 ? 0xffffffffu : 1u;
    }
#endif
    ST32(esp, a); ST32(esp + 4u, b); ST64(esp + 8u, LD64(D(0x2efc440u))); return vc_compara(esp);
}
uint64_t f_401070(uint32_t, uint32_t, uint32_t);
VC_IN void vc_vacia(uint32_t v, uint32_t esp) {  /* soltar un valor temporal y dejarlo indefinido */
    if (!((LD32(v + 0xcu) + 0xffffffu) & 0xfffffcu)) { ST32(esp, v); f_401070(esp - 4u, 0, 0); }
    ST32(v + 8u, 0u); ST32(v + 0xcu, 5u); ST32(v, 0u);
}
#endif
