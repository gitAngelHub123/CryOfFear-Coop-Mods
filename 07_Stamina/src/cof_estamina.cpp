// © Angel — Better Stamina para Cry of Fear (complemento de Metamod, funciona solo)
// En el cooperativo la estamina se gasta 6 veces más lento: +200 % de duración y la mitad de rápido.
#include <extdll.h>
#include <meta_api.h>
#include <cstring>

meta_globals_t *gpMetaGlobals;
gamedll_funcs_t *gpGamedllFuncs;
mutil_funcs_t *gpMetaUtilFuncs;
enginefuncs_t g_engfuncs;
globalvars_t *gpGlobals;

plugin_info_t Plugin_info = {
    META_INTERFACE_VERSION, "CoF Better Stamina", "1.0", "2026-12-03", "Angel", "", "COFSTAMINA", PT_ANYTIME, PT_ANYTIME,
};

static bool es_cooperativo() { return gpGlobals->maxClients > 1 && strncmp(STRING(gpGlobals->mapname), "c_game_menu", 11); }

static bool activo_(const char *n) { cvar_t *c = (*g_engfuncs.pfnCVarGetPointer)(n); return !c || c->value != 0; }   // interruptor de Opciones > Avanzado (si no existe: encendido)
static void StartFrame()
{
    if (es_cooperativo() && activo_("cof_coop_estamina")) {
        static float previa[33];
        for (int i = 1; i <= gpGlobals->maxClients && i < 33; i++) {
            edict_t *p = INDEXENT(i);
            if (!p || p->free || !p->pvPrivateData) { previa[i] = -1; continue; }
            float *est = (float *)((char *)p->pvPrivateData + 0x21f0);   // CBasePlayer: estamina (float)
            float v = *est;
            if (v < 0 || v > 1000) { previa[i] = -1; continue; }         // no parece estamina: no tocar
            if (previa[i] >= 0 && v < previa[i] && previa[i] - v < 30) v = previa[i] - (previa[i] - v) / 6.0f;
            *est = v; previa[i] = v;
        }
    }
    RETURN_META(MRES_IGNORED);
}

static DLL_FUNCTIONS funcs;
C_DLLEXPORT int GetEntityAPI2(DLL_FUNCTIONS *t, int *)
{
    memset(&funcs, 0, sizeof funcs); funcs.pfnStartFrame = StartFrame;
    memcpy(t, &funcs, sizeof funcs); return TRUE;
}
#include "nombres_hl.h"
static META_FUNCTIONS tabla_meta = { nullptr, nullptr, GetEntityAPI2, nullptr, nullptr, nullptr, cof_GetEngineFunctions, nullptr };
C_DLLEXPORT int Meta_Query(char *, plugin_info_t **pinfo, mutil_funcs_t *mutil) { *pinfo = &Plugin_info; gpMetaUtilFuncs = mutil; return TRUE; }
C_DLLEXPORT int Meta_Attach(PLUG_LOADTIME, META_FUNCTIONS *t, meta_globals_t *mg, gamedll_funcs_t *gd)
{
    gpMetaGlobals = mg; gpGamedllFuncs = gd; memcpy(t, &tabla_meta, sizeof(META_FUNCTIONS)); return TRUE;
}
C_DLLEXPORT int Meta_Detach(PLUG_LOADTIME, PL_UNLOAD_REASON) { return TRUE; }
extern "C" void WINAPI GiveFnptrsToDll(enginefuncs_t *e, globalvars_t *g) { memcpy(&g_engfuncs, e, sizeof(enginefuncs_t)); gpGlobals = g; }
