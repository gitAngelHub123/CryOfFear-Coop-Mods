// Instalador de los mods de Cry of Fear (© Angel). Misma lógica que instalador.c, en C#:
// lee mod.ini de su carpeta, copia files/ en el juego, guarda respaldo de lo que reemplaza,
// agrega sus plugins a Metamod sin tocar los de otros mods y aplica parches de bytes sobre
// los DLL del propio jugador (verificando la versión). Compilado con DESINSTALAR quita solo lo suyo.
// Registro en <juego>\cof_mods_instalados\ (<id>.lst, <id>.ini, respaldo\).
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Text;
using System.Windows.Forms;
using Microsoft.Win32;

static class Instalador
{
    static string AQUI, JUEGO, REG, RESP, id_ = "", nombre_ = "", plugins_ = "", parches_ = "";
    static bool capa_, metamod_, lanzador_, ES;
    static string T(string en, string es) { return ES ? es : en; }

    static void Msg(string t, MessageBoxIcon icono)
    {
        string s = Environment.GetEnvironmentVariable("COF_SILENCIO");
        if (!string.IsNullOrEmpty(s)) { try { File.AppendAllText(s, "[" + nombre_ + "] " + t + "\n"); } catch { } return; }
        MessageBox.Show(t, nombre_.Length > 0 ? nombre_ : "Cry of Fear mod", MessageBoxButtons.OK, icono);
    }
    static void Fallo(string t) { Msg(t, MessageBoxIcon.Error); Environment.Exit(1); }
    static string Ruta(string a, string b) { return Path.Combine(a, b.Replace('/', '\\')); }
    static bool Existe(string p) { return File.Exists(p) || Directory.Exists(p); }
    static bool Copiar(string de, string a)
    {
        try { Directory.CreateDirectory(Path.GetDirectoryName(a)); if (File.Exists(a)) File.SetAttributes(a, FileAttributes.Normal); File.Copy(de, a, true); return true; }
        catch { return false; }
    }

    // ---- mod.ini (formato INI simple) ----
    static Dictionary<string, string> LeerIni(string p)
    {
        var d = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
        if (!File.Exists(p)) return d;
        foreach (var l0 in File.ReadAllLines(p))
        {
            string l = l0.Trim(); int i = l.IndexOf('=');
            if (l.Length == 0 || l[0] == '[' || l[0] == ';' || i < 0) continue;
            d[l.Substring(0, i).Trim()] = l.Substring(i + 1).Trim();
        }
        return d;
    }
    static string Val(Dictionary<string, string> d, string k) { string v; return d.TryGetValue(k, out v) ? v : ""; }
    static bool Uno(Dictionary<string, string> d, string k) { return Val(d, k) == "1"; }

    // ¿algún OTRO mod instalado tiene clave=1 o lista el archivo 'rel'?
    static bool OtroModUsa(string clave, string rel)
    {
        if (!Directory.Exists(REG)) return false;
        foreach (var ini in Directory.GetFiles(REG, "*.ini"))
        {
            string otro = Path.GetFileNameWithoutExtension(ini);
            if (string.Equals(otro, id_, StringComparison.OrdinalIgnoreCase)) continue;
            if (clave != null && Uno(LeerIni(ini), clave)) return true;
            if (rel != null)
            {
                string lst = Path.Combine(REG, otro + ".lst");
                if (File.Exists(lst)) foreach (var l in File.ReadAllLines(lst)) if (string.Equals(l.Trim(), rel, StringComparison.OrdinalIgnoreCase)) return true;
            }
        }
        return false;
    }
    static bool OtroModTienePlugin(string pl)
    {
        if (!Directory.Exists(REG)) return false;
        foreach (var ini in Directory.GetFiles(REG, "*.ini"))
        {
            if (string.Equals(Path.GetFileNameWithoutExtension(ini), id_, StringComparison.OrdinalIgnoreCase)) continue;
            string v = "," + Val(LeerIni(ini), "plugins").ToLowerInvariant() + ",";
            if (v.Contains("," + pl.ToLowerInvariant() + ",")) return true;
        }
        return false;
    }

