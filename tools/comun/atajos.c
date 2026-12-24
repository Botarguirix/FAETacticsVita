/* Atajos de logica (permitidos por el usuario; guias/RENDIMIENTO_60FPS.md, "pensar 1 de cada 2-3 frames").
   El terreno (un solo objeto que repasa todas las losetas en sus tres Step) piensa un paso si y otro no. Siempre piensa en
   los pasos siguientes a un cambio de botones o gatillos, para no perder pulsaciones, y mientras el objeto es nuevo.
   No toca unidades, dano ni ritmo. at_terreno = 0 lo apaga. */
#include "../x86rt.h"
#ifndef __vita__
#include <stdlib.h>
void h2_log(const char *f, ...); void dif_antes(uint32_t), dif_despues(void), dif_alterna(int), dif_evento(int, uint32_t, int), ln_paso(uint32_t);  /* h2_dif.c */
#endif
volatile int at_terreno = 5;          /* que se salta en pasos alternos: 1 Step_1, 2 Step_0, 4 Step_2; 0 nada. Step_0 no: el cartel del cursor parpadea */
volatile uint32_t at_mando;           /* botones y gatillos, tal como los ve el juego */
uint32_t at_saltados, at_hechos; extern uint32_t at_repuestas;
volatile uint32_t at_paso;
static int salta;
#define EV(a) uint64_t orig_##a(uint32_t, uint32_t, uint32_t)
EV(265ad40); EV(2695610); EV(2652940); EV(253d440); EV(2507c30); EV(27b9650);
static void decide(uint32_t self) {
    static uint32_t antes, quien; static int obliga = 60, turno;
#ifndef __vita__
    static int leido; if (!leido) { leido = 1; const char *e = getenv("H2_ATAJOS"); if (e) at_terreno = atoi(e); }
#endif
    const uint32_t m = at_mando; at_paso++;
    if (self != quien) { quien = self; obliga = 60; }
    if (m != antes) {  /* con "firme" (calma.c): la cruceta sola obliga a 2 pasos al apretarla y a ninguno al soltarla */
        extern volatile int at_calma; const int n = (at_calma >> 14 & 1) && !((m | antes) & ~15u) ? (m ? 2 : 0) : 3; antes = m; if (obliga < n) obliga = n;
    }
    turno ^= 1; salta = at_terreno && !obliga && turno; if (obliga) obliga--;
    if (salta) at_saltados++; else at_hechos++;
#ifndef __vita__
    if ((at_saltados + at_hechos) % 1000 == 0) h2_log("atajos: terreno, %u pasos pensados y %u saltados, %u valores repetidos\n", (unsigned)at_hechos, (unsigned)at_saltados, (unsigned)at_repuestas);
#endif
}
/* Hay unas pocas variables (cursor, casilla senalada...) que el terreno pone en cada paso y otro objeto devuelve a su sitio antes
   del siguiente: sin esto, en los pasos saltados desaparecia el resalte de la casilla (encontradas con H2_DIF=2, h2_dif.c).
   Se recuerda lo que cambio cada Step y, al saltarlo, se repite si la variable esta otra vez como antes de cambiarla. */
