"""Aligera el C ya traducido de los guiones de GML (los compilo clang, con el convenio de llamada normal). Uso:
  aligera.py <carpeta .c> <gmltable.json> <lista de guiones> <salida>   -> copia aligerada de sus archivos; imprime nombres
- Leer una variable (llamada a vtabla+4 con el numero en [esp]) pasa por yyvar() (comun/varcache.h).
- Alrededor de una llamada normal no hace falta guardar y recargar registros: la funcion llamada los conserva.
- Leer o escribir en una lista, comparar y pasar a numero: el caso comun, dentro del guion (comun/varcache.h)."""
import collections, json, os, re, sys
from concurrent.futures import ThreadPoolExecutor
CHKSTK = "2971c80"  # reserva de pila: lee eax y devuelve registros
VAR = re.compile(r"  \{ uint32_t t = LD32\((\(uint32_t\)\(\w+\+0x4u\))\); esp -= 4; uint64_t r = dispatch\(t\)\(esp, ecx, edx\); "
                 r"eax = \(uint32_t\)r; edx = \(uint32_t\)\(r >> 32\); esp = g_esp; \}\n"
                 r"(?=  \{ uint32_t a = esp, b = 0x4u, r; uint64_t t = \(uint64_t\)a - b;)")
CALL = r"  \{ esp -= 4; uint64_t r = f_%s\(esp, ecx, edx\); eax = \(uint32_t\)r; edx = \(uint32_t\)\(r >> 32\); esp = g_esp; \}\n"
# (que se busca, por que se cambia): casos comunes dentro del guion (varcache.h). "esp += 4": la funcion quitaba su argumento
DENTRO = [(re.compile(CALL % a), b) for a, b in (
    ("4032e0", "  { eax = vc_lee(ecx, esp); esp += 4; }\n"), ("2997110", "  { eax = vc_escribe(esp); }\n"), ("29afee0", "  { eax = vc_compara(esp); }\n"),
    ("401070", "  { f_401070(esp - 4u, ecx, edx); }\n"), ("403700", "  { f_403700(esp - 4u, ecx, edx); esp += 4; }\n"),
    ("401570", "  { eax = (uint32_t)f_401570(esp - 4u, ecx, edx); esp += 4; }\n"), ("4091c0", "  { eax = (uint32_t)f_4091c0(esp - 4u, ecx, edx); esp += 4; }\n"),
    ("409070", "  { eax = (uint32_t)f_409070(esp - 4u, ecx, edx); esp += 4; }\n"),
    ("2998c70", None))]
DENTRO[-1] = (re.compile(CALL % "2998c70" + r"  STD\((.+?), ST\(0\)\); FPOP\(\);\n"), r"  STD(\1, vc_numero(esp));\n")
# La tabla directa de la instancia (self+4) esta siempre vacia: sobra el camino que la usa (se conoce porque el otro lee con yyvar)
TEST = r"  \{ uint32_t a = (\w+), b = \1, r; r = a & b; zf = r == 0; \}\n"
LEE = r"  \w+ = \(uint32_t\)\(LD32\(\(uint32_t\)\(\w+\)\)\);\n(?:  \w+ = [^\n]*\n)?  ST32\(\(uint32_t\)\(esp\), 0x[0-9a-f]+u\);\n(?:  \w+ = [^\n]*\n)?  \{ eax = yyvar\("
NOTABLA = re.compile(TEST + r"  if \(!zf\) goto (L\w+);\n(?=" + LEE + ")")
SITABLA = re.compile(TEST + r"  if \(zf\) goto (L\w+);\n")
LEE2 = re.compile(LEE)
# Vaciar un valor temporal: comprobar el tipo, soltarlo y ponerlo a indefinido -> una sola llamada
VACIA = re.compile(r"  \{ uint32_t a = \w+, b = 0xfffffcu, r; r = a & b; zf = r == 0; \}\n  if \(!zf\) goto (L\w+);\n  eax = \(uint32_t\)\(esp\+0x([0-9a-f]+)u\);\n"
                   r"  ST32\(\(uint32_t\)\(esp\), eax\);\n  \{ f_401070\(esp - 4u, ecx, edx\); \}\n(?:  ;\n)?\1:;\n((?:  ST32\(\(uint32_t\)\(esp\+0x[0-9a-f]+u\), 0x[05]u\);\n){3})")
