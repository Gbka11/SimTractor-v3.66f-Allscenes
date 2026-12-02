// allscenes.cpp v1.1.0 - the whole map visible at once in SimTractor 3.5 (V3.66f), ASI mod.
// Author: Sponge (Gbka). License: MIT (see LICENSE).
//
// The game draws only the current scene (x_2 ... x_13). This module adds the renderable objects (terrain, buildings, trees...)
// of all the other map scenes to the current scene and activates them:
// CKScene::AddObjectToScene + CKScene::Activate (CK2.dll exports) [P: confirmed in game].
// When the game itself changes scene (driving through a gate/door), the added objects are removed from the old scene and added to the new one.
// Optionally raises the draw distance (back plane) of the active camera so that distant terrain is visible [H: camera vtable setter +0x1D8, getter +0x1D4].
// Default toggle: Ctrl+Alt+A (key and modifiers in allscenes.ini; no F1-F12 because the game uses them; Toggle=0 removes the hotkey).
// The mod only reads the keyboard state (GetAsyncKeyState); it simulates no input.
//
// Build (x86 Native Tools prompt):  cl /nologo /LD /O2 /MT /EHa allscenes.cpp /Fe:allscenes.asi user32.lib
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#pragma comment(lib, "user32.lib")

typedef int      (__fastcall *M_I_V)(void*, void*);
typedef void*    (__fastcall *M_P_V)(void*, void*);
typedef unsigned (__fastcall *V_U_V)(void*, void*);
typedef void     (__fastcall *F_SetF)(void*, void*, float);
typedef void*    (__cdecl    *F_Cast)(void*);
typedef int      (__fastcall *F_IsIn)(void*, void*, void*);
typedef void     (__fastcall *F_ScObj)(void*, void*, void*, int);
#define VF(o, off) ((*(void***)(o))[(off) / 4])
#define RD(T, p, off) (*(T*)((BYTE*)(p) + (off)))

static void* g_ctx; static char g_log[MAX_PATH], g_ini[MAX_PATH];
static int g_ready, g_failed, g_enabled = 1, g_on = 1, g_what = 1, kToggle = 'A', g_tCtrl = 1, g_tAlt = 1;
static int g_delayMs = 1200; static float g_farCfg = 3000.0f;
static M_I_V IsInLoad; static M_P_V GetCurScene, GetPlayerRC;
static F_Cast CastSO, CastRO; static F_IsIn IsInSceneFn; static F_ScObj ScAddFn, ScActFn, ScRemFn;
static const int kMaxInj = 262144; static void* g_inj[kMaxInj]; static int g_nInj;
static void* g_injScene; static void* g_seenScene; static DWORD g_seenT; static int g_pending = 1;

static void Log(const char* fmt, ...)
{
    FILE* f = fopen(g_log, "a"); if (!f) return;
    SYSTEMTIME st; GetLocalTime(&st);
    fprintf(f, "[%02u:%02u:%02u.%03u] ", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap);
    fputc('\n', f); fclose(f);
}
static int IniI(const char* s, const char* k, int d) { char b[64]; GetPrivateProfileStringA(s, k, "", b, sizeof(b), g_ini); return b[0] ? atoi(b) : d; }
static float IniF(const char* s, const char* k, float d) { char b[64]; GetPrivateProfileStringA(s, k, "", b, sizeof(b), g_ini); return b[0] ? (float)atof(b) : d; }
static int Exc(EXCEPTION_POINTERS*) { return EXCEPTION_EXECUTE_HANDLER; }

static int ObjTable(void*** arr, int* cnt)
{
    void* om = RD(void*, g_ctx, 0x1AC); if (!om) return 0;
    *cnt = RD(int, om, 0x28); *arr = RD(void**, om, 0x2C);
    return *arr && *cnt > 0;
}
static int ClassOf(void* p) { return (int)((V_U_V)VF(p, 0x14))(p, 0); }
static const char* NameOf(void* p) { const char* n = RD(char*, p, 0x08); return n ? n : ""; }
static int FindIdx(void* p) { void** a; int c; if (!p || !ObjTable(&a, &c)) return 0; for (int i = 1; i < c; i++) if (a[i] == p) return i; return 0; }
static int SceneNum(void* sc) { if (!sc) return -1; const char* n = NameOf(sc); if (n[0] == 'x' && n[1] == '_' && n[2] >= '0' && n[2] <= '9') return atoi(n + 2); return -1; }

