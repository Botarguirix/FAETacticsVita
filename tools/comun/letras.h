/* Letras del menu MODS: cambia el dibujo de cada letra de las fuentes del juego por el de un .ttf, en la loseta ya leida.
   Se conservan el sitio y el ancho de cada letra del original (nada se descuadra); las que falten en el .ttf se quedan como estan. */
#pragma once
#include "virtwin.h"
int le_set(vw_file *v, uint8_t *ttf, uint32_t n);  /* 0 bien; se queda con ttf (malloc). NULL: la letra original */
/* Letras ya dibujadas por otro (las del sistema de la Vita): alfa de 8 bits en a (ancho de fila: maxw), con tam (w, h)
   y top = filas desde la linea base hasta la de arriba. cap: alto de las mayusculas en puntos de la loseta. */
typedef int (*le_raster)(uint32_t c, float cap, uint8_t *a, int maxw, int maxh, int *w, int *h, int *top);
int le_set_raster(vw_file *v, le_raster r);        /* 0 bien. NULL: la letra original */
int le_page(uint32_t page);                        /* 1 si en esa pagina hay letras y no se usa la original */
void le_tile(uint32_t page, int x0, int y0, uint32_t *px, uint32_t pitch, int side);  /* px: RGBA; (x0,y0) de la pagina en la esquina */
