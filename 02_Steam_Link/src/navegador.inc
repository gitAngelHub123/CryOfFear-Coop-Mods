// © Angel — Better Servers: pantalla "Partidas en línea" dentro del juego (la dibuja esta capa).
// Se abre en vez de la lista de servidores vieja (orden "optionshack 0" del botón Unirse a servidor).
// Habla con cof_red.exe por archivos en la carpeta cof_red\ (pedido.txt, lista.txt, unir.txt, estado.txt).

typedef struct { char id[24]; wchar_t nombre[64], anfitrion[48], mapa[48], pais[8]; int humanos, bots, clave, barras, ms, espera; } SalaRed;
static SalaRed salas[64]; static int n_salas, sel = -1, desde, buscando; static DWORD t_buscar;
static wchar_t busqueda[48], clave_txt[48]; static int campo;   // 0 ninguno, 1 búsqueda, 2 contraseña
static int nav_estado;   // 0 lista, 1 pide contraseña, 2 conectando, 3 te invitaron
static char clave_envio[64], clave_ultima[64]; static wchar_t nav_msg[128]; static DWORD nav_msg_hasta;
static FILETIME lista_ft; static HFONT letra_t; static GLuint listas_t; static HGLRC ctx_t;
static int rueda;   // movimientos de la rueda pendientes
static PROCESS_INFORMATION red_proc;

