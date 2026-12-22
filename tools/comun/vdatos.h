/* Lo que la capa nativa saca de data.win (siempre el original de Steam): archivo virtual, shaders y tabla de sonidos. */
#pragma once
#include "virtwin.h"
#include "mezcla.h"
extern vw_file vd_file;
int vd_open(vw_read_fn rd, void *ctx, uint32_t size);   /* 0 bien */
int vd_shader_find(const uint8_t sum[16]);              /* por la suma del DXBC del shader de pixeles; -1 si no es del juego */
const char *vd_shader_name(int i);
char *vd_shader_source(int i);                          /* GLSL ES de pixeles; free() al acabar */
uint32_t vd_sounds(mz_snd **out, int *ext, char ext_name[64]);  /* cuantos; ext: indice del que va en un archivo aparte */
