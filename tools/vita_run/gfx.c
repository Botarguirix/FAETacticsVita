/* Direct3D 11 -> vitaGL para Fae Tactics. com.c reconoce los metodos que importan y llama aqui (desde gfxq.c, en otro nucleo).
   Texturas: el motor cree que carga las 81 paginas de data.win (578 MiB en RGBA, una de 8192x8192), pero solo ve su tamano y
   una marca. Las de verdad estan en losetas de 256x256 sin perdida (losetas.h), que se leen de la tarjeta cuando se usan y
   se copian a un atlas de 4096x4096 en la CDRAM: 256 huecos, se reaprovecha el que lleva mas tiempo sin usarse. Como todo
   esta en la misma textura, cambiar de pagina o de loseta no parte los dibujos.
   Shaders: los 8 del juego vienen en GLSL ES dentro de data.win; se reconocen por la suma del DXBC y las posiciones de sus
   constantes salen de su bloque RDEF. Se compilan aqui (libshacccg) y vitaGL guarda el resultado.
   Orientacion: en D3D la fila 0 de una textura es la de arriba. En las superficies se invierte la y al dibujar. */
#include <vitaGL.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/gxm.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include "../comun/sombras.h"
#include "vr.h"
#include "gfxq_names.h"
#include "gfx.h"
#include "comun/losetas.h"
#include "comun/letras.h"
#include "comun/recorte.h"
#include "comun/vdatos.h"

#define SCREEN_H 544
/* #define GPU_BANCO */
#define VRAM_POOL (92u << 20)     /* CDRAM para vitaGL (64 son el atlas); el resto, para el heap del juego */
#define ATLAS 4096
#define NSLOT ((ATLAS / LT_S) * (ATLAS / LT_S))

static int ready;
static uint32_t frame;
static uint64_t t_last;

/* vitaGL no mira los errores de la GPU y se cae despues: aqui quedan en el registro (build.sh: --wrap) */
static int user_free(void) {
    SceKernelFreeMemorySizeInfo fm; memset(&fm, 0, sizeof fm); fm.size = sizeof fm;
    return sceKernelGetFreeMemorySize(&fm) == 0 ? (int)fm.size_user / 1024 : 0;
}
int __real_sceGxmCreateRenderTarget(const SceGxmRenderTargetParams *p, SceGxmRenderTarget **rt);
int __wrap_sceGxmCreateRenderTarget(const SceGxmRenderTargetParams *p, SceGxmRenderTarget **rt) {
    int a = user_free(), r = __real_sceGxmCreateRenderTarget(p, rt);
    if (r && p->scenesPerFrame > 1) { SceGxmRenderTargetParams q = *p; q.scenesPerFrame = 1; r = __real_sceGxmCreateRenderTarget(&q, rt); }  /* sin RAM: el mas barato */
    vr_log("  destino de GPU %ux%u: %08x, RAM libre %d -> %d KiB\n", (unsigned)p->width, (unsigned)p->height, (unsigned)r, a, user_free());
    return r;
}
int __real_sceGxmBeginScene(SceGxmContext *c, unsigned int f, const SceGxmRenderTarget *rt, const SceGxmValidRegion *v, SceGxmSyncObject *vs,
                            SceGxmSyncObject *fs, const SceGxmColorSurface *cs, const SceGxmDepthStencilSurface *ds);
int __wrap_sceGxmBeginScene(SceGxmContext *c, unsigned int f, const SceGxmRenderTarget *rt, const SceGxmValidRegion *v, SceGxmSyncObject *vs,
                            SceGxmSyncObject *fs, const SceGxmColorSurface *cs, const SceGxmDepthStencilSurface *ds) {
    static int n; int r = __real_sceGxmBeginScene(c, f, rt, v, vs, fs, cs, ds);
    if (r && n++ < 20) vr_log("sceGxmBeginScene: error %08x (destino %p, color %p, profundidad %p)\n", (unsigned)r, (const void *)rt, (const void *)cs, (const void *)ds);
    return r;
}

/* --- shader basico --- */
static const char VS[] =
    "attribute vec3 p; attribute vec4 c; attribute vec2 t;\n"
    "uniform mat4 m; uniform vec4 wz; uniform vec2 fg; uniform float fy; uniform float fz;\n"
    "varying vec4 vc; varying vec2 vt; varying float vf;\n"
    "void main() { vec4 o = m * vec4(p, 1.0); o.y = o.y * fy; o.z = fz * o.w; gl_Position = o; vc = c; vt = t;\n"
    "  vf = (dot(wz, vec4(p, 1.0)) - fg.x) * fg.y; }\n";
#define FRAG(test) \
    "precision mediump float;\n" \
    "uniform sampler2D s; uniform vec4 fc; uniform float ar;\n" \
    "varying vec4 vc; varying vec2 vt; varying float vf;\n" \
    "void main() { vec4 k = texture2D(s, vt) * vc;\n" test \
    "  k.rgb = mix(k.rgb, fc.rgb, clamp(vf, 0.0, 1.0) * fc.a); gl_FragColor = k; }\n"
typedef struct { GLuint id; GLint m, wz, fg, fy, fz, s, fc, ar; } prog;
static prog P_plain, P_test;  /* sin y con prueba de alfa (discard es caro en esta GPU) */
static GLuint white;

static GLuint shader(GLenum k, const char *src) {
    GLuint s = glCreateShader(k); GLint ok = 0;
    glShaderSource(s, 1, &src, NULL); glCompileShader(s); glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char b[400] = ""; glGetShaderInfoLog(s, sizeof b, NULL, b); vr_log("shader: no compila: %s\n", b); }
    return s;
}
static void program(prog *q, const char *fs) {
    q->id = glCreateProgram();
    glAttachShader(q->id, shader(GL_VERTEX_SHADER, VS)); glAttachShader(q->id, shader(GL_FRAGMENT_SHADER, fs));
    glBindAttribLocation(q->id, 0, "p"); glBindAttribLocation(q->id, 1, "c"); glBindAttribLocation(q->id, 2, "t");
    glLinkProgram(q->id);
    GLint ok = 0; glGetProgramiv(q->id, GL_LINK_STATUS, &ok);
    q->m = glGetUniformLocation(q->id, "m"); q->wz = glGetUniformLocation(q->id, "wz"); q->fg = glGetUniformLocation(q->id, "fg");
    q->fy = glGetUniformLocation(q->id, "fy"); q->s = glGetUniformLocation(q->id, "s"); q->fc = glGetUniformLocation(q->id, "fc");
    q->ar = glGetUniformLocation(q->id, "ar"); q->fz = glGetUniformLocation(q->id, "fz");
    vr_log("programa %u: enlace %d, uniformes m%d wz%d fg%d fy%d s%d fc%d ar%d\n", (unsigned)q->id, ok, q->m, q->wz, q->fg, q->fy, q->s, q->fc, q->ar);
}

static void atlas_init(void);
static void mem_log(const char *w) {
    struct mallinfo mi = mallinfo(); unsigned k = 64;
    for (; k; k--) { void *volatile p = malloc(k << 20); if (p) { free(p); break; } }
    vr_log("memoria %s: vitaGL CDRAM %u KiB, RAM %u KiB libres; newlib usado %u KiB, mayor bloque %u MiB\n", w,
           ready ? (unsigned)(vglMemFree(VGL_MEM_VRAM) >> 10) : 0, ready ? (unsigned)(vglMemFree(VGL_MEM_RAM) >> 10) : 0, (unsigned)(mi.uordblks >> 10), k);
}

void vr_gfx_init(void) {
    mem_log("antes de vitaGL");
    vglSetupRenderTargetScenesNum(2, 4);  /* con 1, volver a una superficie en el mismo fotograma espera a la GPU (14-19 ms) */
    vglSetCircularPoolSize(12u << 20);  /* vertices sueltos, entre 3 fotogramas */
    vglSetParamBufferSize(6u << 20);  /* escenas pequenas: el juego dibuja pocos miles de vertices */
    /* devuelve GL_TRUE si ha tenido que cambiar la resolucion, no si ha ido bien */
    vglSetShaderCachePath("ux0:data/faetactics/shaders");
    vglInitWithCustomSizes(0, 960, SCREEN_H, 8u << 20, VRAM_POOL, 0, 0, SCE_GXM_MULTISAMPLE_NONE);
    ready = 1;
    mem_log("con vitaGL");
    program(&P_plain, FRAG("")); program(&P_test, FRAG("  if (k.a <= ar) discard;\n"));
    const uint32_t w = 0xFFFFFFFFu;
    glGenTextures(1, &white); glBindTexture(GL_TEXTURE_2D, white);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &w);
    glDisable(GL_DEPTH_TEST); glDisable(GL_CULL_FACE);
    glClearColor(0.05f, 0.05f, 0.25f, 1.0f);
    for (int i = 0; i < 3; i++) { glClear(GL_COLOR_BUFFER_BIT); vglSwapBuffers(GL_FALSE); }
    atlas_init();
    mem_log("con shaders");
}