REGS = re.compile(r"\{ X86_PUT_REGS\(\); (esp -= 4; uint64_t r = f_([0-9a-f]+)\(esp, ecx, edx\); eax = \(uint32_t\)r; edx = \(uint32_t\)\(r >> 32\); "
                  r"esp = g_esp;) ebx = g_r\[1\]; esi = g_r\[2\]; edi = g_r\[3\]; ecx = g_r\[10\]; \}")
REGS2 = re.compile(r"\{ X86_PUT_REGS\(\); (esp -= 4; uint64_t r = f_([0-9a-f]+)\(esp, ecx, edx\); eax = \(uint32_t\)r; edx = \(uint32_t\)\(r >> 32\); esp = g_esp;) \}")

LINEAS = [x.split(":") for x in (open("work/h2/lineas").read() if os.path.exists("work/h2/lineas") and "h2" in sys.argv[-1] else "").split() if x]


# Que quita cada funcion de la pila al volver: si es siempre lo mismo, el guion no tiene que releer esp tras llamarla
LLAMA = re.compile(r"\{ esp -= 4; (uint64_t r = f_([0-9a-f]+)\()esp(, ecx, edx\); eax = \(uint32_t\)r; edx = \(uint32_t\)\(r >> 32\);) esp = g_esp; \}")

# --- "lista[i] comparada con un numero" (casi todas las condiciones de los guiones), de una vez ---
# Los valores van en ca_ y cb_ (variables de C) y no por la pila; el area de argumentos es de quien recibe la llamada, nadie la relee
U = r"\(uint32_t\)"
NUM = re.compile(r"  \{ uint32_t a = LD32\(U\((\w+)\+0xcu\)\), b = 0xffffffu, r; r = a & b; zf = r == 0; \}\n  if \(zf\) goto (L\w+);\n((?:  \w+ = U\(\w+\);\n)?)"
                 r"  ST32\(U\(esp\), \1\);\n  STD\(U\(esp\+(0x\w+)u\), vc_numero\(esp\)\);\n  (x\d)\.q\[0\] = LD64\(U\(esp\+\4u\)\); \5\.q\[1\] = 0;\n  goto (L\w+);\n(?:  ;\n)*"
                 r"\2:;\n((?:  \w+ = U\(\w+\);\n)?)  \5\.q\[0\] = LD64\(U\(\1\)\); \5\.q\[1\] = 0;\n\6:;\n((?:  [^\n]*\n){1,8}?)"
                 r"  \{ eax = (vc_lee\(ecx, esp\); esp \+= 4;|vc_escribe\(esp\);) \}\n".replace("U", U))
COMP = "  { eax = vc_compara(esp); }\n"
CORTA = re.compile(r":;$|goto |\bf_|\bvc_|yyvar|dispatch|return|esp = ")
LIMPIA = re.compile(r"((?:  [^\n]*\n){2,6}?)  if \(!zf\) goto (L\w+);\n  eax = U\(esp\+(0x\w+)u\);\n  ST32\(U\(esp\), eax\);\n  \{ f_401070\(esp - 4u, ecx, edx\); \}\n(?=(?:  ;\n)*\2:;\n)".replace("U", U))
VARN = re.compile(r"  (\w+) = U\(LD32\(U\((\w+)\)\)\);\n((?:  \w+ = [^\n]*\n)?)  ST32\(U\(esp\), (0x[0-9a-f]+u)\);\n((?:  \w+ = [^\n]*\n)?)  \{ eax = yyvar\(U\(\1\+0x4u\), ecx, LD32\(esp\), esp\); esp \+= 4; \}\n".replace("U", U))


