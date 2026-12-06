#define ARCHIVO_REGISTRO "cof_servidor.log"
#include "comun.h"
// © Angel — Better Servers (parte del servidor): cuenta lo que pasa en tu partida cooperativa para que
// cof_red.exe la publique en la lista de Steam: nombre (hostname), contraseña, mapa, personas, bots y sala de espera.
plugin_info_t Plugin_info = { META_INTERFACE_VERSION, "CoF Better Servers", "1.0", "2026-12-03", "Angel", "", "COFSERVERS", PT_ANYTIME, PT_ANYTIME };

// Sala de espera abierta según el juego: g_pGameRules (hl.dll+0x222ee4) + 0xa8
static bool en_espera()
{
    char *hl = (char *)GetModuleHandleA("hl.dll"); if (!hl) return false;
    char *gr = *(char **)(hl + 0x222ee4); if (!gr) return false;
    return *(volatile char *)(gr + 0xa8) != 0;
}
static void publicar(bool activo)
{
    int humanos = 0, bots = 0;
    if (activo) for (int i = 1; i <= gpGlobals->maxClients; i++) {
        edict_t *p = INDEXENT(i);
        if (!p || p->free || !(BANDERAS(p) & FL_CLIENT) || !nombre(p)[0]) continue;
        if (BANDERAS(p) & FL_FAKECLIENT) { if (strcmp(nombre(p), "cof_tmp")) bots++; } else humanos++;
    }
    const char *clave = (*g_engfuncs.pfnCVarGetString)("sv_password");
    const char *host = (*g_engfuncs.pfnCVarGetString)("hostname");
    char t[512];
    snprintf(t, sizeof t, "activo=%d\nnombre=%s\nclave=%d\nmapa=%s\nhumanos=%d\nbots=%d\nespera=%d\n", activo ? 1 : 0,
             host ? host : "", clave && clave[0] && strcmp(clave, "none") ? 1 : 0, activo ? STRING(gpGlobals->mapname) : "",
             humanos, bots, activo && en_espera() ? 1 : 0);
    CreateDirectoryA("cof_red", NULL);
    FILE *f = fopen("cof_red/anfitrion.tmp", "wb"); if (!f) return;
    fputs(t, f); fclose(f);
    MoveFileExA("cof_red/anfitrion.tmp", "cof_red/anfitrion.txt", MOVEFILE_REPLACE_EXISTING);
}
// Límite de 4 en el cooperativo (tú + 3: personas o bots): el quinto que intenta entrar es rechazado
static BOOL ClientConnect(edict_t *e, const char *nombre_, const char *dir, char rechazo[128])
{
    if (gpGlobals->maxClients > 1 && strncmp(STRING(gpGlobals->mapname), "c_game_menu", 11)) {
        int ya = 0;
        for (int i = 1; i <= gpGlobals->maxClients; i++) { edict_t *p = INDEXENT(i); if (p && p != e && !p->free && (BANDERAS(p) & FL_CLIENT) && nombre(p)[0]) ya++; }
        if (ya >= 4) {
            strncpy(rechazo, "Sala llena (4 jugadores) / Room full (4 players)", 127); rechazo[127] = 0;
            registro("rechazado %s: sala llena", nombre_ ? nombre_ : "?", ya);
            RETURN_META_VALUE(MRES_SUPERCEDE, FALSE);
        }
    }
    RETURN_META_VALUE(MRES_IGNORED, TRUE);
}

