"""Junta las muestras de la Vita (pc.bin, de prof.c con PC_MUESTRAS) por funcion.
Uso (WSL): python3 -I tools/vita_run/pc.py pc.bin fae_run.elf arm-vita-eabi-nm [n] [filtro de llamadora]"""
import bisect, collections, json, os, struct, subprocess, sys
d = open(sys.argv[1], "rb").read(); base, n, fr = struct.unpack_from("<3I", d); R = [struct.unpack_from("<8I", d, 12 + 32 * i) for i in range(n)]
sy = sorted((int(a, 16) & ~1, s) for a, t, s in (l.split() for l in subprocess.run([sys.argv[3], sys.argv[2]], capture_output=True, text=True).stdout.splitlines() if len(l.split()) == 3) if t in "tTwW" and not s.startswith("$"))
ad = [a for a, _ in sy]; off = (base & ~1) - dict((s, a) for a, s in sy)["vr_prof_dump"]; fin = ad[-1] + 65536
G = {"f_%x" % v: k for k, v in json.load(open("work/gmltable.json")).items()}
if os.path.exists("work/h2/builtins.txt"):
    for l in open("work/h2/builtins.txt"): a = l.split(); G.setdefault("f_" + a[2], "[" + a[1] + "]")
def fn(p):
    p = (p & ~1) - off
    return sy[bisect.bisect_right(ad, p) - 1][1] if ad[0] <= p < fin else "(sistema)"
# que palabra es el pc: la que mas veces cae en el codigo con mas valores distintos; lr es la anterior
dent = lambda x: ad[0] <= (x & ~1) - off < fin
J = max(range(2, 8), key=lambda j: len({r[j] for r in R if dent(r[j])})); M = [(r[J], r[J - 1], r[0]) for r in R]; print("pc en la palabra", J)
k = int(sys.argv[4]) if len(sys.argv) > 4 else 60
own, par = collections.Counter(), collections.defaultdict(collections.Counter); ms = {}
for pc, lr, w in M: f = fn(pc); own[f] += 1; par[f][fn(lr)] += 1
print(f"{n} muestras en {fr} fotogramas ({n / max(fr, 1):.1f} ms por fotograma aprox.); por capa:", dict(collections.Counter(w for *_, w in M)))
def nom(f):
    b = f.split("_"); return f + (" " + G["f_" + b[1]] if len(b) > 1 and "f_" + b[1] in G else "")
for f, c in own.most_common(k): print(f"{c / fr:6.2f} ms {100 * c / n:5.1f} %  {nom(f)}  <- " + ", ".join(f"{nom(a)} {b}" for a, b in par[f].most_common(3)))
mod = collections.Counter()
for f, c in own.items():
    b = f.split("_"); mod["sistema" if f[0] == "(" else "propio" if b[0] not in ("c", "f", "orig") or len(b) < 2 else "guiones" if "f_" + b[1] in G and "f_" + b[1] + "" in G and G["f_" + b[1]][0] != "[" else "motor"] += c
print("reparto:", {a: f"{b / fr:.1f} ms" for a, b in mod.most_common()})
