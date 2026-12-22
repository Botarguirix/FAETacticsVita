/* Textos: el juego dibuja letra a letra con string_char_at, que recorre el texto entero para medirlo y otra vez hasta la letra.
   Aqui, el mismo resultado sin medirlo. engine_over.sh pone estas funciones en lugar de las del motor. Con -DCADENAS_PRUEBA
   (arnes de PC) cada respuesta se compara con la del motor. */
#include <string.h>
#include "../x86rt.h"
extern uint64_t f_299a670(uint32_t, uint32_t, uint32_t), f_299a2b0(uint32_t, uint32_t, uint32_t), f_2995df0(uint32_t, uint32_t, uint32_t);
extern uint64_t orig_29b3990(uint32_t, uint32_t, uint32_t);
/* bytes de una letra, con las mismas cuentas que el motor */
static inline uint32_t step(uint8_t c) { return c < 0x80 ? 1 : (c & 0xF8) == 0xF0 ? 4 : c & 0x20 ? 3 : 2; }
#ifdef CADENAS_PRUEBA
extern uint64_t orig_29b67f0(uint32_t, uint32_t, uint32_t); void h2_log(const char *f, ...); uint32_t cad_n, cad_mal;
#endif
uint64_t f_29b67f0(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* letras de un texto UTF-8 */
    (void)ecx; (void)edx; const uint8_t *s = P(LD32(esp + 4)); uint32_t n = 0; while (*s) { s += step(*s); n++; }
#ifdef CADENAS_PRUEBA
    if ((uint32_t)orig_29b67f0(esp, ecx, edx) != n) { cad_mal++; h2_log("cadenas: largo distinto\n"); }
#endif
    g_esp = esp + 4u; return n;
}
uint64_t f_29b3990(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* string_char_at(resultado, self, other, argc, args) */
    const uint32_t res = LD32(esp + 4), args = LD32(esp + 20), sp = (esp - 64u) & ~15u; uint32_t out = sp + 16;
    ST32(sp, args); ST32(sp + 4, 1); int32_t i = (int32_t)(uint32_t)f_299a2b0(sp - 4, 0, 0) - 1; if (i < 0) i = 0;
    ST32(sp, args); ST32(sp + 4, 0); const uint32_t q = (uint32_t)f_299a670(sp - 4, 0, 0); uint8_t c[4] = {0};
    if (q) {
        const uint8_t *s = P(q); while (i > 0 && *s) { s += step(*s); i--; }
        if (*s) {
            const uint32_t k = step(*s);  /* lo que no sea UTF-8 normal de 1 a 3 bytes, como siempre */
            if (k == 4 || (k > 1 && (*s < 0xC2 || (s[1] & 0xC0) != 0x80)) || (k == 3 && ((s[2] & 0xC0) != 0x80 || (*s == 0xE0 && s[1] < 0xA0)))) return orig_29b3990(esp, ecx, edx);
            memcpy(c, s, k);
        }
    }
#ifdef CADENAS_PRUEBA
    uint64_t r = orig_29b3990(esp, ecx, edx); const char *o = P(LD32(LD32(res))); if (strcmp(o, (const char *)c)) { cad_mal++; h2_log("cadenas: letra distinta\n"); }
    if (++cad_n % 20000 == 0) h2_log("cadenas: %u comparadas, %u distintas\n", (unsigned)cad_n, (unsigned)cad_mal);
    return r;
#else
    memcpy(P(out), c, 4); ST32(sp, res); ST32(sp + 4, out); f_2995df0(sp - 4, 0, 0); g_esp = esp + 4u; return 0;
#endif
}
