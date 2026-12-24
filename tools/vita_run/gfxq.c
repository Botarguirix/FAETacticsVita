/* Dibujo en otro nucleo: el juego (nucleo 0) solo apunta ordenes en una cola y un hilo (nucleo 1) las ejecuta
   con vitaGL (gfx.c). Cada orden lleva copiado lo que necesita (vertices, matrices, constantes), porque el juego
   reutiliza sus buferes enseguida. Como mucho va un fotograma por delante.
   Las subidas grandes de texturas esperan a que el hilo las haga, para no copiarlas. */
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/processmgr.h>
#include <stdlib.h>
#include "vr.h"
#include "gfx.h"
#include "gfxq_names.h"
void gx_tex_free(gtex *t);
void gx_tex_upload(gtex *t, uint32_t x, uint32_t y, uint32_t w, uint32_t h, const void *src, uint32_t pitch);
void gx_target(gtex *t);
void gx_texture(int unit, gtex *t);
void gx_viewport(const float *v);
void gx_scissor(const int32_t *r);
void gx_raster(const uint32_t *d);
void gx_blend(const uint32_t *d);
void gx_sampler(const uint32_t *d);
void gx_topology(uint32_t t);
void gx_clear(gtex *t, const float *c);
void gx_draw(const gdraw *d);
void gx_present(void);
#undef vr_gfx_tex_free
#undef vr_gfx_tex_upload
#undef vr_gfx_target
#undef vr_gfx_texture
#undef vr_gfx_viewport
#undef vr_gfx_scissor
#undef vr_gfx_raster
#undef vr_gfx_blend
#undef vr_gfx_sampler
#undef vr_gfx_topology
#undef vr_gfx_clear
#undef vr_gfx_draw
#undef vr_gfx_present

enum { Q_WRAP, Q_FREE, Q_UPLOAD, Q_TARGET, Q_TEX, Q_VIEW, Q_SCISSOR, Q_RASTER, Q_BLEND, Q_SAMPLER, Q_TOPO, Q_CLEAR, Q_DRAW, Q_PRESENT, Q_GRABA, Q_REPITE, Q_REPITE_FIN, Q_MUEVE };  /* Q_MUEVE: repetir desplazado; la superficie cambia, no se puede omitir */
float vr_mueve[2]; static float mueve_ult[2];  /* desplazamiento de la imagen que hay en la superficie del mundo */
typedef struct { uint32_t op, size; } qh;                          /* size: bytes de la orden, cabecera incluida */
typedef struct { gtex *t; uint32_t x, y, w, h, pitch; const void *src; } qup;
#define QSZ (4u << 20)
static uint8_t *q; static volatile uint32_t head, tail;            /* posiciones que solo crecen; indice: % QSZ */
static volatile int idle; static SceUID s_work, s_frame; SceUID vr_gfx_tid = -1;
#define BAR() __asm__ volatile("dmb" ::: "memory")

