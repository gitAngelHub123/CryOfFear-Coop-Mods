# © Angel — Botones del menú 3D sin recuadro, con la misma distorsión del título
import sys, os
import numpy as np
from PIL import Image, ImageDraw, ImageFont
sys.path.insert(0, os.path.dirname(__file__))
from botones import guardar_tga

INTER = os.path.expanduser("~/Proyectos/CryOfFearMod/lanzador/fuentes/inter/extras/ttf/Inter-Regular.ttf")
import os as _os
from textos import t as _t
IDIOMA = _os.environ.get("IDIOMA", "en")
NOMBRES = {k: _t(k, IDIOMA).upper() for k in ("newgame", "loadgame", "customc", "jserver", "hserver", "language", "unlockables", "extras", "options")}
W, H, E = 360, 50, 3

def estela(a, largo):
    k = np.ones(largo, np.float32) / largo
    return np.apply_along_axis(lambda r: np.convolve(r, k, mode="same"), 1, a)

def boton(texto, encima, semilla):
    rng = np.random.default_rng(semilla + (100 if encima else 0))
    img = Image.new("L", (W * E, H * E), 0)
    d = ImageDraw.Draw(img)
    f = ImageFont.truetype(INTER, 22 * E)
    c = d.textbbox((0, 0), texto, font=f)
    x = (W * E - (c[2] - c[0])) // 2 - c[0]
    y = (H * E - (c[3] - c[1])) // 2 - c[1] - 2 * E
    d.text((x, y), texto, font=f, fill=255)
    if not encima:   # normal: texto limpio con sombra suave
        from PIL import ImageFilter
        out = Image.new("RGBA", img.size, (0, 0, 0, 0))
        sombra = Image.new("RGBA", img.size, (0, 0, 0, 0))
        sombra.putalpha(img.filter(ImageFilter.GaussianBlur(3 * E)).point(lambda v: v * 0.8))
        out.alpha_composite(sombra)
        capa = Image.new("RGBA", img.size, (222, 218, 208, 0)); capa.putalpha(img)
        out.alpha_composite(capa)
        return out.resize((W, H), Image.LANCZOS)
    from PIL import ImageFilter
    img = img.filter(ImageFilter.GaussianBlur(1.1 * E))   # encima: borroso + distorsión
    a = np.asarray(img).astype(np.float32) / 255
    a = np.clip(a * 1.7, 0, 1)
    top, bot = y + c[1], y + c[3]
    cortado = a.copy()
    for _ in range(3 if encima else 2):
        yy = rng.integers(top, bot); h = rng.integers(E, 3 * E); s = rng.integers(-5 * E, 5 * E) * (2 if encima else 1)
        cortado[yy:yy + h] = np.roll(a[yy:yy + h], s, axis=1)
    fantasma = np.clip(estela(a, (160 if encima else 90) * E) * (2.2 if encima else 1.3), 0, 1)
    rojo = np.roll(cortado, -E * (2 if encima else 1), axis=1) * 0.6
    cian = np.roll(cortado, E, axis=1) * 0.4
    if encima:   # texto blanco con resplandor rojo
        R = np.clip(cortado * 255 + rojo * 255 + fantasma * 230, 0, 255)
        G = np.clip(cortado * 235 + fantasma * 30, 0, 255)
        B = np.clip(cortado * 230 + cian * 30 + fantasma * 30, 0, 255)
    else:        # hueso apagado
        R = np.clip(cortado * 205 + rojo * 140 + fantasma * 150, 0, 255)
        G = np.clip(cortado * 200 + fantasma * 150 + cian * 20, 0, 255)
        B = np.clip(cortado * 190 + fantasma * 155 + cian * 50, 0, 255)
    A = np.clip(np.maximum.reduce([cortado, rojo * 0.7, cian * 0.6, fantasma * (0.9 if encima else 0.6)]), 0, 1)
    A *= (1 - 0.06 * ((np.arange(H * E) // E) % 3 == 0))[:, None]
    A = np.clip(A * (1 + rng.normal(0, 0.05, A.shape)), 0, 1)
    out = Image.fromarray(np.dstack([R, G, B, A * 255]).astype(np.uint8), "RGBA")
    if encima:   # línea roja bajo el texto, del ancho de la palabra
        d = ImageDraw.Draw(out)
        d.rectangle((x + c[0], bot + 4 * E, x + c[2], bot + 6 * E - 1), fill=(190, 38, 38, 255))
    return out.resize((W, H), Image.LANCZOS)

if __name__ == "__main__":
    dst = sys.argv[1]
    for k, (clave, t) in enumerate(NOMBRES.items()):
        guardar_tga(boton(t, False, k), os.path.join(dst, clave + ".TGA"))
        guardar_tga(boton(t, True, k), os.path.join(dst, clave + "_mo.TGA"))
    print("ok")
