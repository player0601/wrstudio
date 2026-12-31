#include "wrml_internal.h"
#include <stdio.h>

static HMODULE g_real;
static FARPROC p_CreateA, p_CreateW, p_CreateEx, p_CanUnload, p_GetClass, p_Reg, p_Unreg;

static void load_real(void)
{
    if (g_real) return;
    char path[MAX_PATH], cfg[MAX_PATH], chain[MAX_PATH], dir[MAX_PATH];
    GetModuleFileNameA(NULL, dir, MAX_PATH);
    char *s = strrchr(dir, '\\');
    if (s) *s = 0;
    snprintf(cfg, sizeof cfg, "%s\\wrml.ini", dir);
    GetPrivateProfileStringA("wrml", "chain", "", chain, sizeof chain, cfg);
    if (chain[0]) {
        snprintf(path, sizeof path, "%s\\%s", dir, chain);
        g_real = LoadLibraryA(path);
        wrml_log("wrml", "chain %s: %s", path, g_real ? "loaded" : "FAILED, using system dinput");
    }
    if (!g_real) {
        GetSystemDirectoryA(path, MAX_PATH);
        strncat(path, "\\dinput.dll", MAX_PATH - strlen(path) - 1);
        g_real = LoadLibraryA(path);
    }
    if (!g_real) { wrml_log("wrml", "cannot load the real dinput.dll"); return; }
    p_CreateA   = GetProcAddress(g_real, "DirectInputCreateA");
    p_CreateW   = GetProcAddress(g_real, "DirectInputCreateW");
    p_CreateEx  = GetProcAddress(g_real, "DirectInputCreateEx");
    p_CanUnload = GetProcAddress(g_real, "DllCanUnloadNow");
    p_GetClass  = GetProcAddress(g_real, "DllGetClassObject");
    p_Reg       = GetProcAddress(g_real, "DllRegisterServer");
    p_Unreg     = GetProcAddress(g_real, "DllUnregisterServer");
}

static void first_call(void)
{
    load_real();
    wrml_load_mods();
}

typedef HRESULT (WINAPI *CreateFn)(HINSTANCE, DWORD, void **, void *);
typedef HRESULT (WINAPI *CreateExFn)(HINSTANCE, DWORD, const void *, void **, void *);
typedef HRESULT (WINAPI *VoidHrFn)(void);
typedef HRESULT (WINAPI *ClassFn)(const void *, const void *, void **);

#define DIERR_GENERIC_ ((HRESULT)0x80004005L)

__declspec(dllexport) HRESULT WINAPI DirectInputCreateA(HINSTANCE h, DWORD v, void **o, void *u)
{
    first_call();
    return p_CreateA ? ((CreateFn)(void *)p_CreateA)(h, v, o, u) : DIERR_GENERIC_;
}

__declspec(dllexport) HRESULT WINAPI DirectInputCreateW(HINSTANCE h, DWORD v, void **o, void *u)
{
    first_call();
    return p_CreateW ? ((CreateFn)(void *)p_CreateW)(h, v, o, u) : DIERR_GENERIC_;
}

__declspec(dllexport) HRESULT WINAPI DirectInputCreateEx(HINSTANCE h, DWORD v, const void *iid, void **o, void *u)
{
    first_call();
    return p_CreateEx ? ((CreateExFn)(void *)p_CreateEx)(h, v, iid, o, u) : DIERR_GENERIC_;
}

__declspec(dllexport) HRESULT WINAPI DllCanUnloadNow(void)
{
    load_real();
    return p_CanUnload ? ((VoidHrFn)(void *)p_CanUnload)() : S_FALSE;
}

__declspec(dllexport) HRESULT WINAPI DllGetClassObject(const void *c, const void *i, void **o)
{
    load_real();
    return p_GetClass ? ((ClassFn)(void *)p_GetClass)(c, i, o) : DIERR_GENERIC_;
}

__declspec(dllexport) HRESULT WINAPI DllRegisterServer(void)
{
    load_real();
    return p_Reg ? ((VoidHrFn)(void *)p_Reg)() : DIERR_GENERIC_;
}

__declspec(dllexport) HRESULT WINAPI DllUnregisterServer(void)
{
    load_real();
    return p_Unreg ? ((VoidHrFn)(void *)p_Unreg)() : DIERR_GENERIC_;
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r)
{
    (void)r;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);

        wrml_core_init(h);
    }
    return TRUE;
}