/* --- atlas de losetas --- */
static uint8_t *atlas; static GLuint atlas_id; static int atlas_linear = -1;
static struct { int tile; uint32_t used; } slots[NSLOT];       /* hueco 0: siempre a cero */
static lt_page *pages; static lt_tile *tiles; static int16_t *where; static lt_head hd; static SceUID cache = -1;
static uint8_t *zbuf, *rbuf; uint32_t vr_tile_n, vr_tile_us, vr_tile_miss;   /* losetas leidas y su tiempo (medidor) */

static void atlas_init(void) {
    atlas = vglAlloc(4u * ATLAS * ATLAS + 64, VGL_MEM_VRAM); zbuf = malloc(4 * LT_S * LT_S + 65536); rbuf = malloc(4 * LT_S * LT_S);
    if (!atlas || !zbuf || !rbuf || (uintptr_t)atlas < 0x60000000u || (uintptr_t)atlas >= 0x70000000u) { vr_log("gfx: sin CDRAM para el atlas (%p)\n", atlas); atlas = NULL; return; }
    atlas = (uint8_t *)(((uintptr_t)atlas + 63) & ~63u);
    for (int y = 0; y < LT_S; y++) memset(atlas + (size_t)y * 4 * ATLAS, 0, 4 * LT_S);
    for (int i = 0; i < NSLOT; i++) slots[i].tile = -1;
    static const uint32_t dummy[64]; glGenTextures(1, &atlas_id); glBindTexture(GL_TEXTURE_2D, atlas_id);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, dummy);  /* para vitaGL; la GPU lee del atlas */
    int r = sceGxmTextureInitLinear(vglGetGxmTexture(GL_TEXTURE_2D), atlas, SCE_GXM_TEXTURE_FORMAT_U8U8U8U8_ABGR, ATLAS, ATLAS, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    vr_log("atlas en %p: %08x\n", atlas, (unsigned)r);
}
int vr_gfx_cache_open(const char *path) {  /* 1 si el archivo de losetas vale para este data.win */
    cache = sceIoOpen(path, SCE_O_RDONLY, 0); if (cache < 0) return 0;
    if (sceIoRead(cache, &hd, sizeof hd) == sizeof hd && hd.magic == LT_MAGIC && hd.npag == vd_file.npag && hd.src_size == vd_file.real_size && hd.ntile < 20000) {
        uint32_t a = hd.npag * sizeof *pages, b = hd.ntile * sizeof *tiles; pages = malloc(a); tiles = malloc(b); where = malloc(hd.ntile * 2);
        if (pages && tiles && where && sceIoRead(cache, pages, a) == (int)a && sceIoRead(cache, tiles, b) == (int)b) { memset(where, 0xFF, hd.ntile * 2); vr_log("losetas: %u paginas, %u losetas\n", (unsigned)hd.npag, (unsigned)hd.ntile); return 1; }
    }
    sceIoClose(cache); cache = -1; return 0;
}
/* letra elegida en MODS (port_opts.c): se lee aqui, en el hilo de dibujo, y las losetas con letras se vuelven a cargar */
char vr_font_path[160]; volatile int vr_font_ver;   /* ruta vacia: la original */
int vr_sysfont(vw_file *v, int k);   /* letras_sys.c */
static void font_check(void) {
    static int ver; if (ver == vr_font_ver || !pages) return;
    ver = vr_font_ver; uint8_t *b = NULL; int n = 0;
    int sys = !strncmp(vr_font_path, "sys:", 4) ? vr_font_path[4] - '0' : -1;
    if (sys < 0 && vr_font_path[0]) { SceUID f = sceIoOpen(vr_font_path, SCE_O_RDONLY, 0); if (f >= 0) { n = (int)sceIoLseek(f, 0, SCE_SEEK_END); if (n > 0 && n <= 2 << 20 && (b = malloc((size_t)n)) && sceIoPread(f, b, (SceSize)n, 0) != n) { free(b); b = NULL; } sceIoClose(f); } }
    static uint8_t was[256]; for (uint32_t p = 0; p < hd.npag && p < 256; p++) was[p] = (uint8_t)le_page(p);
    int e = sys >= 0 ? vr_sysfont(&vd_file, sys) : le_set(&vd_file, b, b ? (uint32_t)n : 0);
    if (sys >= 0 && e) le_set(&vd_file, NULL, 0); vr_log("letra %s: %d (%d bytes)\n", vr_font_path[0] ? vr_font_path : "original", e, n);
    glFinish();
    for (uint32_t p = 0; p < hd.npag && p < 256; p++) if (was[p] || le_page(p)) for (uint32_t i = 0; i < pages[p].cols * pages[p].rows; i++) { int s = where[pages[p].first + i]; if (s > 0) { slots[s].tile = -1; where[pages[p].first + i] = -1; } }
}
static uint32_t *blend_on(void);
static int slot_of(void *ctx, uint32_t t, int *x, int *y) {  /* recorte.c: sitio de la loseta en el atlas; la lee si falta */
    const lt_page *pg = ctx; const uint32_t rel = t; t += pg->first; if (t >= hd.ntile) return 0;
    const lt_tile *q = &tiles[t]; int s = where[t];
    if (!q->fmt) { if (*blend_on()) return 0; s = 0; }  /* toda a cero: con mezcla no pinta nada */
    if (s < 0) {
        uint64_t t0 = sceKernelGetProcessTimeWide(); uint32_t old = ~0u;
        for (int i = 1; i < NSLOT; i++) { if (slots[i].tile < 0) { s = i; break; } if (slots[i].used < old) { old = slots[i].used; s = i; } }
        if (slots[s].tile >= 0) { if (slots[s].used + 3 >= frame) { static int m; vr_tile_miss++; if (m++ < 40) vr_log("  loseta %u: atlas lleno\n", (unsigned)t); return 0; } where[slots[s].tile] = -1; slots[s].tile = -1; }
        if (q->n > 4 * LT_S * LT_S + 65536 || sceIoPread(cache, zbuf, q->n, q->off) != (int)q->n || lt_unlz4(zbuf, q->n, rbuf, LT_RAW(q->fmt)) != LT_RAW(q->fmt)) { static int m; if (m++ < 20) vr_log("  loseta %u: no se puede leer\n", (unsigned)t); return 0; }
        uint32_t *d = (uint32_t *)(void *)(atlas + ((size_t)(s / (ATLAS / LT_S)) * LT_S * ATLAS + (size_t)(s % (ATLAS / LT_S)) * LT_S) * 4);
        if (q->fmt == LT_RGBA) for (int j = 0; j < LT_S; j++) memcpy(d + j * ATLAS, rbuf + 4 * LT_S * j, 4 * LT_S);
        else { const uint32_t *pal = (const uint32_t *)(const void *)rbuf; const uint8_t *z = rbuf + 1024; uint32_t row[LT_S]; for (int j = 0; j < LT_S; j++) { for (int i = 0; i < LT_S; i++) row[i] = pal[*z++]; memcpy(d + j * ATLAS, row, sizeof row); } }
        if (le_page((uint32_t)(pg - pages))) le_tile((uint32_t)(pg - pages), (int)(rel % pg->cols) * LT_P - LT_M, (int)(rel / pg->cols) * LT_P - LT_M, d, ATLAS, LT_S);
        slots[s].tile = (int)t; where[t] = (int16_t)s; vr_tile_n++; vr_tile_us += (uint32_t)(sceKernelGetProcessTimeWide() - t0);
    }
    slots[s].used = frame; *x = s % (ATLAS / LT_S) * LT_S; *y = s / (ATLAS / LT_S) * LT_S; return 1;
}