    // ---- buscar el juego ----
    static bool EsJuego(string d) { return File.Exists(Path.Combine(d, "cof.exe")); }
    static bool BuscarJuego()
    {
        var cands = new List<string>();
        try
        {
            using (var k = Registry.CurrentUser.OpenSubKey("Software\\Valve\\Steam"))
            {
                object v = k == null ? null : k.GetValue("SteamPath");
                if (v != null)
                {
                    string steam = v.ToString().Replace('/', '\\'); cands.Add(steam);
                    string vdf = Ruta(steam, "steamapps/libraryfolders.vdf");
                    if (File.Exists(vdf))
                        foreach (var l in File.ReadAllLines(vdf))
                        {
                            int p = l.IndexOf("\"path\""); if (p < 0) continue;
                            int a = l.IndexOf('"', p + 6); if (a < 0) continue; int b = l.IndexOf('"', a + 1); if (b < 0) continue;
                            cands.Add(l.Substring(a + 1, b - a - 1).Replace("\\\\", "\\"));
                        }
                }
            }
        }
        catch { }
        cands.Add("C:\\Program Files (x86)\\Steam");
        foreach (var c in cands) { string j = Ruta(c, "steamapps/common/Cry of Fear"); if (EsJuego(j)) { JUEGO = j; return true; } }
        Msg(T("Cry of Fear was not found automatically.\nChoose the game folder (in Steam: right click Cry of Fear > Manage > Browse local files).",
              "No encontré Cry of Fear automáticamente.\nElige la carpeta del juego (en Steam: clic derecho en Cry of Fear > Administrar > Ver archivos locales)."), MessageBoxIcon.Information);
        using (var dlg = new FolderBrowserDialog { Description = T("Cry of Fear folder", "Carpeta de Cry of Fear") })
            if (dlg.ShowDialog() == DialogResult.OK && EsJuego(dlg.SelectedPath)) { JUEGO = dlg.SelectedPath; return true; }
        return false;
    }
    static bool JuegoAbierto()
    {
        try { return Process.GetProcessesByName("cof").Length > 0 || Process.GetProcessesByName("CoFLaunchApp").Length > 0; } catch { return false; }
    }

    // ---- respaldo: solo la PRIMERA vez que algún mod reemplaza un archivo original ----
    static void Respaldar(string rel) { string j = Ruta(JUEGO, rel), r = Ruta(RESP, rel); if (File.Exists(j) && !File.Exists(r)) Copiar(j, r); }
    static void RestaurarOBorrar(string rel)
    {
        string j = Ruta(JUEGO, rel), r = Ruta(RESP, rel);
        try { if (File.Exists(j)) File.SetAttributes(j, FileAttributes.Normal); } catch { }
        try { if (File.Exists(r)) { File.Copy(r, j, true); File.Delete(r); } else if (File.Exists(j)) File.Delete(j); } catch { }
    }

    // ---- plugins.ini de Metamod ----
    static void Plugins(bool agregar)
    {
        string p = Ruta(JUEGO, "cryoffear/addons/metamod/plugins.ini");
        var lineas = new List<string>();
        if (File.Exists(p)) foreach (var l in File.ReadAllLines(p)) if (l.Trim().Length > 0) lineas.Add(l.TrimEnd('\r'));
        foreach (var t in plugins_.Split(new[] { ',' }, StringSplitOptions.RemoveEmptyEntries))
        {
            string lin = "win32 " + t;
            int k = lineas.FindIndex(x => string.Equals(x, lin, StringComparison.OrdinalIgnoreCase));
            if (agregar && k < 0) lineas.Add(lin);
            if (!agregar && k >= 0 && !OtroModTienePlugin(t)) lineas.RemoveAt(k);
        }
        Directory.CreateDirectory(Path.GetDirectoryName(p));
        var sb = new StringBuilder(); foreach (var l in lineas) sb.Append(l).Append("\r\n");
        File.WriteAllText(p, sb.ToString(), Encoding.Default);
    }
    // liblist.gam: el juego carga Metamod, y Metamod carga el juego (config.ini)
    static void Liblist(bool poner)
    {
        if (!poner) { RestaurarOBorrar("cryoffear/liblist.gam"); return; }
        Respaldar("cryoffear/liblist.gam");
        string p = Ruta(JUEGO, "cryoffear/liblist.gam"); if (!File.Exists(p)) return;
        var sb = new StringBuilder();
        foreach (var l in File.ReadAllText(p, Encoding.Default).Replace("\r\n", "\n").Split('\n'))
        {
            if (l.StartsWith("gamedll ", StringComparison.OrdinalIgnoreCase) || l.StartsWith("gamedll\t", StringComparison.OrdinalIgnoreCase)) sb.Append("gamedll \"addons/metamod/dlls/metamod.dll\"\r\n");
            else if (l.Length > 0) sb.Append(l).Append("\r\n");
        }
        File.WriteAllText(p, sb.ToString(), Encoding.Default);
    }