// Sala de espera en cualquier mapa inicial: el juego solo la arma si el mapa trae un 'cof_lobby_start'
// (cof_campaign_01 y cof_manhunt_campaign). En los demás mapas 'cof_*' se crea uno MIENTRAS el mapa carga
// (con el primer objeto después de worldspawn, como si viniera en el mapa) y luego se mueve al punto de
// aparición cooperativo. Los 'c_*' (mapas siguientes de la misma partida) no se tocan.
static edict_t *sala_creada; static char sala_mapa[64];
static void crear_sala_al_cargar(edict_t *e)
{
    const char *mapa = STRING(gpGlobals->mapname);
    // El juego activa la sala al crear el mundo (worldspawn) solo si su campo pev+0x248 no es cero
    // (hl.dll 0x1012104e). En los mapas iniciales sin sala se marca antes de que el mundo nazca.
    if (e && e->v.classname && !strcmp(STRING(e->v.classname), "worldspawn") && gpGlobals->maxClients > 1 && !strncmp(mapa, "cof_", 4)) {
        int *campo = (int *)((char *)&e->v + 0x248);
        if (!*campo) { *campo = (*g_engfuncs.pfnAllocString)("1"); registro("sala: mundo de %s marcado", mapa, 0); }
    }
    return;   // basta con marcar el mundo (comprobado): no se crea el objeto con la introducción de la campaña 1
    if (!strcmp(mapa, sala_mapa)) return;
    if (!e || !e->v.classname || !strcmp(STRING(e->v.classname), "worldspawn")) return;
    strncpy(sala_mapa, mapa, 63); sala_creada = nullptr;
    if (gpGlobals->maxClients < 2 || strncmp(mapa, "cof_", 4) || !strcmp(mapa, "cof_campaign_01") || !strcmp(mapa, "cof_manhunt_campaign")) return;
    if (!FNullEnt((*g_engfuncs.pfnFindEntityByString)(nullptr, "classname", "cof_lobby_start"))) return;
    edict_t *l = (*g_engfuncs.pfnCreateNamedEntity)((*g_engfuncs.pfnAllocString)("cof_lobby_start"));
    if (FNullEnt(l)) return;
    { KeyValueData kv; char cl[] = "cof_lobby_start", k[] = "message", v[] = "multiintroduct";   // como en cof_campaign_01
      kv.szClassName = cl; kv.szKeyName = k; kv.szValue = v; kv.fHandled = 0; (*gpGamedllFuncs->dllapi_table->pfnKeyValue)(l, &kv); }
    (*gpGamedllFuncs->dllapi_table->pfnSpawn)(l);
    sala_creada = l; registro("sala de espera creada en %s", mapa, 0);
}
static void asegurar_sala()
{
    if (!sala_creada || sala_creada->free) return;
    edict_t *sp = (*g_engfuncs.pfnFindEntityByString)(nullptr, "classname", "cof_coop_spawn1");
    if (FNullEnt(sp)) sp = (*g_engfuncs.pfnFindEntityByString)(nullptr, "classname", "info_player_start");
    if (!FNullEnt(sp)) (*g_engfuncs.pfnSetOrigin)(sala_creada, sp->v.origin);
}

