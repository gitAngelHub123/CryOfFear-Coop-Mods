// © Angel — Sala cooperativa de Cry of Fear: cursor y botones (Invitar / Bot) dibujados encima.
// Se instala como opengl32.dll: reenvía todo al opengl32 del juego (renombrado cof_gl.dll)
// y en wglSwapBuffers dibuja la capa propia cuando la sala está abierta.
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

typedef unsigned char GLboolean; typedef unsigned int GLenum; typedef unsigned int GLuint; typedef int GLint; typedef int GLsizei;
typedef float GLfloat; typedef double GLdouble; typedef unsigned char GLubyte; typedef unsigned int GLbitfield;
#define GL_BLEND 0x0BE2
#define GL_TEXTURE_2D 0x0DE1
#define GL_DEPTH_TEST 0x0B71
#define GL_CULL_FACE 0x0B44
#define GL_ALPHA_TEST 0x0BC0
#define GL_LIGHTING 0x0B50
#define GL_FOG 0x0B60
#define GL_SCISSOR_TEST 0x0C11
#define GL_STENCIL_TEST 0x0B90
#define GL_FRAGMENT_PROGRAM_ARB 0x8804
#define GL_VERTEX_PROGRAM_ARB 0x8620
#define GL_SRC_ALPHA 0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303
#define GL_PROJECTION 0x1701
#define GL_MODELVIEW 0x1700
#define GL_TEXTURE 0x1702
#define GL_QUADS 0x0007
#define GL_TRIANGLES 0x0004
#define GL_RGB 0x1907
#define GL_UNSIGNED_BYTE 0x1401
#define GL_ALL_ATTRIB_BITS 0x000FFFFF
#define GL_BACK 0x0405
#define GL_TEXTURE0_ARB 0x84C0
#define GL_PACK_ALIGNMENT 0x0D05

static HMODULE real;
#define F(ret, name, args) static ret (WINAPI *p_##name) args;
F(BOOL, wglSwapBuffers, (HDC))
F(void, glBegin, (GLenum)) F(void, glEnd, (void)) F(void, glVertex2f, (GLfloat, GLfloat))
F(void, glColor4ub, (GLubyte, GLubyte, GLubyte, GLubyte)) F(void, glEnable, (GLenum)) F(void, glDisable, (GLenum))
F(void, glBlendFunc, (GLenum, GLenum)) F(void, glMatrixMode, (GLenum)) F(void, glPushMatrix, (void))
F(void, glPopMatrix, (void)) F(void, glLoadIdentity, (void))
F(void, glOrtho, (GLdouble, GLdouble, GLdouble, GLdouble, GLdouble, GLdouble))
F(void, glPushAttrib, (GLbitfield)) F(void, glPopAttrib, (void)) F(void, glViewport, (GLint, GLint, GLsizei, GLsizei))
F(void, glRasterPos2f, (GLfloat, GLfloat)) F(void, glListBase, (GLuint)) F(void, glCallLists, (GLsizei, GLenum, const void *))
F(GLuint, glGenLists, (GLsizei)) F(void, glReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *))
F(void, glReadBuffer, (GLenum)) F(void, glPixelStorei, (GLenum, GLint)) F(void, glShadeModel, (GLenum)) F(void, glColorMask, (GLboolean, GLboolean, GLboolean, GLboolean))
F(BOOL, wglUseFontBitmapsW, (HDC, DWORD, DWORD, DWORD)) F(HGLRC, wglGetCurrentContext, (void))
F(PROC, wglGetProcAddress, (LPCSTR))
static void (WINAPI *p_glActiveTextureARB)(GLenum);

static FILE *bitacora;
static void logf_(const char *f, const char *a) { if (!bitacora) bitacora = fopen("cof_sala.log", "a"); if (bitacora) { fprintf(bitacora, f, a); fputc('\n', bitacora); fflush(bitacora); } }

static void cargar(void)
{
    if (real) return;
    char ruta[MAX_PATH]; GetModuleFileNameA(NULL, ruta, MAX_PATH);
    char *b = strrchr(ruta, '\\'); if (b) strcpy(b + 1, "cof_gl.dll"); else strcpy(ruta, "cof_gl.dll");
    real = LoadLibraryA(ruta);
    if (!real) real = LoadLibraryA("cof_gl.dll");
#define G(name) p_##name = (void *)GetProcAddress(real, #name);
    G(wglSwapBuffers) G(glBegin) G(glEnd) G(glVertex2f) G(glColor4ub) G(glEnable) G(glDisable) G(glBlendFunc)
    G(glMatrixMode) G(glPushMatrix) G(glPopMatrix) G(glLoadIdentity) G(glOrtho) G(glPushAttrib) G(glPopAttrib)
    G(glViewport) G(glRasterPos2f) G(glListBase) G(glCallLists) G(glGenLists) G(glReadPixels) G(glReadBuffer)
    G(glPixelStorei) G(wglUseFontBitmapsW) G(wglGetCurrentContext) G(wglGetProcAddress) G(glShadeModel) G(glColorMask)
}

// ---------- Mouse: mientras la sala está abierta el juego no puede devolver el cursor al centro ----------
static volatile int sala_abierta;
// Qué mods están instalados (esta misma capa va en REUser Interface, Coop bots y Better Steam link)
static int f_reui, f_steam, f_servers, g_idioma = 1;
static volatile int nav_abierto;
static DWORD t_recentro; static HWND ventana_juego;
static int existe(const char *r) { return GetFileAttributesA(r) != INVALID_FILE_ATTRIBUTES; }
static float cvar(const char *n);
static int hay_bots(void) { return GetModuleHandleA("cof_bots.dll") != NULL && cvar("cof_coop_bots") != 0; }   // apagados en Opciones: sin botón
// Sala abierta según el propio juego (anfitrión): g_pGameRules (hl.dll+0x222ee4) + 0xa8
static int sala_juego(void)
{
    char *hl = (char *)GetModuleHandleA("hl.dll"); if (!hl) return 0;
    char *gr = *(char **)(hl + 0x222ee4); if (!gr) return 0;
    return *(volatile char *)(gr + 0xa8) != 0;
}
// Cursor virtual: el juego sigue recentrando el mouse; medimos cuánto se movió y se lo sumamos
// a nuestro cursor, y al juego le decimos que no se movió (así la cámara no gira).
static BOOL (WINAPI *real_SetCursorPos)(int, int);
static BOOL (WINAPI *real_GetCursorPos)(LPPOINT);
static int centro_x = -1, centro_y = -1;
static float vx = -1, vy = -1;
// client.dll consulta el clic izquierdo directamente para "listo": en la sala le respondemos con ENTER
static SHORT (WINAPI *real_GetAsyncKeyState)(int);
static SHORT WINAPI mi_GetAsyncKeyState(int k)
{
    if (sala_abierta && k == VK_LBUTTON) return real_GetAsyncKeyState(VK_RETURN);
    return real_GetAsyncKeyState(k);
}
static BOOL WINAPI mi_SetCursorPos(int x, int y) { centro_x = x; centro_y = y; t_recentro = GetTickCount(); return real_SetCursorPos(x, y); }
static BOOL WINAPI mi_GetCursorPos(LPPOINT p)
{
    BOOL r = real_GetCursorPos(p);
    if (r && nav_abierto && !(centro_x >= 0 && GetTickCount() - t_recentro < 500)) {   // el juego no recentra: cursor real
        POINT q = *p; if (ventana_juego && ScreenToClient(ventana_juego, &q)) { vx = (float)q.x; vy = (float)q.y; }
        // al juego se le da una esquina vacía: el menú 3D de atrás no se ilumina ni responde
        POINT e = { 0, 0 }; if (ventana_juego) ClientToScreen(ventana_juego, &e); *p = e;
        return r;
    }
    if (r && (sala_abierta || nav_abierto) && centro_x >= 0) {
        vx += p->x - centro_x; vy += p->y - centro_y;
        p->x = centro_x; p->y = centro_y;
    }
    return r;
}