    // ---- parches de bytes: patches/parche_<dll>.txt -> "offset hex_original hex_nuevo" ("~offset" = zona del lanzador, sin verificar) ----
    static byte[] Hex(string h) { var b = new byte[h.Length / 2]; for (int i = 0; i < b.Length; i++) b[i] = byte.Parse(h.Substring(i * 2, 2), NumberStyles.HexNumber); return b; }
    static bool Parche(string dll, bool aplicar)
    {
        string pt = Ruta(AQUI, "patches/parche_" + dll + ".txt"), rel = "cryoffear/cl_dlls/" + dll, d = Ruta(JUEGO, rel);
        if (!File.Exists(pt) || !File.Exists(d)) return false;
        var offs = new List<long>(); var viejo = new List<byte[]>(); var nuevo = new List<byte[]>(); var libre = new List<bool>();
        foreach (var l in File.ReadAllLines(pt))
        {
            if (l.Length == 0 || l[0] == '#') continue;
            var c = l.Split(new[] { ' ', '\t' }, StringSplitOptions.RemoveEmptyEntries); if (c.Length != 3) continue;
            bool lb = c[0][0] == '~'; libre.Add(lb); offs.Add(long.Parse(lb ? c[0].Substring(1) : c[0], NumberStyles.HexNumber));
            viejo.Add(Hex(c[1])); nuevo.Add(Hex(c[2]));
        }
        byte[] b = File.ReadAllBytes(d);
        for (int i = 0; i < offs.Count; i++)   // comprobar TODO antes de escribir nada
        {
            if (offs[i] + viejo[i].Length > b.Length) return false;
            if (libre[i]) continue;
            byte[] esperado = aplicar ? viejo[i] : nuevo[i], destino = aplicar ? nuevo[i] : viejo[i];
            if (!Igual(b, offs[i], esperado) && !Igual(b, offs[i], destino)) return false;
        }
        if (aplicar) Respaldar(rel);
        for (int i = 0; i < offs.Count; i++) Array.Copy(aplicar ? nuevo[i] : viejo[i], 0, b, offs[i], viejo[i].Length);
        File.SetAttributes(d, FileAttributes.Normal); File.WriteAllBytes(d, b);
        if (!aplicar) { string r = Ruta(RESP, rel); if (File.Exists(r)) File.Delete(r); }
        return true;
    }
    static bool Igual(byte[] b, long o, byte[] x) { for (int i = 0; i < x.Length; i++) if (b[o + i] != x[i]) return false; return true; }

    // borra las carpetas vacías (de abajo hacia arriba); nunca borra archivos
    static void Podar(string dir)
    {
        if (!Directory.Exists(dir)) return;
        foreach (var s in Directory.GetDirectories(dir)) Podar(s);
        try { if (Directory.GetFileSystemEntries(dir).Length == 0) Directory.Delete(dir); } catch { }
    }
    static void PodarPadres(string rel)
    {
        string t = Path.GetDirectoryName(Ruta(JUEGO, rel));
        while (t != null && t.Length > JUEGO.Length)
        {
            try { if (Directory.GetFileSystemEntries(t).Length > 0) break; Directory.Delete(t); } catch { break; }
            t = Path.GetDirectoryName(t);
        }
    }