static int npad;  /* marcas bajo las superficies (pad_mark) */
gtex *vr_gfx_tex_new(uint32_t w, uint32_t h, uint32_t fmt, uint32_t bind, int backbuf) {
    gtex *t = calloc(1, sizeof *t);
    if (!t) { vr_log("gfx: sin memoria para una textura\n"); return NULL; }
    t->w = w; t->h = h; t->fmt = fmt; t->bind = bind; t->backbuf = backbuf;
    return t;
}
int vr_gfx_tex_page(gtex *t, const void *px) {  /* 1 si los datos son la marca de una pagina de data.win (virtwin.c) */
    const uint8_t *a = px; if (!t || !a || a[0] != 0x5A || a[1] != 0xC3 || a[3] != 255 || a[2] >= vd_file.npag || vd_file.pag[a[2]].w != t->w || vd_file.pag[a[2]].h != t->h) return 0;
    t->page = 1u + a[2]; return 1;
}
static void drop(gtex *t) { if (t->id) { glDeleteTextures(1, &t->id); t->id = 0; } }
static void params(gtex *t) {
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    t->linear = 0; t->wrap = 0;
}
void vr_gfx_tex_upload(gtex *t, uint32_t x, uint32_t y, uint32_t w, uint32_t h, const void *src, uint32_t pitch) {
    if (!ready || !t || !src || (t->fmt != 28 && t->fmt != 87)) return;
    if (!w || !h || x + w > t->w || y + h > t->h || t->backbuf) {
        static int m; if (m++ < 20) vr_log("  subida fuera de limites: %u,%u %ux%u en una textura de %ux%u (pantalla %d)\n", (unsigned)x, (unsigned)y, (unsigned)w, (unsigned)h, (unsigned)t->w, (unsigned)t->h, t->backbuf);
        return;
    }
    if (t->w * t->h > 2048u * 2048u) { vr_log("  textura %ux%u demasiado grande: no se sube\n", (unsigned)w, (unsigned)h); return; }
    GLenum ext = t->fmt == 87 ? GL_BGRA : GL_RGBA;
    if (!t->id) {
        glGenTextures(1, &t->id); glBindTexture(GL_TEXTURE_2D, t->id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, t->w, t->h, 0, ext, GL_UNSIGNED_BYTE, (w == t->w && h == t->h && pitch == w * 4) ? src : NULL);
        params(t);
        if (w == t->w && h == t->h && pitch == w * 4) return;
    } else glBindTexture(GL_TEXTURE_2D, t->id);
    if (pitch == w * 4) glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, w, h, ext, GL_UNSIGNED_BYTE, src);
    else for (uint32_t i = 0; i < h; i++) glTexSubImage2D(GL_TEXTURE_2D, 0, x, y + i, w, 1, ext, GL_UNSIGNED_BYTE, (const uint8_t *)src + i * pitch);
}
#define VRAM_SPARE (3u << 20)  /* CDRAM que se deja para superficies */
/* hay un hueco seguido de n bytes en la CDRAM? Libre no basta: se fragmenta, y vitaGL se cae si no le dan sitio */
static int vram_fits(uint32_t n) {
    void *p = vglMemFree(VGL_MEM_VRAM) > n ? vglAlloc(n, VGL_MEM_VRAM) : NULL;
    if (!p) return 0;
    uint32_t a = (uint32_t)(uintptr_t)p; vglFree(p);
    return a >= 0x60000000u && a < 0x70000000u;  /* si vitaGL lo dio en otra memoria, tampoco vale */
}
/* --- estado --- */
static gtex *cur_rt, *cur_tex[3];
static int vp[4], sc[4], scissor_on, cur_linear, cur_wrap;
static uint32_t blend[8] = {0, 5, 6, 1, 5, 6, 1, 15};
static uint32_t topo = 4;

/* superficies soltadas: el juego las tira y las vuelve a crear iguales; se reutilizan enteras (textura,
   framebuffer y destino de la GPU) en vez de pedir otra vez la memoria */
static struct { unsigned id, fbo; uint32_t w, h; int linear, wrap; } spare[8]; static int nspare;

static void spare_free(void) {
    if (!nspare) return;
    npad = 0;  /* las marcas ya no valen: su memoria va a otra cosa */
    nspare--; glDeleteFramebuffers(1, &spare[nspare].fbo); glDeleteTextures(1, &spare[nspare].id);
}
void vr_gfx_tex_free(gtex *t) {
    if (!t) return;
    if (cur_rt == t) cur_rt = NULL;
    for (int i = 0; i < 3; i++) if (cur_tex[i] == t) cur_tex[i] = NULL;
    if (t->fbo && t->id && nspare < 8) {
        spare[nspare].id = t->id; spare[nspare].fbo = t->fbo; spare[nspare].w = t->w; spare[nspare].h = t->h;
        spare[nspare].linear = t->linear; spare[nspare].wrap = t->wrap; nspare++;
        free(t); return;
    }
    if (t->fbo) { npad = 0; glBindFramebuffer(GL_FRAMEBUFFER, 0); glDeleteFramebuffers(1, &t->fbo); }
    drop(t); free(t);
}
/* SURF_PAD: vitagl.sh deja 32 filas de margen tras cada superficie. Van marcadas para ver si algo escribe ahi
   (pisaba las etiquetas del gestor de memoria de vitaGL y tiraba el juego al empezar una partida). */
static struct { uint8_t *p; uint32_t w, h, n; } pad[32];
static void pad_mark(const gtex *t, void *data) {
    if (npad >= 32 || !data) return;
    pad[npad].w = t->w; pad[npad].h = t->h; pad[npad].n = ((t->w + 7) & ~7u) * 4 * 32; pad[npad].p = (uint8_t *)data + ((t->w + 7) & ~7u) * 4 * t->h;
    memset(pad[npad].p, 0xA5, pad[npad].n); npad++;
}
static void pad_check(void) {
    static int lg;
    for (int i = 0; i < npad && lg < 30; i++) {
        uint32_t bad = 0, last = 0; const uint32_t *q = (const uint32_t *)pad[i].p;
        for (uint32_t k = 0; k < pad[i].n / 4; k++) if (q[k] != 0xA5A5A5A5u) { bad++; last = k; }
        if (bad) { lg++; vr_log("  MARGEN pisado en la superficie %ux%u: %u palabras, hasta la fila %u de mas (valor %08x)\n", (unsigned)pad[i].w, (unsigned)pad[i].h, (unsigned)bad, (unsigned)(last / ((pad[i].w + 7) & ~7u)), (unsigned)q[last]); memset(pad[i].p, 0xA5, pad[i].n); }
    }
}
static int target(gtex *t) {  /* 0 si no se puede dibujar ahi */
    if (!t) return 0;
    if (t->backbuf) { glBindFramebuffer(GL_FRAMEBUFFER, 0); return 1; }
    if (!t->fbo && !t->id)
        for (int i = 0; i < nspare; i++) if (spare[i].w == t->w && spare[i].h == t->h) {
            t->id = spare[i].id; t->fbo = spare[i].fbo; t->linear = spare[i].linear; t->wrap = spare[i].wrap;
            spare[i] = spare[--nspare]; break;
        }
    if (!t->fbo) {
        if (!t->id) {
            if (!vram_fits(4 * (t->w + 8) * t->h + 65536)) { spare_free(); static int m; if (m++ < 20) vr_log("  superficie %ux%u: no cabe\n", (unsigned)t->w, (unsigned)t->h); return 0; }
            glGenTextures(1, &t->id); glBindTexture(GL_TEXTURE_2D, t->id);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, t->w, t->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL); params(t);
            pad_mark(t, vglGetTexDataPointer(GL_TEXTURE_2D));
        }
        glGenFramebuffers(1, &t->fbo); glBindFramebuffer(GL_FRAMEBUFFER, t->fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t->id, 0);
        static int n;
        if (n++ < 40) vr_log("  superficie %ux%u en %p: estado %x, CDRAM libre %u KiB\n", (unsigned)t->w, (unsigned)t->h, (glBindTexture(GL_TEXTURE_2D, t->id), vglGetTexDataPointer(GL_TEXTURE_2D)),
                             (unsigned)glCheckFramebufferStatus(GL_FRAMEBUFFER), (unsigned)(vglMemFree(VGL_MEM_VRAM) >> 10));
    }
    glBindFramebuffer(GL_FRAMEBUFFER, t->fbo);
    return 1;
}
/* rectangulo de D3D (origen arriba) al de GL: la pantalla va con la y hacia arriba y centrada en 544 */
/* rectangulo de D3D -> GL. La pantalla se amplia a 960x540 si el juego la pide menor (opcion "ventana": 640x360), centrada */
static void rect(const gtex *t, const int *r, int o[4]) {
    if (!t->backbuf) { memcpy(o, r, 16); return; }
    float k = 960.0f / (float)t->w; if (k * (float)t->h > SCREEN_H) k = (float)SCREEN_H / (float)t->h;
    const float ox = (960 - k * (float)t->w) / 2, oy = (SCREEN_H - k * (float)t->h) / 2; const int x0 = (int)(ox + k * (float)r[0] + .5f), y0 = (int)(oy + k * (float)r[1] + .5f);
    o[0] = x0; o[2] = (int)(ox + k * (float)(r[0] + r[2]) + .5f) - x0; o[3] = (int)(oy + k * (float)(r[1] + r[3]) + .5f) - y0; o[1] = SCREEN_H - y0 - o[3];
}

