"""Empareja funciones del motor de GameMaker entre dos exe YYC (A = referencia ya estudiada, B = juego nuevo).
Uso: python3 emparejar.py A.exe A_dis.txt A_funcs.tsv B.exe B_dis.txt B_funcs.tsv salida.txt
1) huella exacta: secuencia de instrucciones con las direcciones enmascaradas; solo si es unica en los dos lados.
2) propagacion: en cada pareja, los call de la misma posicion emparejan sus destinos (por votos).
La salida lleva 'F a b origen' (funciones) y 'D a b votos' (datos: mismas posiciones de operandos)."""
import collections, hashlib, re, sys

ADR = re.compile(r"0x([0-9a-f]{6,8})\b")


def load(dis, tsv, lo_rt, hi):
    rows = [l.split("\t") for l in open(tsv)][1:]
    fns = [(int(r[0], 16), int(r[1], 16)) for r in rows if r[3] == "rt"]
    out, k, buf = {}, 0, []
    for line in open(dis):
        p = line.rstrip("\n").split("\t")
        if len(p) < 2: continue
        a = int(p[0].strip()[:-1], 16)
        while k < len(fns) and a >= fns[k][1]:
            if buf: out[fns[k][0]] = buf
            buf = []; k += 1
        if k >= len(fns): break
        if a >= fns[k][0]:
            t = " ".join(p[-1].split("<")[0].split("#")[0].split())
            if t not in ("int3", "nop"): buf.append(t)
    if buf and k < len(fns): out[fns[k][0]] = buf
    R = {}
    for f, ins in out.items():
        shape, refs = [], []
        for t in ins:
            ad = [int(x, 16) for x in ADR.findall(t)]
            ad = [x for x in ad if 0x401000 <= x < hi]
            j = t.split(" ")[0]
            if j.startswith("j") and ad: shape.append(j); refs.append(("j", 0)); continue
            shape.append(ADR.sub(lambda m: "@" if 0x401000 <= int(m[1], 16) < hi else m[0], t))
            refs.append(("c" if j == "call" else "d", ad[0]) if ad else None)
        R[f] = (hashlib.md5("\n".join(shape).encode()).digest(), len(ins), shape, refs)
    return R


def main():
    _, ad, at, _, bd, bt, out = sys.argv[1:8]
    A, B = load(ad, at, 0, 0x6200000), load(bd, bt, 0, 0x3300000)
    ha, hb = collections.defaultdict(list), collections.defaultdict(list)
    for f, r in A.items(): ha[r[0]].append(f)
    for f, r in B.items(): hb[r[0]].append(f)
    M, src = {}, {}
    for h, l in ha.items():
        if len(l) == 1 and len(hb.get(h, ())) == 1 and A[l[0]][1] >= 6: M[l[0]] = hb[h][0]; src[l[0]] = "huella"
    n0 = len(M)
    D = collections.defaultdict(collections.Counter)
    done = set()
    for _ in range(12):
        V = collections.defaultdict(collections.Counter)
        for a, b in list(M.items()):
            ra, rb = A.get(a), B.get(b)
            if not ra or not rb or ra[0] != rb[0]: continue
            for x, y in zip(ra[3], rb[3]):
                if not x or not y or x[0] != y[0] or x[0] == "j": continue
                if x[1] in A and y[1] in B: V[x[1]][y[1]] += 1
                elif x[0] == "d" and a not in done: D[x[1]][y[1]] += 1
            done.add(a)
        new = 0; used = set(M.values())
        for x, c in V.items():
            if x in M: continue
            y, n = c.most_common(1)[0]
            if n * 2 > sum(c.values()) and y not in used:
                M[x] = y; used.add(y); new += 1
                src[x] = f"llamadas:{n}/{sum(c.values())}:{'igual' if A[x][0] == B[y][0] else 'distinta'}"
        if not new: break
    with open(out, "w") as fo:
        for a in sorted(M): fo.write(f"F {a:x} {M[a]:x} {src[a]}\n")
        for a in sorted(D):
            y, n = D[a].most_common(1)[0]; fo.write(f"D {a:x} {y:x} {n}/{sum(D[a].values())}\n")
    print(f"motor A {len(A)}, B {len(B)}; unicas por huella {n0}; total {len(M)}; datos {len(D)}")


if __name__ == "__main__": main()
