/* Instalador de los mods de Cry of Fear (© Angel). Un mismo programa para los 9 mods:
 * lee mod.ini de su carpeta, copia files/ en el juego, guarda respaldo de lo que reemplaza,
 * agrega sus plugins a Metamod sin tocar los de otros mods y aplica parches de bytes sobre
 * los DLL del propio jugador (verificando la versión). Compilado con -DDESINSTALAR quita solo lo suyo.
 * Registro en <juego>\cof_mods_instalados\ (<id>.lst, <id>.ini, respaldo\). */
#include <windows.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static char AQUI[MAX_PATH], JUEGO[MAX_PATH], REG[MAX_PATH], RESP[MAX_PATH];
static char id_[64], nombre_[128], plugins_[512], parches_[256];
static int capa_, metamod_, lanzador_, ES;

#define T(en, es) (ES ? es : en)
static void msg(const char *t, UINT f) { if (getenv("COF_SILENCIO")) { FILE *o = fopen(getenv("COF_SILENCIO"), "a"); if (o) { fprintf(o, "[%s] %s\n", nombre_, t); fclose(o); } return; } MessageBoxA(NULL, t, nombre_[0] ? nombre_ : "Cry of Fear mod", f | MB_SETFOREGROUND); }
static void fallo(const char *t) { msg(t, MB_ICONERROR); exit(1); }
static int existe(const char *p) { return GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES; }
static void ruta(char *o, const char *a, const char *b) { snprintf(o, MAX_PATH, "%s\\%s", a, b); for (char *c = o; *c; c++) if (*c == '/') *c = '\\'; }
static void crear_dirs(const char *archivo)   /* crea las carpetas que faltan para 'archivo' */
{
    char t[MAX_PATH]; strncpy(t, archivo, MAX_PATH - 1); t[MAX_PATH - 1] = 0;
    for (char *c = t + 3; *c; c++) if (*c == '\\') { *c = 0; CreateDirectoryA(t, NULL); *c = '\\'; }
}
static int copiar(const char *de, const char *a) { crear_dirs(a); SetFileAttributesA(a, FILE_ATTRIBUTE_NORMAL); return CopyFileA(de, a, FALSE); }

/* ---- mod.ini ---- */
static void leer_ini(const char *p)
{
    GetPrivateProfileStringA("mod", "id", "", id_, sizeof id_, p);
    GetPrivateProfileStringA("mod", "name", "", nombre_, sizeof nombre_, p);
    GetPrivateProfileStringA("mod", "plugins", "", plugins_, sizeof plugins_, p);
    GetPrivateProfileStringA("mod", "patches", "", parches_, sizeof parches_, p);
    capa_ = GetPrivateProfileIntA("mod", "layer", 0, p);
    metamod_ = GetPrivateProfileIntA("mod", "metamod", 0, p);
    lanzador_ = GetPrivateProfileIntA("mod", "launcher", 0, p);
}
/* ¿algún OTRO mod instalado tiene clave=1 o lista el archivo 'rel'? */
static int otro_mod_usa(const char *clave, const char *rel)
{
    char patron[MAX_PATH]; ruta(patron, REG, "*.ini");
    WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA(patron, &fd); int si = 0;
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        char otro[64]; strncpy(otro, fd.cFileName, 63); otro[63] = 0; char *pt = strrchr(otro, '.'); if (pt) *pt = 0;
        if (!_stricmp(otro, id_)) continue;
        char ini[MAX_PATH]; ruta(ini, REG, fd.cFileName);
        if (clave && GetPrivateProfileIntA("mod", clave, 0, ini)) si = 1;
        if (rel) {
            char lst[MAX_PATH], n[80]; snprintf(n, sizeof n, "%s.lst", otro); ruta(lst, REG, n);
            FILE *f = fopen(lst, "r"); char l[MAX_PATH];
            if (f) { while (fgets(l, sizeof l, f)) { l[strcspn(l, "\r\n")] = 0; if (!_stricmp(l, rel)) { si = 1; break; } } fclose(f); }
        }
    } while (!si && FindNextFileA(h, &fd));
    FindClose(h); return si;
}

