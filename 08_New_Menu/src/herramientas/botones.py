# © Angel — Genera los botones del menú 3D de Cry of Fear con el estilo nuevo
import sys, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter

FUENTE = os.path.expanduser("~/Proyectos/CryOfFearMod/lanzador/fuentes/SpecialElite-Regular.ttf")
HUESO, BRILLO, ROJO = (190, 186, 176), (255, 255, 255), (168, 34, 34)
INTER = os.path.expanduser("~/Proyectos/CryOfFearMod/lanzador/fuentes/inter/extras/ttf/Inter-SemiBold.ttf")

def espaciado(t):
    return "\u200a".join(t.upper())

def guardar_tga(img, ruta):
    # Igual que los originales: tipo 2 sin compresión, 32 bits, origen abajo-izquierda
    img = img.convert("RGBA")
    w, h = img.size
    cab = bytes([0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, w & 255, w >> 8, h & 255, h >> 8, 32, 8])
    r, g, b, a = img.transpose(Image.FLIP_TOP_BOTTOM).split()
    datos = Image.merge("RGBA", (b, g, r, a)).tobytes()
    with open(ruta, "wb") as f:
        f.write(cab + datos)

def texto(etiqueta, w, h, encima, tam=17, alinear="centro", x0=0):
    img = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    f = ImageFont.truetype(INTER, tam)
    t = espaciado(etiqueta)
    d = ImageDraw.Draw(img)
    caja = d.textbbox((0, 0), t, font=f)
    tw, th = caja[2] - caja[0], caja[3] - caja[1]
    x = (w - tw) // 2 - caja[0] if alinear == "centro" else x0
    y = (h - th) // 2 - caja[1]
    if encima:  # franja suave detrás + barra roja a la izquierda
        franja = Image.new("RGBA", (w, h), (0, 0, 0, 0))
        fd = ImageDraw.Draw(franja)
        for i in range(w):
            al = int(110 * max(0, 1 - abs(i - w / 2) / (w / 2)) ** 0.7)
            fd.line((i, 4, i, h - 5), fill=(168, 34, 34, al))
        img.alpha_composite(franja)
        d = ImageDraw.Draw(img)
        d.rectangle((x - 16, 9, x - 13, h - 10), fill=(220, 50, 50, 255))
    sombra = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    ImageDraw.Draw(sombra).text((x, y + 1), t, font=f, fill=(0, 0, 0, 220))
    img.alpha_composite(sombra.filter(ImageFilter.GaussianBlur(2)))
    ImageDraw.Draw(img).text((x, y), t, font=f, fill=BRILLO if encima else HUESO)
    return img

BOTONES = {
    "newgame": "New Game", "loadgame": "Load Game", "customc": "Custom Campaign",
    "jserver": "Join Server", "hserver": "Host Server", "language": "Language",
    "unlockables": "Unlockables", "extras": "Extras", "options": "Options", "quit": "Quit",
    "cancel": "Cancel",
}

if __name__ == "__main__":
    origen, destino = sys.argv[1], sys.argv[2]   # carpeta gfx/vgui/menu original y de salida
    os.makedirs(destino, exist_ok=True)
    for nombre in os.listdir(origen):
        base, ext = os.path.splitext(nombre)
        mo = base.endswith("_mo")
        clave = base[:-3] if mo else base
        if clave not in BOTONES:
            continue
        w, h = Image.open(os.path.join(origen, nombre)).size
        guardar_tga(texto(BOTONES[clave], w, h, mo), os.path.join(destino, nombre))
        print("ok", nombre)