void vr_gfx_target(gtex *t) { cur_rt = t; }
void vr_gfx_texture(int unit, gtex *t) { if (unit < 3) cur_tex[unit] = t; }
void vr_gfx_viewport(const float *v) { for (int i = 0; i < 4; i++) vp[i] = (int)v[i]; }
void vr_gfx_scissor(const int32_t *r) { sc[0] = r[0]; sc[1] = r[1]; sc[2] = r[2] - r[0]; sc[3] = r[3] - r[1]; }
void vr_gfx_raster(const uint32_t *d) { scissor_on = d[7] != 0; }  /* ScissorEnable */
void vr_gfx_blend(const uint32_t *d) { memcpy(blend, d + 2, 32); }
void vr_gfx_sampler(const uint32_t *d) { cur_linear = (d[0] & 0x14) == 0x14; cur_wrap = d[1] == 1; }
void vr_gfx_topology(uint32_t t) { topo = t; }

/* Recorte. vitaGL lo vuelve a preparar (un dibujo de toda la superficie) cada vez que se le pide, aunque no cambie. Solo se pide cuando cambia, y un
   recorte que abarca toda la superficie es no tener recorte. q NULL: sin recorte */
static int rec_si = -1, rec[4]; uint32_t vr_recortes;
static void recorte(const int *q, int w, int h) {
    if (q && q[0] <= 0 && q[1] <= 0 && q[0] + q[2] >= w && q[1] + q[3] >= h) q = NULL;
    if (!q) { if (rec_si != 0) { glDisable(GL_SCISSOR_TEST); rec_si = 0; vr_recortes++; } return; }
    if (rec_si == 1 && !memcmp(rec, q, sizeof rec)) return;
    glScissor(q[0], q[1], q[2], q[3]); if (rec_si != 1) glEnable(GL_SCISSOR_TEST); rec_si = 1; memcpy(rec, q, sizeof rec); vr_recortes++;
}
void vr_gfx_clear(gtex *t, const float *c) {
    if (!ready || !target(t)) return;
    recorte(NULL, 0, 0); glColorMask(1, 1, 1, 1);
    int q[4]; rect(t, (const int[4]){0, 0, (int)t->w, (int)t->h}, q); glViewport(q[0], q[1], q[2], q[3]);
    glClearColor(c[0], c[1], c[2], c[3]); glClear(GL_COLOR_BUFFER_BIT);
}
static GLenum factor(uint32_t f) {
    static const GLenum F[12] = {GL_ONE, GL_ZERO, GL_ONE, GL_SRC_COLOR, GL_ONE_MINUS_SRC_COLOR, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
                                 GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA, GL_DST_COLOR, GL_ONE_MINUS_DST_COLOR, GL_SRC_ALPHA_SATURATE};
    return f < 12 ? F[f] : GL_ONE;
}
static GLenum eq(uint32_t o) { return o == 2 ? GL_FUNC_SUBTRACT : o == 3 ? GL_FUNC_REVERSE_SUBTRACT : GL_FUNC_ADD; }

static uint32_t *blend_on(void) { return &blend[0]; }
/* Grupo (gfxq.c): las casillas son opacas o transparentes del todo, sin medias tintas, y se tapan unas a otras (pintaban 3,4
   pantallas por fotograma). Se pintan antes que lo demas y de delante a atras, con profundidad = orden de dibujo; el resto va
   despues, en su orden, y la GPU se salta lo que queda detras. La imagen es la misma. */
static int gr_modo; static float gr_z;   /* 0 normal, 1 casillas, 2 lo demas */
int vr_gfx_estado(uint32_t *o, int pon) {  /* copia (o repone) el estado que dejan las ordenes; devuelve las palabras */
    struct { void *p; uint32_t n; } E[] = {{&cur_rt, 4}, {cur_tex, 12}, {vp, 16}, {sc, 16}, {&scissor_on, 4}, {&cur_linear, 4}, {&cur_wrap, 4}, {blend, 32}, {&topo, 4}}; uint32_t k = 0;
    for (unsigned i = 0; i < sizeof E / sizeof *E; i++) { if (pon) memcpy(E[i].p, o + k, E[i].n); else memcpy(o + k, E[i].p, E[i].n); k += E[i].n / 4; }
    return (int)k;
}
gtex *vr_gfx_destino(void) { return cur_rt; }
void vr_gfx_grupo(int modo, float z) {
    if (modo != gr_modo) {
        if (modo == 1) { recorte(NULL, 0, 0); glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDepthFunc(GL_LEQUAL); glClearDepthf(1.0f); glClear(GL_DEPTH_BUFFER_BIT); }
        else if (modo == 2) { glEnable(GL_DEPTH_TEST); glDepthMask(GL_FALSE); }
        else { glDepthMask(GL_TRUE); glDisable(GL_DEPTH_TEST); }
        gr_modo = modo;
    }
    gr_z = z;
}
/* --- shaders del juego --- */
typedef struct { char name[32]; int off, cols; GLint loc; } guni;
struct gshader { uint8_t sum[16]; int idx, state, nu; guni u[32]; GLuint id; GLint m, fy, fz, zk, s, sc, sv; int use_c; };  /* state: 0 sin compilar, 1 bien, -1 no */
static struct gshader gsh[16]; static int ngsh;
static uint32_t R32(const uint8_t *b, uint32_t o) { uint32_t v; memcpy(&v, b + o, 4); return v; }
struct gshader *vr_gfx_shader(const void *dxbc, uint32_t n) {
    const uint8_t *b = dxbc; if (n < 64 || memcmp(b, "DXBC", 4)) return NULL;
    for (int i = 0; i < ngsh; i++) if (!memcmp(gsh[i].sum, b + 4, 16)) return &gsh[i];
    int k = vd_shader_find(b + 4); if (k < 0 || ngsh >= 16) { vr_log("  shader desconocido (%02x%02x...): se usa el basico\n", b[4], b[5]); return NULL; }
    struct gshader *g = &gsh[ngsh]; memset(g, 0, sizeof *g); memcpy(g->sum, b + 4, 16); g->idx = k;
    for (uint32_t c = 0, nc = R32(b, 28); c < nc && c < 16; c++) {  /* RDEF: nombre, sitio y tamano de cada constante */
        uint32_t o = R32(b, 32 + 4 * c); if (o + 40 > n || memcmp(b + o, "RDEF", 4)) continue;
        const uint8_t *q = b + o + 8; uint32_t max = n - o - 8, cb = R32(q, 4); if (!R32(q, 0) || cb + 24 > max) break;
        uint32_t nv = R32(q, cb + 4), vo = R32(q, cb + 8), st = (R32(q, 16) & 0xFFFF) >= 0x500 ? 40 : 24;
        for (uint32_t i = 0; i < nv && g->nu < 32 && vo + st * (i + 1) <= max; i++) {
            uint32_t v = vo + st * i, nm = R32(q, v); if (nm + 2 > max) continue;
            const char *s = (const char *)q + nm; if (*s == '_') s++;
            if (!strncmp(s, "gm_", 3)) continue;
            guni *u = &g->u[g->nu++]; snprintf(u->name, sizeof u->name, "%s", s); u->off = (int)R32(q, v + 4); u->cols = (int)R32(q, v + 8) / 4;
        }
    }
    vr_log("  shader %s: %d constantes\n", vd_shader_name(k), g->nu); ngsh++; return g;
}
/* Casillas, agua y objetos: version corta (sombras.h). Las casillas gastaban 30 de los 48 ms de la GPU */
static void gsh_locs(struct gshader *g) {
    g->m = glGetUniformLocation(g->id, "m"); g->fy = glGetUniformLocation(g->id, "fy"); g->fz = glGetUniformLocation(g->id, "fz"); g->zk = glGetUniformLocation(g->id, "zk"); g->s = glGetUniformLocation(g->id, "gm_BaseTexture"); g->sc = glGetUniformLocation(g->id, "fae_s"); g->sv = glGetUniformLocation(g->id, "fae_v");
    for (int i = 0; i < g->nu; i++) g->u[i].loc = glGetUniformLocation(g->id, g->u[i].name);
}
static int gsh_corto(struct gshader *g) {
    uint64_t t0 = sceKernelGetProcessTimeWide(); const char *fs = NULL; for (unsigned i = 0; i < sizeof SOMBRAS / sizeof *SOMBRAS; i++) if (!strcmp(SOMBRAS[i].nombre, vd_shader_name(g->idx))) fs = SOMBRAS[i].fs;
    if (!fs) return 0;
    GLint x = 0, y = 0, ok = 0; GLuint v = shader(GL_VERTEX_SHADER, SO_VS), f = shader(GL_FRAGMENT_SHADER, fs); glGetShaderiv(v, GL_COMPILE_STATUS, &x); glGetShaderiv(f, GL_COMPILE_STATUS, &y);
    if (x && y) {
        g->id = glCreateProgram(); glAttachShader(g->id, v); glAttachShader(g->id, f); glBindAttribLocation(g->id, 0, "p"); glBindAttribLocation(g->id, 1, "c"); glBindAttribLocation(g->id, 2, "t"); glBindAttribLocation(g->id, 3, "o");
        glLinkProgram(g->id); glGetProgramiv(g->id, GL_LINK_STATUS, &ok); g->use_c = 1; gsh_locs(g);
    }
    vr_log("  shader %s corto: vertices %d, fragmentos %d, enlace %d, %u ms\n", vd_shader_name(g->idx), x, y, ok, (unsigned)((sceKernelGetProcessTimeWide() - t0) / 1000));
    if (ok) g->state = 1; return ok;
}
/* El GLSL ES del juego, sin su cabecera (niebla y prueba de alfa, que estos shaders no usan). Las coordenadas siguen siendo las de la
   pagina, como espera el juego; al leer la textura se pasan al atlas: * fae_s + fae_o */