static void Undo()
{
    if (!g_nInj) { g_injScene = NULL; return; }
    int rem = 0, err = 0;
    if (g_injScene && FindIdx(g_injScene) && ScRemFn)
        for (int i = 0; i < g_nInj; i++) { __try { ScRemFn(g_injScene, 0, g_inj[i], 0); rem++; } __except (EXCEPTION_EXECUTE_HANDLER) { err++; } }
    Log("removed injected objects from scene '%s': %d (errors %d)", g_injScene ? NameOf(g_injScene) : "?", rem, err);
    g_nInj = 0; g_injScene = NULL;
}
// 0 = skipped, 1 = added and activated, 2 = already in the current scene, -1 = exception
static int One(void* o, void* cur, void** sc, int ns)
{
    __try {
        void* so = CastSO(o); if (!so) return 0;
        if (g_what == 1 && (!CastRO || !CastRO(o))) return 0;
        int in = 0; for (int k = 0; k < ns; k++) if (IsInSceneFn(so, 0, sc[k])) { in = 1; break; }
        if (!in) return 0;
        if (IsInSceneFn(so, 0, cur)) return 2;
        ScAddFn(cur, 0, so, 0); ScActFn(cur, 0, so, 0);
        if (g_nInj < kMaxInj) g_inj[g_nInj++] = so;
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return -1; }
}
static void Inject()
{
    Undo();
    void* cur = GetCurScene(g_ctx, 0); if (!cur || SceneNum(cur) < 0) return;   // map scenes x_N only (not menus)
    void** a; int c; if (!ObjTable(&a, &c)) return;
    void* sc[32]; int ns = 0;
    for (int i = 1; i < c && ns < 32; i++) { void* p = a[i]; if (p && p != cur && ClassOf(p) == 10 && SceneNum(p) >= 0) sc[ns++] = p; }
    DWORD t0 = GetTickCount(); int nAdd = 0, nHere = 0, nErr = 0;
    for (int i = 1; i < c; i++) { void* o = a[i]; if (!o) continue; int r = One(o, cur, sc, ns); if (r == 1) nAdd++; else if (r == 2) nHere++; else if (r < 0) nErr++; }
    g_injScene = cur;
    Log("INJECTED objects of other scenes into '%s': %d (already there: %d, errors %d), scope: %s, source scenes: %d, time %lu ms", NameOf(cur), nAdd, nHere, nErr, g_what == 1 ? "renderable only" : "all incl. scripts", ns, GetTickCount() - t0);
}

// draw distance of the active camera: read through the getter (+0x1D4: 'fld [ecx+X]; ret'), set through the setter +0x1D8
static int FloatGetterOff(void* obj, int slot)
{
    BYTE b[8] = {0}; void* fn = VF(obj, slot);
    for (int i = 0; i < 8; i++) b[i] = ((BYTE*)fn)[i];
    if (b[0] == 0xD9 && b[1] == 0x41 && b[3] == 0xC3) return b[2];
    if (b[0] == 0xD9 && b[1] == 0x81 && b[6] == 0xC3) return *(int*)&b[2];
    return -1;
}
static void* g_lastCam; static DWORD g_planeT;
static void Planes()
{
    if (!(g_farCfg > 0.0f) || !GetPlayerRC) return;
    DWORD now = GetTickCount(); if (now - g_planeT < 1000) return; g_planeT = now;
    void* rc = GetPlayerRC(g_ctx, 0); if (!rc) return;
    void* cam = ((M_P_V)VF(rc, 0x190))(rc, 0); if (!cam || !FindIdx(cam)) return;
    int cl = ClassOf(cam); if (cl != 34 && cl != 35) return;
    int off = FloatGetterOff(cam, 0x1D4); if (off < 0) return;
    float cur = RD(float, cam, off);
    if (cur < g_farCfg - 1.0f) {
        ((F_SetF)VF(cam, 0x1D8))(cam, 0, g_farCfg);
        if (cam != g_lastCam) Log("draw distance of camera '%s': %.0f -> %.0f", NameOf(cam), cur, g_farCfg);
    }
    g_lastCam = cam;
}