/* ---- buscar el juego ---- */
static int es_juego(const char *d) { char p[MAX_PATH]; ruta(p, d, "cof.exe"); return existe(p); }
static int buscar_juego(void)
{
    char steam[MAX_PATH] = ""; DWORD n = sizeof steam; HKEY k;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Valve\\Steam", 0, KEY_READ, &k) == ERROR_SUCCESS) {
        RegQueryValueExA(k, "SteamPath", NULL, NULL, (BYTE *)steam, &n); RegCloseKey(k);
    }
    char cands[16][MAX_PATH]; int nc = 0;
    if (steam[0]) {
        strcpy(cands[nc++], steam);
        char vdf[MAX_PATH]; ruta(vdf, steam, "steamapps/libraryfolders.vdf");
        FILE *f = fopen(vdf, "r"); char l[1024];
        while (f && fgets(l, sizeof l, f) && nc < 16) {
            char *p = strstr(l, "\"path\""); if (!p) continue;
            p = strchr(p + 6, '"'); if (!p) continue; p++;
            char *q = strchr(p, '"'); if (!q) continue; *q = 0;
            char *w = cands[nc++]; int j = 0;
            for (char *c = p; *c && j < MAX_PATH - 1; c++) { if (c[0] == '\\' && c[1] == '\\') c++; w[j++] = *c; } w[j] = 0;
        }
        if (f) fclose(f);
    }
    strcpy(cands[nc++], "C:\\Program Files (x86)\\Steam");
    for (int i = 0; i < nc; i++) { ruta(JUEGO, cands[i], "steamapps/common/Cry of Fear"); if (es_juego(JUEGO)) return 1; }
    /* no está: que el jugador elija la carpeta */
    msg(T("Cry of Fear was not found automatically.\nChoose the game folder (in Steam: right click Cry of Fear > Manage > Browse local files).",
          "No encontré Cry of Fear automáticamente.\nElige la carpeta del juego (en Steam: clic derecho en Cry of Fear > Administrar > Ver archivos locales)."), MB_ICONINFORMATION);
    BROWSEINFOA bi = {0}; bi.lpszTitle = T("Cry of Fear folder", "Carpeta de Cry of Fear"); bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    LPITEMIDLIST il = SHBrowseForFolderA(&bi);
    if (il && SHGetPathFromIDListA(il, JUEGO) && es_juego(JUEGO)) return 1;
    return 0;
}
static int juego_abierto(void)
{
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); PROCESSENTRY32 p = { sizeof p }; int si = 0;
    if (Process32First(s, &p)) do { if (!_stricmp(p.szExeFile, "cof.exe") || !_stricmp(p.szExeFile, "CoFLaunchApp.exe")) si = 1; } while (!si && Process32Next(s, &p));
    CloseHandle(s); return si;
}

/* ---- respaldo: solo la PRIMERA vez que algún mod reemplaza un archivo original ---- */
static void respaldar(const char *rel)
{
    char j[MAX_PATH], r[MAX_PATH]; ruta(j, JUEGO, rel); ruta(r, RESP, rel);
    if (existe(j) && !existe(r)) copiar(j, r);
}
static void restaurar_o_borrar(const char *rel)
{
    char j[MAX_PATH], r[MAX_PATH]; ruta(j, JUEGO, rel); ruta(r, RESP, rel);
    SetFileAttributesA(j, FILE_ATTRIBUTE_NORMAL);
    if (existe(r)) { CopyFileA(r, j, FALSE); DeleteFileA(r); } else DeleteFileA(j);
}