extern volatile uint32_t vc_gen;
#define KIND(p) (LD32((p) + 0xcu) & 0xffffffu)
static const uint16_t puestas[] = {0x397, 0xc18, 0xb13, 0x36f, 0x54c, 0x830, 0x832, 0x655, 0x5bd, 0x5bc, 0x1fc, 0xa84, 0xa66, 0xb28, 0x698, 0xcd0, 0xa6f, 0x73c, 0x2ab, 0x5c, 0x1eb, 0x105e, 0x863};
#define NPUESTAS (sizeof puestas / sizeof puestas[0])
static uint8_t es_puesta[0x2000];
static struct { uint32_t self, id, p; double a[3], b[3]; uint8_t cambia[3]; } sit[1024]; static uint32_t nsit, sit_gen;
uint32_t at_repuestas;
void at_apunta(uint32_t self, uint32_t id, uint32_t p) {  /* variables.c: primera vez que se usa esta variable */
    uint32_t k; if (!es_puesta[puestas[0]]) for (k = 0; k < NPUESTAS; k++) es_puesta[puestas[k]] = 1;
    if (id >= sizeof es_puesta || !es_puesta[id]) return;
    if (sit_gen != vc_gen) { sit_gen = vc_gen; nsit = 0; }  /* se libero algo: las direcciones ya no valen */
    for (k = 0; k < nsit; k++) if (sit[k].self == self && sit[k].id == id) return;
    if (nsit < 1024u) { sit[nsit].self = self; sit[nsit].id = id; sit[nsit].p = p; sit[nsit].cambia[0] = sit[nsit].cambia[1] = sit[nsit].cambia[2] = 0; nsit++; }
}
int at_salta(void) { return salta; }
uint32_t at_najenas(void) { return sit_gen == vc_gen ? nsit : 0u; }
uint32_t at_ajenas(uint32_t *p, uint32_t tope) { uint32_t n = at_najenas(); if (n > tope) n = tope; for (uint32_t k = 0; k < n; k++) p[k] = sit[k].p; return n; }
uint64_t calma(int ev, xfn orig, uint32_t esp, uint32_t ecx, uint32_t edx, int (*hecho)(void));  /* calma.c */
static int paso_hecho; static int hecho(void) { return paso_hecho; }
static uint64_t paso(xfn orig, int f, uint32_t esp, uint32_t ecx, uint32_t edx) {
    paso_hecho = 1;
#ifndef __vita__
    dif_alterna(f);
#endif
    const int vale = sit_gen == vc_gen;
    if (salta && (at_terreno >> f & 1)) {
        paso_hecho = 0;
        if (vale) for (uint32_t k = 0; k < nsit; k++) if (sit[k].cambia[f] && !KIND(sit[k].p) && LDD(sit[k].p) == sit[k].a[f]) { STD(sit[k].p, sit[k].b[f]); at_repuestas++; }
        g_esp = esp + 4u; return 0;
    }
    const uint32_t n = vale ? nsit : 0u, g = vc_gen;
    for (uint32_t k = 0; k < n; k++) { const uint32_t p = sit[k].p; sit[k].cambia[f] = 0; if (!KIND(p)) sit[k].a[f] = LDD(p); else sit[k].a[f] = __builtin_nan(""); }
#ifndef __vita__
    dif_evento(f, LD32(esp + 4), 0);
#endif
    const uint64_t r = orig(esp, ecx, edx);
#ifndef __vita__
    dif_evento(f, LD32(esp + 4), 1);
#endif
    if (g == vc_gen) for (uint32_t k = 0; k < n; k++) { const uint32_t p = sit[k].p; if (!KIND(p) && sit[k].a[f] == sit[k].a[f] && LDD(p) != sit[k].a[f]) { sit[k].b[f] = LDD(p); sit[k].cambia[f] = 1; } }
    return r;
}
#define PASO(f, a) static uint64_t paso##f(uint32_t esp, uint32_t ecx, uint32_t edx) { return paso(orig_##a, f, esp, ecx, edx); }
PASO(0, 2695610) PASO(1, 265ad40) PASO(2, 2652940)
uint64_t f_265ad40(uint32_t esp, uint32_t ecx, uint32_t edx) { return calma(1, paso1, esp, ecx, edx, hecho); }  /* gml_Object_terrain_Step_0 */
uint64_t f_2695610(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* gml_Object_terrain_Step_1 (Begin Step: el primero de los tres) */
#ifndef __vita__
    dif_antes(LD32(esp + 4)); ln_paso(at_paso);
#endif
    decide(LD32(esp + 4)); return calma(0, paso0, esp, ecx, edx, hecho);
}
uint64_t f_2652940(uint32_t esp, uint32_t ecx, uint32_t edx) {  /* gml_Object_terrain_Step_2 (End Step) */
    const uint64_t r = calma(2, paso2, esp, ecx, edx, hecho);
#ifndef __vita__
    dif_despues(); dif_alterna(3);
#endif
    return r;
}
#ifndef __vita__
#define MIRA(n, a) uint64_t f_##a(uint32_t esp, uint32_t ecx, uint32_t edx) { const uint32_t o = LD32(esp + 4); dif_evento(n, o, 0); const uint64_t r = calma(n, orig_##a, esp, ecx, edx, 0); dif_evento(n, o, 1); return r; }
#else
#define MIRA(n, a) uint64_t f_##a(uint32_t esp, uint32_t ecx, uint32_t edx) { return calma(n, orig_##a, esp, ecx, edx, 0); }
#endif
MIRA(3, 253d440) MIRA(4, 2507c30) MIRA(5, 27b9650)  /* unit Step_0, unit Step_2, general_control Step_0 */
/* --- paneles (general_control Draw_64: ficha de la unidad, menus, turnos, textos) ---
   Con el combate en calma se rehacen un fotograma si y otro no; en el otro, calma.c repite como cambian sus variables y aqui se
   repiten las ordenes graficas de la vez anterior (gfxq.c). El mundo sigue a su ritmo. En el arnes de PC no hay cola de ordenes:
   el fotograma repetido sale sin paneles, menos los que se guardan para mirar. */
