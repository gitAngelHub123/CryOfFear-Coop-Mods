#define ARCHIVO_REGISTRO "cof_halos.log"
#include "comun.h"
// © Angel — Halos para Cry of Fear: una luz suave sobre la munición, jeringas, armas y objetos del suelo.
plugin_info_t Plugin_info = { META_INTERFACE_VERSION, "CoF Item Glow", "1.0", "2026-12-03", "Angel", "", "COFGLOW", PT_ANYTIME, PT_ANYTIME };
static edict_t *anfitrion() { for (int i = 1; i <= gpGlobals->maxClients; i++) { edict_t *p = INDEXENT(i); if (es_jugador(p) && !(BANDERAS(p) & FL_FAKECLIENT)) return p; } return nullptr; }
// ---- Destellos rojos sobre munición y jeringas del suelo (visibles de lejos) ----
static edict_t *dest_obj[256], *dest_spr[256]; static int n_dest; static bool glow_ok;
static void marcar_objeto(edict_t *m)
{
    // La luz ya no es un sprite del juego (su renderizador no la dibujaba en todos los mapas):
    // solo se anota el objeto y la dibuja la capa gráfica (opengl32.dll) con CofHalos().
    for (int i = 0; i < n_dest; i++) if (dest_obj[i] == m) return;
    if (n_dest >= 256) return;
    dest_obj[n_dest] = m; dest_spr[n_dest] = nullptr; n_dest++;
}
// ---- Para la capa: vista del anfitrión + luces visibles (se calcula en StartFrame) ----
static float cache[15 + 4 * 96]; static int n_cache; static volatile LONG cache_lista;
static void calcular_vista(edict_t *anf)
{
    float t[15 + 4 * 96]; int n = 0;
    Vector ojo = anf->v.origin + OJOS(anf);
    (*g_engfuncs.pfnMakeVectors)(anf->v.v_angle);
    Vector f = gpGlobals->v_forward, r = gpGlobals->v_right, u = gpGlobals->v_up;
    Vector vo = OJOS(anf);
    float base[15] = { ojo.x, ojo.y, ojo.z, f.x, f.y, f.z, r.x, r.y, r.z, u.x, u.y, u.z, vo.x, vo.y, vo.z };
    memcpy(t, base, sizeof base);
    int lejos = 0, atras = 0, tapado = 0; char quien[64] = "";
    // escenas e introducción: sin arma en la mano o congelado -> sin luces
    bool escena = !anf->v.viewmodel || !STRING(anf->v.viewmodel)[0] || (BANDERAS(anf) & FL_FROZEN);
    for (int i = 0; i < n_dest && n < 96 && !escena; i++) {
        edict_t *m = dest_obj[i]; if (!m || m->free) continue;
        Vector p = m->v.origin + Vector(0, 0, m->v.maxs.z * 0.5f + 4);
        Vector d = p - ojo; float dist = d.Length();
        if (dist > 790) { lejos++; continue; }   // 20 m
        if (DotProduct(d, f) < 8) { atras++; continue; }
        // ¿se ve? línea directa desde los ojos: vale solo si llega al objeto (o a 6 u de él); paredes y objetos lo tapan
        TraceResult tr; bool ve_algo = false;
        for (int k = 0; k < 2 && !ve_algo; k++) {
            TRACE_LINE(ojo, p + Vector(0, 0, k * 6.0f), dont_ignore_monsters, anf, &tr);
            if (tr.pHit == m || tr.flFraction >= 1.0f - 6.0f / (dist > 6 ? dist : 6)) ve_algo = true;
        }
        if (!ve_algo) {                                                   // tapado por una pared
            tapado++; if (!quien[0]) snprintf(quien, sizeof quien, "%s a %.2f", tr.pHit ? STRING(tr.pHit->v.classname) : "?", tr.flFraction);
            continue;
        }
        t[15 + n * 4] = p.x; t[16 + n * 4] = p.y; t[17 + n * 4] = p.z; t[18 + n * 4] = dist; n++;
    }
    memcpy(cache, t, sizeof(float) * (15 + 4 * n)); n_cache = n; cache_lista = 1;
    static float tl; if (gpGlobals->time < tl || gpGlobals->time - tl > 4) { tl = gpGlobals->time; char l[200];
        snprintf(l, sizeof l, "vista: %d objetos, %d visibles, %d lejos, %d atras, %d tapados (ej. %s)", n_dest, n, lejos, atras, tapado, quien); registro("%s", l, 0); }
}
extern "C" __declspec(dllexport) int CofHalos(float *salida, int max)
{
    if (!cache_lista) return -1;
    int n = n_cache < max ? n_cache : max;
    memcpy(salida, cache, sizeof(float) * (15 + 4 * n));
    return n;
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


// ---- MODO PRUEBA (solo si existe cof_prueba_halos.txt en la carpeta del juego): lleva al anfitrión frente a
// cada objeto con luz y lo hace mirarlo; la capa saca una captura (cof_foto_N.bmp). Luego pasa al mapa 2.
static void prueba(edict_t *anf)
{
    static float t; static int foto, en_mapa, mapa_n; static char mapa_ant[64];
    if (GetFileAttributesA("cof_prueba_halos.txt") == INVALID_FILE_ATTRIBUTES || GetFileAttributesA("cof_prueba_bots.txt") != INVALID_FILE_ATTRIBUTES || GetFileAttributesA("cof_galeria.txt") != INVALID_FILE_ATTRIBUTES) return;
    float ahora = gpGlobals->time;
    if (strcmp(mapa_ant, STRING(gpGlobals->mapname))) { strncpy(mapa_ant, STRING(gpGlobals->mapname), 63); en_mapa = 0; mapa_n++; t = ahora + 6; }
    { char *hl = (char *)GetModuleHandleA("hl.dll"); char *gr = hl ? *(char **)(hl + 0x222ee4) : nullptr;
      if (gr && *(volatile char *)(gr + 0xa8)) { t = ahora + 8; return; } }   // sala de espera: esperar a que empiece
    if (ahora < t) return;
    t = ahora + 4;
    if (en_mapa >= (GetFileAttributesA("cof_prueba_clase.txt") != INVALID_FILE_ATTRIBUTES ? n_dest : 4) || en_mapa >= n_dest) {
        if (mapa_n == 1) { (*g_engfuncs.pfnServerCommand)((char *)"changelevel c_cof_village2\n"); t = ahora + 30; registro("prueba: paso al mapa 2%s"); }
        else { FILE *f = fopen("cof_prueba_estado.txt", "wb"); if (f) { fprintf(f, "fin\n"); fclose(f); } t = ahora + 9999; }
        return;
    }
    edict_t *m = dest_obj[en_mapa++]; if (!m || m->free) return;
    { char solo[64] = ""; FILE *fc = fopen("cof_prueba_clase.txt", "rb"); if (fc) { fgets(solo, sizeof solo, fc); fclose(fc); solo[strcspn(solo, "\r\n")] = 0; }
      if (solo[0] && strcmp(STRING(m->v.classname), solo)) { t = ahora; return; } }   // modo prueba: solo esa clase
    Vector obj = m->v.origin + Vector(0, 0, 8);
    for (int k = 0; k < 8; k++) {   // buscar un lugar libre a ~140 u del objeto que lo vea
        float a = k * 0.785398f; Vector pie = m->v.origin + Vector(cosf(a) * 140, sinf(a) * 140, 36);
        TraceResult tr; (*g_engfuncs.pfnTraceHull)(pie, pie, ignore_monsters, 1, anf, &tr);
        if (tr.fStartSolid || tr.fAllSolid) continue;
        Vector ojo = pie + Vector(0, 0, 28);
        TRACE_LINE(ojo, obj, ignore_monsters, anf, &tr); if (tr.flFraction < 0.9f && tr.pHit != m) continue;
        (*g_engfuncs.pfnSetOrigin)(anf, pie); anf->v.velocity = Vector(0, 0, 0);
        float ang[3]; (*g_engfuncs.pfnVecToAngles)(obj - ojo, ang);
        anf->v.angles = Vector(-ang[0], ang[1], 0); anf->v.v_angle = anf->v.angles; anf->v.fixangle = 1;   // fixangle copia 'angles' a la vista
        foto++;
        FILE *f = fopen("cof_prueba_estado.txt", "wb"); if (f) { fprintf(f, "foto %d %s %s\n", foto, STRING(gpGlobals->mapname), STRING(m->v.classname)); fclose(f); }
        char l[160]; snprintf(l, sizeof l, "prueba: foto %d de %s en %s", foto, STRING(m->v.classname), STRING(gpGlobals->mapname)); registro("%s", l, 0);
        return;
    }
    registro("prueba: sin lugar para mirar %s", STRING(m->v.classname), 0);
}

// ---- GALERÍA (existe cof_galeria.txt: una línea por modelo): pone cada modelo de arma frente a la cámara
// del anfitrión, girando, y pide una captura (cof_foto_N.bmp). Los modelos se precargan al cargar el mapa.
static char gal_mod[64][96]; static int n_gal;
static void galeria_precargar()
{
    n_gal = 0; FILE *f = fopen("cof_galeria.txt", "rb"); if (!f) return;
    char l[128]; while (fgets(l, sizeof l, f) && n_gal < 64) { l[strcspn(l, "\r\n")] = 0; if (!*l) continue; strncpy(gal_mod[n_gal], l, 95); (*g_engfuncs.pfnPrecacheModel)(gal_mod[n_gal]); n_gal++; }
    fclose(f); registro("galeria: %d modelos precargados", "", n_gal);
}
static void galeria(edict_t *anf)
{
    static float t; static int k = -1; static edict_t *mod; static char mapa_ant[64];
    if (!n_gal) return;
    float ahora = gpGlobals->time;
    if (strcmp(mapa_ant, STRING(gpGlobals->mapname))) { strncpy(mapa_ant, STRING(gpGlobals->mapname), 63); t = ahora + 10; k = -1; }
    { char *hl = (char *)GetModuleHandleA("hl.dll"); char *gr = hl ? *(char **)(hl + 0x222ee4) : nullptr; if (gr && *(volatile char *)(gr + 0xa8)) { t = ahora + 10; return; } }
    if (!mod || mod->free) { mod = (*g_engfuncs.pfnCreateEntity)(); if (FNullEnt(mod)) return; mod->v.movetype = MOVETYPE_NONE; mod->v.solid = SOLID_NOT; }
    // delante de los ojos, a la altura de la vista, con luz propia
    (*g_engfuncs.pfnMakeVectors)(anf->v.v_angle);
    Vector pos = anf->v.origin + OJOS(anf) + gpGlobals->v_forward * 34;
    (*g_engfuncs.pfnSetOrigin)(mod, pos); mod->v.angles.y = anf->v.v_angle.y + 90 + (ahora - t) * 40; mod->v.effects = EF_BRIGHTLIGHT;
    anf->v.velocity = Vector(0, 0, 0); anf->v.effects |= EF_DIMLIGHT;   // linterna encendida
    if (ahora < t) return;
    t = ahora + 3.5f;
    if (++k >= n_gal) { FILE *f = fopen("cof_prueba_estado.txt", "wb"); if (f) { fputs("fin\n", f); fclose(f); } n_gal = 0; return; }
    (*g_engfuncs.pfnSetModel)(mod, gal_mod[k]);
    FILE *f = fopen("cof_prueba_estado.txt", "wb"); if (f) { fprintf(f, "foto %d %s\n", k + 1, gal_mod[k]); fclose(f); }
    registro("galeria: foto %s", gal_mod[k], k + 1);
}

static bool activo_(const char *n) { cvar_t *c = (*g_engfuncs.pfnCVarGetPointer)(n); return !c || c->value != 0; }   // interruptor de Opciones > Avanzado (si no existe: encendido)
static void StartFrame()
{
    if (!activo_("cof_coop_halos")) RETURN_META(MRES_IGNORED);
    // Brillo suave en munición y jeringas tiradas (cada 2 s, para incluir lo que cae al suelo)
    static float brillo_t;
    if ((gpGlobals->time < brillo_t || gpGlobals->time - brillo_t > 0.5f)) {
        brillo_t = gpGlobals->time;
        limpiar_destellos(false);
        for (int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities; i++) {
            edict_t *m = INDEXENT(i);
            if (!m || m->free || !m->v.classname || !(es_municion(m) || es_jeringa(m) || es_arma_fuego_clase(STRING(m->v.classname)) || !strncmp(STRING(m->v.classname), "item_", 5))) continue;
            if (!en_suelo(m)) continue;
            if (RMODE(m) == 5) { RMODE(m) = 0; RAMT(m) = 0; }
            marcar_objeto(m);
        }
    }
    // diagnóstico: objetos con modelo cerca del anfitrión que NO tienen halo (para hallar su tipo)
    { static float diag_h; edict_t *anf;
      if ((gpGlobals->time < diag_h || gpGlobals->time - diag_h > 3.0f) && (anf = anfitrion())) {
        diag_h = gpGlobals->time;
        for (int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities; i++) {
            edict_t *m = INDEXENT(i);
            if (!m || m->free || !m->v.classname || !m->v.model || !STRING(m->v.model)[0]) continue;
            if ((m->v.origin - anf->v.origin).Length() > 200 || (m->v.effects & EF_NODRAW)) continue;   // lo guardado en un inventario no cuenta
            const char *c = STRING(m->v.classname);
            if (!strncmp(c, "func_", 5) || !strncmp(c, "env_", 4) || !strcmp(c, "camera_model") || !strcmp(c, "cof_mdlcutscene") || !strncmp(c, "trigger", 7) || !strcmp(c, "player") || !strncmp(c, "info_", 5)) continue;
            int tiene = -1; for (int j = 0; j < n_dest; j++) if (dest_obj[j] == m) tiene = j;
            if (tiene >= 0) {   // tiene halo: ¿por qué no se vería?
                edict_t *g = dest_spr[tiene]; char t[300];
                snprintf(t, sizeof t, "con halo cerca: %s obj=%d,%d,%d min=%d max=%d halo=%d,%d,%d libre=%d modo=%d amt=%d imagen=%d", c,
                         (int)m->v.origin.x, (int)m->v.origin.y, (int)m->v.origin.z, (int)m->v.mins.z, (int)m->v.maxs.z,
                         g ? (int)g->v.origin.x : 0, g ? (int)g->v.origin.y : 0, g ? (int)g->v.origin.z : 0, g ? (int)g->free : -1, g ? RMODE(g) : -1, g ? (int)RAMT(g) : -1, g ? g->v.modelindex : -1);
                registro("%s", t, 0);
                continue;
            }
            char t[260]; snprintf(t, sizeof t, "sin halo cerca: %s modelo=%s dueno=%d efectos=%d", c, STRING(m->v.model), DUENO(m) ? (int)ENTINDEX(DUENO(m)) : 0, m->v.effects);
            registro("%s", t, 0);
        }
      }
    }
    { edict_t *anf = es_cooperativo() ? anfitrion() : nullptr; if (anf && VIDA(anf) > 0) { prueba(anf); galeria(anf); calcular_vista(anf); } else cache_lista = 0; }
    RETURN_META(MRES_IGNORED);
}
// Precargar la imagen al cargar CADA mapa: con el primer objeto que nace en un mapa nuevo (al pasar de mapa
// el juego puede no volver a crear 'worldspawn' por este camino y la luz quedaba sin imagen = invisible)
static char mapa_hecho[64];
static int Spawn_pre(edict_t *e)
{
    const char *mapa = STRING(gpGlobals->mapname);
    if (strcmp(mapa, mapa_hecho)) {
        strncpy(mapa_hecho, mapa, 63);
        int i = (*g_engfuncs.pfnPrecacheModel)((char *)"sprites/glow01.spr"); glow_ok = true; n_dest = 0;
        registro("mapa %s: imagen de la luz precargada", mapa, i);
        galeria_precargar();
    }
    RETURN_META_VALUE(MRES_IGNORED, 0);
}
static DLL_FUNCTIONS funcs;
C_DLLEXPORT int GetEntityAPI2(DLL_FUNCTIONS *t, int *) { memset(&funcs, 0, sizeof funcs); funcs.pfnStartFrame = StartFrame; funcs.pfnSpawn = Spawn_pre; memcpy(t, &funcs, sizeof funcs); return TRUE; }
static void al_cargar() { registro("cargado%s"); }
COF_METAMOD(GetEntityAPI2, nullptr)
