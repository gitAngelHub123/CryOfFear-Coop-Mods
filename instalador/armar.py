#!/usr/bin/env python3
# Arma los 9 mods de Cry of Fear para Nexus, GameBanana y GitHub (© Angel).
# Fuente de archivos: publicacion/amigo/archivos (pack probado). Salida: mods_publicar/salida/
import os, shutil, zipfile, pathlib

RAIZ = pathlib.Path(__file__).resolve().parents[2]
PACK = RAIZ / "publicacion/amigo/archivos"
FUENTE = pathlib.Path(__file__).resolve().parent
SALIDA = RAIZ / "mods_publicar/salida"
VERSION = "1.0.0"

CAPA = ["opengl32.dll"]
METAMOD = ["cryoffear/addons/metamod/dlls/metamod.dll", "cryoffear/addons/metamod/config.ini"]
RED = ["cof_red/cof_red.exe", "cof_red/steam_api64.dll", "cof_red/steam_appid.txt"]
def carpeta(rel): return sorted(str(p.relative_to(PACK)) for p in (PACK / rel).rglob("*") if p.is_file())

# lo que NO se publica nunca: partidas guardadas, configuraciones que Steam regenera, DLL del juego (van como parche)
FUERA = {"SAVE", "platformconfig"}
DLL_JUEGO = {"cryoffear/cl_dlls/client.dll", "cryoffear/cl_dlls/GameUI.dll", "cryoffear/cl_dlls/hl.dll",
             "cryoffear/liblist.gam", "cryoffear/addons/metamod/plugins.ini"}
def todo():
    r = []
    for p in PACK.rglob("*"):
        if not p.is_file(): continue
        rel = str(p.relative_to(PACK))
        if rel.split("/")[0] in FUERA or rel in DLL_JUEGO: continue
        r.append(rel)
    return sorted(r)

