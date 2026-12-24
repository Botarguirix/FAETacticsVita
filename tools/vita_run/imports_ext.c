/* Capa nativa de la Vita: DLL que el juego carga en tiempo de ejecucion (LoadLibraryW +
   GetProcAddress): steam_api.dll, la extension Steamworks.gml.dll, xinput1_3.dll, gmsched.dll y las
   extensiones pequenas de GameMaker. Cada una es un "modulo falso"; GetProcAddress devuelve una
   direccion EXT_BASE + 16*k que dispatch() manda aqui (com.c: dispatch_miss).
   - steam_api: el juego sigue sin Steam (no reinicia, Init devuelve false). En la Vita no hay Steam
: logros y estadisticas iran a archivos mas adelante.
   - xinput: los controles de la Vita son el mando 0.
   - extensiones de GameMaker (cdecl, devuelven real o cadena): 0.0 en st(0) y "" en eax. */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <psp2/ctrl.h>
#include <psp2/touch.h>
#include <psp2/kernel/processmgr.h>
#include "vr.h"

#define EXT_BASE 0xFFD00000u
static const char *const MODS[] = {"sin_steam_api.dll", "Steamworks.gml.dll", "xinput1_3.dll", "gmsched.dll",
    "catch_error_mini.dll", "execute_shell_simple.dll", "gamepad_force_focus.dll", NULL};
#define MOD_HANDLE(i) (0x6000u + 16u * (uint32_t)(i))

typedef uint64_t (*ext_fn)(uint32_t esp);
typedef struct { int mod; char name[64]; ext_fn fn; int logged; } ext_slot;
static ext_slot slots[512];
static int nslots;

static int mod_of_name(const char *path) {
    const char *b = path;
    for (const char *s = path; *s; s++) if (*s == '\\' || *s == '/') b = s + 1;
    for (int i = 0; MODS[i]; i++) if (!strcasecmp(b, MODS[i]) || (!strchr(b, '.') && !strncasecmp(b, MODS[i], strlen(b)) && MODS[i][strlen(b)] == '.')) return i;
    return -1;
}
static int mod_of_handle(uint32_t h) {
    for (int i = 0; MODS[i]; i++) if (h == MOD_HANDLE(i)) return i;
    return -1;
}

IMP(KERNEL32, LoadLibraryW) {
    UNUSED_REGS; FIRST("LoadLibraryW");
    char n[260]; vr_w2a(ARG(0), n, sizeof n);
    int m = mod_of_name(n);
    vr_log("  LoadLibraryW(%s) = %s\n", n, m >= 0 ? "modulo falso" : "no existe");
    if (m < 0) { vr_last_error = 126; RET(1, 0); }
    RET(1, MOD_HANDLE(m));
}

/* --- funciones concretas --- */
static uint32_t empty_str;
static uint64_t ret_cdecl(uint32_t esp, uint32_t v) { g_esp = esp + 4u; return v; }
static uint64_t ext_generic(uint32_t esp) {  /* extension de GameMaker: real 0.0 y cadena "" */
    FPUSH(0.0);
    return ret_cdecl(esp, W32(&empty_str));
}
static uint64_t steam_false(uint32_t esp) { return ret_cdecl(esp, 0); }
static uint64_t steam_void(uint32_t esp) { return ret_cdecl(esp, 0); }
/* XINPUT_GAMEPAD desde sceCtrl. L es LB y R es RT (en el juego se pueden reasignar). 1167: no conectado */
static int16_t axis(int v, int flip) {
    v -= 128; if (flip) v = -v;
    v = v > 20 ? (v - 20) * 306 : v < -20 ? (v + 20) * 306 : 0;  /* holgura del stick: sin esto el cursor se movia solo */
    return (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v);
}
/* pruebas: mando.txt con "fotograma:botones hex[:duracion],..." (bits de XINPUT_GAMEPAD, por orden) */
/* Recorrido repetible para medir (prof.c lee ux0:data/faetactics/recorrido.txt con el juego abierto): "numero pasos paso:botones:duracion,...".
   Con un numero nuevo se pulsa solo, contando pasos de logica desde 0, y al acabar deja en el registro lo que ha tardado cada paso */