EV(287d8a0); EV(2775ed0); extern uint64_t f_2abb0c0(uint32_t, uint32_t, uint32_t);  /* matriz(cual, donde) */
extern uint64_t f_2ab9b30(uint32_t, uint32_t, uint32_t);  /* draw_flush: manda lo que quede por dibujar */
#ifdef __vita__
void vr_graba(int c, int si), vr_repite(int c); int vr_grabado(int c);
extern float vr_mueve[2];  /* gfxq.c: desplazamiento (clip) con que se repite lo grabado */
#else
static float vr_mueve[2];
long h2_frame(void);
static void vr_graba(int c, int si) { (void)c; (void)si; }
static void vr_repite(int c) { (void)c; }
static int vr_grabado(int c) { static long cada; if (!cada) { const char *e = getenv("H2_DUMP"); cada = e && atol(e) > 9 ? atol(e) : 300; } (void)c; return (h2_frame() + 3) % cada > 6; }  /* completo alrededor de cada fotograma que se guarda */
#endif
uint32_t pn_rep; extern volatile int at_calma;
/* color, opacidad, letra y alineacion quedan puestos al acabar: al repetir tambien */
static double lapiz[2][5]; static int hay_lapiz[2];  /* 0 paneles, 1 mundo */
uint64_t f_29b8480(uint32_t, uint32_t, uint32_t), f_29b83e0(uint32_t, uint32_t, uint32_t), f_29b84f0(uint32_t, uint32_t, uint32_t), f_29b8510(uint32_t, uint32_t, uint32_t), f_29b8630(uint32_t, uint32_t, uint32_t),
    f_29b8eb0(uint32_t, uint32_t, uint32_t), f_29b8de0(uint32_t, uint32_t, uint32_t), f_29b8f20(uint32_t, uint32_t, uint32_t), f_29b8f40(uint32_t, uint32_t, uint32_t), f_29b8fa0(uint32_t, uint32_t, uint32_t);
static void lapices(int c, uint32_t esp, int pon) {
    static xfn const lee[5] = {f_29b8480, f_29b83e0, f_29b84f0, f_29b8510, f_29b8630}, escribe[5] = {f_29b8eb0, f_29b8de0, f_29b8f20, f_29b8f40, f_29b8fa0};
    const uint32_t v = (esp - 0x100u) & ~15u, sp = v - 64u; uint32_t g[11]; for (int i = 0; i < 11; i++) g[i] = g_r[i];
    for (int i = 0; i < 5; i++) {  /* funcion(resultado, self, other, cuantos, argumentos) */
        STD(v, pon ? lapiz[c][i] : 0.0); ST32(v + 8u, 0); ST32(v + 0xcu, 0); STD(v + 16u, 0.0); ST32(v + 24u, 0); ST32(v + 28u, 0);
        ST32(sp, v + 16u); ST32(sp + 4u, 0); ST32(sp + 8u, 0); ST32(sp + 12u, pon ? 1u : 0u); ST32(sp + 16u, v); (pon ? escribe : lee)[i](sp - 4u, 0, 0);
        if (!pon) { if (KIND(v + 16u)) hay_lapiz[c] = 0; lapiz[c][i] = LDD(v + 16u); }
    }
    for (int i = 0; i < 11; i++) g_r[i] = g[i];
}
static void vacia(uint32_t esp) { uint32_t g[11]; for (int i = 0; i < 11; i++) g[i] = g_r[i]; f_2ab9b30(((esp - 0x100u) & ~15u) - 4u, 0, 0); for (int i = 0; i < 11; i++) g_r[i] = g[i]; }
/* vista y proyeccion: si la camara se ha movido, lo grabado no vale */
static uint32_t camara[2][32]; volatile uint32_t at_camara;  /* at_camara: ultimo paso en que se vio moverse */
static int mira_camara(int c, uint32_t esp, int guarda) {
    const uint32_t v = (esp - 0x200u) & ~63u, sp = v - 64u; uint32_t g[11]; int igual = 1; for (int i = 0; i < 11; i++) g[i] = g_r[i];
    for (uint32_t m = 0; m < 2u; m++) {
        ST32(sp, m); ST32(sp + 4u, v); f_2abb0c0(sp - 4u, 0, 0);
        for (uint32_t i = 0; i < 16u; i++) { const uint32_t x = LD32(v + i * 4u); igual &= camara[c][m * 16u + i] == x; if (guarda) camara[c][m * 16u + i] = x; }
    }
    for (int i = 0; i < 11; i++) g_r[i] = g[i];
    if (c == 1 && !igual) at_camara = at_paso;
    return igual;
}
/* Camara en marcha (0x80000): el mundo grabado se repite desplazado lo mismo que se ha movido la camara, sin correr el guion, y solo
   se redibuja de verdad 1 de cada at_mueve fotogramas. Vale si la vista solo se ha trasladado: proyeccion y giro iguales */
