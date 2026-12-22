/* Coordenadas de una pagina -> atlas de losetas. Cada triangulo va a la loseta que lo contiene; si no cabe en ninguna, se
   corta por la rejilla. Sin GPU ni consola: se prueba en el PC (tools/pruebas/prueba_recorte.c). */
#pragma once
#include <stdint.h>
typedef struct { float p[3]; uint32_t c; float t[2], o[2]; } rc_vtx;  /* t: coordenadas (0..1 de la pagina); o: lo que se suma ya en el atlas */
/* da el sitio de la loseta (su esquina, margen incluido) en pixeles del atlas; 0: vacia o no cabe -> no se dibuja */
typedef int (*rc_slot)(void *ctx, uint32_t tile, int *ax, int *ay);
/* `in`: n vertices (triangulos sueltos) con t en 0..1; pad: pixeles que el shader mira alrededor. Devuelve los de salida, o -1 si no caben */
int rc_cut(const rc_vtx *in, int n, uint32_t w, uint32_t h, uint32_t cols, uint32_t rows, float pad, float atlas, rc_slot f, void *ctx, rc_vtx *out, int max);