#define ES (g_idioma == 6)
static const wchar_t *TRAD[][6] = {  // es, fr, de, nl, sv, no
    { L"ACTUALIZAR", L"ACTUALISER", L"AKTUALISIEREN", L"VERNIEUWEN", L"UPPDATERA", L"OPPDATER" },
    { L"Anfitri\u00F3n: %ls \u00B7 %d bot%ls", L"H\u00F4te : %ls \u00B7 %d bot%ls", L"Host: %ls \u00B7 %d Bot%ls", L"Host: %ls \u00B7 %d bot%ls", L"V\u00E4rd: %ls \u00B7 %d bot%ls", L"Vert: %ls \u00B7 %d bot%ls" },
    { L"Anfitri\u00F3n: %ls", L"H\u00F4te : %ls", L"Host: %ls", L"Host: %ls", L"V\u00E4rd: %ls", L"Vert: %ls" },
    { L"Buscando salas en Steam...", L"Recherche de salons sur Steam...", L"Suche nach R\u00E4umen auf Steam...", L"Kamers zoeken op Steam...", L"S\u00F6ker rum p\u00E5 Steam...", L"S\u00F8ker etter rom p\u00E5 Steam..." },
    { L"Buscar sala", L"Chercher un salon", L"Raum suchen", L"Kamer zoeken", L"S\u00F6k rum", L"S\u00F8k rom" },
    { L"CANCELAR", L"ANNULER", L"ABBRECHEN", L"ANNULEREN", L"AVBRYT", L"AVBRYT" },
    { L"Conectando por Steam...", L"Connexion via Steam...", L"Verbinde \u00FCber Steam...", L"Verbinden via Steam...", L"Ansluter via Steam...", L"Kobler til via Steam..." },
    { L"CONEXI\u00D3N", L"CONNEXION", L"VERBINDUNG", L"VERBINDING", L"ANSLUTNING", L"TILKOBLING" },
    { L"Contrase\u00F1a", L"Mot de passe", L"Passwort", L"Wachtwoord", L"L\u00F6senord", L"Passord" },
    { L"%d/4 \u00B7 llena", L"%d/4 \u00B7 plein", L"%d/4 \u00B7 voll", L"%d/4 \u00B7 vol", L"%d/4 \u00B7 fullt", L"%d/4 \u00B7 fullt" },
    { L"Elige una sala de la lista", L"Choisis un salon dans la liste", L"W\u00E4hle einen Raum aus der Liste", L"Kies een kamer uit de lijst", L"V\u00E4lj ett rum i listan", L"Velg et rom i listen" },
    { L"En la sala de espera", L"Dans le salon d'attente", L"In der Lobby", L"In de lobby", L"I lobbyn", L"I lobbyen" },
    { L"ENTRAR", L"ENTRER", L"BETRETEN", L"BINNENGAAN", L"G\u00C5 IN", L"G\u00C5 INN" },
    { L"Esta sala tiene contrase\u00F1a", L"Ce salon a un mot de passe", L"Dieser Raum hat ein Passwort", L"Deze kamer heeft een wachtwoord", L"Det h\u00E4r rummet har ett l\u00F6senord", L"Dette rommet har passord" },
    { L"JUGADORES", L"JOUEURS", L"SPIELER", L"SPELERS", L"SPELARE", L"SPILLERE" },
    { L"La sala est\u00E1 llena", L"Le salon est plein", L"Der Raum ist voll", L"De kamer is vol", L"Rummet \u00E4r fullt", L"Rommet er fullt" },
    { L"MAPA AHORA", L"CARTE ACTUELLE", L"AKTUELLE KARTE", L"HUIDIGE KAART", L"KARTA NU", L"KART N\u00C5" },
    { L"Ninguna sala coincide con la b\u00FAsqueda", L"Aucun salon ne correspond \u00E0 la recherche", L"Kein Raum passt zur Suche", L"Geen kamer past bij de zoekopdracht", L"Inget rum matchar s\u00F6kningen", L"Ingen rom passer s\u00F8ket" },
    { L"No hay salas abiertas ahora. Crea una con Crear servidor.", L"Aucun salon ouvert. Cr\u00E9e-en un avec Cr\u00E9er un serveur.", L"Gerade keine offenen R\u00E4ume. Erstelle einen mit Server erstellen.", L"Nu geen open kamers. Maak er een met Server maken.", L"Inga \u00F6ppna rum just nu. Skapa ett med Skapa server.", L"Ingen \u00E5pne rom n\u00E5. Lag et med Opprett server." },
    { L"No se pudo conectar con esa sala", L"Impossible de rejoindre ce salon", L"Verbindung zu diesem Raum fehlgeschlagen", L"Kon geen verbinding maken met die kamer", L"Kunde inte ansluta till rummet", L"Kunne ikke koble til rommet" },
    { L"Partidas en l\u00EDnea", L"Parties en ligne", L"Online-Spiele", L"Online spellen", L"Onlinespel", L"Nettspill" },
    { L"SALA", L"SALON", L"RAUM", L"KAMER", L"RUM", L"ROM" },
    { L"UNIRSE", L"REJOINDRE", L"BEITRETEN", L"DEELNEMEN", L"G\u00C5 MED", L"BLI MED" },
    { L"VOLVER", L"RETOUR", L"ZUR\u00DCCK", L"TERUG", L"TILLBAKA", L"TILBAKE" },
    { L"Invitar a un amigo de Steam", L"Inviter un ami Steam", L"Steam-Freund einladen", L"Steam-vriend uitnodigen", L"Bjud in en Steam-v\u00E4n", L"Inviter en Steam-venn" },
    { L"Buscando amigos conectados...", L"Recherche d'amis en ligne...", L"Suche nach Freunden online...", L"Online vrienden zoeken...", L"S\u00F6ker v\u00E4nner online...", L"S\u00F8ker etter venner p\u00E5 nett..." },
    { L"(en Cry of Fear)", L"(dans Cry of Fear)", L"(in Cry of Fear)", L"(in Cry of Fear)", L"(i Cry of Fear)", L"(i Cry of Fear)" },
    { L"INVITAR", L"INVITER", L"EINLADEN", L"UITNODIGEN", L"BJUD IN", L"INVITER" },
    { L"Invitaci\u00F3n enviada a %ls", L"Invitation envoy\u00E9e \u00E0 %ls", L"Einladung gesendet an %ls", L"Uitnodiging verstuurd naar %ls", L"Inbjudan skickad till %ls", L"Invitasjon sendt til %ls" },
    { L"CERRAR", L"FERMER", L"SCHLIESSEN", L"SLUITEN", L"ST\u00C4NG", L"LUKK" },
    { L"%ls te invita a jugar Cry of Fear", L"%ls t'invite \u00E0 jouer \u00E0 Cry of Fear", L"%ls l\u00E4dt dich zu Cry of Fear ein", L"%ls nodigt je uit voor Cry of Fear", L"%ls bjuder in dig till Cry of Fear", L"%ls inviterer deg til Cry of Fear" },
    { L"ACEPTAR", L"ACCEPTER", L"ANNEHMEN", L"ACCEPTEREN", L"ACCEPTERA", L"GODTA" },
    { L"IGNORAR", L"IGNORER", L"IGNORIEREN", L"NEGEREN", L"IGNORERA", L"IGNORER" },
};
// idiomas del juego (cof_subtitlelanguage): 1 en, 2 nl, 3 fr, 4 de, 5 no, 6 es, 7 sv
static const wchar_t *TX(const wchar_t *es, const wchar_t *en)
{
    if (g_idioma == 6) return es;
    int col = g_idioma == 3 ? 1 : g_idioma == 4 ? 2 : g_idioma == 2 ? 3 : g_idioma == 7 ? 4 : g_idioma == 5 ? 5 : 0;
    if (!col) return en;
    for (unsigned i = 0; i < sizeof TRAD / sizeof TRAD[0]; i++) if (!wcscmp(TRAD[i][0], es)) return TRAD[i][col];
    return en;
}

