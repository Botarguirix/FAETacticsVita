/* Mezclador de sonido: sustituye a las 8 funciones audio_* que usa el juego. Lee el PCM del data.win original
   mientras suena (nada se carga entero ni se convierte) y mezcla en estereo de 16 bits a 44100 Hz.
   Volumen como en GameMaker: sonido * instancia * emisor, con tope 1. Tres hilos: el juego (ordenes), el de lectura
   (mz_io) y el de salida (mz_mix); el cerrojo lo ponen mz_lock/mz_unlock (los da cada plataforma). */
#pragma once
#include <stdint.h>
#define MZ_RATE 44100
#define MZ_HANDLE 100000   /* las instancias empiezan aqui; por debajo, indices de sonido */
typedef struct { uint64_t off; uint32_t size, rate; uint16_t ch; int ogg; float gain, pitch; } mz_snd;  /* ogg: archivo aparte */
typedef int (*mz_read)(void *ctx, uint64_t off, void *dst, uint32_t n);
int mz_init(const mz_snd *s, uint32_t n, mz_read rd, void *ctx);   /* copia la tabla; 0 bien */
int mz_emitter(void);
void mz_emitter_gain(int e, float g);
int mz_play(int emitter, int snd, int loop, float prio);           /* emitter -1: ninguno. Devuelve la instancia, o -1 */
int mz_is_playing(int id);
void mz_stop(int id);
void mz_gain(int id, float g, int ms);
float mz_get_gain(int id);
void mz_pitch(int id, float p);
int mz_io(void);                       /* rellena la voz mas necesitada; 0: no habia nada que hacer */
void mz_mix(int16_t *out, int frames); /* siempre escribe `frames` tramas */
extern uint32_t mz_starved;            /* bloques en que a una voz le faltaron datos */
extern void mz_lock(void), mz_unlock(void);
/* sonidos en OGG (music_doro_boss): los da la plataforma. read: bytes de PCM estereo a la frecuencia del sonido, 0 fin, <0 error */
extern int mz_ogg_read(int snd, uint64_t at, void *dst, uint32_t n);
