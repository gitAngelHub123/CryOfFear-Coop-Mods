// © Angel — Base común de los complementos de Metamod para Cry of Fear (un archivo por programa)
#pragma once
#include <extdll.h>
#include <meta_api.h>
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <cstddef>
#include <cstdlib>

#ifndef TRACE_LINE
#define TRACE_LINE (*g_engfuncs.pfnTraceLine)
#endif
static inline string_t MAKE_STRING_(const char *s) { return (string_t)((*g_engfuncs.pfnAllocString)(s)); }

// El motor de Cry of Fear agregó 4 bytes en entvars_t después de light_level (confirmado con volcado de memoria)
#define EVF(ent, campo, tipo) (*(tipo *)((char *)&(ent)->v + offsetof(entvars_t, campo) + 4))
#define VIDA(ent)     EVF(ent, health, float)
#define BANDERAS(ent) EVF(ent, flags, int)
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

static FILE *bit;
static void registro(const char *fmt, const char *a = "", int n = 0)
{
    if (!bit) bit = fopen(ARCHIVO_REGISTRO, "a");
    if (bit) { fprintf(bit, fmt, a, n); fputc('\n', bit); fflush(bit); }
}

static bool es_cooperativo() { return gpGlobals->maxClients > 1 && strncmp(STRING(gpGlobals->mapname), "c_game_menu", 11); }
static bool es_municion(edict_t *m) { return !strncmp(STRING(m->v.classname), "ammo_", 5); }
static bool es_jeringa(edict_t *m) { return !strcmp(STRING(m->v.classname), "weapon_syringe"); }
static const char *ARMAS_FUEGO[] = { "weapon_m16", "weapon_tmp", "weapon_shotgun", "weapon_g43", "weapon_rifle", "weapon_vp70", "weapon_glock", "weapon_revolver", "weapon_p345", nullptr };
static bool es_arma_fuego_clase(const char *c) { for (int i = 0; ARMAS_FUEGO[i]; i++) if (!strcmp(c, ARMAS_FUEGO[i])) return true; return false; }
static bool en_suelo(edict_t *m) { return !m->free && !(m->v.effects & EF_NODRAW) && FNullEnt(DUENO(m)) && m->v.model; }
static const char *nombre(edict_t *p)   // Cry of Fear no llena netname: el nombre está en la información del cliente
{
    const char *n = (*g_engfuncs.pfnInfoKeyValue)((*g_engfuncs.pfnGetInfoKeyBuffer)(p), (char *)"name");
    return n ? n : "";
}
static bool en_mano(edict_t *e, const char *parte) { return e->v.weaponmodel && strstr(STRING(e->v.weaponmodel), parte); }
static bool mano_fuego(edict_t *e)
{
    static const char *v[] = { "m16", "tmp", "shotgun", "g43", "rifle", "vp70", "glock", "revolver", "p345", nullptr };
    for (int i = 0; v[i]; i++) if (en_mano(e, v[i])) return true;
    return false;
}
static bool es_jugador(edict_t *p) { return p && !p->free && (BANDERAS(p) & FL_CLIENT); }

// ---- Arranque estándar de Metamod: cada programa define Plugin_info, los ganchos y al_cargar() ----
static void al_cargar();
#include "nombres_hl.h"
#define COF_METAMOD(GET_API, GET_API_POST)                                                                   \
    static META_FUNCTIONS tabla_meta = { nullptr, nullptr, GET_API, GET_API_POST, nullptr, nullptr, cof_GetEngineFunctions, nullptr }; \
    C_DLLEXPORT int Meta_Query(char *, plugin_info_t **pinfo, mutil_funcs_t *mutil) { *pinfo = &Plugin_info; gpMetaUtilFuncs = mutil; return TRUE; } \
    C_DLLEXPORT int Meta_Attach(PLUG_LOADTIME, META_FUNCTIONS *t, meta_globals_t *mg, gamedll_funcs_t *gd) \
    { gpMetaGlobals = mg; gpGamedllFuncs = gd; memcpy(t, &tabla_meta, sizeof(META_FUNCTIONS)); al_cargar(); return TRUE; } \
    C_DLLEXPORT int Meta_Detach(PLUG_LOADTIME, PL_UNLOAD_REASON) { return TRUE; }                          \
    extern "C" void WINAPI GiveFnptrsToDll(enginefuncs_t *e, globalvars_t *g) { memcpy(&g_engfuncs, e, sizeof(enginefuncs_t)); gpGlobals = g; }
