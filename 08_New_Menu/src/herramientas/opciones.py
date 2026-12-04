# © Angel — Rediseño de las pestañas de Opciones: dos columnas (nombre | control), filas amplias
import re, sys, os
R, G = sys.argv[1], sys.argv[2]   # carpeta respaldo/resource y resource del juego

X1, X2, AN = 56, 600, 420         # columna de nombres, columna de controles, ancho de control

def aplicar(nombre, cambios):
    s = open(os.path.join(R, nombre), encoding="latin-1").read().replace("\r\n", "\n")
    for campo, val in cambios.items():
        m = re.search(r'"%s"\s*\{' % re.escape(campo), s)
        assert m, (nombre, campo)
        i = m.end(); j = s.index("}", i); b = s[i:j]
        for k, v in val.items():
            if re.search(r'"%s"\s+"' % k, b):
                b = re.sub(r'("%s"\s+)"[^"]*"' % k, r'\g<1>"%s"' % v, b)
            else:
                b = b.rstrip() + '\n\t\t"%s"\t\t"%s"\n\t' % (k, v)
        s = s[:i] + b + s[j:]
    open(os.path.join(G, nombre), "w", encoding="latin-1", newline="\r\n").write(s)

def p(x, y, w=None, h=None, **kw):
    d = {"xpos": x, "ypos": y}
    if w: d["wide"] = w
    if h: d["tall"] = h
    d.update(kw); return d

OCULTO = {"visible": 0, "enabled": 0}
def oculto(): return dict(xpos=0, ypos=-200, **OCULTO)

# Mouse: solo invertir, filtro y sensibilidad (mirar con el mouse y joystick sobran)
m = {"ReverseMouse": p(X1 - 6, 36, 280, 28), "Reverse Mouse label": p(X2, 39, AN + 20, 24),
     "MouseFilter": p(X1 - 6, 80, 280, 28), "MouseFilterLabel": p(X2, 83, AN + 20, 24),
     "Label3": p(X1, 146, 260, 24), "Slider": p(X2, 136, AN - 80, 40), "SensitivityLabel": p(X2 + AN - 64, 142, 64, 26)}
for c in ("MouseLook", "MouseLookLabel", "Joystick", "JoystickLabel", "JoystickLook", "Label2"): m[c] = oculto()
aplicar("OptionsSubMouse.res", m)

# Audio: solo volúmenes (calidad, EAX y A3D sobran)
aplicar("OptionsSubAudio.res", {
    "sfx label": p(X1, 44, 260, 24), "SFX Slider": p(X2, 36, AN, 36),
    "mp3 label": p(X1, 104, 260, 24), "MP3 Volume": p(X2, 96, AN, 36),
    "Label1": oculto(), "Sound Quality": oculto(), "EAX": oculto(), "A3D": oculto(),
})

# Video: solo brillo y gamma (modo de pantalla y resolución se eligen en el lanzador:
# cambiarlos dentro del juego reinicia el motor y rompe el menú 3D)
aplicar("OptionsSubVideo.res", {
    "brightness label": p(X1, 48, 260, 24), "Brightness": p(X2, 36, AN, 50),
    "Gamma label": p(X1, 112, 260, 24), "Gamma": p(X2, 100, AN, 50),
    "Label2": oculto(), "Windowed": oculto(), "Label1": oculto(), "Resolution": oculto(),
    "Label4": oculto(), "AspectRatio": oculto(), "Label5": oculto(),
})

# Voz: activar y volumen recibido (lo demás depende de Miles Sound System, que ya no existe)
aplicar("OptionsSubVoice.res", {
    "voice_modenable": p(X1 - 6, 30, 420, 28),
    "ReceiveLabel": p(X1, 92, 260, 24), "VoiceReceive": p(X2, 82, AN, 42),
    "Microphonelabel": oculto(), "#GameUI_MicrophoneVolume": oculto(), "TestMicrophone": oculto(),
    "MicMeter": oculto(), "MicMeter2": oculto(), "MicBoost": oculto(), "MilesVoiceLabel": oculto(),
})
print("ok")

def bloque_kb():
    aplicar("OptionsSubKeyboard.res", {
        "listpanel_keybindlist": p(24, 16, 1050, 400),
        "Defaults": p(24, 430, 140, 28), "ChangeKeyButton": p(790, 430, 130, 28), "ClearKeyButton": p(944, 430, 130, 28)})
bloque_kb()
print("ok teclado")

# Avanzado: la lista ocupa todo el ancho y alto de la pestaña (ventana de 1120x600)
aplicar("multiplayeradvancedpage.res", {
    "PanelListPanel": p(24, 84, 1060, 390),
    "ImagePanel1": p(350, 4, 400, 70),
})
print("ok avanzado")
