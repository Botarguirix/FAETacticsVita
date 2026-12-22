/* Letras del menu MODS: cambia el dibujo de cada letra de las fuentes del juego por el de un .ttf, en la loseta ya leida.
   Se conservan el sitio y el ancho de cada letra del original (nada se descuadra); las que falten en el .ttf se quedan como estan. */
#pragma once
#include "virtwin.h"
int le_set(vw_file *v, uint8_t *ttf, uint32_t n);  /* 0 bien; se queda con ttf (malloc). NULL: la letra original */
int le_page(uint32_t page);                        /* 1 si en esa pagina hay letras y no se usa la original */
void le_tile(uint32_t page, int x0, int y0, uint32_t *px, uint32_t pitch, int side);  /* px: RGBA; (x0,y0) de la pagina en la esquina */
