# © Angel — Video de advertencia inicial traducido: borra el texto en inglés y escribe la traducción
import sys, os, subprocess
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

ORIG = sys.argv[1]; W, H = 1280, 720
AVISO = {
 "es": ("Este juego contiene violencia y sangre, y puede causar miedo, depresión,", "infartos y suicidio. Se recomienda discreción a jugadores y espectadores."),
 "fr": ("Ce jeu contient de la violence et du gore, et peut provoquer peur, dépression,", "crises cardiaques et suicide. La discrétion des joueurs et spectateurs est conseillée."),
 "de": ("Dieses Spiel enthält Gewalt und Blut und kann Angst, Depressionen,", "Herzversagen und Suizid auslösen. Spielern und Zuschauern wird Vorsicht geraten."),
 "nl": ("Dit spel bevat geweld en bloed, en kan angst, depressie,", "hartfalen en zelfmoord veroorzaken. Spelers en kijkers wordt voorzichtigheid aangeraden."),
 "sv": ("Detta spel innehåller våld och blod och kan orsaka rädsla, depression,", "hjärtsvikt och självmord. Spelare och tittare uppmanas till försiktighet."),
 "no": ("Dette spillet inneholder vold og blod, og kan forårsake frykt, depresjon,", "hjertesvikt og selvmord. Spillere og seere oppfordres til varsomhet."),
}

def leer():
    r = subprocess.run(["ffmpeg", "-v", "error", "-i", ORIG, "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], capture_output=True, check=True)
    return np.frombuffer(r.stdout, np.uint8).reshape(-1, H, W, 3).astype(np.float32)

if __name__ == "__main__" and sys.argv[2] == "analizar":
    f = leer()
    m = f.mean(axis=(1, 2, 3)); print("cuadros", len(f), "brillo", np.round(m[::10], 1))
    i = int(m.argmax()); ref = f[i]
    fuera = np.ones((H, W), bool); fuera[300:400, 200:1080] = False
    for j in range(0, len(f), 10):
        k = f[j][fuera].mean() / ref[fuera].mean()
        dif = np.abs(f[j] - ref * k)[fuera].mean()
        print(j, "k=%.2f" % k, "dif=%.2f" % dif)
    Image.fromarray(ref.astype(np.uint8)).crop((200, 300, 1080, 400)).save(sys.argv[3])

def fuente():
    for p in ("/usr/share/fonts/liberation-sans/LiberationSans-Regular.ttf", "/usr/share/fonts/liberation-sans-fonts/LiberationSans-Regular.ttf",
              "/usr/share/fonts/google-arimo-fonts/Arimo-Regular.ttf"):
        if os.path.exists(p): return p
    return os.path.expanduser("~/Proyectos/CryOfFearMod/lanzador/fuentes/inter/extras/ttf/Inter-Regular.ttf")

def limpiar(ref):
    # máscara del texto: píxeles claros y casi grises dentro de la franja del aviso
    caja = np.zeros((H, W), bool); caja[322:385, 240:1040] = True
    g = ref.mean(-1); sat = ref.max(-1) - ref.min(-1)
    fondo = np.asarray(Image.fromarray(g.astype(np.uint8)).filter(ImageFilter.MedianFilter(15))).astype(np.float32)
    m = caja & (g - fondo > 18) & (sat < 40)
    m = np.asarray(Image.fromarray((m * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(7))) > 0
    # relleno por convolución normalizada (varias pasadas, de grueso a fino)
    out = ref.copy(); peso = (~m).astype(np.float32)
    for r in (24, 10, 4):
        num = np.stack([np.asarray(Image.fromarray(out[..., c] * peso).filter(ImageFilter.GaussianBlur(r)), np.float32)
                        if False else _blur(out[..., c] * peso, r) for c in range(3)], -1)
        den = _blur(peso, r)[..., None] + 1e-4
        out[m] = (num / den)[m]
    return out

def _caja(a, r, eje):
    c = np.cumsum(np.pad(a, [(r + 1, r) if i == eje else (0, 0) for i in range(a.ndim)], mode="edge"), axis=eje)
    hi = np.take(c, range(2 * r + 1, c.shape[eje]), axis=eje); lo = np.take(c, range(0, c.shape[eje] - 2 * r - 1), axis=eje)
    return (hi - lo) / (2 * r + 1)

def _blur(a, r):
    r = max(1, r // 2)
    for _ in range(3):
        a = _caja(_caja(a, r, 0), r, 1)
    return a

def texto(lineas, ruta_f):
    capa = Image.new("L", (W, H), 0); d = ImageDraw.Draw(capa)
    f = ImageFont.truetype(ruta_f, 21)
    for y, l in ((330, lineas[0]), (359, lineas[1])):
        c = d.textbbox((0, 0), l, font=f)
        if c[2] - c[0] > 1180:
            f2 = ImageFont.truetype(ruta_f, int(21 * 1180 / (c[2] - c[0]))); c = d.textbbox((0, 0), l, font=f2)
        else: f2 = f
        d.text(((W - (c[2] - c[0])) // 2 - c[0], y), l, font=f2, fill=255)
    return np.asarray(capa, np.float32) / 255

if __name__ == "__main__" and sys.argv[2] == "generar":
    salida = sys.argv[3]; idiomas = sys.argv[4:] or list(AVISO)
    f = leer(); m = f.mean(axis=(1, 2, 3)); ref = f[int(m.argmax())]
    limpio = limpiar(ref)
    fuera = np.ones((H, W), bool); fuera[300:400, 200:1080] = False
    ks = [fr[fuera].mean() / ref[fuera].mean() for fr in f]
    for cod in idiomas:
        a = texto(AVISO[cod], fuente())[..., None]
        base = limpio * (1 - a) + 235 * a
        os.makedirs(os.path.join(salida, cod, "media"), exist_ok=True)
        dst = os.path.join(salida, cod, "media", "startupvideo1.avi")
        p = subprocess.Popen(["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-r", "29.97", "-i", "-",
                              "-i", ORIG, "-map", "0:v", "-map", "1:a", "-c:v", "cinepak", "-c:a", "copy", dst], stdin=subprocess.PIPE)
        for k in ks:
            p.stdin.write(np.clip(base * k, 0, 255).astype(np.uint8).tobytes())
        p.stdin.close(); p.wait()
        Image.fromarray(base.astype(np.uint8)).save(os.path.join(salida, cod + "_aviso.png"))
        print("ok", cod, os.path.getsize(dst) // 1048576, "MB")
