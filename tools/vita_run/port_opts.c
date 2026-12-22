/* Menu MODS, dentro del juego: SELECT + START lo abre y lo cierra (mientras, el juego no recibe botones). Cambia al momento.
   - FPS: imagenes por segundo. La logica va siempre a 60 pasos. "60": dibuja siempre; "30 fijos": uno de cada dos pasos;
     "automatico": 60, y baja a 30 (o a 20) solo si va lento. Usa la marca de draw_enable_drawevent de GameMaker.
   - Contador: pasos de juego y dibujos por segundo.
   - Letra: la del juego o cualquier .ttf de app0:fuentes y de ux0:data/faetactics/fuentes (hasta 2 MB cada uno).
   Se guardan en ux0:data/faetactics/opciones.txt. El texto lo pinta gfx.c (vr_ui_text) al presentar. */
#include <stdio.h>
#include <string.h>
#include <psp2/ctrl.h>
#include <psp2/io/dirent.h>
#include <psp2/touch.h>
#include <psp2/kernel/processmgr.h>
#include "vr.h"
#include "rt_native.h"

#define FILE_OPT "ux0:data/faetactics/opciones.txt"
static struct { int skip, fps; } opt = {1, 0};
static int open_, row; char vr_ui_text[400]; volatile int vr_ui_ver;  /* texto a pintar; vacio: nada */
static unsigned steps, draws, f_steps, f_draws;
static const char *const V_SKIP[] = {"60", "AUTOMATICO 60-30", "AUTOMATICO 60-20", "30 FIJOS"}, *const V_ON[] = {"NO", "SI"};

extern char vr_font_path[160]; extern volatile int vr_font_ver;   /* gfx.c la carga */
static struct { char path[120], name[24]; } fonts[48]; static int nfont, font; static char font_want[24];
static void font_scan(const char *dir) {
    SceUID d = sceIoDopen(dir); if (d < 0) return;
    SceIoDirent e; int a = nfont; memset(&e, 0, sizeof e);
    while (nfont < 48 && sceIoDread(d, &e) > 0) {
        size_t n = strlen(e.d_name); if (n < 5 || n > 60 || strcasecmp(e.d_name + n - 4, ".ttf")) continue;
        snprintf(fonts[nfont].path, sizeof fonts[0].path, "%s/%s", dir, e.d_name);
        char *o = fonts[nfont].name; for (size_t i = 0; i < n - 4 && i < 23; i++) { char c = e.d_name[i]; *o++ = c >= 'a' && c <= 'z' ? (char)(c - 32) : c >= ' ' && c <= 'Z' ? c : ' '; } *o = 0; nfont++;
    }
    sceIoDclose(d);
    for (int i = a + 1; i < nfont; i++) for (int j = i; j > a && strcmp(fonts[j].name, fonts[j - 1].name) < 0; j--) { __typeof__(fonts[0]) t = fonts[j]; fonts[j] = fonts[j - 1]; fonts[j - 1] = t; }
}
static void font_apply(void) { snprintf(vr_font_path, sizeof vr_font_path, "%s", font ? fonts[font - 1].path : ""); __sync_synchronize(); vr_font_ver++; }

static void load(void) {
    FILE *f = fopen(FILE_OPT, "r"); if (!f) return;
    int a, b; if (fscanf(f, "%d %d ", &a, &b) == 2) { opt.skip = a >= 0 && a < 4 ? a : 1; opt.fps = b == 1; if (!fgets(font_want, sizeof font_want, f)) font_want[0] = 0; font_want[strcspn(font_want, "\r\n")] = 0; }
    fclose(f);
}
static void save(void) { FILE *f = fopen(FILE_OPT, "w"); if (f) { fprintf(f, "%d %d\n%s\n", opt.skip, opt.fps, font ? fonts[font - 1].name : ""); fclose(f); } }
static void text(void) {
    char t[400]; int n = 0; t[0] = 0;
    if (opt.fps || open_) n += snprintf(t + n, sizeof t - n, "JUEGO %u FPS %u\n", f_steps, f_draws);
    if (open_) snprintf(t + n, sizeof t - n, "\nMODS\n%c FPS: %s\n%c CONTADOR: %s\n%c LETRA: %s\n\nCRUCETA: CAMBIAR  SELECT+START: CERRAR\n",
                        row == 0 ? '>' : ' ', V_SKIP[opt.skip], row == 1 ? '>' : ' ', V_ON[opt.fps], row == 2 ? '>' : ' ', font ? fonts[font - 1].name : "ORIGINAL");
    if (strcmp(t, vr_ui_text)) { strcpy(vr_ui_text, t); vr_ui_ver++; }
}
/* botones de la consola antes de darselos al juego (imports_ext.c); 1: el menu se los queda */
int vr_opt_pad(uint32_t b) {
    static uint32_t old; uint32_t now = b & ~old; old = b;
    const uint32_t both = SCE_CTRL_SELECT | SCE_CTRL_START; static int latch;
    if ((b & both) == both) { if (!latch) { latch = 1; open_ = !open_; if (!open_) save(); text(); } return 1; }
    if (latch) { if (!(b & both)) latch = 0; return 1; }
    if (!open_) return 0;
    int d = now & SCE_CTRL_RIGHT ? 1 : now & SCE_CTRL_LEFT ? -1 : 0;
    if (now & SCE_CTRL_DOWN) row = (row + 1) % 3;
    if (now & SCE_CTRL_UP) row = (row + 2) % 3;
    if (d) { if (row == 0) { static const int O[4] = {0, 3, 1, 2}; int k = 0; while (O[k] != opt.skip) k++; opt.skip = O[(k + 4 + d) % 4]; }  /* 60, 30, automaticos */
         else if (row == 1) opt.fps ^= 1; else { font = (font + nfont + 1 + d) % (nfont + 1); font_apply(); } }
    text(); return 1;
}
void vr_opt_drawn(void) { draws++; }
void vr_opt_rates(unsigned *s, unsigned *d) { *s = f_steps; *d = f_draws; }

