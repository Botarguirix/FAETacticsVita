#include <stdio.h>
#include <stdlib.h>
#include "../comun/vdatos.h"
void mz_lock(void) {} void mz_unlock(void) {}
static int rd(void *c, uint64_t o, void *d, uint32_t n) { return fseeko64(c, (int64_t)o, SEEK_SET) || fread(d, 1, n, c) != n; }
int main(int c, char **v) { (void)c; FILE *f = fopen(v[1], "rb"); fseeko64(f, 0, SEEK_END); int e = vd_open(rd, f, (uint32_t)ftello64(f)); printf("vd_open %d\n", e); if (e) return 1;
    for (int i = 0; i < 9; i++) { char *s = vd_shader_source(i); printf("%s: %d bytes\n", vd_shader_name(i), s ? (int)__builtin_strlen(s) : -1); free(s); }
    mz_snd *s; int x; char nm[64]; uint32_t n = vd_sounds(&s, &x, nm); int bad = 0; for (uint32_t i = 0; i < n; i++) bad += !s[i].ogg && (!s[i].size || s[i].rate != 44100 || s[i].gain <= 0); printf("%u sonidos, aparte %d (%s), mal %d; el 0: volumen %g tono %g\n", n, x, nm, bad, s[0].gain, s[0].pitch); return bad; }