static void gsh_compile(struct gshader *g) {
    if (gsh_corto(g)) return;
    uint64_t t0 = sceKernelGetProcessTimeWide(); char *src = vd_shader_source(g->idx); g->state = -1; if (!src) return;
    const char *a = strstr(src, "varying"), *mn = a ? strstr(a, "void main") : NULL; char *fs = malloc(strlen(src) + 1024); if (!mn || !fs) { free(src); free(fs); return; }
    int po = strstr(a, "v_vPosition") != NULL; g->use_c = strstr(a, "v_vColour") != NULL;
    char *o = fs + sprintf(fs, "precision highp float;\nuniform sampler2D gm_BaseTexture;\nuniform vec2 fae_s;\n");
    memcpy(o, a, (size_t)(mn - a)); o += mn - a; o += sprintf(o, "varying vec2 fae_o;\nvarying vec2 fae_uv;\nvec4 fae_tex(vec2 c) { return texture2D(gm_BaseTexture, c * fae_s + fae_o); }\n");
    for (const char *p = mn; *p;) {
        if (!strncmp(p, "texture2D", 9)) { const char *q = p + 9; while (*q == ' ' || *q == '(') q++; if (!strncmp(q, "gm_BaseTexture", 14)) { q += 14; while (*q == ' ' || *q == ',') q++;
            /* sitio de la textura sin tocar: ya viene calculado de los vertices y la GPU la lee por adelantado (calcularlo aqui costaba 40 ms) */
            if (!strncmp(q, "v_vTexcoord", 11)) { const char *z = q + 11; while (*z == ' ') z++; if (*z == ')') { o += sprintf(o, "texture2D(gm_BaseTexture, fae_uv)"); p = z + 1; continue; } }
            o += sprintf(o, "fae_tex("); p = q; continue; } }
        *o++ = *p++;
    }
    *o = 0; char vs[900];
    snprintf(vs, sizeof vs, "attribute vec3 p; attribute vec4 c; attribute vec2 t; attribute vec2 o; uniform mat4 m; uniform float fy; uniform float fz; uniform float zk; uniform vec2 fae_v;\nvarying vec2 v_vTexcoord;\n%s%svarying vec2 fae_o;\nvarying vec2 fae_uv;\n"
             "void main() { vec4 q = m * vec4(p, 1.0); q.y = q.y * fy; q.z = (fz - zk * p.z) * q.w; gl_Position = q; v_vTexcoord = t; fae_o = o; fae_uv = t * fae_v + o;%s%s }\n",
             g->use_c ? "varying vec4 v_vColour;\n" : "", po ? "varying vec2 v_vPosition;\n" : "", g->use_c ? " v_vColour = c;" : "", po ? " v_vPosition = p.xy;" : "");
    GLint x = 0, y = 0, ok = 0; GLuint v = shader(GL_VERTEX_SHADER, vs), f = shader(GL_FRAGMENT_SHADER, fs); glGetShaderiv(v, GL_COMPILE_STATUS, &x); glGetShaderiv(f, GL_COMPILE_STATUS, &y);
    if (x && y) {
        g->id = glCreateProgram(); glAttachShader(g->id, v); glAttachShader(g->id, f);
        glBindAttribLocation(g->id, 0, "p"); if (g->use_c) glBindAttribLocation(g->id, 1, "c"); glBindAttribLocation(g->id, 2, "t"); glBindAttribLocation(g->id, 3, "o");
        glLinkProgram(g->id); glGetProgramiv(g->id, GL_LINK_STATUS, &ok);
        gsh_locs(g);
    }
    g->state = ok ? 1 : -1; free(src); free(fs);
    vr_log("  shader %s: vertices %d, fragmentos %d, enlace %d, %u ms\n", vd_shader_name(g->idx), x, y, ok, (unsigned)((sceKernelGetProcessTimeWide() - t0) / 1000));
}
/* todos durante la carga: compilar en partida la pararia */
static void gsh_compile_all(void) { static int done; for (; done < ngsh; done++) if (!gsh[done].state) gsh_compile(&gsh[done]); }

