#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cctype>
#include <cmath>
#include <ctime>
#include "wramx.h"
#include "wr_addr.h"

#define NATIVE(name) static cell AMX_NATIVE_CALL n_##name(AMX *amx, const cell *params)
#define P(i) params[i]
#define NUMPARAMS ((int)(params[0] / (cell)sizeof(cell)))

std::string lang_translate(int langId, const std::string &key);

static std::string format_impl(AMX *amx, const cell *params, const std::string &fmt, int &arg, int nargs, int depth)
{
    std::string out;
    for (size_t i = 0; i < fmt.size(); ++i) {
        char c = fmt[i];
        if (c != '%') { out += c; continue; }
        if (i + 1 < fmt.size() && fmt[i + 1] == '%') { out += '%'; ++i; continue; }

        std::string spec = "%";
        size_t j = i + 1;
        while (j < fmt.size() && strchr("-+ 0#", fmt[j])) spec += fmt[j++];
        while (j < fmt.size() && isdigit((unsigned char)fmt[j])) spec += fmt[j++];
        if (j < fmt.size() && fmt[j] == '.') { spec += fmt[j++]; while (j < fmt.size() && isdigit((unsigned char)fmt[j])) spec += fmt[j++]; }
        if (j >= fmt.size()) { out += spec; break; }
        const char conv = fmt[j];
        i = j;
        if (arg > nargs) { out += "<missing>"; continue; }
        if (conv == 'L') {
            cell *lr = amx_Address(amx, params[arg++]);
            if (arg > nargs) { out += "<missing>"; continue; }
            std::string key = amx_string(amx, params[arg++]);
            std::string tr = lang_translate(lr ? (int)*lr : 0, key);
            out += depth < 4 ? format_impl(amx, params, tr, arg, nargs, depth + 1) : tr;
            continue;
        }
        cell *ref = amx_Address(amx, params[arg++]);
        char buf[512];
        switch (conv) {
        case 'd': case 'i': snprintf(buf, sizeof buf, (spec + "d").c_str(), ref ? (int)*ref : 0); out += buf; break;
        case 'u': snprintf(buf, sizeof buf, (spec + "u").c_str(), ref ? (unsigned)*ref : 0u); out += buf; break;
        case 'x': case 'X': case 'o':
            snprintf(buf, sizeof buf, (spec + conv).c_str(), ref ? (unsigned)*ref : 0u); out += buf; break;
        case 'c': out += ref ? (char)*ref : '?'; break;
        case 'b': {
            unsigned v = ref ? (unsigned)*ref : 0u;
            std::string b;
            do { b.insert(b.begin(), (char)('0' + (v & 1))); v >>= 1; } while (v);
            out += b;
            break;
        }
        case 'f': case 'e': case 'g': case 'F':
            snprintf(buf, sizeof buf, (spec + conv).c_str(), ref ? (double)c2f(*ref) : 0.0); out += buf; break;
        case 's': {
            std::string s = amx_string(amx, params[arg - 1]);
            snprintf(buf, sizeof buf, (spec + "s").c_str(), s.c_str());
            out += buf;
            break;
        }
        default: out += spec; out += conv; break;
        }
    }
    return out;
}

std::string amx_format_ex(AMX *amx, const cell *params, int fmtIndex, int argStart)
{
    int arg = argStart;
    return format_impl(amx, params, amx_string(amx, params[fmtIndex]), arg, NUMPARAMS, 0);
}

std::string amx_format_with(AMX *amx, const cell *params, const std::string &fmt, int argStart)
{
    int arg = argStart;
    return format_impl(amx, params, fmt, arg, (int)(params[0] / (cell)sizeof(cell)), 0);
}

std::string amx_format(AMX *amx, const cell *params, int fmtIndex)
{
    return amx_format_ex(amx, params, fmtIndex, fmtIndex + 1);
}

NATIVE(register_plugin)
{
    Plugin *p = plugin_of(amx);
    if (p) {
        p->name = amx_string(amx, P(1));
        p->version = amx_string(amx, P(2));
        p->author = amx_string(amx, P(3));
    }
    return 0;
}

