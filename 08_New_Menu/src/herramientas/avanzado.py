# © Angel — Pestaña Avanzado nueva (user.scr) en los 7 idiomas.
# Solo listas (el GameUI de Cry of Fear no muestra BOOL). Se quitan las que sobran.
import os, sys
BASE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# (cvar, clave de texto, opciones [(clave texto, valor)], valor por defecto)
SI_NO = [("no", "0"), ("si", "1")]
OPCIONES = [
    ("cof_brillo", "brillo", [("n1", "0"), ("n2", "1"), ("n3", "2"), ("n4", "3"), ("n5", "4")], "2"),
    ("cof_gamma", "gamma", [("n1", "0"), ("n2", "1"), ("n3", "2"), ("n4", "3"), ("n5", "4")], "2"),
    ("cl_subtitles", "subt", SI_NO, "1"),
    ("cl_nodoubletapdodge", "esquivar", [("si", "0"), ("no", "1")], "0"),
    ("gl_bump", "relieve", SI_NO, "1"),
    ("gl_specular", "brillos", SI_NO, "1"),
    ("gl_highspecular", "brillos_hq", SI_NO, "1"),
    ("cg_water", "agua", SI_NO, "1"),
    ("cl_ripples", "ondas", SI_NO, "1"),
    ("r_weather", "clima", [("no", "0"), ("bajo", "1"), ("alto", "2")], "2"),
    ("cl_bloodeffects", "sangre", SI_NO, "1"),
    ("gl_screenblur", "desenfoque", SI_NO, "1"),
    ("cl_vignette", "vineta", SI_NO, "1"),
    ("cl_noiseeffect", "grano", SI_NO, "0"),
    ("gl_posteffects", "byn", SI_NO, "1"),
    ("cl_cameraeffect", "camara", SI_NO, "0"),
    ("cl_propdistance", "objetos", SI_NO, "0"),
]

T = {
 "es": dict(bots_arm="Bots: recoger armas de fuego", brillo="Brillo", gamma="Gamma", n1="Muy bajo", n2="Bajo", n3="Normal", n4="Alto", n5="Muy alto", si="Sí", no="No", bajo="Bajo", alto="Alto", bots_mun="Bots: recoger munición", bots_jer="Bots: recoger jeringas",
            subt="Subtítulos", esquivar="Esquivar con doble toque", relieve="Relieve en superficies", brillos="Brillos en superficies",
            brillos_hq="Brillos de alta calidad", agua="Agua realista", ondas="Ondas en el agua", clima="Clima (lluvia, nieve)",
            sangre="Partículas de sangre", desenfoque="Desenfoque de pantalla", vineta="Viñeta", grano="Grano de película",
            byn="Efecto blanco y negro", camara="Efecto de cámara y mira", objetos="Ocultar objetos lejanos (más rendimiento)"),
 "en": dict(bots_arm="Bots: pick up firearms", brillo="Brightness", gamma="Gamma", n1="Very low", n2="Low", n3="Normal", n4="High", n5="Very high", si="Yes", no="No", bajo="Low", alto="High", bots_mun="Bots: pick up ammo", bots_jer="Bots: pick up syringes",
            subt="Subtitles", esquivar="Double-tap dodge", relieve="Surface relief (bump maps)", brillos="Surface shine (specular)",
            brillos_hq="High quality shine", agua="Realistic water", ondas="Water ripples", clima="Weather (rain, snow)",
            sangre="Blood particles", desenfoque="Screen blur", vineta="Vignette", grano="Film grain",
            byn="Black and white effect", camara="Camera and scope effect", objetos="Hide distant props (better performance)"),
 "fr": dict(bots_arm="Bots : ramasser armes à feu", brillo="Luminosité", gamma="Gamma", n1="Très bas", n2="Bas", n3="Normal", n4="Haut", n5="Très haut", si="Oui", no="Non", bajo="Bas", alto="Haut", bots_mun="Bots : ramasser munitions", bots_jer="Bots : ramasser seringues",
            subt="Sous-titres", esquivar="Esquive double appui", relieve="Relief des surfaces", brillos="Reflets des surfaces",
            brillos_hq="Reflets haute qualité", agua="Eau réaliste", ondas="Ondulations de l'eau", clima="Météo (pluie, neige)",
            sangre="Particules de sang", desenfoque="Flou d'écran", vineta="Vignettage", grano="Grain de film",
            byn="Effet noir et blanc", camara="Effet caméra et lunette", objetos="Masquer objets lointains (performances)"),
 "de": dict(bots_arm="Bots: Schusswaffen aufheben", brillo="Helligkeit", gamma="Gamma", n1="Sehr niedrig", n2="Niedrig", n3="Normal", n4="Hoch", n5="Sehr hoch", si="Ja", no="Nein", bajo="Niedrig", alto="Hoch", bots_mun="Bots: Munition aufheben", bots_jer="Bots: Spritzen aufheben",
            subt="Untertitel", esquivar="Ausweichen per Doppeltipp", relieve="Oberflächenrelief", brillos="Oberflächenglanz",
            brillos_hq="Glanz in hoher Qualität", agua="Realistisches Wasser", ondas="Wasserwellen", clima="Wetter (Regen, Schnee)",
            sangre="Blutpartikel", desenfoque="Bildschirmunschärfe", vineta="Vignette", grano="Filmkorn",
            byn="Schwarzweiß-Effekt", camara="Kamera- und Zielfernrohreffekt", objetos="Ferne Objekte ausblenden (Leistung)"),
 "nl": dict(bots_arm="Bots: vuurwapens oprapen", brillo="Helderheid", gamma="Gamma", n1="Zeer laag", n2="Laag", n3="Normaal", n4="Hoog", n5="Zeer hoog", si="Ja", no="Nee", bajo="Laag", alto="Hoog", bots_mun="Bots: munitie oprapen", bots_jer="Bots: spuiten oprapen",
            subt="Ondertitels", esquivar="Ontwijken met dubbeltik", relieve="Reliëf op oppervlakken", brillos="Glans op oppervlakken",
            brillos_hq="Glans in hoge kwaliteit", agua="Realistisch water", ondas="Golfjes in het water", clima="Weer (regen, sneeuw)",
            sangre="Bloeddeeltjes", desenfoque="Schermvervaging", vineta="Vignet", grano="Filmkorrel",
            byn="Zwart-witeffect", camara="Camera- en vizier-effect", objetos="Verre objecten verbergen (prestaties)"),
 "sv": dict(bots_arm="Bottar: plocka skjutvapen", brillo="Ljusstyrka", gamma="Gamma", n1="Mycket låg", n2="Låg", n3="Normal", n4="Hög", n5="Mycket hög", si="Ja", no="Nej", bajo="Låg", alto="Hög", bots_mun="Bottar: plocka ammunition", bots_jer="Bottar: plocka sprutor",
            subt="Undertexter", esquivar="Undvik med dubbeltryck", relieve="Ytrelief", brillos="Ytglans",
            brillos_hq="Glans i hög kvalitet", agua="Realistiskt vatten", ondas="Vågor i vattnet", clima="Väder (regn, snö)",
            sangre="Blodpartiklar", desenfoque="Skärmoskärpa", vineta="Vinjett", grano="Filmkorn",
            byn="Svartvit effekt", camara="Kamera- och kikarsikteseffekt", objetos="Dölj avlägsna föremål (prestanda)"),
 "no": dict(bots_arm="Botter: plukk skytevåpen", brillo="Lysstyrke", gamma="Gamma", n1="Svært lav", n2="Lav", n3="Normal", n4="Høy", n5="Svært høy", si="Ja", no="Nei", bajo="Lav", alto="Høy", bots_mun="Botter: plukk ammunisjon", bots_jer="Botter: plukk sprøyter",
            subt="Undertekster", esquivar="Unnvik med dobbelttrykk", relieve="Overflaterelieff", brillos="Overflateglans",
            brillos_hq="Glans i høy kvalitet", agua="Realistisk vann", ondas="Krusninger i vannet", clima="Vær (regn, snø)",
            sangre="Blodpartikler", desenfoque="Skjermuskarphet", vineta="Vignett", grano="Filmkorn",
            byn="Svart-hvitt-effekt", camara="Kamera- og kikkerteffekt", objetos="Skjul fjerne objekter (ytelse)"),
}