def junta(s):
    """devuelve el texto con numeros, comparaciones y variables juntados, y cuantos de cada"""
    n = [0, 0, 0, 0]; saltos = collections.Counter(re.findall(r"goto (L\w+)", s))

    def num(m):
        reg, l1, mv1, _, x, l2, mv2, medio, fn = m.groups()
        if mv1 != mv2 or saltos[l1] != 1 or saltos[l2] != 1 or CORTA.search(medio.replace("esp = (uint32_t)(r)", "")) or "esp = " in medio: return m[0]
        if mv1.startswith("  %s =" % reg): return m[0]
        c = re.search(r"^  (eax|ecx|edx) = \(uint32_t\)\(CVTT\(%s\.d\[0\]\)\);\n" % x, medio, re.M)
        if not c: return m[0]
        st = "  ST32((uint32_t)(esp%s), %s);\n" % ("" if fn.startswith("vc_lee") else "+0x4u", c[1])
        antes, resto = medio[:c.start()], medio[c.end():]
        if resto.count(st) != 1 or x + "." in antes + resto: return m[0]
        i = resto.index(st); a, b = resto[:i], resto[i + len(st):]
        if re.search(r"\b%s\b" % c[1], a): return m[0]          # el indice se usa o se cambia antes de pasarlo
        if re.search(r"\b%s\b" % c[1], b) and not re.match(r"(?:(?!\b%s\b)[^\n]*\n)*  %s = (?![^\n]*\b%s\b)" % (c[1], c[1], c[1]), b): return m[0]
        n[0] += 1
        return "  ca_ = %s;\n%s%s%s%s  { eax = %s }\n" % (reg, mv1, antes, a, b, "vc_lee2(ecx, ca_, esp);" if fn.startswith("vc_lee") else "vc_escribe2(ca_, esp);") + ("  esp += 4;\n" if fn.startswith("vc_lee") else "")
    s = NUM.sub(num, s)
    t = s.split(COMP); o = [t[0]]
    for sig in t[1:]:
        ant = o[-1]; L = ant.split("\n"); i = len(L) - 1  # L[-1] es ""
        while i > 0 and not CORTA.search(L[i - 1]): i -= 1
        w = L[i:-1]; k = {}
        for j, l in enumerate(w):
            for q, pat in (("e", r"  (x\d)\.q\[0\] = LD64\(D\(0x2efc440u\)\); \1\.q\[1\] = 0;"), ("m", r"  ST64\(\(uint32_t\)\(esp\+0x8u\), (x\d)\.q\[0\]\);"),
                           ("b", r"  ST32\(\(uint32_t\)\(esp\+0x4u\), (\w+)\);"), ("a", r"  ST32\(\(uint32_t\)\(esp\), (\w+)\);")):
                z = re.fullmatch(pat, l)
                if z: k[q] = None if q in k else (j, z[1])
        if len(k) != 4 or None in k.values() or k["e"][1] != k["m"][1] or sum(k["e"][1] + "." in l for l in w) != 2: o += [COMP, sig]; continue
        r = k["b"][1]; T = None  # donde apunta el segundo valor: si es un numero fijo puesto aqui mismo, luego no hay nada que soltar
        for l in w[:k["b"][0]]:
            z = re.fullmatch(r"  %s = \(uint32_t\)\((.*)\);" % r, l)
            if z: z = re.fullmatch(r"esp\+(0x\w+)u", z[1]); T = z and int(z[1], 16)
        fijo = T is not None and [l for l in w if "(esp+0x%xu)" % (T + 12) in l] == ["  ST32((uint32_t)(esp+0x%xu), 0x0u);" % (T + 12)]
        w[k["a"][0]] = "  ca_ = %s;" % k["a"][1]; w[k["b"][0]] = "  cb_ = %s;" % r; w[k["e"][0]] = w[k["m"][0]] = None
        o[-1] = "\n".join(L[:i] + [l for l in w if l is not None] + [""]); n[1] += 1
        if fijo:
            z = LIMPIA.match(sig)
            if z and int(z[3], 16) == T and not CORTA.search(z[1]) and "esp+0x%xu" % (T + 12) in z[1] and "ST" not in z[1]: sig = z[1] + sig[z.end():]; n[2] += 1
        o += ["  { eax = vc_compara2(ca_, cb_, esp); }\n", sig]
    s = "".join(o)

    def varn(m):
        if m[1] not in ("eax", "edx") or int(m[4][:-1], 16) >= 0x2000 or m[3].startswith("  %s =" % m[2]) or "esp" in m[3] + m[5] and "ST" in m[3] + m[5]: return m[0]
        n[3] += 1; return "%s%s  { eax = yyvar2(ecx, %s, esp); esp += 4; }\n" % (m[3], m[5], m[4]) if not re.search(r"\b%s\b" % m[1], m[3] + m[5]) else m[0]
    s = VARN.sub(varn, s)
    return s.replace("  uint32_t U_;", "  uint32_t U_, ca_ = 0, cb_ = 0;"), n


