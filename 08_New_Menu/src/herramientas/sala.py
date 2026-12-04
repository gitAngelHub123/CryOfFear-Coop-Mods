# © Angel — Sala cooperativa v2: ciudad de fondo fundida a negro, tarjetas redondeadas
# (fotos y barras de nombre en la posición exacta del original: el juego escribe ahí)
import sys, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageEnhance
sys.path.insert(0, os.path.dirname(__file__))
from botones import guardar_tga, INTER, espaciado
from textos import t as _t
IDIOMA = os.environ.get("IDIOMA", "en")
BASE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

o = Image.open(sys.argv[1]).convert("RGB")
c = Image.open(os.path.join(BASE, "nuevo", "ciudad_limpia.png")).convert("RGB")
c = c.crop((c.width // 2 - 720, 0, c.width // 2 + 720, 1080)).resize((800, 600), Image.LANCZOS)
img = ImageEnhance.Brightness(c).enhance(0.5)
m = Image.new("L", (800, 600), 0); ImageDraw.Draw(m).rounded_rectangle((60, 40, 740, 560), radius=60, fill=255)
img = Image.composite(img, Image.new("RGB", (800, 600)), m.filter(ImageFilter.GaussianBlur(45))).convert("RGBA")
ROJO = (190, 38, 38)
fotos = [(196, 160, 292, 256), (510, 160, 606, 256), (196, 343, 292, 439), (510, 343, 606, 439)]
barras = [(116, 257, 372, 290), (430, 257, 685, 290), (116, 440, 372, 472), (430, 440, 685, 472)]
E = 3
capa = Image.new("RGBA", (800 * E, 600 * E), (0, 0, 0, 0)); d = ImageDraw.Draw(capa)
for f, b in zip(fotos, barras):
    tj = (b[0] - 14, f[1] - 24, b[2] + 14, b[3] + 12)
    d.rounded_rectangle([v * E for v in (tj[0], tj[1] + 4, tj[2], tj[3] + 4)], radius=8 * E, fill=(0, 0, 0, 140))
capa = capa.filter(ImageFilter.GaussianBlur(6 * E)); d = ImageDraw.Draw(capa)
for f, b in zip(fotos, barras):
    tj = (b[0] - 14, f[1] - 24, b[2] + 14, b[3] + 12)
    d.rounded_rectangle([v * E for v in tj], radius=8 * E, fill=(14, 14, 17, 225), outline=(255, 255, 255, 28), width=E)
    d.rounded_rectangle([tj[0] * E, (tj[1] + 10) * E, (tj[0] + 3) * E, (tj[3] - 10) * E], radius=E, fill=ROJO + (255,))
img.alpha_composite(capa.resize((800, 600), Image.LANCZOS))
d = ImageDraw.Draw(img)
fn = ImageFont.truetype(INTER, 11)
for k, (f, b) in enumerate(zip(fotos, barras)):
    tj = (b[0] - 14, f[1] - 24)
    d.text((tj[0] + 16, tj[1] + 7), espaciado(f"{_t('player', IDIOMA)} {k + 1}"), font=fn, fill=(160, 156, 146))
    img.paste(o.crop(f), f[:2])
    d.rectangle(f, outline=(80, 78, 74))
    d.rectangle(b, fill=(6, 6, 7), outline=(44, 43, 41))
ft = ImageFont.truetype(INTER, 24)
s = espaciado(_t("lobby", IDIOMA)); cb = d.textbbox((0, 0), s, font=ft)
d.text(((800 - (cb[2] - cb[0])) // 2 - cb[0], 62), s, font=ft, fill=(245, 242, 235))
d.rectangle((370, 102, 430, 104), fill=ROJO)
guardar_tga(img.convert("RGB"), sys.argv[2])
print("ok")
