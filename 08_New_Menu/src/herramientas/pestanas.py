# © Angel — Pestañas de Opciones repartidas en todo el ancho: se rellenan con espacios
# (el motor ajusta cada pestaña a su texto). Medido con Inter 17 px.
import os, re, sys
from PIL import ImageFont
BASE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
F = ImageFont.truetype(os.path.expanduser("~/Proyectos/CryOfFearMod/lanzador/fuentes/inter/extras/ttf/Inter-Regular.ttf"), 17)
CLAVES = ["GameUI_Keyboard", "GameUI_Mouse", "GameUI_Audio", "GameUI_Video", "GameUI_Advanced"]
ANCHO = 205   # px por pestaña (5 pestañas en ~1100 px, con el margen de cada una)

def ancho(t): return F.getlength(t)

def rellenar(t):
    t = t.strip(); esp = ancho(" ")
    n = max(0, int((ANCHO - ancho(t)) / esp / 2))
    return " " * n + t + " " * n

for cod in os.listdir(os.path.join(BASE, "idiomas")):
    p = os.path.join(BASE, "idiomas", cod, "resource", "gameui_english.txt")
    s = open(p, encoding="utf-16").read()
    for k in CLAVES:
        m = re.search(r'("%s"\s+)"([^"]*)"' % k, s)
        if not m: continue
        s = s[:m.start()] + m.group(1) + '"' + rellenar(m.group(2)) + '"' + s[m.end():]
    open(p, "w", encoding="utf-16", newline="").write(s)
    print("ok", cod)
