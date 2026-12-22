/* Cerrojo del motor (bloquear y soltar): en la Vita Enter/LeaveCriticalSection no hacen nada, pero se llegaba a ellas con
   una llamada indirecta en cada liberacion de memoria. engine_over.sh pone estas en su lugar. */
#include "../x86rt.h"
uint64_t f_2a2ab10(uint32_t esp, uint32_t ecx, uint32_t edx) { (void)ecx; (void)edx; g_esp = esp + 4u; return 1; }
uint64_t f_2a2ab20(uint32_t esp, uint32_t ecx, uint32_t edx) { (void)ecx; (void)edx; g_esp = esp + 4u; return 0; }
