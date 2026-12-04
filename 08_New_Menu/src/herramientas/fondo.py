# © Angel — Fondo moderno 1920x1080 del menú 2D, a partir del fondo instalado del juego
import sys, os
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageEnhance
sys.path.insert(0, os.path.expanduser("~/Proyectos/MortuaryRealista/herramientas"))
sys.path.insert(0, os.path.dirname(__file__))
from escalador import Escalador
from botones import guardar_tga

juego, salida = sys.argv[1], sys.argv[2]
FUENTES = os.path.expanduser("~/Proyectos/CryOfFearMod/lanzador/fuentes")
bg = os.path.join(juego, "resource", "background")
resp = os.path.expanduser("~/Proyectos/CryOfFearMod/menus/respaldo/resource/background")

def mosaico(f, l):
    p = os.path.join(resp, f"1024_{f}_{l}_loaded.tga")
    return Image.open(p if os.path.exists(p) else os.path.join(bg, f"1024_{f}_{l}_loaded.tga")).convert("RGB")

ciudad = Image.new("RGB", (1024, 768))
for f in range(1, 4):
    for k, l in enumerate("abcd"):
        ciudad.paste(mosaico(f, l), (k * 256, (f - 1) * 256))

# Escalado IA x4 -> recorte 16:9 -> 1920x1080
esc = Escalador(os.path.expanduser("~/Proyectos/MortuaryRealista/herramientas/modelos_pt/4x-UltraSharp.safetensors"))
grande = Image.fromarray(esc.escalar_rgb(np.asarray(ciudad), envolvente=False))
W, H = grande.size
alto = int(W * 9 / 16)
y0 = int((H - alto) * 0.55)
img = grande.crop((0, y0, W, y0 + alto)).resize((1920, 1080), Image.LANCZOS)

# Gradación: frío y desaturado, contraste suave, luces de la ciudad conservadas
a = np.asarray(img).astype(np.float32) / 255
lum = a @ np.array([0.299, 0.587, 0.114], np.float32)
a = a * 0.45 + lum[..., None] * 0.55
a = a * np.array([0.92, 1.0, 1.10], np.float32)
a = np.clip((a - 0.015) * 2.3, 0, 1) ** 0.95
h, w = a.shape[:2]
xs = np.linspace(0, 1, w)[None, :]; ys = np.linspace(0, 1, h)[:, None]
# panel oscuro a la izquierda (donde va el menú) + viñeta
izq = np.clip(1 - (xs - 0.18) / 0.42, 0, 1) ** 1.6
vin = np.clip(1 - ((xs - 0.6) ** 2 * 1.1 + (ys - 0.45) ** 2 * 1.6), 0, 1) ** 0.8
abajo = np.clip((ys - 0.55) / 0.45, 0, 1) ** 1.5
osc = (1 - 0.8 * izq) * (0.55 + 0.45 * vin) * (1 - 0.45 * abajo)
a = a * osc[..., None]
# grano fino
rng = np.random.default_rng(3)
a = np.clip(a + rng.normal(0, 0.012, a.shape[:2])[..., None], 0, 1)
img = Image.fromarray((a * 255).astype(np.uint8))

img.save(os.path.join(salida, "ciudad_limpia.png"))

# Título y acento
d = ImageDraw.Draw(img)
f1 = ImageFont.truetype(os.path.join(FUENTES, "SpecialElite-Regular.ttf"), 112)
f2 = ImageFont.truetype(os.path.join(FUENTES, "inter/extras/ttf/Inter-Medium.ttf"), 26)
x, y = 120, 150
sombra = Image.new("RGBA", img.size, (0, 0, 0, 0))
ImageDraw.Draw(sombra).text((x + 3, y + 5), "CRY OF FEAR", font=f1, fill=(0, 0, 0, 220))
img = Image.alpha_composite(img.convert("RGBA"), sombra.filter(ImageFilter.GaussianBlur(8)))
d = ImageDraw.Draw(img)
d.text((x, y), "CRY OF FEAR", font=f1, fill=(232, 228, 218))
c = d.textbbox((x, y), "CRY OF FEAR", font=f1)
d.rectangle((x + 4, c[3] + 26, x + 164, c[3] + 30), fill=(168, 34, 34))
txt = "S  U  R  V  I  V  A  L     H  O  R  R  O  R"
d.text((x + 186, c[3] + 14), txt, font=f2, fill=(150, 146, 136))
img = img.convert("RGB")
img.save(os.path.join(salida, "fondo_vista.png"))

# Mosaicos 256 para BackgroundLayout (8x5 = 2048x1280; lo que sobra queda fuera)
lienzo = Image.new("RGB", (2048, 1280), (0, 0, 0)); lienzo.paste(img, (0, 0))
dst = os.path.join(salida, "resource", "background"); os.makedirs(dst, exist_ok=True)
lineas = ["resolution\t1920\t1080", ""]
for f in range(5):
    for k in range(8):
        n = f"cof2_{f + 1}_{k + 1}.tga"
        guardar_tga(lienzo.crop((k * 256, f * 256, k * 256 + 256, f * 256 + 256)), os.path.join(dst, n))
        lineas.append(f"resource/background/{n}\t\tscaled\t\t{k * 256}\t{f * 256}")
    lineas.append("")
open(os.path.join(salida, "resource", "BackgroundLayout.txt"), "w", newline="\r\n").write("\n".join(lineas))
print("ok")