int vr_gfx_casilla(const gdraw *d) {  /* 1 si es una casilla que se puede adelantar */
    static const uint32_t B[8] = {1, 5, 6, 1, 0, 0, 1, 15}; const struct gshader *g = d->sh;
    if (!g || g->state != 1 || !cur_rt || cur_rt->backbuf || topo != 4 || strcmp(vd_shader_name(g->idx), "shader_tile_body")) return 0;
    for (int i = 0; i < 8; i++) if (i != 4 && i != 5 && blend[i] != B[i]) return 0;
    return (blend[4] == 5 || blend[4] == 2) && blend[5] == 6;
}
static uint32_t n_draw, n_skip;
/* Triangulos con alfa 0 en sus tres vertices: con mezcla SRC_ALPHA no se ven, pero la GPU los pinta. 1: no queda nada. */
static int drop_invisible(gdraw *d) {
    static uint8_t *buf; enum { MAX = 200000 };
    if (!blend[0] || blend[1] != 5 || (blend[2] != 6 && blend[2] != 2) || topo != 4 || d->sh || d->o_col < 0) return 0;
    const uint8_t *c = d->verts + d->o_col + 3; uint32_t n = d->count / 3, st = d->stride, bad = 0;
    for (uint32_t i = 0; i < n; i++, c += 3 * st) bad += !(c[0] | c[st] | c[2 * st]);
    if (!bad) return 0;
    if (bad == n) return 1;
    if (bad < 40 || (n - bad) * 3 * st > MAX || (!buf && !(buf = malloc(MAX)))) return 0;
    uint8_t *o = buf; c = d->verts + d->o_col + 3;
    for (uint32_t i = 0; i < n; i++, c += 3 * st) if (c[0] | c[st] | c[2 * st]) { memcpy(o, d->verts + i * 3 * st, 3 * st); o += 3 * st; }
    d->verts = buf; d->count = (n - bad) * 3;
    return 0;
}
/* manda un trozo ya preparado: vertices del juego tal cual (superficies) o rc_vtx (paginas) */
static void submit(const gdraw *d, const struct gshader *g, const uint8_t *v, uint32_t st, int op, int oc, int ot, int oo, uint32_t n) {
    static const GLenum T[6] = {0, GL_POINTS, GL_LINES, GL_LINE_STRIP, GL_TRIANGLES, GL_TRIANGLE_STRIP};
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, (GLsizei)st, v + op);
    if (g && !g->use_c) glDisableVertexAttribArray(1);
    else if (oc >= 0) { glEnableVertexAttribArray(1); glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, (GLsizei)st, v + oc); }
    else { glDisableVertexAttribArray(1); glVertexAttrib4f(1, 1, 1, 1, 1); }
    if (ot >= 0) { glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, (GLsizei)st, v + ot); }
    else { glDisableVertexAttribArray(2); glVertexAttrib2f(2, 0, 0); }
    if (g && oo >= 0) { glEnableVertexAttribArray(3); glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, (GLsizei)st, v + oo); }
    else { glDisableVertexAttribArray(3); if (g) glVertexAttrib2f(3, 0, 0); }
    glDrawArrays(T[oo >= 0 && topo == 5 ? 4 : topo], 0, (GLsizei)n); n_draw++; (void)d;
}
#define NIN 1536
#define NOUT 24576
static void draw_page(const gdraw *d, const struct gshader *g, const lt_page *p) {
    static rc_vtx in[NIN], *out; if (!out && !(out = malloc(NOUT * sizeof *out))) return;
    const uint8_t *v = d->verts; const uint32_t st = d->stride; const float kx = (float)p->w / ATLAS, ky = (float)p->h / ATLAS, pad = g ? 8.0f : cur_linear ? 1.0f : 0.0f;
    uint32_t tri = topo == 4 ? d->count / 3 : topo == 5 && d->count > 2 ? d->count - 2 : 0, done = 0;
    if (topo < 4) {  /* puntos y lineas: cada vertice en su loseta */
        uint32_t n = d->count < NOUT ? d->count : NOUT;
        for (uint32_t i = 0; i < n; i++, v += st) { rc_vtx *o = &out[i]; int x, y; memcpy(o->p, v + d->o_pos, 12); if (d->o_col >= 0) memcpy(&o->c, v + d->o_col, 4); else o->c = ~0u; memcpy(o->t, v + d->o_tex, 8);
            int tx = (int)(o->t[0] * (float)p->w) / LT_P, ty = (int)(o->t[1] * (float)p->h) / LT_P; if (tx < 0 || ty < 0 || tx >= (int)p->cols || ty >= (int)p->rows || !slot_of((void *)(uintptr_t)p, (uint32_t)ty * p->cols + (uint32_t)tx, &x, &y)) return;
            o->o[0] = (float)(x + LT_M - tx * LT_P) / ATLAS; o->o[1] = (float)(y + LT_M - ty * LT_P) / ATLAS; if (!g) { o->t[0] = o->t[0] * kx + o->o[0]; o->t[1] = o->t[1] * ky + o->o[1]; } }
        submit(d, g, (const uint8_t *)out, sizeof *out, 0, 12, 16, 24, n); return;
    }
    uint32_t chunk = NIN / 3;
    while (done < tri) {
        uint32_t m = tri - done < chunk ? tri - done : chunk, k = 0;
        for (uint32_t i = done; i < done + m; i++) for (uint32_t j = 0; j < 3; j++, k++) {
            const uint8_t *s = v + (topo == 4 ? i * 3 + j : i + j) * st; memcpy(in[k].p, s + d->o_pos, 12); if (d->o_col >= 0) memcpy(&in[k].c, s + d->o_col, 4); else in[k].c = ~0u; memcpy(in[k].t, s + d->o_tex, 8);
            if (gr_modo == 1) in[k].p[2] = (float)(i / 2 < 60 ? i / 2 : 60); }  /* un dibujo lleva pared y tapa encimadas: con la misma profundidad la GPU dejaba a veces la pared encima (media casilla negra) */
        int n = rc_cut(in, (int)k, p->w, p->h, p->cols, p->rows, pad, ATLAS, slot_of, (void *)(uintptr_t)p, out, NOUT);
        if (n < 0) { if (chunk == 1) { done++; continue; } chunk = chunk > 8 ? chunk / 8 : 1; continue; }  /* se parte demasiado: de menos en menos */
        done += m; if (!n) continue;
        if (!g) for (int i = 0; i < n; i++) { out[i].t[0] = out[i].t[0] * kx + out[i].o[0]; out[i].t[1] = out[i].t[1] * ky + out[i].o[1]; }
        submit(d, g, (const uint8_t *)out, sizeof *out, 0, 12, 16, 24, (uint32_t)n);
    }
}
/* GPU_BANCO: pruebas; cada 40 fotogramas quita una clase de dibujo y mide lo que tarda la GPU (glFinish antes de presentar) */
#ifdef GPU_BANCO
static int gb_modo, gb_lista; static uint64_t gb_us[10]; static uint32_t gb_n[10];
static const char *const GB[10] = {"normal", "sin shaders del juego", "sin shader_tile_body", "sin lo que lleva shader", "sin shader_water", "nada de relleno", "sin mezcla", "sin atlas", "sin superficies", "sin prueba de alfa"};
static float gb_area(const gdraw *d) {  /* pixeles que cubre, contando los repetidos */
    float a = 0; uint32_t n = topo == 5 ? (d->count > 2 ? d->count - 2 : 0) : topo == 4 ? d->count / 3 : 0;
    const float w = (cur_rt->backbuf ? 960.f : (float)vp[2]) / 2, h = (cur_rt->backbuf ? 540.f : (float)vp[3]) / 2;
    for (uint32_t i = 0; i < n; i++) { float x[3], y[3]; for (int j = 0; j < 3; j++) { float q[3]; memcpy(q, d->verts + (topo == 5 ? i + (uint32_t)j : i * 3 + (uint32_t)j) * d->stride + d->o_pos, 12); const float *m = d->mvp;
        x[j] = m[0] * q[0] + m[4] * q[1] + m[8] * q[2] + m[12]; y[j] = m[1] * q[0] + m[5] * q[1] + m[9] * q[2] + m[13]; x[j] = (x[j] < -1 ? -1 : x[j] > 1 ? 1 : x[j]) * w; y[j] = (y[j] < -1 ? -1 : y[j] > 1 ? 1 : y[j]) * h; }
        const float z = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]); a += (z < 0 ? -z : z) / 2; }
    return a;
}
static int gb_quita(gdraw *d) {
    if (!cur_rt) return 0;
    const float a = gb_lista ? gb_area(d) : 0; const gtex *t = d->textured ? cur_tex[0] : NULL;
    if (gb_lista) vr_log("  gpu: destino %ux%u%s, %s, textura %s %ux%u%s, %u vertices, %d pixeles, mezcla %u:%u:%u, alfa %d, filtro %d\n", (unsigned)cur_rt->w, (unsigned)cur_rt->h, cur_rt->backbuf ? " (pantalla)" : "", d->sh ? vd_shader_name(d->sh->idx) : "basico", !t ? "ninguna" : t->page ? "atlas" : t->fbo ? "superficie" : "suelta", t ? (unsigned)t->w : 0, t ? (unsigned)t->h : 0, scissor_on ? ", recorte" : "", (unsigned)d->count, (int)a, (unsigned)blend[0], (unsigned)blend[1], (unsigned)blend[2], d->atest, cur_linear);
    switch (gb_modo) {
    case 1: d->sh = NULL; break;
    case 2: return d->sh && !strcmp(vd_shader_name(d->sh->idx), "shader_tile_body");
    case 3: return d->sh != NULL;
    case 4: return d->sh && !strcmp(vd_shader_name(d->sh->idx), "shader_water");
    case 7: return t && t->page;
    case 8: return t && t->fbo;
    case 9: d->atest = 0; break;
    }
    return 0;
}
static void gb_fin(void) {
    const uint64_t t0 = sceKernelGetProcessTimeWide(); glFinish(); const uint64_t t = sceKernelGetProcessTimeWide() - t0; static int k;
    if (frame < 5700) return;
    if (k > 3) { gb_us[gb_modo] += t; gb_n[gb_modo]++; }
    gb_lista = 0; if (++k < 40) return;
    k = 0; vr_log("gpu: %.1f ms %s\n", gb_n[gb_modo] ? (double)gb_us[gb_modo] / 1000.0 / gb_n[gb_modo] : 0.0, GB[gb_modo]); gb_us[gb_modo] = gb_n[gb_modo] = 0; gb_modo = (gb_modo + 1) % 10; if (!gb_modo) gb_lista = 1;
}
#endif
void vr_gfx_draw(const gdraw *d) {
    if (!ready) return;
    if (!d->count || !d->verts || topo < 1 || topo > 5 || !d->mvp) { n_skip++; return; }
    gdraw vis = *d; d = &vis;
    if (drop_invisible(&vis)) return;
#ifdef GPU_BANCO
    if (gb_quita(&vis)) return;
#endif
    gtex *t = d->textured ? cur_tex[0] : NULL; const lt_page *pg = t && t->page && pages && atlas && d->o_tex >= 0 ? &pages[t->page - 1] : NULL;
    if (d->textured && (!t || (!t->id && !pg))) { n_skip++; return; }
    if (d->atest && d->aref < 0.002f && blend[0] && blend[1] == 5 && (blend[2] == 6 || blend[2] == 2) && (blend[5] == 6 || blend[5] == 2)) vis.atest = 0;  /* con alfa 0 la mezcla ya no cambia nada */
    if (!target(cur_rt)) { n_skip++; return; }
    int q[4]; rect(cur_rt, vp, q); glViewport(q[0], q[1], q[2], q[3]);
    if (scissor_on) { rect(cur_rt, sc, q); recorte(q, cur_rt->backbuf ? 960 : (int)cur_rt->w, cur_rt->backbuf ? SCREEN_H : (int)cur_rt->h); } else recorte(NULL, 0, 0);
    if (blend[0] && gr_modo != 1) {
        glEnable(GL_BLEND); glBlendFuncSeparate(factor(blend[1]), factor(blend[2]), factor(blend[4]), factor(blend[5]));
        glBlendEquationSeparate(eq(blend[3]), eq(blend[6]));
    } else glDisable(GL_BLEND);
    glColorMask(blend[7] & 1, (blend[7] >> 1) & 1, (blend[7] >> 2) & 1, (blend[7] >> 3) & 1);
#ifdef GPU_BANCO
    if (gb_modo == 5) { rec_si = -1; glEnable(GL_SCISSOR_TEST); glScissor(0, 0, 1, 1); } else if (gb_modo == 6) glDisable(GL_BLEND);
#endif
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, pg ? atlas_id : t ? t->id : white);
    int *lin = pg ? &atlas_linear : t ? &t->linear : NULL;
    if (lin && *lin != cur_linear) { GLint f = cur_linear ? GL_LINEAR : GL_NEAREST; *lin = cur_linear; glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, f); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, f); }
    if (t && !pg && t->wrap != cur_wrap) { GLint f = cur_wrap ? GL_REPEAT : GL_CLAMP_TO_EDGE; t->wrap = cur_wrap; glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, f); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, f); }
    if (t) t->used = frame;
    struct gshader *g = d->sh; if (g && !g->state) gsh_compile(g);
    if (g && (g->state < 0 || d->o_tex < 0)) g = NULL;
    const float fy = cur_rt->backbuf ? 1.0f : -1.0f;
    if (g) {
        glUseProgram(g->id); glUniformMatrix4fv(g->m, 1, GL_FALSE, d->mvp); glUniform1f(g->fy, fy); glUniform1f(g->fz, gr_z); if (g->zk != -1) glUniform1f(g->zk, gr_modo == 1 ? 1.0f / 65536 : 0.0f); glUniform1i(g->s, 0);
        { const float ax = pg ? (float)pg->w / ATLAS : 1, ay = pg ? (float)pg->h / ATLAS : 1; if (g->sc != -1) glUniform2f(g->sc, ax, ay); if (g->sv != -1) glUniform2f(g->sv, ax, ay); }
        for (int i = 0; i < g->nu; i++) {
            const guni *u = &g->u[i]; float x[4]; if (u->loc == -1 || !d->ucb || u->cols < 1 || u->cols > 4 || (uint32_t)(u->off + 4 * u->cols) > d->ucb_size) continue;
            memcpy(x, d->ucb + u->off, 4 * (size_t)u->cols);
            if (u->cols == 1) glUniform1fv(u->loc, 1, x); else if (u->cols == 2) glUniform2fv(u->loc, 1, x); else if (u->cols == 3) glUniform3fv(u->loc, 1, x); else glUniform4fv(u->loc, 1, x);
        }
    } else {
        const prog *q = d->atest ? &P_test : &P_plain; glUseProgram(q->id); glUniformMatrix4fv(q->m, 1, GL_FALSE, d->mvp);
        glUniform4f(q->wz, d->wv ? d->wv[2] : 0, d->wv ? d->wv[6] : 0, d->wv ? d->wv[10] : 0, d->wv ? d->wv[14] : 0); glUniform2f(q->fg, d->fog_start, d->fog_rcp);
        glUniform1f(q->fy, fy); glUniform1f(q->fz, gr_z); glUniform1i(q->s, 0); glUniform4f(q->fc, d->fog_col[0], d->fog_col[1], d->fog_col[2], d->fog ? 1.0f : 0.0f);
        if (d->atest) glUniform1f(q->ar, d->aref);
    }
    if (pg) draw_page(d, g, pg); else submit(d, g, d->verts, d->stride, d->o_pos, d->o_col, d->o_tex, -1, d->count);
}

