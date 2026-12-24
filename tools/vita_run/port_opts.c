/* Menus del port, como en Valdis Story. MODS: toque corto de SELECT (ajustes legitimos). TRUCOS: SELECT + L + R.
   Con un menu abierto el juego queda en pausa. Mantener SELECT llega al juego como siempre (guia rapida de Fae).
   - FPS: imagenes por segundo. La logica va siempre a 60 pasos. "60": dibuja siempre; "30 fijos": uno de cada dos pasos;
     "automatico 60-30" (de fabrica): 60; si no se sostienen 50 se queda en 30 fijos, y vuelve a 60 cuando cabe. "automatico 60-20": salta
     dibujos solo si va lento Y saltarlos hace que el juego avance mas. Usa la marca de draw_enable_drawevent de GameMaker.
   - Letra: la del juego o cualquier .ttf de app0:fuentes y de ux0:data/faetactics/fuentes (hasta 2 MB cada uno). Se ve al cerrar.
   - Panel trasero: izquierda LT, derecha RB.
   - TRUCOS: mostrar rendimiento (pasos de juego y dibujos por segundo).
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
static struct { int skip, fps, rear, xbox; } opt = {1, 0, 0, 0};
extern int vr_botones_xbox;   /* comun/botones.c */
static volatile int open_; static int row; char vr_ui_text[400];   /* open_: 0 cerrado, 1 MODS, 2 TRUCOS */ volatile int vr_ui_ver;  /* texto a pintar; vacio: nada */
static unsigned steps, draws, f_steps, f_draws;
static const char *const V_SKIP[] = {"60", "AUTOMATICO 60-30", "AUTOMATICO 60-20", "30 FIJOS"}, *const V_ON[] = {"NO", "SI"}, *const V_REAR[] = {"SOLO ARRIBA", "ENTERO", "APAGADO"}, *const V_BTN[] = {"PLAYSTATION", "XBOX"};
static const char *const HELP[] = {"DIBUJOS POR SEGUNDO SI EL JUEGO VA LENTO", "LETRA DEL JUEGO. SE VE AL CERRAR EL MENU", "DIBUJOS DE LOS BOTONES. AL REINICIAR",
    "ARRIBA: IZQUIERDA LT, DERECHA RB", "GUARDA Y VUELVE AL JUEGO"};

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
    int a, b, c = 0, x = 0; char l[64];
    if (fgets(l, sizeof l, f) && sscanf(l, "%d %d %d %d", &a, &b, &c, &x) >= 2) {
        opt.skip = a >= 0 && a < 4 ? a : 1; opt.fps = b == 1; opt.rear = c >= 0 && c < 3 ? c : 0; opt.xbox = x == 1;
        if (!fgets(font_want, sizeof font_want, f)) font_want[0] = 0; font_want[strcspn(font_want, "\r\n")] = 0; }
    fclose(f);
}
static void save(void) { FILE *f = fopen(FILE_OPT, "w"); if (f) { fprintf(f, "%d %d %d %d\n%s\n", opt.skip, opt.fps, opt.rear, opt.xbox, font ? fonts[font - 1].name : ""); fclose(f); } }
static void text(void) {
    char t[400]; int n = 0; t[0] = 0;
#define M(i) (row == (i) ? '>' : ' ')
    if (open_ == 1) snprintf(t, sizeof t, "MODS\n\n%c FPS            < %s >\n%c LETRA          < %s >\n%c BOTONES        < %s >\n%c PANEL TRASERO  < %s >\n%c VOLVER\n\n%s\nCRUCETA: ELEGIR Y CAMBIAR   O: VOLVER",
                             M(0), V_SKIP[opt.skip], M(1), font ? fonts[font - 1].name : "ORIGINAL", M(2), V_BTN[opt.xbox], M(3), V_REAR[opt.rear], M(4), HELP[row]);
    else if (open_ == 2) snprintf(t, sizeof t, "TRUCOS\n\n%c MOSTRAR RENDIMIENTO  < %s >\n%c VOLVER\n\nPASOS DE JUEGO Y DIBUJOS POR SEGUNDO\nCRUCETA: ELEGIR Y CAMBIAR   O: VOLVER", M(0), V_ON[opt.fps], M(1));
    else if (opt.fps) n = snprintf(t, sizeof t, "JUEGO %u FPS %u", f_steps, f_draws);
    (void)n;
#undef M
    if (strcmp(t, vr_ui_text)) { strcpy(vr_ui_text, t); vr_ui_ver++; }
}
int vr_menu_open(void) { return open_; }
int vr_rear_mode(void) { return opt.rear; }
static void show(int m) { open_ = m; row = 0; if (!m) save(); text(); }
static void menu_keys(uint32_t now) {
    const int rows = open_ == 1 ? 5 : 2, d = now & (SCE_CTRL_RIGHT | SCE_CTRL_CROSS) ? 1 : now & SCE_CTRL_LEFT ? -1 : 0;
    if (now & (SCE_CTRL_CIRCLE | SCE_CTRL_SELECT) || (d && row == rows - 1 && now & SCE_CTRL_CROSS)) { show(0); return; }
    if (now & SCE_CTRL_DOWN) row = (row + 1) % rows;
    if (now & SCE_CTRL_UP) row = (row + rows - 1) % rows;
    if (d && open_ == 2 && row == 0) opt.fps ^= 1;
    if (d && open_ == 1) {
        if (row == 0) { static const int O[4] = {0, 3, 1, 2}; int k = 0; while (O[k] != opt.skip) k++; opt.skip = O[(k + 4 + d) % 4]; }  /* 60, 30, automaticos */
        else if (row == 1) { font = (font + nfont + 1 + d) % (nfont + 1); font_apply(); }
        else if (row == 2) vr_botones_xbox = opt.xbox ^= 1;
        else if (row == 3) opt.rear = (opt.rear + 3 + d) % 3;
    }
    text();
}
/* botones de la consola antes de darselos al juego (imports_ext.c); 1: el menu se los queda. Puede quitar SELECT */
int vr_opt_pad(uint32_t *b) {
    static uint32_t old; const uint32_t now = *b & ~old; old = *b;
    static uint64_t since; static int used, wait_up;
    if (open_) { menu_keys(now); if (!open_) wait_up = 1; since = 0; return 1; }
    if (wait_up) { if (*b) return 1; wait_up = 0; }
    const uint64_t t = sceKernelGetProcessTimeWide();
    if (*b & SCE_CTRL_SELECT) {
        if (!since) { since = t; used = 0; }
        if (!used && (*b & SCE_CTRL_LTRIGGER) && (*b & SCE_CTRL_RTRIGGER)) { used = 1; since = 0; show(2); return 1; }
        if (t - since < 350000u) *b &= ~(uint32_t)SCE_CTRL_SELECT; else used = 1;  /* mantenido: es del juego */
    } else if (since) {
        const int tap = !used && t - since < 350000u; since = 0;
        if (tap) { show(1); return 1; }
    }
    return 0;
}
/* pausa: desde el principio de un paso, se queda aqui presentando el menu sobre la ultima imagen */
static void pause_loop(void) {
    extern uint32_t vr_pad_buttons(void); extern void vr_gfx_present(void);
    while (open_) { uint32_t b = vr_pad_buttons(); vr_opt_pad(&b); vr_gfx_present(); }
}
void vr_opt_drawn(void) { draws++; }
void vr_opt_rates(unsigned *s, unsigned *d) { *s = f_steps; *d = f_draws; }

