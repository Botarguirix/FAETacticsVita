/* data.win original: se abre una vez, se lee desde varios hilos (sceIoPread) y, la primera vez, de sus PNG salen las losetas de
   textura (cache/paginas.fal). Si se corta a medias, la siguiente vez vuelve a empezar: el archivo solo vale cuando esta entero. */
#include <stdio.h>
#include <stdlib.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/power.h>
#include "vr.h"
#include "gfx.h"
#include "comun/vdatos.h"
#include "comun/losetas.h"
#define CACHE VR_DIR "cache"
#define FAL CACHE "/paginas.fal"
extern char vr_ui_text[400]; extern volatile int vr_ui_ver;
static SceUID fd = -1;
static int rd(void *c, uint64_t o, void *d, uint32_t n) { (void)c; return sceIoPread(fd, d, n, (SceOff)o) != (int)n; }
void vr_message(const char *t) { snprintf(vr_ui_text, sizeof vr_ui_text, "%s", t); vr_ui_ver++; for (int i = 0; i < 3; i++) vr_gfx_message(); }
static int prog(void *c, uint32_t done, uint32_t total) {
    static uint64_t last; uint64_t now = sceKernelGetProcessTimeWide(), t0 = *(uint64_t *)c; sceKernelPowerTick(0);
    if (now - last < 250000u) return 0;
    last = now; char b[300]; snprintf(b, sizeof b, "\n\nPREPARANDO LAS TEXTURAS\nPREPARING THE TEXTURES\n\n%u%%   %u S\n\nSOLO LA PRIMERA VEZ\nFIRST RUN ONLY\n", (unsigned)((uint64_t)done * 100 / total), (unsigned)((now - t0) / 1000000)); vr_message(b); return 0;
}
int vr_datos_init(void) {
    fd = sceIoOpen(VR_DATA, SCE_O_RDONLY, 0); SceOff n = fd >= 0 ? sceIoLseek(fd, 0, SCE_SEEK_END) : 0;
    if (fd < 0) { vr_log("falta " VR_DATA " (%08x)\n", (unsigned)fd); return -1; }
    int e = vd_open(rd, NULL, (uint32_t)n); vr_log("data.win: %u bytes, vd_open %d; virtual %u bytes\n", (unsigned)n, e, (unsigned)vd_file.size); if (e) return -2;
    if (vr_gfx_cache_open(FAL)) return 0;
    sceIoMkdir(CACHE, 0777); uint64_t t0 = sceKernelGetProcessTimeWide(); FILE *o = fopen(FAL, "wb"); if (!o) { vr_log("no se puede escribir " FAL "\n"); return -3; }
    setvbuf(o, NULL, _IOFBF, 256 << 10); e = lt_build(&vd_file, o, prog, &t0); if (fclose(o)) e = -9;
    vr_log("losetas: %d en %u ms\n", e, (unsigned)((sceKernelGetProcessTimeWide() - t0) / 1000)); if (e) { sceIoRemove(FAL); return -4; }
    vr_ui_text[0] = 0; vr_ui_ver++; vr_gfx_message(); return vr_gfx_cache_open(FAL) ? 0 : -5;
}

/* ReadPNG del motor (0x2ab7420: png, tamano, *ancho, *alto, reducir): para una pagina de mentira de data.win devuelve un bufer
   pequeno con la marca (5A C3 pagina FF) y el tamano de verdad; al llegar a Direct3D, com.c la cambia por sus losetas. Sin esto
   haria falta memoria para la pagina entera (256 MiB la mayor). Los demas PNG, como siempre. engine_over.sh la pone en su lugar */
extern uint64_t orig_2ab7420(uint32_t, uint32_t, uint32_t);
uint64_t f_2ab7420(uint32_t esp, uint32_t ecx, uint32_t edx) {
    static uint32_t mark[256][16]; const uint8_t *b = P(ARG(0));
    if (b && ARG(1) >= 57 && b[41] == 0x5A && b[42] == 0xC3 && b[43] < vd_file.npag && b[44] == 255 && !memcmp(b + 37, "IDAT", 4)) {
        const uint32_t k = b[43], w = __builtin_bswap32(LD32(ARG(0) + 16)), h = __builtin_bswap32(LD32(ARG(0) + 20));
        if (w == vd_file.pag[k].w && h == vd_file.pag[k].h) {
            for (int i = 0; i < 16; i++) memcpy(&mark[k][i], b + 41, 4);
            static int n; if (n++ < 200) vr_log("  pagina %u: %ux%u\n", (unsigned)k, (unsigned)w, (unsigned)h);
            ST32(ARG(2), w); ST32(ARG(3), h); g_esp = esp + 4u; return W32(mark[k]);
        }
    }
    return orig_2ab7420(esp, ecx, edx);
}
