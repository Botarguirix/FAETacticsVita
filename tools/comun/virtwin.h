/* data.win "virtual": el juego lee esto en lugar del original de 1 GB, que no se toca ni se copia recortado.
   GameMaker carga data.win ENTERO en RAM y 969 MiB son sonidos sin comprimir. Aqui el archivo se ve igual salvo que
   cada sonido trae solo unas muestras de silencio; el audio de verdad se lee del original al sonar (vw_sound).
   Con vw_opt_tex tambien las paginas PNG se cambian por otras minimas (ver vw_page). Comun al PC y a la Vita. */
#pragma once
#include <stdint.h>
typedef int (*vw_read_fn)(void *ctx, uint64_t off, void *dst, uint32_t n);  /* 0 = leidos los n bytes */
typedef struct { uint32_t off, size; uint32_t rate; uint16_t ch, bits; } vw_snd;   /* muestras PCM en el original */
typedef struct { uint32_t off, size, w, h; } vw_pag;                               /* PNG en el original */
typedef struct {
    vw_read_fn rd; void *ctx;
    uint32_t real_size, size;       /* tamano real y virtual */
    uint32_t nsnd, npag; vw_snd *snd; vw_pag *pag;
    uint32_t cut;                   /* hasta aqui, bytes del original (con parches) */
    uint8_t *tail; uint32_t ntail;  /* desde `cut`, bytes fabricados */
    struct { uint32_t at, v; } *patch; uint32_t npatch;
} vw_file;
int vw_open(vw_file *f, vw_read_fn rd, void *ctx, uint32_t real_size, int opt_tex);  /* 0 bien; <0 formato inesperado */
int vw_read(vw_file *f, uint32_t off, void *dst, uint32_t n);                        /* bytes leidos; -1 error */
void vw_close(vw_file *f);
