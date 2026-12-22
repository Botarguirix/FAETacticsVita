/* 0x2b02030: "hay que relanzar el juego desde el cliente de Steam?". En la Vita no hay cliente: no se relanza, y el juego sigue
   como cuando Steam no esta disponible (sin logros). engine_over.sh la pone en lugar de la del motor. */
#include "../x86rt.h"
uint64_t f_2b02030(uint32_t esp, uint32_t ecx, uint32_t edx) { (void)ecx; (void)edx; g_esp = esp + 4u; return 0; }
/* 0x2b25fb0: steam_initialised(). steam_check_script cierra el juego si es falso y, si es cierto, solo usa Steam para los logros
   cuando steam_stats_ready() tambien lo es (aqui, nunca). f(RValue *resultado, self, other, argc, args) */
uint64_t f_2b25fb0(uint32_t esp, uint32_t ecx, uint32_t edx) { (void)ecx; (void)edx; uint32_t r = LD32(esp + 4); STD(r, 1.0); ST32(r + 12, 0); g_esp = esp + 4u; return 0; }