def vueltas(src):
    """{funcion: bytes que suma a esp al volver}, solo las que se sabe; se guarda en <src>/../vueltas.json"""
    c = os.path.join(src, "..", "vueltas.json")
    fs = sorted(x for x in os.listdir(src) if x.endswith(".c"))
    if os.path.exists(c) and all(os.path.getmtime(os.path.join(src, f)) < os.path.getmtime(c) for f in fs): return json.load(open(c))
    V = {}

    def lee(f):
        s = open(os.path.join(src, f)).read(); o = {}
        for m in re.finditer(r"^uint64_t f_([0-9a-f]+)\(uint32_t esp, uint32_t ecx, uint32_t edx\) \{\n(.*?)^\}", s, re.M | re.S):
            b = m[2]
            if "TRAP(" in b and "return" not in b: continue
            # cada salida: "esp += N; g_esp = esp; return"; saltar a otra funcion: "g_esp = esp; ... f_Y(esp"
            n = {int(x) for x in re.findall(r"esp \+= (\d+); g_esp = esp; return eax", b)}
            y = set(re.findall(r"g_esp = esp; (?:\{ uint64_t r_ = |return )f_([0-9a-f]+)\(", b))
            raro = len(re.findall(r"g_esp = esp; (?:\{ uint64_t r_ = |return )(?!f_|eax)", b))
            o[m[1]] = (sorted(n), sorted(y), raro)
        return o
    with ThreadPoolExecutor(8) as ex:
        for o in ex.map(lee, fs): V.update(o)
    R = {}

    def res(a, visto):
        if a in R: return R[a]
        if a not in V or a in visto: return None
        n, y, raro = V[a]; t = set(n)
        if raro: return None
        for q in y:
            if q == a: continue
            r = res(q, visto | {a})
            if r is None: return None
            t.add(r)
        r = t.pop() if len(t) == 1 else None
        if not visto or r is not None: R[a] = r
        return r
    for a in V: res(a, frozenset())
    R = {a: n for a, n in R.items() if n is not None and a not in (CHKSTK, "2c0fb60")}
    json.dump(R, open(c, "w")); return R


def wanted(table, lst):
    t = json.load(open(table)); w = set()
    for l in open(lst):
        l = l.strip()
        if l.startswith("gml_"):
            if l.endswith("*"): w |= {"%x" % v for k, v in t.items() if k.startswith(l[:-1])}
            elif l in t: w.add("%x" % t[l])
            else: print("no esta", l, file=sys.stderr)
    return w, {"%x" % v for v in t.values()}