static void lanzar_red(void)
{
    if (red_proc.hProcess || (!f_servers && !f_steam)) return;
    if (GetFileAttributesA("cof_red\\cof_red.exe") == INVALID_FILE_ATTRIBUTES) { logf_("falta %s", "cof_red\\cof_red.exe"); return; }
    char cmd[64]; snprintf(cmd, sizeof cmd, "cof_red.exe %lu", (unsigned long)GetCurrentProcessId());
    STARTUPINFOA si = { sizeof si }; si.dwFlags = STARTF_USESHOWWINDOW; si.wShowWindow = SW_HIDE;
    if (CreateProcessA("cof_red\\cof_red.exe", cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, "cof_red", &si, &red_proc)) logf_("cof_red %s", "iniciado");
    else logf_("cof_red no arrancó (%s)", "CreateProcess");
}
static void pedir(const char *p)
{
    FILE *f = fopen("cof_red\\pedido.tmp", "wb"); if (!f) return; fputs(p, f); fclose(f);
    MoveFileExA("cof_red\\pedido.tmp", "cof_red\\pedido.txt", MOVEFILE_REPLACE_EXISTING);
}
static void a_ancho(const char *s, wchar_t *d, int n) { MultiByteToWideChar(CP_UTF8, 0, s, -1, d, n); d[n - 1] = 0; }
static void leer_lista(void)
{
    WIN32_FILE_ATTRIBUTE_DATA at;
    if (!GetFileAttributesExA("cof_red\\lista.txt", GetFileExInfoStandard, &at)) return;
    if (!CompareFileTime(&at.ftLastWriteTime, &lista_ft)) return;
    lista_ft = at.ftLastWriteTime;
    FILE *f = fopen("cof_red\\lista.txt", "rb"); if (!f) return;
    char l[1024]; n_salas = 0; buscando = 0;
    while (fgets(l, sizeof l, f) && n_salas < 64) {
        if (!strncmp(l, "salas=", 6)) continue;
        l[strcspn(l, "\r\n")] = 0;
        char *c[12] = {0}; int k = 0; c[k++] = l;
        for (char *p = l; *p && k < 12; p++) if (*p == '\t') { *p = 0; c[k++] = p + 1; }
        if (k < 11) continue;
        SalaRed *s = &salas[n_salas++];
        strncpy(s->id, c[0], 23); a_ancho(c[1], s->nombre, 64); a_ancho(c[2], s->anfitrion, 48); a_ancho(c[3], s->mapa, 48);
        s->humanos = atoi(c[4]); s->bots = atoi(c[5]); s->clave = atoi(c[6]); a_ancho(c[7], s->pais, 8);
        s->barras = atoi(c[8]); s->ms = atoi(c[9]); s->espera = atoi(c[10]);
    }
    fclose(f);
    // las de tu país primero, después por ping
    for (int i = 0; i < n_salas; i++) for (int j = i + 1; j < n_salas; j++) {
        SalaRed *a = &salas[i], *b = &salas[j];
        int pa = a->ms < 0 ? 9999 : a->ms, pb = b->ms < 0 ? 9999 : b->ms;
        if (b->barras > a->barras || (b->barras == a->barras && pb < pa)) { SalaRed t = *a; *a = *b; *b = t; }
    }
    sel = -1; desde = 0;
}
static void abrir_navegador(void)
{
    vx = vy = -1;
    nav_abierto = 1; nav_estado = 0; campo = 0; busqueda[0] = 0; sel = -1; desde = 0;
    lanzar_red();
    if (GetFileAttributesA("cof_prueba_nav.txt") == INVALID_FILE_ATTRIBUTES) { pedir("buscar\n"); buscando = 1; t_buscar = GetTickCount(); }
    logf_("partidas en línea %s", "abierta");
}
static void cerrar_navegador(void) { nav_abierto = 0; campo = 0; logf_("partidas en línea %s", "cerrada"); }

