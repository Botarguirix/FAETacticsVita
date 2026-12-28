"""VPK personal de Fae Tactics en un solo paso, desde tu copia de Steam (guia 35 de VitaComun).

Uso (Windows):  python tools/vpk_personal.py "C:/.../steamapps/common/Fae Tactics"
  --imagenes CARPETA  imagenes propias para la LiveArea: icono.png, fondo.png, logo.png y arranque.png (pide Pillow)
  --procesos N        compilaciones a la vez (4; con poca memoria en WSL, menos)
  --vitagl RUTA       fuentes de vitaGL dentro de WSL (~/vitadeps/vitaGL)
  --trabajo NOMBRE    carpeta de trabajo dentro de tu HOME de WSL (fae_personal); al repetir solo rehace lo que cambia
  --comprobar         solo mira la version del juego y los requisitos

Sale build/personal/FaeTacticsVita.vpk (git la ignora). Lleva codigo traducido del juego: es solo para ti, no se comparte.
No convierte ningun dato del juego: eso lo hace la Vita con los archivos originales copiados tal cual.
"""
import argparse, hashlib, os, shlex, shutil, subprocess, sys, time

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MSYS_GCC = "C:/msys64/mingw32/bin/gcc.exe"
VERSION = {  # Steam, App ID 995980, build 6640916
    "fae_tactics.exe": "a96b5ffd8d098cac84ae6a44bff1a1db8a09be8b08de5b697877f5722373313e",
    "data.win": "601f182d42e27757ede34b8c405c211632304f5a5d09fee48559b0145ae5deec",
    "music_doro_boss.ogg": "2a13ffe7463f94e2e89a9112ea24cbadf7707351f797568cde09636f573ad5ef",
}
A_LA_VITA = list(VERSION) + ["options.ini", "steam_api.dll"]


def salir(texto):
    sys.exit("\nERROR: " + texto)


def paso(texto):
    print(f"\n=== [{time.strftime('%H:%M')}] {texto}", flush=True)


def comprobar_juego(carpeta):
    for n in A_LA_VITA:
        if not os.path.isfile(os.path.join(carpeta, n)):
            salir(f"no esta {n} en {carpeta}")
    for n, esperado in VERSION.items():
        h = hashlib.sha256()
        with open(os.path.join(carpeta, n), "rb") as f:
            for trozo in iter(lambda: f.read(1 << 20), b""):
                h.update(trozo)
        if h.hexdigest() != esperado:
            salir(f"{n} no es de la version admitida (Steam, build 6640916). No se sigue.")
        print(f"  {n}: version correcta")


def wsl(orden, **kw):
    return subprocess.run(["wsl", "-e", "bash", "-c", orden], **kw)


def ruta_wsl(ruta):
    r = subprocess.run(["wsl", "-e", "wslpath", "-a", ruta.replace("\\", "/")], capture_output=True, text=True)
    if r.returncode:
        salir(f"WSL no ve la ruta {ruta}")
    return r.stdout.strip()


def comprobar_requisitos(vitagl):
    if not shutil.which("wsl"):
        salir("falta WSL (con Ubuntu)")
    if not os.path.isfile(MSYS_GCC):
        salir("falta MSYS2 con el gcc de 32 bits (pacman -S mingw-w64-i686-gcc)")
    orden = """
V=${VITASDK:-$HOME/vitasdk}; f=
for p in python3 objdump make bc sha256sum; do command -v $p >/dev/null || f="$f $p"; done
[ -x $V/bin/arm-vita-eabi-gcc ] || f="$f vitasdk"
for l in libmathneon.a libvitashark.a libSceShaccCgExt.a libtaihen_stub.a; do [ -f $V/arm-vita-eabi/lib/$l ] || f="$f $l"; done
[ -f %s/Makefile ] || f="$f fuentes-de-vitaGL"
echo "$f"
""" % vitagl
    r = wsl(orden, capture_output=True, text=True)
    if r.returncode or r.stdout.strip():
        salir("faltan en WSL: " + (r.stdout.strip() or r.stderr.strip()) + " (ver 'Compilar' en el README)")
    print("  requisitos: completos")


