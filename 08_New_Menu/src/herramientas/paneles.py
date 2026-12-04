# © Angel — Rehace los paneles con imagen (partidas, idioma, desbloqueos) manteniendo
# exactamente las zonas que usa el juego (casillas, banderas, cuadrícula, botones).
import sys, os, random
from PIL import Image, ImageDraw, ImageFont, ImageFilter
sys.path.insert(0, os.path.dirname(__file__))
from botones import guardar_tga, FUENTE, HUESO, ROJO, INTER, espaciado

import os as _os
from textos import t as _t
IDIOMA = _os.environ.get("IDIOMA", "en")
random.seed(7)

def fondo(w, h):
    img = Image.new("RGB", (w, h), (14, 14, 16))
    ruido = Image.effect_noise((w, h), 10).convert("RGB")
    img = Image.blend(img, ruido, 0.06)
    # viñeta
    v = Image.new("L", (w, h), 0)
    ImageDraw.Draw(v).ellipse((-w * 0.2, -h * 0.25, w * 1.2, h * 1.25), fill=255)
    v = v.filter(ImageFilter.GaussianBlur(min(w, h) // 6))
    img = Image.composite(img, Image.new("RGB", (w, h), (5, 5, 6)), v)
    d = ImageDraw.Draw(img)
    d.rectangle((0, 0, w - 1, h - 1), outline=(58, 56, 52))
    d.rectangle((3, 3, w - 4, h - 4), outline=(30, 29, 27))
    return img

def titulo(img, texto, y, tam):
    d = ImageDraw.Draw(img)
    f = ImageFont.truetype(INTER, max(18, tam // 2))
    t = espaciado(texto)
    c = d.textbbox((0, 0), t, font=f)
    x = (img.width - (c[2] - c[0])) // 2 - c[0]
    d.text((x, y + 10), t, font=f, fill=(245, 242, 235))
    cx = img.width // 2
    d.rectangle((cx - 24, y + 10 + c[3] + 12, cx + 24, y + 10 + c[3] + 14), fill=ROJO)

def casilla(img, caja):
    d = ImageDraw.Draw(img)
    x0, y0, x1, y1 = caja
    d.rectangle(caja, fill=(0, 0, 0), outline=(70, 67, 62))
    d.line((x0 + 1, y1 - 1, x1 - 1, y1 - 1), fill=(30, 29, 27))

def boton(img, caja, texto, tam=22):
    d = ImageDraw.Draw(img)
    d.rectangle(caja, fill=ROJO)
    f = ImageFont.truetype(INTER, 15)
    t = espaciado(texto)
    c = d.textbbox((0, 0), t, font=f)
    x = (caja[0] + caja[2] - (c[2] - c[0])) // 2 - c[0]
    y = (caja[1] + caja[3] - (c[3] - c[1])) // 2 - c[1]
    d.text((x, y), t, font=f, fill=(255, 255, 255))

def etiqueta(img, xy, texto, tam=20, color=(120, 116, 108)):
    ImageDraw.Draw(img).text((xy[0] + 8, xy[1] + 3), texto, font=ImageFont.truetype(INTER, tam), fill=color)

def copiar(img, orig, caja):
    img.paste(orig.crop(caja), caja[:2])

def partidas(o):
    img = fondo(640, 480)
    titulo(img, _t("saved", IDIOMA), 34, 44)
    for k, y in enumerate((150, 186, 222, 258, 294)):
        casilla(img, (90, y + 1, 551, y + 34))
        etiqueta(img, (52, y + 4), f"0{k + 1}")
    boton(img, (240, 398, 400, 442), _t("cancel", IDIOMA))
    return img

def bandera(cod, w, h):
    E = 4; W, H = w * E, h * E
    img = Image.new("RGB", (W, H)); d = ImageDraw.Draw(img)
    def hz(cols):
        for i, c in enumerate(cols): d.rectangle((0, H * i // len(cols), W, H * (i + 1) // len(cols)), fill=c)
    def vt(cols):
        for i, c in enumerate(cols): d.rectangle((W * i // len(cols), 0, W * (i + 1) // len(cols), H), fill=c)
    def cruz(fondo, c1, c2=None):
        d.rectangle((0, 0, W, H), fill=fondo); x = int(W * 0.36); g = H // 5
        if c2:
            d.rectangle((x - g // 2 - g // 3, 0, x + g // 2 + g // 3, H), fill=c1); d.rectangle((0, H // 2 - g // 2 - g // 3, W, H // 2 + g // 2 + g // 3), fill=c1)
            d.rectangle((x - g // 2, 0, x + g // 2, H), fill=c2); d.rectangle((0, H // 2 - g // 2, W, H // 2 + g // 2), fill=c2)
        else:
            d.rectangle((x - g // 2, 0, x + g // 2, H), fill=c1); d.rectangle((0, H // 2 - g // 2, W, H // 2 + g // 2), fill=c1)
    if cod == "en":
        d.rectangle((0, 0, W, H), fill=(1, 33, 105)); t = H // 6
        for a, b in (((0, 0), (W, H)), ((W, 0), (0, H))):
            d.line(a + b, fill=(255, 255, 255), width=t); d.line(a + b, fill=(200, 16, 46), width=t // 3)
        d.rectangle((W // 2 - t, 0, W // 2 + t, H), fill=(255, 255, 255)); d.rectangle((0, H // 2 - t, W, H // 2 + t), fill=(255, 255, 255))
        d.rectangle((W // 2 - t * 3 // 5, 0, W // 2 + t * 3 // 5, H), fill=(200, 16, 46)); d.rectangle((0, H // 2 - t * 3 // 5, W, H // 2 + t * 3 // 5), fill=(200, 16, 46))
    elif cod == "sv": cruz((0, 106, 167), (254, 204, 0))
    elif cod == "no": cruz((186, 12, 47), (255, 255, 255), (0, 32, 91))
    elif cod == "nl": hz([(174, 28, 40), (255, 255, 255), (33, 70, 139)])
    elif cod == "fr": vt([(0, 35, 149), (255, 255, 255), (237, 41, 57)])
    elif cod == "de": hz([(0, 0, 0), (221, 0, 0), (255, 206, 0)])
    elif cod == "es":
        d.rectangle((0, 0, W, H), fill=(170, 21, 27)); d.rectangle((0, H // 4, W, H * 3 // 4), fill=(241, 191, 0))
    else:
        d.rectangle((0, 0, W, H), fill=(16, 16, 18))
    img = img.resize((w, h), Image.LANCZOS)
    return img

NOMBRES_IDIOMA = [("en", "ENGLISH"), ("sv", "SVENSKA"), ("no", "NORSK"), ("nl", "NEDERLANDS"), ("fr", "FRANÇAIS"),
                  ("de", "DEUTSCH"), ("es", "ESPAÑOL"), ("", ""), ("", "")]

def idioma(o):
    E = 4; W, H = 640 * E, 480 * E
    img = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    # vidrio oscuro con esquinas redondeadas
    capa = Image.new("RGBA", (W, H), (0, 0, 0, 0)); dc = ImageDraw.Draw(capa)
    dc.rounded_rectangle((6 * E, 6 * E, W - 6 * E, H - 6 * E), radius=10 * E, fill=(8, 8, 10, 205), outline=(255, 255, 255, 30), width=E)
    img.alpha_composite(capa)
    xs, ys = (82, 240, 398, 556), (62, 180, 298, 416)
    f = ImageFont.truetype(INTER, 13 * E)
    for k, (cod, nom) in enumerate(NOMBRES_IDIOMA):
        x0, y0 = xs[k % 3] * E, ys[k // 3] * E; x1, y1 = xs[k % 3 + 1] * E, ys[k // 3 + 1] * E
        cel = (x0 + 6 * E, y0 + 6 * E, x1 - 6 * E, y1 - 6 * E)
        bw, bh = cel[2] - cel[0], cel[3] - cel[1]
        mascara = Image.new("L", (bw, bh), 0); ImageDraw.Draw(mascara).rounded_rectangle((0, 0, bw - 1, bh - 1), radius=6 * E, fill=255)
        if not cod:
            vacia = Image.new("RGBA", (bw, bh), (255, 255, 255, 10)); img.paste(vacia, cel[:2], mascara); continue
        # sombra
        sombra = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        ImageDraw.Draw(sombra).rounded_rectangle((cel[0], cel[1] + 4 * E, cel[2], cel[3] + 4 * E), radius=6 * E, fill=(0, 0, 0, 160))
        img.alpha_composite(sombra.filter(ImageFilter.GaussianBlur(5 * E)))
        band = bandera(cod, bw // E, bh // E).resize((bw, bh), Image.LANCZOS).convert("RGBA")
        # brillo diagonal suave + oscurecido abajo para el nombre
        luz = Image.new("RGBA", (bw, bh), (0, 0, 0, 0)); dl = ImageDraw.Draw(luz)
        for yy in range(bh):
            a_ = int(38 * max(0, 1 - yy / (bh * 0.55)))
            dl.line((0, yy, bw, yy), fill=(255, 255, 255, a_))
        for yy in range(int(bh * 0.55) + 1, bh):
            a_ = int(200 * ((yy - bh * 0.55) / (bh * 0.45)) ** 1.4)
            dl.line((0, yy, bw, yy), fill=(4, 4, 6, a_))
        band.alpha_composite(luz)
        ImageDraw.Draw(band).rounded_rectangle((0, 0, bw - 1, bh - 1), radius=6 * E, outline=(255, 255, 255, 60), width=E)
        img.paste(band, cel[:2], mascara)
        d = ImageDraw.Draw(img)
        s_ = espaciado(nom); c = d.textbbox((0, 0), s_, font=f)
        d.text((cel[0] + (bw - (c[2] - c[0])) // 2 - c[0], cel[3] - 22 * E - c[1]), s_, font=f, fill=(250, 248, 242, 255))
    img = img.resize((640, 480), Image.LANCZOS)
    d = ImageDraw.Draw(img)
    ft = ImageFont.truetype(INTER, 20); t_ = espaciado(_t("langtitle", IDIOMA)); c = d.textbbox((0, 0), t_, font=ft)
    d.text(((640 - (c[2] - c[0])) // 2 - c[0], 22), t_, font=ft, fill=(250, 248, 242, 255))
    d.rectangle((296, 52, 344, 54), fill=(190, 38, 38, 255))
    f2 = ImageFont.truetype(INTER, 13); n = _t("langnote", IDIOMA); c = d.textbbox((0, 0), n, font=f2)
    d.text(((640 - (c[2] - c[0])) // 2, 440), n, font=f2, fill=(160, 156, 146, 255))
    return img

def desbloqueos(o):
    img = fondo(800, 600)
    copiar(img, o, (84, 138, 717, 410))         # cuadrícula de objetos
    titulo(img, "Unlockables", 48, 46)
    casilla(img, (126, 428, 675, 475))
    boton(img, (304, 502, 497, 558), "Main Menu", 26)
    return img

if __name__ == "__main__":
    org, dst = sys.argv[1], sys.argv[2]          # gfx/vgui original y de salida
    for nombre, fn in (("save_load.tga", partidas), ("language_settings.tga", idioma)):
        o = Image.open(os.path.join(org, nombre)).convert("RGB")
        r = fn(o)
        assert r.size == o.size
        os.makedirs(os.path.dirname(os.path.join(dst, nombre)) or dst, exist_ok=True)
        guardar_tga(r, os.path.join(dst, nombre))
        r.save(os.path.join(dst, os.path.basename(nombre) + ".vista.png"))
        print("ok", nombre)