static void Tick()
{
    static int kt = 0;
    int k = 0;
    if (kToggle > 0 && (GetAsyncKeyState(kToggle) & 0x8000) && (!g_tCtrl || (GetAsyncKeyState(VK_CONTROL) & 0x8000)) && (!g_tAlt || (GetAsyncKeyState(VK_MENU) & 0x8000))) k = 1;
    if (IsInLoad(g_ctx, 0)) {   // pointers may be invalid during loading - do not touch them, just forget
        if (g_nInj || g_injScene) { g_nInj = 0; g_injScene = NULL; }
        g_pending = 1; g_seenScene = NULL; kt = k; return;
    }
    if (k && !kt) {
        g_on = !g_on; Log("allscenes %s (hotkey)", g_on ? "ON" : "OFF");
        if (g_on) g_pending = 1; else Undo();
    }
    kt = k;
    if (!g_on) return;
    void* cur = GetCurScene(g_ctx, 0); DWORD now = GetTickCount();
    if (cur != g_seenScene) { g_seenScene = cur; g_seenT = now; g_pending = 1; }       // scene changed - wait until the game has finished activating it
    if (g_pending && cur && now - g_seenT >= (DWORD)g_delayMs) { g_pending = 0; Inject(); }
    Planes();
}

extern "C" __declspec(dllexport) void __cdecl ModOnInit(void* ctx)
{
    g_ctx = ctx;
    g_enabled = IniI("General", "Enabled", 1); g_on = IniI("General", "AutoStart", 1);
    kToggle = IniI("Keys", "Toggle", 'A'); g_tCtrl = IniI("Keys", "ToggleCtrl", 1); g_tAlt = IniI("Keys", "ToggleAlt", 1);
    g_what = IniI("General", "InjectWhat", 1); g_delayMs = IniI("General", "DelayMs", 1200); g_farCfg = IniF("General", "FarPlane", 3000.0f);
    HMODULE m = GetModuleHandleA("CK2.dll"); if (!m) { Log("CK2.dll not found"); g_failed = 1; return; }
    IsInLoad = (M_I_V)GetProcAddress(m, "?IsInLoad@CKContext@@QAEHXZ");
    GetPlayerRC = (M_P_V)GetProcAddress(m, "?GetPlayerRenderContext@CKContext@@QAEPAVCKRenderContext@@XZ");
    GetCurScene = (M_P_V)GetProcAddress(m, "?GetCurrentScene@CKContext@@QAEPAVCKScene@@XZ");
    CastSO = (F_Cast)GetProcAddress(m, "?Cast@CKSceneObject@@SAPAV1@PAVCKObject@@@Z");
    CastRO = (F_Cast)GetProcAddress(m, "?Cast@CKRenderObject@@SAPAV1@PAVCKObject@@@Z");
    IsInSceneFn = (F_IsIn)GetProcAddress(m, "?IsInScene@CKSceneObject@@QAEHPAVCKScene@@@Z");
    ScAddFn = (F_ScObj)GetProcAddress(m, "?AddObjectToScene@CKScene@@QAEXPAVCKSceneObject@@H@Z");
    ScActFn = (F_ScObj)GetProcAddress(m, "?Activate@CKScene@@QAEXPAVCKSceneObject@@H@Z");
    ScRemFn = (F_ScObj)GetProcAddress(m, "?RemoveObjectFromScene@CKScene@@QAEXPAVCKSceneObject@@H@Z");
    if (!IsInLoad || !GetCurScene || !CastSO || !IsInSceneFn || !ScAddFn || !ScActFn) { Log("required CK2 exports not found (IsInLoad=%p CurScene=%p Cast=%p IsInScene=%p Add=%p Act=%p)", IsInLoad, GetCurScene, CastSO, IsInSceneFn, ScAddFn, ScActFn); g_failed = 1; return; }
    g_ready = 1; Log("init OK: on=%d scope=%s delay=%d ms draw distance=%.0f", g_on, g_what == 1 ? "renderable" : "all", g_delayMs, g_farCfg);
}
extern "C" __declspec(dllexport) void __cdecl ModOnPostProcess(void* ctx)
{
    if (!g_ready || g_failed || !g_enabled) return;
    g_ctx = ctx; static int errs = 0;
    __try { Tick(); } __except (Exc(GetExceptionInformation())) {
        Log("EXCEPTION"); g_nInj = 0; g_injScene = NULL; g_pending = 0;
        if (++errs >= 3) { g_failed = 1; Log("module disabled after 3 exceptions"); }
    }
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        char d[MAX_PATH]; GetModuleFileNameA(h, d, MAX_PATH);
        char* s = strrchr(d, '\\'); if (s) s[1] = 0;
        _snprintf(g_log, sizeof(g_log), "%sallscenes.log", d);
        _snprintf(g_ini, sizeof(g_ini), "%sallscenes.ini", d);
        Log("---- allscenes.asi v1.1.0 ----");
    }
    return TRUE;
}
