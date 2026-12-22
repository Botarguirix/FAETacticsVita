"""Compila work/h2/c/*.c en paralelo con cabecera precompilada (lo llama build.sh). Solo lo que cambia. Uso: python compila.py gcc procesos"""
import os, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
G, N = sys.argv[1], int(sys.argv[2]); W = 'work/h2'; C = W + '/c'; O = W + '/o'
F = '-O1 -fno-strict-aliasing -w -pipe -DX86_TLS=__thread -DX86_TRACE_ON -I tools'.split()
os.environ['PATH'] = os.path.dirname(G) + os.pathsep + os.environ['PATH']; os.makedirs(O, exist_ok=True)
m = lambda p: os.path.getmtime(p) if os.path.exists(p) and os.path.getsize(p) else 0
new = max(m('tools/x86rt.h'), 0); bad = []
def one(b):
    o = f'{O}/{b}.o'; r = subprocess.run([G, *F, '-I', C, '-c', f'{C}/{b}.c', '-o', o + '.tmp'], capture_output=True, text=True, creationflags=0x4000 if os.name == 'nt' else 0)
    if r.returncode: bad.append(b); print('FALLO', b, r.stderr[:400], flush=True)
    else: os.replace(o + '.tmp', o)
L = [f[:-2] for f in sorted(os.listdir(C)) if f.endswith('.c')]; L = [b for b in L if m(f'{O}/{b}.o') < max(m(f'{C}/{b}.c'), new)]; t = time.time()
if L:
    subprocess.run([G, *F, '-I', C, '-x', 'c-header', C + '/protos.h', '-o', C + '/protos.h.gch'], check=True)
    with ThreadPoolExecutor(N) as e: list(e.map(one, L))
print(f'== compilados {len(L)} en {time.time() - t:.0f} s; fallos {len(bad)}'); sys.exit(bool(bad))
