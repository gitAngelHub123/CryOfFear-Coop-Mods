#define ARCHIVO_REGISTRO "cof_fuegoamigo.log"
#include "comun.h"
// © Angel — Friendly Fire para Cry of Fear: en el cooperativo tus disparos siempre dañan a tus compañeros
// (jugadores y bots). Si el juego no les baja la vida, la baja este complemento (mínimo 1: no los derriba).
plugin_info_t Plugin_info = { META_INTERFACE_VERSION, "CoF Friendly Fire", "1.0", "2026-12-03", "Angel", "", "COFFF", PT_ANYTIME, PT_ANYTIME };
// ---- Fuego amigo: un registro por cada jugador que dispara ----
// Con bots el juego ya hace el daño. Entre dos PERSONAS el juego lo bloquea (vida queda igual): ahí lo aplica el plugin.
#define DANO_HUMANO 12.0f
struct Tiro { edict_t *blanco; float vida, t, ult; };
static Tiro tiros[33];
static void revisar_fuego_amigo(edict_t *anf, int i)
{
    Tiro &z = tiros[i]; float ahora = gpGlobals->time;
    if (ahora < z.ult || ahora < z.t) z = Tiro();   // mapa nuevo: el reloj vuelve a cero
    if (z.blanco && ahora - z.t > 0.5f) {           // esperar al daño propio del juego (si no, contaba doble)
        edict_t *v = z.blanco; z.blanco = nullptr;
        if (!v->free && VIDA(v) > 0) {
            if (VIDA(v) < z.vida) registro("fuego amigo: dano del juego a %s (vida %d)", nombre(v), (int)VIDA(v));
            else if (!(BANDERAS(v) & FL_FAKECLIENT)) {   // persona y el juego no la dañó -> la daña el plugin
                float n = VIDA(v) - DANO_HUMANO; if (n < 1) n = 1;   // no la mata de golpe: queda en 1 (el juego decide los derribos)
                VIDA(v) = n; v->v.dmg_take += DANO_HUMANO; v->v.dmg_inflictor = anf;   // destello rojo de daño en su pantalla
                { char t[160]; snprintf(t, sizeof t, "fuego amigo: %s dana a %s", nombre(anf), nombre(v)); registro("%s (vida %d)", t, (int)n); }
            }
        }
    }
    if (!(BOTON(anf) & IN_ATTACK) || ahora - z.ult < 0.25f || !mano_fuego(anf) || z.blanco) return;
    (*g_engfuncs.pfnMakeVectors)(anf->v.v_angle + anf->v.punchangle);   // mira como la calcula el juego
    Vector o = anf->v.origin + OJOS(anf);
    TraceResult tr; TRACE_LINE(o, o + gpGlobals->v_forward * 4096, dont_ignore_monsters, anf, &tr);
    if (tr.pHit && es_jugador(tr.pHit) && tr.pHit != anf && VIDA(tr.pHit) > 0) {
        z.blanco = tr.pHit; z.vida = VIDA(tr.pHit); z.t = z.ult = ahora;
        { char t[160]; snprintf(t, sizeof t, "disparo de %s: le da a %s", nombre(anf), nombre(tr.pHit)); registro("%s", t, 0); }
    }
}

static bool activo_(const char *n) { cvar_t *c = (*g_engfuncs.pfnCVarGetPointer)(n); return !c || c->value != 0; }   // interruptor de Opciones > Avanzado (si no existe: encendido)
static void StartFrame()
{
    static bool lo_puse;
    if (es_cooperativo() && !activo_("cof_coop_fuegoamigo")) {   // apagado: devolver el fuego amigo del juego
        if (lo_puse) { (*g_engfuncs.pfnCVarSetFloat)("mp_friendlyfire", 0); lo_puse = false; }
        RETURN_META(MRES_IGNORED);
    }
    if (es_cooperativo()) { lo_puse = true;
        if ((*g_engfuncs.pfnCVarGetFloat)("mp_friendlyfire") == 0) (*g_engfuncs.pfnCVarSetFloat)("mp_friendlyfire", 1);
        for (int i = 1; i <= gpGlobals->maxClients; i++) {
            edict_t *p = INDEXENT(i);
            if (!es_jugador(p) || VIDA(p) <= 0) continue;
            if (DANIABLE(p) == 0) DANIABLE(p) = 2;   // algunos mapas/escenas los dejan invulnerables
            if (!(BANDERAS(p) & FL_FAKECLIENT)) revisar_fuego_amigo(p, i);   // cada jugador real que dispara
        }
    }
    RETURN_META(MRES_IGNORED);
}
static DLL_FUNCTIONS funcs;
C_DLLEXPORT int GetEntityAPI2(DLL_FUNCTIONS *t, int *) { memset(&funcs, 0, sizeof funcs); funcs.pfnStartFrame = StartFrame; memcpy(t, &funcs, sizeof funcs); return TRUE; }
static void al_cargar() { registro("cargado%s"); }
COF_METAMOD(GetEntityAPI2, nullptr)