uint32_t vr_ops[16][2];
uint32_t vr_q_us[2];  /* microsegundos del hilo: sin trabajo y presentando (espera a la GPU) */
static uint32_t st_ini[2][32], st_antes[32]; int vr_gfx_estado(uint32_t *o, int pon);
static void run(uint32_t op, uint8_t *b) {
    switch (op) {
    case Q_FREE: gx_tex_free(*(gtex **)b); break;
    case Q_UPLOAD: { qup *u = (qup *)b; gx_tex_upload(u->t, u->x, u->y, u->w, u->h, u->src ? u->src : u + 1, u->pitch); break; }
    case Q_TARGET: gx_target(*(gtex **)b); break;
    case Q_TEX: gx_texture(((int *)b)[0], ((gtex **)b)[1]); break;
    case Q_VIEW: gx_viewport((float *)b); break;
    case Q_SCISSOR: gx_scissor((int32_t *)b); break;
    case Q_RASTER: gx_raster((uint32_t *)b); break;
    case Q_BLEND: gx_blend((uint32_t *)b); break;
    case Q_SAMPLER: gx_sampler((uint32_t *)b); break;
    case Q_TOPO: gx_topology(*(uint32_t *)b); break;
    case Q_CLEAR: gx_clear(*(gtex **)b, (float *)(b + 4)); break;
    case Q_DRAW: gx_draw((gdraw *)b); break;
    /* paneles grabados: se repiten partiendo del mismo estado que cuando se grabaron, y luego se deja todo como estaba */
    case Q_GRABA: vr_gfx_estado(st_ini[*(uint32_t *)b], 0); break;
    case Q_MUEVE:
    case Q_REPITE: vr_gfx_estado(st_antes, 0); vr_gfx_estado(st_ini[*(uint32_t *)b], 1); break;
    case Q_REPITE_FIN: vr_gfx_estado(st_antes, 1); break;
    case Q_PRESENT: { uint32_t t = sceKernelGetProcessTimeLow(); gx_present(); vr_q_us[1] += sceKernelGetProcessTimeLow() - t; } sceKernelSignalSema(s_frame, 1); break;
    }
}
/* Grupo de dibujos de una superficie (ver vr_gfx_grupo en gfx.c). Desde la primera casilla se mira la cola hasta que cambie la
   superficie, esperando a que el juego la llene; si el juego espera por nosotros (prisa), vale con lo que haya. */
int vr_gfx_estado(uint32_t *o, int pon); void vr_gfx_grupo(int modo, float z); int vr_gfx_casilla(const gdraw *d);
static volatile int prisa; volatile int vr_grupo = 1; uint32_t vr_gr[4];  /* grupos, casillas, resto, us esperando */
static int es_estado(uint32_t o) { return o >= Q_TEX && o <= Q_TOPO; }
static uint32_t grupo(void) {  /* desde tail; devuelve hasta donde ha dibujado, o tail si no merece la pena */
    enum { MAX = 200, EST = 32 }; static struct { uint32_t pos; int i; uint32_t e[EST]; } c[MAX]; uint32_t e0[EST], pos = tail; int n = 0, k = 0;
    vr_gfx_estado(e0, 0);
    for (;;) {
        if (pos == head) { if (prisa || QSZ - (head - tail) < QSZ / 3) break; uint32_t t = sceKernelGetProcessTimeLow(); idle = 1; BAR(); if (pos == head && !prisa) { SceUInt to = 1000; sceKernelWaitSema(s_work, 1, &to); } idle = 0; t = sceKernelGetProcessTimeLow() - t; vr_gr[3] += t; vr_q_us[0] += t; continue; }
        BAR(); qh *h = (qh *)(q + pos % QSZ);
        if (h->op == Q_DRAW) { if (n < MAX && vr_gfx_casilla((gdraw *)(h + 1))) { c[n].pos = pos; c[n].i = k; vr_gfx_estado(c[n].e, 0); n++; } if (++k >= 2000) { pos += h->size; break; } }
        else if (es_estado(h->op)) run(h->op, (uint8_t *)(h + 1)); else if (h->op != Q_WRAP) break;
        pos += h->size;
    }
    if (n < 4) { vr_gfx_estado(e0, 1); return tail; }
    const uint32_t fin = pos; vr_gr[0]++; vr_gr[1] += (uint32_t)n; vr_gr[2] += (uint32_t)(k - n);
#define ZETA(i) (1.0f - (float)((i) + 1) / 1024.0f)
    for (int j = n; j-- > 0;) { vr_gfx_estado(c[j].e, 1); vr_gfx_grupo(1, ZETA(c[j].i)); gx_draw((gdraw *)(q + c[j].pos % QSZ + sizeof(qh))); }
    vr_gfx_estado(e0, 1); int j = 0; k = 0;
    for (pos = tail; pos != fin;) {
        qh *h = (qh *)(q + pos % QSZ);
        if (h->op == Q_DRAW) { if (j < n && c[j].pos == pos) j++; else { vr_gfx_grupo(2, ZETA(k)); gx_draw((gdraw *)(h + 1)); } k++; }
        else if (h->op != Q_WRAP) run(h->op, (uint8_t *)(h + 1));
        pos += h->size;
    }
    vr_gfx_grupo(0, 0); return fin;
}
/* Fotogramas en que el mundo se repite: su superficie ya tiene esa misma imagen del fotograma anterior, asi que ni se borra ni se
   pinta. Hay que saberlo antes de borrarla: se mira la cola hasta la orden que lo dice. Si el juego nos espera (prisa) o la cola se
   llena se sigue como siempre, porque las ordenes repetidas estan en la cola de todas formas. */
