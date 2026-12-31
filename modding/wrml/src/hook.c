#include "wrml_internal.h"
#include <string.h>

static int write_mem(void *dst, const void *src, int len)
{
    DWORD old;
    if (!VirtualProtect(dst, (SIZE_T)len, PAGE_EXECUTE_READWRITE, &old))
        return 0;
    memcpy(dst, src, (size_t)len);
    VirtualProtect(dst, (SIZE_T)len, old, &old);
    FlushInstructionCache(GetCurrentProcess(), dst, (SIZE_T)len);
    return 1;
}

int wrml_write(uint32_t addr, const void *bytes, int len)
{
    return write_mem((void *)(uintptr_t)addr, bytes, len);
}

int wrml_hook_vtable(uint32_t vtbl, int slot, uint32_t expect, void *fn, void **orig)
{
    uint32_t *p = (uint32_t *)(uintptr_t)(vtbl + (uint32_t)slot * 4u);
    uint32_t cur = *p;
    if (expect && cur != expect) {
        wrml_log("wrml", "HookVTable %08X[%d]: holds %08X, expected %08X -- refused",
                 vtbl, slot, cur, expect);
        return 0;
    }
    if (orig) *orig = (void *)(uintptr_t)cur;
    uint32_t v = (uint32_t)(uintptr_t)fn;
    return write_mem(p, &v, 4);
}

static uint32_t call_target(uint32_t site)
{
    const uint8_t *b = (const uint8_t *)(uintptr_t)site;
    int32_t rel;
    memcpy(&rel, b + 1, 4);
    return site + 5u + (uint32_t)rel;
}

int wrml_redirect_call(uint32_t site, uint32_t expectTarget, void *fn)
{
    const uint8_t *b = (const uint8_t *)(uintptr_t)site;
    if (b[0] != 0xE8) {
        wrml_log("wrml", "RedirectCall %08X: not a call (%02X) -- refused", site, b[0]);
        return 0;
    }
    uint32_t cur = call_target(site);
    if (expectTarget && cur != expectTarget) {
        wrml_log("wrml", "RedirectCall %08X: calls %08X, expected %08X -- refused",
                 site, cur, expectTarget);
        return 0;
    }
    int32_t rel = (int32_t)((uint32_t)(uintptr_t)fn - (site + 5u));
    uint8_t patch[5] = { 0xE8 };
    memcpy(patch + 1, &rel, 4);
    return write_mem((void *)(uintptr_t)site, patch, 5);
}

int wrml_patch(uint32_t addr, const void *expect, const void *bytes, int len)
{
    if (expect && memcmp((const void *)(uintptr_t)addr, expect, (size_t)len) != 0) {
        wrml_log("wrml", "Patch %08X (%d bytes): unexpected contents -- refused", addr, len);
        return 0;
    }
    return write_mem((void *)(uintptr_t)addr, bytes, len);
}

static uint8_t *tramp_pool;
static int      tramp_used;
#define TRAMP_POOL_SIZE 4096

static uint8_t *tramp_alloc(int n)
{
    if (!tramp_pool) {
        tramp_pool = (uint8_t *)VirtualAlloc(NULL, TRAMP_POOL_SIZE,
                                             MEM_COMMIT | MEM_RESERVE,
                                             PAGE_EXECUTE_READWRITE);
        if (!tramp_pool) return NULL;
    }
    if (tramp_used + n > TRAMP_POOL_SIZE) return NULL;
    uint8_t *p = tramp_pool + tramp_used;
    tramp_used += (n + 15) & ~15;
    return p;
}

int wrml_detour(uint32_t addr, const uint8_t *expect, int steal, uint32_t relMask,
                void *fn, void **trampoline)
{
    const uint8_t *src = (const uint8_t *)(uintptr_t)addr;
    if (steal < 5 || steal > 32 || !expect) {
        wrml_log("wrml", "Detour %08X: bad arguments (steal %d)", addr, steal);
        return 0;
    }
    if (memcmp(src, expect, (size_t)steal) != 0) {
        wrml_log("wrml", "Detour %08X: unexpected prologue -- refused", addr);
        return 0;
    }
    uint8_t *t = tramp_alloc(steal + 5);
    if (!t) return 0;
    memcpy(t, src, (size_t)steal);

    for (int i = 0; i < steal && i < 32; ++i) {
        if (!(relMask & (1u << i))) continue;
        if ((src[i] != 0xE8 && src[i] != 0xE9) || i + 5 > steal) {
            wrml_log("wrml", "Detour %08X: relMask does not match the code", addr);
            return 0;
        }
        int32_t rel;
        memcpy(&rel, src + i + 1, 4);
        uint32_t dest = addr + (uint32_t)i + 5u + (uint32_t)rel;
        int32_t nrel = (int32_t)(dest - ((uint32_t)(uintptr_t)t + (uint32_t)i + 5u));
        memcpy(t + i + 1, &nrel, 4);
    }
    t[steal] = 0xE9;
    int32_t back = (int32_t)((addr + (uint32_t)steal) - ((uint32_t)(uintptr_t)t + (uint32_t)steal + 5u));
    memcpy(t + steal + 1, &back, 4);
    FlushInstructionCache(GetCurrentProcess(), t, (SIZE_T)(steal + 5));

    uint8_t patch[32];
    memset(patch, 0x90, sizeof patch);
    patch[0] = 0xE9;
    int32_t rel = (int32_t)((uint32_t)(uintptr_t)fn - (addr + 5u));
    memcpy(patch + 1, &rel, 4);
    if (trampoline) *trampoline = t;
    return write_mem((void *)(uintptr_t)addr, patch, steal);
}
