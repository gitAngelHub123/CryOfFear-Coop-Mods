# © Angel — Menú 3D como panel continuo: cada botón es una franja de la misma tarjeta
import sys, os
from PIL import Image, ImageDraw, ImageFont
sys.path.insert(0, os.path.dirname(__file__))
from botones import guardar_tga, INTER, espaciado

ORDEN = ["newgame", "loadgame", "customc", "jserver", "hserver", "language", "unlockables", "extras", "options"]
NOMBRES = {"newgame": "New Game", "loadgame": "Load Game", "customc": "Custom Campaign", "jserver": "Join Server",
           "hserver": "Host Server", "language": "Language", "unlockables": "Unlockables", "extras": "Extras",
           "options": "Options", "cancel": "Cancel"}

def franja(clave, w, h, encima):
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    i = ORDEN.index(clave) if clave in ORDEN else -1
    primero, ultimo = i == 0, i == len(ORDEN) - 1
    d.rectangle((0, 0, w - 1, h - 1), fill=(168, 34, 34, 235) if encima else (10, 10, 12, 175))
    borde = (255, 255, 255, 38)
    d.line((0, 0, 0, h - 1), fill=borde); d.line((w - 1, 0, w - 1, h - 1), fill=borde)
    if primero or i < 0: d.line((0, 0, w - 1, 0), fill=borde)
    if ultimo or i < 0: d.line((0, h - 1, w - 1, h - 1), fill=borde)
    if not ultimo and i >= 0 and not encima:
        d.line((18, h - 1, w - 19, h - 1), fill=(255, 255, 255, 14))
    f = ImageFont.truetype(INTER, 14)
    fn = ImageFont.truetype(INTER, 11)
    t = espaciado(NOMBRES[clave])
    c = d.textbbox((0, 0), t, font=f)
    y = (h - (c[3] - c[1])) // 2 - c[1]
    if i >= 0:
        n = f"{i + 1:02d}"
        cn = d.textbbox((0, 0), n, font=fn)
        d.text((20, (h - (cn[3] - cn[1])) // 2 - cn[1]), n, font=fn, fill=(255, 255, 255, 200) if encima else (168, 34, 34, 255))
        d.text((54, y), t, font=f, fill=(255, 255, 255, 255) if encima else (215, 211, 201, 255))
        if encima:
            d.text((w - 30, y - 1), "›", font=ImageFont.truetype(INTER, 18), fill=(255, 255, 255, 230))
    else:
        d.text(((w - (c[2] - c[0])) // 2 - c[0], y), t, font=f, fill=(255, 255, 255, 255) if encima else (215, 211, 201, 255))
    return img

if __name__ == "__main__":
    org, dst = sys.argv[1], sys.argv[2]
    for nombre in os.listdir(org):
        base = os.path.splitext(nombre)[0]; mo = base.endswith("_mo"); clave = base[:-3] if mo else base
        if clave not in NOMBRES: continue
        w, h = Image.open(os.path.join(org, nombre)).size
        guardar_tga(franja(clave, w, h, mo), os.path.join(dst, nombre))
