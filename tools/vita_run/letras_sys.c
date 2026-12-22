/* Las 4 letras del sistema de la Vita (guia 14): negrita, normal, estrecha y con remates, con scePvf, sin repartir archivos. */
#include <stdlib.h>
#include <string.h>
#include <psp2/pvf.h>
#include <psp2/sysmodule.h>
#include "vr.h"
#include "comun/letras.h"

static ScePvfLibId lib; static ScePvfFontId fnt; static float size, cap_ref;   /* cap_ref: alto de la H a 64 px */
static void *al(void *u, ScePvfU32 n) { (void)u; return malloc(n); }
static void *re(void *u, void *p, ScePvfU32 n) { (void)u; return realloc(p, n); }
static void fr(void *u, void *p) { (void)u; free(p); }

/* alto sobre la linea base: bitmapTop y, si viene a cero, el de las medidas del dibujo */
static int alto(const ScePvfCharInfo *ci) { return ci->bitmapTop > 0 ? (int)ci->bitmapTop : (int)((ci->glyphMetrics.horizontalBearingY64 + 63) >> 6); }
static int raster(uint32_t c, float cap, uint8_t *a, int maxw, int maxh, int *w, int *h, int *top) {
    float want = cap * 64.f / cap_ref; ScePvfCharInfo ci;
    if (want != size) { if (scePvfSetCharSize(fnt, want, want)) return -1; size = want; }
    if (!scePvfIsElement(fnt, (ScePvfCharCode)c) || scePvfGetCharInfo(fnt, (ScePvfCharCode)c, &ci)) return -1;
    /* en la consola los campos bitmap* vienen a cero: el tamano sale de las medidas (en 64avos) */
    int bw = ci.bitmapWidth ? (int)ci.bitmapWidth : (int)((ci.glyphMetrics.width64 + 63) >> 6), bh = ci.bitmapHeight ? (int)ci.bitmapHeight : (int)((ci.glyphMetrics.height64 + 63) >> 6); if (bw <= 0 || bh <= 0 || bw > maxw || bh > maxh) return -1;
    memset(a, 0, (size_t)maxw * (size_t)bh);
    ScePvfUserImageBufferRec img = { SCE_PVF_USERIMAGE_DIRECT8, -ci.glyphMetrics.horizontalBearingX64, ci.glyphMetrics.horizontalBearingY64,
                                     { (ScePvfU16)maxw, (ScePvfU16)bh }, (ScePvfU16)maxw, 0, a };
    if (scePvfGetCharGlyphImage(fnt, (ScePvfCharCode)c, &img)) return -1;
    *w = bw; *h = bh; *top = alto(&ci); return 0;
}

int vr_sysfont(vw_file *v, int k) {   /* k: 0 negrita, 1 normal, 2 estrecha, 3 con remates. 0 si quedo puesta */
    static const uint16_t fam[4] = {SCE_PVF_FAMILY_SANSERIF, SCE_PVF_FAMILY_SANSERIF, SCE_PVF_FAMILY_SANSERIF, SCE_PVF_FAMILY_SERIF};
    static const uint16_t sty[4] = {SCE_PVF_STYLE_BOLD, SCE_PVF_STYLE_REGULAR, SCE_PVF_STYLE_NARROW, SCE_PVF_STYLE_REGULAR};
    ScePvfError e = 0;
    if (!lib) {
        sceSysmoduleLoadModule(SCE_SYSMODULE_PGF);   /* el modulo de las letras (PGF y PVF) */
        ScePvfInitRec r = {NULL, 2, NULL, NULL, al, re, fr}; lib = scePvfNewLib(&r, &e);
        if (!lib || e) { vr_log("letras del sistema: scePvf %08x\n", (unsigned)e); lib = NULL; return -1; }
        scePvfSetResolution(lib, 72.f, 72.f);
    }
    if (fnt) { scePvfClose(fnt); fnt = NULL; }
    ScePvfFontStyleInfo s; memset(&s, 0, sizeof s); s.familyCode = fam[k]; s.style = sty[k]; s.languageCode = SCE_PVF_LANGUAGE_LATIN;
    ScePvfFontIndex i = scePvfFindOptimumFont(lib, &s, &e); if (e) return -1;
    fnt = scePvfOpen(lib, i, SCE_PVF_FILEBASEDSTREAM, &e); if (!fnt || e) { vr_log("letra del sistema %d: %08x\n", k, (unsigned)e); fnt = NULL; return -1; }
    ScePvfCharInfo ci; memset(&ci, 0, sizeof ci); size = 0;
    const int es = scePvfSetCharSize(fnt, 64.f, 64.f), ei = es ? 0 : scePvfGetCharInfo(fnt, 'H', &ci);
    if (es || ei || alto(&ci) <= 0) { vr_log("letra del sistema %d: tam %08x, H %08x, alto %d\n", k, (unsigned)es, (unsigned)ei, alto(&ci)); return -1; }
    cap_ref = (float)alto(&ci);
    return le_set_raster(v, raster);
}
