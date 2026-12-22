"""Vuelca a work/shaders los GLSL ES originales del trozo SHDR de data.win (solo para estudiarlos: la Vita los lee del original).
Uso: python tools/shaders.py data.win"""
import os, struct, sys, zlib
f = open(sys.argv[1], 'rb')
def u(o): f.seek(o); return struct.unpack('<I', f.read(4))[0]
def s(o):
    if not o: return ''
    f.seek(o - 4); n = struct.unpack('<I', f.read(4))[0]; return f.read(n).decode('latin1')
p = 8; end = u(4) + 8
while p < end:
    f.seek(p); k = f.read(4)
    if k == b'SHDR': break
    p += 8 + u(p + 4)
os.makedirs('work/shaders', exist_ok=True); n = u(p + 8); print('SHDR', hex(p), u(p + 4), n)
for i in range(n):
    e = u(p + 12 + 4 * i); w = [u(e + 4 * k) for k in range(26)]
    nm = s(w[0]); vs, fs = s(w[2]), s(w[3]); print(i, nm, hex(w[1]), len(vs), len(fs), [hex(x) for x in w[4:26]])
    open(f'work/shaders/{nm}.vs', 'w').write(vs); open(f'work/shaders/{nm}.fs', 'w').write(fs)
