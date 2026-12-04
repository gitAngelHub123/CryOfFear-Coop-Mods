#define ARCHIVO_REGISTRO "cof_botin.log"
#include "comun.h"
// © Angel — Better Loot para Cry of Fear: en el cooperativo, munición y jeringas al doble (en lugares a
// los que se llega caminando) y una munición + una jeringa detrás de cada puerta que da a un interior.
plugin_info_t Plugin_info = { META_INTERFACE_VERSION, "CoF Better Loot", "1.0", "2026-12-03", "Angel", "", "COFLOOT", PT_ANYTIME, PT_ANYTIME };
static bool mapa_listo;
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

// ---- El TMP es solo para donantes: en todos los mapas (cooperativo e historia) se cambia por el MP5, y su
// munición (ammo_tmp) por la del MP5. Se hace al nacer cada objeto, mientras el mapa carga (así el MP5 se precarga).
static int cambiados; static edict_t *creados[64]; static int n_creados;
static int Spawn_pre(edict_t *e)
{
    if (!e || !e->v.classname) RETURN_META_VALUE(MRES_IGNORED, 0);
    const char *c = STRING(e->v.classname), *nuevo = nullptr;
    // Armas de donantes (comprobadas: el juego las bloquea o las borra): TMP, MP5, FAMAS y libro con láser.
    // Se deja UNA en toda la historia y UNA en todo el cooperativo (la primera que aparezca, anotada en
    // cof_donantes.txt para que sea la misma siempre); las demás pasan a M16 normal.
    static const char *DON[] = { "weapon_tmp", "weapon_mp5", "weapon_famas", "weapon_booklaser", nullptr };
    bool es_don = false; for (int k = 0; DON[k]; k++) if (!strcmp(c, DON[k])) es_don = true;
    if (es_don) {
        static char mapa_ult[64]; static int n_en_mapa;
        const char *mapa = STRING(gpGlobals->mapname);
        if (strcmp(mapa, mapa_ult)) { strncpy(mapa_ult, mapa, 63); n_en_mapa = 0; }
        int este = n_en_mapa++;
        const char *modo = !strncmp(mapa, "c_", 2) ? "coop" : "historia";
        char guardado[96] = ""; bool hay = false;
        if (FILE *f = fopen("cof_donantes.txt", "rb")) { char l[128]; while (fgets(l, sizeof l, f)) if (!strncmp(l, modo, strlen(modo)) && l[strlen(modo)] == '=') { strncpy(guardado, l + strlen(modo) + 1, 95); guardado[strcspn(guardado, "\r\n")] = 0; hay = true; } fclose(f); }
        char yo[96]; snprintf(yo, sizeof yo, "%s %d", mapa, este);
        if (!hay) {   // la primera del modo: se queda y se anota
            if (FILE *f = fopen("cof_donantes.txt", "ab")) { fprintf(f, "%s=%s\n", modo, yo); fclose(f); }
            registro("se deja el arma de donante %s", c, 0); RETURN_META_VALUE(MRES_IGNORED, 0);
        }
        if (!strcmp(guardado, yo)) RETURN_META_VALUE(MRES_IGNORED, 0);   // es la que se deja
        nuevo = "weapon_m16";
    } else if (!strcmp(c, "ammo_tmp") || !strcmp(c, "ammo_mp5")) nuevo = "ammo_m16";
    if (!nuevo) RETURN_META_VALUE(MRES_IGNORED, 0);
    edict_t *n = (*g_engfuncs.pfnCreateNamedEntity)(MAKE_STRING_(nuevo));
    if (FNullEnt(n)) RETURN_META_VALUE(MRES_IGNORED, 0);
    n->v.origin = e->v.origin; n->v.angles = e->v.angles;
    EVF(n, targetname, string_t) = EVF(e, targetname, string_t); EVF(n, target, string_t) = EVF(e, target, string_t);   // corridos +4 en CoF
    EVF(n, spawnflags, int) = EVF(e, spawnflags, int);
    (*gpGamedllFuncs->dllapi_table->pfnSpawn)(n);
    (*g_engfuncs.pfnSetOrigin)(n, e->v.origin);
    cambiados++; if (n_creados < 64) creados[n_creados++] = n;
    registro(nuevo[0] == 'w' ? "arma de donante cambiada por M16 en %s" : "municion de donante cambiada por la de M16 en %s", STRING(gpGlobals->mapname), cambiados);
    RETURN_META_VALUE(MRES_SUPERCEDE, -1);   // -1: el motor borra el TMP original
}

