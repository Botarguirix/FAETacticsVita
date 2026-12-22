/* El juego elige los dibujos de los botones por el nombre del mando, y ya trae los de PlayStation (ui_button_psx).
   gamepad_get_description(resultado, self, other, argc, args) responde como un DualShock 4. engine_over.sh la pone. */
#include "../x86rt.h"
extern uint64_t f_2995df0(uint32_t, uint32_t, uint32_t);
int vr_botones_xbox;   /* MODS: botones con los dibujos de Xbox (los originales) */
uint64_t f_2b23800(uint32_t esp, uint32_t ecx, uint32_t edx) {
    static const char ps[] = "Sony DualShock 4", xbox[] = "XInput Gamepad"; const char *name = vr_botones_xbox ? xbox : ps; (void)ecx; (void)edx;
    const uint32_t res = LD32(esp + 4), sp = (esp - 32u) & ~15u;
    ST32(sp, res); ST32(sp + 4, (uint32_t)(uintptr_t)name); f_2995df0(sp - 4, 0, 0); g_esp = esp + 4u; return 0;
}