static const uint8_t FONT[59][5] = {{0x00, 0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x5F, 0x00, 0x00}, {0x00, 0x07, 0x00, 0x07, 0x00}, {0x14, 0x7F, 0x14, 0x7F, 0x14}, {0x24, 0x2A, 0x7F, 0x2A, 0x12}, {0x23, 0x13, 0x08, 0x64, 0x62}, {0x36, 0x49, 0x55, 0x22, 0x50}, {0x00, 0x05, 0x03, 0x00, 0x00}, {0x00, 0x1C, 0x22, 0x41, 0x00}, {0x00, 0x41, 0x22, 0x1C, 0x00}, {0x14, 0x08, 0x3E, 0x08, 0x14}, {0x08, 0x08, 0x3E, 0x08, 0x08}, {0x00, 0x50, 0x30, 0x00, 0x00}, {0x08, 0x08, 0x08, 0x08, 0x08}, {0x00, 0x60, 0x60, 0x00, 0x00}, {0x20, 0x10, 0x08, 0x04, 0x02}, {0x3E, 0x51, 0x49, 0x45, 0x3E}, {0x00, 0x42, 0x7F, 0x40, 0x00}, {0x42, 0x61, 0x51, 0x49, 0x46}, {0x21, 0x41, 0x45, 0x4B, 0x31}, {0x18, 0x14, 0x12, 0x7F, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39}, {0x3C, 0x4A, 0x49, 0x49, 0x30}, {0x01, 0x71, 0x09, 0x05, 0x03}, {0x36, 0x49, 0x49, 0x49, 0x36}, {0x06, 0x49, 0x49, 0x29, 0x1E}, {0x00, 0x36, 0x36, 0x00, 0x00}, {0x00, 0x56, 0x36, 0x00, 0x00}, {0x08, 0x14, 0x22, 0x41, 0x00}, {0x14, 0x14, 0x14, 0x14, 0x14}, {0x00, 0x41, 0x22, 0x14, 0x08}, {0x02, 0x01, 0x51, 0x09, 0x06}, {0x32, 0x49, 0x79, 0x41, 0x3E}, {0x7E, 0x11, 0x11, 0x11, 0x7E}, {0x7F, 0x49, 0x49, 0x49, 0x36}, {0x3E, 0x41, 0x41, 0x41, 0x22}, {0x7F, 0x41, 0x41, 0x22, 0x1C}, {0x7F, 0x49, 0x49, 0x49, 0x41}, {0x7F, 0x09, 0x09, 0x09, 0x01}, {0x3E, 0x41, 0x49, 0x49, 0x7A}, {0x7F, 0x08, 0x08, 0x08, 0x7F}, {0x00, 0x41, 0x7F, 0x41, 0x00}, {0x20, 0x40, 0x41, 0x3F, 0x01}, {0x7F, 0x08, 0x14, 0x22, 0x41}, {0x7F, 0x40, 0x40, 0x40, 0x40}, {0x7F, 0x02, 0x0C, 0x02, 0x7F}, {0x7F, 0x04, 0x08, 0x10, 0x7F}, {0x3E, 0x41, 0x41, 0x41, 0x3E}, {0x7F, 0x09, 0x09, 0x09, 0x06}, {0x3E, 0x41, 0x51, 0x21, 0x5E}, {0x7F, 0x09, 0x19, 0x29, 0x46}, {0x46, 0x49, 0x49, 0x49, 0x31}, {0x01, 0x01, 0x7F, 0x01, 0x01}, {0x3F, 0x40, 0x40, 0x40, 0x3F}, {0x1F, 0x20, 0x40, 0x20, 0x1F}, {0x3F, 0x40, 0x38, 0x40, 0x3F}, {0x63, 0x14, 0x08, 0x14, 0x63}, {0x07, 0x08, 0x70, 0x08, 0x07}, {0x61, 0x51, 0x49, 0x45, 0x43}};
/* imagen rectangular en pantalla (pixeles, origen arriba); flip: la textura va de abajo arriba */
static void ui_quad(GLuint id, int px0, int py0, int w, int h, int flip) {
    static const float ID[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    const float x0 = -1 + 2 * px0 / 960.f, x1 = x0 + 2 * w / 960.f, y0 = 1 - 2 * py0 / 544.f, y1 = y0 - 2 * h / 544.f, a = flip ? 1 : 0, z = flip ? 0 : 1;
    const float v[4][9] = {{x0, y0, 0, 1, 1, 1, 1, 0, a}, {x1, y0, 0, 1, 1, 1, 1, 1, a}, {x0, y1, 0, 1, 1, 1, 1, 0, z}, {x1, y1, 0, 1, 1, 1, 1, 1, z}};
    glViewport(0, 0, 960, SCREEN_H); recorte(NULL, 0, 0); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glBlendEquation(GL_FUNC_ADD); glColorMask(1, 1, 1, 1);
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, id); glUseProgram(P_plain.id);
    glUniformMatrix4fv(P_plain.m, 1, GL_FALSE, ID); glUniform4f(P_plain.wz, 0, 0, 0, 0); glUniform2f(P_plain.fg, 0, 0); glUniform1f(P_plain.fy, 1); glUniform1i(P_plain.s, 0); glUniform4f(P_plain.fc, 0, 0, 0, 0);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 36, v[0]); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 36, v[0] + 3);
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 36, v[0] + 7); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}
static GLuint ui_tex(int w, int h, const void *px) {
    GLuint t; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST); return t;
}
/* menus y contador del port (port_opts.c). Menu abierto: la ultima imagen del juego, oscurecida, y un panel centrado */
static void ui_draw(void) {
    extern char vr_ui_text[400]; extern volatile int vr_ui_ver; extern int vr_menu_open(void);
    static int ver, menu_; static GLuint tex, snap, shade; static uint32_t px[320 * 128]; static int tw, th;
    const int menu = vr_menu_open();
    if (!menu) menu_ = 0;
    else if (!menu_) {  /* primera vez: guardar la imagen que hay */
        uint8_t *b = malloc(960 * SCREEN_H * 4);
        if (b) { glReadPixels(0, 0, 960, SCREEN_H, GL_RGBA, GL_UNSIGNED_BYTE, b); if (!snap) snap = ui_tex(960, SCREEN_H, b); else { glBindTexture(GL_TEXTURE_2D, snap); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 960, SCREEN_H, GL_RGBA, GL_UNSIGNED_BYTE, b); } free(b); menu_ = 1; }
    } else ui_quad(snap, 0, 0, 960, SCREEN_H, 1);
    if (!vr_ui_text[0]) return;
    if (!tex || ver != vr_ui_ver) {
        ver = vr_ui_ver; memset(px, 0, sizeof px); int x = 0, y = 0, wide = 0;
        for (const char *c = vr_ui_text; *c; c++) { if (*c == '\n') { x = 0; y += 10; } else if ((x += 6) > wide) wide = x; }
        tw = wide + 8; th = y + 15; if (tw > 320) tw = 320; if (th > 128) th = 128;
        for (int j = 0; j < th; j++) for (int i = 0; i < tw; i++) px[j * 320 + i] = menu ? 0xF0301820u : 0xB0000000u;
        x = 4; y = 4; const char *line = vr_ui_text;
        for (const char *c = vr_ui_text; *c; c++) {
            if (*c == '\n') { x = 4; y += 10; line = c + 1; continue; }
            const uint32_t col = *line == '>' ? 0xFF40E0FFu : 0xFFFFFFFFu;  /* la opcion elegida, en amarillo */
            int k = *c - ' '; if (k >= 0 && k < 59 && x + 5 < 320 && y + 7 < 128) for (int i = 0; i < 5; i++) for (int j = 0; j < 7; j++) if (FONT[k][i] >> j & 1) px[(y + j) * 320 + x + i] = col;
            x += 6;
        }
        if (!tex) tex = ui_tex(320, 128, px); else { glBindTexture(GL_TEXTURE_2D, tex); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 320, 128, GL_RGBA, GL_UNSIGNED_BYTE, px); }
    }
    const int k = menu ? 3 : 2, w = 320 * k, h = 128 * k;  /* el resto de la textura es transparente */
    if (menu) { if (!shade) { const uint32_t d = 0x90000000u; shade = ui_tex(1, 1, &d); } ui_quad(shade, 0, 0, 960, SCREEN_H, 0); ui_quad(tex, (960 - tw * k) / 2, (SCREEN_H - th * k) / 2, w, h, 0); }
    else ui_quad(tex, 8, 6, w, h, 0);
}
/* pruebas: si existe captura.txt con un numero n, cada n fotogramas guarda la pantalla a la mitad en capturas/ (BMP) */
static void capture(void) {
    static int every = -1; if (every < 0) { every = 0; FILE *f = fopen("ux0:data/faetactics/captura.txt", "r"); if (f) { if (fscanf(f, "%d", &every) != 1 || every < 0) every = 0; fclose(f); sceIoMkdir("ux0:data/faetactics/capturas", 0777); } }
    if (!every || frame % (uint32_t)every) return;
    uint8_t *b = malloc(960 * SCREEN_H * 4), *o = malloc(480 * 272 * 3); char nm[80]; snprintf(nm, sizeof nm, "ux0:data/faetactics/capturas/%06u.bmp", (unsigned)frame); FILE *f = b && o ? fopen(nm, "wb") : NULL;
    if (f) {
        glReadPixels(0, 0, 960, SCREEN_H, GL_RGBA, GL_UNSIGNED_BYTE, b); static const uint32_t h[13] = {480 * 272 * 3 + 54, 0, 54, 40, 480, 272, 1 | 24 << 16, 0, 480 * 272 * 3, 0, 0, 0, 0};
        for (int y = 0; y < 272; y++) for (int x = 0; x < 480; x++) { const uint8_t *q = b + (y * 960 + x) * 8; uint8_t *d = o + (y * 480 + x) * 3; d[0] = q[2]; d[1] = q[1]; d[2] = q[0]; }
        fwrite("BM", 1, 2, f); fwrite(h, 1, 52, f); fwrite(o, 1, 480 * 272 * 3, f); fclose(f);
    }
    free(b); free(o);
}
uint32_t vr_gfx_frame(void) { return frame; }
void vr_gfx_present(void) {
    if (!ready) return;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    ui_draw(); capture();
#ifdef GPU_BANCO
    gb_fin();
#endif
    vglSwapBuffers(GL_FALSE);
    frame++; font_check();
    if (frame < 600) gsh_compile_all();
    if (frame % 120 == 0) pad_check();
    if (frame % 8 == 0 && vglMemFree(VGL_MEM_VRAM) < VRAM_SPARE) spare_free();
    if (frame <= 3 || frame % 60 == 0) {
        uint64_t t = sceKernelGetProcessTimeWide();
        vr_log("fotograma %u a los %u ms (%u ms desde el aviso anterior): %u dibujos, %u saltados, error GL %x\n", (unsigned)frame,
               (unsigned)(t / 1000), (unsigned)((t - t_last) / 1000), (unsigned)n_draw, (unsigned)n_skip, (unsigned)glGetError());
        t_last = t; n_draw = n_skip = 0;
    }
}
/* texto a pantalla completa antes de que arranque el juego (preparar las texturas) */
void vr_gfx_message(void) { if (!ready) return; glBindFramebuffer(GL_FRAMEBUFFER, 0); recorte(NULL, 0, 0); glViewport(0, 0, 960, SCREEN_H); glClearColor(0.07f, 0.05f, 0.12f, 1); glClear(GL_COLOR_BUFFER_BIT); ui_draw(); vglSwapBuffers(GL_FALSE); }
