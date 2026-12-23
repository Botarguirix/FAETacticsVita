/* Redondeos de la CRT de Windows (llegaban hechos a trozos, con varias llamadas y la FPU x87 imitada) y la mezcla de dos
   colores que usa cada letra. Al par mas cercano, como el original. Con -DVARIABLES_PRUEBA se compara con la original. */
#include "../x86rt.h"
#define ORIG(a) extern uint64_t orig_##a(uint32_t, uint32_t, uint32_t)
ORIG(2bef024); ORIG(2c0366f); ORIG(2c10040); ORIG(2ab0490);
#define MAGICO 6755399441055744.0  /* 2^52 + 2^51: al sumarlo, los 32 bits bajos son el entero redondeado */
static inline int32_t cerca(double x) { union { double d; int32_t i[2]; } u; volatile double t = x + MAGICO; u.d = t; return u.i[0]; }
#ifdef VARIABLES_PRUEBA
void h2_log(const char *f, ...); static uint32_t mat_n, mat_mal;
static void cuenta(int mal, const char *que, double x) {
    if (mal && mat_mal++ < 20) h2_log("mates: %s distinto con %.17g\n", que, x);
    if (++mat_n % 200000 == 0) h2_log("mates: %u comparadas, %u distintas\n", (unsigned)mat_n, (unsigned)mat_mal);
}
#endif
uint64_t f_2bef024(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* lrint(x) */
    const double x = LDD(esp + 4); if (!(x > -2147483000.0 && x < 2147483000.0)) return orig_2bef024(esp, ecx, edx);
    const int32_t r = cerca(x);
#ifdef VARIABLES_PRUEBA
    cuenta((int32_t)orig_2bef024(esp, ecx, edx) != r, "lrint", x);
#endif
    g_esp = esp + 4u; return (uint64_t)(int64_t)r;
}
uint64_t f_2c0366f(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* rint(x): queda en la pila de la FPU */
    const double x = LDD(esp + 4); if (!(x > -2147483000.0 && x < 2147483000.0)) return orig_2c0366f(esp, ecx, edx);
    const double r = __builtin_copysign((double)cerca(x), x);
#ifdef VARIABLES_PRUEBA
    orig_2c0366f(esp, ecx, edx); cuenta(ST(0) != r, "rint", x); FPOP();
#endif
    FPUSH(r); g_esp = esp + 4u; return 0;
}
uint64_t f_2c10040(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* a entero, cortando: lo coge de la pila de la FPU */
    const double x = ST(0); if (!(x > -2147483000.0 && x < 2147483000.0)) return orig_2c10040(esp, ecx, edx);
    const int32_t r = (int32_t)x;
#ifdef VARIABLES_PRUEBA
    const uint32_t top = g_ftop; cuenta((int32_t)orig_2c10040(esp, ecx, edx) != r, "a entero", x); g_ftop = top;
#endif
    FPOP(); g_esp = esp + 4u; return (uint64_t)(int64_t)r;
}
uint64_t f_2ab0490(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* mezcla(color a, color b, t) */
    const uint32_t a = LD32(esp + 4), b = LD32(esp + 8); const float t = LDF(esp + 12); uint32_t r;
    if (a == b && t >= 0.0f && t <= 1.0f) r = a & 0xffffffu;  /* lo normal: letra de un solo color */
    else {
        const float u = 1.0f - t; r = 0;
        for (int s = 16; s >= 0; s -= 8) {
            volatile float p = (float)((a >> s) & 255u) * u, q = (float)((b >> s) & 255u) * t, m = p + q; r = r << 8 | ((uint32_t)cerca(m) & 255u);
        }
    }
#ifdef VARIABLES_PRUEBA
    cuenta((uint32_t)orig_2ab0490(esp, ecx, edx) != r, "mezcla", t);
#endif
    g_esp = esp + 4u; return r;
}