NATIVE(server_print) { g_api->ConPrint("%s", amx_format(amx, params, 1).c_str()); return 0; }

NATIVE(console_print) { g_api->ConPrint("%s", amx_format(amx, params, 2).c_str()); return 0; }

NATIVE(log_amx)
{
    Plugin *p = plugin_of(amx);
    g_api->Log(p ? p->file.c_str() : "wramx", "%s", amx_format(amx, params, 1).c_str());
    return 0;
}

NATIVE(client_print)
{
    std::string s = amx_format(amx, params, 3);
    const int type = (int)P(2);
    if (type == 1 || type == 2) { g_api->ConPrint("%s", s.c_str()); return 0; }
    std::wstring w(s.begin(), s.end());
    g_api->ShowMessage(w.c_str(), type == 3 ? 3.0f : 2.0f);
    return 0;
}

NATIVE(get_plugin_name)
{
    Plugin *p = plugin_of(amx);
    amx_set_string(amx, P(1), p ? p->name : "", (int)P(2));
    return 0;
}

NATIVE(get_plugins_num) { return (cell)g_plugins.size(); }

NATIVE(is_plugin_loaded)
{
    std::string n = amx_string(amx, P(1));
    for (Plugin *p : g_plugins)
        if (p->running && (!_stricmp(p->name.c_str(), n.c_str()) || !_stricmp(p->file.c_str(), n.c_str()))) return 1;
    return 0;
}

static uint32_t g_rng = (uint32_t)GetTickCount() | 1u;
static uint32_t rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }

NATIVE(random_num)
{
    cell a = P(1), b = P(2);
    if (b < a) std::swap(a, b);
    return a + (cell)(rnd() % (uint32_t)(b - a + 1));
}

NATIVE(random_float)
{
    float a = c2f(P(1)), b = c2f(P(2));
    return f2c(a + (b - a) * (float)(rnd() & 0xFFFFFF) / 16777215.0f);
}

static const uint64_t g_t0 = GetTickCount64();
NATIVE(get_systime) { return (cell)time(nullptr); }
NATIVE(wr_realtime) { return f2c((float)(GetTickCount64() - g_t0) / 1000.0f); }

static float to_mode(double r, cell mode)
{
    if (mode == 1) return (float)(r * 180.0 / 3.14159265358979323846);
    if (mode == 2) return (float)(r * 200.0 / 3.14159265358979323846);
    return (float)r;
}
NATIVE(floatatan)  { return f2c(to_mode(atan(c2f(P(1))), NUMPARAMS >= 2 ? P(2) : 0)); }
NATIVE(floatatan2) { return f2c(to_mode(atan2(c2f(P(1)), c2f(P(2))), NUMPARAMS >= 3 ? P(3) : 0)); }
NATIVE(floatasin)  { double v = c2f(P(1)); if (v > 1) v = 1; if (v < -1) v = -1; return f2c(to_mode(asin(v), NUMPARAMS >= 2 ? P(2) : 0)); }
NATIVE(floatacos)  { double v = c2f(P(1)); if (v > 1) v = 1; if (v < -1) v = -1; return f2c(to_mode(acos(v), NUMPARAMS >= 2 ? P(2) : 0)); }

NATIVE(wr_frametime)
{
    int w = NUMPARAMS >= 1 ? (int)P(1) : 0;
    if (w < 0 || w > 2) w = 0;
    return f2c(g_frameTime[w]);
}

NATIVE(get_gametime) { return f2c(*(float *)(uintptr_t)G_ELAPSED_LEVEL); }

NATIVE(format)
{
    std::string s = amx_format(amx, params, 3);
    amx_set_string(amx, P(1), s, (int)P(2));
    return (cell)std::min((int)s.size(), (int)P(2));
}

NATIVE(strlen_) { int n = 0; amx_StrLen(amx_Address(amx, P(1)), &n); return n; }

NATIVE(copy)
{
    std::string s = amx_string(amx, P(3));
    amx_set_string(amx, P(1), s, (int)P(2));
    return (cell)std::min((int)s.size(), (int)P(2));
}

