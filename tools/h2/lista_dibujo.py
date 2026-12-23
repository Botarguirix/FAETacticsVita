"""Compara la lista de dibujo del combate (combat_draw_control, variable 49e) de dos partidas del arnes volcadas con H2_VUELCA.
Uso (raiz del repo): python -I tools/h2/lista_dibujo.py <carpeta de work/h2> <otra>. Distinta = casillas que no se dibujan."""
import sys,glob,re,collections
def S(d,n):
    A={}
    for l in open(f'work/h2/{d}/vuelca_{n}.txt'):
        if l.startswith('10.0.49e '): k,r,c,x=l.split(); A.setdefault(r,{})[c]=float(x)
    return collections.Counter(tuple(v.get(i) for i in '012') for v in A.values())
a,b=sys.argv[1:3]; N=sorted(int(re.findall(r'_(\d+)\.',f)[0]) for f in glob.glob(f'work/h2/{a}/vuelca_*.txt')); mal=0
for n in N:
    try: x,y=S(a,n),S(b,n)
    except FileNotFoundError: print('falta',n); continue
    if x!=y: mal+=1; print(n,'falta',sorted((x-y).elements())[:6],'sobra',sorted((y-x).elements())[:6]) if mal<15 else 0
print(len(N),'fotogramas,',mal,'con la lista de dibujo distinta')
