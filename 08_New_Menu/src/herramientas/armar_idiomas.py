# © Angel — Arma un paquete de menú por idioma en ../idiomas/<código>/ (rutas relativas a cryoffear/)
import os, sys, re, shutil, subprocess
from PIL import Image, ImageDraw, ImageFont
AQUI = os.path.dirname(os.path.abspath(__file__)); BASE = os.path.dirname(AQUI)
sys.path.insert(0, AQUI)
from textos import IDIOMAS, t
from botones import guardar_tga, INTER, espaciado
from gameui_es import ES
from aviso_video import AVISO
VENV = os.path.expanduser("~/Proyectos/MortuaryRealista/herramientas/venv312/bin/python")
RESP = os.path.join(BASE, "respaldo")
TRAD = {"es": ES}

def correr(script, *args, idioma):
    subprocess.run([VENV, os.path.join(AQUI, script), *args], check=True, env=dict(os.environ, IDIOMA=idioma), stdout=subprocess.DEVNULL)

import atexit
atexit.register(lambda: subprocess.run([sys.executable, os.path.join(AQUI, "pestanas.py")], check=True))
for cod in (sys.argv[1:] or IDIOMAS):
    out = os.path.join(BASE, "idiomas", cod)
    menu = os.path.join(out, "gfx", "vgui", "menu"); os.makedirs(menu, exist_ok=True)
    os.makedirs(os.path.join(out, "resource"), exist_ok=True)
    correr("botones_glitch.py", menu, idioma=cod)
    # Idioma y Quit se quitaron del menú 3D. El juego apila los botones desde abajo, así que los
    # visibles se corren un puesto hacia abajo (la tabla de clics de client.dll se cambió igual).
    PUESTOS = ["newgame", "loadgame", "customc", "jserver", "hserver", "language", "unlockables", "extras", "options", "quit"]
    QUE_VA = [None, None, "newgame", "loadgame", "customc", "jserver", "hserver", "unlockables", "extras", "options"]
    imgs = {(k, suf): Image.open(os.path.join(menu, k + suf + ".TGA")).copy() for k in PUESTOS[:9] if k != "language" for suf in ("", "_mo")}
    for puesto, boton in zip(PUESTOS, QUE_VA):
        for suf in ("", "_mo"):
            im = imgs[(boton, suf)] if boton else Image.new("RGBA", (360, 50), (0, 0, 0, 0))
            guardar_tga(im, os.path.join(menu, puesto + suf + ".TGA"))
    correr("paneles.py", os.path.join(RESP, "gfx", "vgui"), os.path.join(out, "gfx", "vgui"), idioma=cod)
    for f in os.listdir(os.path.join(out, "gfx", "vgui")):
        if f.endswith(".vista.png"): os.remove(os.path.join(out, "gfx", "vgui", f))
    correr("desbloqueos.py", os.path.join(RESP, "gfx", "vgui"), os.path.join(out, "gfx", "vgui"), os.path.join(BASE, "nuevo", "ciudad_limpia.png"), idioma=cod)
    correr("sala.py", os.path.join(RESP, "gfx", "vgui", "lobby_background.tga"), os.path.join(out, "gfx", "vgui", "lobby_background.tga"), idioma=cod)
    # Título de la pestaña Avanzado
    img = Image.new("RGBA", (400, 70), (0, 0, 0, 0)); d = ImageDraw.Draw(img)
    f = ImageFont.truetype(INTER, 20); s = espaciado(t("advanced", cod)); c = d.textbbox((0, 0), s, font=f)
    d.text(((400 - (c[2] - c[0])) // 2 - c[0], 22 - c[1]), s, font=f, fill=(245, 242, 235, 255))
    d.rectangle((176, 52, 224, 54), fill=(190, 38, 38, 255))
    guardar_tga(img, os.path.join(out, "resource", "menu_advoptions.tga"))
    # Lista de pausa
    gm = ('"GameMenu"\n{\n\t"1"\n\t{\n\t\t"label" "%s"\n\t\t"command" "OpenOptionsDialog"\n\t}\n'
          '\t"2"\n\t{\n\t\t"label" "%s"\n\t\t"command" "engine map c_game_menu1"\n\t}\n'
          '\t"3"\n\t{\n\t\t"label" "%s"\n\t\t"command" "Quit"\n\t}\n}\n') % (t("options", cod).upper(), t("mainmenu", cod).upper(), t("quit", cod).upper())
    open(os.path.join(out, "resource", "GameMenu.res"), "w", encoding="utf-8", newline="\r\n").write(gm)
    # Textos de las ventanas (el motor siempre lee gameui_english.txt)
    s = open(os.path.join(RESP, "resource", "gameui_english.txt"), encoding="utf-16").read()
    trad = dict(TRAD.get(cod, {})); trad["GameUI_VideoRestart"] = AVISO[cod]
    for k, v in trad.items():
        v = v.replace("\\", "\\\\").replace("\n", "\\n").replace('"', '\\"')
        s, n = re.subn(r'("%s"\s+)"(?:[^"\\]|\\.)*"' % re.escape(k), lambda m: m.group(1) + '"' + v + '"', s, count=1)
    open(os.path.join(out, "resource", "gameui_english.txt"), "w", encoding="utf-16", newline="\r\n").write(s)
    # Video de advertencia inicial traducido (inglés = original)
    vid = os.path.join(BASE, "video", cod, "media", "startupvideo1.avi") if cod != "en" else os.path.join(RESP, "media", "startupvideo1.avi")
    if os.path.exists(vid):
        os.makedirs(os.path.join(out, "media"), exist_ok=True); shutil.copy(vid, os.path.join(out, "media", "startupvideo1.avi"))
    # user.scr con las opciones de bots se arma aparte (ver historial 2026-12-02) y se conserva
    print("ok", cod)
