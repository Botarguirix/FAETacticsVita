/* Sonido: las 8 funciones audio_* que usa el juego van al mezclador (comun/mezcla.c) en lugar de al OpenAL del motor, que
   queda sin dispositivo. Un hilo lee data.win y otro mezcla y entrega 512 tramas a la salida BGM, los dos en el nucleo 2.
   Convenio de las funciones integradas de GameMaker (cdecl): f(RValue *resultado, self, other, argc, RValue *args). */
#include <stdlib.h>
#include <stdio.h>
#include <psp2/audioout.h>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include "vr.h"
#include "comun/vdatos.h"
#define STB_VORBIS_HEADER_ONLY
#include "third_party/stb_vorbis.c"
#define GRAIN 512
static SceKernelLwMutexWork mx; static SceUID wake; static int port = -1; uint32_t vr_audio_us, vr_audio_n;
void mz_lock(void) { sceKernelLockLwMutex(&mx, 1, NULL); }
void mz_unlock(void) { sceKernelUnlockLwMutex(&mx, 1); }
static char ogg_path[128]; static stb_vorbis *ogg; static uint64_t ogg_at;
int mz_ogg_read(int snd, uint64_t at, void *dst, uint32_t n) {
    (void)snd; if (!ogg) { int e = 0; ogg = stb_vorbis_open_filename(ogg_path, &e, NULL); if (!ogg) { static int m; if (!m++) vr_log("audio: no se puede abrir %s (%d)\n", ogg_path, e); return -1; } }
    if (at != ogg_at) { stb_vorbis_seek(ogg, (unsigned)(at / 4)); ogg_at = at; }
    int k = stb_vorbis_get_samples_short_interleaved(ogg, 2, dst, (int)(n / 2)); if (k > 0) ogg_at += 4u * (uint32_t)k; return k * 4;
}
static int io(SceSize a, void *p) { (void)a; (void)p; for (;;) { if (!mz_io()) { SceUInt to = 10000; sceKernelWaitSema(wake, 1, &to); } } return 0; }
static int out(SceSize a, void *p) {
    (void)a; (void)p; static int16_t b[2][GRAIN * 2] __attribute__((aligned(64)));
    for (int k = 0;; k ^= 1) { uint32_t t = sceKernelGetProcessTimeLow(); mz_mix(b[k], GRAIN); vr_audio_us += sceKernelGetProcessTimeLow() - t; vr_audio_n++; sceAudioOutOutput(port, b[k]); }
    return 0;
}

static double arg(uint32_t args, int i) {  /* RValue de 16 bytes: valor y tipo (0 real, 7 int32, 10 int64, 13 bool) */
    uint32_t r = args + 16u * (uint32_t)i, k = LD32(r + 12) & 0xFFFFFFu;
    return k == 7 ? (double)(int32_t)LD32(r) : k == 10 ? (double)(int64_t)LD64(r) : k == 0 || k == 13 ? LDD(r) : 0;
}
#define GML(nm) static uint64_t nm(uint32_t esp, uint32_t ecx, uint32_t edx)
#define A(i) arg(ARG(4), i)
#define DONE() do { g_esp = esp + 4u; return 0; } while (0)
static void result(uint32_t r, double v) { STD(r, v); ST32(r + 12, 0); }
static void played(int s, int h) { static int n; if (n++ < 30) vr_log("  suena %d: %d\n", s, h); }
GML(g_emitter) { UNUSED_REGS; result(ARG(0), mz_emitter()); DONE(); }
GML(g_play_on) { UNUSED_REGS; int h = mz_play((int)A(0), (int)A(1), A(2) > 0, (float)A(3)); played((int)A(1), h); sceKernelSignalSema(wake, 1); result(ARG(0), h); DONE(); }
GML(g_play) { UNUSED_REGS; int h = mz_play(-1, (int)A(0), A(2) > 0, (float)A(1)); played((int)A(0), h); sceKernelSignalSema(wake, 1); result(ARG(0), h); DONE(); }
GML(g_playing) { UNUSED_REGS; result(ARG(0), mz_is_playing((int)A(0))); DONE(); }
GML(g_stop) { UNUSED_REGS; mz_stop((int)A(0)); DONE(); }
GML(g_gain) { UNUSED_REGS; mz_gain((int)A(0), (float)A(1), (int)A(2)); DONE(); }
GML(g_get_gain) { UNUSED_REGS; result(ARG(0), mz_get_gain((int)A(0))); DONE(); }
GML(g_pitch) { UNUSED_REGS; mz_pitch((int)A(0), (float)A(1)); DONE(); }
GML(g_em_gain) { UNUSED_REGS; mz_emitter_gain((int)A(0), (float)A(1)); DONE(); }
void dispatch_override(uint32_t a, uint64_t (*f)(uint32_t, uint32_t, uint32_t));

static int rd(void *c, uint64_t o, void *d, uint32_t n) { (void)c; return vd_file.rd(vd_file.ctx, o, d, n); }
void vr_audio_init(void) {
    mz_snd *s; int ext; char nm[64]; uint32_t n = vd_sounds(&s, &ext, nm); sceKernelCreateLwMutex(&mx, "fae_audio", 0, 0, NULL); wake = sceKernelCreateSema("fae_audio", 0, 0, 1 << 20, NULL);
    snprintf(ogg_path, sizeof ogg_path, VR_DIR "%s", nm); int e = n ? mz_init(s, n, rd, NULL) : -1; free(s);
    port = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, GRAIN, MZ_RATE, SCE_AUDIO_OUT_MODE_STEREO);
    vr_log("audio: %u sonidos (%d), salida %08x, aparte %s\n", (unsigned)n, e, (unsigned)port, ogg_path); if (e || port < 0) return;
    SceUID a = sceKernelCreateThread("fae_lectura", io, 0x10000100 - 4, 0x10000, 0, SCE_KERNEL_CPU_MASK_USER_2, NULL), b = sceKernelCreateThread("fae_mezcla", out, 0x10000100 - 32, 0x4000, 0, SCE_KERNEL_CPU_MASK_USER_2, NULL);
    if (a < 0 || b < 0) vr_log("audio: sin hilos (%08x, %08x)\n", (unsigned)a, (unsigned)b);
    sceKernelStartThread(a, 0, NULL); sceKernelStartThread(b, 0, NULL);
    dispatch_override(0x2b149e0u, g_emitter); dispatch_override(0x2b15370u, g_play_on); dispatch_override(0x2b15270u, g_play); dispatch_override(0x2b150f0u, g_playing); dispatch_override(0x2b15a90u, g_stop);
    dispatch_override(0x2b158b0u, g_gain); dispatch_override(0x2b14fe0u, g_get_gain); dispatch_override(0x2b159b0u, g_pitch); dispatch_override(0x2b154c0u, g_em_gain);
}