NATIVE(add)
{
    std::string d = amx_string(amx, P(1)), s = amx_string(amx, P(3));
    int max = (int)P(2);
    if (NUMPARAMS >= 4 && P(4) > 0 && (int)s.size() > P(4)) s.resize((size_t)P(4));
    d += s;
    amx_set_string(amx, P(1), d, max);
    return (cell)std::min((int)d.size(), max);
}

NATIVE(equal)
{
    std::string a = amx_string(amx, P(1)), b = amx_string(amx, P(2));
    int n = NUMPARAMS >= 3 ? (int)P(3) : 0;
    if (n > 0) return strncmp(a.c_str(), b.c_str(), (size_t)n) == 0;
    return a == b;
}

NATIVE(equali)
{
    std::string a = amx_string(amx, P(1)), b = amx_string(amx, P(2));
    int n = NUMPARAMS >= 3 ? (int)P(3) : 0;
    if (n > 0) return _strnicmp(a.c_str(), b.c_str(), (size_t)n) == 0;
    return _stricmp(a.c_str(), b.c_str()) == 0;
}

static cell find_sub(const std::string &h, const std::string &n, bool ci)
{
    if (!ci) { size_t p = h.find(n); return p == std::string::npos ? -1 : (cell)p; }
    std::string a = h, b = n;
    for (auto &c : a) c = (char)tolower((unsigned char)c);
    for (auto &c : b) c = (char)tolower((unsigned char)c);
    size_t p = a.find(b);
    return p == std::string::npos ? -1 : (cell)p;
}
NATIVE(contain)  { return find_sub(amx_string(amx, P(1)), amx_string(amx, P(2)), false); }
NATIVE(containi) { return find_sub(amx_string(amx, P(1)), amx_string(amx, P(2)), true); }

NATIVE(str_to_num)   { return (cell)strtol(amx_string(amx, P(1)).c_str(), nullptr, 10); }
NATIVE(str_to_float) { return f2c((float)atof(amx_string(amx, P(1)).c_str())); }

NATIVE(num_to_str)
{
    char b[32];
    snprintf(b, sizeof b, "%d", (int)P(1));
    amx_set_string(amx, P(2), b, (int)P(3));
    return (cell)strlen(b);
}

NATIVE(float_to_str)
{
    char b[64];
    snprintf(b, sizeof b, "%f", (double)c2f(P(1)));
    amx_set_string(amx, P(2), b, (int)P(3));
    return (cell)strlen(b);
}

NATIVE(strtolower)
{
    cell *c = amx_Address(amx, P(1));
    int n = 0;
    for (; c && c[n]; ++n) c[n] = tolower((int)c[n]);
    return n;
}

NATIVE(strtoupper)
{
    cell *c = amx_Address(amx, P(1));
    int n = 0;
    for (; c && c[n]; ++n) c[n] = toupper((int)c[n]);
    return n;
}

NATIVE(replace)
{
    std::string t = amx_string(amx, P(1)), w = amx_string(amx, P(3)), r = amx_string(amx, P(4));
    size_t pos = w.empty() ? std::string::npos : t.find(w);
    if (pos == std::string::npos) return 0;
    t.replace(pos, w.size(), r);
    amx_set_string(amx, P(1), t, (int)P(2));
    return (cell)t.size();
}

NATIVE(replace_all)
{
    std::string t = amx_string(amx, P(1)), w = amx_string(amx, P(3)), r = amx_string(amx, P(4));
    if (w.empty()) return 0;
    int n = 0;
    for (size_t pos = 0; (pos = t.find(w, pos)) != std::string::npos; pos += r.size(), ++n) t.replace(pos, w.size(), r);
    amx_set_string(amx, P(1), t, (int)P(2));
    return n;
}

NATIVE(trim)
{
    std::string t = amx_string(amx, P(1));
    size_t a = t.find_first_not_of(" \t\r\n"), b = t.find_last_not_of(" \t\r\n");
    t = a == std::string::npos ? "" : t.substr(a, b - a + 1);
    int n = 0;
    amx_StrLen(amx_Address(amx, P(1)), &n);
    amx_set_string(amx, P(1), t, n);
    return (cell)t.size();
}

