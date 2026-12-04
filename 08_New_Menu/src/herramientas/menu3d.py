# © Angel — Menú 3D v3: botones sueltos más anchos/separados (el juego separa según el alto
# de la imagen) y título nuevo (menu_logo.tga; el juego lo coloca en H/2 - 3*alto).
import sys, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter
sys.path.insert(0, os.path.dirname(__file__))
from botones import guardar_tga, INTER, espaciado, FUENTE

NOMBRES = {"newgame": "New Game", "loadgame": "Load Game", "customc": "Custom Campaign", "jserver": "Join Server",
           "hserver": "Host Server", "language": "Language", "unlockables": "Unlockables", "extras": "Extras",
           "options": "Options"}
W, H, CAJA = 360, 44, 34   # imagen y alto visible del botón

def boton(clave, encima, w=W, h=H, caja=CAJA, tam=15):
    esc = 4  # supermuestreo para bordes suaves
    img = Image.new("RGBA", (w * esc, h * esc), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    y0 = (h - caja) // 2
    r = (6 * esc, y0 * esc, (w - 6) * esc - 1, (y0 + caja) * esc - 1)
    if encima:
        d.rounded_rectangle(r, radius=3 * esc, fill=(168, 34, 34, 240))
    else:
        d.rounded_rectangle(r, radius=3 * esc, fill=(8, 8, 10, 165), outline=(255, 255, 255, 40), width=esc)
    img = img.resize((w, h), Image.LANCZOS)
    d = ImageDraw.Draw(img)
    f = ImageFont.truetype(INTER, tam)
    t = espaciado(NOMBRES[clave])
    c = d.textbbox((0, 0), t, font=f)
    d.text(((w - (c[2] - c[0])) // 2 - c[0], (h - (c[3] - c[1])) // 2 - c[1]), t, font=f,
           fill=(255, 255, 255, 255) if encima else (220, 216, 206, 255))
    return img

def titulo(w=640, h=80):
    esc = 3
    img = Image.new("RGBA", (w * esc, h * esc), (0, 0, 0, 0))
    f = ImageFont.truetype(FUENTE, 60 * esc)
    d = ImageDraw.Draw(img)
    t = "CRY OF FEAR"
    c = d.textbbox((0, 0), t, font=f)
    x = (w * esc - (c[2] - c[0])) // 2 - c[0]
    y = 2 * esc - c[1]
    sombra = Image.new("RGBA", img.size, (0, 0, 0, 0))
    ImageDraw.Draw(sombra).text((x + 2 * esc, y + 4 * esc), t, font=f, fill=(0, 0, 0, 230))
    img.alpha_composite(sombra.filter(ImageFilter.GaussianBlur(5 * esc)))
    d = ImageDraw.Draw(img)
    d.text((x, y), t, font=f, fill=(236, 232, 222, 255))
    yl = y + c[3] + 9 * esc
    cx = w * esc // 2
    d.rectangle((cx - 60 * esc, yl, cx + 60 * esc, yl + 3 * esc - 1), fill=(190, 38, 38, 255))
    return img.resize((w, h), Image.LANCZOS)

if __name__ == "__main__":
    dst = sys.argv[1]
    os.makedirs(os.path.join(dst, "menu"), exist_ok=True)
    for clave, nombre in [(k, k) for k in NOMBRES]:
        ext = ".tga" if False else ".TGA"
        guardar_tga(boton(clave, False), os.path.join(dst, "menu", clave + ".TGA"))
        guardar_tga(boton(clave, True), os.path.join(dst, "menu", clave + "_mo.TGA"))
    # Quit sigue oculto pero con el mismo alto (si no, cambia el espaciado de los demás)
    for n in ("quit.TGA", "quit_mo.TGA"):
        guardar_tga(Image.new("RGBA", (W, H), (0, 0, 0, 0)), os.path.join(dst, "menu", n))
    guardar_tga(titulo(), os.path.join(dst, "menu_logo.tga"))
    print("ok")