static HMODULE mod_actual;
static void enganchar_iat(HMODULE m, const char *dll, const char *func, void *nueva, void **vieja)
{
    if (!m) return;
    mod_actual = m;
    BYTE *base = (BYTE *)m;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
    IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return;
    for (IMAGE_IMPORT_DESCRIPTOR *d = (void *)(base + dir.VirtualAddress); d->Name; d++) {
        if (_stricmp((char *)(base + d->Name), dll)) continue;
        IMAGE_THUNK_DATA *nom = (void *)(base + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
        IMAGE_THUNK_DATA *iat = (void *)(base + d->FirstThunk);
        for (; nom->u1.AddressOfData; nom++, iat++) {
            if (IMAGE_SNAP_BY_ORDINAL(nom->u1.Ordinal)) continue;
            IMAGE_IMPORT_BY_NAME *n = (void *)(base + nom->u1.AddressOfData);
            if (strcmp((char *)n->Name, func)) continue;
            if (iat->u1.Function == (ULONG_PTR)nueva) break;   // ya enganchado
            DWORD viejo; VirtualProtect(&iat->u1.Function, sizeof(void *), PAGE_READWRITE, &viejo);
            if (vieja && !*vieja) *vieja = (void *)iat->u1.Function;
            iat->u1.Function = (ULONG_PTR)nueva;
            VirtualProtect(&iat->u1.Function, sizeof(void *), viejo, &viejo);
            { char m[MAX_PATH]; GetModuleFileNameA(mod_actual, m, MAX_PATH); char *b = strrchr(m, '\\'); logf_(func, ""); logf_("  en %s", b ? b + 1 : m); }
            break;
        }
    }
}

// ---------- Textos según el idioma elegido en el lanzador (cof_subtitlelanguage) ----------
static const wchar_t *T_INV = L"INVITE", *T_BOT = L"ADD BOT", *T_AV_INV = L"Choose a friend in Steam and invite them to play", *T_AV_BOT = L"Bots are coming soon";
static wchar_t mi_nombre[64] = L"";
static const wchar_t *T_QUITAR = L"REMOVE";
static const wchar_t *T_LISTO = L"Ready", *T_NOLISTO = L"Not ready", *T_ENTER = L"Press ENTER to become ready / unready", *T_KICK = L"Type votekick <name> in chat to kick a player";
static void leer_idioma(void)
{
    FILE *f = fopen("cryoffear\\config.cfg", "r"); if (!f) return;
    char l[256]; int n = 1;
    while (fgets(l, sizeof l, f)) {
        if (!strncmp(l, "cof_subtitlelanguage", 20)) { char *q = strchr(l, '"'); if (q) n = atoi(q + 1); }
        if (!strncmp(l, "name ", 5)) {
            char *q = strchr(l, '"'), *q2 = q ? strchr(q + 1, '"') : NULL;
            if (q && q2) { *q2 = 0; MultiByteToWideChar(CP_UTF8, 0, q + 1, -1, mi_nombre, 63); if (!wcscmp(mi_nombre, L"Unknown")) mi_nombre[0] = 0; }
        }
    }
    fclose(f);
    g_idioma = n;
    switch (n) {
    case 6: T_QUITAR = L"QUITAR"; T_ENTER = L"Presiona ENTER para estar listo / no listo"; T_KICK = L"Escribe votekick <nombre> en el chat para expulsar a un jugador"; T_LISTO = L"Listo"; T_NOLISTO = L"No listo"; T_INV = L"INVITAR"; T_BOT = L"AGREGAR BOT"; T_AV_INV = L"Elige a tu amigo en Steam e invítalo a jugar"; T_AV_BOT = L"Los bots llegan pronto"; break;
    case 3: T_QUITAR = L"RETIRER"; T_ENTER = L"Appuie sur ENTR\u00C9E pour \u00EAtre pr\u00EAt / pas pr\u00EAt"; T_KICK = L"\u00C9cris votekick <nom> dans le chat pour expulser un joueur"; T_LISTO = L"Pr\u00EAt"; T_NOLISTO = L"Pas pr\u00EAt"; T_INV = L"INVITER"; T_BOT = L"AJOUTER BOT"; T_AV_INV = L"Choisis un ami dans Steam et invite-le"; T_AV_BOT = L"Les bots arrivent bientôt"; break;
    case 4: T_QUITAR = L"ENTFERNEN"; T_ENTER = L"Dr\u00FCcke ENTER f\u00FCr bereit / nicht bereit"; T_KICK = L"Schreibe votekick <Name> in den Chat, um einen Spieler zu entfernen"; T_LISTO = L"Bereit"; T_NOLISTO = L"Nicht bereit"; T_INV = L"EINLADEN"; T_BOT = L"BOT HINZU"; T_AV_INV = L"Wähle einen Freund in Steam und lade ihn ein"; T_AV_BOT = L"Bots kommen bald"; break;
    case 2: T_QUITAR = L"VERWIJDEREN"; T_ENTER = L"Druk op ENTER voor klaar / niet klaar"; T_KICK = L"Typ votekick <naam> in de chat om een speler te verwijderen"; T_LISTO = L"Klaar"; T_NOLISTO = L"Niet klaar"; T_INV = L"UITNODIGEN"; T_BOT = L"BOT TOEVOEGEN"; T_AV_INV = L"Kies een vriend in Steam en nodig hem uit"; T_AV_BOT = L"Bots komen binnenkort"; break;
    case 7: T_QUITAR = L"TA BORT"; T_ENTER = L"Tryck ENTER f\u00F6r redo / inte redo"; T_KICK = L"Skriv votekick <namn> i chatten f\u00F6r att sparka en spelare"; T_LISTO = L"Redo"; T_NOLISTO = L"Inte redo"; T_INV = L"BJUD IN"; T_BOT = L"LÄGG TILL BOT"; T_AV_INV = L"Välj en vän i Steam och bjud in"; T_AV_BOT = L"Bottar kommer snart"; break;
    case 5: T_QUITAR = L"FJERN"; T_ENTER = L"Trykk ENTER for klar / ikke klar"; T_KICK = L"Skriv votekick <navn> i chatten for \u00E5 sparke en spiller"; T_LISTO = L"Klar"; T_NOLISTO = L"Ikke klar"; T_INV = L"INVITER"; T_BOT = L"LEGG TIL BOT"; T_AV_INV = L"Velg en venn i Steam og inviter"; T_AV_BOT = L"Botter kommer snart"; break;
    }
}

// ---------- Letra (Inter, ya incluida en cryoffear/resource) ----------
static HGLRC ctx_letra; static GLuint listas; static HFONT letra;
static void preparar_letra(HDC hdc)
{
    HGLRC c = p_wglGetCurrentContext();
    if (c == ctx_letra && listas) return;
    if (!letra) {
        AddFontResourceExA("cryoffear\\resource\\Inter-SemiBold.ttf", FR_PRIVATE, 0);
        letra = CreateFontW(-15, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Inter");
    }
    HGDIOBJ antes = SelectObject(hdc, letra);
    listas = p_glGenLists(256);
    p_wglUseFontBitmapsW(hdc, 0, 256, listas);
    SelectObject(hdc, antes);
    ctx_letra = c;
}
static int ancho_texto(HDC hdc, const wchar_t *t)
{
    SIZE s; HGDIOBJ a = SelectObject(hdc, letra); GetTextExtentPoint32W(hdc, t, (int)wcslen(t), &s); SelectObject(hdc, a); return s.cx;
}
static void texto(float x, float y, const wchar_t *t, GLubyte r, GLubyte g, GLubyte b, GLubyte a)
{
    p_glColor4ub(r, g, b, a); p_glRasterPos2f(x, y);
    p_glListBase(listas); p_glCallLists((GLsizei)wcslen(t), 0x1403 /*GL_UNSIGNED_SHORT*/, t);
}
static void rect(float x0, float y0, float x1, float y1, GLubyte r, GLubyte g, GLubyte b, GLubyte a)
{
    p_glColor4ub(r, g, b, a); p_glBegin(GL_QUADS);
    p_glVertex2f(x0, y0); p_glVertex2f(x1, y0); p_glVertex2f(x1, y1); p_glVertex2f(x0, y1); p_glEnd();
}

// ---------- Detección de la sala: marcas rojas exactas de lobby_background.tga ----------
static int W, H, ox, oy;
static int es_rojo(const GLubyte *p) { return p[0] > 150 && p[1] < 80 && p[2] < 80; }
static int ver_sala(void)
{
    GLubyte px[3 * 9];
    p_glPixelStorei(GL_PACK_ALIGNMENT, 1);
    p_glReadBuffer(GL_BACK);
    // línea bajo el título (x 370..430, y 103) y barra roja de la tarjeta 1 (x 103, y 200)
    p_glReadPixels(ox + 380, H - 1 - (oy + 103), 9, 1, GL_RGB, GL_UNSIGNED_BYTE, px);
    int n = 0; for (int i = 0; i < 9; i++) n += es_rojo(px + 3 * i);
    GLubyte q[3]; p_glReadPixels(ox + 103, H - 1 - (oy + 220), 1, 1, GL_RGB, GL_UNSIGNED_BYTE, q);
    return n >= 7 && es_rojo(q);
}

// Sin REUser Interface: el panel original de la sala no es negro; si todo el centro está negro, la sala está oculta
static int panel_negro(void)
{
    GLubyte q[3]; int mx_ = 0; p_glPixelStorei(GL_PACK_ALIGNMENT, 1); p_glReadBuffer(GL_BACK);
    static const int P[6][2] = { {150, 150}, {400, 150}, {650, 150}, {150, 450}, {400, 450}, {650, 450} };
    for (int i = 0; i < 6; i++) { p_glReadPixels(ox + P[i][0], H - 1 - (oy + P[i][1]), 1, 1, GL_RGB, GL_UNSIGNED_BYTE, q); for (int c = 0; c < 3; c++) if (q[c] > mx_) mx_ = q[c]; }
    return mx_ <= 4;
}

// Puesto vacío = en su barra de nombre casi no hay texto (el juego escribe "-")
static const int barras[4][4] = {{116, 257, 372, 290}, {430, 257, 685, 290}, {116, 440, 372, 472}, {430, 440, 685, 472}};
static int vacio[4]; static int host_listo = -1;
static int bot_en[4];   // número de bot que ocupa cada puesto de la sala (0 = ninguno)
// La sala del juego muestra los puestos en este orden de número de jugador (observado):
// puesto 1 = jugador 1, puesto 2 = jugador 3, puesto 3 = jugador 2, puesto 4 = jugador 4
static const int indice_de_puesto[4] = { 1, 3, 2, 4 };
static void leer_bots(void)
{
    static int (*fn)(int);
    if (!fn) { HMODULE m = GetModuleHandleA("cof_bots.dll"); if (m) fn = (void *)GetProcAddress(m, "CofBotEnIndice"); }
    for (int k = 1; k < 4; k++) bot_en[k] = fn ? fn(indice_de_puesto[k]) : 0;
}

static void ver_vacios(void)
{
    static GLubyte buf[260 * 34 * 3];
    for (int k = 0; k < 4; k++) {
        int x0 = barras[k][0] + 2, y0 = barras[k][1] + 2, w = barras[k][2] - barras[k][0] - 4, h = barras[k][3] - barras[k][1] - 4;
        p_glReadPixels(ox + x0, H - (oy + y0 + h), w, h, GL_RGB, GL_UNSIGNED_BYTE, buf);
        int claros = 0; for (int i = 0; i < w * h; i++) { GLubyte *p = buf + 3 * i; GLubyte m = p[0] > p[1] ? p[0] : p[1]; if (p[2] > m) m = p[2]; if (m > 110) claros++; }
        int estaba_vacio = vacio[k];
        vacio[k] = k > 0 && claros < 40;   // el puesto 1 es siempre el anfitrión
        if (k == 0) {
            int rojos = 0, verdes = 0;
            for (int i = 0; i < w * h; i++) { GLubyte *p = buf + 3 * i; if (p[0] > 110 && p[0] > p[1] * 2) rojos++; else if (p[1] > 110 && p[1] > p[0] + 30) verdes++; }
            host_listo = claros < 40 ? -1 : (verdes > rojos ? 1 : 0);
        }
    }
}

// ---------- Botones ----------
static int mx, my, clic, clic_previo; static DWORD aviso_hasta; static const wchar_t *aviso;
static int amigos_abierto;   // (definida en navegador.inc)
static int en_ventana_amigos;   // con la lista de amigos abierta, solo responden SUS botones (no los de la sala de abajo)
static int boton(HDC hdc, int x0, int y0, int x1, int y1, const wchar_t *t)
{
    int sobre = mx >= x0 && mx < x1 && my >= y0 && my < y1 && (!amigos_abierto || en_ventana_amigos);
    if (sobre) rect(x0, y0, x1, y1, 168, 34, 34, 235);
    else { rect(x0, y0, x1, y1, 18, 18, 22, 230); rect(x0, y1 - 2, x1, y1, 168, 34, 34, 255); }
    int a = ancho_texto(hdc, t);
    texto(x0 + (x1 - x0 - a) / 2.0f, y0 + (y1 - y0) / 2.0f + 5, t, 245, 242, 235, 255);
    return sobre && clic && !clic_previo;
}

static void dibujar_cursor(void)
{
    float x = mx, y = my;
    p_glColor4ub(0, 0, 0, 200); p_glBegin(GL_TRIANGLES);
    p_glVertex2f(x - 1, y - 2); p_glVertex2f(x - 1, y + 21); p_glVertex2f(x + 15, y + 15); p_glEnd();
    p_glColor4ub(245, 242, 235, 255); p_glBegin(GL_TRIANGLES);
    p_glVertex2f(x, y); p_glVertex2f(x, y + 18); p_glVertex2f(x + 12, y + 13); p_glEnd();
    p_glColor4ub(190, 38, 38, 255); p_glBegin(GL_TRIANGLES);
    p_glVertex2f(x + 2, y + 6); p_glVertex2f(x + 2, y + 14); p_glVertex2f(x + 7, y + 12); p_glEnd();
}

static WNDPROC proc_juego;
static LRESULT CALLBACK mi_proc(HWND h, UINT m, WPARAM w, LPARAM l);

static void consola(const char *cmd);
static int modo_lanzador(void)
{
    DWORD v = 0, t = sizeof v; HKEY k;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\Valve\\Cry of Fear\\Settings", 0, KEY_READ, &k) == ERROR_SUCCESS) {
        if (RegQueryValueExA(k, "LanzadorModo", NULL, NULL, (BYTE *)&v, &t) != ERROR_SUCCESS) v = 0;
        RegCloseKey(k);
    }
    return (int)v;
}

static void sin_bordes(HWND v)
{
    static int cuenta; if (++cuenta % 60 != 1) return;
    if (modo_lanzador() != 2) return;   // solo si en el lanzador se eligió "Ventana sin bordes"
    RECT rc; if (!GetClientRect(v, &rc)) return;
    HMONITOR mon = MonitorFromWindow(v, MONITOR_DEFAULTTONEAREST); MONITORINFO mi = { sizeof mi };
    if (!GetMonitorInfoA(mon, &mi)) return;
    int mw = mi.rcMonitor.right - mi.rcMonitor.left, mh = mi.rcMonitor.bottom - mi.rcMonitor.top;
    LONG est = GetWindowLongA(v, GWL_STYLE);
    if (rc.right == mw && rc.bottom == mh && (est & WS_CAPTION)) {
        SetWindowLongA(v, GWL_STYLE, (est & ~(WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX)) | WS_POPUP);
        SetWindowPos(v, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top, mw, mh, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        logf_("ventana sin bordes %s", "aplicada");
    }
}

static int soy_invitado; static DWORD soy_invitado_t;
#include "navegador.inc"

static void capa(HDC hdc)
{
    HWND v = WindowFromDC(hdc); RECT rc; if (!v || !GetClientRect(v, &rc)) return;
    if (v != ventana_juego) {
        ventana_juego = v;
        if ((WNDPROC)GetWindowLongPtrA(v, GWLP_WNDPROC) != mi_proc) {   // nunca dos veces la misma ventana
            WNDPROC o = (WNDPROC)SetWindowLongPtrA(v, GWLP_WNDPROC, (LONG_PTR)mi_proc);
            SetPropA(v, "cof_proc_original", (HANDLE)o);
            logf_("ventana %s", "enganchada");
        }
    }
    if (f_reui) sin_bordes(v);
    W = rc.right; H = rc.bottom; ox = (W - 800) / 2; oy = (H - 600) / 2;
    { static int k; if (++k % 15 == 0) { revisar_unir(); revisar_invitacion(); if (k % 300 == 0) poner_nombre_steam(); } }
    if (nav_abierto) {
        sala_abierta = 0;
        if (vx < 0) { vx = W / 2.0f; vy = H / 2.0f; }
        mx = (int)vx; my = (int)vy; if (mx < 0) mx = 0; if (my < 0) my = 0; if (mx > W - 2) mx = W - 2; if (my > H - 2) my = H - 2;
        clic_previo = clic; clic = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0 && GetForegroundWindow() == v;
        p_glPushAttrib(GL_ALL_ATTRIB_BITS);
        if (p_glActiveTextureARB) for (int u = 3; u >= 0; u--) { p_glActiveTextureARB(GL_TEXTURE0_ARB + u); p_glDisable(GL_TEXTURE_2D); }
        p_glDisable(GL_TEXTURE_2D); p_glDisable(GL_DEPTH_TEST); p_glDisable(GL_CULL_FACE); p_glDisable(GL_ALPHA_TEST);
        p_glDisable(GL_LIGHTING); p_glDisable(GL_FOG); p_glDisable(GL_SCISSOR_TEST); p_glDisable(GL_STENCIL_TEST);
        p_glDisable(GL_FRAGMENT_PROGRAM_ARB); p_glDisable(GL_VERTEX_PROGRAM_ARB);
        p_glEnable(GL_BLEND); p_glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        p_glViewport(0, 0, W, H);
        p_glMatrixMode(GL_TEXTURE); p_glPushMatrix(); p_glLoadIdentity();
        p_glMatrixMode(GL_PROJECTION); p_glPushMatrix(); p_glLoadIdentity(); p_glOrtho(0, W, H, 0, -1, 1);
        p_glMatrixMode(GL_MODELVIEW); p_glPushMatrix(); p_glLoadIdentity();
        dibujar_navegador(hdc);
        dibujar_cursor();
        p_glMatrixMode(GL_MODELVIEW); p_glPopMatrix();
        p_glMatrixMode(GL_PROJECTION); p_glPopMatrix();
        p_glMatrixMode(GL_TEXTURE); p_glPopMatrix();
        p_glPopAttrib();
        if (p_glActiveTextureARB) p_glActiveTextureARB(GL_TEXTURE0_ARB);
        return;
    }
    if (W < 800 || H < 600) { sala_abierta = 0; return; }

    static int cuadro; cuadro++;
    int antes = sala_abierta;
    // leer píxeles frena la tarjeta de video: solo cada 20 cuadros (la capa se dibuja en todos)
    if (cuadro % 20 == 0) {
        int botones_posibles = hay_bots() || f_steam;
        // la sala tiene que estar activa en el juego Y verse en pantalla (el menú de pausa la oculta)
        sala_abierta = botones_posibles && sala_juego() && (f_reui ? ver_sala() : !panel_negro());
    }
    if (sala_abierta != antes) {
        logf_(sala_abierta ? "sala %s" : "sala cerrada%s", sala_abierta ? "abierta" : "");
        // en la sala "listo" (+attack) va con ENTER y el clic queda libre para los botones
        consola(sala_abierta ? "unbind MOUSE1; bind ENTER +attack\n" : "bind MOUSE1 +attack; unbind ENTER\n");
    }
    if (!sala_abierta) return;
    if (cuadro % 40 == 0 || !antes) ver_vacios();

    if (!antes) { vx = W / 2.0f; vy = H / 2.0f + 120; }
    if (vx < 0) vx = 0; if (vy < 0) vy = 0; if (vx > W - 2) vx = W - 2; if (vy > H - 2) vy = H - 2;
    mx = (int)vx; my = (int)vy;
    clic_previo = clic; clic = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0 && GetForegroundWindow() == v;

    p_glPushAttrib(GL_ALL_ATTRIB_BITS);
    if (p_glActiveTextureARB) for (int u = 3; u >= 0; u--) { p_glActiveTextureARB(GL_TEXTURE0_ARB + u); p_glDisable(GL_TEXTURE_2D); }
    p_glDisable(GL_TEXTURE_2D); p_glDisable(GL_DEPTH_TEST); p_glDisable(GL_CULL_FACE); p_glDisable(GL_ALPHA_TEST);
    p_glDisable(GL_LIGHTING); p_glDisable(GL_FOG); p_glDisable(GL_SCISSOR_TEST); p_glDisable(GL_STENCIL_TEST);
    p_glDisable(GL_FRAGMENT_PROGRAM_ARB); p_glDisable(GL_VERTEX_PROGRAM_ARB);
    p_glEnable(GL_BLEND); p_glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    p_glViewport(0, 0, W, H);
    p_glMatrixMode(GL_TEXTURE); p_glPushMatrix(); p_glLoadIdentity();
    p_glMatrixMode(GL_PROJECTION); p_glPushMatrix(); p_glLoadIdentity(); p_glOrtho(0, W, H, 0, -1, 1);
    p_glMatrixMode(GL_MODELVIEW); p_glPushMatrix(); p_glLoadIdentity();
    preparar_letra(hdc);

    if (mi_nombre[0] && host_listo >= 0) {
        int x0 = ox + barras[0][0], y0 = oy + barras[0][1], x1 = ox + barras[0][2], y1 = oy + barras[0][3];
        wchar_t linea[128]; swprintf(linea, 128, L"%ls  \u00B7  %ls", mi_nombre, host_listo ? T_LISTO : T_NOLISTO);
        rect(x0 + 1, y0 + 1, x1 - 1, y1 - 1, 6, 6, 7, 255);
        int a = ancho_texto(hdc, linea);
        if (host_listo) texto(x0 + (x1 - x0 - a) / 2.0f, y0 + (y1 - y0) / 2.0f + 5, linea, 120, 200, 120, 255);
        else texto(x0 + (x1 - x0 - a) / 2.0f, y0 + (y1 - y0) / 2.0f + 5, linea, 220, 70, 70, 255);
    }
    if (cuadro % 5 == 0) leer_bots();
    for (int k = 1; k < 4; k++) {
        int x0 = ox + barras[k][0], y0 = oy + barras[k][1], x1 = ox + barras[k][2], y1 = oy + barras[k][3];
        if (bot_en[k]) {   // puesto ocupado por un bot: nombre al instante + QUITAR
            rect(x0 + 1, y0 + 1, x1 - 1, y1 - 1, 6, 6, 7, 255);
            wchar_t linea[64];
            if (bot_en[k] > 0) swprintf(linea, 64, L"Bot %d  \u00B7  %ls", bot_en[k], T_LISTO); else swprintf(linea, 64, L"Bot  \u00B7  ...");
            texto(x0 + 12, y0 + (y1 - y0) / 2.0f + 5, linea, 120, 200, 120, 255);
            int aq = ancho_texto(hdc, T_QUITAR) + 24;
            if (boton(hdc, x1 - 2 - aq, y0 + 2, x1 - 2, y1 - 2, T_QUITAR)) {
                char c[48]; snprintf(c, sizeof c, "cof_kickbot %d\n", bot_en[k]); consola(c);
                bot_en[k] = 0; logf_("quitar %s", "bot");
            }
            continue;
        }
        if (!vacio[k]) continue;
        int con_bot = hay_bots(), con_inv = f_steam;
        int mitad = con_bot && con_inv ? (x0 + x1) / 2 : (con_inv ? x1 + 3 : x0 - 3);   // uno solo: ancho completo
        rect(x0, y0, x1, y1, 6, 6, 7, 255);   // tapa el "-" del juego
        if (con_inv && boton(hdc, x0 + 2, y0 + 2, mitad - 3, y1 - 2, T_INV)) {
            abrir_amigos(); logf_("clic %s", "invitar");   // lista de amigos para invitar de verdad a la sala
        }
        if (con_bot && boton(hdc, mitad + 3, y0 + 2, x1 - 2, y1 - 2, T_BOT)) {
            char c[48]; snprintf(c, sizeof c, "cof_addbot 0 %d\n", indice_de_puesto[k]); consola(c);
            bot_en[k] = -1; logf_("clic %s", "bot");   // se muestra al instante; leer_bots trae el número real
        }
    }
    {
        rect(ox + 150, oy + 498, ox + 650, oy + 548, 3, 3, 4, 255);
        int a = ancho_texto(hdc, T_ENTER); texto(W / 2.0f - a / 2.0f, oy + 513, T_ENTER, 235, 232, 224, 255);
        a = ancho_texto(hdc, T_KICK); texto(W / 2.0f - a / 2.0f, oy + 540, T_KICK, 150, 146, 136, 255);
    }
    if (amigos_abierto) { en_ventana_amigos = 1; dibujar_amigos(hdc); en_ventana_amigos = 0; }
    if (aviso && GetTickCount() < aviso_hasta) {
        int a = ancho_texto(hdc, aviso), y = oy + 512;
        rect(W / 2.0f - a / 2.0f - 18, y - 20, W / 2.0f + a / 2.0f + 18, y + 12, 10, 10, 12, 235);
        rect(W / 2.0f - a / 2.0f - 18, y - 20, W / 2.0f - a / 2.0f - 15, y + 12, 190, 38, 38, 255);
        texto(W / 2.0f - a / 2.0f, y + 1, aviso, 245, 242, 235, 255);
    }
    dibujar_cursor();

    p_glMatrixMode(GL_MODELVIEW); p_glPopMatrix();
    p_glMatrixMode(GL_PROJECTION); p_glPopMatrix();
    p_glMatrixMode(GL_TEXTURE); p_glPopMatrix();
    p_glPopAttrib();
    if (p_glActiveTextureARB) p_glActiveTextureARB(GL_TEXTURE0_ARB);
}

// Engancha el mouse en todos los módulos del juego (hw.dll, vgui.dll, client.dll...): cualquiera puede recentrarlo
static void enganchar_todos(void)
{
    // Solo los módulos del juego que leen o recentran el mouse (recorrer todos colgaba el juego)
    static const char *mods[] = { "hw.dll", "vgui.dll", "client.dll" };
    for (int i = 0; i < 3; i++) {
        HMODULE m = GetModuleHandleA(mods[i]);
        enganchar_iat(m, "USER32.dll", "SetCursorPos", (void *)mi_SetCursorPos, (void **)&real_SetCursorPos);
        enganchar_iat(m, "USER32.dll", "GetCursorPos", (void *)mi_GetCursorPos, (void **)&real_GetCursorPos);
    }
}

// ---- CHAT VISIBLE: el juego no muestra la línea que escribes con "messagemode" (Y). La capa la sigue y la dibuja.
static int chat_abierto; static wchar_t chat_txt[128]; static int chat_n, chat_saltar;
static const char *motor_str(int i, const char *arg)   // gEngfuncs (client.dll + 0x1b2608), función número i
{
    BYTE *c = (BYTE *)GetModuleHandleA("client.dll"); if (!c) return NULL;
    const char *(*fn)(const char *) = *(const char *(**)(const char *))(c + 0x1b2608 + 4 * i);
    return fn ? fn(arg) : NULL;
}
static int en_partida(void)
{
    const char *(*nivel)(void) = NULL; BYTE *c = (BYTE *)GetModuleHandleA("client.dll"); if (!c) return 0;
    nivel = *(const char *(**)(void))(c + 0x1b2608 + 4 * 74);   // pfnGetLevelName (índice 74 en APIProxy.h)
    const char *n = nivel ? nivel() : NULL;
    return n && n[0] && !strstr(n, "c_game_menu");
}
static void chat_tecla(UINT m, WPARAM w)
{
    if (!chat_abierto) {
        if (m != WM_KEYDOWN || (GetKeyState(VK_CONTROL) & 0x8000) || nav_abierto || sala_abierta || !en_partida()) return;
        const char *k = motor_str(73, "messagemode");             // pfnKey_LookupBinding: tecla del chat (normalmente "y")
        if (!k || strlen(k) != 1) k = "y";
        if ((int)w != toupper((unsigned char)k[0])) return;
        chat_abierto = 1; chat_n = 0; chat_txt[0] = 0; chat_saltar = 1; return;   // el WM_CHAR de esta misma tecla no cuenta
    }
    if (m == WM_KEYDOWN && (w == VK_RETURN || w == VK_ESCAPE)) { chat_abierto = 0; return; }
    if (m == WM_KEYDOWN && w == VK_BACK) { if (chat_n > 0) chat_txt[--chat_n] = 0; return; }
    if (m == WM_CHAR) {
        if (chat_saltar) { chat_saltar = 0; return; }
        if (w >= 32 && w != 127 && chat_n < 120) { chat_txt[chat_n++] = (wchar_t)w; chat_txt[chat_n] = 0; }
    }
}
static void dibujar_chat(HDC hdc, int W, int H)
{
    if (!chat_abierto) return;
    if (!en_partida()) { chat_abierto = 0; return; }
    preparar_letra(hdc);
    p_glPushAttrib(GL_ALL_ATTRIB_BITS);
    if (p_glActiveTextureARB) for (int u = 3; u >= 0; u--) { p_glActiveTextureARB(GL_TEXTURE0_ARB + u); p_glDisable(GL_TEXTURE_2D); }
    p_glDisable(GL_TEXTURE_2D); p_glDisable(GL_DEPTH_TEST); p_glDisable(GL_CULL_FACE); p_glDisable(GL_ALPHA_TEST);
    p_glDisable(GL_LIGHTING); p_glDisable(GL_FOG); p_glDisable(GL_SCISSOR_TEST); p_glDisable(GL_STENCIL_TEST);
    p_glDisable(GL_FRAGMENT_PROGRAM_ARB); p_glDisable(GL_VERTEX_PROGRAM_ARB);
    p_glEnable(GL_BLEND); p_glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    p_glViewport(0, 0, W, H);
    p_glMatrixMode(GL_TEXTURE); p_glPushMatrix(); p_glLoadIdentity();
    p_glMatrixMode(GL_PROJECTION); p_glPushMatrix(); p_glLoadIdentity(); p_glOrtho(0, W, H, 0, -1, 1);
    p_glMatrixMode(GL_MODELVIEW); p_glPushMatrix(); p_glLoadIdentity();
    wchar_t linea[160]; int parpadeo = (GetTickCount() / 500) % 2;
    swprintf(linea, 160, L"%ls %ls%ls", TX(L"Decir:", L"Say:"), chat_txt, parpadeo ? L"_" : L"");
    float x0 = 24, y1 = H * 0.70f, y0 = y1 - 34; int a = ancho_texto(hdc, linea); float x1 = x0 + (a + 32 > 360 ? a + 32 : 360);
    rect(x0, y0, x1, y1, 10, 10, 12, 210);
    rect(x0, y0, x0 + 3, y1, 168, 34, 34, 255);
    texto(x0 + 14, y0 + 22, linea, 245, 242, 235, 255);
    p_glMatrixMode(GL_MODELVIEW); p_glPopMatrix();
    p_glMatrixMode(GL_PROJECTION); p_glPopMatrix();
    p_glMatrixMode(GL_TEXTURE); p_glPopMatrix();
    p_glPopAttrib();
    if (p_glActiveTextureARB) p_glActiveTextureARB(GL_TEXTURE0_ARB);
}

// ---- ANTI-CONGELAMIENTO (anfitrión): si alguien sale y el servidor queda en pausa (el juego no la quita), se quita.
// cof_servidor.dll da la hora de su último tic y de la última salida; aquí se mira cada medio segundo.
static void revisar_pausa(void)
{
    static DWORD t, avisado; DWORD ahora = GetTickCount();
    if (ahora - t < 500) return; t = ahora;
    HMODULE m = GetModuleHandleA("cof_servidor.dll"); if (!m) return;
    void (*lat)(DWORD *, DWORD *) = (void (*)(DWORD *, DWORD *))GetProcAddress(m, "CofLatido"); if (!lat) return;
    DWORD tic, salida; lat(&tic, &salida);
    if (!tic || !salida || !en_partida() || sala_juego()) return;            // en la sala la pausa es del juego
    int detenido = ahora - tic > 1500, tras_salida = (int)(tic - salida) > -3000 && (int)(tic - salida) < 3000;
    if (detenido && tras_salida && ahora - avisado > 4000) {
        avisado = ahora; consola("unpause\n"); logf_("anti-congelamiento: %s", "servidor detenido tras una salida, unpause");
    }
}

// ---- RECONEXIÓN AUTOMÁTICA (invitado): el motor echa al invitado en algunos cambios de mapa ("Reliable channel
// overflow"). Si estaba en una partida cooperativa por Steam y vuelve al menú, se reconecta solo en 5 s (Esc cancela).
static int rec_pendiente, rec_intentos, rec_volviendo; static DWORD rec_t, rec_ultimo_juego, rec_ventana_ini, rec_conecto_t;
static DWORD ultimo_esc;   // ESC reciente = el invitado abrió el menú: si sale, es a propósito
static int nivel_es_menu(void)
{
    // 1 = fuera de partida, 0 = en partida, -1 = no se sabe. En un cambio de mapa el nombre pasa directo del viejo al
    // nuevo; queda vacío solo al desconectarse (visto en el registro), así que basta un instante vacío.
    static DWORD vacio_desde; static char antes[64];
    BYTE *c = (BYTE *)GetModuleHandleA("client.dll"); if (!c) return -1;
    const char *(*nivel)(void) = *(const char *(**)(void))(c + 0x1b2608 + 4 * 74);   // pfnGetLevelName
    const char *n = nivel ? nivel() : NULL; if (!n) n = "";
    if (strncmp(n, antes, 63)) { strncpy(antes, n, 63); logf_("reconexión: mapa ahora \"%s\"", n); }
    if (!n[0]) { if (!vacio_desde) vacio_desde = GetTickCount(); return GetTickCount() - vacio_desde > 80 ? 1 : -1; }
    vacio_desde = 0;
    return strstr(n, "c_game_menu") ? 1 : 0;
}
static void revisar_reconexion(void)
{
    DWORD ahora = GetTickCount();
    if (!soy_invitado) return;
    // tras reconectar: mantener cerrada la ventana "Desconectado" durante 4 s
    if (rec_volviendo && ahora - rec_conecto_t < 4000) {
        static DWORD th; if (ahora - th > 150) { th = ahora; consola("gameui_hide\n"); }
    }
    int menu = nivel_es_menu(); if (menu < 0) return;
    if (!menu) {
        rec_ultimo_juego = ahora; if (ahora - rec_ventana_ini > 120000) rec_intentos = 0;
        if (rec_volviendo && ahora - rec_conecto_t > 4000) { rec_volviendo = 0; logf_("reconexión: %s", "de vuelta en la partida"); }
        return;
    }
    if (rec_volviendo && ahora - rec_conecto_t < 8000) return;            // conectando: esperar antes de otro intento
    if (!rec_ultimo_juego || ahora - rec_ultimo_juego > 30000 || rec_intentos >= 5) return;
    if (ultimo_esc && ultimo_esc + 20000 > rec_ultimo_juego) {           // salió con el menú: a propósito
        logf_("reconexión: %s", "salida voluntaria (ESC reciente), no reconecto"); rec_ultimo_juego = 0; return;
    }
    if (!rec_intentos) rec_ventana_ini = ahora;
    rec_intentos++; rec_volviendo = 1; rec_conecto_t = ahora;
    char c[180]; snprintf(c, sizeof c, "gameui_hide\npassword \"%s\"\nconnect 127.0.0.1:27016\n", clave_ultima);
    consola(c); logf_("reconexión: %s", "expulsado: reconectando al instante");
}
static void dibujar_reconexion(HDC hdc, int W, int H)
{
    if (!rec_pendiente) return;
    int falta = (int)(rec_t - GetTickCount()); if (falta < 0) falta = 0;
    preparar_letra(hdc);
    p_glPushAttrib(GL_ALL_ATTRIB_BITS);
    if (p_glActiveTextureARB) for (int u = 3; u >= 0; u--) { p_glActiveTextureARB(GL_TEXTURE0_ARB + u); p_glDisable(GL_TEXTURE_2D); }
    p_glDisable(GL_TEXTURE_2D); p_glDisable(GL_DEPTH_TEST); p_glDisable(GL_CULL_FACE); p_glDisable(GL_ALPHA_TEST);
    p_glDisable(GL_LIGHTING); p_glDisable(GL_FOG); p_glDisable(GL_SCISSOR_TEST); p_glDisable(GL_STENCIL_TEST);
    p_glDisable(GL_FRAGMENT_PROGRAM_ARB); p_glDisable(GL_VERTEX_PROGRAM_ARB);
    p_glEnable(GL_BLEND); p_glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    p_glViewport(0, 0, W, H);
    p_glMatrixMode(GL_TEXTURE); p_glPushMatrix(); p_glLoadIdentity();
    p_glMatrixMode(GL_PROJECTION); p_glPushMatrix(); p_glLoadIdentity(); p_glOrtho(0, W, H, 0, -1, 1);
    p_glMatrixMode(GL_MODELVIEW); p_glPushMatrix(); p_glLoadIdentity();
    wchar_t l1[96], l2[96];
    swprintf(l1, 96, TX(L"Reconectando a la partida en %d s...", L"Reconnecting to the game in %d s..."), (falta + 999) / 1000);
    wcscpy(l2, TX(L"ESC para cancelar", L"ESC to cancel"));
    int a1 = ancho_texto(hdc, l1), a2 = ancho_texto(hdc, l2), a = a1 > a2 ? a1 : a2;
    float x0 = W / 2.0f - a / 2.0f - 24, x1 = W / 2.0f + a / 2.0f + 24, y0 = H * 0.78f, y1 = y0 + 64;
    rect(x0, y0, x1, y1, 10, 10, 12, 235); rect(x0, y0, x1, y0 + 3, 168, 34, 34, 255);
    texto(W / 2.0f - a1 / 2.0f, y0 + 28, l1, 245, 242, 235, 255);
    texto(W / 2.0f - a2 / 2.0f, y0 + 50, l2, 163, 158, 146, 255);
    p_glMatrixMode(GL_MODELVIEW); p_glPopMatrix();
    p_glMatrixMode(GL_PROJECTION); p_glPopMatrix();
    p_glMatrixMode(GL_TEXTURE); p_glPopMatrix();
    p_glPopAttrib();
    if (p_glActiveTextureARB) p_glActiveTextureARB(GL_TEXTURE0_ARB);
}

static LRESULT CALLBACK mi_proc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_KEYDOWN && w == VK_ESCAPE) ultimo_esc = GetTickCount();
    if (m == WM_KEYDOWN || m == WM_CHAR) chat_tecla(m, w);
    if (nav_abierto) {
        if (m == WM_LBUTTONDOWN || m == WM_LBUTTONUP || m == WM_LBUTTONDBLCLK || m == WM_RBUTTONDOWN || m == WM_RBUTTONUP || m == WM_MOUSEMOVE) return 0;
        if (nav_tecla(m, w)) return 0;   // el teclado es para la pantalla de partidas
    }
    if (sala_abierta) {
        if (m == WM_LBUTTONDOWN || m == WM_LBUTTONUP || m == WM_LBUTTONDBLCLK) return 0;   // el clic es para los botones
    }
    WNDPROC orig = (WNDPROC)GetPropA(h, "cof_proc_original");
    return CallWindowProcA(orig ? orig : DefWindowProcA, h, m, w, l);
}

