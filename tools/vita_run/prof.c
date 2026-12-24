/* Medidor en la Vita: un hilo en otro nucleo mira cada milisegundo que hace el juego. Dos datos: la capa
   (vr_where: juego, dibujo, espera de la pantalla, registro, resto de Direct3D) y, en la capa "juego", el
   script de GML en marcha con su linea (pila SYYStackTrace de GameMaker, cabeza en 0x2f87930).
   vr_prof_dump(), desde Present cada 10 s, deja en run.txt el reparto y lo mas caro, y empieza de cero.
   Lo que sale bajo un script incluye las funciones integradas de GameMaker que el script llama.
   Relojes: el juego pide el maximo oficial, 444/222/222/166 (decision del usuario, 06-12-2026), y nunca baja
   los que haya. El overclock a 500 sigue siendo cosa del usuario con PSVshell. */
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/power.h>
#include <malloc.h>
#include <stdio.h>
#include "vr.h"
#include "fae_addr.h"

volatile int vr_where;
volatile uint32_t vr_slot;       /* metodo de Direct3D en marcha (com.c) */
const char *vr_slot_name(uint32_t s);
static uint16_t slot_n[2048];
void vr_prof_dump(uint32_t frames);
static const char *const W[] = {"juego", "dibujo", "pantalla", "registro", "Direct3D"};
#define N 4096u
#define SEEN 0x80000000u
static struct { uint32_t name, line, n; } tab[N];
static struct { uint32_t name, n, seen; } inc[1024];  /* por script, con todo lo que llama */
static volatile uint32_t count[5], total, hold, kind[3];  /* kind: logica, dibujo, motor */

/* PC_MUESTRAS: parar un instante el hilo del juego y leer por donde va (llamadas que Sony hizo para maquinas virtuales).
   Cada 10 s deja las muestras en pc.bin; tools/vita_run/pc.py las junta por funcion con el .elf. */
