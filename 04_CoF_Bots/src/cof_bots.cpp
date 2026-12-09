// © Angel — Bots cooperativos para Cry of Fear (complemento de Metamod)
// Etapa 1: el bot entra con nombre "Bot N", se marca listo en la sala, sigue al anfitrión
// y dispara a los monstruos que ve.
#include <extdll.h>
#include <meta_api.h>
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cstddef>

#undef CREATE_FAKE_CLIENT
#define CREATE_FAKE_CLIENT (*g_engfuncs.pfnCreateFakeClient)
#ifndef FREE_PRIVATE
#define FREE_PRIVATE (*g_engfuncs.pfnFreeEntPrivateData)
#endif
#ifndef GET_INFOKEYBUFFER
#define GET_INFOKEYBUFFER (*g_engfuncs.pfnGetInfoKeyBuffer)
#endif
#ifndef SET_CLIENT_KEYVALUE
#define SET_CLIENT_KEYVALUE (*g_engfuncs.pfnSetClientKeyValue)
#endif
#ifndef SERVER_PRINT
#define SERVER_PRINT (*g_engfuncs.pfnServerPrint)
#endif
#ifndef SERVER_COMMAND
#define SERVER_COMMAND (*g_engfuncs.pfnServerCommand)
#endif
#ifndef TRACE_LINE
#define TRACE_LINE (*g_engfuncs.pfnTraceLine)
#endif
#ifndef SET_ORIGIN
#define SET_ORIGIN (*g_engfuncs.pfnSetOrigin)
#endif
#ifndef REG_SVR_COMMAND
#define REG_SVR_COMMAND (*g_engfuncs.pfnAddServerCommand)
#endif
#ifndef CMD_ARGC
#define CMD_ARGC (*g_engfuncs.pfnCmd_Argc)
#define CMD_ARGV (*g_engfuncs.pfnCmd_Argv)
#endif
#ifndef SERVER_EXECUTE
#define SERVER_EXECUTE (*g_engfuncs.pfnServerExecute)
#endif
static inline string_t MAKE_STRING_(const char *s) { return (string_t)((*g_engfuncs.pfnAllocString)(s)); }
#define MDLL_ClientConnect(...) (*gpGamedllFuncs->dllapi_table->pfnClientConnect)(__VA_ARGS__)
#define MDLL_ClientPutInServer(...) (*gpGamedllFuncs->dllapi_table->pfnClientPutInServer)(__VA_ARGS__)

// El motor de Cry of Fear agregó 4 bytes en entvars_t después de light_level: todo campo desde
// "sequence" en adelante está 4 bytes más lejos que en el SDK (confirmado con un volcado de memoria).
#define EVF(ent, campo, tipo) (*(tipo *)((char *)&(ent)->v + offsetof(entvars_t, campo) + 4))
#define VIDA(ent)     EVF(ent, health, float)
#define MUERTO(ent)   EVF(ent, deadflag, int)
#define BANDERAS(ent) EVF(ent, flags, int)
#define ARMAS(ent)    EVF(ent, weapons, int)
#define OJOS(ent)     EVF(ent, view_ofs, vec3_t)
#define DANIABLE(ent) EVF(ent, takedamage, float)
#define RFX(ent)      EVF(ent, renderfx, int)
#define RAMT(ent)     EVF(ent, renderamt, float)
#define RCOLOR(ent)   EVF(ent, rendercolor, vec3_t)
#define RMODE(ent)    EVF(ent, rendermode, int)
#define ESCALA(ent)   EVF(ent, scale, float)
#define DUENO(ent)    EVF(ent, owner, edict_t *)   // owner y button están después de 'sequence': también corridos
#define BOTON(ent)    EVF(ent, button, int)

meta_globals_t *gpMetaGlobals;
gamedll_funcs_t *gpGamedllFuncs;
mutil_funcs_t *gpMetaUtilFuncs;
enginefuncs_t g_engfuncs;
globalvars_t *gpGlobals;

static plugin_info_t Plugin_info = {
    META_INTERFACE_VERSION, "CoF Bots", "0.1", "2026-12-02", "Angel", "", "COFBOTS", PT_ANYTIME, PT_ANYTIME,
};

static FILE *bit;
static void registro(const char *fmt, const char *a = "", int n = 0)
{
    if (!bit) bit = fopen("cof_bots.log", "a");
    if (bit) { fprintf(bit, fmt, a, n); fputc('\n', bit); fflush(bit); }
}

// ---- El bot "escribe" una orden: se le da al juego como si viniera de su cliente ----
static bool fingiendo; static int f_argc; static char f_argv[4][64]; static char f_args[128];
static int mi_Cmd_Argc() { if (fingiendo) RETURN_META_VALUE(MRES_SUPERCEDE, f_argc); RETURN_META_VALUE(MRES_IGNORED, 0); }
static const char *mi_Cmd_Argv(int i) { if (fingiendo) RETURN_META_VALUE(MRES_SUPERCEDE, i < f_argc ? f_argv[i] : ""); RETURN_META_VALUE(MRES_IGNORED, nullptr); }
static const char *mi_Cmd_Args() { if (fingiendo) RETURN_META_VALUE(MRES_SUPERCEDE, f_args); RETURN_META_VALUE(MRES_IGNORED, nullptr); }
static void orden_del_bot(edict_t *e, const char *cmd)
{
    f_argc = 0; f_args[0] = 0;
    char tmp[128]; strncpy(tmp, cmd, 127); tmp[127] = 0;
    for (char *t = strtok(tmp, " "); t && f_argc < 4; t = strtok(nullptr, " ")) strncpy(f_argv[f_argc++], t, 63);
    const char *esp = strchr(cmd, ' '); if (esp) strncpy(f_args, esp + 1, 127);
    fingiendo = true;
    (*gpGamedllFuncs->dllapi_table->pfnClientCommand)(e);
    fingiendo = false;
}

struct Bot {
    edict_t *e = nullptr;
    float creado = 0, ultimo = 0;
    int numero = 0;
    bool listo_pulsado = false; int listos = 0; float quitando_t = 0; bool armado = false; float diag_t = 0, diag_obj = 0;
    edict_t *obj = nullptr; float obj_t0 = 0, obj_mejor_d = 0, obj_mejor_t = 0;   // objeto que intenta recoger
    edict_t *ignorar[8] = {}; float ignorar_hasta[8] = {}; int ciclos_fallidos = 0; int vacia_turno = 0; float forzar_t = 0; int forzar_paso = 0; signed char slot_arma[16] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1}; int slot_jer = -1, ult_slot_j = -1, escaneo_j = 0; float equipo_t = -100, curar_t = 0, curar_log = 0, vida_antes_cura = 0, levantado_t = -100; int ult_slot = -1, escaneo = 0, quiero_ant = -1; float vida_ant = 0; float obj_busca_t = 0; edict_t *obj_cache = nullptr; edict_t *rev = nullptr; float rev_t0 = 0; edict_t *rev_no = nullptr; float rev_no_hasta = 0; float atasco_ini = 0, exp_giro_t = 0, exp_yaw = 0; int exp_mano = 1; bool explorando = false; Vector ruta[64]; int n_ruta = 0, paso_ruta = 0; float ruta_t = 0, paso_t = 0, paso_d = 0;
    float seg_mejor_d = 0, seg_mejor_t = 0; int miga = -1;   // seguir: progreso y miga actual
    int turno_cuerpo = 0; float arma_t = 0, sin_balas_hasta = 0; edict_t *blanco = nullptr; float blanco_vida = 0, blanco_t = 0, recarga_t = 0;                           // objetos imposibles por un rato
    float atasco_t = 0; Vector atasco_pos;
    float salto_hasta = 0, lado = 0;
};
static Bot bots[32];
static float plan_cuadro = -1;
static edict_t *reanimador[33]; static float reanimador_t[33];   // qué bot reanima a cada caído
static char n_mun[] = "cof_bots_municion", n_jer[] = "cof_bots_jeringas", v_uno1[] = "1", v_uno2[] = "1";
static cvar_t cv_municion = { n_mun, v_uno1, FCVAR_ARCHIVE };
static cvar_t cv_jeringas = { n_jer, v_uno2, FCVAR_ARCHIVE };
static char n_arm[] = "cof_bots_armas", v_uno3[] = "1";
static cvar_t cv_armas = { n_arm, v_uno3, FCVAR_ARCHIVE };
// Interruptores del cooperativo (Opciones > Avanzado). Los registra este plugin; los demás solo los leen.
static char n_c1[] = "cof_coop_bots", n_c2[] = "cof_coop_estamina", n_c3[] = "cof_coop_halos", n_c4[] = "cof_coop_fuegoamigo";
static char v_c1[] = "1", v_c2[] = "1", v_c3[] = "1", v_c4[] = "1";
static cvar_t cv_c1 = { n_c1, v_c1, FCVAR_ARCHIVE }, cv_c2 = { n_c2, v_c2, FCVAR_ARCHIVE }, cv_c3 = { n_c3, v_c3, FCVAR_ARCHIVE }, cv_c4 = { n_c4, v_c4, FCVAR_ARCHIVE };
static char n_bri[] = "cof_brillo", n_gam[] = "cof_gamma", v_dos1[] = "2", v_dos2[] = "2";
static bool es_cooperativo() { return gpGlobals->maxClients > 1 && strncmp(STRING(gpGlobals->mapname), "c_game_menu", 11); }
static bool es_municion(edict_t *m) { return !strncmp(STRING(m->v.classname), "ammo_", 5); }
static bool es_jeringa(edict_t *m) { return !strcmp(STRING(m->v.classname), "weapon_syringe"); }
static const char *ARMAS_FUEGO[] = { "weapon_m16", "weapon_tmp", "weapon_shotgun", "weapon_g43", "weapon_rifle", "weapon_vp70", "weapon_glock", "weapon_revolver", "weapon_p345", nullptr };
static const char *CUERPO[] = { "weapon_nightstick", "weapon_sledgehammer", "weapon_axe", "weapon_hammer", "weapon_branch", "weapon_switchblade", nullptr };
static bool es_arma_fuego_clase(const char *c) { for (int i = 0; ARMAS_FUEGO[i]; i++) if (!strcmp(c, ARMAS_FUEGO[i])) return true; return false; }
static bool en_suelo_o_cliente(edict_t *m) { return !m->free; }
static bool en_suelo(edict_t *m) { return !m->free && !(m->v.effects & EF_NODRAW) && FNullEnt(DUENO(m)) && m->v.model; }
static int reponer[32], n_reponer; static float reponer_t; static bool mapa_listo;

// Cry of Fear no llena pev->netname: el nombre está en la información del cliente
static const char *nombre(edict_t *p)
{
    const char *n = (*g_engfuncs.pfnInfoKeyValue)((*g_engfuncs.pfnGetInfoKeyBuffer)(p), (char *)"name");
    return n ? n : "";
}

