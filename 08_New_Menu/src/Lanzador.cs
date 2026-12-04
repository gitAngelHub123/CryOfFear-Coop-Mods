// © Angel — Lanzador nuevo para Cry of Fear (reemplaza CoFLaunchApp.exe)
// Las imágenes y sonidos se leen del lanzador original del jugador (CoFLaunchApp_original.exe);
// este programa no trae ningún archivo del juego.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.Globalization;
using System.IO;
using System.Media;
using System.Reflection;
using System.Resources;
using System.Runtime.InteropServices;
using System.Windows.Forms;
using Microsoft.Win32;

namespace CoFLanzador
{
    static class Programa
    {
        [STAThread]
        static void Main(string[] args)
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Environment.CurrentDirectory = Path.GetDirectoryName(Assembly.GetExecutingAssembly().Location);
            if (args.Length > 0 && args[0] == "--nombre-steam")
            {
                // Proceso aparte: si steam_api falla, solo muere este proceso y no el lanzador
                string n = Ventana.NombreSteamDirecto();
                if (n != null) File.WriteAllText(Path.Combine(Path.GetTempPath(), "cof_nombre.txt"), n, System.Text.Encoding.UTF8);
                return;
            }
            Application.Run(new Ventana(args));
        }
    }

    // ---------- Textos (español si el sistema está en español, si no inglés) ----------
    static class T
    {
        static readonly bool Es = true; // siempre en español (pedido del usuario)
        public static string S(string es, string en) { return Es ? es : en; }
    }

    // ---------- Ajustes: mismo lugar del registro que usa el juego ----------
    static class Ajustes
    {
        const string Clave = "SOFTWARE\\Valve\\Cry of Fear\\Settings";

        public static int Int(string nombre, int def)
        {
            try
            {
                using (var k = Registry.CurrentUser.OpenSubKey(Clave))
                {
                    object v = k == null ? null : k.GetValue(nombre);
                    if (v is int) return (int)v;
                    int r; if (v != null && int.TryParse(v.ToString(), out r)) return r;
                }
            }
            catch { }
            return def;
        }

        public static string Str(string nombre, string def)
        {
            try
            {
                using (var k = Registry.CurrentUser.OpenSubKey(Clave))
                {
                    object v = k == null ? null : k.GetValue(nombre);
                    if (v != null) return v.ToString();
                }
            }
            catch { }
            return def;
        }

        public static void Poner(string nombre, object valor)
        {
            try
            {
                using (var k = Registry.CurrentUser.CreateSubKey(Clave))
                    k.SetValue(nombre, valor, valor is int ? RegistryValueKind.DWord : RegistryValueKind.String);
            }
            catch { }
        }
    }

    // ---------- Recursos del lanzador original instalado ----------
    static class Originales
    {
        static ResourceManager rm;

        public static void Registro(string t)
        {
            try { File.AppendAllText("lanzador.log", DateTime.Now.ToString("HH:mm:ss ") + t + Environment.NewLine); } catch { }
        }
        static bool intentado;

        static ResourceManager Rm()
        {
            if (intentado) return rm;
            intentado = true;
            foreach (var nombre in new[] { "CoFLaunchApp_original.exe", "CoFLaunchApp.orig.exe" })
            {
                try
                {
                    if (!File.Exists(nombre)) continue;
                    var asm = Assembly.LoadFrom(Path.GetFullPath(nombre));
                    rm = new ResourceManager("CoFLaunchApp.Properties.Resources", asm);
                    rm.GetObject("header");
                    return rm;
                }
                catch (Exception e) { rm = null; Registro("recursos: " + e); }
            }
            return null;
        }

        public static Image Imagen(string n)
        {
            try { var r = Rm(); return r == null ? null : r.GetObject(n) as Image; } catch (Exception e) { Registro("imagen " + n + ": " + e); return null; }
        }

        public static SoundPlayer Sonido(string n)
        {
            try
            {
                var r = Rm();
                var s = r == null ? null : r.GetObject(n) as Stream;
                if (s == null) return null;
                var p = new SoundPlayer(s);
                p.Load();
                return p;
            }
            catch { return null; }
        }
    }

    // ---------- Arte del juego instalado (TGA) ----------
    static class ArteJuego
    {
        public static Bitmap Tga(string ruta)
        {
            try
            {
                var d = File.ReadAllBytes(ruta);
                int idLen = d[0], tipo = d[2], w = d[12] | d[13] << 8, h = d[14] | d[15] << 8, bpp = d[16] / 8;
                bool arriba = (d[17] & 0x20) != 0;
                if ((tipo != 2 && tipo != 10) || bpp < 3) return null;
                int pos = 18 + idLen + (d[1] == 1 ? (d[5] | d[6] << 8) * (d[7] / 8) : 0);
                var px = new byte[w * h * bpp];
                if (tipo == 2) Array.Copy(d, pos, px, 0, px.Length);
                else
                    for (int o = 0; o < px.Length;)
                    {
                        int c = d[pos++], n = (c & 0x7f) + 1;
                        if ((c & 0x80) != 0) { for (int k = 0; k < n; k++) { Array.Copy(d, pos, px, o, bpp); o += bpp; } pos += bpp; }
                        else { Array.Copy(d, pos, px, o, n * bpp); o += n * bpp; pos += n * bpp; }
                    }
                var bmp = new Bitmap(w, h, System.Drawing.Imaging.PixelFormat.Format32bppArgb);
                var bd = bmp.LockBits(new Rectangle(0, 0, w, h), System.Drawing.Imaging.ImageLockMode.WriteOnly, bmp.PixelFormat);
                var fila = new byte[w * 4];
                for (int y = 0; y < h; y++)
                {
                    int sy = arriba ? y : h - 1 - y;
                    for (int x = 0; x < w; x++)
                    {
                        int i = (sy * w + x) * bpp;
                        fila[x * 4] = px[i]; fila[x * 4 + 1] = px[i + 1]; fila[x * 4 + 2] = px[i + 2];
                        fila[x * 4 + 3] = bpp == 4 ? px[i + 3] : (byte)255;
                    }
                    Marshal.Copy(fila, 0, (IntPtr)((long)bd.Scan0 + y * bd.Stride), fila.Length);
                }
                bmp.UnlockBits(bd);
                return bmp;
            }
            catch { return null; }
        }

        // Fondo del menú del juego: 4x3 mosaicos de 256 en resource/background
        public static Bitmap FondoMenu()
        {
            string b = Path.Combine("cryoffear", Path.Combine("resource", "background"));
            if (!File.Exists(Path.Combine(b, "1024_1_a_loaded.tga"))) return null;
            var c = new Bitmap(1024, 768);
            using (var g = Graphics.FromImage(c))
            {
                g.Clear(Color.Black);
                for (int f = 1; f <= 3; f++)
                    for (int k = 0; k < 4; k++)
                        using (var t = Tga(Path.Combine(b, "1024_" + f + "_" + "abcd"[k] + "_loaded.tga")))
                            if (t != null) g.DrawImage(t, k * 256, (f - 1) * 256, 256, 256);
            }
            return c;
        }
    }

    // ---------- Un elemento clicable dibujado a mano ----------
    class Boton
    {
        public RectangleF Area;
        public string Texto, Nota;
        public bool Grande, Apagado, Primario;
        public Action Accion;
    }

    class Ventana : Form
    {
        [DllImport("user32.dll")] static extern bool ReleaseCapture();
        [DllImport("user32.dll")] static extern IntPtr SendMessage(IntPtr h, int m, int w, int l);

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
        struct DEVMODE
        {
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string dmDeviceName;
            public short dmSpecVersion, dmDriverVersion, dmSize, dmDriverExtra;
            public int dmFields, dmPositionX, dmPositionY, dmDisplayOrientation, dmDisplayFixedOutput;
            public short dmColor, dmDuplex, dmYResolution, dmTTOption, dmCollate;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string dmFormName;
            public short dmLogPixels;
            public int dmBitsPerPel, dmPelsWidth, dmPelsHeight, dmDisplayFlags, dmDisplayFrequency;
            public int dmICMMethod, dmICMIntent, dmMediaType, dmDitherType, dmReserved1, dmReserved2, dmPanningWidth, dmPanningHeight;
        }
        [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern bool EnumDisplaySettings(string dev, int modo, ref DEVMODE dm);

        // Paleta de las maquetas
        static readonly Color Fondo = Color.FromArgb(11, 11, 12);
        static readonly Color Hueso = Color.FromArgb(217, 212, 199);
        static readonly Color Apagado = Color.FromArgb(163, 158, 146);
        static readonly Color Tenue = Color.FromArgb(90, 87, 80);
        static readonly Color Rojo = Color.FromArgb(143, 29, 29);

        readonly string[] argsExtra;
        readonly PrivateFontCollection fuentes = new PrivateFontCollection();
        FontFamily maquina;
        Font fTitulo, fGrande, fMenu, fChica, fNota;
        Image arte, logo;
        SoundPlayer musica, clic, roce;

        string pantalla = "inicio";
        readonly List<Boton> botones = new List<Boton>();
        Boton encima;

        // Opciones
        readonly List<Size> resoluciones = new List<Size>();
        int iRes, fpsMax;
        bool ventana, menu2D, conMusica;
        int iIdioma;
        static readonly string[] IdiomasCod = { "es", "en", "fr", "de", "nl", "sv", "no" };
        static readonly string[] IdiomasNom = { "Español", "English", "Français", "Deutsch", "Nederlands", "Svenska", "Norsk" };
        static readonly int[] IdiomasNum = { 6, 1, 3, 4, 2, 7, 5 };
        int modo; // 0 pantalla completa, 1 ventana, 2 ventana sin bordes
        static readonly int[] OpcionesFps = { 0, 60, 100, 144, 200 };
        TextBox cajaParams;
        string aviso;

        public Ventana(string[] args)
        {
            argsExtra = args;
            Text = "Cry of Fear";
            FormBorderStyle = FormBorderStyle.None;
            StartPosition = FormStartPosition.CenterScreen;
            ClientSize = new Size(960, 540);
            BackColor = Fondo;
            DoubleBuffered = true;
            try { Icon = Icon.ExtractAssociatedIcon(File.Exists("CoFLaunchApp_original.exe") ? "CoFLaunchApp_original.exe" : "cof.exe"); } catch { }

            CargarFuentes();
            arte = ArteJuego.FondoMenu();
            logo = ArteJuego.Tga(Path.Combine("cryoffear", "gfx/vgui/menu_logo.tga"));
            clic = Originales.Sonido("_3d_click");
            roce = Originales.Sonido("_3d_rollover");
            musica = Originales.Sonido("bg_music");

            CargarOpciones();
            if (conMusica && musica != null) try { musica.PlayLooping(); } catch { }

            cajaParams = new TextBox
            {
                BorderStyle = BorderStyle.FixedSingle,
                BackColor = Color.FromArgb(22, 22, 24),
                ForeColor = Hueso,
                Font = new Font("Segoe UI", 10f),
                Visible = false
            };
            Controls.Add(cajaParams);
            Armar();
            // modo prueba de luces (lo usa prueba-halos.sh): entra solo al juego
            if (File.Exists("cof_prueba_halos.txt")) Shown += (o, e) => BeginInvoke(new MethodInvoker(Jugar));
            string cap = Environment.GetEnvironmentVariable("LANZADOR_CAPTURA");
            if (!string.IsNullOrEmpty(cap))
                Shown += (o, e) =>
                {
                    foreach (var p in new[] { "inicio", "opciones", "partidas" })
                    {
                        Ir(p); Refresh();
                        using (var bmp = new Bitmap(ClientSize.Width, ClientSize.Height))
                        {
                            DrawToBitmap(bmp, new Rectangle(Point.Empty, ClientSize));
                            bmp.Save(Path.Combine(cap, p + ".png"));
                        }
                    }
                    Close();
                };
        }

        FontFamily Familia(string recurso, string nombre, FontFamily otra)
        {
            try
            {
                using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream(recurso))
                {
                    var datos = new byte[s.Length];
                    s.Read(datos, 0, datos.Length);
                    IntPtr p = Marshal.AllocCoTaskMem(datos.Length);
                    Marshal.Copy(datos, 0, p, datos.Length);
                    fuentes.AddMemoryFont(p, datos.Length);
                }
                foreach (var f in fuentes.Families) if (f.Name.StartsWith(nombre)) return f;
            }
            catch { }
            return otra;
        }

        void CargarFuentes()
        {
            maquina = Familia("SpecialElite.ttf", "Special Elite", new FontFamily(GenericFontFamilies.Serif));
            var inter = Familia("Inter-Regular.ttf", "Inter", new FontFamily(GenericFontFamilies.SansSerif));
            Familia("Inter-SemiBold.ttf", "Inter", inter);
            fTitulo = new Font(inter, 40f, FontStyle.Bold, GraphicsUnit.Pixel);
            fGrande = new Font(inter, 30f, FontStyle.Bold, GraphicsUnit.Pixel);
            fMenu = new Font(inter, 17f, GraphicsUnit.Pixel);
            fChica = new Font(inter, 14f, GraphicsUnit.Pixel);
            fNota = new Font(inter, 12f, GraphicsUnit.Pixel);
        }

        // ---------- Opciones ----------
        void CargarOpciones()
        {
            var vistas = new HashSet<long>();
            var dm = new DEVMODE { dmSize = (short)Marshal.SizeOf(typeof(DEVMODE)) };
            for (int i = 0; EnumDisplaySettings(null, i, ref dm); i++)
            {
                if (dm.dmPelsWidth < 800 || dm.dmPelsHeight < 600 || dm.dmBitsPerPel < 32) continue;
                if (vistas.Add(((long)dm.dmPelsWidth << 32) | (uint)dm.dmPelsHeight))
                    resoluciones.Add(new Size(dm.dmPelsWidth, dm.dmPelsHeight));
            }
            if (resoluciones.Count == 0)
                foreach (var s in new[] { "800x600", "1024x768", "1280x720", "1280x1024", "1366x768", "1600x900", "1920x1080", "2560x1440" })
                {
                    var p = s.Split('x');
                    resoluciones.Add(new Size(int.Parse(p[0]), int.Parse(p[1])));
                }
            resoluciones.Sort((a, b) => a.Width != b.Width ? a.Width.CompareTo(b.Width) : a.Height.CompareTo(b.Height));

            int w = Ajustes.Int("ScreenWidth", Screen.PrimaryScreen.Bounds.Width);
            int h = Ajustes.Int("ScreenHeight", Screen.PrimaryScreen.Bounds.Height);
            iRes = resoluciones.FindIndex(r => r.Width == w && r.Height == h);
            if (iRes < 0) { resoluciones.Add(new Size(w, h)); iRes = resoluciones.Count - 1; }
            ventana = Ajustes.Int("ScreenWindowed", 0) == 1;
            modo = Ajustes.Int("LanzadorModo", ventana ? 1 : 0);
            iIdioma = Array.IndexOf(IdiomasNum, LeerIdiomaJuego()); if (iIdioma < 0) iIdioma = 1;
            menu2D = false; // el menú 2D se quitó: siempre menú 3D
            fpsMax = Ajustes.Int("LanzadorFpsMax", 0);
            conMusica = Ajustes.Int("LanzadorMusica", 1) == 1;
        }

        void GuardarOpciones()
        {
            var r = resoluciones[iRes];
            Ajustes.Poner("ScreenWidth", r.Width);
            Ajustes.Poner("ScreenHeight", r.Height);
            ventana = modo != 0;
            Ajustes.Poner("ScreenWindowed", ventana ? 1 : 0);
            Ajustes.Poner("LanzadorModo", modo);
            Ajustes.Poner("ScreenBPP", 32);
            Ajustes.Poner("NO3DMENUCOF", menu2D ? "true" : "false");
            Ajustes.Poner("LanzadorFpsMax", fpsMax);
            Ajustes.Poner("LanzadorMusica", conMusica ? 1 : 0);
            Ajustes.Poner("LanzadorParametros", cajaParams.Text.Trim());
        }

        [DllImport("user32.dll")] static extern int SetWindowLong(IntPtr h, int i, int v);
        [DllImport("user32.dll")] static extern int GetWindowLong(IntPtr h, int i);
        [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr h, IntPtr d, int x, int y, int w, int hh, uint f);

        // Ventana sin bordes: el motor no la trae, así que esperamos su ventana y le quitamos el marco
        static void QuitarBordes(Process juego)
        {
            var pant = Screen.PrimaryScreen.Bounds;
            IntPtr arreglada = IntPtr.Zero;
            var fin = DateTime.Now.AddMinutes(3);
            while (DateTime.Now < fin)
            {
                System.Threading.Thread.Sleep(500);
                try { juego.Refresh(); if (juego.HasExited) return; } catch { return; }
                IntPtr h = juego.MainWindowHandle;
                if (h == IntPtr.Zero) continue;
                int estilo = GetWindowLong(h, -16);
                if ((estilo & 0x00C00000) != 0 || h != arreglada) // WS_CAPTION
                {
                    SetWindowLong(h, -16, (int)((estilo & ~0x00CF0000) | 0x80000000)); // WS_POPUP, sin marco
                    SetWindowPos(h, IntPtr.Zero, pant.X, pant.Y, pant.Width, pant.Height, 0x0020 | 0x0040); // FRAMECHANGED|SHOWWINDOW
                    if (h == arreglada) continue;
                    arreglada = h;
                    fin = DateTime.Now.AddSeconds(20); // vigilar un rato por si el juego recrea la ventana
                }
            }
        }

        // ---------- Nombre de Steam: el juego deja "Unknown"; se lo pedimos a Steam (steam_api.dll del juego) ----------
        [DllImport("steam_api.dll", CallingConvention = CallingConvention.Cdecl)] static extern bool SteamAPI_Init();
        [DllImport("steam_api.dll", CallingConvention = CallingConvention.Cdecl)] static extern void SteamAPI_Shutdown();
        [DllImport("steam_api.dll", CallingConvention = CallingConvention.Cdecl)] static extern IntPtr SteamFriends();
        [UnmanagedFunctionPointer(CallingConvention.ThisCall)] delegate IntPtr GetPersonaNameFn(IntPtr self);

        internal static string NombreSteamDirecto()
        {
            try
            {
                if (!SteamAPI_Init()) return null;
                try
                {
                    IntPtr f = SteamFriends(); if (f == IntPtr.Zero) return null;
                    IntPtr vt = Marshal.ReadIntPtr(f);
                    var fn = (GetPersonaNameFn)Marshal.GetDelegateForFunctionPointer(Marshal.ReadIntPtr(vt), typeof(GetPersonaNameFn));
                    IntPtr p = fn(f); if (p == IntPtr.Zero) return null;
                    var bytes = new List<byte>(); for (int i = 0; i < 128; i++) { byte b = Marshal.ReadByte(p, i); if (b == 0) break; bytes.Add(b); }
                    string n = System.Text.Encoding.UTF8.GetString(bytes.ToArray()).Replace("\"", "'").Trim();
                    return n.Length > 0 ? n : null;
                }
                finally { SteamAPI_Shutdown(); }
            }
            catch (Exception e) { Originales.Registro("steam: " + e.Message); return null; }
        }

        // Nombre de la cuenta activa, leído de Steam/config/loginusers.vdf (sin tocar steam_api)
        static string NombreSteam()
        {
            var rutas = new List<string>();
            string lin = Environment.GetEnvironmentVariable("STEAM_COMPAT_CLIENT_INSTALL_PATH");
            if (!string.IsNullOrEmpty(lin)) rutas.Add("Z:" + lin.Replace('/', '\\'));
            try { using (var k = Registry.CurrentUser.OpenSubKey("Software\\Valve\\Steam")) { object v = k == null ? null : k.GetValue("SteamPath"); if (v != null) rutas.Add(v.ToString().Replace('/', '\\')); } } catch { }
            foreach (var r in rutas)
            {
                try
                {
                    string f = Path.Combine(Path.Combine(r, "config"), "loginusers.vdf");
                    if (!File.Exists(f)) continue;
                    string t = File.ReadAllText(f, System.Text.Encoding.UTF8);
                    string elegido = null, primero = null;
                    foreach (System.Text.RegularExpressions.Match m in System.Text.RegularExpressions.Regex.Matches(t, "\"\\d{17}\"\\s*\\{([^}]*)\\}"))
                    {
                        var nom = System.Text.RegularExpressions.Regex.Match(m.Groups[1].Value, "\"PersonaName\"\\s*\"([^\"]*)\"");
                        if (!nom.Success) continue;
                        if (primero == null) primero = nom.Groups[1].Value;
                        if (System.Text.RegularExpressions.Regex.IsMatch(m.Groups[1].Value, "\"(MostRecent|mostrecent)\"\\s*\"1\"")) elegido = nom.Groups[1].Value;
                    }
                    string n = (elegido ?? primero ?? "").Trim();
                    if (n.Length > 0) return n;
                }
                catch (Exception e) { Originales.Registro("steam: " + e.Message); }
            }
            Originales.Registro("steam: no encontré loginusers.vdf");
            return null;
        }

        static void PonerEnCfg(string clave, string valor)
        {
            try
            {
                var lineas = new List<string>(File.ReadAllLines(Cfg));
                int i = lineas.FindIndex(l => l.StartsWith(clave + " "));
                string nueva = clave + " \"" + valor + "\"";
                if (i >= 0) lineas[i] = nueva; else lineas.Add(nueva);
                File.WriteAllLines(Cfg, lineas.ToArray());
            }
            catch { }
        }

        // ---------- Idioma: cof_subtitlelanguage en config.cfg + paquete de menús ----------
        string nombreSteam;
        static string Cfg { get { return Path.Combine("cryoffear", "config.cfg"); } }

        static int LeerIdiomaJuego()
        {
            try
            {
                foreach (var l in File.ReadAllLines(Cfg))
                    if (l.StartsWith("cof_subtitlelanguage"))
                    {
                        int n; if (int.TryParse(l.Replace("cof_subtitlelanguage", "").Trim().Trim('"'), out n)) return n == 0 ? 1 : n;
                    }
            }
            catch { }
            return 1;
        }

        void AplicarIdioma()
        {
            int num = IdiomasNum[iIdioma];
            try
            {
                var lineas = new List<string>(File.ReadAllLines(Cfg));
                int i = lineas.FindIndex(l => l.StartsWith("cof_subtitlelanguage"));
                string nueva = "cof_subtitlelanguage \"" + num + "\"";
                if (i >= 0) lineas[i] = nueva; else lineas.Add(nueva);
                File.WriteAllLines(Cfg, lineas.ToArray());
            }
            catch { }
            string paquete = Path.Combine(Path.Combine("cryoffear", "cof_idiomas"), IdiomasCod[iIdioma]);
            Copiar(paquete, "cryoffear");
            // el juego lee las opciones avanzadas del user.scr de la carpeta raíz
            try { if (File.Exists(Path.Combine(paquete, "user.scr"))) File.Copy(Path.Combine(paquete, "user.scr"), "user.scr", true); } catch { }
        }

        static void Copiar(string desde, string hacia)
        {
            if (!Directory.Exists(desde)) return;
            foreach (var f in Directory.GetFiles(desde))
                try { File.Copy(f, Path.Combine(hacia, Path.GetFileName(f)), true); } catch { }
            foreach (var d in Directory.GetDirectories(desde))
            {
                string dst = Path.Combine(hacia, Path.GetFileName(d));
                Directory.CreateDirectory(dst);
                Copiar(d, dst);
            }
        }

        // ---------- Acciones ----------
        void Jugar()
        {
            GuardarOpciones();
            AplicarIdioma();
            nombreSteam = NombreSteam(); if (nombreSteam != null) PonerEnCfg("name", nombreSteam);
            var r = modo == 2 ? Screen.PrimaryScreen.Bounds.Size : resoluciones[iRes];
            // Base igual al lanzador original (sin -no3dmenu: siempre menú 3D)
            string a = " -basedir cryoffear -game cryoffear -hw -heapsize 1536000";
            foreach (var x in argsExtra) a += " " + (x.IndexOf(' ') >= 0 ? "\"" + x + "\"" : x);
            a += ventana ? " -windowed" : " -fullscreen";
            a += " -w " + r.Width + " -h " + r.Height;
            if ((double)r.Width / r.Height > 1.4) a += " -widescreen";
            if (fpsMax > 0) a += " +fps_max " + fpsMax;
            // el motor pisa el nombre con "Unknown" si no logra leerlo de Steam: se lo damos al final
            if (nombreSteam != null) a += " +name \"" + nombreSteam.Replace("\"", "") + "\"";
            string extra = Ajustes.Str("LanzadorParametros", "");
            if (extra.Length > 0) a += " " + extra;
            try
            {
                var juego = Process.Start(new ProcessStartInfo("cof.exe", a) { UseShellExecute = false, WorkingDirectory = Environment.CurrentDirectory });
                if (musica != null) musica.Stop();
                if (clic != null) clic.PlaySync();
                if (modo == 2) { Hide(); QuitarBordes(juego); }
                Close();
            }
            catch (Exception e)
            {
                MessageBox.Show(this, T.S("No se pudo abrir cof.exe:\n", "Could not start cof.exe:\n") + e.Message, "Cry of Fear");
            }
        }

        void Restablecer(string que)
        {
            bool partidas = que == "-save";
            string pregunta = partidas
                ? T.S("Esto borra TODAS tus partidas guardadas.\n¿Seguro?", "This deletes ALL your saved games.\nAre you sure?")
                : T.S("Esto borra todos tus desbloqueos.\n¿Seguro?", "This resets all your unlockables.\nAre you sure?");
            if (MessageBox.Show(this, pregunta, "Cry of Fear", MessageBoxButtons.OKCancel, MessageBoxIcon.Warning) != DialogResult.OK) return;
            try
            {
                string dir = Path.Combine(Environment.CurrentDirectory, "cryoffear");
                Process.Start(new ProcessStartInfo(Path.Combine(dir, "StatsReset.exe"), que) { UseShellExecute = false, WorkingDirectory = dir });
                aviso = partidas ? T.S("Partidas borradas.", "Saves deleted.") : T.S("Desbloqueos borrados.", "Unlockables reset.");
            }
            catch (Exception e) { aviso = e.Message; }
            Armar();
        }

        void AbrirCarpeta(string carpeta)
        {
            try { Process.Start("explorer.exe", "\"" + Path.Combine(Environment.CurrentDirectory, carpeta) + "\""); } catch { }
        }

        void Ir(string p) { pantalla = p; aviso = null; Armar(); }

        // ---------- Armado de cada pantalla ----------
        Boton Agregar(float x, float y, float w, float h, string texto, Action acc, string nota = null)
        {
            var b = new Boton { Area = new RectangleF(x, y, w, h), Texto = texto, Accion = acc, Nota = nota };
            botones.Add(b);
            return b;
        }

        void Armar()
        {
            botones.Clear();
            encima = null;
            cajaParams.Visible = false;
            Agregar(ClientSize.Width - 44, 8, 36, 30, "✕", Close).Nota = "cerrar";

            if (pantalla == "inicio")
            {
                var j = Agregar(56, 200, 260, 56, T.S("JUGAR", "PLAY"), Jugar);
                j.Grande = true; j.Primario = true;
                float y = 300, x = 56, w = 520;
                string[] modos = { T.S("Pantalla completa", "Fullscreen"), T.S("Ventana", "Windowed"), T.S("Ventana sin bordes", "Borderless window") };
                var r = modo == 2 ? Screen.PrimaryScreen.Bounds.Size : resoluciones[iRes];
                Fila(ref y, x, w, T.S("Resolución", "Resolution"), r.Width + " × " + r.Height + (modo == 2 ? T.S("  (escritorio)", "  (desktop)") : ""),
                    d => { if (modo != 2) iRes = (iRes + d + resoluciones.Count) % resoluciones.Count; });
                Fila(ref y, x, w, T.S("Modo", "Mode"), modos[modo], d => modo = (modo + d + 3) % 3);
                Fila(ref y, x, w, T.S("Idioma", "Language"), IdiomasNom[iIdioma], d => iIdioma = (iIdioma + d + IdiomasNom.Length) % IdiomasNom.Length);
                GuardarOpciones();
            }
            else if (pantalla == "opciones")
            {
                float y = 150, x = 56, w = 560;
                var r = resoluciones[iRes];
                Fila(ref y, x, w, T.S("Resolución", "Resolution"), r.Width + " × " + r.Height,
                    d => iRes = (iRes + d + resoluciones.Count) % resoluciones.Count);
                Fila(ref y, x, w, T.S("Modo de pantalla", "Display mode"), ventana ? T.S("Ventana", "Windowed") : T.S("Pantalla completa", "Fullscreen"),
                    d => ventana = !ventana);
                Fila(ref y, x, w, T.S("Menú del juego", "Game menu"), menu2D ? "2D" : "3D", d => menu2D = !menu2D);
                int i = Array.IndexOf(OpcionesFps, fpsMax); if (i < 0) i = 0;
                Fila(ref y, x, w, T.S("Límite de FPS", "FPS limit"), fpsMax == 0 ? T.S("Por defecto", "Default") : fpsMax.ToString(),
                    d => { int k = Array.IndexOf(OpcionesFps, fpsMax); if (k < 0) k = 0; fpsMax = OpcionesFps[(k + d + OpcionesFps.Length) % OpcionesFps.Length]; });
                y += 14;
                cajaParams.Bounds = new Rectangle((int)x + 230, (int)y, (int)w - 230, 26);
                if (!cajaParams.Visible && cajaParams.Tag == null) { cajaParams.Text = Ajustes.Str("LanzadorParametros", ""); cajaParams.Tag = 1; }
                cajaParams.Visible = true;

                Agregar(56, ClientSize.Height - 74, 170, 40, T.S("Restablecer", "Reset"), () =>
                {
                    var p = Screen.PrimaryScreen.Bounds.Size;
                    iRes = resoluciones.FindIndex(s => s == p); if (iRes < 0) iRes = 0;
                    ventana = false; menu2D = false; fpsMax = 0; cajaParams.Text = "";
                    Armar();
                }).Nota = "caja";
                var g = Agregar(240, ClientSize.Height - 74, 220, 40, T.S("Guardar y volver", "Save and back"), () => { GuardarOpciones(); Ir("inicio"); });
                g.Nota = "caja"; g.Primario = true;
            }
            else if (pantalla == "partidas")
            {
                float y = 160;
                Agregar(56, y, 420, 34, T.S("Abrir carpeta de partidas", "Open saves folder"), () => AbrirCarpeta("SAVE")); y += 44;
                Agregar(56, y, 420, 34, T.S("Borrar partidas guardadas…", "Delete saved games…"), () => Restablecer("-save")); y += 44;
                Agregar(56, y, 420, 34, T.S("Borrar desbloqueos…", "Reset unlockables…"), () => Restablecer("-stats"));
                var v = Agregar(56, ClientSize.Height - 74, 170, 40, T.S("Volver", "Back"), () => Ir("inicio"));
                v.Nota = "caja";
            }
            if (pantalla != "inicio")
                Agregar(56, 40, 120, 28, "‹ " + T.S("Volver", "Back"), () => Ir("inicio")).Nota = "chica";
            Invalidate();
        }

        // Fila de opción: etiqueta a la izquierda, ‹ valor › a la derecha
        void Fila(ref float y, float x, float w, string etiqueta, string valor, Action<int> cambiar)
        {
            var e = Agregar(x, y, 220, 40, etiqueta, null); e.Nota = "etiqueta";
            Agregar(x + 230, y + 4, 34, 32, "◀", () => { cambiar(-1); Armar(); }).Nota = "flecha";
            var v = Agregar(x + 264, y + 4, w - 298, 32, valor, () => { cambiar(1); Armar(); }); v.Nota = "valor";
            Agregar(x + w - 34, y + 4, 34, 32, "▶", () => { cambiar(1); Armar(); }).Nota = "flecha";
            y += 50;
        }

        // ---------- Dibujo ----------
        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.TextRenderingHint = TextRenderingHint.AntiAliasGridFit;
            int W = ClientSize.Width, H = ClientSize.Height;

            // Fondo del menú del juego en toda la ventana, más oscuro a la izquierda
            if (arte != null)
            {
                float esc = Math.Max((float)W / arte.Width, (float)H / arte.Height);
                g.InterpolationMode = InterpolationMode.HighQualityBicubic;
                g.DrawImage(arte, (W - arte.Width * esc) / 2, (H - arte.Height * esc) / 2, arte.Width * esc, arte.Height * esc);
            }
            var izq = new Rectangle(0, 0, W, H);
            using (var fundido = new LinearGradientBrush(izq, Color.FromArgb(pantalla == "inicio" ? 235 : 245, Fondo), Color.FromArgb(pantalla == "inicio" ? 40 : 170, Fondo), 0f))
            {
                fundido.Blend = new Blend { Factors = new[] { 0f, 0f, 1f }, Positions = new[] { 0f, 0.3f, 1f } };
                g.FillRectangle(fundido, izq);
            }
            using (var abajo = new LinearGradientBrush(new Rectangle(0, H - 161, W, 162), Color.FromArgb(0, Fondo), Color.FromArgb(200, Fondo), 90f))
                g.FillRectangle(abajo, 0, H - 160, W, 160);

            // Encabezado
            using (var b = new SolidBrush(Hueso))
            {
                if (pantalla == "inicio")
                {
                    // El logo del juego (800x100) tiene el texto centrado: se corre para alinearlo a la izquierda
                    if (logo != null) g.DrawImage(logo, 56 - 560f * 190 / 800, 70, 560, 70);
                    else g.DrawString("CRY OF FEAR", fTitulo, b, 50, 80);
                }
                else
                {
                    string t = pantalla == "opciones" ? T.S("Opciones", "Options") : T.S("Partidas y desbloqueos", "Saves and unlockables");
                    g.DrawString(t, fGrande, b, 52, 82);
                    using (var r = new Pen(Rojo, 2)) g.DrawLine(r, 56, 128, 136, 128);
                }
            }

            foreach (var bt in botones) DibujarBoton(g, bt);

            if (pantalla == "opciones")
                using (var b = new SolidBrush(Apagado))
                {
                    g.DrawString(T.S("Parámetros extra", "Extra parameters"), fChica, b, 56, cajaParams.Top + 4);
                    g.DrawString(T.S("Más opciones (gráficos, audio, controles) dentro del juego.", "More options (graphics, audio, controls) inside the game."),
                        fNota, new SolidBrush(Tenue), 56, cajaParams.Bottom + 14);
                }
            if (aviso != null)
                using (var b = new SolidBrush(Hueso)) g.DrawString(aviso, fChica, b, 56, H - 116);

            // Estado de Steam
            bool steam = SteamActivo();
            using (var b = new SolidBrush(steam ? Color.FromArgb(120, 160, 110) : Rojo))
                g.FillEllipse(b, W - 200, H - 36, 8, 8);
            using (var b = new SolidBrush(Apagado))
                g.DrawString(steam ? T.S("Steam conectado", "Steam connected") : T.S("Steam no está abierto", "Steam is not running"), fNota, b, W - 186, H - 41);
            using (var b = new SolidBrush(Tenue))
                g.DrawString("v0.1", fNota, b, W - 46, H - 41);
        }

        void DibujarBoton(Graphics g, Boton b)
        {
            bool sobre = b == encima && b.Accion != null;
            var a = b.Area;
            var fmt = new StringFormat { LineAlignment = StringAlignment.Center };

            if (b.Nota == "cerrar")
            {
                using (var br = new SolidBrush(sobre ? Rojo : Color.FromArgb(0, 0, 0, 0))) g.FillRectangle(br, a);
                fmt.Alignment = StringAlignment.Center;
                using (var br = new SolidBrush(Hueso)) g.DrawString(b.Texto, fChica, br, a, fmt);
                return;
            }
            if (b.Nota == "etiqueta")
            {
                using (var br = new SolidBrush(Hueso)) g.DrawString(b.Texto, fMenu, br, a, fmt);
                return;
            }
            if (b.Nota == "flecha" || b.Nota == "valor")
            {
                fmt.Alignment = StringAlignment.Center;
                if (b.Nota == "valor")
                    using (var br = new SolidBrush(Color.FromArgb(22, 22, 24))) g.FillRectangle(br, a);
                using (var br = new SolidBrush(sobre ? Hueso : (b.Nota == "flecha" ? Apagado : Hueso)))
                    g.DrawString(b.Texto, b.Nota == "flecha" ? fMenu : fChica, br, a, fmt);
                if (sobre) using (var p = new Pen(Rojo)) g.DrawRectangle(p, a.X, a.Y, a.Width, a.Height);
                return;
            }
            if (b.Nota == "caja")
            {
                fmt.Alignment = StringAlignment.Center;
                using (var br = new SolidBrush(b.Primario ? (sobre ? Color.FromArgb(170, 40, 40) : Rojo) : Color.FromArgb(sobre ? 40 : 26, 40, 40, 44)))
                    g.FillRectangle(br, a);
                using (var p = new Pen(b.Primario ? Rojo : Tenue)) g.DrawRectangle(p, a.X, a.Y, a.Width, a.Height);
                using (var br = new SolidBrush(Hueso)) g.DrawString(b.Texto, fChica, br, a, fmt);
                return;
            }
            if (b.Nota == "chica")
            {
                using (var br = new SolidBrush(sobre ? Hueso : Apagado)) g.DrawString(b.Texto, fChica, br, a, fmt);
                return;
            }

            // Opción de menú (estilo máquina de escribir con línea roja)
            Color c = b.Apagado ? Tenue : (sobre || b.Primario ? Hueso : Apagado);
            using (var br = new SolidBrush(c)) g.DrawString(b.Texto, b.Grande ? fTitulo : fMenu, br, a.X + (sobre ? 18 : 0), a.Y + a.Height / 2, fmt);
            if (sobre)
                using (var p = new Pen(Rojo, 3)) g.DrawLine(p, a.X, a.Y + 6, a.X, a.Bottom - 6);
            if (b.Nota != null && b.Apagado)
            {
                var tam = g.MeasureString(b.Texto, fMenu);
                using (var br = new SolidBrush(Tenue)) g.DrawString("— " + b.Nota, fNota, br, a.X + tam.Width + 6, a.Y + a.Height / 2, fmt);
            }
        }

        static bool SteamActivo()
        {
            try
            {
                using (var k = Registry.CurrentUser.OpenSubKey("Software\\Valve\\Steam\\ActiveProcess"))
                {
                    object v = k == null ? null : k.GetValue("ActiveUser");
                    if (v is int && (int)v != 0) return true;
                }
            }
            catch { }
            try { return Process.GetProcessesByName("steam").Length > 0 || Process.GetProcessesByName("steamwebhelper").Length > 0; }
            catch { return false; }
        }

        // ---------- Ratón ----------
        Boton BotonEn(Point p)
        {
            for (int i = botones.Count - 1; i >= 0; i--)
                if (botones[i].Area.Contains(p) && botones[i].Accion != null && !botones[i].Apagado) return botones[i];
            return null;
        }

        protected override void OnMouseMove(MouseEventArgs e)
        {
            var b = BotonEn(e.Location);
            if (b != encima)
            {
                encima = b;
                if (b != null && roce != null && b.Nota == null) try { roce.Play(); } catch { }
                Cursor = b != null ? Cursors.Hand : Cursors.Default;
                Invalidate();
            }
        }

        protected override void OnMouseDown(MouseEventArgs e)
        {
            if (e.Button != MouseButtons.Left) return;
            var b = BotonEn(e.Location);
            if (b != null)
            {
                if (clic != null && b.Accion != Jugar) try { clic.Play(); } catch { }
                b.Accion();
            }
            else
            {
                // Arrastrar la ventana sin bordes
                ReleaseCapture();
                SendMessage(Handle, 0xA1, 2, 0);
            }
        }

        protected override void OnKeyDown(KeyEventArgs e)
        {
            if (e.KeyCode == Keys.Escape) { if (pantalla == "inicio") Close(); else Ir("inicio"); }
            else if (e.KeyCode == Keys.Enter && pantalla == "inicio") Jugar();
            base.OnKeyDown(e);
        }

        protected override void OnPaintBackground(PaintEventArgs e)
        {
            e.Graphics.Clear(Fondo);
        }
    }
}