CABECERA = '''// NOTE:  THIS FILE IS AUTOMATICALLY REGENERATED,
//DO NOT EDIT THIS HEADER, YOUR COMMENTS WILL BE LOST IF YOU DO
// User options script
//
// Cry of Fear - opciones avanzadas (mod de Angel)

VERSION 1.0

DESCRIPTION INFO_OPTIONS
{
'''

# Las opciones de los bots van con el mod Coop bots (el plugin las agrega al user.scr si está instalado)
BOTS = [("cof_bots_municion", "bots_mun", SI_NO, "1"), ("cof_bots_jeringas", "bots_jer", SI_NO, "1"), ("cof_bots_armas", "bots_arm", SI_NO, "1")]
def bloque(cod, lista_op):
    t = T[cod]; s = ""
    for cvar, clave, ops, defecto in lista_op:
        lista = "\n".join('\t\t\t"%s" "%s"' % (t[k], v) for k, v in ops)
        s += '\t"%s"\n\t{\n\t\t"%s"\n\t\t{\n\t\t\tLIST\n%s\n\t\t}\n\t\t{ "%s" }\n\t}\n\n' % (cvar, t[clave], lista, defecto)
    return s

def generar(cod):
    t = T[cod]; s = CABECERA
    for cvar, clave, ops, defecto in OPCIONES:
        lista = "\n".join('\t\t\t"%s" "%s"' % (t[k], v) for k, v in ops)
        s += '\t"%s"\n\t{\n\t\t"%s"\n\t\t{\n\t\t\tLIST\n%s\n\t\t}\n\t\t{ "%s" }\n\t}\n\n' % (cvar, t[clave], lista, defecto)
    return s + "}\n"

if __name__ == "__main__":
    for cod in T:
        open(os.path.join(BASE, "idiomas", cod, "user.scr"), "w", encoding="utf-8", newline="\r\n").write(generar(cod))
        d = os.path.join(os.path.dirname(BASE), "bots", "cof_bots", "opciones"); os.makedirs(d, exist_ok=True)
        open(os.path.join(d, cod + ".txt"), "w", encoding="utf-8", newline="\r\n").write(bloque(cod, BOTS))
    print("ok")