static int jugadores_reales(edict_t **anfitrion)
{
    int n = 0; *anfitrion = nullptr;
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        edict_t *p = INDEXENT(i);
        if (!p || p->free || !(BANDERAS(p) & FL_CLIENT) || !nombre(p)[0]) continue;
        bool es_bot = false; for (int j = 0; j < 32; j++) if (bots[j].e == p) es_bot = true;
        if (es_bot || (BANDERAS(p) & FL_FAKECLIENT)) continue;
        if (!*anfitrion) *anfitrion = p;
        n++;
    }
    return n;
}

static edict_t *crear_temporal()
{
    edict_t *t = CREATE_FAKE_CLIENT("cof_tmp");
    if (FNullEnt(t)) return nullptr;
    return t;
}
static void agregar_bot(int numero, int indice_deseado);
static void agregar_bot(int numero) { agregar_bot(numero, 0); }
static void agregar_bot(int numero, int indice_deseado)
{
    edict_t *temporales[32]; int nt = 0;
    if (indice_deseado > 1 && indice_deseado <= gpGlobals->maxClients) {
        // el motor da el primer índice libre: se ocupan los menores con temporales hasta llegar al deseado
        for (int i = 1; i < indice_deseado; i++) {
            edict_t *p = INDEXENT(i);
            bool libre = p && (p->free || !(BANDERAS(p) & FL_CLIENT)) && !nombre(p)[0];
            if (!libre) continue;
            edict_t *t = crear_temporal(); if (!t) break;
            temporales[nt++] = t;
        }
    }
    int libre = -1;
    for (int i = 0; i < 32; i++) if (!bots[i].e) { libre = i; break; }
    if (libre < 0) return;
    if (numero <= 0) { numero = 1; for (bool usado = true; usado;) { usado = false; for (int i = 0; i < 32; i++) if (bots[i].e && bots[i].numero == numero) { usado = true; numero++; } } }
    char nombre[32]; snprintf(nombre, sizeof nombre, "Bot %d", numero);
    edict_t *e = CREATE_FAKE_CLIENT(nombre);
    if (FNullEnt(e)) { registro("no hay lugar para otro bot%s"); SERVER_PRINT("[CoF Bots] No hay lugar para otro bot\n");
        for (int k = 0; k < nt; k++) { char c[48]; snprintf(c, sizeof c, "kick #%d\n", (*g_engfuncs.pfnGetPlayerUserId)(temporales[k])); SERVER_COMMAND(c); }
        if (nt) SERVER_EXECUTE(); return; }
    if (e->pvPrivateData) FREE_PRIVATE(e);
    e->pvPrivateData = nullptr;
    e->v.frags = 0;
    char *info = GET_INFOKEYBUFFER(e);
    int idx = ENTINDEX(e);
    SET_CLIENT_KEYVALUE(idx, info, "name", nombre);
    SET_CLIENT_KEYVALUE(idx, info, "rate", "3500");
    char motivo[128];
    MDLL_ClientConnect(e, nombre, "127.0.0.1", motivo);
    MDLL_ClientPutInServer(e);
    BANDERAS(e) |= FL_FAKECLIENT;
    Bot &b = bots[libre];
    b = Bot(); b.e = e; b.creado = gpGlobals->time; b.numero = numero;
    registro("entró %s", nombre); registro("  índice %s%d", "", idx);
    for (int k = 0; k < nt; k++) {   // sacar a los temporales en el mismo cuadro
        char c[48]; snprintf(c, sizeof c, "kick #%d\n", (*g_engfuncs.pfnGetPlayerUserId)(temporales[k])); SERVER_COMMAND(c);
    }
    if (nt) SERVER_EXECUTE();
}

// Para la capa de la sala: número de bot en cada índice de jugador (1..32), 0 = no es bot
extern "C" __declspec(dllexport) int CofBotEnIndice(int indice)
{
    for (int i = 0; i < 32; i++) if (bots[i].e && !bots[i].e->free && ENTINDEX(bots[i].e) == indice) return bots[i].numero;
    return 0;
}

static void cmd_agregar() { if ((*g_engfuncs.pfnCVarGetFloat)("cof_coop_bots") == 0) { registro("bots apagados en Opciones: no se agrega%s"); return; } agregar_bot(CMD_ARGC() > 1 ? atoi(CMD_ARGV(1)) : 0, CMD_ARGC() > 2 ? atoi(CMD_ARGV(2)) : 0); }
// Estado "listo" de la sala en hl.dll: byte en (*(char**)(hl+0x222ee4)) + índice + 0xa9 (lo alterna readylobby)
static unsigned char *listo_de(int indice)
{
    static char *hl = nullptr; if (!hl) hl = (char *)GetModuleHandleA("hl.dll");
    if (!hl) return nullptr;
    char *tabla = *(char **)(hl + 0x222ee4); if (!tabla) return nullptr;
    return (unsigned char *)(tabla + indice + 0xa9);
}
// Quitar un bot con la cuenta regresiva corriendo crasheaba el motor (SZ_GetSpace): primero se pone
// "No listo" a los jugadores reales (corta la cuenta) y el kick se hace 1 s después.
static edict_t *kick_pend = nullptr; static DWORD kick_t = 0;   // reloj REAL: en la sala el reloj de la partida puede estar detenido
static void cmd_quitar()
{
    int n = CMD_ARGC() > 1 ? atoi(CMD_ARGV(1)) : 0;
    { char t[64]; snprintf(t, sizeof t, "pedido quitar bot %d (reloj %.1f)", n, gpGlobals->time); registro("%s", t, 0); }
    for (int i = 31; i >= 0; i--) if (bots[i].e && !bots[i].quitando_t && (n == 0 || bots[i].numero == n)) {
        for (int k = 1; k <= gpGlobals->maxClients; k++) {
            edict_t *p = INDEXENT(k);
            if (!p || p->free || !(BANDERAS(p) & FL_CLIENT) || (BANDERAS(p) & FL_FAKECLIENT)) continue;
            bool es_b = false; for (int j = 0; j < 32; j++) if (bots[j].e == p) es_b = true; if (es_b) continue;
            unsigned char *l = listo_de(k);
            if (l && *l) { orden_del_bot(p, "readylobby"); registro("%s pasa a No listo (se quita un bot)", nombre(p), 0); }
        }
        bots[i].quitando_t = gpGlobals->time > 0.01f ? gpGlobals->time : 0.01f; kick_pend = bots[i].e; kick_t = GetTickCount() + 1000;
        registro("quitar: %s en 1 s", nombre(bots[i].e), 0);
        return;   // se borra de la lista cuando el motor libera la entidad (StartFrame)
    }
}
static void kick_pendiente()
{
    if (!kick_pend || (int)(GetTickCount() - kick_t) < 0) return;
    // por número de usuario: el nombre "Bot N" lleva espacio y el kick por nombre no funciona
    if (!kick_pend->free) {
        char c[64]; snprintf(c, sizeof c, "kick #%d\n", (*g_engfuncs.pfnGetPlayerUserId)(kick_pend));
        SERVER_COMMAND(c); SERVER_EXECUTE(); registro("quitar %s", c, 0);
    }
    kick_pend = nullptr;
}

// ¿Hay línea de vista entre el bot y el punto?
static bool ve(edict_t *bot, const Vector &a)
{
    TraceResult tr;
    TRACE_LINE(bot->v.origin + OJOS(bot), a, ignore_monsters, bot, &tr);
    return tr.flFraction >= 0.99f;
}

// punto del enemigo que el bot ve: ojos, centro, parte alta o baja (bichos bajos y voladores)
static bool punto_visible(edict_t *bot, edict_t *m, Vector &p)
{
    Vector o = m->v.origin, mn = m->v.mins, mx = m->v.maxs;
    float h = mx.z - mn.z;
    Vector pts[5] = { o + OJOS(m), o + (mn + mx) * 0.5f, o + Vector(0, 0, mx.z - h * 0.2f), o + Vector(0, 0, mn.z + h * 0.25f), o + Vector(0, 0, mn.z + 6) };
    for (auto &c : pts) {
        if ((OJOS(m)).Length() < 1 && &c == &pts[0]) continue;   // sin ojos definidos
        if (ve(bot, c)) { p = c; return true; }
    }
    return false;
}

static edict_t *monstruo_cercano(edict_t *bot, float maxd)
{
    edict_t *mejor = nullptr; float md = maxd;
    for (int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities; i++) {
        edict_t *m = INDEXENT(i);
        if (!m || m->free || !(BANDERAS(m) & FL_MONSTER) || VIDA(m) <= 0 || DANIABLE(m) == DAMAGE_NO) continue;
        if (MUERTO(m) != DEAD_NO) continue;
        Vector c = m->v.origin + (m->v.mins + m->v.maxs) * 0.5f, pv;
        float d = (c - bot->v.origin).Length();
        if (d >= 40 && d < md && punto_visible(bot, m, pv)) { md = d; mejor = m; }   // a más de 1 m
    }
    return mejor;
}

struct Bot;
static int dx_total, dx_lejos, dx_lejos_anf, dx_novisto, dx_mun, dx_jer;
static edict_t *objeto_cercano(edict_t *bot, edict_t *anf, struct Bot *b = nullptr)
{
    bool mun = (*g_engfuncs.pfnCVarGetFloat)(n_mun) != 0, jer = (*g_engfuncs.pfnCVarGetFloat)(n_jer) != 0;
    dx_mun = mun; dx_jer = jer;
    dx_total = dx_lejos = dx_lejos_anf = dx_novisto = 0;
    edict_t *mejor = nullptr; float md = 600;
    for (int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities; i++) {
        edict_t *m = INDEXENT(i);
        if (!m || m->free || !m->v.classname) continue;
        bool arm = (*g_engfuncs.pfnCVarGetFloat)(n_arm) != 0 && es_arma_fuego_clase(STRING(m->v.classname));
        bool jer_ok = jer && !(ARMAS(bot) & (1 << 8));   // ya lleva morfina: el juego solo deja 1, ignorar las sueltas
        if (!((mun && es_municion(m)) || (jer_ok && es_jeringa(m)) || arm) || !en_suelo(m)) continue;
        dx_total++;
        if (b) { bool ig = false; for (int k = 0; k < 8; k++) if (b->ignorar[k] == m && gpGlobals->time < b->ignorar_hasta[k]) ig = true; if (ig) continue; }
        float d = (m->v.origin - bot->v.origin).Length();
        if (d >= md) { dx_lejos++; continue; }
        if (anf && (m->v.origin - anf->v.origin).Length() > 900) { dx_lejos_anf++; continue; }
        // vista: desde los ojos al objeto, sin chocar con el propio objeto
        TraceResult tr; TRACE_LINE(bot->v.origin + OJOS(bot), m->v.origin + Vector(0, 0, 4), ignore_monsters, bot, &tr);
        if (tr.flFraction < 0.95f && tr.pHit != m) { dx_novisto++; continue; }
        md = d; mejor = m;
    }
    return mejor;
}

