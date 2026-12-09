# © Angel — Menú 3D por modo: ../modos/<idioma>/{historia,coop}/gfx/vgui/menu/*.TGA
# Historia: Nuevo juego, Cargar, Campaña personalizada, Desbloqueos, Extras, Opciones.
# Coop: Crear partida, Unirse a partida, Opciones. (La tabla de clics la pone el lanzador.)
import os, sys, subprocess, tempfile
from PIL import Image
AQUI = os.path.dirname(os.path.abspath(__file__)); BASE = os.path.dirname(AQUI)
sys.path.insert(0, AQUI)
from textos import IDIOMAS
from botones import guardar_tga
VENV = os.path.expanduser("~/Proyectos/MortuaryAssistant/MortuaryRealista/herramientas/venv312/bin/python")
PUESTOS = ["newgame", "loadgame", "customc", "jserver", "hserver", "language", "unlockables", "extras", "options", "quit"]
MODOS = {"historia": [None] * 4 + ["newgame", "loadgame", "customc", "unlockables", "extras", "options"],
         "coop": [None] * 7 + ["hserver", "jserver", "options"]}
for cod in (sys.argv[1:] or IDIOMAS):
    tmp = tempfile.mkdtemp()
    subprocess.run([VENV, os.path.join(AQUI, "botones_glitch.py"), tmp], check=True, env=dict(os.environ, IDIOMA=cod), stdout=subprocess.DEVNULL)
    for modo, que in MODOS.items():
        out = os.path.join(BASE, "modos", cod, modo, "gfx", "vgui", "menu"); os.makedirs(out, exist_ok=True)
        for puesto, boton in zip(PUESTOS, que):
            for suf in ("", "_mo"):
                im = Image.open(os.path.join(tmp, boton + suf + ".TGA")).copy() if boton else Image.new("RGBA", (360, 50), (0, 0, 0, 0))
                guardar_tga(im, os.path.join(out, puesto + suf + ".TGA"))
    print("ok", cod)