/* Pantalla tactil = raton. Un dedo mueve el cursor y pulsa el boton izquierdo; dos dedos, el derecho. Se escribe donde lo haria
   la ventana de Windows: posicion en 0x31d471c/0x31d4720 y las funciones de pulsar y soltar del motor (boton, x, y) */
extern uint64_t f_2b09a60(uint32_t, uint32_t, uint32_t), f_2b09ac0(uint32_t, uint32_t, uint32_t);
static void touch(uint32_t esp) {
    static int down, on, x, y; if (!on) { on = 1; sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START); }
    SceTouchData t; memset(&t, 0, sizeof t); if (sceTouchPeek(SCE_TOUCH_PORT_FRONT, &t, 1) < 0) return;
    int b = open_ ? 0 : t.reportNum >= 2 ? 2 : (int)t.reportNum; { extern volatile uint32_t at_palanca; at_palanca = (at_palanca & 1u) | (b ? 2u : 0u); } if (!b && !down) return;
    if (b) { x = t.report[0].x / 2; y = t.report[0].y / 2 - 2; if (y < 0) y = 0; if (y > 539) y = 539; ST32(D(0x31d471cu), x); ST32(D(0x31d4720u), y); }
    if (b == down || (down == 2 && b == 1)) return;
    uint32_t sp = (esp - 64u) & ~15u; ST32(sp + 4, x); ST32(sp + 8, y);
    if (down) { ST32(sp, down); f_2b09ac0(sp - 4, 0, 0); }
    if (b) { ST32(sp, b); f_2b09a60(sp - 4, 0, 0); }
    down = b;
}
/* "automatico 60-30": si la media de dos tramos seguidos de 30 pasos pasa de 20 ms (menos de 50 por segundo), 30 fijos. Con 30 puestos el
   tiempo de un paso ya no dice si a 60 cabria, asi que vuelve a 60 tras 1,5 s sin cruceta ni palancas (en reposo va sobrado). Si
   recae antes de 6 s, la proxima vez se queda el doble (hasta 30 s): nada de ir y venir */