// ---- Destellos rojos sobre munición y jeringas del suelo (visibles de lejos) ----
static edict_t *dest_obj[256], *dest_spr[256]; static int n_dest; static bool glow_ok;
static void marcar_objeto(edict_t *m)
{
    for (int i = 0; i < n_dest; i++) if (dest_obj[i] == m) { if (!dest_spr[i]->free) (*g_engfuncs.pfnSetOrigin)(dest_spr[i], m->v.origin + Vector(0, 0, m->v.maxs.z + 10)); return; }
    if (!glow_ok || n_dest >= 256) return;
    edict_t *g = (*g_engfuncs.pfnCreateEntity)();
    if (FNullEnt(g)) return;
    (*g_engfuncs.pfnSetModel)(g, "sprites/custom_glow.spr");
    g->v.movetype = MOVETYPE_NONE; g->v.solid = SOLID_NOT;
    RMODE(g) = 5 /*kRenderTransAdd: el negro del sprite no suma, nunca se ve el cuadrado*/; RFX(g) = 0;
    RAMT(g) = 120; RCOLOR(g) = Vector(255, 235, 190); ESCALA(g) = 0.06f;   /* custom_glow es 256 px (glow01 era 64) */
    (*g_engfuncs.pfnSetOrigin)(g, m->v.origin + Vector(0, 0, m->v.maxs.z + 10));
    dest_obj[n_dest] = m; dest_spr[n_dest] = g; n_dest++;
}
static void limpiar_destellos(bool todos)
{
    for (int i = 0; i < n_dest; i++) {
        edict_t *m = dest_obj[i];
        bool sigue = !todos && m && !m->free && m->v.classname && en_suelo(m);
        if (sigue) continue;
        if (!todos && dest_spr[i] && !dest_spr[i]->free) (*g_engfuncs.pfnRemoveEntity)(dest_spr[i]);
        dest_obj[i] = dest_obj[n_dest - 1]; dest_spr[i] = dest_spr[n_dest - 1]; n_dest--; i--;
    }
}

static Vector UTIL_VecToAngles_(const Vector &v) { float a[3]; g_engfuncs.pfnVecToAngles(v, a); return Vector(a[0], a[1], a[2]); }

static void mirar(edict_t *bot, const Vector &a)
{
    Vector dir = a - (bot->v.origin + OJOS(bot));
    Vector ang = UTIL_VecToAngles_(dir);
    bot->v.v_angle = ang; bot->v.v_angle.x = -ang.x;   // el motor invierte el pitch de la vista
    bot->v.angles.y = ang.y; bot->v.angles.x = 0; bot->v.angles.z = 0;
    bot->v.ideal_yaw = ang.y;
}

// Nombre de arma por su número interno (sacado de GetItemInfo de hl.dll)
static void nombres_armas(unsigned bits, char *out, int n)
{
    static const struct { int id; const char *nom; } A[] = {
        {1,"linterna"},{3,"glock"},{4,"escopeta"},{7,"p345"},{8,"jeringa"},{9,"m16"},{11,"rifle"},{13,"bengala"},
        {14,"tmp"},{19,"vp70"},{20,"browning"},{21,"revolver"},{23,"famas"},{26,"g43"},{27,"mp5"} };
    out[0] = 0;
    for (int i = 0; i < 31; i++) if (bits & (1u << i)) {
        const char *nom = nullptr; for (auto &a : A) if (a.id == i) nom = a.nom;
        char t[24]; snprintf(t, sizeof t, "%s%s", out[0] ? "," : "", nom ? nom : ""); if (!nom) snprintf(t, sizeof t, "%s#%d", out[0] ? "," : "", i);
        strncat(out, t, n - strlen(out) - 1);
    }
}

static void dar_item(edict_t *bot, const char *clase)
{
    edict_t *it = (*g_engfuncs.pfnCreateNamedEntity)(MAKE_STRING_(clase));
    if (FNullEnt(it)) return;
    it->v.origin = bot->v.origin;
    (*gpGamedllFuncs->dllapi_table->pfnSpawn)(it);
    (*gpGamedllFuncs->dllapi_table->pfnTouch)(it, bot);
    if (!it->free && DUENO(it) != bot) (*gpGamedllFuncs->dllapi_table->pfnUse)(it, bot);
}

// arma en mano (por el modelo de vista)
static bool en_mano(edict_t *e, const char *parte) { return e->v.weaponmodel && strstr(STRING(e->v.weaponmodel), parte); }
static bool mano_fuego(edict_t *e)
{
    static const char *v[] = { "m16", "tmp", "shotgun", "g43", "rifle", "vp70", "glock", "revolver", "p345", nullptr };
    for (int i = 0; v[i]; i++) if (en_mano(e, v[i])) return true;
    return false;
}
static bool mano_cuerpo(edict_t *e)
{
    static const char *v[] = { "nightstick", "sledge", "axe", "hammer", "branch", "switchblade", nullptr };
    for (int i = 0; v[i]; i++) if (en_mano(e, v[i])) return true;
    return false;
}
static const int ID_FUEGO[] = { 9, 14, 4, 26, 11, 19, 3, 21, 7 };   // mismo orden que ARMAS_FUEGO
static bool sacar_fuego(edict_t *e)
{
    for (int i = 0; ARMAS_FUEGO[i]; i++) if (ARMAS(e) & (1 << ID_FUEGO[i])) { orden_del_bot(e, ARMAS_FUEGO[i]); return true; }
    return false;
}
static int ARMA_FUEGO_N() { int n = 0; while (ARMAS_FUEGO[n]) n++; return n; }
// la más débil (lista al revés) o la más fuerte; devuelve el índice elegido o -1
static int elegir_fuego(edict_t *e, bool debil)
{
    int n = ARMA_FUEGO_N();
    for (int k = 0; k < n; k++) { int i = debil ? n - 1 - k : k; if (ARMAS(e) & (1 << ID_FUEGO[i])) return i; }
    return -1;
}
static int casilla_de(edict_t *e, const char *clase);
static void sacar_cuerpo(edict_t *e, int &turno)
{
    for (int k = 0; CUERPO[k]; k++) { int sl = casilla_de(e, CUERPO[k]); if (sl >= 0) { char c[40]; snprintf(c, sizeof c, "inventoryequip %d", sl); orden_del_bot(e, c); turno++; return; } }
    return;   // sin arma cuerpo a cuerpo en el inventario: no probar nombres al azar
    orden_del_bot(e, CUERPO[turno % 6]); turno++;   // no se conoce su bit: se prueba de a una
}

static int enemigos_visibles(edict_t *bot)
{
    int n = 0;
    for (int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities; i++) {
        edict_t *m = INDEXENT(i);
        if (!m || m->free || !(BANDERAS(m) & FL_MONSTER) || VIDA(m) <= 0 || MUERTO(m) != DEAD_NO) continue;
        Vector c = m->v.origin + (m->v.mins + m->v.maxs) * 0.5f;
        if ((c - bot->v.origin).Length() < 1970 && ve(bot, c)) n++;
    }
    return n;
}
static bool es_bot(edict_t *p) { for (int i = 0; i < 32; i++) if (bots[i].e == p) return true; return false; }
// compañero caído que le toca a ESTE bot: el más cercano a él, si ningún otro bot (en pie) está más cerca
// de ese caído y si el anfitrión no lo está reanimando ya (a menos de 100 u)
static edict_t *companero_caido(edict_t *bot, edict_t *evitar)
{
    edict_t *mejor = nullptr; float md = 1e9f;
    for (int i = 1; i <= gpGlobals->maxClients; i++) {
        edict_t *p = INDEXENT(i);
        if (!p || p == bot || p == evitar || p->free || !nombre(p)[0] || !(BANDERAS(p) & FL_CLIENT)) continue;
        if (VIDA(p) > 0 && MUERTO(p) == DEAD_NO) continue;
        float d = (p->v.origin - bot->v.origin).Length();
        bool otro = false;
        for (int j = 1; j <= gpGlobals->maxClients && !otro; j++) {
            edict_t *q = INDEXENT(j);
            if (!q || q == bot || q == p || q->free || !(BANDERAS(q) & FL_CLIENT) || VIDA(q) <= 0 || MUERTO(q) != DEAD_NO) continue;
            float dq = (p->v.origin - q->v.origin).Length();
            if (!es_bot(q) && dq < 100) otro = true;                 // lo estás reanimando tú
            else if (es_bot(q) && (dq < d || (dq == d && j < ENTINDEX(bot)))) otro = true;   // otro bot está más cerca
        }
        if (otro) continue;
        if (d < md) { md = d; mejor = p; }
    }
    return mejor;
}

// ---- Camino del anfitrión: dónde pisó, cada 0,5 s (los bots lo siguen si no pueden llegar directo) ----
static Vector migas[256]; static int n_migas, ult_miga; static float migas_t;
static void anotar_migas(edict_t *anf)
{
    if (!anf || gpGlobals->time - migas_t < 0.5f || !(BANDERAS(anf) & FL_ONGROUND)) return;
    migas_t = gpGlobals->time;
    if (n_migas && (migas[ult_miga] - anf->v.origin).Length() < 48) return;
    ult_miga = (ult_miga + 1) % 256; migas[ult_miga] = anf->v.origin; if (n_migas < 256) n_migas++;
}
static int miga_inicial(edict_t *bot)
{
    int mejor = -1; float md = 1e9f;
    for (int k = 0; k < n_migas; k++) {
        int i = (ult_miga - k + 256) % 256; float d = (migas[i] - bot->v.origin).Length();
        if (d < md && d < 1200 && ve(bot, migas[i] + Vector(0, 0, 20))) { md = d; mejor = i; }
    }
    return mejor;
}
// OBJETO del suelo: sin rodear ni retroceder. Siempre hacia adelante (hacia el objeto) y movimiento
// lateral moderado (no pegado a la pared): derecha 1,2 s, izquierda 2,4 s, derecha 3,6 s.
static void zigzag_objeto(float t, float &adelante, float &lado)
{
    adelante = 250;
    if (t < 1.2f) lado = 180; else if (t < 3.6f) lado = -180; else if (t < 7.2f) lado = 180; else lado = 0;
}
// SEGUIR al anfitrión: intentar de todo, en ciclo sin rendirse. Cada tramo: retrocede 0,4 s y luego
// rodea hacia un lado saltando (der 1,2 / izq 2,4 / der 3,6 / izq 4,8 / der 6,0 s), y al final 2 s de
// vueltas en círculo saltando. Devuelve la duración del ciclo completo.
static const float TRAMOS[5] = {1.2f, 2.4f, 3.6f, 4.8f, 6.0f};
static float insistir_seguir(float t, float ahora, float signo, float fase, float &adelante, float &lado, unsigned short &botones)
{
    float ciclo = 0; for (float d : TRAMOS) ciclo += 0.4f + d; ciclo += 2.0f;
    t = fmodf(t, ciclo);
    if (((int)(ahora * 2 + fase)) & 1) botones |= IN_JUMP;
    for (int i = 0; i < 5; i++) {
        if (t < 0.4f) { adelante = -200; lado = 0; return ciclo; }
        t -= 0.4f;
        if (t < TRAMOS[i]) { adelante = 200; lado = ((i & 1) ? -280 : 280) * signo; return ciclo; }
        t -= TRAMOS[i];
    }
    float ang = t * 6.2832f;   // una vuelta por segundo
    adelante = 300 * cosf(ang); lado = 300 * sinf(ang) * signo;
    return ciclo;
}

