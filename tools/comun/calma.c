/* Atajo "calma" (permitido por el usuario; guias/RENDIMIENTO_60FPS.md): en combate, casi siempre, los eventos mas caros dan paso
   tras paso el mismo resultado (medido con H2_DIF=3: terrain Step_0, 12 ms en la Vita, no cambia nada en 299 de 301 pasos; cada
   unidad cambia siempre las mismas variables de animacion). Aqui se aprende que variables cambia cada evento de cada objeto y, si
   es siempre lo mismo, en los pasos intermedios solo se repiten esos cambios. El evento entero vuelve a correr cada pocos pasos y,
   sin esperar, en cuanto: cambian los botones o las palancas, otro objeto le cambia una variable que no solia, se crea o destruye
   una variable, o el evento cambia algo nuevo. Mientras corre entero se graba lo que toca fuera de si: variables de otros objetos
   y elementos de listas se repiten igual (los recuentos de unidades de general_control se rehacen en cada paso: sin esto el juego
   daba el combate por ganado); si hace algo que no se sabe repetir (crear, sonar, dibujar, listas ds...), no se salta. Los que llevan un contador entero propio no se saltan (alguien puede preguntar por
   un valor exacto). at_calma = 0 lo apaga. */
#include <stdlib.h>
#include <string.h>
#include "varcache.h"
#ifndef __vita__
#include <windows.h>
#include <stdio.h>
void h2_log(const char *f, ...);
#endif
extern volatile uint32_t at_paso, at_mando;
#ifndef __vita__
#define CULPA(x) (culpa = (x), culpa_s = t)
#else
#define CULPA(x) (void)0
#endif
volatile int at_calma = 0x7cdcdff;                             /* un bit por evento: terreno 1, 0 y 2; unidad 0 y 2; control 0; control Draw_64 (paneles); combat_draw_control Draw_0 (mundo); 0x100: aguantar las pulsaciones; con la cruceta sola no se apartan: 0x400 las unidades, 0x800 terreno 1 y 2 (0x1000 terreno 0, 0x2000 control: solo para probar) */
volatile uint32_t at_dibujo = 4;                            /* con todo en calma, paneles y mundo se rehacen uno de cada tantos fotogramas */
uint32_t ca_crudo;                                       /* las cuatro palancas tal cual (Vita), para el registro */
volatile uint32_t at_palanca;                            /* no 0: palanca movida o dedo en la pantalla */
uint32_t ca_saltados, ca_enteros, ca_ligeros, ca_ev[8][2], ca_motivo[8];          /* motivo: 0 nueva, 1 aprendiendo, 2 novedad de fuera, 3 botones, 4 le toca, 5 con efectos, 6 contador, 7 se sale de lo visto */
#define KIND(p) VC_KIND(p)
typedef struct { uint32_t p, v, a, d, f; uint64_t x, y; double d_, lo, hi; uint16_t act, sin, cte, gira; } sitio;   /* x: antes, y: despues; v, a, d, f: variable, lista, datos y fila si es un elemento */
typedef struct { uint32_t self, gen, cuantas, n, fase, visto; int ev, calma, corta; uint32_t fallos, espera, ciego, reloj; uint32_t *p; uint64_t *a, *b, *desp; uint8_t *cambia, *fuera, *ruido, *visto_, *cte, *gira, *viva; uint16_t *viv; uint32_t nviv, ligeras, cop[16], ncop, debe; double *d_, *lo, *hi; uint16_t *lista; uint32_t nlista, nx, topex; sitio *x; } est;
#define NE 512u
static est tab[NE]; static uint32_t quieto_desde, activos, inquieta;  /* inquieta: ultimo paso en que una unidad hizo algo nuevo */
/* un valor en 64 bits para comparar; de un texto, su contenido (el puntero viejo puede estar ya soltado) */
static uint64_t huella(uint32_t p) {
    const uint32_t k = KIND(p); if (!k) return LD64(p);
    if (k != 1u) return (uint64_t)k << 32 | LD32(p);
    const uint32_t t = LD32(p), s = t ? LD32(t) : 0u; uint64_t h = 1469598103934665603ull;
    if (s) for (const uint8_t *c = P(s); *c; c++) h = (h ^ *c) * 1099511628211ull;
    return h | 1u;
}
/* --- lo que toca el evento que se graba --- */
uint32_t ca_castigo[8];  /* pasos sin mirar por no dejarse aprender */
uint32_t ca_graba; static const char *raro;
#define GRABA(x) (ca_graba = (x), vc_pon_clave())
 static int graba_ev;
