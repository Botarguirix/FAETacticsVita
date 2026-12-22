/* Lo mas llamado al ejecutar GML, en C directo en vez de x86 traducido: la busqueda de una variable en el mapa de una
   instancia (tabla hash "Robin Hood" de 12 bytes por hueco: valor, clave, hash) y la division con signo de la CRT, que el
   traductor hacia en 64 bits (la Vita no divide por hardware). engine_over.sh las pone en lugar de las del motor.
   Con -DVARIABLES_PRUEBA (arnes de PC) cada respuesta se compara con la del motor. */
#include "../x86rt.h"
extern uint64_t orig_2978f80(uint32_t, uint32_t, uint32_t), orig_2979f90(uint32_t, uint32_t, uint32_t), orig_2be2bdb(uint32_t, uint32_t, uint32_t);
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
