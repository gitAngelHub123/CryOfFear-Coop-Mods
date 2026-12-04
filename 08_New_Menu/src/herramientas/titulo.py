# © Angel — Título "CRY OF FEAR" con distorsión (estelas, cortes, desfase de color), 800x100
import sys, os
import numpy as np
from PIL import Image, ImageDraw, ImageFont
sys.path.insert(0, os.path.dirname(__file__))
from botones import guardar_tga

INTER = os.path.expanduser("~/Proyectos/CryOfFearMod/lanzador/fuentes/inter/extras/ttf/Inter-Regular.ttf")
W, H, E = 800, 100, 3
rng = np.random.default_rng(13)

def texto_alfa(dx=0):
    img = Image.new("L", (W * E, H * E), 0)
    d = ImageDraw.Draw(img)
    f = ImageFont.truetype(INTER, 64 * E)
    t = "CRY OF FEAR"
    c = d.textbbox((0, 0), t, font=f)
    x = (W * E - (c[2] - c[0])) // 2 - c[0] + dx
    d.text((x, 10 * E - c[1]), t, font=f, fill=255)
    return np.asarray(img).astype(np.float32) / 255, (x + c[0], x + c[2], 10 * E + (c[3] - c[1]))

def estela(a, largo):
    # desenfoque solo horizontal (estela de movimiento)
    k = np.ones(largo, np.float32) / largo
    return np.apply_along_axis(lambda r: np.convolve(r, k, mode="same"), 1, a)

a, (x0, x1, yb) = texto_alfa()
# cortes: bandas horizontales desplazadas
cortado = a.copy()
for _ in range(4):
    y = rng.integers(0, yb); h = rng.integers(1 * E, 4 * E); s = rng.integers(-7 * E, 7 * E)
    cortado[y:y + h] = np.roll(a[y:y + h], s, axis=1)
# estelas fantasma
e1 = estela(a, 140 * E) * 0.9
e2 = np.roll(estela(a, 35 * E), 10 * E, axis=1) * 0.35
fantasma = np.clip(e1 + e2, 0, 1)
# desfase de color
rojo = np.roll(cortado, -E, axis=1) * 0.5; cian = np.roll(cortado, E, axis=1) * 0.5
R = np.clip(np.maximum(cortado * 236, rojo * 210) + fantasma * 150, 0, 255)
G = np.clip(cortado * 232 + fantasma * 150 + cian * 30, 0, 255)
B = np.clip(cortado * 222 + fantasma * 155 + cian * 60, 0, 255)
A = np.clip(np.maximum.reduce([cortado, rojo * 0.6, cian * 0.6, fantasma * 0.8]), 0, 1)
# líneas de barrido + grano
A *= (1 - 0.06 * ((np.arange(H * E) // E) % 3 == 0))[:, None]
A = np.clip(A * (1 + rng.normal(0, 0.05, A.shape)), 0, 1)
img = np.dstack([R, G, B, A * 255]).astype(np.uint8)
img = Image.fromarray(img, "RGBA")
# línea roja del ancho del título
d = ImageDraw.Draw(img)
yl = yb + 14 * E
d.rectangle((x0, yl, x1, yl + 3 * E - 1), fill=(190, 38, 38, 255))
img = img.resize((W, H), Image.LANCZOS)
guardar_tga(img, sys.argv[1]); img.save(sys.argv[1] + ".vista.png")
print("ok")
