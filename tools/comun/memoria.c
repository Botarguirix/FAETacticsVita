/* Memoria pequena del motor (textos, listas, valores): GameMaker busca el bloque con una busqueda binaria al soltarlo y pone
   cabeceras; aqui, listas de huecos por tamano. Paginas de 32 KiB de un solo tamano (de 16 en 16 bytes hasta 512); de quien es
   una direccion se sabe por su pagina. Lo grande, y lo que ya era del motor, sigue por el camino de siempre. */
#include <string.h>
#include "../x86rt.h"
#define ORIG(a) extern uint64_t orig_##a(uint32_t, uint32_t, uint32_t)
ORIG(29d20b0); ORIG(29d2240); ORIG(29d24a0); ORIG(29d23d0); ORIG(2c0fade); ORIG(2bfa5ea);
extern uint64_t f_2be9dcc(uint32_t, uint32_t, uint32_t);
#define PG 15
#define TOPE 512u
static uint8_t cls[1u << (32 - PG)];     /* pagina -> tamano/16, o 0 si no es nuestra */
static uint32_t libre[TOPE / 16 + 1], trozo, trozo_fin; uint32_t mem_paginas;
#ifdef __vita__
#define CIERRA() ((void)0)
#define ABRE() ((void)0)
#else
static volatile int cerrojo;             /* en el PC el motor tiene mas hilos */
#define CIERRA() while (__sync_lock_test_and_set(&cerrojo, 1)) __asm__ volatile("pause")
#define ABRE() __sync_lock_release(&cerrojo)
#endif
static int nueva_pagina(uint32_t c, uint32_t esp) {
    if (trozo == trozo_fin) {
        const uint32_t n = 16u << PG, r0 = g_r[0], r1 = g_r[1], r2 = g_r[2], r3 = g_r[3], r4 = g_r[4];
        const uint32_t sp = esp - 64u; ST32(sp, n + (1u << PG)); const uint32_t p = (uint32_t)f_2be9dcc(sp - 4u, 0, 0);
        g_r[0] = r0; g_r[1] = r1; g_r[2] = r2; g_r[3] = r3; g_r[4] = r4;
        if (!p) return 0;
        trozo = (p + (1u << PG) - 1u) & ~((1u << PG) - 1u); trozo_fin = trozo + n;
    }
    const uint32_t a = trozo, k = c * 16u; trozo += 1u << PG; cls[a >> PG] = (uint8_t)c; mem_paginas++;
    uint32_t h = 0; for (uint32_t i = (1u << PG) / k; i--;) { ST32(a + i * k, h); h = a + i * k; }
    libre[c] = h; return 1;
}
uint32_t mem_toma(uint32_t n, uint32_t esp) {   /* 0: no cabe aqui */
    if (n > TOPE) return 0;
    const uint32_t c = n ? (n + 15u) >> 4 : 1u; CIERRA();
    if (!libre[c] && !nueva_pagina(c, esp)) { ABRE(); return 0; }
    const uint32_t p = libre[c]; libre[c] = LD32(p); ABRE(); return p;
}
uint32_t mem_cabe(uint32_t p) { return cls[p >> PG] * 16u; }  /* lo que cabe en ese bloque; 0: no es de aqui */
int mem_suelta(uint32_t p) {                    /* 0: no es de aqui */
    const uint32_t c = cls[p >> PG]; if (!c) return 0;
    CIERRA(); ST32(p, libre[c]); libre[c] = p; ABRE(); return 1;
}
uint64_t f_29d20b0(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* reservar(tamano, archivo, linea, a cero) */
    const uint32_t n = LD32(esp + 4), p = n ? mem_toma(n, esp) : 0;
    if (!p) return orig_29d20b0(esp, ecx, edx);
    /* el sobrante, siempre a cero: si luego crece dentro del mismo hueco, el motor espera ceros en lo nuevo */
    if (LD8(esp + 16)) memset(P(p), 0, cls[p >> PG] * 16u); else memset(P(p + n), 0, cls[p >> PG] * 16u - n);
    g_esp = esp + 4u; return p;
}
uint64_t f_29d2240(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* soltar(p) */
    const uint32_t p = LD32(esp + 4); if (p && !mem_suelta(p)) return orig_29d2240(esp, ecx, edx);
    g_esp = esp + 4u; return 0;
}
uint64_t f_29d24a0(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* cambiar de tamano(p, tamano, archivo, linea, _) */
    const uint32_t p = LD32(esp + 4), n = LD32(esp + 8), old = p ? cls[p >> PG] * 16u : 0u;
    if (!old) return orig_29d24a0(esp, ecx, edx);
    if (!n) { mem_suelta(p); g_esp = esp + 4u; return 0; }
    if (n <= old) { g_esp = esp + 4u; return p; }
    const uint32_t sp = esp - 64u; ST32(sp, n); ST32(sp + 4, LD32(esp + 12)); ST32(sp + 8, LD32(esp + 16)); ST32(sp + 12, 1);
    const uint32_t r0 = g_r[0], r1 = g_r[1], r2 = g_r[2], r3 = g_r[3], r4 = g_r[4];
    const uint32_t q = (uint32_t)f_29d20b0(sp - 4u, 0, 0);
    g_r[0] = r0; g_r[1] = r1; g_r[2] = r2; g_r[3] = r3; g_r[4] = r4;
    if (q) { memcpy(P(q), P(p), old); mem_suelta(p); }
    g_esp = esp + 4u; return q;
}
uint64_t f_2c0fade(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* operator new */
    const uint32_t p = mem_toma(LD32(esp + 4), esp); if (!p) return orig_2c0fade(esp, ecx, edx);
    g_esp = esp + 4u; return p;
}
uint64_t f_2bfa5ea(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* free de la CRT (tambien delete) */
    const uint32_t p = LD32(esp + 4); if (p && !mem_suelta(p)) return orig_2bfa5ea(esp, ecx, edx);
    g_esp = esp + 4u; return 0;
}
uint64_t f_29d23d0(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* lo dio esta memoria? */
    const uint32_t p = LD32(esp + 4); if (!cls[p >> PG]) return orig_29d23d0(esp, ecx, edx);
    g_esp = esp + 4u; return 1;
}
/* memcpy/memmove y memset de la CRT del juego: la original cuenta con SSE, que aqui se imita de 16 en 16 bytes */
uint64_t f_2bdf6e0(uint32_t esp, uint32_t ecx, uint32_t edx) {
    const uint32_t d = LD32(esp + 4), s = LD32(esp + 8), n = LD32(esp + 12); (void)ecx; (void)edx;
    if (d - s >= n && s - d >= n) memcpy(P(d), P(s), n); else memmove(P(d), P(s), n);
    g_esp = esp + 4u; return d;
}
uint64_t f_2be0030(uint32_t esp, uint32_t ecx, uint32_t edx) {
    const uint32_t d = LD32(esp + 4); (void)ecx; (void)edx;
    memset(P(d), LD8(esp + 8), LD32(esp + 12)); g_esp = esp + 4u; return d;
}