gtex *vr_gfx_destino(void); static gtex *rt_mundo; static int omite; uint32_t vr_omitidos; volatile int vr_omite = 1;
static int mundo_repetido(uint32_t pos) {
    for (;;) {
        if (pos == head) { if (prisa || QSZ - (head - tail) < QSZ / 3) return 0; const uint32_t t = sceKernelGetProcessTimeLow(); idle = 1; BAR(); if (pos == head && !prisa) { SceUInt to = 1000; sceKernelWaitSema(s_work, 1, &to); } idle = 0; vr_q_us[0] += sceKernelGetProcessTimeLow() - t; continue; }
        BAR(); const qh *h = (const qh *)(q + pos % QSZ);
        if (h->op == Q_PRESENT) return 0;
        if ((h->op == Q_REPITE || h->op == Q_GRABA) && *(const uint32_t *)(h + 1) == 1u) return h->op == Q_REPITE;
        pos += h->size;
    }
}
static int sobra(const qh *h) {  /* esta orden no hace falta: es del mundo y el mundo no cambia */
    if (h->op == Q_GRABA && *(const uint32_t *)(h + 1) == 1u) rt_mundo = vr_gfx_destino();
    else if (h->op == Q_PRESENT) omite = 0;
    else if (h->op == Q_CLEAR && vr_omite && !omite && rt_mundo && *(gtex *const *)(h + 1) == rt_mundo) { omite = mundo_repetido(tail + h->size); vr_omitidos += (uint32_t)omite; }
    else if (h->op == Q_FREE && *(gtex *const *)(h + 1) == rt_mundo) rt_mundo = NULL;
    return omite && ((h->op == Q_DRAW && vr_gfx_destino() == rt_mundo) || (h->op == Q_CLEAR && *(gtex *const *)(h + 1) == rt_mundo));
}
static int worker(SceSize a, void *p) {
    (void)a; (void)p;
    for (;;) {
        if (tail == head) {
            idle = 1; BAR();
            if (tail == head) { SceUInt to = 3000; uint32_t t = sceKernelGetProcessTimeLow(); sceKernelWaitSema(s_work, 1, &to); vr_q_us[0] += sceKernelGetProcessTimeLow() - t; }
            idle = 0; continue;
        }
        BAR(); qh *h = (qh *)(q + tail % QSZ);
        if (sobra(h)) { BAR(); tail += h->size; continue; }
        if (h->op == Q_DRAW && vr_grupo && vr_gfx_casilla((gdraw *)(h + 1))) {
            const uint32_t t = sceKernelGetProcessTimeLow(), w = vr_gr[3], f = grupo(); if (f != tail) { vr_ops[Q_DRAW][1] += sceKernelGetProcessTimeLow() - t - (vr_gr[3] - w); vr_ops[Q_DRAW][0]++; BAR(); tail = f; continue; } }
        if (h->op != Q_WRAP) { uint32_t t = sceKernelGetProcessTimeLow(), o = h->op; run(o, (uint8_t *)(h + 1)); t = sceKernelGetProcessTimeLow() - t;
            static gtex *rt; static uint32_t key; 
            if (o == Q_TARGET) { gtex *n = *(gtex **)(h + 1); if (n != rt) { rt = n; vr_ops[14][0]++; } }
            key = o; if (o <= Q_PRESENT) { vr_ops[key][0]++; vr_ops[key][1] += t; } if (o == Q_DRAW && t > 1000) { gdraw *g = (gdraw *)(h + 1); static uint32_t lg; vr_ops[15][0]++; vr_ops[15][1] += t; if (lg++ % 97 == 0) vr_log("  dibujo lento: %u us, destino %ux%u, %u vertices, shader %d\n", (unsigned)t, rt ? (unsigned)rt->w : 0, rt ? (unsigned)rt->h : 0, (unsigned)g->count, g->sh != 0); } }
        BAR(); tail += h->size;
    }
    return 0;
}
static void kick(void) { BAR(); if (idle) { idle = 0; sceKernelSignalSema(s_work, 1); } }
static void *put(uint32_t n) {  /* sitio para una orden con n bytes de datos, siempre seguidos */
    uint32_t sz = (n + sizeof(qh) + 15u) & ~15u, left = QSZ - head % QSZ, need = sz > left ? sz + left : sz;
    while (QSZ - (head - tail) < need) { prisa = 1; sceKernelSignalSema(s_work, 1); sceKernelDelayThread(100); } prisa = 0;
    if (sz > left) { qh *w = (qh *)(q + head % QSZ); w->op = Q_WRAP; w->size = left; BAR(); head += left; }
    qh *h = (qh *)(q + head % QSZ); h->size = sz; return h + 1;
}
enum { GRMAX = 1 << 20 }; static uint8_t *gr[2]; static uint32_t gr_n[2]; static int gr_on, gr_ok[2];  /* gr_on: 1 + cual */  /* lo grabado: ordenes tal cual, cada una con su sitio en la cola */
static void end(void *p, uint32_t op) {
    qh *h = (qh *)p - 1; h->op = op;
    if (gr_on) {
        const int k = gr_on - 1;
        if (op == Q_FREE || op == Q_UPLOAD || op == Q_PRESENT || gr_n[k] + h->size + 16u > GRMAX) gr_ok[k] = 0;
        else { uint32_t *c = (uint32_t *)(gr[k] + gr_n[k]); c[0] = W32(h); memcpy(c + 4, h, h->size); gr_n[k] += h->size + 16u; }
    }
    if (op == Q_FREE) gr_ok[0] = gr_ok[1] = 0;
    BAR(); head += h->size;
}
static void put_copy(uint32_t op, const void *d, uint32_t n);
void vr_graba(int k, int si) {
    if (!gr[k] && !(gr[k] = malloc(GRMAX))) return;
    if (si) { if (k == 1) mueve_ult[0] = mueve_ult[1] = 0.0f; const uint32_t d = (uint32_t)k; put_copy(Q_GRABA, &d, 4); gr_n[k] = 0; gr_ok[k] = 1; }
    gr_on = si ? k + 1 : 0;
}
int vr_grabado(int k) { return gr_ok[k] && !gr_on; }
void vr_repite(int k) {
    const uint32_t d = (uint32_t)k; const float dx = vr_mueve[0], dy = vr_mueve[1]; uint32_t op = Q_REPITE;
    if (k == 1) { if (dx != mueve_ult[0] || dy != mueve_ult[1]) op = Q_MUEVE; mueve_ult[0] = dx; mueve_ult[1] = dy; }
    put_copy(op, &d, 4);
    for (uint32_t i = 0; i < gr_n[k];) {
        const uint32_t *c = (const uint32_t *)(gr[k] + i); const qh *o = (const qh *)(c + 4); uint8_t *p = put(o->size - sizeof(qh)); memcpy(p, o + 1, o->size - sizeof(qh));
        if (o->op == Q_DRAW) {  /* los punteros van dentro de la propia orden */
            gdraw *g = (gdraw *)p; const uint32_t mueve = W32(p) - (c[0] + (uint32_t)sizeof(qh));
            g->verts += mueve; g->mvp = (const float *)(W32(g->mvp) + mueve); if (g->wv) g->wv = (const float *)(W32(g->wv) + mueve); if (g->ucb) g->ucb += mueve;
            if (k == 1 && (dx != 0.0f || dy != 0.0f)) { float *m = (float *)g->mvp; m[12] += dx; m[13] += dy; }
        }
        i += o->size + 16u; end(p, o->op);
    }
    end(put(0), Q_REPITE_FIN); kick();
}
static void drain(void) { prisa = 1; while (tail != head) { sceKernelSignalSema(s_work, 1); sceKernelDelayThread(100); } prisa = 0; }
static void put_copy(uint32_t op, const void *d, uint32_t n) { void *p = put(n); memcpy(p, d, n); end(p, op); }