/* #define PC_MUESTRAS */
#ifdef PC_MUESTRAS
#include <psp2/io/fcntl.h>
int sceKernelSuspendThreadForVM(SceUID t); int sceKernelResumeThreadForVM(SceUID t); int sceKernelGetThreadContextForVM(SceUID t, void *cpu, void *vfp);
static uint32_t pc_m[12000][8]; static volatile uint32_t pc_n; static volatile SceUID pc_hilo; static uint32_t pc_ctx[128], pc_vfp[256]; static int pc_err, pc_ec, pc_ev = -1;  /* pc_ec: ultimo error; pc_ev: tamano de los registros de coma flotante, o 0 sin ellos */
/* el primer campo es el tamano de la estructura, sin documentar: se busca una vez */
static int pc_lee(SceUID h) {
    static uint32_t tc; if (pc_ev >= 0) { pc_ctx[0] = tc; pc_vfp[0] = (uint32_t)pc_ev; return sceKernelGetThreadContextForVM(h, pc_ctx, pc_ev ? pc_vfp : NULL); }
    int e = 0;
    for (uint32_t c = 0x40; c <= 0x100; c += 4) for (uint32_t v = 0; v <= 0x240; v += v ? 4 : 0x40) {
        pc_ctx[0] = c; pc_vfp[0] = v; e = sceKernelGetThreadContextForVM(h, pc_ctx, v ? pc_vfp : NULL); if (e >= 0) { tc = c; pc_ev = (int)v; return e; }
    }
    return e;
}
static void pc_mira(uint32_t donde) {
    const SceUID h = pc_hilo; if (h <= 0 || pc_n >= 12000 || pc_err > 20) return;
    int e = sceKernelSuspendThreadForVM(h); if (e < 0) { pc_err++; pc_ec = e; return; }
    e = pc_lee(h); sceKernelResumeThreadForVM(h);
    if (e < 0) { pc_err++; pc_ec = e; return; }
    uint32_t *m = pc_m[pc_n]; m[0] = donde; memcpy(m + 1, pc_ctx + 12, 28); pc_n++;  /* sp, lr y pc caen aqui, haya o no campo de tamano */
}
static void pc_guarda(uint32_t f) {
    static int una; if (pc_hilo && una < 2) { una++; vr_log("pc: error %08x (%d veces), tamanos %x y %x\n", (unsigned)pc_ec, pc_err, (unsigned)pc_ctx[0], (unsigned)pc_ev); vr_log("pc: base %08x, registros", (unsigned)(uintptr_t)vr_prof_dump); for (int i = 0; i < 24; i++) vr_log(" %x", (unsigned)pc_ctx[i]); vr_log("\n"); }
    const SceUID d = sceIoOpen("ux0:data/faetactics/pc.bin", SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
    if (d >= 0) { const uint32_t c[3] = {(uint32_t)(uintptr_t)vr_prof_dump, pc_n, f}; sceIoWrite(d, c, 12); sceIoWrite(d, pc_m, pc_n * 32u); sceIoClose(d); }
    pc_n = 0; pc_hilo = sceKernelGetThreadId();
}
#else
#define pc_mira(d) ((void)0)
#define pc_guarda(f) ((void)0)
#endif

/* PRUEBA_VIVO: con el juego abierto, ux0:data/faetactics/prueba.txt cambia los trucos: "calma grupo omite dibujo" (255 1 1 3) */
#define PRUEBA_VIVO
#ifdef PRUEBA_VIVO
#include <psp2/io/fcntl.h>
static void recorrido_vivo(void) {  /* imports_ext.c: recorrido */
    extern char vr_rec[4096]; extern volatile int vr_rec_n; static char b[4096]; int n = 0;
    const SceUID f = sceIoOpen("ux0:data/faetactics/recorrido.txt", SCE_O_RDONLY, 0); if (f < 0) return;
    memset(b, 0, sizeof b); sceIoRead(f, b, sizeof b - 1); sceIoClose(f);
    static int visto = -1; if (sscanf(b, "%d", &n) != 1) return; if (visto < 0) { visto = n; return; }  /* el que ya estaba al arrancar no se pulsa */
    if (n != visto) { visto = n; memcpy(vr_rec, b, sizeof b); vr_rec_n = n; }
}
static void prueba_vivo(void) {
    recorrido_vivo();
    extern volatile int at_calma, vr_grupo, vr_omite; extern volatile uint32_t at_dibujo; char b[64] = ""; int c, g, o, d;
    const SceUID f = sceIoOpen("ux0:data/faetactics/prueba.txt", SCE_O_RDONLY, 0); if (f < 0) return;
    sceIoRead(f, b, sizeof b - 1); sceIoClose(f);
    if (sscanf(b, "%d %d %d %d", &c, &g, &o, &d) == 4 && d > 0) { at_calma = c; vr_grupo = g; vr_omite = o; at_dibujo = (uint32_t)d; }
}
#else
#define prueba_vivo() ((void)0)
#endif
static int ok_ptr(uint32_t p) { return p >= 0x81000000u && p < 0xA0000000u; }
/* los nombres de guiones son textos fijos del .exe: fuera de el es un puntero caducado, y leerlo tumbaba el juego */
static int ok_nom(uint32_t p) { return p >= D(0x401000u) && p < D(0x3200000u); }
static int sampler(SceSize a, void *b) {
    (void)a; (void)b;
    for (;;) {
#ifdef PC_MUESTRAS
        const int us = 1000;
#else
        const int us = 4000;  /* mirar menos: el medidor tambien quita tiempo */
#endif
        sceKernelDelayThread((SceUInt)us);
        { static int n; extern volatile int vr_log_lazy; extern void vr_log_flush(void); if (++n >= 1000000 / us && vr_log_lazy) { n = 0; vr_log_flush(); } }
        { static int n; if (++n >= 2000000 / us) { n = 0; prueba_vivo(); } }
        if (hold) continue;
        int w = vr_where; total++; count[w]++;
        pc_mira((uint32_t)w);
        if (w == 4 && vr_slot < 2048) slot_n[vr_slot]++;
        if (w) continue;
        uint32_t p = LD32(D(FAE_GMLSTACK)), nm = 0, ln = 0;
        if (ok_ptr(p)) { nm = LD32(p + 4); ln = LD32(p + 8) & ~SEEN; }
        {   /* evento que empezo todo: si es de dibujo o de logica */
            uint32_t r = p, g = 0;
            while (ok_ptr(r) && g++ < 60) {
                uint32_t m = LD32(r + 4), x = LD32(r);
                if (ok_nom(m)) for (uint32_t i = 0, h = m * 2654435761u >> 22; i < 16; i++) { uint32_t k = (h + i) % 1024u; if (!inc[k].n) inc[k].name = m; if (inc[k].name == m) { if (inc[k].seen != total) { inc[k].seen = total; inc[k].n++; } break; } }
                if (!ok_ptr(x)) break;
                r = x;
            }
            uint32_t rn = ok_ptr(p) ? LD32(r + 4) : 0; kind[!ok_nom(rn) ? 2 : strstr(P(rn), "_Draw_") ? 1 : 0]++;
        }
        uint32_t h = (nm * 31u + ln * 2654435761u) >> 7;
        for (uint32_t i = 0; i < 16; i++) {
            uint32_t k = (h + i) % N;
            if (!tab[k].n) { tab[k].name = nm; tab[k].line = ln; tab[k].n = 1; break; }
            if (tab[k].name == nm && tab[k].line == ln) { tab[k].n++; break; }
        }
    }
    return 0;
}
static void clocks(void) {
    vr_log("relojes: CPU %d, bus %d, GPU %d, xbar %d MHz\n", scePowerGetArmClockFrequency(), scePowerGetBusClockFrequency(),
           scePowerGetGpuClockFrequency(), scePowerGetGpuXbarClockFrequency());
}
/* Cuanto corre de verdad el hilo del juego (lo demas es esperar o que otro hilo le quite el nucleo). Los contadores del
   procesador (ScePerf) no estan en una consola de tienda: sceSysmoduleLoadModule da 805a1000. */
static void marcha(uint32_t f, double ms) {
    static uint64_t antes; extern void vc_banco(uint32_t); SceKernelThreadInfo ti; memset(&ti, 0, sizeof ti); ti.size = sizeof ti;
    const int r = sceKernelGetThreadInfo(sceKernelGetThreadId(), &ti); uint64_t run; memcpy(&run, &ti.runClocks, 8);
    vr_log("hilo del juego: en marcha %.1f de %.1f ms (%x), nucleo %d, desalojado %d veces, soltado %d\n", (double)(run - antes) / 1000.0 / f, ms, (unsigned)r, (int)ti.currentCpuId, (int)ti.intrPreemptCount, (int)ti.threadReleaseCount); antes = run;
    vc_banco(f); { extern void vr_banco(void); vr_banco(); }
}
static void sube(void) {
    /* subir la CPU puede bajar la GPU (paso en la v7: 222 -> 111): la GPU va la ultima y se mira otra vez cada pocos segundos (vr_prof_dump) */
    for (int i = 0; i < 3 && (scePowerGetArmClockFrequency() < 444 || scePowerGetBusClockFrequency() < 222 || scePowerGetGpuClockFrequency() < 222 || scePowerGetGpuXbarClockFrequency() < 166); i++) {
        if (scePowerGetArmClockFrequency() < 444) scePowerSetArmClockFrequency(444);
        if (scePowerGetBusClockFrequency() < 222) scePowerSetBusClockFrequency(222);
        if (scePowerGetGpuXbarClockFrequency() < 166) scePowerSetGpuXbarClockFrequency(166);
        scePowerSetGpuClockFrequency(222);
    }
}
void vr_prof_init(void) {
    clocks(); sube();
    clocks();
    SceUID t = sceKernelCreateThread("medidor", sampler, 0x10000100 - 32, 0x4000, 0, SCE_KERNEL_CPU_MASK_USER_2, NULL);
    if (t >= 0) sceKernelStartThread(t, 0, NULL); else vr_log("medidor: sin hilo (%08x)\n", (unsigned)t);
}
void vr_prof_dump(uint32_t frames) {
    static uint64_t last; static uint32_t f0;
    uint64_t now = sceKernelGetProcessTimeWide();
    if (now - last < 10000000u) return;
    hold = 1; pc_guarda(frames - f0); { extern volatile int vr_log_lazy; if (frames > 100) vr_log_lazy = 1; }
    uint32_t t = total ? total : 1, f = frames - f0 ? frames - f0 : 1;
    double ms = (double)(now - last) / 1000.0 / f;
    vr_log("medidor: %u fotogramas, %.1f ms cada uno:", (unsigned)f, ms);
    for (int i = 0; i < 5; i++) { vr_log(" %s %.1f", W[i], ms * count[i] / t); count[i] = 0; }
    extern uint32_t vr_pool_used(void); 
    float wk, pr; { extern uint32_t vr_q_us[2]; pr = vr_q_us[1] / 1000.0f / f; wk = (float)ms - (vr_q_us[0] + vr_q_us[1]) / 1000.0f / f; vr_log(" | hilo de dibujo: parado %.1f, trabajando %.1f, presentando %.1f", vr_q_us[0] / 1000.0 / f, ms - (vr_q_us[0] + vr_q_us[1]) / 1000.0 / f, vr_q_us[1] / 1000.0 / f); vr_q_us[0] = vr_q_us[1] = 0; }
    { extern void vr_opt_rates(unsigned *, unsigned *); unsigned a, b; vr_opt_rates(&a, &b); vr_log(" | %u pasos y %u dibujos por segundo", a, b); }
    { extern uint32_t at_saltados, at_hechos; static uint32_t s0, h0; vr_log(" | terreno %u pensados, %u saltados", (unsigned)(at_hechos - h0), (unsigned)(at_saltados - s0));
      extern uint32_t ca_crudo; extern volatile uint32_t at_mando, at_palanca; { extern uint32_t ca_ev[8][2]; static uint32_t v[2][2]; for (int k = 0; k < 2; k++) { vr_log("%s %u rehechos, %u repetidos", k ? ", mundo" : " | paneles", (unsigned)(ca_ev[6 + k][0] - v[k][0]), (unsigned)(ca_ev[6 + k][1] - v[k][1])); v[k][0] = ca_ev[6 + k][0]; v[k][1] = ca_ev[6 + k][1]; } }
      vr_log(" | mando %08x palanca %u (%08x)", (unsigned)at_mando, (unsigned)at_palanca, (unsigned)ca_crudo); extern uint32_t ca_enteros, ca_saltados, ca_motivo[8], ca_ligeros; static uint32_t e0, c0, m0[8], l0; vr_log(" | calma: %u enteros (%u ligeros) y %u saltados (nueva %u, aprendiendo %u, novedad %u, botones %u, turno %u; con efectos %u, contador %u, limite %u)", (unsigned)(ca_enteros - e0), (unsigned)(ca_ligeros - l0), (unsigned)(ca_saltados - c0), (unsigned)(ca_motivo[0] - m0[0]), (unsigned)(ca_motivo[1] - m0[1]), (unsigned)(ca_motivo[2] - m0[2]), (unsigned)(ca_motivo[3] - m0[3]), (unsigned)(ca_motivo[4] - m0[4]), (unsigned)(ca_motivo[5] - m0[5]), (unsigned)(ca_motivo[6] - m0[6]), (unsigned)(ca_motivo[7] - m0[7])); l0 = ca_ligeros; e0 = ca_enteros; c0 = ca_saltados; memcpy(m0, ca_motivo, sizeof m0); s0 = at_saltados; h0 = at_hechos; }
    vr_log("; juego = logica %.1f + dibujo %.1f + motor %.1f", ms * kind[0] / t, ms * kind[1] / t, ms * kind[2] / t); kind[0] = kind[1] = kind[2] = 0;
    vr_log("; heap %u KiB\n", (unsigned)(vr_pool_used() >> 10));
    {   /* que frena: el mayor de los tiempos medidos (la espera de presentar incluye la GPU y el refresco) */
        extern uint32_t vr_tile_us, vr_tile_miss; const float tl = vr_tile_us / 1000.0f / f;
        if (ms > 17.5) vr_log("  %s %.1f ms por fotograma\n", tl > 5 ? "[bandwidth-bound] leer losetas de la tarjeta:" : pr > wk && pr > 8 ? "[GPU-bound] la GPU no termina a tiempo:" : wk > ms * .85f ? "[CPU-bound] hilo de dibujo:" : "[CPU-bound] hilo del juego:", ms);
        if (vr_tile_miss) vr_log("  [VMEM-bound] el atlas de losetas no alcanza: %u veces\n", (unsigned)vr_tile_miss);
        extern unsigned int _newlib_heap_size_user __attribute__((weak)); const uint32_t cap = &_newlib_heap_size_user ? _newlib_heap_size_user : 128u << 20, us = (uint32_t)mallinfo().uordblks; if (us + (4u << 20) > cap) vr_log("  [RAM-bound] newlib usa %u de %u KiB\n", (unsigned)(us >> 10), (unsigned)(cap >> 10));
    }
    { extern uint32_t vr_tile_n, vr_tile_us, vr_tile_miss, vr_audio_us, vr_audio_n, mz_starved; vr_log("  losetas leidas %u (%u us cada una), sin hueco %u; audio %u us por bloque de 11,6 ms, sin datos %u\n", (unsigned)vr_tile_n, (unsigned)(vr_tile_n ? vr_tile_us / vr_tile_n : 0), (unsigned)vr_tile_miss,
        (unsigned)(vr_audio_n ? vr_audio_us / vr_audio_n : 0), (unsigned)mz_starved); vr_tile_n = vr_tile_us = vr_tile_miss = vr_audio_us = vr_audio_n = mz_starved = 0; }
    { extern uint32_t pn_rep, pn_movidos; static uint32_t r0, m0; vr_log("  dibujo repetido %.2f por fotograma, mundo desplazado %.2f\n", (double)(pn_rep - r0) / f, (double)(pn_movidos - m0) / f); r0 = pn_rep; m0 = pn_movidos; }
    { extern uint32_t vr_gr[4]; extern uint32_t vr_omitidos; vr_log("  mundo sin pintar %.2f", (double)vr_omitidos / f); vr_omitidos = 0; { extern uint32_t vr_recortes; vr_log("  recortes %.1f", (double)vr_recortes / f); vr_recortes = 0; } vr_log("  grupos %.2f por fotograma: %.1f casillas delante, %.1f detras, %.2f ms esperando al juego\n", (double)vr_gr[0] / f, (double)vr_gr[1] / f, (double)vr_gr[2] / f, vr_gr[3] / 1000.0 / f); memset(vr_gr, 0, sizeof vr_gr); }
    clocks(); sube(); marcha(f, ms);
    { extern uint32_t vr_ops[16][2]; static const char *const O[] = {"", "soltar", "subir", "destino", "textura", "vista", "recorte", "raster", "mezcla", "muestreo", "topo", "borrar", "dibujar", "presentar", "cambios de destino", "dibujos lentos"};
      vr_log("  ordenes:"); for (int i = 1; i < 16; i++) { if (vr_ops[i][0]) vr_log(" %s %.1f (%.2f ms)", O[i], (double)vr_ops[i][0] / f, vr_ops[i][1] / 1000.0 / f); vr_ops[i][0] = vr_ops[i][1] = 0; } vr_log("\n"); }
    for (int j = 0; j < 5; j++) {
        int b = 0; for (int k = 1; k < 2048; k++) if (slot_n[k] > slot_n[b]) b = k;
        if (ms * slot_n[b] / t < 0.2) break;
        vr_log("  Direct3D %5.2f ms %s\n", ms * slot_n[b] / t, vr_slot_name((uint32_t)b)); slot_n[b] = 0;
    }
    memset(slot_n, 0, sizeof slot_n);
    for (int j = 0; j < 45; j++) {
        uint32_t best = 0, bn = 0, sum = 0;
        for (uint32_t k = 0; k < N; k++) if (!(tab[k].line & SEEN) && tab[k].n > bn) { bn = tab[k].n; best = k; }
        if (!bn || ms * bn / t < 0.1) break;
        uint32_t nm = tab[best].name;
        for (uint32_t k = 0; k < N; k++) if (tab[k].n && tab[k].name == nm) sum += tab[k].n;
        vr_log("  %5.2f ms  %s:%d  (todo el script %.2f)\n", ms * bn / t, ok_nom(nm) ? (const char *)P(nm) : "(sin script)",
               (int)tab[best].line, ms * sum / t);
        tab[best].line |= SEEN;
    }
    for (int j = 0; j < 90; j++) {
        uint32_t k = 0; for (uint32_t i = 1; i < 1024; i++) if (inc[i].n > inc[k].n) k = i;
        if (ms * inc[k].n / t < 0.15) break;
        vr_log("  con todo: %5.2f ms %s\n", ms * inc[k].n / t, (const char *)P(inc[k].name)); inc[k].n = 0;
    }
    memset(inc, 0, sizeof inc);
    memset(tab, 0, sizeof tab); total = 0; f0 = frames; last = sceKernelGetProcessTimeWide(); hold = 0;
}
