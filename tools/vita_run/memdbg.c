/* Solo para buscar fugas (MEMDBG=1 bash tools/vita_run/build.sh): quien pide memoria de newlib y no la suelta. Cada 30 s escribe en
   run.txt lo vivo por sitio de llamada (direccion de retorno). No entra en las VPK normales. */
#include <malloc.h>
#include <stdint.h>
#include <stddef.h>
#include <psp2/kernel/processmgr.h>
void vr_log(const char *f, ...);
void *__real_malloc(size_t), *__real_calloc(size_t, size_t), *__real_realloc(void *, size_t), *__real_memalign(size_t, size_t), __real_free(void *);
#define NP (1u << 19)
#define NS 2048u
static struct { uint32_t p, n; uint16_t s; } pt[NP];  /* p = 0: vacio; 1: borrado */
static struct { uint32_t quien, bytes, veces, antes; } st[NS];
static volatile int cerrojo; static uint64_t ultimo; static volatile int escribiendo;
static void cierra(void) { while (__sync_lock_test_and_set(&cerrojo, 1)) sceKernelDelayThread(50); }
static void abre(void) { __sync_lock_release(&cerrojo); }
static void apunta(void *p, size_t n, uint32_t quien) {
    if (!p) { vr_log("memdbg: sin memoria para %u bytes desde %08x\n", (unsigned)n, (unsigned)quien); return; }
    cierra();
    uint32_t s = (quien >> 1) % NS, i; for (i = 0; i < NS && st[s].quien && st[s].quien != quien; i++) s = (s + 1u) % NS;
    st[s].quien = quien;
    uint32_t h = ((uint32_t)p >> 3) * 0x9e3779b1u >> 13;
    for (i = 0; i < 64u && pt[(h + i) % NP].p > 1u; i++) { }
    if (i < 64u) { h = (h + i) % NP; pt[h].p = (uint32_t)p; pt[h].n = (uint32_t)n; pt[h].s = (uint16_t)s; st[s].bytes += (uint32_t)n; st[s].veces++; }
    abre();
}
static void quita(void *p) {
    if (!p) return;
    cierra();
    const uint32_t h = ((uint32_t)p >> 3) * 0x9e3779b1u >> 13;
    for (uint32_t i = 0; i < 64u; i++) { const uint32_t k = (h + i) % NP; if (!pt[k].p) break; if (pt[k].p == (uint32_t)p) { st[pt[k].s].bytes -= pt[k].n; st[pt[k].s].veces--; pt[k].p = 1; break; } }
    abre();
}
static void informe(void) {
    const uint64_t t = sceKernelGetProcessTimeWide();
    if (t - ultimo < 30000000u || __sync_lock_test_and_set(&escribiendo, 1)) return;
    ultimo = t;
    uint32_t vivo = 0; for (uint32_t i = 0; i < NS; i++) vivo += st[i].bytes;
    vr_log("memdbg: %u s, newlib %u KiB, contado %u KiB\n", (unsigned)(t / 1000000u), (unsigned)((uint32_t)mallinfo().uordblks >> 10), (unsigned)(vivo >> 10));
    static uint8_t dicho[NS]; for (uint32_t i = 0; i < NS; i++) dicho[i] = 0;
    for (int k = 0; k < 14; k++) {
        uint32_t m = NS; for (uint32_t i = 0; i < NS; i++) if (st[i].quien && !dicho[i] && (m == NS || st[i].bytes > st[m].bytes)) m = i;
        if (m == NS) break;
        dicho[m] = 1; vr_log("memdbg:   %08x %u KiB en %u (antes %u KiB)\n", (unsigned)st[m].quien, (unsigned)(st[m].bytes >> 10), (unsigned)st[m].veces, (unsigned)(st[m].antes >> 10));
    }
    for (uint32_t i = 0; i < NS; i++) st[i].antes = st[i].bytes;
    __sync_lock_release(&escribiendo);
}
#define QUIEN ((uint32_t)__builtin_return_address(0))
void *__wrap_malloc(size_t n) { void *p = __real_malloc(n); apunta(p, n, QUIEN); informe(); return p; }
void *__wrap_calloc(size_t a, size_t b) { void *p = __real_calloc(a, b); apunta(p, a * b, QUIEN); informe(); return p; }
void *__wrap_memalign(size_t a, size_t n) { void *p = __real_memalign(a, n); apunta(p, n, QUIEN); informe(); return p; }
void *__wrap_realloc(void *o, size_t n) { void *p = __real_realloc(o, n); if (p || !n) quita(o); if (n) apunta(p, n, QUIEN); informe(); return p; }
void __wrap_free(void *p) { quita(p); __real_free(p); }
