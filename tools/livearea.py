"""Icono, LiveArea y pantalla de arranque a partir de las imagenes del usuario (no van a git).
Uso: python tools/livearea.py work/livearea_origen   (icono.png, fondo.png, logo.png con transparencia, arranque.png)
Deja todo en work/livearea, que tools/vita_run/build.sh mete en el VPK. Las PNG salen con paleta de 256 (guia LIVEAREA)."""
import os, sys
from PIL import Image

src, out = sys.argv[1], "work/livearea"
os.makedirs(out, exist_ok=True)


def load(n, mode="RGB"):
    return Image.open(os.path.join(src, n + ".png")).convert(mode)


def cover(im, w, h, fx=0.5):
    """llena w x h recortando lo que sobre; fx: que parte se conserva a lo ancho (1 = la derecha)"""
    k = max(w / im.width, h / im.height)
    im = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS)
    x, y = round((im.width - w) * fx), (im.height - h) // 2
    return im.crop((x, y, x + w, y + h))


def save(im, name):
    q = im.convert("RGB").quantize(256, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.FLOYDSTEINBERG)
    pal = q.getpalette()[:768]
    q.putpalette(pal + [0] * (768 - len(pal)))
    q.save(os.path.join(out, name), optimize=True)


save(cover(load("icono"), 128, 128), "icon0.png")
bg = cover(load("fondo"), 840, 500, 1.0)
save(bg, "bg.png")
# la puerta va en el centro: el logo sobre el trozo de cielo que tapa, para que parezca flotar
gate = bg.crop((280, 171, 560, 329))
logo = load("logo", "RGBA")
logo = logo.crop(logo.getbbox())
logo.thumbnail((264, 140), Image.LANCZOS)
gate.paste(logo, ((280 - logo.width) // 2, (158 - logo.height) // 2), logo)
save(gate, "startup.png")
save(cover(load("arranque"), 960, 544), "pic0.png")
open(os.path.join(out, "template.xml"), "w", encoding="utf-8", newline="\n").write(
    '<?xml version="1.0" encoding="utf-8"?>\n<livearea style="a1" format-ver="01.00" content-rev="2">\n'
    '  <livearea-background><image>bg.png</image></livearea-background>\n'
    '  <gate><startup-image>startup.png</startup-image></gate>\n</livearea>\n')
for n in ("icon0", "pic0", "bg", "startup"):
    im = Image.open(os.path.join(out, n + ".png"))
    print(n, im.size, im.mode, len(im.getpalette()) // 3)