/* ¿algún OTRO mod instalado carga este plugin? (para no sacarle su línea de Metamod) */
static int otro_mod_tiene_plugin(const char *pl)
{
    char patron[MAX_PATH]; ruta(patron, REG, "*.ini");
    WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA(patron, &fd); int si = 0;
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        char otro[64]; strncpy(otro, fd.cFileName, 63); otro[63] = 0; char *pt = strrchr(otro, '.'); if (pt) *pt = 0;
        if (!_stricmp(otro, id_)) continue;
        char ini[MAX_PATH], v[512]; ruta(ini, REG, fd.cFileName);
        GetPrivateProfileStringA("mod", "plugins", "", v, sizeof v, ini);
        { char a[600], b[300]; snprintf(a, sizeof a, ",%s,", v); snprintf(b, sizeof b, ",%s,", pl); _strlwr(a); _strlwr(b); if (strstr(a, b)) si = 1; }
    } while (!si && FindNextFileA(h, &fd));
    FindClose(h); return si;
}
/* ---- plugins.ini de Metamod ---- */
static void plugins(int agregar)
{
    char p[MAX_PATH]; ruta(p, JUEGO, "cryoffear/addons/metamod/plugins.ini");
    static char lineas[64][MAX_PATH]; int n = 0; char l[MAX_PATH];
    FILE *f = fopen(p, "r");
    if (f) { while (n < 64 && fgets(l, sizeof l, f)) { l[strcspn(l, "\r\n")] = 0; if (l[0]) strcpy(lineas[n++], l); } fclose(f); }
    char lista[512]; strcpy(lista, plugins_);
    for (char *t = strtok(lista, ","); t; t = strtok(NULL, ",")) {
        char lin[MAX_PATH]; snprintf(lin, sizeof lin, "win32 %s", t);
        int k = -1; for (int i = 0; i < n; i++) if (!_stricmp(lineas[i], lin)) k = i;
        if (agregar && k < 0 && n < 64) strcpy(lineas[n++], lin);
        if (!agregar && k >= 0 && !otro_mod_tiene_plugin(t)) { for (int i = k; i < n - 1; i++) strcpy(lineas[i], lineas[i + 1]); n--; }
    }
    crear_dirs(p); f = fopen(p, "wb"); if (!f) return;
    for (int i = 0; i < n; i++) fprintf(f, "%s\r\n", lineas[i]);
    fclose(f);
}
/* liblist.gam: el juego carga Metamod, y Metamod carga el juego (config.ini) */
static void liblist(int poner)
{
    char p[MAX_PATH]; ruta(p, JUEGO, "cryoffear/liblist.gam");
    if (!poner) { restaurar_o_borrar("cryoffear/liblist.gam"); return; }
    respaldar("cryoffear/liblist.gam");
    FILE *f = fopen(p, "rb"); if (!f) return;
    static char buf[16384]; size_t n = fread(buf, 1, sizeof buf - 1, f); buf[n] = 0; fclose(f);
    static char out[16800]; out[0] = 0; char *l = buf;
    while (*l) {
        char *e = strchr(l, '\n'); size_t len = e ? (size_t)(e - l + 1) : strlen(l);
        if (!_strnicmp(l, "gamedll ", 8) || !_strnicmp(l, "gamedll\t", 8)) strcat(out, "gamedll \"addons/metamod/dlls/metamod.dll\"\r\n");
        else strncat(out, l, len);
        l += len;
    }
    f = fopen(p, "wb"); if (f) { fputs(out, f); fclose(f); }
}

/* ---- parches de bytes: patches/parche_<dll>.txt -> "offset hex_original hex_nuevo" ---- */
static int hexb(const char *h, unsigned char *o, int max) { int n = 0; while (h[0] && h[1] && n < max) { unsigned v; sscanf(h, "%2x", &v); o[n++] = (unsigned char)v; h += 2; } return n; }
static int parche(const char *dll, int aplicar)   /* 1 ok, 0 versión distinta */
{
    char pt[MAX_PATH], n[96]; snprintf(n, sizeof n, "patches/parche_%s.txt", dll); ruta(pt, AQUI, n);
    char rel[MAX_PATH]; snprintf(rel, sizeof rel, "cryoffear/cl_dlls/%s", dll);
    char d[MAX_PATH]; ruta(d, JUEGO, rel);
    FILE *f = fopen(pt, "r"); if (!f) return 0;
    HANDLE h = CreateFileA(d, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) { fclose(f); return 0; }
    DWORD tam = GetFileSize(h, NULL); unsigned char *b = malloc(tam); DWORD leidos; ReadFile(h, b, tam, &leidos, NULL);
    char l[1024]; int ok = 1, cambios = 0;
    long offs[256]; unsigned char viejo[256][64], nuevo[256][64]; int lens[256], libre[256], nt = 0;
    while (fgets(l, sizeof l, f) && nt < 256) {
        if (l[0] == '#' || l[0] == '\n') continue;
        char a[1024], b1[1024], b2[1024]; if (sscanf(l, "%s %s %s", a, b1, b2) != 3) continue;
        /* "~offset ..." = zona que el lanzador cambia según el modo (Historia/Cooperativo): no se verifica */
        libre[nt] = a[0] == '~'; offs[nt] = strtol(a + libre[nt], NULL, 16); lens[nt] = hexb(b1, viejo[nt], 64); hexb(b2, nuevo[nt], 64); nt++;
    }
    fclose(f);
    /* comprobar TODO antes de escribir nada */
    for (int i = 0; i < nt && ok; i++) {
        if (offs[i] + lens[i] > (long)tam) { ok = 0; break; }
        if (libre[i]) continue;
        unsigned char *esperado = aplicar ? viejo[i] : nuevo[i], *destino = aplicar ? nuevo[i] : viejo[i];
        if (memcmp(b + offs[i], esperado, lens[i]) && memcmp(b + offs[i], destino, lens[i])) ok = 0;
    }
    if (ok) {
        if (aplicar) respaldar(rel);
        for (int i = 0; i < nt; i++) { memcpy(b + offs[i], aplicar ? nuevo[i] : viejo[i], lens[i]); cambios++; }
        SetFilePointer(h, 0, NULL, FILE_BEGIN); DWORD esc; WriteFile(h, b, tam, &esc, NULL);
    }
    CloseHandle(h); free(b);
    if (ok && !aplicar) { char r[MAX_PATH]; ruta(r, RESP, rel); DeleteFileA(r); }
    return ok;
}