#define NT 4096u
static sitio toc[NT]; static uint32_t ntoc, marca[8192], sello; static uint16_t donde[8192];
void ca_raro(const char *que) { if (!raro) raro = que; }
void ca_toca(uint32_t p, uint32_t v, uint32_t a, uint32_t d) {
    uint32_t h = (p * 0x9e3779b1u) >> 19; while (marca[h] == sello) { if (toc[donde[h]].p == p) return; h = (h + 1u) & 8191u; }
    if (ntoc == NT) { ca_raro("demasiados sitios"); return; }
    marca[h] = sello; donde[h] = (uint16_t)ntoc; sitio *t = &toc[ntoc++]; t->p = p; t->v = v; t->a = a; t->d = d; t->f = 0; t->x = huella(p); t->y = KIND(p);
}
/* variables de las de GameMaker (x, depth, image_...): v = DEGM, p = objeto, a = cual, d = indice */
#define DEGM 0xffffffffu
extern uint64_t f_29c0eb0(uint32_t, uint32_t, uint32_t), orig_29c1a40(uint32_t, uint32_t, uint32_t); static uint32_t pila;
static int gm_lee(const sitio *t, uint64_t *x) {
    const uint32_t v = (pila - 0x100u) & ~15u, sp = v - 64u; const uint32_t r0 = g_r[0], r1 = g_r[1], r2 = g_r[2], r3 = g_r[3], r4 = g_r[4];
    ST64(v, 0); ST32(v + 8u, 0); ST32(v + 0xcu, 5u); ST32(sp, t->p); ST32(sp + 4u, t->a); ST32(sp + 8u, t->d); ST32(sp + 12u, v); f_29c0eb0(sp - 4u, 0, 0);
    g_r[0] = r0; g_r[1] = r1; g_r[2] = r2; g_r[3] = r3; g_r[4] = r4; *x = LD64(v); const uint32_t k = KIND(v); return k == 0u || k == 13u;
}
static void gm_pon(const sitio *t, double x) {
    const uint32_t v = (pila - 0x100u) & ~15u, sp = v - 64u; const uint32_t r0 = g_r[0], r1 = g_r[1], r2 = g_r[2], r3 = g_r[3], r4 = g_r[4];
    STD(v, x); ST32(v + 8u, 0); ST32(v + 0xcu, 0); ST32(sp, t->p); ST32(sp + 4u, t->a); ST32(sp + 8u, t->d); ST32(sp + 12u, v); orig_29c1a40(sp - 4u, 0, 0);
    g_r[0] = r0; g_r[1] = r1; g_r[2] = r2; g_r[3] = r3; g_r[4] = r4;
}
void ca_gm(uint32_t o, uint32_t cual, uint32_t i, uint32_t esp) {  /* justo antes de cambiarla */
    for (uint32_t k = 0; k < ntoc; k++) if (toc[k].v == DEGM && toc[k].p == o && toc[k].a == cual && toc[k].d == i) return;
    if (ntoc == NT) { ca_raro("demasiados sitios"); return; }
    sitio *t = &toc[ntoc]; memset(t, 0, sizeof *t); t->p = o; t->v = DEGM; t->a = cual; t->d = i; pila = esp;
    if (gm_lee(t, &t->x)) ntoc++; else ca_raro("variable de GameMaker que no es un numero");
}
void ca_elem(uint32_t v, uint32_t i) {  /* lista v, elemento fila*32000+i: justo antes de escribir en el */
    const uint32_t f = i / 32000u, c = i % 32000u;
    if ((int32_t)i < 0 || KIND(v) != 2u) { ca_raro("lista nueva o entera"); return; }
    const uint32_t a = LD32(v), r = a && f < LD32(a + 0x10u) ? LD32(a + 4u) + f * 8u : 0u, d = r ? LD32(r + 4u) : 0u;
    if (!d || c >= LD32(r)) { ca_raro("lista que crece"); return; }
    const uint32_t n = ntoc; ca_toca(d + c * 16u, v, a, d); if (ntoc != n) toc[n].f = f;
}
void ca_llama(const char *n) {  /* funciones del motor sin efectos: con ellas se puede repetir el resultado */
    static const char *const BIEN[] = {"abs", "round", "floor", "ceil", "clamp", "lerp", "min", "max", "sign", "sqr", "power", "sin", "cos", "tan", "dsin", "dcos", "arc", "darc", "degtorad", "radtodeg", "frac", "median", "mean",
        "point_", "lengthdir_", "collision_", "instance_exists", "instance_number", "instance_position", "instance_place", "instance_nearest", "instance_find", "place_", "position_", "string", "real", "ord", "chr", "array_length", "is_",
        "ds_list_size", "ds_list_find", "ds_map_find", "ds_map_exists", "ds_map_size", "ds_grid_get", "ds_exists", "sprite_get_", "camera_get_", "view_get", "keyboard_check", "gamepad_", "mouse_check", "choose", "random", "irandom",
        "object_get", "variable_", "audio_is_playing", "color_", "make_colo", "current_time", "get_timer", "angle_difference", "dot_", "distance_", "font_get", "room_get", "path_get", "asset_get", "display_get", "window_get", "math_", "@@NewGMLArray@@"};
    static uint8_t sabe[4096]; const uint32_t h = (uint32_t)(((uintptr_t)n / 0x4cu) & 4095u);  /* 1 bien, 2 mal */
    if (!sabe[h]) { sabe[h] = 2; for (unsigned i = 0; i < sizeof BIEN / sizeof *BIEN; i++) if (!strncmp(n, BIEN[i], strlen(BIEN[i]))) sabe[h] = 1; if (!strncmp(n, "variable_", 9) && strstr(n, "_set")) sabe[h] = 2; if (!strncmp(n, "gamepad_set", 11)) sabe[h] = 2; }
    if (sabe[h] == 2) {
        /* los paneles se repiten con sus ordenes graficas ya grabadas (atajos.c): dibujar vale */
        static const char *const PINTA[] = {"draw_", "shader_", "gpu_", "matrix_", "texture", "surface_get", "surface_exists", "surface_set_target", "surface_reset", "application_surface", "part_particles_count", "part_system_draw"};
        if (graba_ev >= 6) for (unsigned i = 0; i < sizeof PINTA / sizeof *PINTA; i++) if (!strncmp(n, PINTA[i], strlen(PINTA[i]))) return;
        ca_raro(n);
    }
}
static est *busca(int ev, uint32_t self) {
    const uint32_t h = (self * 0x9e3779b1u + (uint32_t)ev * 0x3779u) >> 23;
    est *viejo = NULL;
    for (uint32_t i = 0; i < 16; i++) { est *e = &tab[(h + i) % NE]; if (e->self == self && e->ev == ev) return e; if (!e->self) { viejo = e; break; } if (!viejo || e->visto < viejo->visto) viejo = e; }
    if (viejo->self && at_paso - viejo->visto < 600u) return NULL;
    free(viejo->a); free(viejo->x); memset(viejo, 0, sizeof *viejo); viejo->self = self; viejo->ev = ev; viejo->fase = activos++; return viejo;
}
static void olvida(est *e) { free(e->a); e->a = NULL; e->p = NULL; e->n = e->nlista = e->nx = 0; e->calma = e->corta = 0; }
/* copias de la camara, del raton o del sitio en pantalla: con la camara en marcha avanzan 1 o 2 en cada paso y parecen contadores, pero nadie
   espera en ellas un valor exacto. Tomarlas por contadores dejaba el evento sin atajo (y castigado 40 pasos) con cada toque (0x200000: como antes).
   22c-22f, ce5-ce6: terreno; 26d-26e, 610-611, 1121: control; 551-552, 8b5-8b6, f2f-f30, 1028: paneles; 8d6-8d7, 65f (lista): sitio de la unidad en pantalla; 364 y 365, globales: raton x e y (listas) */
