# © Angel — Desbloqueos v2: fondo de la ciudad del menú, cuadrícula intacta, candado moderno
import sys, os
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageEnhance
sys.path.insert(0, os.path.dirname(__file__))
from botones import guardar_tga, INTER, espaciado

resp, dst, ciudad = sys.argv[1], sys.argv[2], sys.argv[3]
import os as _os
from textos import t as _t
IDIOMA = _os.environ.get("IDIOMA", "en")
ROJO = (190, 38, 38)
o = Image.open(os.path.join(resp, "unlockables/unlockables_menu.tga")).convert("RGB")
c = Image.open(ciudad).convert("RGB")
c = c.crop((c.width // 2 - 720, 0, c.width // 2 + 720, 1080)).resize((800, 600), Image.LANCZOS)
img = ImageEnhance.Brightness(c).enhance(0.55)
velo = Image.new("RGBA", (800, 600), (0, 0, 0, 0)); dv = ImageDraw.Draw(velo)
dv.rectangle((60, 40, 740, 580), fill=(6, 6, 8, 150))
img = Image.alpha_composite(img.convert("RGBA"), velo.filter(ImageFilter.GaussianBlur(30)))
# Bordes fundidos a negro puro: el mapa de desbloqueos es negro, así no se nota el recuadro
m = Image.new("L", (800, 600), 0); ImageDraw.Draw(m).rounded_rectangle((70, 50, 730, 550), radius=60, fill=255)
m = m.filter(ImageFilter.GaussianBlur(45))
img = Image.composite(img.convert("RGB"), Image.new("RGB", (800, 600), (0, 0, 0)), m).convert("RGBA")
img.paste(o.crop((84, 138, 717, 410)), (84, 138))
d = ImageDraw.Draw(img)
d.rectangle((84, 138, 716, 409), outline=(70, 68, 64))
f = ImageFont.truetype(INTER, 24); t = espaciado(_t("unlockables", IDIOMA))
b = d.textbbox((0, 0), t, font=f); d.text(((800 - (b[2] - b[0])) // 2 - b[0], 70), t, font=f, fill=(245, 242, 235))
d.rectangle((370, 110, 430, 112), fill=ROJO)
d.rectangle((126, 428, 675, 475), fill=(4, 4, 5), outline=(48, 47, 44))
# Main Menu: texto con línea roja (como el resto del menú)
f2 = ImageFont.truetype(INTER, 15); t2 = espaciado(_t("mainmenu", IDIOMA))
b = d.textbbox((0, 0), t2, font=f2); x = (800 - (b[2] - b[0])) // 2 - b[0]
d.text((x, 522), t2, font=f2, fill=(255, 255, 255)); d.rectangle((x, 546, x + b[2] - b[0], 547), fill=ROJO)
os.makedirs(os.path.join(dst, "unlockables"), exist_ok=True)
guardar_tga(img.convert("RGB"), os.path.join(dst, "unlockables/unlockables_menu.tga"))
0 and img.convert("RGB").save("/tmp/claude-1000/-home-angel/44069a54-e542-4891-b3f9-9c2efd479b3a/scratchpad/desb.png")

# Cuadro bloqueado 90x90: oscuro con candado fino
E_ = 4; L = Image.new("RGBA", (90 * E_, 90 * E_), (10, 10, 12, 255)); d = ImageDraw.Draw(L)
cx, cy = 45 * E_, 50 * E_
d.rounded_rectangle((cx - 13 * E_, cy - 4 * E_, cx + 13 * E_, cy + 16 * E_), radius=2 * E_, outline=(120, 116, 108), width=2 * E_)
d.arc((cx - 9 * E_, cy - 20 * E_, cx + 9 * E_, cy - 2 * E_), 180, 360, fill=(120, 116, 108), width=2 * E_)
d.line((cx - 9 * E_, cy - 11 * E_, cx - 9 * E_, cy - 4 * E_), fill=(120, 116, 108), width=2 * E_)
d.line((cx + 9 * E_ - 1, cy - 11 * E_, cx + 9 * E_ - 1, cy - 4 * E_), fill=(120, 116, 108), width=2 * E_)
d.ellipse((cx - 2 * E_, cy + 3 * E_, cx + 2 * E_, cy + 7 * E_), fill=ROJO)
L = L.resize((90, 90), Image.LANCZOS)
ImageDraw.Draw(L).rectangle((0, 0, 89, 89), outline=(52, 51, 48))
guardar_tga(L, os.path.join(dst, "unlockables/unlockables_locked.tga"))
print("ok")