PLUG = lambda n: f"addons/{n}/{n}.dll"
MODS = [
  dict(n=1, id="betterservers", carpeta="01_Better_Servers", nombre="CoF Better Servers",
       archivos=CAPA + METAMOD + RED + carpeta("cryoffear/addons/cof_servidor") + ["cryoffear/cof_mods/servers.txt"],
       plugins=[PLUG("cof_servidor")], capa=1, metamod=1,
       en="In-game online server browser for co-op: every open room with its map, players, a lock icon for password rooms and connection bars by distance (green = your country). Join with a double click, no port forwarding, no Hamachi (uses Steam). Up to 4 players (people + bots).",
       es="Navegador de partidas en línea dentro del juego para el cooperativo: cada sala abierta con su mapa, jugadores, candado si tiene contraseña y barras de conexión según la distancia (verde = tu país). Entras con doble clic, sin abrir puertos ni Hamachi (usa Steam). Hasta 4 jugadores (personas + bots)."),
  dict(n=2, id="steamlink", carpeta="02_Steam_Link", nombre="CoF Steam Link (Join & Invite)",
       archivos=CAPA + METAMOD + RED + carpeta("cryoffear/addons/cof_servidor") + ["cryoffear/cof_mods/steamlink.txt"],
       plugins=[PLUG("cof_servidor")], capa=1, metamod=1,
       en="Play co-op with your Steam friends through Steam itself: the INVITE button in the co-op lobby lists your online friends (marking who has Cry of Fear open); they get an in-game \"X invites you\" prompt with ACCEPT. Joining from the Steam friends list also works. Your real Steam name is shown instead of \"Unknown\".",
       es="Juega cooperativo con tus amigos de Steam a través del propio Steam: el botón INVITAR de la sala muestra tus amigos conectados (marcando quién tiene Cry of Fear abierto); les llega un aviso \"X te invita\" dentro del juego con ACEPTAR. También funciona unirse desde la lista de amigos de Steam. Se muestra tu nombre real de Steam en vez de \"Unknown\"."),
  dict(n=3, id="itemglow", carpeta="03_Item_Glow", nombre="CoF Item Glow",
       archivos=CAPA + METAMOD + carpeta("cryoffear/addons/cof_halos"),
       plugins=[PLUG("cof_halos")], capa=1, metamod=1,
       en="A soft warm glow over ammo, syringes, weapons and pickup items lying on the ground (up to 20 m, hidden behind walls), so you stop missing them in the dark. Works for the host and for players who join.",
       es="Una luz cálida y suave sobre la munición, jeringas, armas y objetos del suelo (hasta 20 m, se tapa con las paredes), para no pasarlos por alto en la oscuridad. Funciona para el anfitrión y para quienes se unen."),
  dict(n=4, id="bots", carpeta="04_CoF_Bots", nombre="CoF Co-op Bots",
       archivos=CAPA + METAMOD + carpeta("cryoffear/addons/cof_bots"),
       plugins=[PLUG("cof_bots")], capa=1, metamod=1,
       en="Co-op bots so you never play alone: add or remove them from the co-op lobby (ADD BOT / REMOVE). They follow you, pick up ammo, weapons and morphine first, fight enemies, and revive downed teammates (people or bots) when the area is clear. Co-op lobby in every campaign start map.",
       es="Bots cooperativos para no jugar nunca solo: agrégalos o quítalos desde la sala (AGREGAR BOT / QUITAR). Te siguen, recogen primero munición, armas y morfina, pelean y reviven a los compañeros caídos (personas o bots) cuando la zona está despejada. Sala de espera en todos los mapas iniciales de la campaña."),
  dict(n=5, id="doubleammo", carpeta="05_Double_Ammo", nombre="CoF Double Ammo (Co-op)",
       archivos=METAMOD + carpeta("cryoffear/addons/cof_botin"),
       plugins=[PLUG("cof_botin")], metamod=1, parches=["hl.dll"],
       en="Ammo pickups give double in co-op (syringes are not duplicated) and the co-op ammo caps match the story mode ones, so a full team doesn't starve. Donator-only weapons are replaced by normal ones so every player can pick them up.",
       es="La munición del suelo da el doble en cooperativo (las jeringas no se duplican) y los topes de munición del cooperativo son los del modo historia, para que un equipo completo no se quede sin balas. Las armas solo para donantes se cambian por armas normales para que cualquiera pueda recogerlas."),
  dict(n=6, id="friendlyfire", carpeta="06_Friendly_Fire", nombre="CoF Friendly Fire",
       archivos=METAMOD + carpeta("cryoffear/addons/cof_fuegoamigo"),
       plugins=[PLUG("cof_fuegoamigo")], metamod=1,
       en="Friendly fire in co-op: your shots hurt your teammates (people and bots), with the red damage flash. A teammate's shots never take you below 1 HP, so the game decides when someone goes down.",
       es="Fuego amigo en cooperativo: tus disparos dañan a tus compañeros (personas y bots), con el destello rojo de daño. Los disparos de un compañero nunca te dejan con menos de 1 de vida: el juego decide quién cae."),
  dict(n=7, id="stamina", carpeta="07_Stamina", nombre="CoF More Stamina",
       archivos=METAMOD + carpeta("cryoffear/addons/cof_estamina"),
       plugins=[PLUG("cof_estamina")], metamod=1,
       en="More stamina: run longer before getting tired, in single player and co-op.",
       es="Más estamina: corre más tiempo antes de cansarte, en un jugador y en cooperativo."),
]
reui = [r for r in todo() if r not in set(sum((m["archivos"] for m in MODS), [])) or r in CAPA]
MODS.append(dict(n=8, id="newmenu", carpeta="08_New_Menu", nombre="CoF New Menu & Launcher (7 languages)",
       archivos=sorted(set(reui) - set(METAMOD) - set(RED)), capa=1, launcher=1, parches=["client.dll", "GameUI.dll"],
       en="A redesigned main menu, launcher and options in 7 languages (English, Spanish, French, German, Dutch, Swedish, Norwegian): clean modern fonts, a numbered 3D menu, a fixed-size options window with Brightness and Gamma, a borderless window and a redesigned co-op lobby.",
       es="Menú principal, lanzador y opciones rediseñados en 7 idiomas (inglés, español, francés, alemán, neerlandés, sueco y noruego): fuentes modernas, menú 3D numerado, ventana de opciones de tamaño fijo con Brillo y Gamma, ventana sin bordes y una sala cooperativa rediseñada."))
MODS.append(dict(n=9, id="completepack", carpeta="09_Complete_Pack", nombre="Cry of Fear Co-op Complete Pack",
       archivos=todo(), plugins=[PLUG(p) for p in ("cof_servidor", "cof_halos", "cof_bots", "cof_botin", "cof_fuegoamigo", "cof_estamina")],
       capa=1, metamod=1, launcher=1, parches=["client.dll", "GameUI.dll", "hl.dll"],
       en="All 8 mods in one download: Better Servers, Steam Link, Item Glow, Co-op Bots, Double Ammo, Friendly Fire, More Stamina and the New Menu & Launcher.",
       es="Los 8 mods en una sola descarga: Better Servers, Steam Link, Item Glow, Bots cooperativos, Munición doble, Fuego amigo, Más estamina y el Menú y lanzador nuevos."))