/* borra las carpetas vacías de un árbol (de abajo hacia arriba); nunca borra archivos */
static void podar(const char *dir)
{
    char patron[MAX_PATH]; ruta(patron, dir, "*");
    WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA(patron, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do { if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && strcmp(fd.cFileName, ".") && strcmp(fd.cFileName, "..")) { char d[MAX_PATH]; ruta(d, dir, fd.cFileName); podar(d); } } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryA(dir);   /* falla sola si no está vacía */
}
/* sube por las carpetas de 'rel' borrando las que quedaron vacías */
static void podar_padres(const char *rel)
{
    char t[MAX_PATH]; ruta(t, JUEGO, rel);
    for (char *c = strrchr(t, '\\'); c && c > t + strlen(JUEGO); c = strrchr(t, '\\')) { *c = 0; if (!RemoveDirectoryA(t)) break; }
}
/* ---- recorrer files/ ---- */
static FILE *lista_out; static int copiados;
static void copiar_arbol(const char *base, const char *sub)
{
    char patron[MAX_PATH], dir[MAX_PATH]; ruta(dir, base, sub[0] ? sub : "."); ruta(patron, dir, "*");
    WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA(patron, &fd); if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..")) continue;
        char rel[MAX_PATH]; if (sub[0]) snprintf(rel, sizeof rel, "%s\\%s", sub, fd.cFileName); else snprintf(rel, sizeof rel, "%s", fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) { copiar_arbol(base, rel); continue; }
        char de[MAX_PATH], a[MAX_PATH]; ruta(de, base, rel); ruta(a, JUEGO, rel);
        if (!otro_mod_usa(NULL, rel)) respaldar(rel);     /* si otro mod ya lo puso, el respaldo es el original */
        if (!copiar(de, a)) { char m[600]; snprintf(m, sizeof m, T("Could not copy:\n%s", "No se pudo copiar:\n%s"), a); fallo(m); }
        fprintf(lista_out, "%s\n", rel); copiados++;
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}

