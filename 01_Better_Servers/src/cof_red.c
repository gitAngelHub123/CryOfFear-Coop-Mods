/* cof_red.exe — Programa auxiliar de Cry of Fear para jugar en línea por Steam (sin abrir puertos).
   Lo abre la capa del juego (opengl32.dll) y se cierra solo cuando se cierra el juego.
   - Anfitrión: publica la sala en la lista de Steam (nombre, mapa, jugadores, bots, candado, país, ping)
     y lleva los paquetes de los que se unen al servidor del juego (127.0.0.1:27015).
   - Lista: busca las salas de Cry of Fear y escribe lista.txt para la pantalla de partidas.
   - Unirse: lleva los paquetes del juego (127.0.0.1:27016) al anfitrión por la red P2P de Steam.
   Archivos de intercambio en esta misma carpeta: anfitrion.txt (lo escribe cof_servidor.dll),
   pedido.txt (lo escribe la capa), lista.txt / unir.txt / estado.txt (los escribe este programa).
   MIT License (c) 2026 Angel */
#include <winsock2.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdarg.h>

#define PUERTO_JUEGO 27015
#define PUERTO_LOCAL 27016
#define MAX_PEERS 16
#define MAX_SALAS 64
#define MAX_PUESTOS 4

#pragma pack(push, 8)
typedef struct { int type; int size; union { uint64_t steamid; uint8_t raw[128]; } u; } Identity;
typedef struct { void *data; int size; uint32_t conn; Identity peer; } Msg;
typedef struct { int32_t user; int id; uint8_t *param; int cparam; } CallbackMsg;
typedef struct { uint64_t llamada; int idcb; uint32_t tam; } LlamadaLista;   /* SteamAPICallCompleted_t (703) */
typedef struct { uint8_t datos[512]; } UbicacionPing;                         /* SteamNetworkPingLocation_t */
#pragma pack(pop)

typedef void *(*f_iface)(void);
#define FN(nombre, ret, args) typedef ret (*t_##nombre) args; static t_##nombre nombre;
FN(Send, int, (void *, const Identity *, const void *, uint32_t, int, int))
FN(Recv, int, (void *, int, Msg **, int))
FN(Accept, int, (void *, const Identity *))
FN(Release, void, (Msg *))
FN(Frame, void, (int32_t)) FN(Next, int, (int32_t, CallbackMsg *)) FN(Libera, void, (int32_t))
FN(ResultadoLlamada, int, (int32_t, uint64_t, void *, int, int, int *))
FN(CrearSala, uint64_t, (void *, int, int)) FN(PedirLista, uint64_t, (void *))
FN(SalaN, uint64_t, (void *, int)) FN(DatoSala, const char *, (void *, uint64_t, const char *))
FN(PonerDato, int, (void *, uint64_t, const char *, const char *)) FN(SalirSala, void, (void *, uint64_t))
FN(FiltroTexto, void, (void *, const char *, const char *, int)) FN(FiltroDistancia, void, (void *, int))
FN(FiltroCantidad, void, (void *, int)) FN(LimiteSala, int, (void *, uint64_t, int)) FN(SalaAbierta, int, (void *, uint64_t, int))
FN(Pais, const char *, (void *))
FN(HoraSteam, uint32_t, (void *))
FN(ConfigGlobal, int, (void *, int, int32_t))
FN(InfoSesion, int, (void *, const Identity *, void *, void *))
FN(MiUbicacion, float, (void *, UbicacionPing *)) FN(UbicacionTexto, void, (void *, const UbicacionPing *, char *, int))
FN(LeerUbicacion, int, (void *, const char *, UbicacionPing *)) FN(PingDesdeAqui, int, (void *, const UbicacionPing *))
FN(Rich, int, (void *, const char *, const char *)) FN(MiNombre, const char *, (void *)) FN(MiId, uint64_t, (void *))
FN(InvitarDialogo, void, (void *, uint64_t))
FN(AmigosN, int, (void *, int)) FN(AmigoN, uint64_t, (void *, int, int)) FN(AmigoNombre, const char *, (void *, uint64_t))
FN(AmigoEstado, int, (void *, uint64_t)) FN(InvitarASala, int, (void *, uint64_t, uint64_t))
#pragma pack(push, 8)
typedef struct { uint64_t juego; uint32_t ip; uint16_t pj, pq; uint64_t sala; } InfoJuegoAmigo;   /* FriendGameInfo_t */
#pragma pack(pop)
FN(AmigoJuego, int, (void *, uint64_t, InfoJuegoAmigo *))

