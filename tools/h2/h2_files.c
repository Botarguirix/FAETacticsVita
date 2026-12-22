/* Archivos del juego en el arnes de PC. Con H2_VIRT=1 el juego ve el data.win virtual (sonidos vacios; ver
   tools/comun/virtwin.h) y con H2_VIRT=2 tambien sin las paginas de texturas: lo mismo que vera en la Vita. */
#include <windows.h>
#include <stdlib.h>
#include <wchar.h>
#include "../x86rt.h"
#include "../comun/virtwin.h"
void h2_log(const char *fmt, ...);
#define ARG(i) LD32(esp + 4 + 4 * (i))
#define RET(n, v) do { g_esp = esp + 4 + 4 * (n); return (uint32_t)(v); } while (0)
#define F(nm) uint64_t imp_KERNEL32_##nm(uint32_t esp, uint32_t ecx, uint32_t edx)
#define U (void)ecx, (void)edx

static vw_file vf; static int vf_on; static HANDLE src;   /* un solo original abierto para todos */
static CRITICAL_SECTION cs;
static struct { HANDLE h; uint64_t pos; } op[8];
static int slot(HANDLE h) { for (int i = 0; i < 8; i++) if (h && op[i].h == h) return i; return -1; }
static int rd(void *c, uint64_t o, void *d, uint32_t n) {
    (void)c; LARGE_INTEGER l; l.QuadPart = (LONGLONG)o; DWORD k = 0;
    return !SetFilePointerEx(src, l, NULL, FILE_BEGIN) || !ReadFile(src, d, n, &k, NULL) || k != n;
}

F(CreateFileW) {
    U; const wchar_t *n = P(ARG(0));
    HANDLE h = CreateFileW(n, ARG(1), ARG(2), P(ARG(3)), ARG(4), ARG(5), P(ARG(6)));
    if (getenv("H2_CALLS")) h2_log("  CreateFileW(%ls) -> %s\n", n, h == INVALID_HANDLE_VALUE ? "no existe" : "ok");
    size_t l = n ? wcslen(n) : 0; const char *m = getenv("H2_VIRT");
    if (m && h != INVALID_HANDLE_VALUE && l >= 8 && !_wcsicmp(n + l - 8, L"data.win")) {
        if (!vf_on) {
            InitializeCriticalSection(&cs); LARGE_INTEGER s; GetFileSizeEx(h, &s);
            src = CreateFileW(n, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
            int e = vw_open(&vf, rd, NULL, s.LowPart, atoi(m) > 1); vf_on = e ? -1 : 1;
            h2_log("data.win virtual: error %d, %u -> %u bytes, %u sonidos, %u paginas\n", e, vf.real_size, vf.size, vf.nsnd, vf.npag);
        }
        if (vf_on > 0) for (int i = 0; i < 8; i++) if (!op[i].h) { op[i].h = h; op[i].pos = 0; break; }
    }
    RET(7, (uintptr_t)h);
}
F(ReadFile) {
    U; HANDLE h = P(ARG(0)); int i = slot(h);
    if (i < 0) { BOOL r = ReadFile(h, P(ARG(1)), ARG(2), P(ARG(3)), P(ARG(4))); RET(5, r); }
    EnterCriticalSection(&cs);
    int k = vw_read(&vf, (uint32_t)op[i].pos, P(ARG(1)), ARG(2)); if (k > 0) op[i].pos += (uint32_t)k;
    LeaveCriticalSection(&cs);
    if (ARG(3)) ST32(ARG(3), k > 0 ? (uint32_t)k : 0);
    RET(5, k >= 0);
}
F(SetFilePointerEx) {
    U; HANDLE h = P(ARG(0)); LARGE_INTEGER d; d.LowPart = ARG(1); d.HighPart = (LONG)ARG(2); int i = slot(h);
    if (i < 0) { BOOL r = SetFilePointerEx(h, d, P(ARG(3)), ARG(4)); RET(5, r); }
    uint64_t b = ARG(4) == 0 ? 0 : ARG(4) == 1 ? op[i].pos : vf.size;
    op[i].pos = b + (uint64_t)d.QuadPart; if (ARG(3)) memcpy(P(ARG(3)), &op[i].pos, 8);
    RET(5, 1);
}
F(GetFileSizeEx) {
    U; HANDLE h = P(ARG(0)); LARGE_INTEGER *o = P(ARG(1));
    if (slot(h) < 0) { BOOL r = GetFileSizeEx(h, o); RET(2, r); }
    o->QuadPart = vf.size; RET(2, 1);
}
F(CloseHandle) {
    U; HANDLE h = P(ARG(0)); int i = slot(h); if (i >= 0) op[i].h = NULL;
    BOOL r = CloseHandle(h); RET(1, r);
}
/* Las partidas van a work/h2/home, nunca a la carpeta de verdad del usuario */
static wchar_t home[MAX_PATH];
void h2_home_init(const char *base) {
    _snwprintf(home, MAX_PATH, L"%hs\\home", base); CreateDirectoryW(home, NULL);
    SetEnvironmentVariableW(L"LOCALAPPDATA", home); SetEnvironmentVariableW(L"APPDATA", home); SetEnvironmentVariableW(L"USERPROFILE", home);
}
uint64_t imp_SHELL32_SHGetFolderPathW(uint32_t esp, uint32_t ecx, uint32_t edx) {
    U; h2_log("  SHGetFolderPathW(%x) -> %ls\n", (unsigned)ARG(1), home); wcscpy(P(ARG(4)), home); RET(5, 0);
}

/* ReadPNG del motor (como en tools/vita_run/datos.c): con H2_VIRT=2 data.win trae paginas de mentira; aqui se le da al motor la de
   verdad, leida del original. */
extern uint64_t orig_2ab7420(uint32_t, uint32_t, uint32_t);
uint64_t f_2ab7420(uint32_t esp, uint32_t ecx, uint32_t edx) {
    const uint8_t *b = P(ARG(0));
    if (vf_on > 0 && b && ARG(1) >= 57 && b[41] == 0x5A && b[42] == 0xC3 && b[43] < vf.npag && b[44] == 255 && !memcmp(b + 37, "IDAT", 4)) {
        vw_pag *g = &vf.pag[b[43]]; void *q = malloc(g->size); int e = 1;
        if (q) { EnterCriticalSection(&cs); e = rd(NULL, g->off, q, g->size); LeaveCriticalSection(&cs); }
        h2_log("  pagina %u: %ux%u (error %d)\n", b[43], g->w, g->h, e);
        if (!e) { ST32(esp + 4, (uint32_t)(uintptr_t)q); ST32(esp + 8, g->size); uint64_t r = orig_2ab7420(esp, ecx, edx); free(q); return r; }
        free(q);
    }
    return orig_2ab7420(esp, ecx, edx);
}