char vr_rec[4096]; volatile int vr_rec_n;
static uint16_t recorrido(void) {
    static int hecho, n; static uint32_t ini, tot, ult; static uint64_t t0, t1; static uint16_t h[400]; static const char *l; extern uint32_t ca_corre[8]; static uint32_t v0[8]; static struct { uint32_t us, n, ev[8]; } fa[32]; static unsigned pr, per; extern volatile uint32_t at_paso;
    if (vr_rec_n != hecho) { hecho = vr_rec_n; n = 0; tot = 0; l = NULL; if (sscanf(vr_rec, "%*d %u %n", (unsigned *)&tot, &n) == 1 && n) l = vr_rec + n; ini = ult = at_paso; memset(h, 0, sizeof h); memset(fa, 0, sizeof fa); memcpy(v0, ca_corre, sizeof v0);
        { unsigned p2 = 0; const char *c = l ? strchr(l, ',') : NULL; pr = 0; if (c) { sscanf(l, "%u", &pr); sscanf(c + 1, "%u", &p2); } per = p2 > pr && p2 - pr <= 32u ? p2 - pr : 0; } t0 = t1 = sceKernelGetProcessTimeWide(); }
    if (!l) return 0;
    const uint32_t k = at_paso - ini;
    if (at_paso != ult) { const uint64_t t = sceKernelGetProcessTimeWide(); uint32_t q = (uint32_t)((t - t1) / 250u / (at_paso - ult)); h[q < 400u ? q : 399u]++;
        if (per && k > pr) { const uint32_t z = (k - 1u - pr) % per; fa[z].us += (uint32_t)(t - t1); fa[z].n++; for (int i = 0; i < 8; i++) fa[z].ev[i] += ca_corre[i] - v0[i]; } memcpy(v0, ca_corre, sizeof v0); t1 = t; ult = at_paso; }
    if (k >= tot) {
        uint32_t s = 0, m = 0, p50 = 0, p95 = 0, peor = 0, lentos = 0; for (int i = 0; i < 400; i++) m += h[i];
        for (int i = 0; i < 400; i++) { s += h[i]; if (!p50 && s * 2 >= m) p50 = (uint32_t)i; if (!p95 && s * 20 >= m * 19) p95 = (uint32_t)i; if (h[i]) peor = (uint32_t)i; if (i >= 72) lentos += h[i]; }
        vr_log("recorrido %d: %u pasos, media %.2f ms, mediana %.2f, el 95 %% por debajo de %.2f, peor %.2f, mas de 18 ms: %.1f %%\n", hecho, (unsigned)k, (double)(t1 - t0) / 1000.0 / k, p50 / 4.0, p95 / 4.0, peor / 4.0, 100.0 * lentos / (m ? m : 1u));
        for (uint32_t z = 0; z < per; z++) if (fa[z].n) { vr_log("  tras pulsar, paso %2u: %5.1f ms; enteros de cada 100:", (unsigned)z, fa[z].us / 1000.0 / fa[z].n); for (int i = 0; i < 8; i++) vr_log(" %u", (unsigned)(fa[z].ev[i] * 100u / fa[z].n)); vr_log("\n"); }
        l = NULL; return 0;
    }
    uint32_t b = 0; for (const char *e = l; e && *e; e = strchr(e, ',') ? strchr(e, ',') + 1 : NULL) { unsigned at = 0, q = 0, d = 4; sscanf(e, "%u:%x:%u", &at, &q, &d); if (at > k) break; if (k < at + d) b |= q; }
    return (uint16_t)b;
}
static uint16_t pad_script(void) {
    static char *t; static int st; extern uint32_t vr_gfx_frame(void);
    if (!st) { st = 1; FILE *f = fopen("ux0:data/faetactics/mando.txt", "r"); if (f) { t = calloc(1, 32768); if (t && !fread(t, 1, 32767, f)) t[0] = 0; fclose(f); } }
    uint32_t b = 0, now = vr_gfx_frame(); for (const char *e = t; e && *e; e = strchr(e, ',') ? strchr(e, ',') + 1 : NULL) { unsigned at = 0, k = 0, d = 6; sscanf(e, "%u:%x:%u", &at, &k, &d); if (at > now) break; if (now < at + d) b |= k; }
    return (uint16_t)(b | recorrido());
}
static const struct { uint32_t vita; uint16_t x; } PADS[] = {
    {SCE_CTRL_UP, 0x0001}, {SCE_CTRL_DOWN, 0x0002}, {SCE_CTRL_LEFT, 0x0004}, {SCE_CTRL_RIGHT, 0x0008},
    {SCE_CTRL_START, 0x0010}, {SCE_CTRL_SELECT, 0x0020}, {SCE_CTRL_LTRIGGER, 0x0100},
    {SCE_CTRL_CROSS, 0x1000}, {SCE_CTRL_CIRCLE, 0x2000}, {SCE_CTRL_SQUARE, 0x4000}, {SCE_CTRL_TRIANGLE, 0x8000}};
