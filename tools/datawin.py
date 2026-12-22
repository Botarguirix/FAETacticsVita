"""Inventario de data.win: paginas de textura, sonidos y shaders (solo lee). Uso: python datawin.py data.win"""
import collections, mmap, struct, sys
f = open(sys.argv[1], "rb"); m = mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ)
u = lambda o: struct.unpack_from("<I", m, o)[0]
ch, o = {}, 8
while o < len(m): ch[m[o:o + 4].decode()] = (o + 8, u(o + 4)); o += 8 + u(o + 4)
st = lambda x: m[x:x + u(x - 4)].decode("utf8", "replace") if x else ""
a, _ = ch["TXTR"]; dims = collections.Counter(); tot = 0
for i in range(u(a)):
    e = u(a + 4 + 4 * i); p = u(e + 8) if m[u(e + 8):u(e + 8) + 4] == b"\x89PNG" else u(e + 4)
    w, h = struct.unpack(">II", m[p + 16:p + 24]); dims[(w, h, m[p + 24], m[p + 25])] += 1; tot += w * h * 4
print("paginas", u(a), dict(dims), "RGBA MiB", tot >> 20)
a, _ = ch["AUDO"]; A = []
for i in range(u(a)):
    p = u(a + 4 + 4 * i); n = u(p); k = m[p + 4:p + 8]; inf = ""
    if k == b"RIFF":
        q = m.find(b"fmt ", p + 4, p + 200) + 8; t, c, r, _, _, b = struct.unpack_from("<HHIIHH", m, q); inf = f"fmt{t} {c}ch {r}Hz {b}bit"
    A.append((n, k, inf))
print("audio", collections.Counter((k, i) for _, k, i in A))
a, _ = ch["SOND"]
R = []
for i in range(u(a)):
    e = u(a + 4 + 4 * i); nm, fl, ty, fi, fx = [u(e + 4 * j) for j in range(5)]; grp, aid = u(e + 28), u(e + 32)
    R.append((A[aid][0] if aid < len(A) else 0, st(nm), hex(fl), st(ty), st(fi), aid))
R.sort(reverse=True)
for r in R[:12] + R[-6:]: print(r)
print("flags", collections.Counter(r[2] for r in R))
