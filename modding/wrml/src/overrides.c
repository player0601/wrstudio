#include "wrml_internal.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define OV_MAX_FILES 8192
#define OV_HASH      16384
#define OV_MAX_ROOTS 8

typedef struct { uint32_t h; char *rel; int root; } OvFile;

static char   g_root[OV_MAX_ROOTS][MAX_PATH];
static int    g_nroot;
static OvFile g_files[OV_MAX_FILES];
static int    g_nfiles;
static int    g_table[OV_HASH];
static char   g_gameDirLower[MAX_PATH];
static int    g_gameDirLen;
static int    g_hits;

static uint32_t hash_path(const char *s)
{
    uint32_t h = 2166136261u;
    for (; *s; ++s) {
        char c = (char)tolower((unsigned char)*s);
        if (c == '/') c = '\\';
        h = (h ^ (uint8_t)c) * 16777619u;
    }
    return h;
}

static int path_eq(const char *a, const char *b)
{
    for (;; ++a, ++b) {
        char x = (char)tolower((unsigned char)*a), y = (char)tolower((unsigned char)*b);
        if (x == '/') x = '\\';
        if (y == '/') y = '\\';
        if (x != y) return 0;
        if (!x) return 1;
    }
}

static void add_file(const char *rel, int root)
{
    if (g_nfiles >= OV_MAX_FILES) return;
    const uint32_t h = hash_path(rel);
    uint32_t slot = h & (OV_HASH - 1);
    while (g_table[slot]) {
        OvFile *f = &g_files[g_table[slot] - 1];
        if (f->h == h && path_eq(f->rel, rel)) { f->root = root; return; }
        slot = (slot + 1) & (OV_HASH - 1);
    }
    OvFile *f = &g_files[g_nfiles];
    f->h = h;
    f->rel = _strdup(rel);
    f->root = root;
    g_table[slot] = ++g_nfiles;
}

static void scan(int root, const char *sub)
{
    char pat[MAX_PATH * 2];
    snprintf(pat, sizeof pat, "%s\\%s%s*", g_root[root], sub, *sub ? "\\" : "");
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        if (!strcmp(fd.cFileName, ".") || !strcmp(fd.cFileName, "..")) continue;
        char rel[MAX_PATH];
        snprintf(rel, sizeof rel, "%s%s%s", sub, *sub ? "\\" : "", fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) scan(root, rel);
        else add_file(rel, root);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}

static const char *lookup(const char *path, char *out)
{
    if (!path || !g_nfiles) return NULL;
    const char *rel = path;

    if (g_gameDirLen && (int)strlen(path) > g_gameDirLen && path[g_gameDirLen] == '\\' &&
        !_strnicmp(path, g_gameDirLower, (size_t)g_gameDirLen))
        rel = path + g_gameDirLen + 1;
    while (rel[0] == '.' && (rel[1] == '\\' || rel[1] == '/')) rel += 2;
    const uint32_t h = hash_path(rel);
    uint32_t slot = h & (OV_HASH - 1);
    while (g_table[slot]) {
        const OvFile *f = &g_files[g_table[slot] - 1];
        if (f->h == h && path_eq(f->rel, rel)) {

            if (snprintf(out, MAX_PATH, "%s\\%s", g_root[f->root], f->rel) >= 259) return NULL;
            return out;
        }
        slot = (slot + 1) & (OV_HASH - 1);
    }
    return NULL;
}

typedef int (WR_THISCALL *FioInitFn)(void *, char *, int);
typedef int (WR_FASTCALL *ExistFn)(char *);
static FioInitFn t_disk, t_mem;
static ExistFn   t_exist;

#define FIO_WRITE 2

static int WR_THISCALL hk_disk_init(void *self, char *path, int flags)
{
    char buf[MAX_PATH];
    const char *o = (flags & FIO_WRITE) ? NULL : lookup(path, buf);
    if (o) { ++g_hits; return t_disk(self, (char *)o, flags); }
    return t_disk(self, path, flags);
}

static int WR_THISCALL hk_mem_init(void *self, char *path, int flags)
{
    char buf[MAX_PATH];
    const char *o = (flags & FIO_WRITE) ? NULL : lookup(path, buf);
    if (o) { ++g_hits; return t_mem(self, (char *)o, flags); }
    return t_mem(self, path, flags);
}

static int WR_FASTCALL hk_exist(char *path)
{
    char buf[MAX_PATH];
    if (lookup(path, buf)) return 1;
    return t_exist(path);
}

int wrml_overrides_init(const char *gameDir, const char *modsDir, const char *extra)
{
    snprintf(g_gameDirLower, sizeof g_gameDirLower, "%s", gameDir);
    g_gameDirLen = (int)strlen(g_gameDirLower);

    snprintf(g_root[g_nroot++], MAX_PATH, "%s\\override", modsDir);

    char list[512];
    snprintf(list, sizeof list, "%s", extra ? extra : "");
    for (char *tok = strtok(list, ";, "); tok && g_nroot < OV_MAX_ROOTS; tok = strtok(NULL, ";, "))
        snprintf(g_root[g_nroot++], MAX_PATH, "%s\\%s", modsDir, tok);

    for (int r = 0; r < g_nroot; ++r) scan(r, "");
    wrml_log("wrml", "data overrides: %d file(s) in %d root(s)", g_nfiles, g_nroot);
    if (!g_nfiles) return 1;

    int ok = 1;
    ok &= wrml_detour(DT_FIO_DISK_INIT, DT_FIO_DISK_INIT_BYTES, DT_FIO_DISK_INIT_STEAL,
                      DT_FIO_DISK_INIT_RELOC, (void *)hk_disk_init, (void **)&t_disk);
    ok &= wrml_detour(DT_FIO_MEM_INIT, DT_FIO_MEM_INIT_BYTES, DT_FIO_MEM_INIT_STEAL,
                      DT_FIO_MEM_INIT_RELOC, (void *)hk_mem_init, (void **)&t_mem);
    ok &= wrml_detour(DT_FIO_IS_EXIST, DT_FIO_IS_EXIST_BYTES, DT_FIO_IS_EXIST_STEAL,
                      DT_FIO_IS_EXIST_RELOC, (void *)hk_exist, (void **)&t_exist);
    if (!ok) wrml_log("wrml", "data overrides: file hooks refused");
    return ok;
}

int wrml_overrides_hits(void) { return g_hits; }