// ---- Invitaciones ----
static void borde(float x0, float y0, float x1, float y1, GLubyte r, GLubyte g, GLubyte b);
typedef struct { char id[24]; wchar_t nombre[48]; int cof; } Amigo;
static Amigo amigos[64]; static int n_amigos, amigos_abierto; static FILETIME amigos_ft;
static char inv_id[24]; static wchar_t inv_nombre[64];
static void leer_amigos(void)
{
    WIN32_FILE_ATTRIBUTE_DATA at;
    if (!GetFileAttributesExA("cof_red\\amigos.txt", GetFileExInfoStandard, &at) || !CompareFileTime(&at.ftLastWriteTime, &amigos_ft)) return;
    amigos_ft = at.ftLastWriteTime; n_amigos = 0;
    FILE *f = fopen("cof_red\\amigos.txt", "rb"); if (!f) return;
    char l[512];
    while (fgets(l, sizeof l, f) && n_amigos < 64) {
        l[strcspn(l, "\r\n")] = 0; char *a = strchr(l, '\t'); if (!a) continue; *a++ = 0; char *b = strchr(a, '\t'); if (!b) continue; *b++ = 0;
        Amigo *m = &amigos[n_amigos++]; strncpy(m->id, l, 23); a_ancho(a, m->nombre, 48); m->cof = atoi(b);
    }
    fclose(f);
    for (int i = 0; i < n_amigos; i++) for (int j = i + 1; j < n_amigos; j++) if (amigos[j].cof > amigos[i].cof) { Amigo t = amigos[i]; amigos[i] = amigos[j]; amigos[j] = t; }
}
static DWORD amigos_t;
static void abrir_amigos(void) { amigos_t = GetTickCount(); amigos_abierto = 1; n_amigos = 0; amigos_ft.dwLowDateTime = amigos_ft.dwHighDateTime = 0; pedir("amigos\n"); }
// llamado desde la sala (con el cursor de la sala): lista de amigos conectados con su botón
static void dibujar_amigos(HDC hdc)
{
    leer_amigos();
    int recien = GetTickCount() - amigos_t < 400 || (GetAsyncKeyState(VK_LBUTTON) & 0x8000) && GetTickCount() - amigos_t < 1500;   // el clic que abrió la lista no cuenta
    int pw = 460, ph = 70 + 40 * (n_amigos < 8 ? (n_amigos ? n_amigos : 1) : 8) + 60, x0 = (W - pw) / 2, y0 = (H - ph) / 2;
    rect(0, 0, W, H, 0, 0, 0, 150);
    rect(x0, y0, x0 + pw, y0 + ph, 16, 16, 18, 252); borde(x0, y0, x0 + pw, y0 + ph, 58, 58, 64); rect(x0, y0, x0 + pw, y0 + 3, 168, 34, 34, 255);
    texto(x0 + 20, y0 + 34, TX(L"Invitar a un amigo de Steam", L"Invite a Steam friend"), 230, 225, 212, 255);
    if (!n_amigos) texto(x0 + 20, y0 + 84, TX(L"Buscando amigos conectados...", L"Looking for online friends..."), 163, 158, 146, 255);
    for (int k = 0; k < n_amigos && k < 8; k++) {
        int fy = y0 + 56 + k * 40;
        texto(x0 + 20, fy + 24, amigos[k].nombre, 230, 225, 212, 255);
        if (amigos[k].cof) texto(x0 + 20 + ancho_texto(hdc, amigos[k].nombre) + 10, fy + 24, TX(L"(en Cry of Fear)", L"(in Cry of Fear)"), 155, 194, 155, 255);
        if (boton(hdc, x0 + pw - 140, fy + 4, x0 + pw - 20, fy + 36, TX(L"INVITAR", L"INVITE")) && !recien) {
            char c[64]; snprintf(c, sizeof c, "invitar_a %s\n", amigos[k].id); pedir(c);
            static wchar_t m[96]; swprintf(m, 96, TX(L"Invitación enviada a %ls", L"Invite sent to %ls"), amigos[k].nombre);
            aviso = m; aviso_hasta = GetTickCount() + 4000; amigos_abierto = 0;
        }
    }
    if (boton(hdc, x0 + pw - 140, y0 + ph - 48, x0 + pw - 20, y0 + ph - 14, TX(L"CERRAR", L"CLOSE")) && !recien) amigos_abierto = 0;
}
// ¿llegó una invitación? (se abre la pantalla de partidas con el aviso)
static void revisar_invitacion(void)
{
    FILE *f = fopen("cof_red\\invitacion.txt", "rb"); if (!f) return;
    char l[256] = {0}; fgets(l, sizeof l, f); fclose(f); DeleteFileA("cof_red\\invitacion.txt");
    l[strcspn(l, "\r\n")] = 0; char *a = strchr(l, '\t'); if (!a) return; *a++ = 0; char *b = strchr(a, '\t'); if (b) *b = 0;
    strncpy(inv_id, l, 23); a_ancho(a, inv_nombre, 64);
    if (!nav_abierto) { nav_abierto = 1; vx = vy = -1; lanzar_red(); }
    nav_estado = 3; logf_("invitación recibida de %s", a);
}