static void consola(const char *cmd)
{
    BYTE *c = (BYTE *)GetModuleHandleA("client.dll"); if (!c) return;
    void (*fn)(const char *) = *(void (**)(const char *))(c + 0x1b2658);
    if (fn) { fn(cmd); logf_("consola: %s", cmd); }
}

// ---------- Brillo y gamma por software: funcionan en ventana, pantalla completa y sin bordes ----------
static float cvar(const char *n)
{
    BYTE *c = (BYTE *)GetModuleHandleA("client.dll"); if (!c) return -1;
    float (*fn)(const char *) = *(float (**)(const char *))(c + 0x1b2644);   // gEngfuncs.pfnGetCvarFloat
    return fn ? fn(n) : -1;
}
static float brillo = 1, gamma_ = 2.5f;
static void aplicar_brillo(int W, int H)
{
    float m = 1.0f + (gamma_ - 2.5f) * 0.6f;               // gamma: multiplica (derecha = más claro)
    if (brillo < 1) m *= 0.8f + 0.2f * brillo;
    float lift = brillo > 1 ? (brillo - 1) * 0.10f : 0;      // brillo: levanta las sombras
    if (m < 0.5f) m = 0.5f; if (m > 1.8f) m = 1.8f;
    if (m > 0.99f && m < 1.01f && lift < 0.005f) return;
    p_glPushAttrib(GL_ALL_ATTRIB_BITS);
    if (p_glActiveTextureARB) for (int u = 3; u >= 0; u--) { p_glActiveTextureARB(GL_TEXTURE0_ARB + u); p_glDisable(GL_TEXTURE_2D); }
    p_glDisable(GL_TEXTURE_2D); p_glDisable(GL_DEPTH_TEST); p_glDisable(GL_CULL_FACE); p_glDisable(GL_ALPHA_TEST);
    p_glDisable(GL_FOG); p_glDisable(GL_SCISSOR_TEST); p_glDisable(GL_STENCIL_TEST);
    p_glDisable(GL_FRAGMENT_PROGRAM_ARB); p_glDisable(GL_VERTEX_PROGRAM_ARB);
    p_glEnable(GL_BLEND); p_glViewport(0, 0, W, H);
    p_glMatrixMode(GL_TEXTURE); p_glPushMatrix(); p_glLoadIdentity();
    p_glMatrixMode(GL_PROJECTION); p_glPushMatrix(); p_glLoadIdentity(); p_glOrtho(0, 1, 1, 0, -1, 1);
    p_glMatrixMode(GL_MODELVIEW); p_glPushMatrix(); p_glLoadIdentity();
    if (m > 1) {   // dst * m  (en pasos de hasta x2)
        float r = m;
        while (r > 1.001f) { float k = r > 2 ? 1 : r - 1; p_glBlendFunc(0x0306 /*DST_COLOR*/, 1 /*ONE*/); GLubyte c = (GLubyte)(k * 255); rect(0, 0, 1, 1, c, c, c, 255); r /= (1 + k); }
    } else if (m < 1) { p_glBlendFunc(0 /*ZERO*/, 0x0300 /*SRC_COLOR*/); GLubyte c = (GLubyte)(m * 255); rect(0, 0, 1, 1, c, c, c, 255); }
    if (lift > 0) { p_glBlendFunc(0x0307 /*ONE_MINUS_DST_COLOR*/, 1); GLubyte c = (GLubyte)(lift * 255); rect(0, 0, 1, 1, c, c, c, 255); }
    p_glMatrixMode(GL_MODELVIEW); p_glPopMatrix();
    p_glMatrixMode(GL_PROJECTION); p_glPopMatrix();
    p_glMatrixMode(GL_TEXTURE); p_glPopMatrix();
    p_glPopAttrib();
    if (p_glActiveTextureARB) p_glActiveTextureARB(GL_TEXTURE0_ARB);
}