def main():
    ap = argparse.ArgumentParser(description="VPK personal de Fae Tactics desde tu copia de Steam.")
    ap.add_argument("juego", help="carpeta del juego en Steam")
    ap.add_argument("--imagenes")
    ap.add_argument("--procesos", type=int, default=4)
    ap.add_argument("--vitagl", default="$HOME/vitadeps/vitaGL")
    ap.add_argument("--trabajo", default="fae_personal")
    ap.add_argument("--comprobar", action="store_true")
    a = ap.parse_args()
    juego = os.path.abspath(a.juego)
    imagenes = os.path.abspath(a.imagenes) if a.imagenes else None
    os.chdir(REPO)

    paso("Version del juego")
    comprobar_juego(juego)
    paso("Requisitos")
    comprobar_requisitos(a.vitagl)
    if imagenes:
        for n in ("icono", "fondo", "logo", "arranque"):
            if not os.path.isfile(os.path.join(imagenes, n + ".png")):
                salir(f"falta {n}.png en {imagenes}")
        try:
            import PIL  # noqa: F401
        except ImportError:
            salir("para --imagenes hace falta Pillow (python -m pip install pillow)")
    if a.comprobar:
        print("\nTodo listo para compilar.")
        return

    paso("Tablas de Direct3D")
    if subprocess.run([sys.executable, "tools/vita_run/gen_com.py", "work/vita_com"]).returncode:
        salir("no se pudieron generar las tablas de Direct3D")
    if imagenes:
        paso("LiveArea con tus imagenes")
        if subprocess.run([sys.executable, "tools/livearea.py", imagenes]).returncode:
            salir("no se pudieron preparar las imagenes")

    repo, exe = shlex.quote(ruta_wsl(REPO)), shlex.quote(ruta_wsl(os.path.join(juego, "fae_tactics.exe")))
    # los guiones trabajan en $HOME/fae: se les da un HOME propio para no mezclarlo con otra compilacion
    entorno = f"""set -eo pipefail
export VITASDK=${{VITASDK:-$HOME/vitasdk}}; VG={a.vitagl}; export HOME=$HOME/{shlex.quote(a.trabajo)}; mkdir -p $HOME/fae; cd {repo}
"""
    pasos = [
        ("Desensamblar el ejecutable", f"bash tools/dis_all.sh {exe}"),
        ("Delimitar las funciones", "python3 tools/petable.py $HOME/fae/fae.exe $HOME/fae/gmltable.json\n"
                                    "mkdir -p work; cp $HOME/fae/gmltable.json work/gmltable.json\nbash tools/prep.sh"),
        ("Traducir y compilar (lo largo: mas de una hora la primera vez)",
         f"bash tools/build_all.sh {a.procesos}\n! grep -q ^FALLO $HOME/fae/build_all.log"),
        ("vitaGL privada", "[ -f $HOME/fae/vitaGL/libvitaGL.a ] || bash tools/vita_run/vitagl.sh $VG"),
        ("Enlazar y hacer el VPK", "bash tools/vita_run/build.sh\n"
                                   "mkdir -p build/personal; cp $HOME/fae/vita_run/FaeTacticsVita.vpk build/personal/"),
    ]
    t0 = time.time()
    for nombre, orden in pasos:
        paso(nombre)
        if wsl(entorno + orden).returncode:
            salir(f"fallo en el paso '{nombre}' (mira lo que salio encima)")

    vpk = os.path.join(REPO, "build", "personal", "FaeTacticsVita.vpk")
    arte = ("tus imagenes" if imagenes else
            "las imagenes que habia en work/livearea" if os.path.isfile("work/livearea/template.xml") else
            "las de ejemplo de VitaSDK (usa --imagenes para poner las tuyas)")
    print(f"""
=== Hecho en {int((time.time() - t0) / 60)} min: {vpk} ({os.path.getsize(vpk) / 2**20:.1f} MiB)
Lleva: el codigo del juego traducido desde TU copia, la capa de la Vita con los atajos de rendimiento del repositorio,
las letras libres del menu MODS y, en la LiveArea, {arte}.
No lleva datos del juego. No lo compartas: el codigo traducido es del juego.

En la Vita (hace falta libshacccg.suprx):
  1. Instala el VPK.
  2. Copia a ux0:data/faetactics/ estos archivos de la carpeta del juego: {", ".join(A_LA_VITA)}
  3. Deja al menos 200 MiB libres: el primer arranque prepara las texturas y los shaders.""")


if __name__ == "__main__":
    main()