// ¿cabe un jugador avanzando de 'de' a 'a'? (hull humano, ignora monstruos)
static bool paso_libre(edict_t *e, const Vector &de, const Vector &a)
{
    TraceResult tr; (*g_engfuncs.pfnTraceHull)(de, a, ignore_monsters, 1, e, &tr);
    return tr.flFraction >= 1.0f && !tr.fStartSolid;
}
static Vector dir_yaw(float yaw) { float r = yaw * 3.14159265f / 180.0f; return Vector(cosf(r), sinf(r), 0); }
// EXPLORAR: recorrer el lugar donde está atrapado siguiendo la pared con una mano (derecha o izquierda),
// así recorre todo el contorno y encuentra la salida (puerta, pasillo, hueco).
static void explorar(Bot &b, edict_t *e, float ahora, float &adelante, float &lado, unsigned short &botones)
{
    Vector o = e->v.origin;
    if (!paso_libre(e, o, o + dir_yaw(b.exp_yaw) * 48)) {
        // pared enfrente: ¿se puede saltar? si no, girar alejándose de la mano
        if (paso_libre(e, o + Vector(0, 0, 40), o + Vector(0, 0, 40) + dir_yaw(b.exp_yaw) * 48)) botones |= IN_JUMP;
        else b.exp_yaw -= b.exp_mano * 30;
    } else if (ahora - b.exp_giro_t > 0.25f) {
        // pegarse a la pared del lado de la mano: si ese lado está libre, girar hacia él (busca aberturas)
        b.exp_giro_t = ahora;
        if (paso_libre(e, o, o + dir_yaw(b.exp_yaw + b.exp_mano * 90) * 64)) b.exp_yaw += b.exp_mano * 20;
    }
    b.exp_yaw = fmodf(b.exp_yaw + 360.0f, 360.0f);
    e->v.v_angle.y = b.exp_yaw; e->v.v_angle.x = 0; e->v.angles.y = b.exp_yaw; e->v.ideal_yaw = b.exp_yaw;
    adelante = 260; lado = 0;
}