NATIVE(isdigit_) { return isdigit((int)P(1)) != 0; }
NATIVE(isalpha_) { return isalpha((int)P(1)) != 0; }
NATIVE(isspace_) { return isspace((int)P(1)) != 0; }
NATIVE(isalnum_) { return isalnum((int)P(1)) != 0; }

NATIVE(strbreak)
{
    std::string t = amx_string(amx, P(1));
    size_t s = t.find_first_of(" \t");
    std::string l = s == std::string::npos ? t : t.substr(0, s);
    std::string r = s == std::string::npos ? "" : t.substr(t.find_first_not_of(" \t", s) == std::string::npos ? t.size() : t.find_first_not_of(" \t", s));
    amx_set_string(amx, P(2), l, (int)P(3));
    amx_set_string(amx, P(4), r, (int)P(5));
    return 1;
}

NATIVE(parse)
{
    std::string t = amx_string(amx, P(1));
    const int n = (int)(params[0] / (cell)sizeof(cell));
    size_t i = 0;
    int filled = 0;
    for (int a = 2; a + 1 <= n; a += 2) {
        while (i < t.size() && (t[i] == ' ' || t[i] == '\t')) ++i;
        if (i >= t.size()) break;
        std::string w;
        if (t[i] == '"') {
            size_t e = t.find('"', i + 1);
            w = t.substr(i + 1, e == std::string::npos ? std::string::npos : e - i - 1);
            i = e == std::string::npos ? t.size() : e + 1;
        } else {
            size_t e = t.find_first_of(" \t", i);
            w = t.substr(i, e == std::string::npos ? std::string::npos : e - i);
            i = e == std::string::npos ? t.size() : e;
        }
        amx_set_string(amx, P(a), w, (int)*amx_Address(amx, P(a + 1)));
        ++filled;
    }
    return filled;
}

static const AMX_NATIVE_INFO CORE[] = {
    {"register_plugin", n_register_plugin},
    {"server_print", n_server_print},
    {"console_print", n_console_print},
    {"log_amx", n_log_amx},
    {"client_print", n_client_print},
    {"get_plugin_name", n_get_plugin_name},
    {"get_plugins_num", n_get_plugins_num},
    {"is_plugin_loaded", n_is_plugin_loaded},
    {"random_num", n_random_num},
    {"random_float", n_random_float},
    {"get_systime", n_get_systime},
    {"wr_realtime", n_wr_realtime},
    {"get_gametime", n_get_gametime}, {"wr_frametime", n_wr_frametime},
    {"floatatan", n_floatatan}, {"floatatan2", n_floatatan2}, {"floatasin", n_floatasin}, {"floatacos", n_floatacos},
    {nullptr, nullptr},
};

static const AMX_NATIVE_INFO STRING[] = {
    {"format", n_format},
    {"formatex", n_format},
    {"strlen", n_strlen_},
    {"copy", n_copy},
    {"add", n_add},
    {"equal", n_equal},
    {"equali", n_equali},
    {"contain", n_contain},
    {"containi", n_containi},
    {"str_to_num", n_str_to_num},
    {"str_to_float", n_str_to_float},
    {"num_to_str", n_num_to_str},
    {"float_to_str", n_float_to_str},
    {"strtolower", n_strtolower},
    {"strtoupper", n_strtoupper},
    {"replace", n_replace},
    {"replace_all", n_replace_all},
    {"trim", n_trim},
    {"isdigit", n_isdigit_},
    {"isalpha", n_isalpha_},
    {"isspace", n_isspace_},
    {"isalnum", n_isalnum_},
    {"strbreak", n_strbreak},
    {"parse", n_parse},
    {nullptr, nullptr},
};

int register_core_natives(AMX *amx)   { return amx_Register(amx, CORE, -1); }
int register_string_natives(AMX *amx) { return amx_Register(amx, STRING, -1); }