/* mando.txt: bits de XInput que no son botones de la Vita se pasan tal cual */
static uint32_t pad_vita(SceCtrlData *c, uint16_t *rest) {
    static int mode; if (!mode) { mode = 1; sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG); }
    memset(c, 0, sizeof *c); c->lx = c->ly = c->rx = c->ry = 128; sceCtrlPeekBufferPositive(0, c, 1);
    uint16_t s = pad_script(); uint32_t v = c->buttons;
    for (unsigned i = 0; i < sizeof PADS / sizeof PADS[0]; i++) if (s & PADS[i].x) { v |= PADS[i].vita; s &= (uint16_t)~PADS[i].x; }
    if (s & 0x0400) { v |= SCE_CTRL_RTRIGGER; s &= (uint16_t)~0x0400; }  /* R fisico, solo en mando.txt */
    *rest = s; return v;
}
uint32_t vr_pad_buttons(void) { SceCtrlData c; uint16_t r; return pad_vita(&c, &r); }
/* panel trasero: izquierda LT, derecha RB */
static void rear(uint16_t *b, uint8_t *lt) {
    extern int vr_rear_mode(void); const int m = vr_rear_mode(); if (m == 2) return;
    static int on; if (!on) { on = 1; sceTouchSetSamplingState(SCE_TOUCH_PORT_BACK, SCE_TOUCH_SAMPLING_STATE_START); }
    SceTouchData t; memset(&t, 0, sizeof t); if (sceTouchPeek(SCE_TOUCH_PORT_BACK, &t, 1) < 0) return;
    /* un dedo que descansa detras (o la mesa) no es una pulsacion: a los 1,5 s deja de contar hasta que se levante. Si contara,
       el juego lo veria pulsado siempre y el modo calma no entraria nunca (de 52 a 20 pasos por segundo, medido) */
    static struct { int id; uint64_t t0; } ded[6]; static int nded; const uint64_t ya = sceKernelGetProcessTimeWide();
    int n = t.reportNum < 6 ? (int)t.reportNum : 6; uint64_t desde[6];
    for (int i = 0; i < n; i++) { desde[i] = ya; for (int k = 0; k < nded; k++) if (ded[k].id == t.report[i].id) desde[i] = ded[k].t0; }
    nded = n; for (int i = 0; i < n; i++) { ded[i].id = t.report[i].id; ded[i].t0 = desde[i]; }
    for (int i = 0; i < n; i++) {
        const int x = t.report[i].x, y = t.report[i].y; if (ya - desde[i] > 1500000u) continue;
        if (m == 0 && (y > 400 || (x > 720 && x < 1200))) continue;  /* solo arriba, con hueco en el centro */
        if (x < 960) *lt = 255; else *b |= 0x0200;
    }
}
static void pad_read(uint8_t g[12]) {
    SceCtrlData c; uint16_t b; uint32_t v = pad_vita(&c, &b);
    { extern int vr_opt_pad(uint32_t *); if (vr_opt_pad(&v)) { memset(g, 0, 12); return; } }
    for (unsigned i = 0; i < sizeof PADS / sizeof PADS[0]; i++) if (v & PADS[i].vita) b |= PADS[i].x;
    uint8_t lt = 0; rear(&b, &lt);
    int16_t s[4] = {axis(c.lx, 0), axis(c.ly, 1), axis(c.rx, 0), axis(c.ry, 1)};
    { extern uint32_t ca_crudo; ca_crudo = (uint32_t)c.lx << 24 | (uint32_t)c.ly << 16 | (uint32_t)c.rx << 8 | c.ry; }
    memcpy(g, &b, 2); g[2] = lt; g[3] = v & SCE_CTRL_RTRIGGER ? 255 : 0; memcpy(g + 4, s, 8);
    static uint32_t last; if (c.buttons != last) { static int n; last = c.buttons; if (n++ < 60) vr_log("  botones %08x\n", (unsigned)last); }
}
static uint64_t xinput_get_state(uint32_t esp) {
    if (ARG(0)) RET(2, 1167);
    static uint32_t packet; static uint8_t old[12]; uint8_t g[12]; pad_read(g);
    { extern volatile uint32_t at_mando; memcpy((void *)&at_mando, g, 4);
      extern volatile uint32_t at_palanca; int16_t s[4]; memcpy(s, g + 4, 8); uint32_t q = 0; for (int k = 0; k < 4; k++) { const int m = k < 2 ? 4000 : 9000; if (s[k] > m || s[k] < -m) q = 1; }  /* la derecha puede estar gastada y no volver al centro */ at_palanca = (at_palanca & 2u) | q; }
    if (memcmp(g, old, 12)) { memcpy(old, g, 12); packet++; }
    ST32(ARG(1), packet); memcpy(P(ARG(1) + 4), g, 12);
    RET(2, 0);
}
static uint64_t xinput_set_state(uint32_t esp) { RET(2, ARG(0) ? 1167 : 0); }  /* sin vibracion */
static uint64_t xinput_get_caps(uint32_t esp) {
    if (ARG(0)) RET(3, 1167);
    uint8_t c[20]; memset(c, 0xFF, sizeof c); c[0] = 1; c[1] = 1; c[2] = c[3] = 0; memset(c + 16, 0, 4);  /* mando normal, todos los botones */
    memcpy(P(ARG(2)), c, 20);
    RET(3, 0);
}
static uint64_t xinput_enable(uint32_t esp) { RET(1, 0); }