static void ServerActivate_Post(edict_t *, int, int) { asegurar_sala(); RETURN_META(MRES_IGNORED); }
// ---- Diagnóstico: qué entidades aparecen cuando alguien entra con la partida ya empezada ----
static unsigned char antes[2048]; static int antes_ef[2048], antes_mod[2048]; static float antes_ra[2048]; static int antes_rm[2048]; static float diag_t = -1; static char diag_quien[64]; static bool diag_tarde;
static void ClientPutInServer_Post(edict_t *e)
{
    int n = gpGlobals->maxEntities < 2048 ? gpGlobals->maxEntities : 2048;
    for (int i = 0; i < n; i++) { edict_t *x = INDEXENT(i); antes[i] = x && !x->free; if (antes[i]) { antes_ef[i] = x->v.effects; antes_mod[i] = x->v.modelindex; antes_ra[i] = x->v.renderamt; antes_rm[i] = x->v.rendermode; } }
    { char *hl = (char *)GetModuleHandleA("hl.dll"); char *gr = hl ? *(char **)(hl + 0x222ee4) : nullptr;
      bool sala = gr && *(volatile char *)(gr + 0xa8);
      diag_tarde = !sala && gpGlobals->time > 30;   // entra con la partida ya empezada (ni sala ni escena de inicio) }
    }
    diag_t = gpGlobals->time + 5; strncpy(diag_quien, nombre(e), 63);
    registro("entra %s: foto de entidades tomada", diag_quien, 0);
    RETURN_META(MRES_IGNORED);
}
// En cada cuadro (los 5 s después de entrar alguien tarde): esconder al instante a los policías de la escena de inicio
static void vigilar_escena()
{
    if (!diag_tarde || diag_t < 0) return;
    int n = gpGlobals->maxEntities < 2048 ? gpGlobals->maxEntities : 2048;
    for (int i = gpGlobals->maxClients + 1; i < n; i++) {
        if (!antes[i] || !(antes_ef[i] & EF_NODRAW)) continue;
        edict_t *x = INDEXENT(i); if (!x || x->free || (x->v.effects & EF_NODRAW) || !x->v.model || !x->v.classname) continue;
        if (strcmp(STRING(x->v.classname), "env_model") || strncmp(STRING(x->v.model), "models/player/", 14)) continue;
        x->v.effects |= EF_NODRAW; registro("escondido al instante (escena de inicio): %s", STRING(x->v.model), 0);
    }
}
static void revisar_diag()
{
    if (diag_t < 0 || gpGlobals->time < diag_t) return;
    diag_t = -1; int n = gpGlobals->maxEntities < 2048 ? gpGlobals->maxEntities : 2048, nuevas = 0;
    for (int i = 1; i < n; i++) {
        edict_t *x = INDEXENT(i); if (!x || x->free || !x->v.classname) continue;
        if (antes[i]) {   // ya existía: ¿cambió de invisible a visible, de modelo o de transparencia?
            if (x->v.effects == antes_ef[i] && x->v.modelindex == antes_mod[i] && x->v.renderamt == antes_ra[i] && x->v.rendermode == antes_rm[i]) continue;
            if (!strcmp(STRING(x->v.classname), "player")) continue;
            char l[300]; snprintf(l, sizeof l, "cambio tras entrar: #%d %s modelo=%s nombre=%s en %d,%d,%d efectos %d->%d render %d/%d->%d/%d", i, STRING(x->v.classname),
                x->v.model ? STRING(x->v.model) : "-", x->v.targetname ? STRING(x->v.targetname) : "-", (int)x->v.origin.x, (int)x->v.origin.y, (int)x->v.origin.z,
                antes_ef[i], x->v.effects, antes_rm[i], (int)antes_ra[i], x->v.rendermode, (int)x->v.renderamt);
            registro("%s", l, 0);
            // escena de inicio: el mapa muestra a los 4 policías (env_model models/player/...) cuando alguien entra;
            // si la partida ya empezó nadie los vuelve a esconder -> se esconden aquí
            if (diag_tarde && !strcmp(STRING(x->v.classname), "env_model") && x->v.model && !strncmp(STRING(x->v.model), "models/player/", 14)
                && (antes_ef[i] & EF_NODRAW) && !(x->v.effects & EF_NODRAW)) {
                x->v.effects |= EF_NODRAW; registro("escondido de nuevo (escena de inicio): %s", STRING(x->v.model), 0);
            }
            continue;
        }
        nuevas++; char l[300];
        snprintf(l, sizeof l, "nueva tras entrar: #%d %s modelo=%s nombre=%s en %d,%d,%d efectos=%d dueno=%d", i, STRING(x->v.classname),
                 x->v.model ? STRING(x->v.model) : "-", x->v.targetname ? STRING(x->v.targetname) : "-",
                 (int)x->v.origin.x, (int)x->v.origin.y, (int)x->v.origin.z, x->v.effects, DUENO(x) ? (int)ENTINDEX(DUENO(x)) : 0);
        registro("%s", l, 0);
    }
    for (int i = gpGlobals->maxClients + 1; i < n; i++) {   // modelos con forma de persona que no son jugadores
        edict_t *x = INDEXENT(i); if (!x || x->free || !x->v.model || (x->v.effects & EF_NODRAW)) continue;
        const char *m = STRING(x->v.model); if (!strstr(m, "player") && !strstr(m, "police") && !strstr(m, "simon") && !strstr(m, "doctor")) continue;
        char l[300]; snprintf(l, sizeof l, "persona no jugador: #%d %s modelo=%s nombre=%s en %d,%d,%d secuencia=%d", i, STRING(x->v.classname), m,
            x->v.targetname ? STRING(x->v.targetname) : "-", (int)x->v.origin.x, (int)x->v.origin.y, (int)x->v.origin.z, x->v.sequence);
        registro("%s", l, 0);
    }
    registro("entidades nuevas tras entrar %s: %d", diag_quien, nuevas);
}
static int Spawn_pre(edict_t *e) { crear_sala_al_cargar(e); RETURN_META_VALUE(MRES_IGNORED, 0); }
static void StartFrame()
{
    static float t;
    if (gpGlobals->time < t || gpGlobals->time - t > 2.0f) { t = gpGlobals->time; publicar(es_cooperativo()); }
    vigilar_escena(); revisar_diag();
    RETURN_META(MRES_IGNORED);
}
static DLL_FUNCTIONS funcs;
static DLL_FUNCTIONS funcs_post;
C_DLLEXPORT int GetEntityAPI2_Post(DLL_FUNCTIONS *t, int *) { memset(&funcs_post, 0, sizeof funcs_post); funcs_post.pfnServerActivate = ServerActivate_Post; funcs_post.pfnClientPutInServer = ClientPutInServer_Post; memcpy(t, &funcs_post, sizeof funcs_post); return TRUE; }
// Vigía: hora de cada salida de un jugador (para cruzarla con cof_vigia.log del invitado)
static void ClientDisconnect_pre(edict_t *e)
{
    SYSTEMTIME st; GetLocalTime(&st); char l[160];
    snprintf(l, sizeof l, "%02d:%02d:%02d SALE %s (mapa %s)", st.wHour, st.wMinute, st.wSecond, e && e->v.netname ? STRING(e->v.netname) : "?", STRING(gpGlobals->mapname));
    registro("%s", l, 0); RETURN_META(MRES_IGNORED);
}
C_DLLEXPORT int GetEntityAPI2(DLL_FUNCTIONS *t, int *) { memset(&funcs, 0, sizeof funcs); funcs.pfnClientDisconnect = ClientDisconnect_pre; funcs.pfnStartFrame = StartFrame; funcs.pfnClientConnect = ClientConnect; funcs.pfnSpawn = Spawn_pre; memcpy(t, &funcs, sizeof funcs); return TRUE; }
static void al_cargar() { registro("cargado%s"); }
COF_METAMOD(GetEntityAPI2, GetEntityAPI2_Post)