// ---- BUSCAR SALIDA: mapa de la zona alrededor del bot (cuadrícula de 32 u, 64x64 = 2048 u de lado).
// Desde la casilla del bot se recorre todo lo alcanzable (hull de jugador, escalones y bajadas) y se elige
// la casilla desde donde hay paso directo hacia ti, o si no la más cercana a ti. Devuelve la ruta.
#define RC 48
#define RT 32.0f
static bool piso_en(edict_t *e, const Vector &p, float &z)
{
    TraceResult tr; (*g_engfuncs.pfnTraceHull)(p, p - Vector(0, 0, 220), ignore_monsters, 1, e, &tr);
    if (tr.fStartSolid || tr.flFraction >= 1.0f) return false;
    z = tr.vecEndPos.z; return true;
}
static int planear_ruta(edict_t *e, edict_t *anf, Vector *ruta, int max)
{
    static short previo[RC * RC]; static float zc[RC * RC]; static short cola[RC * RC];
    Vector o = e->v.origin; float x0 = o.x - RC / 2 * RT, y0 = o.y - RC / 2 * RT;
    for (int i = 0; i < RC * RC; i++) previo[i] = -2;
    int ini = (RC / 2) * RC + RC / 2; previo[ini] = -1; zc[ini] = o.z;
    int ca = 0, cb = 0; cola[cb++] = ini;
    int mejor = ini; float mejor_p = 1e9f;
    static const int dx[8] = {1, -1, 0, 0, 1, 1, -1, -1}, dy[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    Vector ojo_anf = anf->v.origin + OJOS(anf);
    while (ca < cb) {
        int c = cola[ca++]; int cx = c % RC, cy = c / RC;
        Vector pc(x0 + cx * RT, y0 + cy * RT, zc[c]);
        // puntaje: distancia a ti; mucho mejor si desde aquí hay paso directo o vista
        float p = (anf->v.origin - pc).Length();
        if (c != ini && (ca & 3) == 0) {   // probar vista/paso solo en 1 de cada 4 (rendimiento)
            TraceResult tr; TRACE_LINE(pc + Vector(0, 0, 28), ojo_anf, ignore_monsters, e, &tr);
            if (tr.flFraction >= 0.99f) { p -= 3000; if (paso_libre(e, pc, anf->v.origin)) p -= 3000; }
        }
        if (p < mejor_p) { mejor_p = p; mejor = c; }
        for (int k = 0; k < 8; k++) {
            int nx = cx + dx[k], ny = cy + dy[k]; if (nx < 0 || ny < 0 || nx >= RC || ny >= RC) continue;
            int n = ny * RC + nx; if (previo[n] != -2) continue;
            Vector pn(x0 + nx * RT, y0 + ny * RT, pc.z);
            // avanzar a la altura de un escalón (18 u) y luego bajar hasta el piso
            Vector a = pc + Vector(0, 0, 18), b = pn + Vector(0, 0, 18);
            if (!paso_libre(e, a, b)) {
                // ¿saltable? (obstáculo de hasta ~45 u)
                a.z += 28; b.z += 28;
                if (!paso_libre(e, pc, a) || !paso_libre(e, a, b)) continue;
            }
            float z; if (!piso_en(e, b, z) || z > pc.z + 46) continue;
            previo[n] = (short)c; zc[n] = z; cola[cb++] = n;
        }
    }
    if (mejor == ini) return 0;
    // reconstruir del final al inicio
    int tmp[RC * 4], nt = 0;
    for (int c = mejor; c != ini && c >= 0 && nt < RC * 4; c = previo[c]) tmp[nt++] = c;
    int n = 0; int paso = nt > max ? (nt + max - 1) / max : 1;
    for (int i = nt - 1; i >= 0 && n < max; i -= paso) { int c = tmp[i]; ruta[n++] = Vector(x0 + (c % RC) * RT, y0 + (c / RC) * RT, zc[c]); }
    if (n < max && (nt - 1) % paso) { int c = tmp[0]; ruta[n++] = Vector(x0 + (c % RC) * RT, y0 + (c / RC) * RT, zc[c]); }
    return n;
}

static void teletransportar(edict_t *e, edict_t *anf)
{
    Vector f = dir_yaw(anf->v.v_angle.y);
    Vector cand[6] = { -f * 70, Vector(f.y, -f.x, 0) * 70, Vector(-f.y, f.x, 0) * 70, -f * 130, f * 70, Vector(0, 0, 0) };
    for (int k = 0; k < 6; k++) {
        for (float alto = 60; alto >= 0; alto -= 30) {   // 1,5 m sobre el suelo; si no cabe, más bajo
            Vector p = anf->v.origin + cand[k] + Vector(0, 0, alto);
            TraceResult tr; (*g_engfuncs.pfnTraceHull)(p, p, ignore_monsters, 1, e, &tr);
            if (tr.fStartSolid || tr.fAllSolid) continue;
            (*g_engfuncs.pfnTraceHull)(anf->v.origin + Vector(0, 0, alto), p, ignore_monsters, 1, e, &tr);   // sin pared entre tú y él
            if (tr.flFraction < 1.0f) continue;
            SET_ORIGIN(e, p); e->v.velocity = Vector(0, 0, 0); return;
        }
    }
    SET_ORIGIN(e, anf->v.origin + Vector(0, 0, 72)); e->v.velocity = Vector(0, 0, 0);   // encima tuyo
}


// Inventario de Cry of Fear: CBasePlayer + 0x21fc = tabla de casillas (string_t con el nombre del objeto)
static const char *casilla(edict_t *e, int k)
{
    if (!e->pvPrivateData || k < 0 || k >= 32) return "";
    int s = *(int *)((char *)e->pvPrivateData + 0x21fc + k * 4);
    return s ? STRING(s) : "";
}
static int casilla_de(edict_t *e, const char *clase) { for (int k = 0; k < 32; k++) if (strstr(casilla(e, k), clase)) return k; return -1; }   // el inventario guarda "inventoryitems/weapons/<clase>.txt"

static void pensar(Bot &b)
{
    edict_t *e = b.e;
    float ahora = gpGlobals->time;
    float msec = (ahora - b.ultimo) * 1000.0f; if (msec <= 0 || msec > 100) msec = 16; b.ultimo = ahora;
    float adelante = 0, lado = 0; unsigned short botones = 0;

    edict_t *anf; jugadores_reales(&anf);
    if (!b.armado && VIDA(e) > 0 && ahora - b.creado > 3.0f) {
        b.armado = true;
        if (!(ARMAS(e) & ~(1u << 31))) {   // sin armas (el bit 31 es el traje)
            dar_item(e, "weapon_glock"); for (int k = 0; k < 4; k++) dar_item(e, "ammo_glock");
            registro("arma para %s", nombre(e), 0);
        }
    }
    if (ahora - b.diag_t > 5.0f) {
        b.diag_t = ahora; char t[400];
        char ab[120], aa[120]; nombres_armas(ARMAS(e), ab, sizeof ab); nombres_armas(anf ? ARMAS(anf) : 0, aa, sizeof aa);
        snprintf(t, sizeof t, "diag %s vida=%d pos=%d,%d,%d armas=[%s] | anfitrion %s armas=[%s]", nombre(e), (int)VIDA(e),
                 (int)e->v.origin.x, (int)e->v.origin.y, (int)e->v.origin.z, ab, anf ? nombre(anf) : "-", aa);
        registro("%s", t, 0);
    }

    // En la sala: marcarse listo una vez (la sala usa +attack)
    if (!b.listo_pulsado && ahora - b.creado > 1.0f) { orden_del_bot(e, "readylobby"); b.listo_pulsado = true; registro("listo %s", nombre(e), 0); }

    if (VIDA(e) <= 0 || MUERTO(e) != DEAD_NO) {
        b.vida_ant = VIDA(e) > 0 ? 0 : VIDA(e);   // caído: al levantarse se detecta el cambio
        // en la sala (sin armas) saltar hace aparecer al bot; tumbado en la partida (con armas) NO se aprieta
        // nada: apretar teclas tumbado lo hace rendirse y ya nadie lo puede levantar
        bool en_sala = !(ARMAS(e) & ~(1u << 31));
        if (en_sala && (((int)(ahora * 2)) & 1)) botones |= IN_JUMP;
    } else {
        if (VIDA(e) < b.vida_ant && !mano_fuego(e)) { b.arma_t = 0; registro("%s recibe dano: saca arma", nombre(e), (int)VIDA(e)); }
        if (b.vida_ant <= 0 && VIDA(e) > 0) { b.levantado_t = ahora; registro("%s se levanta (espera 5 s antes de usar el inventario)", nombre(e), (int)VIDA(e)); }
        b.vida_ant = VIDA(e);
        // ¿le toca reanimar? (se decide antes de las armas: cambiar de arma corta la reanimación)
        edict_t *caido = companero_caido(e, ahora < b.rev_no_hasta ? b.rev_no : nullptr);
        // prioridad 3: revivir solo si no hay enemigos a menos de 30 m (1180 u)
        if (caido && monstruo_cercano(e, 1180)) caido = nullptr;
        if (caido) { int ci = ENTINDEX(caido); if (ci < 33 && reanimador[ci] && reanimador[ci] != e && !reanimador[ci]->free && ahora - reanimador_t[ci] < 1.0f) caido = nullptr; }
        // 0) curarse: con 25 de vida o menos y una morfina, sacarla y ponérsela (se equipa por casilla como las armas)
        // recién reanimado: el juego lo tiene en la animación de levantarse; cambiar de objeto ahí cerraba el juego
        bool levantandose = ahora >= b.levantado_t && ahora - b.levantado_t < 5.0f;
        if (b.ult_slot_j >= 0 && b.slot_jer < 0 && VIDA(e) > b.vida_antes_cura + 5 && ahora - b.curar_t < 3 && ahora >= b.curar_t) {
            b.slot_jer = (signed char)b.ult_slot_j; registro("%s se curó con la morfina (casilla aprendida)", nombre(e), (int)VIDA(e));
        }
        bool curando = !caido && !levantandose && VIDA(e) <= 25 && (ARMAS(e) & (1 << 8));
        if (curando) {
            if (b.ult_slot_j >= 0) { if (en_mano(e, "syringe")) b.slot_jer = (signed char)b.ult_slot_j; b.ult_slot_j = -1; }
            if (en_mano(e, "syringe")) {
                botones |= IN_ATTACK;   // mantener apretado hasta terminar de inyectarse (pulsar lo cortaba)
                if (ahora - b.curar_log > 3 || ahora < b.curar_log) { b.curar_log = ahora; registro("%s se pone la morfina", nombre(e), (int)VIDA(e)); }
            } else if (ahora - b.curar_t > 0.8f || ahora < b.curar_t) {
                // La morfina se USA desde el inventario ("inventoryuse <casilla>"), no se equipa como un arma.
                // Se prueba casilla por casilla; si la vida sube, esa era la casilla de la morfina.
                if (b.ult_slot_j >= 0 && VIDA(e) > b.vida_antes_cura) { b.slot_jer = (signed char)b.ult_slot_j; registro("%s se curó con la morfina", nombre(e), (int)VIDA(e)); }
                b.curar_t = ahora; b.vida_antes_cura = VIDA(e);
                if (ahora - b.curar_log > 3 || ahora < b.curar_log) { b.curar_log = ahora; registro("%s usa su morfina", nombre(e), (int)VIDA(e)); }
                int sl = casilla_de(e, "weapon_syringe");   // dónde está la morfina, leído del inventario
                char c[40]; snprintf(c, sizeof c, "inventoryequip %d", sl); if (sl >= 0) orden_del_bot(e, c); b.ult_slot_j = sl;
                registro("%s equipa la morfina de la casilla", nombre(e), sl);
            }
        }
        // 1) armas: si no tiene arma de fuego en mano, sacar la mejor (o cuerpo a cuerpo sin balas)
        if (!caido && !curando && !levantandose && ahora - b.arma_t > 2.0f) {
            b.arma_t = ahora;
            bool sin_balas = ahora < b.sin_balas_hasta;
            // Cry of Fear equipa por casilla de inventario: "inventoryequip <casilla>" (weapon_x no sirve).
            // Se aprende qué casilla tiene cada arma probando casillas y mirando el modelo que queda en la mano.
            if (b.ult_slot >= 0) {
                for (int i = 0; ARMAS_FUEGO[i]; i++) if (en_mano(e, ARMAS_FUEGO[i] + 7)) b.slot_arma[i] = (signed char)b.ult_slot;
                b.ult_slot = -1;
            }
            int ne = enemigos_visibles(e);
            int quiero = ne >= 2 ? elegir_fuego(e, false) : elegir_fuego(e, true);   // 0-1 enemigos: la más débil; 2+: la más poderosa
            if (quiero != b.quiero_ant) { b.quiero_ant = quiero; }
            bool tiene_quiero = quiero >= 0 && en_mano(e, ARMAS_FUEGO[quiero] + 7);
            if (sin_balas) { if (!mano_cuerpo(e)) sacar_cuerpo(e, b.turno_cuerpo); }
            else if (quiero >= 0 && !tiene_quiero && (!mano_fuego(e) || ne >= 1)) {
                // la casilla exacta del arma, leída del inventario (antes se probaban casillas al azar: cada intento
                // sacaba otra cosa y sonaba el cambio de arma sin parar)
                int sl = casilla_de(e, ARMAS_FUEGO[quiero]);
                if (sl >= 0 && ahora - b.equipo_t > 3.0f) {
                    char c[40]; snprintf(c, sizeof c, "inventoryequip %d", sl); orden_del_bot(e, c); b.equipo_t = ahora;
                } else if (sl < 0) b.arma_t = ahora + 5;   // no está en el inventario: no insistir
                registro(ne >= 2 ? "%s equipa la mas poderosa (casilla %d)" : "%s equipa arma de fuego (casilla %d)", nombre(e), sl);
            }
        }
        // a más de 50 m (1970 u) del anfitrión: teletransporte inmediato a su lado
        if (anf && VIDA(anf) > 0 && (anf->v.origin - e->v.origin).Length() > 1970) {
            Vector h = anf->v.origin - e->v.origin;
            teletransportar(e, anf);
            b.miga = -1; b.atasco_ini = 0; b.explorando = false; b.n_ruta = 0; b.seg_mejor_t = ahora; b.seg_mejor_d = 1e9f;
            registro("teletransporta %s (mas de 50 m)", nombre(e), 0);
        }
        // 2) revivir compañero caído: prioridad sobre todo
        if (caido != b.rev) { b.rev = caido; b.rev_t0 = ahora; }
        if (caido && ahora - b.rev_t0 > 25.0f) {   // 25 s sin lograrlo: soltar para no quedarse pegado
            b.rev_no = caido; b.rev_no_hasta = ahora + 6; b.rev = nullptr; registro("%s deja de reanimar a %s", nombre(e), (int)ENTINDEX(caido)); caido = nullptr;
        }
        if (caido) {
            int ci = ENTINDEX(caido); if (ci < 33) { reanimador[ci] = e; reanimador_t[ci] = ahora; }   // reservado: solo este bot
            Vector hacia = caido->v.origin - e->v.origin; float d = hacia.Length();
            if (d > 1500 && !ve(e, caido->v.origin + Vector(0, 0, 16))) SET_ORIGIN(e, caido->v.origin + Vector(0, 0, 8) - hacia.Normalize() * 60);
            mirar(e, caido->v.origin);
            if (d > 75) adelante = 320;
            else {   // al lado: quieto, agachado y con USAR apretado sin soltar hasta terminar
                adelante = 0; botones |= IN_USE | IN_DUCK;
            }
            static float rlog; if (ahora - rlog > 3) { rlog = ahora; registro("revive a %s", nombre(caido), (int)d); }
            g_engfuncs.pfnRunPlayerMove(e, e->v.v_angle, adelante, lado, 0, botones, 0, (byte)msec);
            return;
        }
        edict_t *m = monstruo_cercano(e, 1970);   // 50 m (1 m = 39,4 unidades)
        // prioridad 1: balas, armas y morfinas primero (aunque haya enemigos); prioridad 2: enemigos
        { edict_t *pri = (ahora - b.obj_busca_t > 0.3f || ahora < b.obj_busca_t) ? (b.obj_busca_t = ahora, b.obj_cache = objeto_cercano(e, anf, &b)) : (b.obj_cache && !b.obj_cache->free && en_suelo(b.obj_cache) ? b.obj_cache : nullptr);
          if (pri) m = nullptr; }
        if (ahora - b.diag_obj > 3.0f) {
            b.diag_obj = ahora; objeto_cercano(e, anf);
            char t[200]; snprintf(t, sizeof t, "decide %s enemigo=%s mun=%d jer=%d objetos=%d lejos=%d lejos_de_ti=%d sin_vista=%d", nombre(e),
                m ? STRING(m->v.classname) : "-", dx_mun, dx_jer, dx_total, dx_lejos, dx_lejos_anf, dx_novisto);
            registro("%s", t, 0);
        }
        if (m) {
            Vector apunta; if (!punto_visible(e, m, apunta)) apunta = m->v.origin + (m->v.mins + m->v.maxs) * 0.5f;
            // puntería para voladores y enemigos que esquivan: apuntar cada cuadro adelantándose a su
            // movimiento (posición + velocidad x tiempo de reacción), también en altura
            {
                bool vuela = (BANDERAS(m) & FL_FLY) || m->v.movetype == MOVETYPE_FLY;
                float adelanto = vuela ? 0.15f : 0.08f;
                apunta = apunta + m->v.velocity * adelanto;
                { Vector cen = m->v.origin + (m->v.mins + m->v.maxs) * 0.5f + m->v.velocity * adelanto;
                             TraceResult tr; TRACE_LINE(e->v.origin + OJOS(e), cen, ignore_monsters, e, &tr); if (tr.flFraction >= 0.97f) apunta = cen; }   // al centro del cuerpo
            }
            mirar(e, apunta);   // apuntar al punto visible del enemigo (bajos y voladores incluidos)
            if (m != b.blanco) { b.blanco = m; b.blanco_vida = VIDA(m); b.blanco_t = ahora; b.recarga_t = 0; }
            if (VIDA(m) < b.blanco_vida) { b.blanco_vida = VIDA(m); b.blanco_t = ahora; b.recarga_t = 0; }
            float sin_dano = ahora - b.blanco_t;
            if (mano_fuego(e) && (m->v.origin - e->v.origin).Length() < 900) {
                // 1,5 s sin hacer daño: recargar (la recarga puede durar más de 3 s)
                if (sin_dano > 1.5f && !b.recarga_t) { b.recarga_t = ahora; registro("recarga %s", nombre(e), 0); }
                if (b.recarga_t && ahora - b.recarga_t < 0.3f) botones |= IN_RELOAD;
                // 6 s después de recargar y sigue sin hacer daño: sin balas
                if (b.recarga_t && ahora - b.recarga_t > 6.0f) {
                    b.sin_balas_hasta = ahora + 30; b.arma_t = 0; b.blanco_t = ahora; b.recarga_t = 0; registro("sin balas %s", nombre(e), 0);
                }
            }
            if (mano_cuerpo(e)) {   // cuerpo a cuerpo: acercarse y pegar
                float dm = (m->v.origin - e->v.origin).Length();
                adelante = dm > 60 ? 320 : 0;
            }
            // puntería perfecta (aimbot) pero disparo lento: 1 por segundo (la mitad de antes), a todos los enemigos
            if ((((int)(ahora * 2)) & 1) && !(b.recarga_t && ahora - b.recarga_t < 3.5f)) botones |= IN_ATTACK;
            if (((int)(ahora * 0.5f)) & 1) lado = 120; else lado = -120;
        } else if (edict_t *obj = (ahora - b.obj_busca_t > 0.3f ? (b.obj_busca_t = ahora, b.obj_cache = objeto_cercano(e, anf, &b)) : (b.obj_cache && !b.obj_cache->free && en_suelo(b.obj_cache) ? b.obj_cache : nullptr))) {
            // recoger munición / jeringa
            Vector hacia = obj->v.origin - e->v.origin; float d = hacia.Length();
            mirar(e, obj->v.origin);
            adelante = d > 40 ? 250 : 0;
            if (obj != b.obj) { b.obj = obj; b.obj_t0 = ahora; b.obj_mejor_d = d; b.obj_mejor_t = ahora; }
            if (d < b.obj_mejor_d - 24) { b.obj_mejor_d = d; b.obj_mejor_t = ahora; }   // avanza
            float trabado = ahora - b.obj_mejor_t;
            if (trabado > 11.0f) {
                // 10 s sin acercarse: dejarlo por 1 minuto y volver con el anfitrión
                int k = 0; for (int j = 1; j < 8; j++) if (b.ignorar_hasta[j] < b.ignorar_hasta[k]) k = j;
                b.ignorar[k] = obj; b.ignorar_hasta[k] = ahora + 60; b.obj = nullptr; adelante = 0;
                registro("abandona %s (trabado)", STRING(obj->v.classname), 0);
            } else if (trabado > 3.0f) zigzag_objeto(trabado - 3.0f, adelante, lado);
            static float rlog; if ((gpGlobals->time < rlog || gpGlobals->time - rlog > 2)) { rlog = gpGlobals->time; registro("va por %s", STRING(obj->v.classname), (int)d); }
            Vector dh = obj->v.origin - e->v.origin; float dz = fabsf(dh.z); dh.z = 0;
            if (d < 90 || (dh.Length() < 80 && dz < 100)) {   // al alcance de la mano, también sobre muebles
                if (((int)(ahora * 5)) & 1) botones |= IN_USE;   // pulsar y soltar: el juego solo cuenta la pulsación
                if (es_municion(obj)) b.sin_balas_hasta = 0;
                (*gpGamedllFuncs->dllapi_table->pfnTouch)(obj, e);
                if (en_suelo(obj)) (*gpGamedllFuncs->dllapi_table->pfnUse)(obj, e);
            }
        } else if (anf) {
            Vector hacia = anf->v.origin - e->v.origin;
            float d = hacia.Length();
            bool te_ve = ve(e, anf->v.origin + OJOS(anf));
            // CADA BOT POR SU CUENTA: si ya está cerca tuyo y te ve, cumplió: no hace nada raro
            if (d <= 160 || (d < 320 && te_ve)) {
                b.seg_mejor_d = d; b.seg_mejor_t = ahora; b.miga = -1; b.atasco_ini = 0; b.explorando = false;
                if (te_ve) mirar(e, anf->v.origin + OJOS(anf));
                if (d > 140) adelante = 200;
            } else {
                // meta: tú, o la miga de tu camino que esté siguiendo
                if (b.miga >= 0) {
                    if (te_ve && d < 600) { b.miga = -1; b.seg_mejor_d = d; b.seg_mejor_t = ahora; }
                    else if ((migas[b.miga] - e->v.origin).Length() < 56) {   // llegó a la miga: la siguiente
                        if (b.miga == ult_miga) b.miga = -1; else b.miga = (b.miga + 1) % 256;
                        b.seg_mejor_d = 1e9f; b.seg_mejor_t = ahora;
                    }
                }
                Vector meta = b.miga >= 0 ? migas[b.miga] : anf->v.origin;
                float dm = (meta - e->v.origin).Length();
                if (dm < b.seg_mejor_d - 32) {   // avanza: sale del atasco
                    b.seg_mejor_d = dm; b.seg_mejor_t = ahora;
                    if (b.atasco_ini) registro("%s salio del atasco", nombre(e), (int)(ahora - b.atasco_ini));
                    b.atasco_ini = 0; b.explorando = false;
                }
                float trabado = ahora - b.seg_mejor_t;
                mirar(e, b.miga >= 0 ? meta + Vector(0, 0, 40) : anf->v.origin + OJOS(anf));
                adelante = d > 500 ? 320 : 220;
                bool directo = te_ve && paso_libre(e, e->v.origin, anf->v.origin);
                // ATASCADO = 1 s sin acercarse, o no hay paso directo hacia ti: buscar la salida YA
                if (trabado > 1.0f || (!directo && b.miga < 0)) {
                    if (!b.atasco_ini) { b.atasco_ini = b.seg_mejor_t; b.n_ruta = 0; registro("%s busca salida", nombre(e), (int)d); }
                    // planear (o replanear cada 4 s / al terminar la ruta); escalonado por bot
                    if ((!b.n_ruta || b.paso_ruta >= b.n_ruta || ahora - b.ruta_t > 4.0f + b.numero * 0.3f) && plan_cuadro != gpGlobals->time) {
                        plan_cuadro = gpGlobals->time;   // como mucho un plan por cuadro (evita tirones)
                        b.n_ruta = planear_ruta(e, anf, b.ruta, 64); b.paso_ruta = 0; b.ruta_t = ahora; b.paso_t = ahora; b.paso_d = 1e9f;
                        registro("%s ruta de %d pasos", nombre(e), b.n_ruta);
                    }
                    if (b.paso_ruta < b.n_ruta) {
                        Vector w = b.ruta[b.paso_ruta]; Vector dw = w - e->v.origin; dw.z = 0; float dd = dw.Length();
                        if (dd < 28) { b.paso_ruta++; b.paso_t = ahora; b.paso_d = 1e9f; }
                        else {
                            mirar(e, w + Vector(0, 0, 36)); e->v.v_angle.x = 0; adelante = 300; lado = 0;
                            if (dd < b.paso_d - 8) { b.paso_d = dd; b.paso_t = ahora; }
                            if (w.z > e->v.origin.z - 20) botones |= 0;   // escalón: el motor sube solo
                            if (ahora - b.paso_t > 0.6f) botones |= IN_JUMP;          // trabado en el paso: saltar
                            if (ahora - b.paso_t > 1.5f) { b.n_ruta = 0; }             // no hay caso: replanear
                        }
                    } else if (ahora - b.ruta_t > 0.5f) {
                        // sin ruta útil: seguir la pared para destaparse
                        if (!b.explorando) { b.explorando = true; b.exp_yaw = e->v.v_angle.y; b.exp_mano = (b.numero & 1) ? 1 : -1; }
                        explorar(b, e, ahora, adelante, lado, botones);
                    }
                    // 30 s sin poder acercarse: junto a ti
                    if (ahora - b.seg_mejor_t > 30.0f) {
                        teletransportar(e, anf);
                        b.miga = -1; b.atasco_ini = 0; b.explorando = false; b.n_ruta = 0; b.seg_mejor_t = ahora; b.seg_mejor_d = 1e9f;
                        registro("teletransporta %s", nombre(e), 0);
                    }
                } else { b.atasco_ini = 0; b.n_ruta = 0; b.explorando = false; }
            }
        }
    }
    g_engfuncs.pfnRunPlayerMove(e, e->v.v_angle, adelante, lado, 0, botones, 0, (byte)msec);
}

// ---------- Ganchos ----------
// ---- Lugares válidos para objetos extra ----
static bool piso_mundo(const Vector &desde, float hasta, Vector &piso)
{
    TraceResult tr; TRACE_LINE(desde, desde - Vector(0, 0, hasta), ignore_monsters, nullptr, &tr);
    if (tr.flFraction >= 1.0f || tr.fStartSolid || tr.vecPlaneNormal.z < 0.7f) return false;
    if (tr.pHit && ENTINDEX(tr.pHit) != 0) return false;     // piso de una entidad (auto, caja...) no vale
    piso = tr.vecEndPos; return true;
}
static bool cabe_jugador(const Vector &piso, edict_t *ignorar)
{
    TraceResult tr; Vector c = piso + Vector(0, 0, 37);
    (*g_engfuncs.pfnTraceHull)(c, c, ignore_monsters, 1 /*humano*/, ignorar, &tr);
    return !tr.fStartSolid && !tr.fAllSolid;
}
static bool se_llega(const Vector &de, const Vector &a, edict_t *ignorar)
{
    TraceResult tr; Vector c1 = de + Vector(0, 0, 37), c2 = a + Vector(0, 0, 37);
    (*g_engfuncs.pfnTraceHull)(c1, c2, ignore_monsters, 1, ignorar, &tr);
    if (tr.flFraction < 1.0f || tr.fStartSolid) return false;
    for (int k = 1; k < 8; k++) {                               // piso continuo, sin huecos
        Vector m = de + (a - de) * (k / 8.0f), f;
        if (!piso_mundo(m + Vector(0, 0, 30), 80, f)) return false;
        if (fabs(f.z - de.z) > 40) return false;
    }
    return true;
}
static bool buscar_lugar(const Vector *anclas, int na, edict_t *ignorar, Vector &pos)
{
    for (int intento = 0; intento < 40; intento++) {
        Vector a = anclas[rand() % na];
        float r = ignorar ? 140.0f : 300.0f;
        Vector p = a + Vector((float)(rand() % (int)(2 * r + 1)) - r, (float)(rand() % (int)(2 * r + 1)) - r, 40);
        Vector f;
        if ((*g_engfuncs.pfnPointContents)(p) != CONTENTS_EMPTY) continue;
        if (!piso_mundo(p, 160, f) || fabs(f.z - a.z) > 40) continue;   // mismo nivel
        if (!cabe_jugador(f, ignorar) || !se_llega(a, f, ignorar)) continue;
        pos = f + Vector(0, 0, 4); return true;
    }
    return false;
}
static bool tiene_techo(const Vector &p)
{
    TraceResult tr; TRACE_LINE(p + Vector(0, 0, 40), p + Vector(0, 0, 400), ignore_monsters, nullptr, &tr);
    if (tr.flFraction >= 1.0f) return false;
    const char *tex = (*g_engfuncs.pfnTraceTexture)(tr.pHit ? tr.pHit : INDEXENT(0), p + Vector(0, 0, 40), p + Vector(0, 0, 400));
    return !(tex && !strncasecmp(tex, "sky", 3));
}
static float espacio(const Vector &p)
{
    float t = 0; static const Vector d[4] = { Vector(1, 0, 0), Vector(-1, 0, 0), Vector(0, 1, 0), Vector(0, -1, 0) };
    for (auto &v : d) { TraceResult tr; TRACE_LINE(p + Vector(0, 0, 40), p + Vector(0, 0, 40) + v * 1000, ignore_monsters, nullptr, &tr); t += tr.flFraction; }
    return t;
}
static bool lado_interior(const Vector &c, const Vector &normal, edict_t *puerta, Vector &lado)
{
    Vector la = c + normal * 90, lb = c - normal * 90, fa, fb;
    bool oka = piso_mundo(la + Vector(0, 0, 20), 200, fa) && cabe_jugador(fa, puerta);
    bool okb = piso_mundo(lb + Vector(0, 0, 20), 200, fb) && cabe_jugador(fb, puerta);
    bool ta = oka && tiene_techo(fa), tb = okb && tiene_techo(fb);
    if (ta && !tb) { lado = fa; return true; }
    if (tb && !ta) { lado = fb; return true; }
    if (ta && tb) { lado = espacio(fa) < espacio(fb) ? fa : fb; return true; }   // pasillo de hotel: el lado más chico
    return false;
}
static bool crear_objeto(string_t clase, const Vector &pos)
{
    edict_t *c = (*g_engfuncs.pfnCreateNamedEntity)(clase);
    if (FNullEnt(c)) return false;
    c->v.origin = pos; c->v.angles = Vector(0, (float)(rand() % 360), 0);
    (*gpGamedllFuncs->dllapi_table->pfnSpawn)(c);
    return true;
}

// ---- MODO PRUEBA (existe cof_prueba_halos.txt): un bot con morfina baja a 20 de vida para ver si se cura ----
static void prueba_bots()
{
    if (GetFileAttributesA("cof_prueba_halos.txt") == INVALID_FILE_ATTRIBUTES || !es_cooperativo()) return;
    static float t0 = -1, t_log; static char mapa[64]; static int paso;
    float ahora = gpGlobals->time;
    if (strcmp(mapa, STRING(gpGlobals->mapname))) { strncpy(mapa, STRING(gpGlobals->mapname), 63); t0 = ahora; paso = 0; }
    { char *hl = (char *)GetModuleHandleA("hl.dll"); char *gr = hl ? *(char **)(hl + 0x222ee4) : nullptr; if (gr && *(volatile char *)(gr + 0xa8)) { t0 = ahora; return; } }
    Bot *b = nullptr; for (int i = 0; i < 32; i++) if (bots[i].e && !bots[i].quitando_t) { b = &bots[i]; break; }
    bool tres = GetFileAttributesA("cof_prueba_bots3.txt") != INVALID_FILE_ATTRIBUTES;
    if (tres) {   // prueba extendida: 3 bots, solo se observa (equipos de arma, mapas, que no se cierre)
        int nb = 0; for (int i = 0; i < 32; i++) if (bots[i].e && !bots[i].quitando_t) nb++;
        if (paso == 0 && ahora - t0 > 8) { for (int k = nb; k < 3; k++) agregar_bot(0); paso = 1; registro("prueba: 3 bots%s"); }
        if (ahora - t_log > 10 || ahora < t_log) { t_log = ahora; char l[160]; snprintf(l, sizeof l, "prueba: mapa %s bots=%d", STRING(gpGlobals->mapname), nb); registro("%s", l, 0); }
        return;
    }
    if (paso == 0 && ahora - t0 > 8) { if (!b) agregar_bot(0); paso = 1; registro("prueba: bot agregado%s"); }
    else if (paso == 1 && b && ahora - t0 > 22 && VIDA(b->e) > 0) {
        dar_item(b->e, "weapon_syringe"); VIDA(b->e) = 20; paso = 2; t_log = ahora;
        registro("prueba: %s con jeringa y 20 de vida", nombre(b->e), (int)ARMAS(b->e));
    } else if (paso == 2 && b && ahora - t_log > 1) {
        t_log = ahora; char l[120]; snprintf(l, sizeof l, "prueba: %s vida=%d jeringa=%d mano=%s", nombre(b->e), (int)VIDA(b->e), (ARMAS(b->e) >> 8) & 1, b->e->v.weaponmodel ? STRING(b->e->v.weaponmodel) : "-");
        if (paso == 2 && ahora - t0 < 25) { char inv[300] = ""; for (int k = 0; k < 16; k++) { const char *c = casilla(b->e, k); if (*c) { char x[40]; snprintf(x, sizeof x, "%d:%s ", k, c); strncat(inv, x, sizeof inv - strlen(inv) - 1); } } registro("prueba: inventario %s", inv, 0); }
        registro("%s", l, 0); if (ahora - t0 > 75) { paso = 3; FILE *f = fopen("cof_prueba_estado.txt", "wb"); if (f) { fputs("fin\n", f); fclose(f); } }
    }
}

static void agregar_bot(int numero);
static void StartFrame()
{
    kick_pendiente();
    if ((*g_engfuncs.pfnCVarGetFloat)("cof_coop_bots") == 0) {   // bots apagados en Opciones > Avanzado: sacar los que haya, de a uno
        static float t; n_reponer = 0;
        if (gpGlobals->time < t || gpGlobals->time - t > 1.5f) { t = gpGlobals->time; for (int i = 0; i < 32; i++) if (bots[i].e && !bots[i].quitando_t) { SERVER_COMMAND((char *)"cof_kickbot\n"); break; } }
    }
    prueba_bots();
    { edict_t *anf; if (jugadores_reales(&anf)) { anotar_migas(anf); } }
    if (n_reponer && gpGlobals->time > reponer_t) {
        edict_t *anf; if (jugadores_reales(&anf) > 0) {
            for (int i = 0; i < n_reponer; i++) agregar_bot(reponer[i]);
            registro("bots repuestos %s%d", "", n_reponer); n_reponer = 0;
        } else reponer_t = gpGlobals->time + 1.0f;
    }
    // El servidor deja al anfitrión como "Unknown" (Steam falla con Proton): usar el nombre que guardó el lanzador
    static float nombre_t; static char guardado[64];
    if ((gpGlobals->time < nombre_t || gpGlobals->time - nombre_t > 3.0f)) {
        nombre_t = gpGlobals->time;
        if (!guardado[0]) {
            FILE *f = fopen("cryoffear/config.cfg", "r");
            if (f) { char l[256]; while (fgets(l, sizeof l, f)) if (!strncmp(l, "name ", 5)) { char *a = strchr(l, '"'), *b = a ? strchr(a + 1, '"') : nullptr; if (a && b) { *b = 0; strncpy(guardado, a + 1, 63); } } fclose(f); }
            if (!guardado[0] || !strcmp(guardado, "Unknown")) strcpy(guardado, "-");
        }
        edict_t *p = INDEXENT(1);
        if (guardado[0] != '-' && p && !p->free && !strcmp(nombre(p), "Unknown")) {
            (*g_engfuncs.pfnSetClientKeyValue)(1, (*g_engfuncs.pfnGetInfoKeyBuffer)(p), (char *)"name", guardado);
            registro("nombre del anfitrión -> %s", guardado, 0);
        }
    }
    // (munición al doble, halos y fuego amigo ahora son sus propios mods: cof_botin, cof_halos, cof_fuegoamigo)
    // (la estamina ahora es su propio mod: cof_estamina.dll)
    static int volcado;
    if (!volcado && gpGlobals->time > 30) {
        edict_t *p = INDEXENT(1);
        if (p && !p->free && nombre(p)[0]) {
            volcado = 1;
            FILE *f = fopen("cof_bots_volcado.txt", "w");
            if (f) {
                fprintf(f, "sizeof(entvars_t)=%d offsetof health=%d weapons=%d flags=%d netname=%d\n", (int)sizeof(entvars_t),
                        (int)offsetof(entvars_t, health), (int)offsetof(entvars_t, weapons), (int)offsetof(entvars_t, flags), (int)offsetof(entvars_t, netname));
                for (int j = 1; j <= 2; j++) {
                    edict_t *q = INDEXENT(j); unsigned char *b = (unsigned char *)&q->v;
                    fprintf(f, "== jugador %d %s\n", j, nombre(q));
                    for (int o = 0; o < 0x300; o += 4) {
                        float fv; int iv; memcpy(&fv, b + o, 4); memcpy(&iv, b + o, 4);
                        fprintf(f, "%03x i=%d f=%g\n", o, iv, fv);
                    }
                }
                fclose(f);
            }
        }
    }
    static float lista_t;
    if ((gpGlobals->time < lista_t || gpGlobals->time - lista_t > 10.0f)) {
        lista_t = gpGlobals->time;
        for (int i = 1; i <= gpGlobals->maxClients; i++) {
            edict_t *p = INDEXENT(i); if (!p || p->free || !nombre(p)[0]) continue;
            char ab[160]; nombres_armas(ARMAS(p), ab, sizeof ab);
            char t[300]; snprintf(t, sizeof t, "jugador %d %s vida=%d armas=[%s] arma_en_mano=%s modelo=%s", i, nombre(p), (int)VIDA(p), ab, STRING(p->v.viewmodel), STRING(p->v.weaponmodel));
            registro("%s", t, 0);
        }
    }
    for (int i = 0; i < 32; i++) {
        Bot &b = bots[i];
        if (!b.e) continue;
        bool fuera = b.quitando_t > 0 && (!nombre(b.e)[0] || (*g_engfuncs.pfnGetPlayerUserId)(b.e) <= 0 || gpGlobals->time - b.quitando_t > 3.0f);
        if (b.e->free || !b.e->pvPrivateData || fuera) { registro("salió bot %s%d", "", b.numero); b = Bot(); continue; }
        BANDERAS(b.e) |= FL_FAKECLIENT;   // el juego la borra al reaparecer
        if (!b.quitando_t) pensar(b);
    }
    RETURN_META(MRES_IGNORED);
}

static void crear_sala_al_cargar(edict_t *e);
static int Spawn_pre(edict_t *e)
{
    crear_sala_al_cargar(e);
    if (e && e->v.classname && !strcmp(STRING(e->v.classname), "worldspawn")) {
    }
    RETURN_META_VALUE(MRES_IGNORED, 0);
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

static void ServerActivate_Post(edict_t *, int, int)
{
    asegurar_sala();
    // mapa nuevo: el motor desconecta a los bots; se recuerdan sus números para volver a crearlos
    n_reponer = 0;
    for (int i = 0; i < 32; i++) if (bots[i].e) { if (n_reponer < 32) reponer[n_reponer++] = bots[i].numero; bots[i] = Bot(); }
    reponer_t = gpGlobals->time + 2.0f;
    mapa_listo = true;
    // el menú principal y los mapas de un jugador no admiten bots: olvidar los que había
    const char *mapa = STRING(gpGlobals->mapname);
    if (gpGlobals->maxClients < 2 || !strncmp(mapa, "c_game_menu", 11) || !strcmp(mapa, "c_unlockables")) n_reponer = 0;
    registro("mapa nuevo %s", STRING(gpGlobals->mapname), n_reponer);
    RETURN_META(MRES_IGNORED);
}

static DLL_FUNCTIONS funcs, funcs_post;

C_DLLEXPORT int GetEntityAPI2(DLL_FUNCTIONS *t, int *)
{
    memset(&funcs, 0, sizeof funcs);
    funcs.pfnStartFrame = StartFrame;
    funcs.pfnSpawn = Spawn_pre;
    memcpy(t, &funcs, sizeof funcs);
    return TRUE;
}
C_DLLEXPORT int GetEntityAPI2_Post(DLL_FUNCTIONS *t, int *)
{
    memset(&funcs_post, 0, sizeof funcs_post);
    funcs_post.pfnServerActivate = ServerActivate_Post;
    memcpy(t, &funcs_post, sizeof funcs_post);
    return TRUE;
}

// Mensajes a un jugador que ya no está (bot quitado en la sala): el juego guarda su puesto y al empezar
// la partida le manda mensajes -> "SZ_GetSpace: Tried to write to an uninitialized sizebuf_t" (cierre).
// Si el destino es un puesto de jugador sin cliente conectado, el mensaje entero se descarta.
static bool tragando;
static void mi_MessageBegin(int dest, int tipo, const float *origen, edict_t *ed)
{
    tragando = false;
    if ((dest == MSG_ONE || dest == MSG_ONE_UNRELIABLE) && ed) {
        int i = ENTINDEX(ed);
        if (i >= 1 && i <= gpGlobals->maxClients && (ed->free || (*g_engfuncs.pfnGetPlayerUserId)(ed) <= 0)) {
            tragando = true;
            static int avisos; if (avisos++ < 20) registro("mensaje %s%d a un puesto vacío descartado", "", tipo);
            RETURN_META(MRES_SUPERCEDE);
        }
    }
    RETURN_META(MRES_IGNORED);
}
#define TRAGAR1(nombre, tipo) static void mi_##nombre(tipo v) { if (tragando) RETURN_META(MRES_SUPERCEDE); RETURN_META(MRES_IGNORED); }
TRAGAR1(WriteByte, int) TRAGAR1(WriteChar, int) TRAGAR1(WriteShort, int) TRAGAR1(WriteLong, int)
TRAGAR1(WriteAngle, float) TRAGAR1(WriteCoord, float) TRAGAR1(WriteString, const char *) TRAGAR1(WriteEntity, int)
// Otras órdenes del motor que escriben directo al canal de un cliente (la escena inicial usa SetView en los 4 puestos)
static bool puesto_vacio(const edict_t *ed)
{
    if (!ed) return false; int i = ENTINDEX((edict_t *)ed);
    return i >= 1 && i <= gpGlobals->maxClients && (ed->free || (*g_engfuncs.pfnGetPlayerUserId)((edict_t *)ed) <= 0);
}
static void avisar_vacio(const char *que) { static int n; if (n++ < 30) registro("%s a un puesto vacío descartado", que, 0); }
static void mi_SetView(const edict_t *c, const edict_t *v) { if (puesto_vacio(c)) { avisar_vacio("SetView"); RETURN_META(MRES_SUPERCEDE); } RETURN_META(MRES_IGNORED); }
static void mi_ClientCommand(edict_t *e, char *fmt, ...) { if (puesto_vacio(e)) { avisar_vacio("ClientCommand"); RETURN_META(MRES_SUPERCEDE); } RETURN_META(MRES_IGNORED); }
static void mi_ClientPrintf(edict_t *e, PRINT_TYPE t, const char *m) { if (puesto_vacio(e)) { avisar_vacio("ClientPrintf"); RETURN_META(MRES_SUPERCEDE); } RETURN_META(MRES_IGNORED); }
static void mi_CrosshairAngle(const edict_t *e, float p, float y) { if (puesto_vacio(e)) RETURN_META(MRES_SUPERCEDE); RETURN_META(MRES_IGNORED); }
static void mi_FadeClientVolume(const edict_t *e, int a, int b, int c, int d) { if (puesto_vacio(e)) RETURN_META(MRES_SUPERCEDE); RETURN_META(MRES_IGNORED); }
static void mi_MessageEnd() { if (tragando) { tragando = false; RETURN_META(MRES_SUPERCEDE); } RETURN_META(MRES_IGNORED); }

#include "../../extras/nombres_hl.h"
static enginefuncs_t motor;
C_DLLEXPORT int GetEngineFunctions(enginefuncs_t *t, int *)
{
    memset(&motor, 0, sizeof motor);
    motor.pfnCmd_Argc = mi_Cmd_Argc; motor.pfnCmd_Argv = mi_Cmd_Argv; motor.pfnCmd_Args = mi_Cmd_Args;
    motor.pfnFunctionFromName = cof_FunctionFromName; motor.pfnNameForFunction = cof_NameForFunction;
    motor.pfnSetView = mi_SetView; motor.pfnClientCommand = mi_ClientCommand; motor.pfnClientPrintf = mi_ClientPrintf;
    motor.pfnCrosshairAngle = mi_CrosshairAngle; motor.pfnFadeClientVolume = mi_FadeClientVolume;
    motor.pfnMessageBegin = mi_MessageBegin; motor.pfnMessageEnd = mi_MessageEnd;
    motor.pfnWriteByte = mi_WriteByte; motor.pfnWriteChar = mi_WriteChar; motor.pfnWriteShort = mi_WriteShort; motor.pfnWriteLong = mi_WriteLong;
    motor.pfnWriteAngle = mi_WriteAngle; motor.pfnWriteCoord = mi_WriteCoord; motor.pfnWriteString = mi_WriteString; motor.pfnWriteEntity = mi_WriteEntity;
    memcpy(t, &motor, sizeof motor);
    return TRUE;
}

static META_FUNCTIONS gMetaFunctionTable = { nullptr, nullptr, GetEntityAPI2, GetEntityAPI2_Post, nullptr, nullptr, GetEngineFunctions, nullptr };

// Opciones de los bots en Opciones > Avanzado: se agregan al user.scr de la raíz del juego
// (sirve con o sin REUser Interface), en el idioma de config.cfg (cof_subtitlelanguage)
static void agregar_opciones()
{
    static const char *COD[8] = { "en", "en", "nl", "fr", "de", "no", "es", "sv" };
    int idioma = 1;
    if (FILE *c = fopen("cryoffear/config.cfg", "r")) {
        char l[256]; while (fgets(l, sizeof l, c)) if (!strncmp(l, "cof_subtitlelanguage", 20)) { const char *q = strchr(l, '"'); if (q) idioma = atoi(q + 1); }
        fclose(c);
    }
    if (idioma < 1 || idioma > 7) idioma = 1;
    char ruta[128]; snprintf(ruta, sizeof ruta, "cryoffear/addons/cof_bots/opciones/%s.txt", COD[idioma]);
    static char bloque[8192], scr[65536];
    FILE *f = fopen(ruta, "rb"); if (!f) { registro("opciones: falta %s", ruta, 0); return; }
    size_t nb = fread(bloque, 1, sizeof bloque - 1, f); fclose(f); bloque[nb] = 0;
    f = fopen("user.scr", "rb"); if (!f) { registro("opciones: no hay user.scr%s"); return; }
    size_t ns = fread(scr, 1, sizeof scr - 1, f); fclose(f); scr[ns] = 0;
    if (strstr(scr, "cof_bots_municion")) {   // las de bots ya están: agregar solo las del coop si faltan
        if (strstr(scr, "cof_coop_halos")) return;
        snprintf(ruta, sizeof ruta, "cryoffear/addons/cof_bots/opciones/coop_%s.txt", COD[idioma]);
        f = fopen(ruta, "rb"); if (!f) return;
        nb = fread(bloque, 1, sizeof bloque - 1, f); fclose(f); bloque[nb] = 0;
    } else {   // nada aún: bots + coop juntos
        snprintf(ruta, sizeof ruta, "cryoffear/addons/cof_bots/opciones/coop_%s.txt", COD[idioma]);
        if ((f = fopen(ruta, "rb"))) { nb += fread(bloque + nb, 1, sizeof bloque - 1 - nb, f); fclose(f); bloque[nb] = 0; }
    }
    char *fin = strrchr(scr, '}'); if (!fin) return;
    f = fopen("user.scr", "wb"); if (!f) return;
    fwrite(scr, 1, fin - scr, f); fwrite(bloque, 1, nb, f); fputs("}\r\n", f); fclose(f);
    registro("opciones de bots agregadas a user.scr (%s)", COD[idioma], 0);
}

C_DLLEXPORT int Meta_Query(char *, plugin_info_t **pinfo, mutil_funcs_t *mutil)
{
    *pinfo = &Plugin_info; gpMetaUtilFuncs = mutil; return TRUE;
}
C_DLLEXPORT int Meta_Attach(PLUG_LOADTIME, META_FUNCTIONS *tabla, meta_globals_t *mg, gamedll_funcs_t *gd)
{
    gpMetaGlobals = mg; gpGamedllFuncs = gd;
    memcpy(tabla, &gMetaFunctionTable, sizeof(META_FUNCTIONS));
    (*g_engfuncs.pfnCVarRegister)(&cv_municion); (*g_engfuncs.pfnCVarRegister)(&cv_jeringas);
    (*g_engfuncs.pfnCVarRegister)(&cv_armas);
    (*g_engfuncs.pfnCVarRegister)(&cv_c1); (*g_engfuncs.pfnCVarRegister)(&cv_c2); (*g_engfuncs.pfnCVarRegister)(&cv_c3); (*g_engfuncs.pfnCVarRegister)(&cv_c4);
    registro("variables de bots: %s", (*g_engfuncs.pfnCVarGetPointer)(n_mun) ? "registradas" : "NO registradas", 0);
    agregar_opciones();
    REG_SVR_COMMAND((char *)"cof_addbot", cmd_agregar);
    REG_SVR_COMMAND((char *)"cof_kickbot", cmd_quitar);
    srand((unsigned)GetTickCount());
    registro("complemento cargado%s");
    return TRUE;
}
C_DLLEXPORT int Meta_Detach(PLUG_LOADTIME, PL_UNLOAD_REASON) { return TRUE; }

extern "C" void WINAPI GiveFnptrsToDll(enginefuncs_t *pengfuncsFromEngine, globalvars_t *pGlobals)
{
    memcpy(&g_engfuncs, pengfuncsFromEngine, sizeof(enginefuncs_t));
    gpGlobals = pGlobals;
}