static int es_copia(uint32_t id) {
    static const uint16_t XY[] = {0x22c, 0x22d, 0x22e, 0x22f, 0xce5, 0xce6, 0x26d, 0x26e, 0x610, 0x611, 0x1121, 0x65f, 0x8d6, 0x8d7, 0x551, 0x552, 0x8b5, 0x8b6, 0xf2f, 0xf30, 0x1028};
    for (unsigned i = 0; i < sizeof XY / sizeof *XY; i++) if (XY[i] == id) return 1;
    return 0;
}
uint32_t var_hueco(uint32_t self, uint32_t id);  /* variables.c */
static int copia(const est *e, uint32_t p) { for (uint32_t k = 0; k < e->ncop; k++) if (e->cop[k] == p) return !(at_calma >> 21 & 1); return 0; }
static int prepara(est *e) {  /* la lista de sitios que se vigilan: las variables del objeto */
    olvida(e); const uint32_t map = LD32(e->self + 0x2cu); if (!map) return 0;
    const uint32_t tam = LD32(map), el = LD32(map + 0x10u), c = LD32(map + 4u), t = c + 8u;
    uint8_t *m = calloc(t, 8 * 6 + 4 + 2 * 2 + 7); if (!m) return 0;
    e->a = (uint64_t *)(void *)m; e->b = e->a + t; e->desp = e->b + t; e->d_ = (double *)(void *)(e->desp + t); e->lo = e->d_ + t; e->hi = e->lo + t; e->p = (uint32_t *)(void *)(e->hi + t); e->lista = (uint16_t *)(void *)(e->p + t); e->viv = e->lista + t; e->nviv = 0; e->ligeras = 0; e->cambia = (uint8_t *)(e->viv + t); e->fuera = e->cambia + t; e->ruido = e->fuera + t; e->visto_ = e->ruido + t; e->cte = e->visto_ + t; e->gira = e->cte + t; e->viva = e->gira + t;
    /* reloj: la variable 0x7ce de general_control suma 1 y vuelve a 0 al pasar de un tope (lineas 3275-3278); se puede repetir */
    e->reloj = ~0u; e->ncop = 0;
    if (e->ev == 5) for (uint32_t k = 0; k < 2u; k++) { const uint32_t g = LD32(D(0x2f8cf70u)), v = g ? var_hueco(g, k ? 0x365u : 0x364u) : 0u; if (v) e->cop[e->ncop++] = v; }
    for (uint32_t i = 0; i < tam && e->n < c; i++) if (LD32(el + i * 12u + 8u)) { const uint32_t v = LD32(el + i * 12u); if (v) { if (e->ev == 5 && LD32(el + i * 12u + 4u) == 0x7ceu) e->reloj = e->n; if (e->ncop < 16u && es_copia(LD32(el + i * 12u + 4u))) e->cop[e->ncop++] = v; e->p[e->n++] = v; } }
    e->gen = vc_gen; e->cuantas = c; return 1;
}
static inline int entero(double x) { return x > -1e9 && x < 1e9 && (double)(int32_t)x == x; }
static inline double num(uint64_t x) { double d; memcpy(&d, &x, 8); return d; }
/* el valor que dejaria el evento si ahora hay x: el mismo paso de la ultima vez entera (a -> b), siempre el mismo valor (2) o una suma
   parecida a la anterior (1) que no se sale de lo ya visto. Al final de un vaiven o de una animacion que da vueltas (gira) se queda
   quieto hasta la siguiente vez entera, que es enseguida. Si es algo que avanza hacia donde nunca ha estado, 0: tiene que correr entero. */
static inline int sigue(double x, double a, double b, int cte, int gira, double lo, double hi, double *z) {
    if (x == a) { *z = b; return 1; }
    if (cte == 2) { *z = b; return 1; }
    *z = x + (b - a); if (cte && *z >= lo && *z <= hi) return 1;
    *z = x; return gira;
}
static inline int clase(double d, double d0, double y, double y0, double lo, double hi) {
    const double q = d > d0 ? d - d0 : d0 - d; if (q < 1e-9) return 1;
    return y == y0 ? 2 : q <= 0.08 * (hi - lo) ? 1 : 0;
}
static inline void apunta(est *e, uint32_t i) { if (!e->viva[i]) { e->viva[i] = 1; e->viv[e->nviv++] = (uint16_t)i; } }
static void aprende(est *e, uint32_t i, double x, double y, double y0) {  /* variable propia i: de x a y */
    const double d = y - x; const int ya = e->visto_[i];
    e->cte[i] = (uint8_t)(ya ? clase(d, e->d_[i], y, y0, e->lo[i], e->hi[i]) : 0); if (ya && d * e->d_[i] < 0) e->gira[i] = 1;
    e->d_[i] = d; if (!ya || y < e->lo[i]) e->lo[i] = y; if (!ya || y > e->hi[i]) e->hi[i] = y;
}
static void aprende_x(sitio *t, const sitio *q) {  /* t: x e y nuevos; q: lo que se sabia */
    const double y = num(t->y); t->d_ = y - num(t->x); t->cte = (uint16_t)clase(t->d_, q->d_, y, num(q->y), q->lo, q->hi);
    if (t->d_ == 0.0 && t->v && t->v != DEGM && t->y == q->y) t->cte = 2;  /* escribe siempre lo mismo aunque ya estuviera */
    t->gira = (uint16_t)(((q->gira & 1u) || t->d_ * q->d_ < 0) | (t->x != q->y ? 2u : q->gira & 2u));  /* 2: otro la vuelve a poner entre vez y vez */ t->lo = q->lo < y ? q->lo : y; t->hi = q->hi > y ? q->hi : y;
}
/* la lista de dibujo de combat_draw_control: terrain Step_0 la rellena sin ordenar en cada paso y otro la ordena en el sitio. Lo que por
   casualidad ya estaba en su lugar tambien hay que repetirlo: si no, al moverse una unidad y cambiar el orden, esa casilla no se dibujaba */
