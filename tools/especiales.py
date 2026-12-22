"""Localiza en un exe YYC las auxiliares de MSVC que el traductor trata aparte (x86c.py: COOKIE, FRAME_HELPERS).
Uso: python3 especiales.py zdis_all.txt"""
import re, sys
L = []
prev = ""
cookie = None
W = []
for l in open(sys.argv[1]):
    p = l.rstrip("\n").split("\t")
    if len(p) < 2: continue
    W.append((int(p[0].strip()[:-1], 16), " ".join(p[-1].split())))
    if len(W) > 24: W.pop(0)
    if len(W) < 24: continue
    a, t = W[0]
    s = [x for _, x in W]
    if t.startswith("cmp ecx,DWORD PTR ds:0x") and s[1].startswith("jne") and s[2] in ("ret", "repz ret", "bnd ret"): print("COOKIE %x" % a)
    if t.startswith("push 0x") and s[1] == "push DWORD PTR fs:0x0" and s[2] == "mov eax,DWORD PTR [esp+0x10]" and s[4] == "lea ebp,[esp+0x10]": print("SEH_prolog4 %x" % a)
    if t == "push eax" and s[1] == "push DWORD PTR fs:0x0" and s[2] == "lea eax,[esp+0xc]" and "mov ebp,eax" in s: print("EH_prolog3 %x" % a)
    if t == "push ecx" and s[1] == "lea ecx,[esp+0x4]" and s[2] == "sub ecx,eax": print("chkstk %x" % a)