def main():
    src, table, lst, out = sys.argv[1:5]; os.makedirs(out, exist_ok=True)
    want, gml = wanted(table, lst); V = vueltas(src)
    DEF = re.compile(r"^(?:uint32_t c_([0-9a-f]+)_\d+\(S_\w+ \*s, uint32_t pc\)|uint64_t f_([0-9a-f]+)\(uint32_t esp, uint32_t ecx, uint32_t edx\)) \{", re.M)

    def one(f):
        s = open(os.path.join(src, f)).read(); d = {a or b for a, b in DEF.findall(s)}
        if not d & want or not d <= gml: return None  # en un archivo con funciones del motor no se toca nada
        s, n = VAR.subn(r"  { eax = yyvar(\1, ecx, LD32(esp), esp); esp += 4; }\n", s); k = [0]

        def r(m):
            if m[2] == CHKSTK: return m[0]
            k[0] += 1; return "{ " + m[1] + " }"
        s = REGS2.sub(r, REGS.sub(r, s))
        d2 = 0
        for a, b in DENTRO: s, i = a.subn(b, s); d2 += i
        s, i = NOTABLA.subn(lambda m: m[0].replace("if (!zf)", "if (!VC_SINTABLA(zf, %s))" % m[1]), s); d3 = i
        pos = {m[1]: m.end() for m in re.finditer(r"^(L\w+):;\n", s, re.M)}

        def sitabla(m):
            nonlocal d3
            if m[2] not in pos or not LEE2.match(s, pos[m[2]]): return m[0]
            d3 += 1; return m[0].replace("if (zf)", "if (VC_SINTABLA(zf, %s))" % m[1])
        s = SITABLA.sub(sitabla, s)
        d4 = 0; saltos = collections.Counter(re.findall(r"goto (L\w+)", s))

        def vacia(m):
            nonlocal d4
            v = int(m[2], 16)
            if sorted(re.findall(r"esp\+(0x[0-9a-f]+)u\), (0x[05])u", m[3])) != sorted([(hex(v), "0x0"), (hex(v + 8), "0x0"), (hex(v + 12), "0x5")]): return m[0]
            if saltos.get(m[1]) != 1: return m[0]  # alguien mas salta a esa etiqueta
            d4 += 1; return "  vc_vacia(esp+0x%su, esp);\n" % m[2]
        s = VACIA.sub(vacia, s)
        d5 = 0

        def llama(m):
            nonlocal d5
            n = V.get(m[2])
            if n is None or not 4 <= n <= 64: return m[0]
            d5 += 1; return "{ %sesp - 4u%s%s }" % (m[1], m[3], "" if n == 4 else " esp += %d;" % (n - 4))
        s = LLAMA.sub(llama, s)
        if os.environ.get("JUNTA", "1") == "1": s, j = junta(s)
        else: j = [0] * 4
        for i, x in enumerate(LINEAS):  # solo en el arnes: contar pasos por cada linea de esos guiones (h2_dif.c)
            if x[0] in d: s = re.sub(r"(  ST32\(\(uint32_t\)\(esp\+%su\), (0x[0-9a-f]+)u\);)" % x[1], r"  ln_pasa(%d, \2u);\1" % i, s)
        if LINEAS: s = s.replace('#include "protos.h"', '#include "protos.h"\nvoid ln_pasa(int, unsigned);', 1)
        s = s.replace('#include "protos.h"', '#include "protos.h"\n#include "comun/varcache.h"', 1)
        p = os.path.join(out, f)
        if not os.path.exists(p) or open(p).read() != s: open(p, "w", newline="\n").write(s)
        return f[:-2], n, k[0], d2, d3, d4, d5, j
    with ThreadPoolExecutor(8) as ex: R = [r for r in ex.map(one, sorted(x for x in os.listdir(src) if x.endswith(".c"))) if r]
    keep = {r[0] for r in R}
    for f in os.listdir(out):  # restos de una lista anterior
        if f.endswith((".c", ".o")) and f[:-2] not in keep: os.remove(os.path.join(out, f))
    print(f"aligera: {len(R)} archivos, {sum(r[1] for r in R)} lecturas de variables, {sum(r[2] for r in R)} llamadas sin copiar registros, {sum(r[3] for r in R)} casos comunes dentro, {sum(r[4] for r in R)} tablas vacias, {sum(r[5] for r in R)} valores vaciados en una llamada, {sum(r[6] for r in R)} llamadas sin releer la pila; juntados: " + ", ".join("%d %s" % (sum(r[7][i] for r in R), q) for i, q in enumerate(("elementos", "comparaciones", "sin limpiar", "variables"))), file=sys.stderr)
    print("\n".join(sorted(keep)))


if __name__ == "__main__": main()