static int lista_ajena(const est *e, uint32_t v) {
    static const est *q; static uint32_t ult, gen; static int r; if (v == ult && e == q && gen == vc_gen) return r;
    q = e; ult = v; gen = vc_gen; r = 1; for (uint32_t i = 0; i < e->n; i++) if (e->p[i] == v) { r = 0; break; }
    return r;
}
static int vale(const sitio *t) {  /* la lista sigue siendo la misma? */
    if (!t->v || t->v == DEGM) return 1;
    if (KIND(t->v) != 2u || LD32(t->v) != t->a) return 0;
    if (t->f >= LD32(t->a + 0x10u)) return 0;
    const uint32_t r = LD32(t->a + 4u) + t->f * 8u; return LD32(r + 4u) == t->d && (t->p - t->d) / 16u < LD32(r);
}
#ifndef __vita__
static uint32_t culpa; static sitio culpa_s;  /* registro: el sitio de otro que lo impide */
static uint32_t nombre_de(uint32_t p, uint32_t *de) {  /* busca de quien es una variable: objeto << 16 | variable */
    for (uint32_t b = 0; b < LD32(D(0x31a0858u)); b++) { const uint32_t l = LD32(LD32(D(0x31a0850u)) + b * 4u); for (uint32_t o = l ? LD32(l + 0x68u) : 0u; o; o = LD32(o + 4u)) {
        const uint32_t m = LD32(o + 0x2cu); if (!m) continue;
        for (uint32_t i = 0; i < LD32(m); i++) if (LD32(LD32(m + 0x10u) + i * 12u + 8u) && LD32(LD32(m + 0x10u) + i * 12u) == p) { *de = LD32(o + 0x64u); return LD32(LD32(m + 0x10u) + i * 12u + 4u); } } }
    *de = 0; return 0;
}
#endif
int at_salta(void), pn_lista(int c, uint32_t esp); void pn_repite(int c, uint32_t esp);
uint32_t var_hueco(uint32_t self, uint32_t id);  /* variables.c */
/* presupuesto (0x400000): si en este paso ya han corrido enteros eventos por valor de mas de TOPE, los que solo tocan por turno (nada ha
   cambiado) lo dejan para el siguiente, hasta 3 pasos. Asi no coinciden todos en uno. Coste: decimas de ms en la Vita, por evento */
