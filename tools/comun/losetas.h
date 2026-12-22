/* Paginas de textura de data.win -> losetas sin perdida. La mayor es de 8192x8192 (256 MiB en RGBA) y la GPU de la
   Vita admite 4096, asi que cada pagina se parte en losetas de 256x256 con LT_M pixeles de margen repetidos por cada
   lado (los shaders del juego miran pixeles vecinos). Una loseta con 256 colores o menos va en P8; si no, en RGBA.
   Lo hace la Vita la primera vez con los PNG del original y guarda el resultado (LZ4) en la carpeta de cache. */
#pragma once
#include <stdint.h>
#include <stdio.h>
#include "virtwin.h"
#define LT_S 256          /* lado de la loseta */
#define LT_M 16           /* margen */
#define LT_P (LT_S - 2 * LT_M)  /* lado util: 224 */
#define LT_MAGIC 0x314C4146u  /* FAL1 */
enum { LT_ZERO, LT_P8, LT_RGBA };   /* ZERO: toda a cero */
typedef struct { uint32_t off, n, fmt; } lt_tile;                 /* n: bytes comprimidos */
typedef struct { uint32_t w, h, cols, rows, first; } lt_page;
typedef struct { uint32_t magic, npag, ntile, src_size; } lt_head;  /* seguida de lt_page[npag] y lt_tile[ntile] */
#define LT_RAW(f) ((f) == LT_P8 ? 1024u + LT_S * LT_S : 4u * LT_S * LT_S)   /* P8: paleta de 256 y los indices */
typedef int (*lt_prog)(void *ctx, uint32_t done, uint32_t total);   /* avance; distinto de 0: parar */
/* escribe el archivo de cache; 0 bien. La cabecera se escribe al final: un corte a medias no deja un archivo valido */
int lt_build(vw_file *v, FILE *out, lt_prog prog, void *ctx);
uint32_t lt_unlz4(const uint8_t *s, uint32_t n, uint8_t *out, uint32_t cap);  /* bytes escritos, 0 si esta mal */