    [STAThread]
    static int Main(string[] args)
    {
        ES = CultureInfo.CurrentUICulture.TwoLetterISOLanguageName == "es";
        AQUI = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\', '/');
        string ini = Path.Combine(AQUI, "mod.ini");
        if (!File.Exists(ini)) Fallo(T("mod.ini is missing next to this program. Extract the whole zip first.", "Falta mod.ini junto a este programa. Descomprime el zip completo primero."));
        var mi = LeerIni(ini);
        id_ = Val(mi, "id"); nombre_ = Val(mi, "name"); plugins_ = Val(mi, "plugins"); parches_ = Val(mi, "patches");
        capa_ = Uno(mi, "layer"); metamod_ = Uno(mi, "metamod"); lanzador_ = Uno(mi, "launcher");
        if (args.Length > 0 && EsJuego(args[0])) JUEGO = args[0];   // carpeta dada (pruebas o usuarios avanzados)
        else if (!BuscarJuego()) Fallo(T("Cry of Fear folder not found.", "No encontré la carpeta de Cry of Fear."));
        if (JuegoAbierto()) Fallo(T("Close Cry of Fear first, then run this again.", "Cierra Cry of Fear primero y vuelve a ejecutar esto."));
        REG = Path.Combine(JUEGO, "cof_mods_instalados"); RESP = Path.Combine(REG, "respaldo"); Directory.CreateDirectory(REG);
        string miLst = Path.Combine(REG, id_ + ".lst"), miIni = Path.Combine(REG, id_ + ".ini");
        var parches = parches_.Split(new[] { ',' }, StringSplitOptions.RemoveEmptyEntries);
#if !DESINSTALAR
        string files = Path.Combine(AQUI, "files");
        if (capa_) { string o = Path.Combine(JUEGO, "opengl32.dll"), g = Path.Combine(JUEGO, "cof_gl.dll"); if (!File.Exists(g) && File.Exists(o) && !OtroModUsa("layer", null)) File.Copy(o, g, false); }
        if (lanzador_) { string o = Path.Combine(JUEGO, "CoFLaunchApp.exe"), g = Path.Combine(JUEGO, "CoFLaunchApp_original.exe"); if (!File.Exists(g) && File.Exists(o)) File.Copy(o, g, false); }
        // parches primero: si la versión del juego no calza, no se toca nada
        foreach (var t in parches)
            if (!Parche(t, true)) Fallo(string.Format(T("{0} is not the expected version (Steam update or another mod?).\nNothing was changed. Verify the game files in Steam and try again.",
                                                        "{0} no es la versión esperada (¿actualización de Steam u otro mod?).\nNo se cambió nada. Verifica los archivos del juego en Steam y vuelve a intentarlo."), t));
        var lista = new StringBuilder(); int copiados = 0;
        foreach (var de in Directory.GetFiles(files, "*", SearchOption.AllDirectories))
        {
            string rel = de.Substring(files.Length + 1).Replace('/', '\\');
            if (!OtroModUsa(null, rel)) Respaldar(rel);   // si otro mod ya lo puso, el respaldo es el original
            if (!Copiar(de, Path.Combine(JUEGO, rel))) Fallo(T("Could not copy:\n", "No se pudo copiar:\n") + Path.Combine(JUEGO, rel));
            lista.Append(rel).Append("\n"); copiados++;
        }
        try { File.WriteAllText(miLst, lista.ToString()); } catch { Fallo(T("Cannot write in the game folder.", "No puedo escribir en la carpeta del juego.")); }
        if (metamod_) Liblist(true);
        if (plugins_.Length > 0) Plugins(true);
        File.Copy(ini, miIni, true);
        Msg(string.Format(T("{0} installed ({1} files).\nOpen Cry of Fear from Steam.\nTo remove it, run Uninstall.exe.", "{0} instalado ({1} archivos).\nAbre Cry of Fear desde Steam.\nPara quitarlo, ejecuta Uninstall.exe."), nombre_, copiados), MessageBoxIcon.Information);
#else
        if (!File.Exists(miLst)) { Msg(T("This mod is not installed.", "Este mod no está instalado."), MessageBoxIcon.Information); return 0; }
        if (plugins_.Length > 0) Plugins(false);
        foreach (var t in parches) Parche(t, false);
        foreach (var l0 in File.ReadAllLines(miLst)) { string l = l0.Trim(); if (l.Length > 0 && !OtroModUsa(null, l)) { RestaurarOBorrar(l); PodarPadres(l); } }
        File.Delete(miLst); File.Delete(miIni);   // desde aquí este mod ya no cuenta como instalado
        if (metamod_ && !OtroModUsa("metamod", null)) Liblist(false);
        if (capa_ && !OtroModUsa("layer", null)) { string g = Path.Combine(JUEGO, "cof_gl.dll"); if (File.Exists(g)) File.Delete(g); }
        if (lanzador_ && !OtroModUsa("launcher", null)) { string g = Path.Combine(JUEGO, "CoFLaunchApp_original.exe"); if (File.Exists(g)) File.Delete(g); }
        { string pi = Ruta(JUEGO, "cryoffear/addons/metamod/plugins.ini"); if (File.Exists(pi) && new FileInfo(pi).Length == 0) File.Delete(pi); }
        Podar(RESP); try { if (Directory.GetFileSystemEntries(REG).Length == 0) Directory.Delete(REG); } catch { }
        Msg(string.Format(T("{0} removed. The game files it replaced were restored.", "{0} quitado. Se restauraron los archivos del juego que había reemplazado."), nombre_), MessageBoxIcon.Information);
#endif
        return 0;
    }
}