static void *msgs, *mm, *utils, *nutils, *friends, *user;
static FILE *reg;
static void logf_(const char *fmt, ...)
{
    va_list a; va_start(a, fmt);
    if (!reg) reg = fopen("cof_red.log", "w");
    if (reg) { vfprintf(reg, fmt, a); fputc('\n', reg); fflush(reg); }
    va_end(a);
}
static void escribir(const char *archivo, const char *texto)   /* escribe y renombra: la capa nunca lee a medias */
{
    char tmp[64]; snprintf(tmp, sizeof tmp, "%s.tmp", archivo);
    FILE *f = fopen(tmp, "wb"); if (!f) return; fputs(texto, f); fclose(f);
    MoveFileExA(tmp, archivo, MOVEFILE_REPLACE_EXISTING);
}
static Identity ident(uint64_t id) { Identity i; memset(&i, 0, sizeof i); i.type = 16; i.size = 8; i.u.steamid = id; return i; }
static SOCKET udp(int puerto)
{
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    struct sockaddr_in a = {0}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); a.sin_port = htons(puerto);
    if (puerto && bind(s, (struct sockaddr *)&a, sizeof a) != 0) logf_("no se pudo abrir el puerto %d", puerto);
    u_long nb = 1; ioctlsocket(s, FIONBIO, &nb);
    return s;
}

/* ---- Anfitrión: lo que publica cof_servidor.dll ---- */
typedef struct { int activo, clave, humanos, bots, espera; char nombre[128], mapa[64]; } Anfitrion;
static int leer_anfitrion(Anfitrion *a)
{
    memset(a, 0, sizeof *a);
    FILE *f = fopen("anfitrion.txt", "rb"); if (!f) return 0;
    char l[256];
    while (fgets(l, sizeof l, f)) {
        char *v = strchr(l, '='); if (!v) continue; *v++ = 0; v[strcspn(v, "\r\n")] = 0;
        if (!strcmp(l, "activo")) a->activo = atoi(v);
        else if (!strcmp(l, "clave")) a->clave = atoi(v);
        else if (!strcmp(l, "humanos")) a->humanos = atoi(v);
        else if (!strcmp(l, "bots")) a->bots = atoi(v);
        else if (!strcmp(l, "espera")) a->espera = atoi(v);
        else if (!strcmp(l, "nombre")) strncpy(a->nombre, v, 127);
        else if (!strcmp(l, "mapa")) strncpy(a->mapa, v, 63);
    }
    fclose(f);
    /* Sala fantasma: si el servidor dejó de escribir (volviste al menú, se cerró el mapa) el archivo
       queda con activo=1 para siempre. Solo vale si se actualizó en los últimos 8 s. */
    WIN32_FILE_ATTRIBUTE_DATA fa;
    if (GetFileAttributesExA("anfitrion.txt", GetFileExInfoStandard, &fa)) {
        FILETIME ahora; GetSystemTimeAsFileTime(&ahora);
        ULONGLONG t1 = ((ULONGLONG)fa.ftLastWriteTime.dwHighDateTime << 32) | fa.ftLastWriteTime.dwLowDateTime;
        ULONGLONG t2 = ((ULONGLONG)ahora.dwHighDateTime << 32) | ahora.dwLowDateTime;
        if (t2 > t1 && t2 - t1 > 80000000ULL) a->activo = 0;
    }
    return 1;
}

/* Invitados conectados a este anfitrión: un socket local por amigo hacia el servidor del juego */
typedef struct { uint64_t id; SOCKET s; DWORD visto; } Peer;
static Peer peers[MAX_PEERS]; static int npeers;
static Peer *peer(uint64_t id)
{
    for (int i = 0; i < npeers; i++) if (peers[i].id == id) { peers[i].visto = GetTickCount(); return &peers[i]; }
    if (npeers >= MAX_PEERS) return NULL;
    peers[npeers].id = id; peers[npeers].s = udp(0); peers[npeers].visto = GetTickCount();
    logf_("jugador nuevo por Steam: %llu", (unsigned long long)id);
    return &peers[npeers++];
}

