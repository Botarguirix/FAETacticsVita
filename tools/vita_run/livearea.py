"""BMP de livearea.ps1 -> PNG de 8 bits con paleta de 256 colores (lo unico que acepta la Vita; si no, error 0x8010113D).
Uso: pwsh tools/vita_run/livearea.ps1 <fuentes> <carpeta>; python tools/vita_run/livearea.py <carpeta>"""
import os, struct, sys, zlib
D = sys.argv[1]
def chunk(k, b): return struct.pack(">I", len(b)) + k + b + struct.pack(">I", zlib.crc32(k + b))
def boxes(cnt, n=256):  # corte por la mediana
    L = [list(cnt.items())]
    while len(L) < n:
        L.sort(key=lambda b: -(max(max(c[0][k] for c in b) - min(c[0][k] for c in b) for k in range(3)) * sum(c[1] for c in b) ** .5 if len(b) > 1 else 0)); b = L.pop(0)
        if len(b) < 2: L.append(b); break
        k = max(range(3), key=lambda k: max(c[0][k] for c in b) - min(c[0][k] for c in b)); b.sort(key=lambda c: c[0][k]); t = sum(c[1] for c in b) / 2; s = i = 0
        while i < len(b) - 1 and (s < t or i == 0): s += b[i][1]; i += 1
        L += [b[:i], b[i:]]
    return L
for n in ("icon0", "pic0", "bg", "startup"):
    d = open(f"{D}/{n}.bmp", "rb").read(); off, = struct.unpack_from("<I", d, 10); w, h = struct.unpack_from("<ii", d, 18); st = (w * 3 + 3) & ~3
    px = [[(d[o + 2], d[o + 1], d[o]) for o in range(off + st * y, off + st * y + 3 * w, 3)] for y in range(h - 1, -1, -1)]
    cnt = {}
    for r in px:
        for c in r: cnt[c] = cnt.get(c, 0) + 1
    pal, ix = [], {}
    for b in boxes(cnt):
        t = sum(c[1] for c in b); pal.append([round(sum(c[0][k] * c[1] for c in b) / t) for k in range(3)])
        for c in b: ix[c[0]] = len(pal) - 1
    pal += [[0, 0, 0]] * (256 - len(pal)); raw = b"".join(b"\0" + bytes(ix[c] for c in r) for r in px)
    out = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 3, 0, 0, 0)) + chunk(b"PLTE", bytes(v for c in pal for v in c)) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    open(f"{D}/{n}.png", "wb").write(out); os.remove(f"{D}/{n}.bmp"); print(n, w, h, len(out), "colores", len(cnt))
open(f"{D}/template.xml", "w", newline="\n").write("""<?xml version="1.0" encoding="utf-8"?>
<livearea style="a1" format-ver="01.00" content-rev="1">
  <livearea-background><image>bg.png</image></livearea-background>
  <gate><startup-image>startup.png</startup-image></gate>
</livearea>
""")
