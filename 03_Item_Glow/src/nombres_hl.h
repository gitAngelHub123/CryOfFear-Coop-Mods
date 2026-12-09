// © Angel — compartido por los plugins de Cry of Fear
#pragma once
#include <windows.h>
#include <cstdlib>
#include <cstring>
// ---- Partidas guardadas con Metamod (modo historia) ----
// El motor busca las funciones de los objetos (think/touch/use) por NOMBRE en la DLL que cargó,
// que es metamod.dll y no hl.dll: al cargar una partida los enemigos y objetos quedan sin lógica
// (no mueren, no atacan, no se recogen). Se resuelven los nombres directamente en hl.dll.
static HMODULE hl_mod() { static HMODULE h; if (!h) h = GetModuleHandleA("hl.dll"); return h; }
// El motor guarda los nombres cortos "Funcion@Clase"; hl.dll exporta "?Funcion@Clase@@QAE...".
// Tabla de pares (nombre corto, dirección) armada una vez desde las exportaciones de hl.dll.
struct CofNombre { char corto[96]; uint32 dir; };
static CofNombre *cof_tabla; static int cof_n;
static void cof_armar_tabla()
{
    if (cof_tabla) return;
    HMODULE h = hl_mod(); if (!h) return;
    BYTE *b = (BYTE *)h; IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_DATA_DIRECTORY dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!dd.VirtualAddress) return;
    IMAGE_EXPORT_DIRECTORY *ex = (IMAGE_EXPORT_DIRECTORY *)(b + dd.VirtualAddress);
    DWORD *fun = (DWORD *)(b + ex->AddressOfFunctions), *nom = (DWORD *)(b + ex->AddressOfNames);
    WORD *ord = (WORD *)(b + ex->AddressOfNameOrdinals);
    cof_tabla = (CofNombre *)calloc(ex->NumberOfNames + 1, sizeof(CofNombre));
    for (DWORD i = 0; i < ex->NumberOfNames; i++) {
        const char *m = (const char *)(b + nom[i]);
        const char *ini = m[0] == '?' ? m + 1 : m, *fin = strstr(ini, "@@");
        size_t largo = fin ? (size_t)(fin - ini) : strlen(ini); if (largo >= sizeof cof_tabla[0].corto) continue;
        memcpy(cof_tabla[cof_n].corto, ini, largo); cof_tabla[cof_n].corto[largo] = 0;
        cof_tabla[cof_n].dir = (uint32)(size_t)(b + fun[ord[i]]); cof_n++;
    }
}
static uint32 cof_FunctionFromName(const char *n)
{
    cof_armar_tabla();
    if (n) for (int i = 0; i < cof_n; i++) if (!strcmp(cof_tabla[i].corto, n)) RETURN_META_VALUE(MRES_SUPERCEDE, cof_tabla[i].dir);
    RETURN_META_VALUE(MRES_IGNORED, 0);
}
static const char *cof_NameForFunction(uint32 f)
{
    cof_armar_tabla();
    if (f) for (int i = 0; i < cof_n; i++) if (cof_tabla[i].dir == f) RETURN_META_VALUE(MRES_SUPERCEDE, (const char *)cof_tabla[i].corto);
    RETURN_META_VALUE(MRES_IGNORED, nullptr);
}
static enginefuncs_t cof_motor_nombres;
static int cof_GetEngineFunctions(enginefuncs_t *t, int *)
{
    memset(&cof_motor_nombres, 0, sizeof cof_motor_nombres);
    cof_motor_nombres.pfnFunctionFromName = cof_FunctionFromName; cof_motor_nombres.pfnNameForFunction = cof_NameForFunction;
    memcpy(t, &cof_motor_nombres, sizeof cof_motor_nombres); return TRUE;
}