static int fijo30(uint64_t t, int d) {
    extern volatile uint32_t at_mando, at_palanca; static int fijo, n, suma, lentos, asienta; static uint64_t desde, suelto, tocado; static unsigned espera = 3000000u;
    if ((at_mando & 15u) || at_palanca) tocado = t;
    if (fijo) { if (t - tocado > 1500000u && t - desde > espera) { fijo = 0; suelto = t; n = suma = lentos = 0; asienta = 60; vr_log("fps: vuelve a 60\n"); } return fijo; }
    if (asienta) { asienta--; return 0; }  /* los primeros pasos tras volver salen lentos: no cuentan */
    suma += d; if (++n < 30) return 0;
    const int media = suma / n; n = suma = 0;
    lentos = media > 20000 ? lentos + 1 : 0;
    if (lentos >= 2) { lentos = 0; espera = suelto && t - suelto < 6000000u ? (espera < 16000000u ? espera * 2u : 30000000u) : 3000000u; fijo = 1; desde = t; vr_log("fps: 30 fijos, media %d us, espera %u ms\n", media, espera / 1000u); }
    return fijo;
}
/* una vez por paso, antes de la logica (0x2aaa040 solo se llama desde el bucle principal). engine_over.sh la pone en su lugar */
#define G_FRAME 0x31a1588u  /* fotogramas desde el arranque */
#define G_DRAW 0x31a1577u   /* draw_enable_drawevent */
#define G_T0 0x31a07e8u     /* inicio del paso, en microsegundos */
extern uint64_t orig_2aaa040(uint32_t, uint32_t, uint32_t);
uint64_t f_2aaa040(uint32_t esp, uint32_t ecx, uint32_t edx) {
    static uint64_t last, sec; static int debt, skipped;  /* debt: microsegundos de retraso frente a 60 por segundo */
    if (open_) pause_loop();
    uint64_t t = sceKernelGetProcessTimeWide(); int dt = last ? (int)(t - last) : 16667; last = t; steps++;
    if (t - sec >= 1000000u) { f_steps = steps; f_draws = draws; steps = draws = 0; sec = t; text(); }
    debt += dt - 16667; if (debt < 0) debt = 0; if (debt > 33000) debt = 33000;
    /* lo que dura un paso con dibujo y sin el (dt es del paso anterior). Si sin dibujo no baja al menos un 20 % (lo lento es la logica),
       saltar solo quita imagenes. Cada 2 s se prueba un salto para volver a medir */
    static int con = 16667, sin, probar; const int d = dt > 100000 ? 100000 : dt;
    if (skipped) sin = sin ? sin + (d - sin) / 4 : d; else con += (d - con) / 8;
    const int sirve = sin * 5 < con * 4 || ++probar >= 120;
    const int fijo = opt.skip == 3 || (opt.skip == 1 && fijo30(t, d));
    int skip = (opt.skip == 3 || opt.skip == 1 ? fijo && !skipped : sirve && debt > 6000 && skipped < opt.skip) && LD32(D(G_FRAME)) > 300;  /* no durante la carga */
    if (skip) { if (!skipped && !LD8(D(G_DRAW))) skip = 0; else ST8(D(G_DRAW), 0); }  /* el juego ya lo habia quitado */
    else if (skipped) ST8(D(G_DRAW), 1);
    skipped = skip ? skipped + 1 : 0;
    if (skip) probar = 0;
    /* GameMaker espera hasta 1/60 s desde G_T0: se le resta el retraso para que lo recupere */
    if (debt) { uint64_t s = LD64(D(G_T0)); if (s > (uint64_t)debt) ST64(D(G_T0), s - (uint64_t)debt); }
    touch(esp);
    return orig_2aaa040(esp, ecx, edx);
}
void vr_opt_init(void) {
    load(); vr_botones_xbox = opt.xbox;
    for (int i = 0; i < 4; i++) { static const char *const N[] = {"SISTEMA NEGRITA", "SISTEMA NORMAL", "SISTEMA ESTRECHA", "SISTEMA REMATES"};
        snprintf(fonts[nfont].path, sizeof fonts[0].path, "sys:%d", i); snprintf(fonts[nfont].name, sizeof fonts[0].name, "%s", N[i]); nfont++; }
    font_scan("app0:fuentes"); font_scan("ux0:data/faetactics/fuentes");
    for (int i = 0; i < nfont; i++) if (font_want[0] && !strcmp(fonts[i].name, font_want)) { font = i + 1; font_apply(); }
    text();
}