// El motor cambia el gamma de la tarjeta (solo sirve en pantalla completa y altera el escritorio): se anula
static void anular_gamma_tarjeta(void)
{
    BYTE *f = (BYTE *)GetProcAddress(GetModuleHandleA("gdi32.dll"), "SetDeviceGammaRamp");
    if (!f) return;
    static const BYTE cod[] = { 0xB8, 0x01, 0x00, 0x00, 0x00, 0xC2, 0x08, 0x00 };   // mov eax,1 ; ret 8
    DWORD v; if (VirtualProtect(f, sizeof cod, PAGE_EXECUTE_READWRITE, &v)) { memcpy(f, cod, sizeof cod); VirtualProtect(f, sizeof cod, v, &v); logf_("gamma de tarjeta %s", "anulado"); }
}

// ---- Cámara del juego: se intercepta V_CalcRefdef de client.dll (el motor la llama cada cuadro con la
// posición y orientación exactas de la vista). ref_params_t: vieworg[3], viewangles[3], forward[3], right[3], up[3]
static float cam[15]; static volatile int cam_ok; static volatile DWORD cam_t;
static void (*orig_calc)(float *);
static void mi_calc(float *rp)
{
    orig_calc(rp);
    memcpy(cam, rp, sizeof(float) * 15); cam_ok = 1; cam_t = GetTickCount();
}
static void enganchar_camara(void)
{
    static int hecho; if (hecho) return;
    HMODULE c = GetModuleHandleA("client.dll"), hw = GetModuleHandleA("hw.dll"); if (!c || !hw) return;
    void *f = (void *)GetProcAddress(c, "V_CalcRefdef"); if (!f) { hecho = 1; logf_("camara: %s", "client.dll sin V_CalcRefdef"); return; }
    // el motor guarda el puntero a esa función en su tabla de funciones del cliente: buscarlo y cambiarlo
    IMAGE_DOS_HEADER *dh = (IMAGE_DOS_HEADER *)hw; IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)((BYTE *)hw + dh->e_lfanew);
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++, sec++) {
        if (!(sec->Characteristics & IMAGE_SCN_MEM_WRITE)) continue;
        void **p = (void **)((BYTE *)hw + sec->VirtualAddress), **fin = (void **)((BYTE *)p + sec->Misc.VirtualSize);
        for (; p < fin; p++) if (*p == f) {
            orig_calc = (void (*)(float *))f; *p = (void *)mi_calc; hecho = 1;
            logf_("camara: %s", "enganchada (V_CalcRefdef)"); return;
        }
    }
    static int veces; if (++veces > 30) { hecho = 1; logf_("camara: %s", "no encontré el puntero en hw.dll"); }
}