/* Pantalla tactil = raton. Un dedo mueve el cursor y pulsa el boton izquierdo; dos dedos, el derecho. Se escribe donde lo haria
   la ventana de Windows: posicion en 0x31d471c/0x31d4720 y las funciones de pulsar y soltar del motor (boton, x, y) */
extern uint64_t f_2b09a60(uint32_t, uint32_t, uint32_t), f_2b09ac0(uint32_t, uint32_t, uint32_t);
static void touch(uint32_t esp) {
    static int down, on, x, y; if (!on) { on = 1; sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START); }
    SceTouchData t; memset(&t, 0, sizeof t); if (sceTouchPeek(SCE_TOUCH_PORT_FRONT, &t, 1) < 0) return;
    int b = open_ ? 0 : t.reportNum >= 2 ? 2 : (int)t.reportNum; if (!b && !down) return;
    if (b) { x = t.report[0].x / 2; y = t.report[0].y / 2 - 2; if (y < 0) y = 0; if (y > 539) y = 539; ST32(D(0x31d471cu), x); ST32(D(0x31d4720u), y); }
    if (b == down || (down == 2 && b == 1)) return;
    uint32_t sp = (esp - 64u) & ~15u; ST32(sp + 4, x); ST32(sp + 8, y);
    if (down) { ST32(sp, down); f_2b09ac0(sp - 4, 0, 0); }
    if (b) { ST32(sp, b); f_2b09a60(sp - 4, 0, 0); }
    down = b;
}
/* una vez por paso, antes de la logica (0x2aaa040 solo se llama desde el bucle principal). engine_over.sh la pone en su lugar */
#define G_FRAME 0x31a1588u  /* fotogramas desde el arranque */
#define G_DRAW 0x31a1577u   /* draw_enable_drawevent */
#define G_T0 0x31a07e8u     /* inicio del paso, en microsegundos */
extern uint64_t orig_2aaa040(uint32_t, uint32_t, uint32_t);
uint64_t f_2aaa040(uint32_t esp, uint32_t ecx, uint32_t edx) {
    static uint64_t last, sec; static int debt, skipped;  /* debt: microsegundos de retraso frente a 60 por segundo */
    uint64_t t = sceKernelGetProcessTimeWide(); int dt = last ? (int)(t - last) : 16667; last = t; steps++;
    if (t - sec >= 1000000u) { f_steps = steps; f_draws = draws; steps = draws = 0; sec = t; text(); }
    debt += dt - 16667; if (debt < 0) debt = 0; if (debt > 33000) debt = 33000;
    int skip = (opt.skip == 3 ? !skipped : debt > 6000 && skipped < opt.skip) && LD32(D(G_FRAME)) > 300;  /* no durante la carga */
    if (skip) { if (!skipped && !LD8(D(G_DRAW))) skip = 0; else ST8(D(G_DRAW), 0); }  /* el juego ya lo habia quitado */
    else if (skipped) ST8(D(G_DRAW), 1);
    skipped = skip ? skipped + 1 : 0;
    /* GameMaker espera hasta 1/60 s desde G_T0: se le resta el retraso para que lo recupere */
    if (debt) { uint64_t s = LD64(D(G_T0)); if (s > (uint64_t)debt) ST64(D(G_T0), s - (uint64_t)debt); }
    touch(esp);
    return orig_2aaa040(esp, ecx, edx);
}
void vr_opt_init(void) {
    load(); font_scan("app0:fuentes"); font_scan("ux0:data/faetactics/fuentes");
    for (int i = 0; i < nfont; i++) if (font_want[0] && !strcmp(fonts[i].name, font_want)) { font = i + 1; font_apply(); }
    text();
}