static const uint8_t COSTE[8] = {32, 48, 4, 5, 4, 34, 47, 60}; enum { TOPE = 45 };
static uint32_t gasto, gasto_paso; uint32_t ca_aplaza, ca_corre[8];  /* ca_corre: veces que cada evento ha corrido entero */
uint32_t ca_casilla;  /* paso en que el cursor cambio de casilla por ultima vez */
int ca_lleno(void) { return gasto_paso == at_paso && gasto + COSTE[7] > TOPE + 20u; }  /* en este paso ya no cabe redibujar el mundo */
static inline void gasta(int ev) { if (gasto_paso != at_paso) { gasto_paso = at_paso; gasto = 0; } gasto += COSTE[ev]; ca_corre[ev]++; }
uint64_t calma(int ev, xfn orig, uint32_t esp, uint32_t ecx, uint32_t edx, int (*hecho)(void)) {
    static uint32_t mando;
#ifndef __vita__
    static int leido; if (!leido) { const char *s = getenv("H2_CALMA"); leido = 1; if (s) at_calma = atoi(s); }
#endif
#ifndef __vita__
    { static uint32_t veces[8], v0[8], s0[8], ult; veces[ev]++;  /* de cada 100 veces, cuantas corre entero cada evento, por tramos de 200 pasos */
      if (at_paso % 200u == 0 && ult != at_paso) { ult = at_paso; long h2_frame(void); char b[200]; int n = 0; for (int k = 0; k < 8; k++) { const uint32_t v = veces[k] - v0[k], q = ca_ev[k][1] - s0[k]; n += snprintf(b + n, sizeof b - (size_t)n, " %u", v ? (unsigned)(100u - 100u * q / v) : 0u); v0[k] = veces[k]; s0[k] = ca_ev[k][1]; } h2_log("tramo: fotograma %ld, enteros%s\n", h2_frame(), b); } }
#endif
    if (!(at_calma >> ev & 1) || ca_graba) return orig(esp, ecx, edx);
    /* se aparta del todo (sin mirar ni grabar) cuando no va a servir: mientras se carga o nacen y mueren variables, con botones, y en
       los eventos que nunca se quedan quietos */
    static uint32_t gen, gen_paso; if (gen != vc_gen) { gen = vc_gen; gen_paso = at_paso; }
    /* tras cada pulsacion todo corre entero unos pasos */
    static uint32_t cambio, quieto_botones; const int aguanta = at_calma >> 8 & 1;
    /* firme (0x4000): con la cruceta mantenida lo que cuenta es que el cursor cambie de casilla, no que siga apretada; y tras la
       pulsacion no se olvida lo aprendido (abajo, "ciego") */
    const int firme = at_calma >> 14 & 1; int entero_ya = 0;  /* control Step_0 mira la cruceta para repetir el movimiento */
    if (firme) {
        static uint32_t cp, cg; static uint64_t casilla;
        if (ev == 5 && cg != vc_gen) { cp = var_hueco(LD32(esp + 4u), 0x8ceu); cg = vc_gen; }
        if (cp && cg == vc_gen && LD64(cp) != casilla) { casilla = LD64(cp); quieto_desde = ca_casilla = at_paso; }
    }
    static uint32_t suelta; if (firme && at_mando != mando && !at_mando && !(mando & ~15u) && !at_palanca) { mando = 0; suelta = at_paso; }  /* soltar la cruceta no mueve nada */
    if (firme && ev == 5 && at_paso - suelta < 2u) entero_ya = 1;
    if (firme && at_mando == mando && at_mando && !(at_mando & ~15u) && !at_palanca) { if (ev == 5 && (!(at_calma >> 23 & 1) || at_paso - cambio < 2u || !((at_paso - cambio) & 1u))) entero_ya = 1; }  /* 0x800000: un paso si y otro no */
    else if (at_mando != mando || at_mando || at_palanca) {
        if (at_mando != mando) cambio = at_paso;
        if (((at_mando | mando) & ~15u) || at_palanca) quieto_botones = at_paso;
        mando = at_mando; quieto_desde = at_paso;
    }
    /* la cruceta sola mueve el cursor: a los eventos que no la miran no les hace falta correr enteros (si algo les cambia una variable, se nota) */
    static const uint16_t SORDO[8] = {0x800, 0x1000, 0x800, 0x400, 0x400, 0x2000, 0, 0};
    extern volatile uint32_t at_camara;  /* con la camara en marcha, las unidades recalculan su sitio en la pantalla en cada paso */
    const int sordo = (at_calma & SORDO[ev]) != 0 && !((ev == 3 || ev == 4) && at_paso - at_camara <= 3u), cerca = at_paso - quieto_desde < 12u; const uint32_t quieto = sordo ? quieto_botones : quieto_desde;
    if (at_paso - gen_paso < 20u) return orig(esp, ecx, edx);
    const uint32_t self = LD32(esp + 4u); est *e = busca(ev, self); if (!e) return orig(esp, ecx, edx);
    /* con botones, paneles y mundo no se rehacen los dos en cada fotograma: por turnos, los paneles en el de la pulsacion y el mundo en el
       siguiente (si la camara se mueve, pn_lista lo impide y el mundo se rehace siempre) */
    const int boton = at_paso - quieto <= (firme ? (uint32_t)(at_calma >> 16 & 3) : 3u), turnos = aguanta && boton && ev >= 6 && e->a && e->calma >= 2 && !e->ciego; int rota = 0, pronto = 0;
    /* 0x800000: tras pulsar, lo que ya se conocia y no cabe en el presupuesto de este paso se repite y corre entero en uno de los 3 siguientes.
       Solo con la cruceta: aplazando tambien con los botones de accion se perdia un «confirmar» (visto en el PC) */
    const int aplaza = (at_calma >> 23 & 1) && at_paso - quieto_botones > 12u && boton && !entero_ya && ev != 5 && at_paso >= e->espera && e->a && e->gen == vc_gen && e->calma >= 2 && !e->ciego && e->debe < 3u && gasto_paso == at_paso && gasto + COSTE[ev] > TOPE;
    if (aplaza) { e->debe++; ca_aplaza++; }
    /* tibio (0x1000000): si ya se conocia, la vez entera de los botones tambien se mira por encima. Antes corria a ciegas y obligaba a otra
       entera en el paso siguiente: con la cruceta mantenida el control no descansaba nunca */
    const int tibio = (at_calma >> 24 & 1) && firme && ev != 0 && ((boton && !turnos && !aplaza) || entero_ya) && at_paso >= e->espera && e->a && e->gen == vc_gen && e->calma >= 2 && !e->ciego && e->nlista <= 4096u;
    if (((boton && !turnos && !aplaza) || entero_ya || at_paso < e->espera) && !tibio) { if (at_paso < e->espera && !boton) ca_castigo[ev]++; e->visto = at_paso; e->ciego = 1; ca_motivo[3]++; gasta(ev);
        return orig(esp, ecx, edx); }
    e->visto = at_paso; const uint32_t map = LD32(self + 0x2cu); int nov = 0;
    if (!e->a || e->gen != vc_gen || !map || e->cuantas != LD32(map + 4u)) {
        if (!prepara(e)) return orig(esp, ecx, edx);
        ca_motivo[0]++; nov = 1;
    } else if (e->ciego && firme && e->calma >= 2) pronto = 1;  /* una vez entera mirando solo lo conocido, y a seguir */
    else if (e->ciego) { e->corta |= aguanta && e->calma >= 2; e->calma = 0; }  /* corta: ya se conocia; si una vez entera no ensena nada nuevo, vale */
    else for (uint32_t k = 0; k < e->nviv; k++) {  /* solo las que alguna vez han cambiado */
        const uint32_t i = e->viv[k], p = e->p[i]; const uint64_t x = LD64(p); int f = x != e->desp[i];
        if (__builtin_expect(f, 0) && KIND(p)) f = (uint32_t)x != (uint32_t)e->desp[i];
        if (__builtin_expect(f, 0) && !e->fuera[i] && e->ruido[i] < 6u) { e->ruido[i]++; nov = 1; }
        e->fuera[i] = (uint8_t)f;
    }
    if (tibio) { pronto = 1; nov = 0; }
    /* 0x2000000: si otro le cambia algo pero lo suyo ya se conocia, basta con una vez entera; la siguiente que toque se graba por si habia algo nuevo */
    if (nov && (at_calma >> 25 & 1) && e->calma >= 2 && !turnos && e->a && e->nlista <= 4096u && e->ligeras < 8u) { pronto = 1; nov = 0; }
    e->ciego = 0;
    if ((!nov || turnos) && e->calma >= 2) { uint32_t v = 0; for (uint32_t k = 0; k < e->nx; k++) { const sitio *t = &e->x[k]; if (t->act < 2u) continue; if (t->v == v && k && t->f == t[-1].f && t->a == t[-1].a && t->d == t[-1].d) continue; if (!vale(t)) { nov = rota = 1; break; } v = t->v; } }
    static uint32_t veces_d[2];  /* paneles y mundo se cuentan por dibujos: con uno de cada dos pasos sin dibujar (30 fps), por pasos podia no tocarles nunca */
    const uint32_t cada = ev >= 6 ? at_dibujo : ev == 5 || (sordo && cerca) ? 4u : at_paso - inquieta > 2u ? 8u : 4u;
    /* Step_1 y Step_2 del terreno solo piensan un paso si y otro no (atajos.c): el entero, en uno de los que piensan */
    int toca = turnos ? ((at_paso - cambio) & 1u) == (ev & 1u) : ev == 0 || ev == 2 ? !at_salta() && !((at_paso / 2u + e->fase) % (cada / 2u)) : ev >= 6 ? (++veces_d[ev - 6] + ev) % cada == 0u : !((at_paso + e->fase) % cada);  /* paneles y mundo, en fotogramas distintos */
    if ((at_calma >> 22 & 1) && !turnos && !pronto && !nov && !boton && e->calma >= 2 && !rota) {
        const int cabe = gasto_paso != at_paso || gasto + COSTE[ev] <= TOPE;
        /* Step_1 y Step_2 del terreno no piensan en todos los pasos: si se quedan sin sitio, esperan a su proximo turno */
        if (toca && !cabe && e->debe < 3u) { toca = 0; e->debe++; ca_aplaza++; } else if (!toca && e->debe && (cabe || e->debe >= 3u) && !((ev == 0 || ev == 2) && at_salta())) toca = 1; else if (!toca && e->debe) e->debe++;
    }
    if (aplaza) toca = 0;
    if (e->calma >= 2 && !rota && (turnos || (!nov && !boton) || (aplaza && (!nov || ev >= 6))) && !toca && !pronto) {
        static double zp[4096], zx[NT]; int va = e->nlista <= 4096u; pila = esp;  /* primero se mira todo y despues se escribe */
        for (uint32_t k = 0; va && k < e->nlista; k++) { const uint32_t i = e->lista[k], p = e->p[i]; va = !KIND(p) && !(i == e->reloj && LDD(p) + 1.0 > e->hi[i]) && sigue(LDD(p), num(e->a[i]), num(e->b[i]), e->cte[i], e->gira[i], e->lo[i], e->hi[i], &zp[k]); }
        for (uint32_t k = 0; va && k < e->nx; k++) {
            const sitio *t = &e->x[k]; if (t->act < 2u) continue;
            uint64_t q; if (t->v == DEGM) va = gm_lee(t, &q); else { va = !KIND(t->p); q = LD64(t->p); }
            if (ev >= 6 && t->x == t->y) { zx[k] = num(q); continue; }  /* la ultima vez, dibujar no la cambio: se queda como la haya dejado otro */
            /* marca que otro objeto pone y el dibujo quita (0x8000): si el otro se salto su paso ya esta como la deja el dibujo, y no hay
               que rehacerlo todo por eso */
            if (ev >= 6 && (at_calma >> 15 & 1) && (t->gira & 2u) && q == t->y) { zx[k] = num(q); continue; }
            va = va && sigue(num(q), num(t->x), num(t->y), t->cte, t->gira & 1, t->lo, t->hi, &zx[k]);
        }
        if (va && ev >= 6) va = pn_lista(ev - 6, esp);
#ifndef __vita__
        if (va && ev < 6 && (at_calma >> 9 & 1)) {  /* arnes, vigilar: corre de verdad y dice que se habria quedado sin hacer */
            for (uint32_t i = 0; i < e->n; i++) e->desp[i] = LD64(e->p[i]);
            static uint64_t an[4096]; const uint32_t gv = vc_gen; memcpy(an, e->desp, (e->n < 4096u ? e->n : 4096u) * 8u);
            ntoc = 0; sello++; raro = NULL; GRABA(self); graba_ev = ev; const uint64_t r = orig(esp, ecx, edx); GRABA(0); if (gv != vc_gen) { olvida(e); return r; }
            static uint32_t dichos; uint32_t de;
            for (uint32_t i = 0; i < e->n && i < 4096u && dichos < 4000u; i++) { const uint32_t p = e->p[i]; if (KIND(p) || LD64(p) == an[i]) continue; double q = num(an[i]); for (uint32_t k = 0; k < e->nlista; k++) if (e->lista[k] == i) q = zp[k];
                const double y = LDD(p), d = y > q ? y - q : q - y; if (d > 0.02) { dichos++; h2_log("vigila: paso %u ev %d propia %x: %g -> %g, se habria puesto %g\n", (unsigned)at_paso, ev, (unsigned)nombre_de(p, &de), num(an[i]), y, q); } }
            for (uint32_t i = 0; i < ntoc && dichos < 4000u; i++) { const sitio *t = &toc[i]; if (t->v == DEGM || KIND(t->p) || t->y) continue; const uint64_t y = LD64(t->p); double q = num(t->x); uint32_t act = 9;
                for (uint32_t k = 0; k < e->nx; k++) if (e->x[k].p == t->p) { act = e->x[k].act; if (act >= 2u) q = zx[k]; }
                const double yy = num(y), d = yy > q ? yy - q : q - yy; if (d > 0.02) { dichos++; h2_log("vigila: paso %u ev %d %s %x de %u fila %u elemento %u: %g -> %g, se habria puesto %g (act %u, desde el boton %u)\n", (unsigned)at_paso, ev, t->v ? "lista" : "suelta", (unsigned)nombre_de(t->v ? t->v : t->p, &de), (unsigned)de, (unsigned)t->f, t->v ? (unsigned)(t->p - t->d) / 16u : 0u, num(t->x), yy, q, (unsigned)act, (unsigned)(at_paso - quieto)); } }
            for (uint32_t k = 0; k < e->nviv; k++) { const uint32_t i = e->viv[k]; e->desp[i] = LD64(e->p[i]); }
            return r;
        }
#endif
        if (va) {
            for (uint32_t k = 0; k < e->nlista; k++) STD(e->p[e->lista[k]], zp[k]);
            for (uint32_t k = 0; k < e->nx; k++) { const sitio *t = &e->x[k]; if (t->act < 2u) continue; if (t->v == DEGM) gm_pon(t, zx[k]); else STD(t->p, zx[k]); }
            for (uint32_t k = 0; k < e->nviv; k++) { const uint32_t i = e->viv[k]; e->desp[i] = LD64(e->p[i]); }
            if (ev >= 6) pn_repite(ev - 6, esp);
            ca_saltados++; ca_ev[ev][1]++; g_esp = esp + 4u; return 0;
        }
        ca_motivo[7]++;
#ifndef __vita__
        if (at_paso > 900u) { static uint32_t n; if (n++ % 37u == 0 && n < 60000u) {
            const uint32_t m = LD32(self + 0x2cu);
            for (uint32_t k = 0; k < e->nlista; k++) { const uint32_t i = e->lista[k], p = e->p[i]; double z; if (!KIND(p) && sigue(LDD(p), num(e->a[i]), num(e->b[i]), e->cte[i], e->gira[i], e->lo[i], e->hi[i], &z)) continue; uint32_t id = 0; for (uint32_t j = 0; j < LD32(m); j++) if (LD32(LD32(m + 0x10u) + j * 12u) == p) id = LD32(LD32(m + 0x10u) + j * 12u + 4u);
                h2_log("limite: ev %d propia %x | ahora %g, era %g -> %g, igual %d, de %g a %g\n", ev, (unsigned)id, LDD(p), num(e->a[i]), num(e->b[i]), e->cte[i], e->lo[i], e->hi[i]); }
            for (uint32_t k = 0; k < e->nx; k++) { const sitio *t = &e->x[k]; if (t->act < 2u) continue; uint64_t q; double z; if (t->v == DEGM) gm_lee(t, &q); else q = LD64(t->p); if (sigue(num(q), num(t->x), num(t->y), t->cte, t->gira & 1, t->lo, t->hi, &z)) continue;
                h2_log("limite: ev %d %s %x | ahora %g, era %g -> %g, igual %d, de %g a %g\n", ev, t->v == DEGM ? "GM" : t->v ? "elemento" : "ajena", (unsigned)(t->v == DEGM ? t->a : 0u), num(q), num(t->x), num(t->y), t->cte, t->lo, t->hi); }
        } }
#endif
    }
    e->debe = 0; gasta(ev);
    if (nov) ca_motivo[2]++; else if (e->calma < 2) ca_motivo[1]++; else if (at_paso - quieto <= 3u) ca_motivo[3]++; else ca_motivo[4]++;
    if (nov && (!turnos || rota)) { e->calma = 0; if (ev >= 3 && ev < 6) inquieta = at_paso; }
    /* entero pero sin grabar: solo se mira como cambian los sitios ya conocidos. 1 de cada 8 se graba todo por si hay algo nuevo */
    if (pronto) e->ligeras = 0;
    if ((!nov || turnos) && !rota && e->calma >= 2 && e->ligeras < 8u && e->nlista <= 4096u) {
        static uint64_t ta[4096], tx[NT]; int va = 1; pila = esp;
        for (uint32_t k = 0; k < e->nlista; k++) { const uint32_t p = e->p[e->lista[k]]; if (KIND(p)) va = 0; ta[k] = LD64(p); }
        for (uint32_t k = 0; va && k < e->nx; k++) { const sitio *t = &e->x[k]; if (t->act < 2u) continue; if (t->v == DEGM) va = gm_lee(t, &tx[k]); else { va = !KIND(t->p); tx[k] = LD64(t->p); } }
        if (va) {
            const uint32_t g = vc_gen; const uint64_t r = orig(esp, ecx, edx); ca_enteros++; ca_ev[ev][0]++; ca_ligeros++; e->ligeras++; if (pronto) e->ligeras = 8;  /* la siguiente, grabando */
            if (g != vc_gen) { olvida(e); return r; }
            for (uint32_t k = 0; k < e->nviv; k++) { const uint32_t i = e->viv[k]; e->desp[i] = LD64(e->p[i]); }
            if (hecho && !hecho()) return r;
            int conta = 0;
            for (uint32_t k = 0; k < e->nlista; k++) {
                const uint32_t i = e->lista[k], p = e->p[i]; if (KIND(p)) { e->calma = 0; return r; }
                const uint64_t y = LD64(p), y0 = e->b[i]; if (i != e->reloj && !e->fuera[i] && y0 == ta[k] && y != ta[k] && entero(num(y)) && entero(num(y) - num(ta[k])) && e->d_[i] == num(y) - num(ta[k]) && !copia(e, p)) conta = 1;
                aprende(e, i, num(ta[k]), num(y), num(y0)); e->a[i] = ta[k]; e->b[i] = y;
            }
            for (uint32_t k = 0; k < e->nx; k++) {
                sitio *t = &e->x[k]; if (t->act < 2u) continue; if (!vale(t)) { e->calma = 0; return r; }
                sitio q = *t; t->x = tx[k]; if (t->v == DEGM) { if (!gm_lee(t, &t->y)) { e->calma = 0; return r; } } else { if (KIND(t->p)) { e->calma = 0; return r; } t->y = LD64(t->p); }
                aprende_x(t, &q);
            }
            if (conta) { ca_motivo[6]++; e->calma = 0; }
            return r;
        }
    }
    e->ligeras = 0;
    for (uint32_t i = 0; i < e->n; i++) { if (!e->viva[i] && e->desp[i] && e->desp[i] != LD64(e->p[i])) apunta(e, i); e->a[i] = huella(e->p[i]); }
    ntoc = 0; sello++; raro = NULL; GRABA(self); graba_ev = ev;
#ifndef __vita__
    LARGE_INTEGER t1, t2, t3; static uint64_t dentro, fuera_; static uint32_t maxt, maxn; QueryPerformanceCounter(&t1);
#endif
    const uint64_t r = orig(esp, ecx, edx); GRABA(0); ca_enteros++; ca_ev[ev][0]++;
#ifndef __vita__
    QueryPerformanceCounter(&t2); dentro += (uint64_t)(t2.QuadPart - t1.QuadPart); if (ntoc > maxt) maxt = ntoc; if (e->n > maxn) maxn = e->n;
    if (ca_enteros % 2000 == 0) { for (int k = 0; k < 8; k++) h2_log("calma: evento %d: %u castigos, %u enteros, %u saltados\n", k, (unsigned)ca_castigo[k], (unsigned)ca_ev[k][0], (unsigned)ca_ev[k][1]); h2_log("calma: coste propio %u %% de los eventos; hasta %u sitios y %u variables\n", (unsigned)(dentro ? fuera_ * 100u / dentro : 0), (unsigned)maxt, (unsigned)maxn); dentro = fuera_ = 0; maxt = maxn = 0; }
#endif
#ifndef __vita__
    if (ca_enteros % 2000 == 0) h2_log("calma: %u enteros, %u saltados; motivos: nueva %u, aprendiendo %u, novedad %u, botones %u, le toca %u; con efectos %u, contador %u, limite %u; ligeros %u\n", (unsigned)ca_enteros, (unsigned)ca_saltados, (unsigned)ca_motivo[0], (unsigned)ca_motivo[1], (unsigned)ca_motivo[2], (unsigned)ca_motivo[3], (unsigned)ca_motivo[4], (unsigned)ca_motivo[5], (unsigned)ca_motivo[6], (unsigned)ca_motivo[7], (unsigned)ca_ligeros);
#endif
    if (e->gen != vc_gen) { olvida(e); return r; }  /* solto alguna variable: las direcciones ya no valen */
    if (hecho && !hecho()) { for (uint32_t i = 0; i < e->n; i++) e->desp[i] = LD64(e->p[i]); return r; }  /* lo salto el otro atajo */
    /* act: veces seguidas que cambia. Lo que solo cambia a veces (una bandera al acabar una animacion) no se repite: pasara en
       alguna de las veces enteras; pero la primera vez que se ve algo nuevo hay que volver a aprender. */
#ifndef __vita__
    culpa = 0;
#endif
    const char *mas = raro; uint32_t conta = 0, nx = 0; int nuevo = 0; if (raro) ca_motivo[5]++;
    e->nlista = 0; pila = esp;
    for (uint32_t i = 0; i < e->n; i++) {
        const uint32_t p = e->p[i], k = KIND(p); const uint64_t v = huella(p), a0 = e->a[i], b0 = e->b[i];
        e->desp[i] = LD64(p); e->b[i] = v;
        if (v == a0) { e->cambia[i] = 0; continue; }
        if (!k) aprende(e, i, num(a0), num(v), num(b0));
        apunta(e, i);
        if (!e->visto_[i]) { e->visto_[i] = 1; if (!mas) mas = "variable propia"; }
        if (k) { if (k != 2u || ev >= 3) mas = "texto o lista propios"; }
        else if (e->cambia[i]) { const double d = num(v) - num(a0); if (i != e->reloj && !e->fuera[i] && b0 == a0 && entero(num(v)) && entero(d) && !copia(e, p)) conta = p; e->lista[e->nlista++] = (uint16_t)i; }
        else nuevo = 1;
        e->cambia[i] = 1;
    }
    static uint16_t de[NT]; static uint8_t usado[NT * 2u]; const uint32_t nt = ntoc;  /* de: que sitio de la otra vez es cada uno (0: ninguno) */
    memset(de, 0, nt * sizeof *de); memset(usado, 0, e->nx);
    for (uint32_t j = 0; j < e->nx; j++) {
        const sitio *q = &e->x[j]; uint32_t i = nt;
        if (q->v == DEGM) { for (i = 0; i < nt && !(toc[i].v == DEGM && toc[i].p == q->p && toc[i].a == q->a && toc[i].d == q->d); i++) { } }
        else for (uint32_t h = (q->p * 0x9e3779b1u) >> 19; marca[h] == sello; h = (h + 1u) & 8191u) if (toc[donde[h]].p == q->p) { i = donde[h]; break; }
        if (i < nt) de[i] = (uint16_t)(j + 1u);
    }
    for (uint32_t i = 0; i < nt; i++) {
        sitio t = toc[i]; uint32_t k = 0; int igual = 0;
        if (t.v == DEGM) { if (!gm_lee(&t, &t.y)) { mas = "variable de GameMaker que no es un numero"; continue; } if (t.x == t.y) continue; }
        else {
            const uint32_t k0 = (uint32_t)t.y; k = KIND(t.p); if (!vale(&t)) { if (ev >= 3 && ev < 6) mas = "lista rehecha"; continue; }
            /* una unidad que pone en su casilla lo que ya habia: hay que repetirlo, porque el terreno lo va gastando (cuenta de
               "ocupada" y quien esta encima) y, si no, la casilla se quedaria vacia con la unidad encima */
            t.y = huella(t.p); if (t.x == t.y && k == k0) { if (k || !t.v || ev > 4 || (ev < 3 && !lista_ajena(e, t.v))) continue; igual = 1; }
            if (ev >= 6 && t.v && k <= 1u && k0 <= 1u && (k || k0)) continue;  /* textos de los menus: los paneles se rehacen uno de cada dos fotogramas */
            if (k || k0) { mas = "texto o lista de otro", CULPA(t.v ? t.v : t.p); continue; }
        }
        const sitio *q = de[i] ? &e->x[de[i] - 1u] : NULL; if (q) usado[de[i] - 1u] = 1;
        t.act = 1; t.sin = 0; t.cte = 0; t.d_ = num(t.y) - num(t.x); t.lo = t.hi = num(t.y);
        const uint16_t lectura = ev == 5 && t.v && (t.d_ >= 10000.0 || t.d_ <= -10000.0); if (q) aprende_x(&t, q); else t.gira = 0; t.gira |= lectura;
        if (!q || !q->act) nuevo = 1;
        const uint32_t conta0 = conta; if (!q) { if (!mas) mas = "variable de otro", CULPA(t.v ? t.v : t.p); }
        else { const double d = num(t.y) - num(t.x); /* contador: avanza siempre lo mismo. Los saltos enormes son lecturas de fuera (posicion de la musica) */
            if (ev == 5 && t.v && (d >= 10000.0 || d <= -10000.0)) { }
            else if (!igual && q->act && q->y == t.x && entero(num(t.y)) && entero(d) && d == q->d_ && !(t.v && t.v != DEGM && copia(e, t.v))) conta = t.p, CULPA(t.v ? t.v : t.p); if (q->act) t.act = 2; }
        /* cuentas de casilla ocupada: el terreno las baja y, al llegar a 0, borra al ocupante. Eso solo en las veces enteras */
        if (ev == 0 && t.v && t.v != DEGM && t.d_ < 0.0 && entero(t.d_)) { t.act = 1; if (conta == t.p) conta = conta0; }
        toc[nx++] = t;
    }
    for (uint32_t j = 0; j < e->nx && nx < NT; j++) {  /* las de otras veces, para no tomarlas por nuevas */
        if (usado[j]) continue;
        sitio t = e->x[j]; t.act = 0; if (t.sin++ > 200u) continue;
        toc[nx++] = t;
    }
    if (nx > e->topex) { free(e->x); e->topex = nx + 16u; e->x = malloc(e->topex * sizeof(sitio)); if (!e->x) { e->topex = nx = 0; mas = "sin memoria"; } }
    if (nx) memcpy(e->x, toc, nx * sizeof(sitio));
    e->nx = nx;
    if (conta) ca_motivo[6]++;
    if (mas || conta) { e->calma = 0; if (ev >= 3 && ev < 6 && mas) inquieta = at_paso; if (++e->fallos > 3u) e->espera = at_paso + (at_calma >> 18 & 1 ? 4u : e->fallos < 10u ? e->fallos * 4u : 40u); }
    else { if (e->calma < 100) e->calma++; if (nuevo && ev < 6 && e->calma > 1) e->calma = 1;  /* algo conocido ha vuelto a cambiar: mirar otra vez en el paso siguiente */
         if (e->corta && !nuevo && e->calma < 2) e->calma = 2; if (e->calma >= 2) e->fallos = 0; }
    e->corta = 0;
#ifndef __vita__
    if (mas || conta) { static uint32_t n[8]; const char *q = mas ? mas : "contador"; if (at_paso > 900u && (ev == 0 || ev == 5 || n[ev]++ % 40u == 0) && n[ev] < 1600u) { uint32_t id = 0; const uint32_t m = LD32(self + 0x2cu); if (!mas) for (uint32_t i = 0; i < LD32(m); i++) if (LD32(LD32(m + 0x10u) + i * 12u) == conta) id = LD32(LD32(m + 0x10u) + i * 12u + 4u); h2_log("calma: paso %u, evento %d de %x sigue entero: %s %x\n", (unsigned)at_paso, ev, (unsigned)self, q, (unsigned)id); if (culpa && (ev == 0 || ev == 5) && at_paso > 900u) { uint32_t de; const uint32_t v = nombre_de(culpa, &de); h2_log("culpa: evento %d, variable %x de %u, %s fila %u elemento %d: %g -> %g\n", ev, (unsigned)v, (unsigned)de, culpa_s.v == 0xffffffffu ? "GameMaker" : culpa_s.v ? "lista" : "suelta", (unsigned)culpa_s.f, culpa_s.v == 0xffffffffu ? (int)culpa_s.a : (int)(culpa_s.p - culpa_s.d) / 16, num(culpa_s.x), num(culpa_s.y)); } } }
#endif
#ifndef __vita__
    QueryPerformanceCounter(&t3); fuera_ += (uint64_t)(t3.QuadPart - t2.QuadPart);
#endif
    return r;
}