// ---- Luces en el juego del INVITADO: no tiene cof_halos.dll (el servidor corre en el PC del anfitrión), así que
// busca los objetos en las entidades que el cliente recibe. Desplazamientos del SDK (i686): cl_enginefunc en
// client.dll+0x1b2608: GetLocalPlayer +204, GetEntityByIndex +212, pEventAPI +336. cl_entity_t: curstate.messagenum
// +700, curstate.effects +748, origin +2888, model +2964 (model_t: nombre al inicio).
static int es_objeto_luz(const char *m)
{
    if (!strncmp(m, "models/ammo/", 12)) return 1;
    if (!strncmp(m, "models/weapons/", 15)) return strstr(m, "/w_") != NULL && !strstr(m, "flashlight") && !strstr(m, "lantern") && !strstr(m, "camera") && !strstr(m, "mobile");
    if (!strncmp(m, "models/items/", 13)) return !strstr(m, "ladder") && !strstr(m, "rope") && !strstr(m, "tv_frame") && !strstr(m, "padlock") && !strstr(m, "doorknob");
    return 0;
}
static int halos_cliente(float *d, int max)
{
    if (!soy_invitado || GetTickCount() - soy_invitado_t < 2000) return -1;
    // cambio de mapa / carga: el juego deja de calcular la cámara y va borrando las entidades -> pausa total,
    // y se reanuda 3 s después de que la cámara vuelve a moverse (si no, el juego del invitado se colgaba)
    { static DWORD vuelve; DWORD ahora = GetTickCount();
      if (!cam_ok || ahora - cam_t > 150) { vuelve = 0; return -1; }
      if (!vuelve) vuelve = ahora;
      if (ahora - vuelve < 3000) return -1; }   // menú/carga: las funciones del juego que usa cuelgan fuera de una partida
    static DWORD t_motivo; const char *motivo = NULL;
    #define FALLA(m) do { motivo = m; goto falla; } while (0)
    char *c = (char *)GetModuleHandleA("client.dll"); if (!c) FALLA("sin client.dll");
    char *ef = c + 0x1b2608;
    char *(*local)(void) = *(char *(**)(void))(ef + 204);
    char *(*ent)(int) = *(char *(**)(int))(ef + 212);
    void (*angulos)(float *) = *(void (**)(float *))(ef + 136);
    char **ev = *(char ***)(ef + 336);
    if (!local || !ent || !ev) FALLA("tabla del motor vacía");
    char *yo = local(); if (!yo) FALLA("sin jugador local");
    int msg = *(int *)(yo + 700), yo_i = *(int *)yo;
    if (1) { memcpy(d, cam, sizeof(float) * 3); memcpy(d + 3, cam + 6, sizeof(float) * 9); }
    else {   // plan B: posición del jugador + ángulos de la vista
        float *o = (float *)(yo + 2888), a[3] = { 0 }; if (angulos) angulos(a);
        float p = a[0] * 0.0174533f, y = a[1] * 0.0174533f, r = a[2] * 0.0174533f;
        float sp = sinf(p), cp = cosf(p), sy = sinf(y), cy = cosf(y), sr = sinf(r), cr = cosf(r);
        d[0] = o[0]; d[1] = o[1]; d[2] = o[2] + 28;
        d[3] = cp * cy; d[4] = cp * sy; d[5] = -sp;
        d[6] = -sr * sp * cy + cr * sy; d[7] = -sr * sp * sy - cr * cy; d[8] = -sr * cp;
        d[9] = cr * sp * cy + sr * sy; d[10] = cr * sp * sy - sr * cy; d[11] = cr * cp;
    }
    d[12] = d[13] = 0; d[14] = 28;
    void (*pred)(int, int) = (void *)ev[40 / 4]; void (*push)(void) = (void *)ev[44 / 4]; void (*pop)(void) = (void *)ev[48 / 4];
    void (*solid)(int) = (void *)ev[52 / 4]; void (*hull)(int) = (void *)ev[56 / 4];
    void (*traza)(float *, float *, int, int, void *) = (void *)ev[60 / 4];
    int n = 0; char tr[68];
    pred(0, 1); push(); solid(yo_i - 1); hull(2);
    for (int i = 1; i < 2048 && n < max; i++) {
        char *e = ent(i); if (!e) continue;
        if (*(int *)(e + 700) != msg || (*(int *)(e + 748) & 128 /*EF_NODRAW*/)) continue;   // no está en este cuadro o invisible
        char *mo = *(char **)(e + 2964); if (!mo || !es_objeto_luz(mo)) continue;
        float *o = (float *)(e + 2888), p[3] = { o[0], o[1], o[2] + 6 };
        float dx = p[0] - d[0], dy = p[1] - d[1], dz = p[2] - d[2], dist = sqrtf(dx * dx + dy * dy + dz * dz);
        if (dist > 790 || dx * d[3] + dy * d[4] + dz * d[5] < 8) continue;
        memset(tr, 0, sizeof tr); traza(d, p, 8 /*PM_WORLD_ONLY: solo paredes*/, -1, tr);
        if (*(float *)(tr + 16) < 1.0f - 6.0f / (dist > 6 ? dist : 6)) continue;   // tapado por una pared
        float *t = d + 15 + n * 4; t[0] = p[0]; t[1] = p[1]; t[2] = p[2]; t[3] = dist; n++;
    }
    pop();
    if (GetTickCount() - t_motivo > 4000) { t_motivo = GetTickCount(); char l[96]; snprintf(l, sizeof l, "invitado: %d objetos con luz (cámara %s)", n, cam_ok && GetTickCount() - cam_t < 500 ? "exacta" : "plan B"); logf_("halos: %s", l); }
    return n;
falla:
    if (GetTickCount() - t_motivo > 4000) { t_motivo = GetTickCount(); logf_("halos invitado: %s", motivo); }
    return -1;
    #undef FALLA
}