static void StartFrame()
{
    { static float tc = -100; if (gpGlobals->time > 8 && (gpGlobals->time < tc || gpGlobals->time - tc > 20)) { tc = gpGlobals->time;
        // conteo de armas vivas por clase (para ver cuáles borra el juego = de donantes)
        static const char *C[] = { "weapon_glock", "weapon_vp70", "weapon_revolver", "weapon_shotgun", "weapon_m16", "weapon_g43", "weapon_p345", "weapon_rifle", "weapon_browning_wheelchair", "weapon_booklaser", "weapon_famas", "weapon_mp5", "weapon_tmp", nullptr };
        char l[600]; int p = snprintf(l, sizeof l, "vivas en %s:", STRING(gpGlobals->mapname));
        for (int k = 0; C[k]; k++) { int n = 0; for (int i = 1; i < gpGlobals->maxEntities; i++) { edict_t *m = INDEXENT(i); if (m && !m->free && m->v.classname && !strcmp(STRING(m->v.classname), C[k])) n++; }
            if (n) p += snprintf(l + p, sizeof l - p, " %s=%d", C[k] + 7, n); }
        registro("%s", l, 0); } }
    { static float tr = -100; if (n_creados && gpGlobals->time > 6 && (gpGlobals->time < tr || gpGlobals->time - tr > 20)) { tr = gpGlobals->time;
        for (int i = 0; i < n_creados; i++) { edict_t *n = creados[i]; char l[200];
            snprintf(l, sizeof l, "revisión MP5 %d: libre=%d clase=%s modelo=%s pos=%d,%d,%d efectos=%d", i, n->free, n->free ? "-" : STRING(n->v.classname), n->free || !n->v.model ? "-" : STRING(n->v.model), (int)n->v.origin.x, (int)n->v.origin.y, (int)n->v.origin.z, n->v.effects);
            registro("%s", l, 0); } } }
    // Al empezar un mapa cooperativo: duplicar cada caja de munición (una vez por mapa)
    static float dup_t = -1;
    if (dup_t >= 0 && gpGlobals->time > dup_t) {
        dup_t = -1;
        if (es_cooperativo()) {
            static edict_t *lista[1024]; static Vector anclas[2048]; int nl = 0, na = 0, n = 0, en_casas = 0;
            static string_t tipos_mun[32]; int nt = 0;
            for (int i = 1; i < gpGlobals->maxEntities; i++) {
                edict_t *m = INDEXENT(i);
                if (!m || m->free || !m->v.classname) continue;
                const char *c = STRING(m->v.classname);
                if (es_municion(m) && en_suelo(m) && nl < 1024) lista[nl++] = m;   // las morfinas ya no se duplican (eran demasiadas)
                if (es_municion(m) && nt < 32) { bool ya = false; for (int k = 0; k < nt; k++) if (!strcmp(STRING(tipos_mun[k]), c)) ya = true; if (!ya) tipos_mun[nt++] = m->v.classname; }
                Vector f;
                if (na < 2048 && (!strncmp(c, "ammo_", 5) || !strncmp(c, "weapon_", 7) || !strncmp(c, "item_", 5) ||
                                  !strncmp(c, "monster_", 8) || !strncmp(c, "info_player", 11)) && piso_mundo(m->v.origin + Vector(0, 0, 40), 300, f))
                    anclas[na++] = f;
            }
            // copias al azar, solo en lugares a los que se llega caminando
            for (int k = 0; k < nl; k++) {
                Vector pos;
                if (!buscar_lugar(anclas, na, nullptr, pos)) continue;   // sin lugar válido: no se crea
                if (crear_objeto(lista[k]->v.classname, pos)) n++;
            }
            // casas y habitaciones: una munición y una jeringa detrás de cada puerta que da a un interior
            static Vector hechas[256]; int nh = 0;
            for (int i = gpGlobals->maxClients + 1; i < gpGlobals->maxEntities && na > 0; i++) {
                edict_t *pu = INDEXENT(i);
                if (!pu || pu->free || !pu->v.classname || strncmp(STRING(pu->v.classname), "func_door", 9)) continue;
                Vector c = (pu->v.absmin + pu->v.absmax) * 0.5f, t = pu->v.absmax - pu->v.absmin;
                bool cerca = false; for (int k = 0; k < nh; k++) if ((hechas[k] - c).Length() < 240) cerca = true;
                if (cerca || nh >= 256) continue;
                Vector normal = t.x < t.y ? Vector(1, 0, 0) : Vector(0, 1, 0);
                Vector lado; if (!lado_interior(c, normal, pu, lado)) continue;
                hechas[nh++] = c;
                Vector cerca_puerta[1] = { lado }; Vector pos;
                if (nt && buscar_lugar(cerca_puerta, 1, pu, pos)) { crear_objeto(tipos_mun[rand() % nt], pos); en_casas++; }
            }
            registro("objetos extra: %s%d al azar", "", n);
            registro("objetos en casas: %s%d", "", en_casas);
        }
    }
    if (mapa_listo) { mapa_listo = false; dup_t = gpGlobals->time + 1.5f; }
    if (mapa_listo) { mapa_listo = false; dup_t = gpGlobals->time + 1.5f; }
    RETURN_META(MRES_IGNORED);
}
static void ServerActivate_Post(edict_t *, int, int) { mapa_listo = true; registro("mapa nuevo %s", STRING(gpGlobals->mapname), 0); RETURN_META(MRES_IGNORED); }
static DLL_FUNCTIONS funcs, funcs_post;
C_DLLEXPORT int GetEntityAPI2(DLL_FUNCTIONS *t, int *) { memset(&funcs, 0, sizeof funcs); funcs.pfnStartFrame = StartFrame; funcs.pfnSpawn = Spawn_pre; memcpy(t, &funcs, sizeof funcs); return TRUE; }
C_DLLEXPORT int GetEntityAPI2_Post(DLL_FUNCTIONS *t, int *) { memset(&funcs_post, 0, sizeof funcs_post); funcs_post.pfnServerActivate = ServerActivate_Post; memcpy(t, &funcs_post, sizeof funcs_post); return TRUE; }
static void al_cargar() { srand((unsigned)GetTickCount()); registro("cargado%s"); }
COF_METAMOD(GetEntityAPI2, GetEntityAPI2_Post)
