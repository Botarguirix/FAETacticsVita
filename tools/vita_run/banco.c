/* Banco de pruebas de la consola (una vez, al primer aviso del medidor): cuanto cuesta traer codigo que no cabe en la cache de
   instrucciones, pasar datos entre la coma flotante y los enteros, y las funciones en C mas usadas. */
#include <psp2/kernel/processmgr.h>
#include "vr.h"
#define BLOQUE(n, k) __attribute__((naked, noinline, target("arm"))) static void n(void) { __asm__ volatile(".rept " #k "\n add r0, r0, #1\n eor r1, r1, r0\n .endr\n bx lr\n"); }
BLOQUE(c8, 1024) BLOQUE(c24, 3072) BLOQUE(c64, 8192) BLOQUE(c256, 32768) BLOQUE(c4096, 524288)
#define T() sceKernelGetProcessTimeLow()
uint64_t f_401570(uint32_t, uint32_t, uint32_t), f_403700(uint32_t, uint32_t, uint32_t), f_42b480(uint32_t, uint32_t, uint32_t), f_29afee0(uint32_t, uint32_t, uint32_t),
    f_4032e0(uint32_t, uint32_t, uint32_t), f_401070(uint32_t, uint32_t, uint32_t), f_2997110(uint32_t, uint32_t, uint32_t);
void vc_vacia(uint32_t, uint32_t);
void vr_banco(void) {
    static int ya; if (ya++) return;
    static uint32_t m[4096] __attribute__((aligned(16))); const uint32_t b = (uint32_t)(uintptr_t)m, esp = b + 8192u, v = b + 12288u; uint32_t t;
#define CODIGO(f, veces, kb) f(); t = T(); for (int i = 0; i < veces; i++) f(); t = T() - t; vr_log("banco codigo %d KB: %.2f ciclos por instruccion\n", kb, t * 444.0 / ((double)veces * kb * 256))
    CODIGO(c8, 256, 8); CODIGO(c24, 80, 24); CODIGO(c64, 32, 64); CODIGO(c256, 8, 256); CODIGO(c4096, 1, 4096);
#define MIDE(que, x) t = T(); for (uint32_t i = 0; i < 20000u; i++) { x; } t = T() - t; vr_log("banco %s: %.0f ciclos\n", que, t * 444.0 / 20000)
    ST32(v + 8u, 0); ST32(v + 0xcu, 0); STD(v, 5.0); ST32(v + 24u, 0); ST32(v + 28u, 0); STD(v + 16u, 7.0);
    MIDE("vacio", __asm__ volatile(""));
    MIDE("double guardado y leido como dos enteros", STD(v + 64u, (double)i); __asm__ volatile("" ::: "memory"); m[0] += LD32(v + 64u) + LD32(v + 68u); __asm__ volatile("" ::: "memory"));
    MIDE("asignar numero", ST32(esp + 4u, v); f_401570(esp, v + 32u, 0));
    MIDE("copiar numero", ST32(esp + 4u, v); f_403700(esp, v + 32u, 0));
    MIDE("valor menos entero", ST32(esp + 4u, v + 32u); ST32(esp + 8u, v); ST32(esp + 12u, 3); f_42b480(esp, 0, 0));
    MIDE("comparar", ST32(esp + 4u, v); ST32(esp + 8u, v + 16u); STD(esp + 12u, 1e-5); f_29afee0(esp, 0, 0));
    MIDE("vaciar", vc_vacia(v + 32u, esp));
    ST32(v + 48u, 0); ST32(v + 56u, 0); ST32(v + 60u, 5u);
    MIDE("lista de 6: crearla y soltarla", ST32(esp + 4u, v + 48u); for (uint32_t k = 0; k < 6; k++) { ST32(esp + 8u, k); f_2997110(esp, 0, 0); } f_401070(esp, 0, 0); ST32(v + 60u, 5u));
}