// ---- Item glow: luces sobre los objetos del suelo, dibujadas aquí (el renderizador del juego no las mostraba).
// cof_halos.dll (servidor) entrega la vista del anfitrión y los objetos visibles; se proyectan a la pantalla.
static void dibujar_halos(HDC hdc)
{
    { static int hay = -1; static DWORD t; if (hay < 0 || GetTickCount() - t > 5000) { t = GetTickCount(); hay = existe("cryoffear\\addons\\cof_halos\\cof_halos.dll"); } if (!hay) return; }   // solo con el mod Item glow instalado
    static int (*fn)(float *, int); static DWORD t_busca;
    if (!fn && GetTickCount() - t_busca > 2000) { t_busca = GetTickCount();   // anfitrión: datos del servidor; invitado: los busca el cliente
               HMODULE m = GetModuleHandleA("cof_halos.dll"); if (m) fn = (void *)GetProcAddress(m, "CofHalos");
               if (fn) logf_("halos: conectado con %s", "cof_halos.dll"); }
    static float d[15 + 4 * 96];
    // inventario (y pantallas sin mundo): el juego deja los costados en negro puro -> no dibujar luces
    { static int cuadro, oculto; HWND vv = WindowFromDC(hdc); RECT rr;
      if (++cuadro % 6 == 0 && vv && GetClientRect(vv, &rr) && rr.right > 64) {
          int mx_ = 0; GLubyte q[3]; p_glPixelStorei(GL_PACK_ALIGNMENT, 1); p_glReadBuffer(GL_BACK);
          static const float X[4] = { 0.03f, 0.12f, 0.88f, 0.97f }, Y[3] = { 0.15f, 0.5f, 0.85f };
          for (int a = 0; a < 4; a++) for (int b = 0; b < 3; b++) {
              p_glReadPixels((int)(rr.right * X[a]), (int)(rr.bottom * Y[b]), 1, 1, GL_RGB, GL_UNSIGNED_BYTE, q);
              for (int c = 0; c < 3; c++) if (q[c] > mx_) mx_ = q[c];
          }
          oculto = mx_ <= 2;
      }
      if (oculto) return; }
    int n = fn ? fn(d, 96) : -1;
    if (n < 0) n = halos_cliente(d, 96);   // invitado (el menú también carga cof_halos.dll, pero sin datos de esta partida)
    static float prueba_fn[15];   // aparte: CofHalos siempre escribe 15 valores de cabecera
    { static int dijo; if (!dijo && n >= 0 && (!fn || fn(prueba_fn, 0) < 0)) { dijo = 1; logf_("halos: %s", "modo invitado (objetos del cliente)"); } }
    static DWORD t_log; int log_ahora = GetTickCount() - t_log > 4000;
    if (log_ahora) { t_log = GetTickCount(); char l[160]; snprintf(l, sizeof l, "%d luces, ojo %d,%d,%d adelante %.2f,%.2f,%.2f", n, (int)d[0], (int)d[1], (int)d[2], d[3], d[4], d[5]); logf_("halos: %s", n >= 0 ? l : "sin datos (no es cooperativo o no hay anfitrión)"); }
    if (n <= 0) return;
    HWND v = WindowFromDC(hdc); RECT rc; if (!v || !GetClientRect(v, &rc)) { if (log_ahora) logf_("halos diag: %s", "sin ventana"); return; }
    int w = rc.right, h = rc.bottom; if (w < 64 || h < 64) { if (log_ahora) logf_("halos diag: %s", "ventana chica"); return; }
    // Cámara exacta del cuadro (V_CalcRefdef del cliente): sin atraso al girar ni al correr
    if (cam_ok && GetTickCount() - cam_t < 500) { memcpy(d, cam, sizeof(float) * 3); memcpy(d + 3, cam + 6, sizeof(float) * 9); }
    float fov = cvar("default_fov"); if (fov < 50 || fov > 130) fov = 90;
    float esc = (w / 2.0f) / tanf(fov * 3.14159265f / 360.0f);   // Cry of Fear: el fov horizontal cubre todo el ancho (medido con capturas)
    p_glPushAttrib(GL_ALL_ATTRIB_BITS);
    if (p_glActiveTextureARB) for (int u = 3; u >= 0; u--) { p_glActiveTextureARB(GL_TEXTURE0_ARB + u); p_glDisable(GL_TEXTURE_2D); }
    p_glDisable(GL_TEXTURE_2D); p_glDisable(GL_DEPTH_TEST); p_glDisable(GL_CULL_FACE); p_glDisable(GL_ALPHA_TEST);
    p_glDisable(GL_LIGHTING); p_glDisable(GL_FOG); p_glDisable(GL_SCISSOR_TEST); p_glDisable(GL_STENCIL_TEST);
    p_glDisable(GL_FRAGMENT_PROGRAM_ARB); p_glDisable(GL_VERTEX_PROGRAM_ARB);
    p_glEnable(GL_BLEND); p_glBlendFunc(GL_SRC_ALPHA, 1 /*GL_ONE: suma luz*/);
    p_glShadeModel(0x1D01 /*GL_SMOOTH: degradé del centro al borde (el juego deja GL_FLAT)*/); p_glColorMask(1, 1, 1, 1);
    { static void (WINAPI *usar)(GLuint); static int b; if (!b) { b = 1; usar = (void *)p_wglGetProcAddress("glUseProgram"); } if (usar) usar(0); }
    p_glViewport(0, 0, w, h);
    p_glMatrixMode(GL_TEXTURE); p_glPushMatrix(); p_glLoadIdentity();
    p_glMatrixMode(GL_PROJECTION); p_glPushMatrix(); p_glLoadIdentity(); p_glOrtho(0, w, h, 0, -1, 1);
    p_glMatrixMode(GL_MODELVIEW); p_glPushMatrix(); p_glLoadIdentity();
    for (int i = 0; i < n; i++) {
        float *o = d + 15 + i * 4, dx = o[0] - d[0], dy = o[1] - d[1], dz = o[2] - d[2];
        float zf = dx * d[3] + dy * d[4] + dz * d[5];
        if (log_ahora && i == 0) { char l[200]; snprintf(l, sizeof l, "obj %d,%d,%d ojo %d,%d,%d f %.2f,%.2f,%.2f zf %.0f cam %s %lums", (int)o[0], (int)o[1], (int)o[2], (int)d[0], (int)d[1], (int)d[2], d[3], d[4], d[5], zf, cam_ok ? "si" : "no", (unsigned long)(GetTickCount() - cam_t)); logf_("halos diag: %s", l); }
        if (zf < 8) continue;
        float xr = dx * d[6] + dy * d[7] + dz * d[8], yu = dx * d[9] + dy * d[10] + dz * d[11];
        float sx = w / 2.0f + xr / zf * esc, sy = h / 2.0f - yu / zf * esc;
        if (log_ahora && i == 0) { char l[96]; snprintf(l, sizeof l, "primera en pantalla %d,%d de %dx%d", (int)sx, (int)sy, w, h); logf_("halos: %s", l); }
        if (sx < -60 || sy < -60 || sx > w + 60 || sy > h + 60) continue;
        // como el brillo que te gustaba: mismo tamaño en pantalla (de lejos se ve grande), más intenso de cerca
        // más tenue; de lejos más grande y suave, de cerca más chica e intensa; pulso lento de "respiración"
        float dist = o[3], cerca = dist < 80 ? 1 : dist > 790 ? 0 : 1 - (dist - 80) / 710.0f;
        float pulso = 0.85f + 0.15f * sinf(GetTickCount() * 0.0025f + i * 1.7f);
        float r = (16 + 18 * (1 - cerca)) * (h / 720.0f) * (0.95f + 0.1f * pulso);
        GLubyte a = (GLubyte)((45 + 75 * cerca) * pulso);
        p_glBegin(6 /*GL_TRIANGLE_FAN*/);
        p_glColor4ub(255, 235, 190, a); p_glVertex2f(sx, sy);
        p_glColor4ub(255, 235, 190, 0);
        for (int k = 0; k <= 24; k++) { float t = k * 6.2831853f / 24; p_glVertex2f(sx + cosf(t) * r, sy + sinf(t) * r); }
        p_glEnd();
        p_glBegin(6);
        p_glColor4ub(255, 248, 230, a); p_glVertex2f(sx, sy);
        p_glColor4ub(255, 240, 210, 0);
        for (int k = 0; k <= 16; k++) { float t = k * 6.2831853f / 16; p_glVertex2f(sx + cosf(t) * r * 0.3f, sy + sinf(t) * r * 0.3f); }
        p_glEnd();
    }
    p_glMatrixMode(GL_MODELVIEW); p_glPopMatrix();
    p_glMatrixMode(GL_PROJECTION); p_glPopMatrix();
    p_glMatrixMode(GL_TEXTURE); p_glPopMatrix();
    p_glPopAttrib();
    if (p_glActiveTextureARB) p_glActiveTextureARB(GL_TEXTURE0_ARB);
}

