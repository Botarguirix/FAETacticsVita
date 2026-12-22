"""Tabla SOND de data.win. Uso: python tools/sonidos.py data.win"""
import struct, sys
f = open(sys.argv[1], 'rb')
def R(o, n): f.seek(o); return f.read(n)
def u(o): return struct.unpack('<I', R(o, 4))[0]
def s(o): return R(o, u(o - 4)).decode('latin1') if o else ''
p = 8; end = u(4) + 8; C = {}
while p < end: C[R(p, 4)] = p; p += 8 + u(p + 4)
q = C[b'SOND']; a = C[b'AUDO']; n = u(q + 8); T = []
for i in range(n):
    w = struct.unpack('<IIIIIffII', R(u(q + 12 + 4 * i), 36)); sz = u(u(a + 12 + 4 * w[8])) if w[8] < 0x7fffffff and w[7] == 0 else -1
    T.append((sz, i, s(w[0]), hex(w[1]), s(w[2]), s(w[3]), w[4], round(w[5], 3), w[6], w[7], w[8]))
for t in sorted(T, reverse=True)[:int(sys.argv[2]) if len(sys.argv) > 2 else 999]: print(*t)
for L in (64, 256, 512, 1024, 2048, 1 << 20): x = [t[0] for t in T if 0 <= t[0] <= L * 1024]; print(f'<= {L} KiB: {len(x)}, {sum(x)/2**20:.1f} MiB')
