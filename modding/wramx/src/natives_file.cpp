#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstring>
#include "wramx.h"

#define NATIVE(name) static cell AMX_NATIVE_CALL n_##name(AMX *amx, const cell *params)
#define P(i) params[i]
#define NUMPARAMS ((int)(params[0] / (cell)sizeof(cell)))

static const int MAX_FILES = 32;
static FILE *g_files[MAX_FILES];
static Plugin *g_owner[MAX_FILES];

static bool sandbox(const std::string &in, std::string &out)
{
    if (in.empty() || in.size() > 200) return false;
    if (in[0] == '/' || in[0] == '\\' || in.find(':') != std::string::npos) return false;
    std::string p = in;
    for (char &c : p) if (c == '/') c = '\\';
    size_t pos = 0;
    while (true) {
        size_t e = p.find('\\', pos);
        std::string part = p.substr(pos, e == std::string::npos ? std::string::npos : e - pos);
        if (part == "..") return false;
        if (e == std::string::npos) break;
        pos = e + 1;
    }
    out = g_root + "\\" + p;
    return true;
}

static void make_dirs(const std::string &file)
{
    for (size_t i = g_root.size() + 1; i < file.size(); ++i)
        if (file[i] == '\\') CreateDirectoryA(file.substr(0, i).c_str(), nullptr);
}

bool wramx_sandbox(const std::string &in, std::string &out) { return sandbox(in, out); }
void wramx_make_dirs(const std::string &file) { make_dirs(file); }

static FILE *handle(AMX *amx, cell h)
{
    int i = (int)h - 1;
    if (i < 0 || i >= MAX_FILES || !g_files[i]) { amx_error(amx, "invalid file handle %d", (int)h); return nullptr; }
    return g_files[i];
}