// ---- MODO PRUEBA de luces (solo si existe cof_prueba_halos.txt): se marca lista sola en la sala de espera
// y guarda una captura cof_foto_N.bmp cuando cof_halos.dll la pide en cof_prueba_estado.txt ----
static void guardar_bmp(const char *nombre, int w, int h)
{
    int fila = (w * 3 + 3) & ~3; unsigned char *px = malloc((size_t)fila * h); if (!px) return;
    p_glPixelStorei(GL_PACK_ALIGNMENT, 4); p_glReadBuffer(GL_BACK);
    p_glReadPixels(0, 0, w, h, 0x80E0 /*GL_BGR*/, GL_UNSIGNED_BYTE, px);
    FILE *f = fopen(nombre, "wb");
    if (f) {
        unsigned int tam = 54 + fila * h; unsigned char c[54] = { 'B', 'M' };
        memcpy(c + 2, &tam, 4); c[10] = 54; c[14] = 40; memcpy(c + 18, &w, 4); memcpy(c + 22, &h, 4); c[26] = 1; c[28] = 24;
        fwrite(c, 1, 54, f); fwrite(px, 1, (size_t)fila * h, f); fclose(f);
    }
    free(px);
}
// Prueba de idiomas de la pantalla de partidas (existe cof_prueba_nav.txt): recorre los 7 idiomas,
// abre la pantalla con salas de ejemplo y guarda cof_nav_<idioma>_a.bmp (lista) y _b.bmp (contraseña)
static void prueba_idiomas(HDC hdc)
{
    static int activo = -1, paso, cuadro; static const int L[7] = { 6, 1, 3, 4, 2, 7, 5 };
    if (activo < 0) activo = existe("cof_prueba_nav.txt");
    if (!activo || paso >= 14) return;
    if (++cuadro < 400) return;                       // dejar que el juego termine de cargar
    int fase = (cuadro - 400) % 90;
    if (fase == 0) { g_idioma = L[paso / 2]; abrir_navegador(); lista_ft.dwLowDateTime = lista_ft.dwHighDateTime = 0; if (paso & 1) { sel = 0; nav_estado = 1; campo = 2; wcscpy(clave_txt, L"abc"); } }
    if (fase == 60) {
        HWND v = WindowFromDC(hdc); RECT rc;
        if (v && GetClientRect(v, &rc)) { char n[48]; snprintf(n, sizeof n, "cof_nav_%d_%c.bmp", L[paso / 2], (paso & 1) ? 'b' : 'a'); guardar_bmp(n, rc.right, rc.bottom); logf_("prueba idiomas: %s", n); }
        cerrar_navegador(); nav_estado = 0; paso++;
        if (paso >= 14) { FILE *f = fopen("cof_prueba_estado.txt", "wb"); if (f) { fputs("fin\n", f); fclose(f); } }
    }
}
static void modo_prueba(HDC hdc)
{
    prueba_idiomas(hdc);
    static int activo = -1, cuadro, pedida, espera; static DWORD t_listo;
    if (activo < 0) activo = existe("cof_prueba_halos.txt");
    if (!activo) return;
    cuadro++;
    if (sala_juego() && GetTickCount() - t_listo > 4000) {   // sala de espera: marcarse listo (una vez por cada 4 s si sigue sin estar)
        char *hl = (char *)GetModuleHandleA("hl.dll"); char *gr = hl ? *(char **)(hl + 0x222ee4) : NULL;
        if (gr && !*(volatile char *)(gr + 0xa9 + 1)) { consola("cmd readylobby\n"); logf_("prueba: %s", "listo en la sala"); }
        t_listo = GetTickCount();
    }
    if (cuadro % 20 == 0) {
        FILE *f = fopen("cof_prueba_estado.txt", "rb");
        if (f) { char l[128] = {0}; fgets(l, sizeof l, f); fclose(f); int n = 0;
                 if (sscanf(l, "foto %d", &n) == 1 && n != pedida) { pedida = n; espera = 50; logf_("prueba: %s", l); } }
    }
    if (espera > 0 && --espera == 0) {
        HWND v = WindowFromDC(hdc); RECT rc; if (v && GetClientRect(v, &rc)) {
            char nom[48]; snprintf(nom, sizeof nom, "cof_foto_%d.bmp", pedida); guardar_bmp(nom, rc.right, rc.bottom); logf_("prueba: guardada %s", nom);
        }
    }
}