static ext_fn pick(int mod, const char *n) {
    if (mod == 0) {  /* steam_api.dll (cdecl) */
        if (!strcmp(n, "SteamAPI_Init") || !strcmp(n, "SteamAPI_InitSafe") || !strcmp(n, "SteamAPI_RestartAppIfNecessary")
            || !strcmp(n, "SteamClient") || !strcmp(n, "SteamAPI_GetHSteamUser") || !strcmp(n, "SteamAPI_GetHSteamPipe")) return steam_false;
        return steam_void;
    }
    if (mod == 2) {  /* xinput1_3.dll (stdcall) */
        if (!strcmp(n, "XInputGetState")) return xinput_get_state;
        if (!strcmp(n, "XInputSetState")) return xinput_set_state;
        if (!strcmp(n, "XInputGetCapabilities")) return xinput_get_caps;
        if (!strcmp(n, "XInputEnable")) return xinput_enable;
    }
    return ext_generic;
}

IMP(KERNEL32, GetProcAddress) {
    UNUSED_REGS; FIRST("GetProcAddress");
    uint32_t h = ARG(0), n = ARG(1);
    int m = mod_of_handle(h);
    if (m < 0 || !(n >> 16)) {
        if (n >> 16) vr_log("  GetProcAddress(%08x, %s) = 0\n", (unsigned)h, (const char *)P(n));
        RET(2, 0);
    }
    const char *name = P(n);
    for (int i = 0; i < nslots; i++) if (slots[i].mod == m && !strcmp(slots[i].name, name)) RET(2, EXT_BASE + 16u * (uint32_t)i);
    if (nslots >= 512) RET(2, 0);
    ext_slot *s = &slots[nslots];
    s->mod = m; strncpy(s->name, name, sizeof s->name - 1); s->fn = pick(m, name);
    RET(2, EXT_BASE + 16u * (uint32_t)nslots++);
}

/* com.c: llamada a una direccion de este rango */
int vr_ext_call(uint32_t a, uint32_t esp, uint64_t *r) {
    if (a < EXT_BASE || a >= EXT_BASE + 16u * (uint32_t)nslots || (a & 15u)) return 0;
    ext_slot *s = &slots[(a - EXT_BASE) >> 4];
    if (!s->logged) { s->logged = 1; vr_log("  %s!%s\n", MODS[s->mod], s->name); }
    *r = s->fn(esp);
    return 1;
}