// ---- el botón "Unirse a servidor" manda "optionshack 0" por gEngfuncs.pfnServerCmd (client.dll+0x1b2654) ----
static int (*orig_ServerCmd)(const char *);
static int mi_ServerCmd(const char *s)
{
    if (f_servers && s && !strncmp(s, "optionshack 0", 13)) { abrir_navegador(); return 1; }
    return orig_ServerCmd ? orig_ServerCmd(s) : 0;
}
static void enganchar_servercmd(void)
{
    if (!f_servers || orig_ServerCmd) return;
    BYTE *c = (BYTE *)GetModuleHandleA("client.dll"); if (!c) return;
    void **p = (void **)(c + 0x1b2654); if (!*p || *p == (void *)mi_ServerCmd) return;
    DWORD vieja; VirtualProtect(p, 4, PAGE_READWRITE, &vieja);
    orig_ServerCmd = (int (*)(const char *))*p; *p = (void *)mi_ServerCmd;
    VirtualProtect(p, 4, vieja, &vieja);
    logf_("botón Unirse a servidor %s", "enganchado");
}

// Nombre de Steam real de esta cuenta (cof_red lo anota en estado.txt): se lo pone al juego (si no, sale "Unknown")
static void poner_nombre_steam(void)
{
    static char ya[128];
    FILE *f = fopen("cof_red\\estado.txt", "rb"); if (!f) return;
    char l[256], n[128] = "";
    while (fgets(l, sizeof l, f)) if (!strncmp(l, "nombre=", 7)) { strncpy(n, l + 7, 127); n[strcspn(n, "\r\n")] = 0; }
    fclose(f);
    if (!n[0] || !strcmp(n, ya)) return;
    for (char *c = n; *c; c++) if (*c == '"' || *c == ';') *c = ' ';
    char cmd[200]; snprintf(cmd, sizeof cmd, "name \"%s\"\n", n); consola(cmd);
    strncpy(ya, n, 127); logf_("nombre de Steam: %s", n);
}
// ¿llegó la orden de conectarse? (de la pantalla o de una invitación de Steam)
static void revisar_unir(void)
{
    FILE *f = fopen("cof_red\\unir.txt", "rb"); if (!f) return;
    char l[32] = {0}; fgets(l, sizeof l, f); fclose(f); DeleteFileA("cof_red\\unir.txt");
    if (!strncmp(l, "listo", 5)) {
        soy_invitado = 1; soy_invitado_t = GetTickCount();   // las luces del invitado se activan solo desde aquí
        poner_nombre_steam();
        char c[160]; snprintf(c, sizeof c, "password \"%s\"\nconnect 127.0.0.1:27016\n", clave_envio);
        consola(c); strncpy(clave_ultima, clave_envio, 63); clave_envio[0] = 0; cerrar_navegador(); logf_("conectando por %s", "Steam");
    } else {
        nav_estado = 0; wcscpy(nav_msg, TX(L"No se pudo conectar con esa sala", L"Could not connect to that room")); nav_msg_hasta = GetTickCount() + 4000;
    }
}

// ---- teclado (desde la ventana del juego) ----
static int nav_tecla(UINT m, WPARAM w)
{
    if (m == WM_KEYDOWN && w == VK_ESCAPE) { if (nav_estado == 1) nav_estado = 0; else cerrar_navegador(); return 1; }
    if (m == WM_CHAR) {
        wchar_t *t = campo == 1 ? busqueda : campo == 2 ? clave_txt : NULL;
        if (w == 13 && campo == 2) { campo = -1; return 1; }   // ENTER en la contraseña = entrar (se resuelve al dibujar)
        if (!t) return 1;
        int n = (int)wcslen(t);
        if (w == 8) { if (n) t[n - 1] = 0; }
        else if (w >= 32 && n < 46) { t[n] = (wchar_t)w; t[n + 1] = 0; if (campo == 1) { sel = -1; desde = 0; } }
        return 1;
    }
    if (m == WM_MOUSEWHEEL) { rueda += GET_WHEEL_DELTA_WPARAM(w) > 0 ? -1 : 1; return 1; }
    return m == WM_KEYDOWN || m == WM_KEYUP || m == WM_SYSKEYDOWN || m == WM_SYSKEYUP;
}