// ---- VIGÍA de congelamientos: si el juego deja de dibujar >3 s, anota dónde quedó pegado el hilo principal
// (cof_vigia.log: módulo+desplazamiento de la instrucción y de las direcciones de retorno en la pila).
static volatile DWORD ultimo_cuadro; static HANDLE hilo_juego;
static void nombre_dir(DWORD a, char *o, int n)
{
    HMODULE m = NULL; char ruta[MAX_PATH] = "?";
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)a, &m) && m) {
        GetModuleFileNameA(m, ruta, sizeof ruta); char *b = strrchr(ruta, '\\'); snprintf(o, n, "%s+0x%lx", b ? b + 1 : ruta, (unsigned long)(a - (DWORD)m));
    } else o[0] = 0;
}
static DWORD WINAPI vigia(LPVOID x)
{
    DWORD aviso = 0;
    for (;;) {
        Sleep(500);
        DWORD q = GetTickCount() - ultimo_cuadro;
        if (q < 3000) { aviso = 0; continue; }
        if (aviso && GetTickCount() - aviso < 2000) continue;
        aviso = GetTickCount();
        FILE *f = fopen("cof_vigia.log", "a"); if (!f) continue;
        SYSTEMTIME st; GetLocalTime(&st);
        fprintf(f, "%02d:%02d:%02d sin dibujar %lu ms\n", st.wHour, st.wMinute, st.wSecond, (unsigned long)q);
        CONTEXT c; memset(&c, 0, sizeof c); c.ContextFlags = CONTEXT_CONTROL;
        if (SuspendThread(hilo_juego) != (DWORD)-1) {
            if (GetThreadContext(hilo_juego, &c)) {
                char t[160]; nombre_dir(c.Eip, t, sizeof t); fprintf(f, "  en %s (eip %08lx)\n", t[0] ? t : "?", (unsigned long)c.Eip);
                DWORD *p = (DWORD *)c.Esp; int k = 0;
                for (int i = 0; i < 2048 && k < 14; i++) {
                    DWORD v; if (IsBadReadPtr(p + i, 4)) break; v = p[i];
                    if (v < 0x10000) continue;
                    nombre_dir(v, t, sizeof t); if (!t[0]) continue;
                    MEMORY_BASIC_INFORMATION mb; if (!VirtualQuery((LPCVOID)v, &mb, sizeof mb) || !(mb.Protect & (PAGE_EXECUTE_READ | PAGE_EXECUTE | PAGE_EXECUTE_READWRITE))) continue;
                    fprintf(f, "  pila %s\n", t); k++;
                }
            }
            ResumeThread(hilo_juego);
        }
        fclose(f);
    }
    return 0;
}
#ifdef CON_TERROR   /* Realistic Terror (mod aparte, en desarrollo): compilar con -DCON_TERROR */
#include "terror.inc"
#endif

// ---- Menú 3D según el modo elegido en el lanzador (cof_modo.txt: "historia" o "coop") ----
// Se ajusta en MEMORIA (client.dll no se modifica en disco): a qué acción va cada botón (tabla de
// 10 saltos) y qué puestos suenan al pasar el mouse (volumen 0 en los vacíos).
static void aplicar_modo_menu(void)
{
    static int hecho; if (hecho) return;
    BYTE *c = (BYTE *)GetModuleHandleA("client.dll"); if (!c) return;
    hecho = 1;
    FILE *f = fopen("cof_modo.txt", "r"); if (!f) return;
    char m[32] = ""; fgets(m, sizeof m, f); fclose(f);
    int coop = !strncmp(m, "coop", 4);
    static const DWORD HIST[10] = { 0x1002ddf8, 0x1002ddf8, 0x1002ddf8, 0x1002ddf8, 0x1002dd7c, 0x1002d9d2, 0x1002db2e, 0x1002dd19, 0x1002d97c, 0x1002dcc2 };
    static const DWORD COOP[10] = { 0x1002ddf8, 0x1002ddf8, 0x1002ddf8, 0x1002ddf8, 0x1002dcad, 0x1002ddf8, 0x1002ddf8, 0x1002ddc1, 0x1002ddf8, 0x1002dcc2 };
    static const char MUDO_H[10] = { 1, 1, 1, 1, 0, 0, 0, 0, 0, 0 }, MUDO_C[10] = { 1, 1, 1, 1, 0, 1, 1, 0, 1, 0 };
    DWORD *tabla = (DWORD *)(c + 0x2df68), base = (DWORD)(size_t)c - 0x10000000, viejo;
    for (int i = 0; i < 10; i++) { DWORD v = tabla[i] - base; if (v < 0x1002d900 || v > 0x1002de00) { logf_("menú por modo: %s", "client.dll distinto, no se toca"); return; } }
    if (VirtualProtect(tabla, 40, PAGE_EXECUTE_READWRITE, &viejo)) {
        for (int i = 0; i < 10; i++) tabla[i] = (coop ? COOP : HIST)[i] + base;
        VirtualProtect(tabla, 40, viejo, &viejo);
    }
    for (int k = 0; k < 10; k++) {
        BYTE *b = c + 0x2ef54 + 0xd4 * k + 3;   // byte alto del float de volumen (0x3f = 0.5)
        if (*b != 0x3f && *b != 0x00) continue;
        if (VirtualProtect(b, 1, PAGE_EXECUTE_READWRITE, &viejo)) { *b = (coop ? MUDO_C : MUDO_H)[k] ? 0x00 : 0x3f; VirtualProtect(b, 1, viejo, &viejo); }
    }
    logf_("menú por modo: %s", coop ? "cooperativo" : "historia");
}
static int iniciado, cvars_ok;
#ifdef CON_TERROR
static int terror_cvar;
#endif
BOOL WINAPI CofSwap(HDC hdc)
{
    cargar();
    ultimo_cuadro = GetTickCount();
    if (!iniciado) {
        iniciado = 1;
#ifdef VIGIA   /* solo en la versión de diagnóstico (no se publica) */
        DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &hilo_juego, THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT, FALSE, 0);
        CreateThread(NULL, 0, vigia, NULL, 0, NULL);
#endif
        leer_idioma();
        enganchar_todos();
        if (!real_SetCursorPos) real_SetCursorPos = SetCursorPos;
        if (!real_GetCursorPos) real_GetCursorPos = GetCursorPos;
        if (!real_GetAsyncKeyState) real_GetAsyncKeyState = GetAsyncKeyState;
        p_glActiveTextureARB = (void *)p_wglGetProcAddress("glActiveTextureARB");
        logf_("capa iniciada %s", real ? "ok" : "SIN cof_gl");
        f_reui = existe("cryoffear\\cof_mods\\reui.txt"); f_steam = existe("cryoffear\\cof_mods\\steamlink.txt");
        f_servers = existe("cryoffear\\cof_mods\\servers.txt");
#ifdef CON_TERROR
        f_terror = existe("cryoffear\\cof_mods\\terror.txt"); if (f_terror) logf_("mods: %s", "realistic terror");
#endif
        lanzar_red();   // el anfitrión publica su sala aunque nunca abra la pantalla
        logf_("mods: %s", f_reui ? (f_steam ? "reui+steamlink" : "reui") : (f_steam ? "steamlink" : "-"));
        if (f_reui) anular_gamma_tarjeta();
        consola("bind MOUSE1 +attack\n");   // por si el juego se cerró con la sala abierta
    }
    aplicar_modo_menu();
    static int vueltas; if (++vueltas % 600 == 0) enganchar_todos();
    if (vueltas % 60 == 1) { enganchar_servercmd(); enganchar_camara(); }
    if (f_reui && !cvars_ok) {   // Brillo y Gamma de Avanzado: variables propias del cliente (no dependen de los bots)
        BYTE *c = (BYTE *)GetModuleHandleA("client.dll");
        if (c) {
            void *(*reg)(char *, char *, int) = *(void *(**)(char *, char *, int))(c + 0x1b2640);   // gEngfuncs.pfnRegisterVariable
            if (reg) { reg("cof_brillo", "2", 1 /*FCVAR_ARCHIVE*/); reg("cof_gamma", "2", 1); cvars_ok = 1; logf_("brillo/gamma %s", "registradas"); }
        }
    }
    if (f_reui && vueltas % 10 == 1) {   // niveles 0..4 de las opciones del mod (2 = normal); el motor no las toca
        static const float GAM[5] = { 1.8f, 2.1f, 2.5f, 2.75f, 3.0f };
        float b = cvar("cof_brillo"), g = cvar("cof_gamma");
        if (b >= 0 && b <= 4) brillo = b * 0.5f;
        if (g >= 0 && g <= 4) gamma_ = GAM[(int)(g + 0.5f)];
    }
#ifdef CON_TERROR
    if (f_terror && !terror_cvar) {
        BYTE *c = (BYTE *)GetModuleHandleA("client.dll");
        void *(*reg)(char *, char *, int) = c ? *(void *(**)(char *, char *, int))(c + 0x1b2640) : NULL;
        if (reg) { reg("cof_terror", "2", 1 /*FCVAR_ARCHIVE*/); terror_cvar = 1; }
    }
    if (f_terror && terror_cvar && vueltas % 10 == 1) { float t = cvar("cof_terror"); if (t >= 0 && t <= 4) terror_nivel = t; }
    if (f_terror) { HWND v = WindowFromDC(hdc); RECT rc; if (v && GetClientRect(v, &rc)) aplicar_terror(rc.right, rc.bottom); }
#endif
    if (!sala_abierta && !nav_abierto) dibujar_halos(hdc);
    capa(hdc);   // primero: detecta la sala por colores exactos
    { HWND v = WindowFromDC(hdc); RECT rc; if (v && GetClientRect(v, &rc)) dibujar_chat(hdc, rc.right, rc.bottom); }
    revisar_pausa();
    revisar_reconexion();
    { HWND v = WindowFromDC(hdc); RECT rc; if (v && GetClientRect(v, &rc)) dibujar_reconexion(hdc, rc.right, rc.bottom); }
    modo_prueba(hdc);
    if (f_reui) { HWND v = WindowFromDC(hdc); RECT rc; if (v && GetClientRect(v, &rc)) aplicar_brillo(rc.right, rc.bottom); }
    return p_wglSwapBuffers(hdc);
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD motivo, LPVOID r)
{
    if (motivo == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(h);
    return TRUE;
}