NOMBRES = {m["id"]: m["nombre"] for m in MODS}
def leeme(m):
    req = "Cry of Fear (free on Steam), Windows or Linux with Proton."
    otros = "\n".join(f"  - {x['nombre']}" for x in MODS if x["id"] != m["id"])
    return f"""{m['nombre']}  v{VERSION}
by Angel (Chile)
{'=' * 60}

[ENGLISH]
{m['en']}

REQUIREMENTS: {req}

INSTALL
  1. Close Cry of Fear.
  2. Extract the whole zip anywhere (e.g. your Desktop).
  3. Run Install.exe. It finds the game by itself (if not, it asks for the folder:
     Steam > right click Cry of Fear > Manage > Browse local files).
  4. Open Cry of Fear from Steam.
  The installer keeps a backup of every game file it changes (folder cof_mods_instalados).
  It works together with the other mods of this series: install as many as you like.

UNINSTALL
  Close the game and run Uninstall.exe: only this mod is removed and the original files come back.

PROBLEMS
  Send the files cof_*.log from the game folder (and cof_red\\cof_red.log if present).
  If Install.exe says a file "is not the expected version": in Steam, right click Cry of Fear >
  Properties > Installed Files > Verify integrity, then install again.

[ESPAÑOL]
{m['es']}

REQUISITOS: Cry of Fear (gratis en Steam), Windows o Linux con Proton.

INSTALAR
  1. Cierra Cry of Fear.
  2. Descomprime el zip completo en cualquier carpeta (por ejemplo el Escritorio).
  3. Ejecuta Install.exe. Encuentra el juego solo (si no, te pide la carpeta:
     Steam > clic derecho en Cry of Fear > Administrar > Ver archivos locales).
  4. Abre Cry of Fear desde Steam.
  El instalador guarda un respaldo de cada archivo del juego que cambia (carpeta cof_mods_instalados).
  Funciona junto con los otros mods de esta serie: instala los que quieras.

DESINSTALAR
  Cierra el juego y ejecuta Uninstall.exe: se quita solo este mod y vuelven los archivos originales.

PROBLEMAS
  Envía los archivos cof_*.log de la carpeta del juego (y cof_red\\cof_red.log si existe).
  Si Install.exe dice que un archivo "no es la versión esperada": en Steam, clic derecho en
  Cry of Fear > Propiedades > Archivos instalados > Verificar integridad, y vuelve a instalar.

OTHER MODS OF THIS SERIES / OTROS MODS DE ESTA SERIE
{otros}
"""

def pagina(m):   # texto para Nexus y GameBanana (BBCode sencillo)
    serie = "\n".join(f"[*]{x['nombre']}" for x in MODS if x["id"] != m["id"])
    return f"""TÍTULO / TITLE: {m['nombre']}
VERSIÓN: {VERSION}
CATEGORÍA SUGERIDA: {'Gameplay' if m['id'] not in ('newmenu', 'itemglow') else ('User Interface' if m['id'] == 'newmenu' else 'Visuals')}
RESUMEN CORTO (Nexus "Brief overview", máx. ~250 caracteres):
{m['en'][:240]}

DESCRIPCIÓN (pegar en Nexus / GameBanana):
[size=5][b]{m['nombre']}[/b][/size]

{m['en']}

[b]Install[/b]
[list=1]
[*]Close Cry of Fear.
[*]Extract the whole zip anywhere.
[*]Run [b]Install.exe[/b] (it finds the game; if not, it asks for the folder).
[*]Play from Steam.
[/list]
[b]Uninstall:[/b] run [b]Uninstall.exe[/b] - only this mod is removed and the original files are restored.

Works on Windows and on Linux (Proton). Compatible with the rest of the series - install as many as you like.

[b]Other mods of this series[/b]
[list]
{serie}
[/list]

[size=4][b]Español[/b][/size]
{m['es']}
Instalar: cierra el juego, descomprime el zip completo y ejecuta Install.exe. Para quitarlo: Uninstall.exe.

Made by Angel (Chile). Source code: GitHub (link).
"""

def main():
    if SALIDA.exists(): shutil.rmtree(SALIDA)
    for m in MODS:
        base = SALIDA / m["carpeta"]; mod = base / m["nombre"].replace("&", "and").replace("(", "").replace(")", "").replace(" ", "_")
        for rel in m["archivos"]:
            d = mod / "files" / rel; d.parent.mkdir(parents=True, exist_ok=True); shutil.copy2(PACK / rel, d)
        for p in m.get("parches", []):
            (mod / "patches").mkdir(exist_ok=True); shutil.copy2(FUENTE / f"parche_{p}.txt", mod / "patches" / f"parche_{p}.txt")
        for e in ("Install.exe", "Uninstall.exe"): shutil.copy2(FUENTE / e, mod / e)
        (mod / "mod.ini").write_text(f"[mod]\r\nid={m['id']}\r\nname={m['nombre']}\r\nversion={VERSION}\r\nplugins={','.join(m.get('plugins', []))}\r\n"
                                     f"patches={','.join(m.get('parches', []))}\r\nlayer={m.get('capa', 0)}\r\nmetamod={m.get('metamod', 0)}\r\nlauncher={m.get('launcher', 0)}\r\n")
        (mod / "README.txt").write_text(leeme(m).replace("\n", "\r\n"), encoding="utf-8-sig")
        zp = base / f"{mod.name}_v{VERSION}.zip"
        with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED) as z:
            for p in sorted(mod.rglob("*")):
                if p.is_file(): z.write(p, str(p.relative_to(base)))
        (base / "PAGINA_Nexus_GameBanana.txt").write_text(pagina(m), encoding="utf-8")
        print(f"{m['carpeta']:22s} {len(m['archivos']):4d} archivos  {zp.stat().st_size/1e6:6.1f} MB")

if __name__ == "__main__": main()
