"""Funciones integradas de GameMaker que usa el GML (tabla {nombre, id} de YYC) y cuantas veces las lee el codigo.
Uso: python tools/builtins.py fae_tactics.exe [zdis_all.txt] > work/builtins.txt"""
import re, struct, sys
d = open(sys.argv[1], 'rb').read(); pe = struct.unpack_from('<I', d, 60)[0]; n = struct.unpack_from('<H', d, pe + 6)[0]; o = pe + 24 + struct.unpack_from('<H', d, pe + 20)[0]
S = [struct.unpack_from('<8sIIII', d, o + 40 * i) for i in range(n)]; B = struct.unpack_from('<I', d, pe + 52)[0]
def off(v):
    v -= B
    for s in S:
        if s[2] <= v < s[2] + min(s[1], s[3]): return v - s[2] + s[4]
def text(v):
    p = off(v)
    if p is None: return None
    m = re.match(rb'[A-Za-z_@][A-Za-z0-9_@$]{2,60}\0', d[p:p + 64]); return m and m[0][:-1].decode()
best = {}
for s in S:
    if not s[0].startswith(b'.data'): continue
    for k in range(s[4], s[4] + s[3] - 8, 4):
        a, b = struct.unpack_from('<Ii', d, k)
        if b in (-1, 0) and a and (t := text(a)): best[B + s[2] + k - s[4]] = t + (' var' if b else ' fun')
for v, t in sorted(best.items()): print(f'{v:x} {t}')