// ---- dibujo ----
static void preparar_letra_titulo(HDC hdc)
{
    HGLRC c = p_wglGetCurrentContext();
    if (c == ctx_t && listas_t) return;
    if (!letra_t) letra_t = CreateFontW(-30, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Inter");
    HGDIOBJ antes = SelectObject(hdc, letra_t); listas_t = p_glGenLists(256); p_wglUseFontBitmapsW(hdc, 0, 256, listas_t); SelectObject(hdc, antes);
    ctx_t = c;
}
static void titulo(float x, float y, const wchar_t *t)
{
    p_glColor4ub(230, 225, 212, 255); p_glRasterPos2f(x, y);
    p_glListBase(listas_t); p_glCallLists((GLsizei)wcslen(t), 0x1403, t);
}
static void borde(float x0, float y0, float x1, float y1, GLubyte r, GLubyte g, GLubyte b)
{
    rect(x0, y0, x1, y0 + 1, r, g, b, 255); rect(x0, y1 - 1, x1, y1, r, g, b, 255);
    rect(x0, y0, x0 + 1, y1, r, g, b, 255); rect(x1 - 1, y0, x1, y1, r, g, b, 255);
}
static void candado(float x, float y, GLubyte c)
{
    rect(x, y + 8, x + 14, y + 18, c, c, c, 255);                    // cuerpo
    rect(x + 2, y, x + 4, y + 8, c, c, c, 255); rect(x + 10, y, x + 12, y + 8, c, c, c, 255); rect(x + 2, y, x + 12, y + 2, c, c, c, 255);   // arco
    rect(x + 6, y + 11, x + 8, y + 15, 16, 16, 18, 255);            // ojo
}
static void barras_senal(float x, float y, int n)
{
    static const GLubyte C[5][3] = {{58,58,64},{217,83,79},{224,138,58},{224,195,74},{155,194,155}};
    const GLubyte *c = C[n < 1 ? 1 : n > 4 ? 4 : n];
    for (int i = 0; i < 4; i++) {
        const GLubyte *k = i < n ? c : C[0];
        rect(x + i * 6, y + 14 - (i + 1) * 3.5f, x + i * 6 + 4, y + 14, k[0], k[1], k[2], 255);
    }
}
static void campo_texto(HDC hdc, int x0, int y0, int x1, int y1, const wchar_t *t, const wchar_t *vacio, int activo, int oculto)
{
    rect(x0, y0, x1, y1, 20, 20, 22, 255); borde(x0, y0, x1, y1, activo ? 168 : 58, activo ? 34 : 58, activo ? 34 : 64);
    wchar_t m[64]; if (oculto) { int n = (int)wcslen(t); for (int i = 0; i < n && i < 60; i++) m[i] = L'*';   /* la letra de la capa solo tiene 0..255 */ m[n < 60 ? n : 60] = 0; } else wcsncpy(m, t, 63), m[63] = 0;
    if (!m[0] && !activo) texto(x0 + 12, (y0 + y1) / 2.0f + 5, vacio, 120, 116, 108, 255);
    else {
        texto(x0 + 12, (y0 + y1) / 2.0f + 5, m, 230, 225, 212, 255);
        if (activo && (GetTickCount() / 500) % 2) { int a = ancho_texto(hdc, m); rect(x0 + 13 + a, y0 + 9, x0 + 15 + a, y1 - 9, 230, 225, 212, 255); }
    }
    if (clic && !clic_previo && mx >= x0 && mx < x1 && my >= y0 && my < y1) campo = (t == busqueda) ? 1 : 2;
}
static int coincide(const SalaRed *s)
{
    if (!busqueda[0]) return 1;
    wchar_t a[64], b[48]; wcsncpy(a, s->nombre, 63); a[63] = 0; wcsncpy(b, busqueda, 47); b[47] = 0;
    CharLowerW(a); CharLowerW(b); return wcsstr(a, b) != NULL;
}
static void unirse(int i)
{
    if (i < 0 || i >= n_salas) return;
    SalaRed *s = &salas[i];
    if (s->humanos + s->bots >= 4) { wcscpy(nav_msg, TX(L"La sala está llena", L"The room is full")); nav_msg_hasta = GetTickCount() + 3000; return; }
    if (s->clave && nav_estado != 1) { nav_estado = 1; clave_txt[0] = 0; campo = 2; return; }
    WideCharToMultiByte(CP_UTF8, 0, nav_estado == 1 ? clave_txt : L"", -1, clave_envio, sizeof clave_envio, NULL, NULL);
    char p[64]; snprintf(p, sizeof p, "unir %s\n", s->id); pedir(p);
    nav_estado = 2; campo = 0;
}
static void dibujar_navegador(HDC hdc)
{
    preparar_letra(hdc); preparar_letra_titulo(hdc);
    leer_lista();
    if (buscando && GetTickCount() - t_buscar > 8000) buscando = 0;
    rect(0, 0, W, H, 6, 6, 7, 242);                                   // tapa el menú del juego
    int PW = W - 80 < 1180 ? W - 80 : 1180, PH = H - 80 < 680 ? H - 80 : 680;
    int x0 = (W - PW) / 2, y0 = (H - PH) / 2, x1 = x0 + PW, y1 = y0 + PH;
    titulo(x0, y0 + 30, TX(L"Partidas en línea", L"Online games"));
    // búsqueda + actualizar
    int bx1 = x1 - 150, bx0 = bx1 - 280;
    campo_texto(hdc, bx0, y0 + 10, bx1, y0 + 52, busqueda, TX(L"Buscar sala", L"Search room"), campo == 1, 0);
    if (boton(hdc, x1 - 140, y0 + 10, x1, y0 + 52, TX(L"ACTUALIZAR", L"REFRESH"))) { pedir("buscar\n"); buscando = 1; t_buscar = GetTickCount(); }
    // tabla
    int ty0 = y0 + 66, ty1 = y1 - 70, cx_sala = x0 + 60, cx_mapa = x0 + PW * 52 / 100, cx_jug = x0 + PW * 74 / 100, cx_con = x0 + PW * 85 / 100;
    rect(x0, ty0, x1, ty1, 16, 16, 18, 255); borde(x0, ty0, x1, ty1, 42, 42, 46);
    texto(cx_sala, ty0 + 28, TX(L"SALA", L"ROOM"), 163, 158, 146, 255); texto(cx_mapa, ty0 + 28, TX(L"MAPA AHORA", L"MAP NOW"), 163, 158, 146, 255);
    texto(cx_jug, ty0 + 28, TX(L"JUGADORES", L"PLAYERS"), 163, 158, 146, 255); texto(cx_con, ty0 + 28, TX(L"CONEXIÓN", L"CONNECTION"), 163, 158, 146, 255);
    rect(x0, ty0 + 44, x1, ty0 + 45, 42, 42, 46, 255);
    int fila = 52, caben = (ty1 - ty0 - 46) / fila, visibles[64], nv = 0;
    for (int i = 0; i < n_salas; i++) if (coincide(&salas[i])) visibles[nv++] = i;
    if (rueda) { desde += rueda; rueda = 0; }
    if (desde > nv - caben) desde = nv - caben; if (desde < 0) desde = 0;
    for (int k = 0; k < caben && desde + k < nv; k++) {
        int i = visibles[desde + k]; SalaRed *s = &salas[i];
        int fy0 = ty0 + 46 + k * fila, fy1 = fy0 + fila, sobre = mx >= x0 && mx < x1 && my >= fy0 && my < fy1;
        int llena = s->humanos + s->bots >= 4;
        if (i == sel) rect(x0 + 1, fy0, x1 - 1, fy1, 60, 18, 18, 255); else if (sobre) rect(x0 + 1, fy0, x1 - 1, fy1, 26, 26, 30, 255);
        rect(x0 + 1, fy1 - 1, x1 - 1, fy1, 28, 28, 32, 255);
        if (s->clave) candado(x0 + 22, fy0 + 16, 217);
        texto(cx_sala, fy0 + 22, s->nombre, 230, 225, 212, 255);
        wchar_t det[96]; if (s->bots) swprintf(det, 96, TX(L"Anfitrión: %ls · %d bot%ls", L"Host: %ls · %d bot%ls"), s->anfitrion, s->bots, s->bots > 1 ? L"s" : L"");
        else swprintf(det, 96, TX(L"Anfitrión: %ls", L"Host: %ls"), s->anfitrion);
        texto(cx_sala, fy0 + 41, det, 163, 158, 146, 255);
        texto(cx_mapa, fy0 + 31, s->espera ? TX(L"En la sala de espera", L"In the lobby") : s->mapa, 217, 212, 199, 255);
        wchar_t j[32]; swprintf(j, 32, llena ? TX(L"%d/4 · llena", L"%d/4 · full") : L"%d/4", s->humanos + s->bots);
        texto(cx_jug, fy0 + 31, j, llena ? 120 : 230, llena ? 116 : 225, llena ? 108 : 212, 255);
        barras_senal(cx_con, fy0 + 19, s->barras);
        static const GLubyte CP[5][3] = {{163,158,146},{217,83,79},{224,138,58},{224,195,74},{155,194,155}};
        texto(cx_con + 32, fy0 + 31, s->pais, CP[s->barras][0], CP[s->barras][1], CP[s->barras][2], 255);
        if (sobre && clic && !clic_previo && nav_estado == 0 && campo != 1) {
            static DWORD t_ult; static int ult = -1;
            if (ult == i && GetTickCount() - t_ult < 400) unirse(i);   // doble clic
            sel = i; ult = i; t_ult = GetTickCount();
        }
    }
    if (!nv) {
        const wchar_t *m = buscando ? TX(L"Buscando salas en Steam…", L"Searching Steam for rooms…")
                         : n_salas ? TX(L"Ninguna sala coincide con la búsqueda", L"No room matches the search")
                         : TX(L"No hay salas abiertas ahora. Crea una con Crear servidor.", L"No open rooms right now. Make one with Create server.");
        int a = ancho_texto(hdc, m); texto((x0 + x1 - a) / 2.0f, (ty0 + ty1) / 2.0f, m, 163, 158, 146, 255);
    }
    // botones
    if (boton(hdc, x1 - 330, y1 - 52, x1 - 180, y1 - 6, TX(L"VOLVER", L"BACK"))) cerrar_navegador();
    if (boton(hdc, x1 - 170, y1 - 52, x1, y1 - 6, TX(L"UNIRSE", L"JOIN")) && nav_estado == 0) {
        if (sel >= 0) unirse(sel); else { wcscpy(nav_msg, TX(L"Elige una sala de la lista", L"Pick a room from the list")); nav_msg_hasta = GetTickCount() + 2500; }
    }
    if (clic && !clic_previo && !(mx >= bx0 && mx < bx1 && my >= y0 + 10 && my < y0 + 52) && nav_estado == 0) campo = 0;
    // contraseña
    if (nav_estado == 1) {
        rect(0, 0, W, H, 0, 0, 0, 160);
        int mw = 460, mh = 190, m0 = (W - mw) / 2, n0 = (H - mh) / 2;
        rect(m0, n0, m0 + mw, n0 + mh, 16, 16, 18, 255); borde(m0, n0, m0 + mw, n0 + mh, 58, 58, 64); rect(m0, n0, m0 + mw, n0 + 3, 168, 34, 34, 255);
        texto(m0 + 24, n0 + 40, TX(L"Esta sala tiene contraseña", L"This room has a password"), 230, 225, 212, 255);
        campo_texto(hdc, m0 + 24, n0 + 62, m0 + mw - 24, n0 + 106, clave_txt, TX(L"Contraseña", L"Password"), campo == 2, 1);
        int entrar = boton(hdc, m0 + mw - 184, n0 + 128, m0 + mw - 24, n0 + 172, TX(L"ENTRAR", L"ENTER"));
        if (boton(hdc, m0 + 24, n0 + 128, m0 + 184, n0 + 172, TX(L"CANCELAR", L"CANCEL"))) nav_estado = 0;
        if (entrar || campo == -1) { campo = 2; if (sel >= 0) unirse(sel); }
    } else if (nav_estado == 3) {   // te invitaron
        rect(0, 0, W, H, 0, 0, 0, 160);
        int mw = 520, mh = 170, m0 = (W - mw) / 2, n0 = (H - mh) / 2;
        rect(m0, n0, m0 + mw, n0 + mh, 16, 16, 18, 255); borde(m0, n0, m0 + mw, n0 + mh, 58, 58, 64); rect(m0, n0, m0 + mw, n0 + 3, 168, 34, 34, 255);
        wchar_t t[128]; swprintf(t, 128, TX(L"%ls te invita a jugar Cry of Fear", L"%ls invites you to play Cry of Fear"), inv_nombre);
        texto(m0 + 24, n0 + 50, t, 230, 225, 212, 255);
        if (boton(hdc, m0 + mw - 184, n0 + 108, m0 + mw - 24, n0 + 152, TX(L"ACEPTAR", L"ACCEPT"))) {
            char c[64]; snprintf(c, sizeof c, "aceptar %s\n", inv_id); pedir(c); clave_envio[0] = 0; nav_estado = 2;
        }
        if (boton(hdc, m0 + 24, n0 + 108, m0 + 184, n0 + 152, TX(L"IGNORAR", L"IGNORE"))) cerrar_navegador();
    } else if (nav_estado == 2) {
        const wchar_t *m = TX(L"Conectando por Steam…", L"Connecting through Steam…");
        int a = ancho_texto(hdc, m); rect((W - a) / 2.0f - 24, H / 2.0f - 28, (W + a) / 2.0f + 24, H / 2.0f + 18, 16, 16, 18, 250);
        texto((W - a) / 2.0f, H / 2.0f, m, 230, 225, 212, 255);
    }
    if (nav_msg[0] && GetTickCount() < nav_msg_hasta) {
        int a = ancho_texto(hdc, nav_msg); rect((W - a) / 2.0f - 18, y1 - 110, (W + a) / 2.0f + 18, y1 - 76, 16, 16, 18, 250);
        rect((W - a) / 2.0f - 18, y1 - 110, (W - a) / 2.0f - 15, y1 - 76, 190, 38, 38, 255);
        texto((W - a) / 2.0f, y1 - 88, nav_msg, 245, 242, 235, 255);
    }
}