static const char *MiNombreDe(uint64_t id) { const char *n = AmigoNombre ? AmigoNombre(friends, id) : ""; return n ? n : ""; }
static void *sym(HMODULE h, const char *n) { void *p = (void *)GetProcAddress(h, n); if (!p) logf_("falta %s en steam_api64.dll", n); return p; }

int main(int argc, char **argv)
{
    DWORD pid_juego = argc > 1 ? (DWORD)strtoul(argv[1], NULL, 10) : 0;
    HANDLE juego_proc = pid_juego ? OpenProcess(SYNCHRONIZE, FALSE, pid_juego) : NULL;
    WSADATA w; WSAStartup(MAKEWORD(2, 2), &w);
    logf_("cof_red iniciado (juego pid %lu)", (unsigned long)pid_juego);

    HMODULE h = LoadLibraryA("steam_api64.dll");
    if (!h) { logf_("no se pudo cargar steam_api64.dll"); escribir("estado.txt", "sin_steam\n"); return 1; }
    if (!((int (*)(void))sym(h, "SteamAPI_Init"))()) { logf_("SteamAPI_Init falló (¿Steam abierto?)"); escribir("estado.txt", "sin_steam\n"); return 2; }
    ((void (*)(void))sym(h, "SteamAPI_ManualDispatch_Init"))();
    int32_t pipe = ((int32_t (*)(void))sym(h, "SteamAPI_GetHSteamPipe"))();
    Frame = sym(h, "SteamAPI_ManualDispatch_RunFrame"); Next = sym(h, "SteamAPI_ManualDispatch_GetNextCallback");
    Libera = sym(h, "SteamAPI_ManualDispatch_FreeLastCallback"); ResultadoLlamada = sym(h, "SteamAPI_ManualDispatch_GetAPICallResult");
    user = ((f_iface)sym(h, "SteamAPI_SteamUser_v021"))();
    friends = ((f_iface)sym(h, "SteamAPI_SteamFriends_v017"))();
    nutils = ((f_iface)sym(h, "SteamAPI_SteamNetworkingUtils_SteamAPI_v004"))();
    msgs = ((f_iface)sym(h, "SteamAPI_SteamNetworkingMessages_SteamAPI_v002"))();
    ConfigGlobal = sym(h, "SteamAPI_ISteamNetworkingUtils_SetGlobalConfigValueInt32");
    InfoSesion = sym(h, "SteamAPI_ISteamNetworkingMessages_GetSessionConnectionInfo");
    /* Conexión DIRECTA entre jugadores (ICE) cuando se puede; la retransmisión de Steam queda de respaldo.
       104 = P2P_Transport_ICE_Enable (0x7fffffff = todas las rutas), 105 = SDR_Penalty (ms extra a la retransmisión) */
    if (ConfigGlobal && nutils) {
        int a = ConfigGlobal(nutils, 104, 0x7fffffff), b = ConfigGlobal(nutils, 105, 40);
        char t[80]; snprintf(t, sizeof t, "conexión directa: %s", a && b ? "activada" : "no disponible"); logf_("%s", t);
    }
    mm = ((f_iface)sym(h, "SteamAPI_SteamMatchmaking_v009"))();
    utils = ((f_iface)sym(h, "SteamAPI_SteamUtils_v010"))();
    Send = sym(h, "SteamAPI_ISteamNetworkingMessages_SendMessageToUser"); Recv = sym(h, "SteamAPI_ISteamNetworkingMessages_ReceiveMessagesOnChannel");
    Accept = sym(h, "SteamAPI_ISteamNetworkingMessages_AcceptSessionWithUser"); Release = sym(h, "SteamAPI_SteamNetworkingMessage_t_Release");
    CrearSala = sym(h, "SteamAPI_ISteamMatchmaking_CreateLobby"); PedirLista = sym(h, "SteamAPI_ISteamMatchmaking_RequestLobbyList");
    SalaN = sym(h, "SteamAPI_ISteamMatchmaking_GetLobbyByIndex"); DatoSala = sym(h, "SteamAPI_ISteamMatchmaking_GetLobbyData");
    PonerDato = sym(h, "SteamAPI_ISteamMatchmaking_SetLobbyData"); SalirSala = sym(h, "SteamAPI_ISteamMatchmaking_LeaveLobby");
    FiltroTexto = sym(h, "SteamAPI_ISteamMatchmaking_AddRequestLobbyListStringFilter");
    FiltroDistancia = sym(h, "SteamAPI_ISteamMatchmaking_AddRequestLobbyListDistanceFilter");
    FiltroCantidad = sym(h, "SteamAPI_ISteamMatchmaking_AddRequestLobbyListResultCountFilter");
    LimiteSala = sym(h, "SteamAPI_ISteamMatchmaking_SetLobbyMemberLimit"); SalaAbierta = sym(h, "SteamAPI_ISteamMatchmaking_SetLobbyJoinable");
    Pais = sym(h, "SteamAPI_ISteamUtils_GetIPCountry"); HoraSteam = sym(h, "SteamAPI_ISteamUtils_GetServerRealTime");
    MiUbicacion = sym(h, "SteamAPI_ISteamNetworkingUtils_GetLocalPingLocation");
    UbicacionTexto = sym(h, "SteamAPI_ISteamNetworkingUtils_ConvertPingLocationToString");
    LeerUbicacion = sym(h, "SteamAPI_ISteamNetworkingUtils_ParsePingLocationString");
    PingDesdeAqui = sym(h, "SteamAPI_ISteamNetworkingUtils_EstimatePingTimeFromLocalHost");
    Rich = sym(h, "SteamAPI_ISteamFriends_SetRichPresence"); MiNombre = sym(h, "SteamAPI_ISteamFriends_GetPersonaName");
    MiId = sym(h, "SteamAPI_ISteamUser_GetSteamID"); InvitarDialogo = sym(h, "SteamAPI_ISteamFriends_ActivateGameOverlayInviteDialog");
    AmigosN = sym(h, "SteamAPI_ISteamFriends_GetFriendCount"); AmigoN = sym(h, "SteamAPI_ISteamFriends_GetFriendByIndex");
    AmigoNombre = sym(h, "SteamAPI_ISteamFriends_GetFriendPersonaName"); AmigoEstado = sym(h, "SteamAPI_ISteamFriends_GetFriendPersonaState");
    AmigoJuego = sym(h, "SteamAPI_ISteamFriends_GetFriendGamePlayed"); InvitarASala = sym(h, "SteamAPI_ISteamMatchmaking_InviteUserToLobby");
    ((void (*)(void *))sym(h, "SteamAPI_ISteamNetworkingUtils_InitRelayNetworkAccess"))(nutils);

    uint64_t yo = MiId(user);
    const char *mi_pais = Pais(utils);
    logf_("cuenta %s (%llu), país %s", MiNombre(friends), (unsigned long long)yo, mi_pais);
    { char e[300]; snprintf(e, sizeof e, "ok\npais=%s\nnombre=%s\n", mi_pais, MiNombre(friends)); escribir("estado.txt", e); }
    DeleteFileA("pedido.txt"); DeleteFileA("unir.txt"); DeleteFileA("anfitrion.txt");

    uint64_t sala = 0, llamada_crear = 0, llamada_lista = 0; DWORD t_publicar = 0;
    int pedido = 0; uint64_t destino = 0; SOCKET local = INVALID_SOCKET; struct sockaddr_in juego = {0}; int hay_juego = 0;
    struct sockaddr_in servidor = {0}; servidor.sin_family = AF_INET;
    servidor.sin_addr.s_addr = htonl(INADDR_LOOPBACK); servidor.sin_port = htons(PUERTO_JUEGO);
    char buf[65536];

    for (;;) {
        if (juego_proc && WaitForSingleObject(juego_proc, 0) == WAIT_OBJECT_0) { logf_("el juego se cerró"); break; }

        /* ---- callbacks de Steam ---- */
        Frame(pipe);
        CallbackMsg cb;
        while (Next(pipe, &cb)) {
            if (cb.id == 1251) {                       /* alguien quiere conectarse por P2P */
                Identity *r = (Identity *)cb.param;
                if (sala || r->u.steamid == destino) { Accept(msgs, r); logf_("sesión aceptada con %llu", (unsigned long long)r->u.steamid); }
            } else if (cb.id == 703) {                 /* resultado de una llamada (crear sala, lista) */
                LlamadaLista *ll = (LlamadaLista *)cb.param; uint8_t res[64] = {0}; int fallo = 0;
                if (ll->llamada == llamada_crear && ResultadoLlamada(pipe, ll->llamada, res, sizeof res, ll->idcb, &fallo) && !fallo) {
                    int r = *(int *)res; uint64_t id = *(uint64_t *)(res + 8);
                    if (r == 1) { sala = id; t_publicar = 0; logf_("sala creada %llu", (unsigned long long)sala); }
                    else logf_("no se pudo crear la sala (resultado %d)", r);
                    llamada_crear = 0;
                } else if (ll->llamada == llamada_lista && ResultadoLlamada(pipe, ll->llamada, res, sizeof res, ll->idcb, &fallo)) {
                    int n = fallo ? 0 : (int)*(uint32_t *)res; llamada_lista = 0;
                    static char lista[64 * 400]; int p = 0, saltadas = 0, filas = 0; static char cuerpo[64 * 400]; cuerpo[0] = 0;
                    for (int i = 0; i < n && i < MAX_SALAS; i++) {
                        uint64_t s = SalaN(mm, i);
                        { const char *lt = DatoSala(mm, s, "latido"); uint32_t ah = HoraSteam ? HoraSteam(utils) : 0;
                          uint32_t t = lt && *lt ? (uint32_t)strtoul(lt, NULL, 10) : 0;
                          if (ah && (!t || ah - t > 60)) { saltadas++; continue; } }
                        const char *pais = DatoSala(mm, s, "pais"), *ubi = DatoSala(mm, s, "ping");
                        int ms = -1; UbicacionPing u; if (ubi && *ubi && LeerUbicacion(nutils, ubi, &u)) ms = PingDesdeAqui(nutils, &u);
                        int barras = !strcmp(pais, mi_pais) ? 4 : ms < 0 ? 2 : ms < 90 ? 3 : ms < 170 ? 2 : 1;
                        filas++; p += snprintf(cuerpo + p, sizeof cuerpo - p, "%llu\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%d\t%d\t%s\n",
                            (unsigned long long)s, DatoSala(mm, s, "nombre"), DatoSala(mm, s, "anfitrion"), DatoSala(mm, s, "mapa"),
                            DatoSala(mm, s, "humanos"), DatoSala(mm, s, "bots"), DatoSala(mm, s, "clave"), pais, barras, ms, DatoSala(mm, s, "espera"));
                        if (p > (int)sizeof cuerpo - 500) break;
                    }
                    snprintf(lista, sizeof lista, "salas=%d\n%s", filas, cuerpo);
                    escribir("lista.txt", lista);
                    { char t[96]; snprintf(t, sizeof t, "lista: %d salas (%d sin latido, ocultas)", filas, saltadas); logf_("%s", t); }
                }
            } else if (cb.id == 503) {                 /* LobbyInvite_t: un amigo te invita a su sala */
                uint64_t quien = *(uint64_t *)cb.param, sl = *(uint64_t *)(cb.param + 8);
                char t[256]; snprintf(t, sizeof t, "%llu\t%s\t%llu\n", (unsigned long long)quien, MiNombreDe(quien), (unsigned long long)sl);
                escribir("invitacion.txt", t); logf_("invitación de %s", MiNombreDe(quien));
            } else if (cb.id == 333) {                 /* GameLobbyJoinRequested_t: aceptó desde Steam -> conectar */
                uint64_t amigo = *(uint64_t *)(cb.param + 8);
                destino = amigo; pedido = 1; logf_("unirse desde Steam a la sala de %s", MiNombreDe(amigo));
            } else if (cb.id == 337) {                 /* "Unirse a la partida" desde Steam (amigo) */
                const char *c = (const char *)cb.param + 8, *p = strstr(c, "+cofred ");
                if (p) { destino = _strtoui64(p + 8, NULL, 10); pedido = 1; logf_("unirse por Steam a %llu", (unsigned long long)destino); }
            }
            Libera(pipe);
        }

        /* ---- pedidos de la pantalla del juego ---- */
        FILE *pf = fopen("pedido.txt", "rb");
        if (pf) {
            char l[128] = {0}; fgets(l, sizeof l, pf); fclose(pf); DeleteFileA("pedido.txt");
            if (!strncmp(l, "buscar", 6) && !llamada_lista) {
                FiltroTexto(mm, "juego", "cof_coop", 0); FiltroDistancia(mm, 3 /*mundial*/); FiltroCantidad(mm, MAX_SALAS);
                llamada_lista = PedirLista(mm); logf_("buscando salas...");
            } else if (!strncmp(l, "unir ", 5)) {
                uint64_t s = _strtoui64(l + 5, NULL, 10);
                const char *an = DatoSala(mm, s, "steamid");
                destino = an && *an ? _strtoui64(an, NULL, 10) : 0;
                if (!destino) escribir("unir.txt", "error\n"); else pedido = 1;
                logf_("unirse a la sala %llu (anfitrión %llu)", (unsigned long long)s, (unsigned long long)destino);
            } else if (!strncmp(l, "amigos", 6)) {   /* lista de amigos conectados para el botón INVITAR */
                static char t[64 * 200]; int p = 0, n = AmigosN(friends, 4 /*k_EFriendFlagImmediate*/);
                for (int i = 0; i < n && p < (int)sizeof t - 200; i++) {
                    uint64_t a = AmigoN(friends, i, 4); int est = AmigoEstado(friends, a);
                    if (est <= 0) continue;   /* desconectado */
                    InfoJuegoAmigo ig; int cof = AmigoJuego(friends, a, &ig) && (ig.juego & 0xFFFFFF) == 223710;
                    p += snprintf(t + p, sizeof t - p, "%llu\t%s\t%d\n", (unsigned long long)a, MiNombreDe(a), cof);
                }
                if (!p) t[0] = 0;
                escribir("amigos.txt", t); logf_("amigos conectados listados");
            } else if (!strncmp(l, "invitar_a ", 10)) {
                uint64_t a = _strtoui64(l + 10, NULL, 10);
                int ok = sala && InvitarASala(mm, sala, a);
                logf_(ok ? "invitación enviada a %s" : "no se pudo invitar a %s (¿sala creada?)", MiNombreDe(a));
            } else if (!strncmp(l, "aceptar ", 8)) {   /* aceptar la invitación: el anfitrión es quien invitó */
                destino = _strtoui64(l + 8, NULL, 10); pedido = 1; DeleteFileA("invitacion.txt");
                logf_("invitación aceptada: conectando con %s", MiNombreDe(destino));
            } else if (!strncmp(l, "invitar", 7) && sala) {
                InvitarDialogo(friends, sala); logf_("diálogo de invitación de Steam");
            }
        }
        if (pedido) {   /* unión nueva (también a la MISMA sala tras salir): empezar de cero y volver a avisar a la capa */
            pedido = 0; if (local != INVALID_SOCKET) { closesocket(local); local = INVALID_SOCKET; } hay_juego = 0;
        }
        if (destino && local == INVALID_SOCKET) {   /* invitado: abrir el puerto local y avisar a la capa */
            local = udp(PUERTO_LOCAL); hay_juego = 0;
            escribir("unir.txt", "listo\n");
        }

        /* ---- anfitrión: crear / actualizar / cerrar la sala ---- */
        if (GetTickCount() - t_publicar > 2000) {
            t_publicar = GetTickCount();
            Anfitrion a; leer_anfitrion(&a);
            if (a.activo && !sala && !llamada_crear) {
                llamada_crear = CrearSala(mm, 2 /*pública*/, MAX_PUESTOS); logf_("creando sala para %s", a.nombre);
            } else if (!a.activo && sala) {
                SalirSala(mm, sala); logf_("sala cerrada"); sala = 0; Rich(friends, "connect", "");
            } else if (a.activo && sala) {
                char v[64]; UbicacionPing u; char ubi[512] = "";
                if (MiUbicacion(nutils, &u) >= 0) UbicacionTexto(nutils, &u, ubi, sizeof ubi);
                PonerDato(mm, sala, "juego", "cof_coop"); PonerDato(mm, sala, "nombre", a.nombre[0] ? a.nombre : MiNombre(friends));
                PonerDato(mm, sala, "anfitrion", MiNombre(friends)); PonerDato(mm, sala, "mapa", a.mapa);
                snprintf(v, sizeof v, "%d", a.humanos); PonerDato(mm, sala, "humanos", v);
                snprintf(v, sizeof v, "%d", a.bots); PonerDato(mm, sala, "bots", v);
                PonerDato(mm, sala, "clave", a.clave ? "1" : "0"); PonerDato(mm, sala, "espera", a.espera ? "1" : "0");
                PonerDato(mm, sala, "pais", mi_pais); PonerDato(mm, sala, "ping", ubi);
                snprintf(v, sizeof v, "%llu", (unsigned long long)yo); PonerDato(mm, sala, "steamid", v);
                snprintf(v, sizeof v, "%u", HoraSteam ? HoraSteam(utils) : 0); PonerDato(mm, sala, "latido", v);
                SalaAbierta(mm, sala, a.humanos + a.bots < MAX_PUESTOS);   /* llena: ya no aparece para unirse */
                char con[64]; snprintf(con, sizeof con, "+cofred %llu", (unsigned long long)yo);
                Rich(friends, "connect", con); Rich(friends, "status", "Cry of Fear: partida cooperativa");
            }
        }

        /* ---- paquetes: Steam -> juego ---- */
        Msg *m[64]; int n = Recv(msgs, 0, m, 64);
        for (int i = 0; i < n; i++) {
            uint64_t de = m[i]->peer.u.steamid;
            if (de == destino && local != INVALID_SOCKET) {
                if (hay_juego) sendto(local, m[i]->data, m[i]->size, 0, (struct sockaddr *)&juego, sizeof juego);
            } else if (sala) {
                Peer *p = peer(de);
                if (p) sendto(p->s, m[i]->data, m[i]->size, 0, (struct sockaddr *)&servidor, sizeof servidor);
            }
            Release(m[i]);
        }
        /* ---- paquetes: juego -> Steam ---- */
        for (int i = 0; i < npeers; i++) {
            int r; Identity id = ident(peers[i].id);
            while ((r = recv(peers[i].s, buf, sizeof buf, 0)) > 0) Send(msgs, &id, buf, r, 0 /*sin garantía: el juego ya reenvía lo suyo*/ | 32 /*reintentar sesión*/, 0);
        }
        if (local != INVALID_SOCKET) {
            struct sockaddr_in de; int dl = sizeof de, r; Identity id = ident(destino);
            while ((r = recvfrom(local, buf, sizeof buf, 0, (struct sockaddr *)&de, &dl)) > 0) {
                if (!hay_juego) logf_("el juego se está conectando al anfitrión");
                juego = de; hay_juego = 1; Send(msgs, &id, buf, r, 0 | 32, 0); dl = sizeof de;
            }
        }
        { static DWORD t_ruta; if (InfoSesion && GetTickCount() - t_ruta > 15000) { t_ruta = GetTickCount();
            uint64_t ids[34]; int n_ids = 0;
            for (int i = 0; i < npeers && n_ids < 33; i++) ids[n_ids++] = peers[i].id;
            if (destino) ids[n_ids++] = destino;
            for (int i = 0; i < n_ids; i++) {
                Identity id = ident(ids[i]); static uint8_t info[1024], rt[256];
                memset(info, 0, sizeof info); memset(rt, 0, sizeof rt);
                if (InfoSesion(msgs, &id, info, rt) > 0) {
                    int ping = *(int *)(rt + 4);
                    char t[160]; snprintf(t, sizeof t, "conexión con %llu: ping %d ms", (unsigned long long)ids[i], ping);
                    logf_("%s", t);
                }
            }
        } }
        Sleep(1);
    }
    if (sala) SalirSala(mm, sala);
    ((void (*)(void))sym(h, "SteamAPI_Shutdown"))();
    return 0;
}