volatile int at_mueve = 3; uint32_t pn_movidos; static int seguidos;
static int camara_movida(uint32_t esp, float *d) {
    const uint32_t v = (esp - 0x200u) & ~63u, sp = v - 64u; uint32_t g[11]; float ahora[32], antes[32]; int vale = 1;
    for (int i = 0; i < 11; i++) g[i] = g_r[i];
    for (uint32_t m = 0; m < 2u; m++) { ST32(sp, m); ST32(sp + 4u, v); f_2abb0c0(sp - 4u, 0, 0); for (uint32_t i = 0; i < 16u; i++) { const uint32_t x = LD32(v + i * 4u); memcpy(&ahora[m * 16u + i], &x, 4); } }
    for (int i = 0; i < 11; i++) g_r[i] = g[i];
    memcpy(antes, camara[1], sizeof antes);
    for (uint32_t i = 0; i < 32u; i++) if (i != 12u && i != 13u) vale &= ahora[i] == antes[i];
    const float x = ahora[12] - antes[12], y = ahora[13] - antes[13];
    if (!vale || (x == 0.0f && y == 0.0f)) return 0;
    d[0] = x * ahora[16] + y * ahora[20]; d[1] = x * ahora[17] + y * ahora[21];
    return d[0] > -0.25f && d[0] < 0.25f && d[1] > -0.25f && d[1] < 0.25f;  /* un salto grande se redibuja */
}
/* 0x4000000: 1 de cada 5, o hasta 7 si el paso ya va cargado; pero 1 o 2 pasos despues de cambiar el cursor de casilla se redibuja, para que se vea ya en la nueva */
static int basta_mover(void) {
    extern uint32_t ca_casilla; int ca_lleno(void); static uint32_t visto; if (!(at_calma >> 26 & 1)) return seguidos >= at_mueve - 1;
    const uint32_t hace = at_paso - ca_casilla;
    if (visto != ca_casilla && hace >= 1u && (hace > 2u || !ca_lleno())) { visto = ca_casilla; return 1; }
    return seguidos >= (ca_lleno() ? 6 : 4);
}
static int desplaza(uint32_t esp) {
    float d[2];
    if (!(at_calma >> 19 & 1) || basta_mover() || !hay_lapiz[1] || !vr_grabado(1) || !camara_movida(esp, d)) return 0;
    at_camara = at_paso; vr_mueve[0] = d[0]; vr_mueve[1] = d[1]; vacia(esp); vr_repite(1); vr_mueve[0] = vr_mueve[1] = 0.0f; lapices(1, esp, 1);
    seguidos++; pn_movidos++;
#ifndef __vita__
    if (pn_movidos % 10u == 1) h2_log("movido: %u, desplazamiento %g %g, paso %u\n", (unsigned)pn_movidos, (double)d[0], (double)d[1], (unsigned)at_paso);
#endif
    return 1;
}
int pn_lista(int c, uint32_t esp) { return hay_lapiz[c] && vr_grabado(c) && mira_camara(c, esp, 0); }
void pn_repite(int c, uint32_t esp) { vacia(esp); vr_repite(c); lapices(c, esp, 1); pn_rep++; }
static uint64_t rehace(int c, xfn orig, uint32_t esp, uint32_t ecx, uint32_t edx) {
    if (c == 1) seguidos = 0;
    mira_camara(c, esp, 1); vacia(esp); vr_graba(c, 1); const uint64_t r = orig(esp, ecx, edx); const uint32_t fin = g_esp; vacia(esp); vr_graba(c, 0); hay_lapiz[c] = 1; lapices(c, esp, 0); g_esp = fin; return r;
}
static uint64_t paneles(uint32_t esp, uint32_t ecx, uint32_t edx) { return rehace(0, orig_287d8a0, esp, ecx, edx); }
static uint64_t mundo(uint32_t esp, uint32_t ecx, uint32_t edx) { return rehace(1, orig_2775ed0, esp, ecx, edx); }
uint64_t f_287d8a0(uint32_t esp, uint32_t ecx, uint32_t edx) { return at_calma >> 6 & 1 ? calma(6, paneles, esp, ecx, edx, 0) : orig_287d8a0(esp, ecx, edx); }
/* combat_draw_control Draw_0 (casillas, unidades, cursor), en los fotogramas en que los paneles se repiten */
uint64_t f_2775ed0(uint32_t esp, uint32_t ecx, uint32_t edx) {
    if (desplaza(esp)) { g_esp = esp + 4u; return 0; }
    return at_calma >> 7 & 1 ? calma(7, mundo, esp, ecx, edx, 0) : orig_2775ed0(esp, ecx, edx);
}