int main(int argc, char **argv)
{
    ES = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_SPANISH;
    GetModuleFileNameA(NULL, AQUI, MAX_PATH); *strrchr(AQUI, '\\') = 0;
    char ini[MAX_PATH]; ruta(ini, AQUI, "mod.ini");
    if (!existe(ini)) fallo(T("mod.ini is missing next to this program. Extract the whole zip first.", "Falta mod.ini junto a este programa. Descomprime el zip completo primero."));
    leer_ini(ini);
    if (argc > 1 && es_juego(argv[1])) strncpy(JUEGO, argv[1], MAX_PATH - 1);   /* carpeta dada (pruebas o usuarios avanzados) */
    else if (!buscar_juego()) fallo(T("Cry of Fear folder not found.", "No encontré la carpeta de Cry of Fear."));
    if (juego_abierto()) fallo(T("Close Cry of Fear first, then run this again.", "Cierra Cry of Fear primero y vuelve a ejecutar esto."));
    ruta(REG, JUEGO, "cof_mods_instalados"); ruta(RESP, REG, "respaldo"); CreateDirectoryA(REG, NULL);
    char mi_lst[MAX_PATH], mi_ini[MAX_PATH], n[96];
    snprintf(n, sizeof n, "%s.lst", id_); ruta(mi_lst, REG, n); snprintf(n, sizeof n, "%s.ini", id_); ruta(mi_ini, REG, n);
#ifndef DESINSTALAR
    char files[MAX_PATH]; ruta(files, AQUI, "files");
    if (capa_) { char o[MAX_PATH], g[MAX_PATH]; ruta(o, JUEGO, "opengl32.dll"); ruta(g, JUEGO, "cof_gl.dll"); if (!existe(g) && existe(o) && !otro_mod_usa("layer", NULL)) CopyFileA(o, g, FALSE); }
    if (lanzador_) { char o[MAX_PATH], g[MAX_PATH]; ruta(o, JUEGO, "CoFLaunchApp.exe"); ruta(g, JUEGO, "CoFLaunchApp_original.exe"); if (!existe(g) && existe(o)) CopyFileA(o, g, FALSE); }
    /* parches primero: si la versión del juego no calza, no se toca nada */
    char pl[256]; strcpy(pl, parches_);
    for (char *t = strtok(pl, ","); t; t = strtok(NULL, ","))
        if (!parche(t, 1)) { char m[400]; snprintf(m, sizeof m, T("%s is not the expected version (Steam update or another mod?).\nNothing was changed. Verify the game files in Steam and try again.",
                                                                  "%s no es la versión esperada (¿actualización de Steam u otro mod?).\nNo se cambió nada. Verifica los archivos del juego en Steam y vuelve a intentarlo."), t); fallo(m); }
    lista_out = fopen(mi_lst, "w"); if (!lista_out) fallo(T("Cannot write in the game folder.", "No puedo escribir en la carpeta del juego."));
    copiar_arbol(files, ""); fclose(lista_out);
    if (metamod_) liblist(1);
    if (plugins_[0]) plugins(1);
    CopyFileA(ini, mi_ini, FALSE);
    char m[600]; snprintf(m, sizeof m, T("%s installed (%d files).\nOpen Cry of Fear from Steam.\nTo remove it, run Uninstall.exe.", "%s instalado (%d archivos).\nAbre Cry of Fear desde Steam.\nPara quitarlo, ejecuta Uninstall.exe."), nombre_, copiados);
    msg(m, MB_ICONINFORMATION);
#else
    if (!existe(mi_lst)) { msg(T("This mod is not installed.", "Este mod no está instalado."), MB_ICONINFORMATION); return 0; }
    if (plugins_[0]) plugins(0);
    char pl[256]; strcpy(pl, parches_);
    for (char *t = strtok(pl, ","); t; t = strtok(NULL, ",")) parche(t, 0);
    FILE *f = fopen(mi_lst, "r"); char l[MAX_PATH];
    while (f && fgets(l, sizeof l, f)) { l[strcspn(l, "\r\n")] = 0; if (l[0] && !otro_mod_usa(NULL, l)) { restaurar_o_borrar(l); podar_padres(l); } }
    if (f) fclose(f);
    DeleteFileA(mi_lst); DeleteFileA(mi_ini);   /* desde aquí este mod ya no cuenta como instalado */
    if (metamod_ && !otro_mod_usa("metamod", NULL)) liblist(0);
    if (capa_ && !otro_mod_usa("layer", NULL)) { char g[MAX_PATH]; ruta(g, JUEGO, "cof_gl.dll"); DeleteFileA(g); }
    if (lanzador_ && !otro_mod_usa("launcher", NULL)) { char g[MAX_PATH]; ruta(g, JUEGO, "CoFLaunchApp_original.exe"); DeleteFileA(g); }
    { char pi[MAX_PATH]; ruta(pi, JUEGO, "cryoffear/addons/metamod/plugins.ini"); WIN32_FILE_ATTRIBUTE_DATA a; if (GetFileAttributesExA(pi, GetFileExInfoStandard, &a) && !a.nFileSizeLow) DeleteFileA(pi); }
    podar(RESP); RemoveDirectoryA(REG);   /* solo si quedaron vacías */
    char m[300]; snprintf(m, sizeof m, T("%s removed. The game files it replaced were restored.", "%s quitado. Se restauraron los archivos del juego que había reemplazado."), nombre_);
    msg(m, MB_ICONINFORMATION);
#endif
    return 0;
}