NATIVE(file_exists)
{
    std::string p;
    if (!sandbox(amx_string(amx, P(1)), p)) return 0;
    DWORD a = GetFileAttributesA(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

NATIVE(dir_exists)
{
    std::string p;
    if (!sandbox(amx_string(amx, P(1)), p)) return 0;
    DWORD a = GetFileAttributesA(p.c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

NATIVE(mkdir)
{
    std::string p;
    if (!sandbox(amx_string(amx, P(1)), p)) return 0;
    make_dirs(p + "\\");
    return 1;
}

NATIVE(delete_file)
{
    std::string p;
    if (!sandbox(amx_string(amx, P(1)), p)) return 0;
    return DeleteFileA(p.c_str()) ? 1 : 0;
}

NATIVE(file_size)
{
    std::string p;
    if (!sandbox(amx_string(amx, P(1)), p)) return -1;
    WIN32_FILE_ATTRIBUTE_DATA d;
    if (!GetFileAttributesExA(p.c_str(), GetFileExInfoStandard, &d)) return -1;
    return (cell)d.nFileSizeLow;
}

NATIVE(read_file)
{
    std::string p;
    if (!sandbox(amx_string(amx, P(1)), p)) return 0;
    FILE *f = fopen(p.c_str(), "r");
    if (!f) return 0;
    char buf[1024];
    int line = 0, want = (int)P(2);
    cell ret = 0;
    while (fgets(buf, sizeof buf, f)) {
        if (line == want) {
            size_t n = strlen(buf);
            while (n && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = 0;
            amx_set_string(amx, P(3), buf, (int)P(4));
            *amx_ref(amx, P(5)) = (cell)strlen(buf);
            ret = line + 1;
            break;
        }
        ++line;
    }
    fclose(f);
    return ret;
}

NATIVE(write_file)
{
    std::string p;
    if (!sandbox(amx_string(amx, P(1)), p)) return 0;
    std::string text = amx_string(amx, P(2));
    int line = NUMPARAMS >= 3 ? (int)P(3) : -1;
    make_dirs(p);
    if (line < 0) {
        FILE *f = fopen(p.c_str(), "a");
        if (!f) return 0;
        fprintf(f, "%s\n", text.c_str());
        fclose(f);
        return 1;
    }
    std::vector<std::string> lines;
    if (FILE *f = fopen(p.c_str(), "r")) {
        char buf[1024];
        while (fgets(buf, sizeof buf, f)) {
            size_t n = strlen(buf);
            while (n && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = 0;
            lines.push_back(buf);
        }
        fclose(f);
    }
    if ((int)lines.size() <= line) lines.resize((size_t)line + 1);
    lines[(size_t)line] = text;
    FILE *f = fopen(p.c_str(), "w");
    if (!f) return 0;
    for (auto &l : lines) fprintf(f, "%s\n", l.c_str());
    fclose(f);
    return 1;
}

NATIVE(fopen)
{
    std::string p, mode = amx_string(amx, P(2));
    if (!sandbox(amx_string(amx, P(1)), p)) return 0;
    if (mode.empty() || mode.find_first_not_of("rwabt+") != std::string::npos) return 0;
    if (mode[0] != 'r') make_dirs(p);
    for (int i = 0; i < MAX_FILES; ++i)
        if (!g_files[i]) {
            g_files[i] = fopen(p.c_str(), mode.c_str());
            if (!g_files[i]) return 0;
            g_owner[i] = plugin_of(amx);
            return i + 1;
        }
    amx_error(amx, "too many open files (%d)", MAX_FILES);
    return 0;
}

NATIVE(fclose)
{
    FILE *f = handle(amx, P(1));
    if (!f) return 0;
    fclose(f);
    g_files[P(1) - 1] = nullptr;
    return 1;
}

NATIVE(fgets)
{
    FILE *f = handle(amx, P(1));
    if (!f) return 0;
    char buf[1024];
    if (!fgets(buf, sizeof buf, f)) { amx_set_string(amx, P(2), "", (int)P(3)); return 0; }
    amx_set_string(amx, P(2), buf, (int)P(3));
    return (cell)strlen(buf);
}

NATIVE(fputs)
{
    FILE *f = handle(amx, P(1));
    if (!f) return 0;
    return fputs(amx_string(amx, P(2)).c_str(), f) >= 0;
}

NATIVE(fprintf)
{
    FILE *f = handle(amx, P(1));
    if (!f) return 0;
    std::string s = amx_format(amx, params, 2);
    return fputs(s.c_str(), f) >= 0 ? (cell)s.size() : 0;
}

NATIVE(feof)
{
    FILE *f = handle(amx, P(1));
    if (!f) return 1;
    int c = fgetc(f);
    if (c == EOF) return 1;
    ungetc(c, f);
    return 0;
}

NATIVE(get_configsdir) { amx_set_string(amx, P(1), "configs", (int)P(2)); return 7; }
NATIVE(get_datadir)    { amx_set_string(amx, P(1), "data", (int)P(2)); return 4; }

void files_close_plugin(Plugin *p)
{
    for (int i = 0; i < MAX_FILES; ++i)
        if (g_files[i] && g_owner[i] == p) { fclose(g_files[i]); g_files[i] = nullptr; }
}

static const AMX_NATIVE_INFO FILE_NATIVES[] = {
    {"file_exists", n_file_exists}, {"dir_exists", n_dir_exists}, {"mkdir", n_mkdir},
    {"delete_file", n_delete_file}, {"file_size", n_file_size},
    {"read_file", n_read_file}, {"write_file", n_write_file},
    {"fopen", n_fopen}, {"fclose", n_fclose}, {"fgets", n_fgets}, {"fputs", n_fputs},
    {"fprintf", n_fprintf}, {"feof", n_feof},
    {"get_configsdir", n_get_configsdir}, {"get_datadir", n_get_datadir},
    {nullptr, nullptr}
};

int register_file_natives(AMX *amx) { return amx_Register(amx, FILE_NATIVES, -1); }
