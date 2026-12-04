# © Angel — Esquema moderno para los menús VGUI2 de Cry of Fear (a partir del original)
import re, sys
src, dst = sys.argv[1], sys.argv[2]
s = open(src, encoding="latin-1").read().replace("\r\n", "\n")

col = {
 "BaseText":"225 221 210 255","BrightBaseText":"250 247 240 255","SelectedText":"255 255 255 255",
 "DimBaseText":"150 146 136 255","LabelDimText":"150 146 136 255","ControlText":"225 221 210 255",
 "BrightControlText":"250 247 240 255","DisabledText1":"95 92 86 255","DisabledText2":"0 0 0 0",
 "DimListText":"120 116 108 255","ControlBG":"20 20 22 245","ControlDarkBG":"12 12 13 250",
 "WindowBG":"28 28 31 250","SelectionBG":"168 34 34 255","SelectionBG2":"70 30 30 255","ListBG":"16 16 18 250",
 "TitleText":"250 247 240 255","TitleDimText":"130 126 118 255","TitleBG":"0 0 0 0","TitleDimBG":"0 0 0 0",
 "SliderTickColor":"80 78 74 255","SliderTrackColor":"48 47 45 255",
 "BorderBright":"52 51 49 255","BorderDark":"52 51 49 255","BorderSelection":"168 34 34 255"}
for k, v in col.items():
    s, n = re.subn(r'("%s"\s+)"[^"]*"' % re.escape(k), r'\g<1>"%s"' % v, s, count=1); assert n, k

for k, v in {"MenuColor":"170 166 156 255","ArmedMenuColor":"255 255 255 255","DepressedMenuColor":"200 50 50 255",
             "MenuItemHeight":"42","GameMenuInset":"80"}.items():
    s = re.sub(r'("%s"\s*)"[^"]*"' % k, r'\g<1>"%s"' % v, s)

# Letras: Inter en todo lo de interfaz; Special Elite en el menú grande. EngineFont/HUD intactos.
def bloque(nombre):
    i = s.index('\t\t"%s"\n' % nombre); j = s.index("\n\t\t}\n", i) + 5
    return i, j
def reemplazar_fuente(nombre, fam, tall=None, peso=None):
    global s
    i, j = bloque(nombre); b = s[i:j]
    b = re.sub(r'("name"\s+)"[^"]*"', r'\1"%s"' % fam, b)
    if tall: b = re.sub(r'("tall"\s+)"[^"]*"', r'\1"%s"' % tall, b)
    if peso is not None: b = re.sub(r'("weight"\s+)"[^"]*"', r'\1"%s"' % peso, b)
    if '"antialias"' not in b: b = b.replace('"weight"', '"antialias"\t"1"\n\t\t\t\t"weight"')
    s = s[:i] + b + s[j:]
for n, t in (("Default", 17), ("DefaultUnderline", 17), ("DefaultSmall", 14), ("DefaultVerySmall", 13)):
    reemplazar_fuente(n, "Inter", t, 400)
reemplazar_fuente("MenuLarge", "Inter", 22, 600)
for extra in ("UiBold", "DefaultBold", "DefaultLarge", "MenuTitle", "Title", "TitleFont"):
    if '\t\t"%s"\n' % extra in s: reemplazar_fuente(extra, "Inter", None, 600)

# Bordes planos de 1 px (los dos lados del mismo color = sin relieve)
s = s.replace('"color" "BorderBright"', '"color" "BorderDark"')

s = s.replace('"resource/icon_steam"', '"resource/icono_vacio"').replace('"resource/icon_steam_disabled"', '"resource/icono_vacio"')

# ---- Estilo A: ventana casi transparente, bordes de una sola línea ----
for k, v in {"ControlBG": "8 8 10 90", "ControlDarkBG": "255 255 255 22", "WindowBG": "255 255 255 10",
             "ListBG": "0 0 0 60", "SelectionBG": "190 38 38 200"}.items():
    s = re.sub(r'("%s"\s+)"[^"]*"' % k, r'\g<1>"%s"' % v, s, count=1)
s = s.replace('\t\t"BorderSelection"', '\t\t"RojoLinea"\t\t"190 38 38 255"\n\t\t"BorderSelection"', 1)
for viejo, nuevo in (('BaseBorder\t\t"InsetBorder"', 'BaseBorder\t\t"LineaAbajo"'),
                     ('ComboBoxBorder\t"InsetBorder"', 'ComboBoxBorder\t"LineaAbajo"'),
                     ('ButtonBorder\t"RaisedBorder"', 'ButtonBorder\t"LineaAbajo"'),
                     ('FrameBorder\t\t"RaisedBorder"', 'FrameBorder\t\t"SinBorde"'),
                     ('TabBorder\t\t"RaisedBorder"', 'TabBorder\t\t"SinBorde"')):
    assert viejo in s, viejo
    s = s.replace(viejo, nuevo, 1)
s = s.replace("\t\tTabActiveBorder\n", "\t\tTabActiveBorderViejo\n", 1)
s = s.replace("\tBorders\n\t{\n", """\tBorders\n\t{
		SinBorde
		{
			"inset" "0 0 0 0"
		}
		LineaAbajo
		{
			"inset" "0 0 0 1"
			Bottom
			{
				"1"
				{
					"color" "BorderDark"
					"offset" "0 0"
				}
			}
		}
		TabActiveBorder
		{
			"inset" "0 0 0 2"
			Bottom
			{
				"1"
				{
					"color" "RojoLinea"
					"offset" "0 0"
				}
				"2"
				{
					"color" "RojoLinea"
					"offset" "0 0"
				}
			}
		}
""", 1)

# Fuentes propias
s = s.replace("\tBorders\n", '\tCustomFontFiles\n\t{\n\t\t"1"\t"resource/Inter-Regular.ttf"\n\t\t"2"\t"resource/Inter-SemiBold.ttf"\n\t\t"3"\t"resource/SpecialElite-Regular.ttf"\n\t}\n\n\tBorders\n', 1)
open(dst, "w", encoding="latin-1", newline="\r\n").write(s)
print("ok")