void vr_gfxq_init(void) {
    void *b = NULL; SceUID m = sceKernelAllocMemBlock("fae_cola", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW, QSZ + 4096, NULL);  /* vitaGL copia algo mas alla del ultimo vertice */
    if (m < 0 || sceKernelGetMemBlockBase(m, &b) < 0) vr_log("gfxq: sin memoria\n");
    q = b; s_work = sceKernelCreateSema("rv_trabajo", 0, 0, 1 << 20, NULL); s_frame = sceKernelCreateSema("rv_fotograma", 0, 1, 2, NULL);
    vr_gfx_tid = sceKernelCreateThread("dibujo", worker, 0x10000100 - 8, 1u << 20, 0, SCE_KERNEL_CPU_MASK_USER_1, NULL);
    sceKernelStartThread(vr_gfx_tid, 0, NULL);
    sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(), SCE_KERNEL_CPU_MASK_USER_0);
}
void vr_gfx_tex_free(gtex *t) { if (t) put_copy(Q_FREE, &t, 4); }
void vr_gfx_tex_upload(gtex *t, uint32_t x, uint32_t y, uint32_t w, uint32_t h, const void *src, uint32_t pitch) {
    if (!t || !src || !w || !h) return;
    uint32_t n = pitch * (h - 1) + 4u * w; qup u = {t, x, y, w, h, pitch, NULL};
    if (n > 65536) { u.src = src; put_copy(Q_UPLOAD, &u, sizeof u); drain(); return; }
    uint8_t *p = put(sizeof u + n); memcpy(p, &u, sizeof u); memcpy(p + sizeof u, src, n); end(p, Q_UPLOAD);
}
void vr_gfx_target(gtex *t) { put_copy(Q_TARGET, &t, 4); }
void vr_gfx_texture(int unit, gtex *t) { uint32_t d[2] = {(uint32_t)unit, W32(t)}; put_copy(Q_TEX, d, 8); }
void vr_gfx_viewport(const float *v) { put_copy(Q_VIEW, v, 16); }
void vr_gfx_scissor(const int32_t *r) { put_copy(Q_SCISSOR, r, 16); }
void vr_gfx_raster(const uint32_t *d) { put_copy(Q_RASTER, d, 40); }
void vr_gfx_blend(const uint32_t *d) { put_copy(Q_BLEND, d, 40); }
void vr_gfx_sampler(const uint32_t *d) { put_copy(Q_SAMPLER, d, 8); }
void vr_gfx_topology(uint32_t t) { put_copy(Q_TOPO, &t, 4); }
void vr_gfx_clear(gtex *t, const float *c) { uint32_t d[5] = {W32(t)}; memcpy(d + 1, c, 16); put_copy(Q_CLEAR, d, 20); }
void vr_gfx_draw(const gdraw *d) {
    if (!d->count || !d->verts || !d->mvp) return;
    uint32_t nv = (d->count * d->stride + 3u) & ~3u, nu = d->ucb ? (d->ucb_size + 3u) & ~3u : 0;
    if (nv > QSZ / 4) return;
    uint8_t *p = put(sizeof *d + 128 + nu + nv), *o = p + sizeof *d; gdraw *g = (gdraw *)p; *g = *d;
    memcpy(o, d->mvp, 64); g->mvp = (float *)o; o += 64;
    if (d->wv) { memcpy(o, d->wv, 64); g->wv = (float *)o; }
    o += 64;
    if (nu) { memcpy(o, d->ucb, d->ucb_size); g->ucb = o; o += nu; }
    memcpy(o, d->verts, d->count * d->stride); g->verts = o;
    static uint32_t ult; end(p, Q_DRAW); if (head - ult > 24576u) { ult = head; kick(); }  /* despertar al otro hilo cuesta ~8 us: no en cada dibujo */
}
void vr_gfx_present(void) { sceKernelWaitSema(s_frame, 1, NULL); end(put(0), Q_PRESENT); kick(); }
