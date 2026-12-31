bool wramx_sandbox(const std::string &in, std::string &out);
void wramx_make_dirs(const std::string &file);

struct Vault {
    std::string name, path;
    std::map<std::string, std::pair<std::string, int>> kv;
    int refs = 0;
    bool dirty = false;
};
static std::vector<std::unique_ptr<Vault>> g_vaults;
static std::map<Plugin *, std::vector<int>> g_vaultUsers;
static float g_vaultFlushT;

static std::string vesc(const std::string &s)
{
    std::string o;
    for (char c : s) {
        if (c == '\\') o += "\\\\"; else if (c == '\t') o += "\\t"; else if (c == '\n') o += "\\n"; else if (c == '\r') o += "\\r";
        else o += c;
    }
    return o;
}
static std::string vunesc(const std::string &s)
{
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '\\' || i + 1 >= s.size()) { o += s[i]; continue; }
        char c = s[++i];
        o += c == 't' ? '\t' : c == 'n' ? '\n' : c == 'r' ? '\r' : c;
    }
    return o;
}
static void vault_flush(Vault *v)
{
    if (!v->dirty) return;
    wramx_make_dirs(v->path);
    FILE *f = fopen(v->path.c_str(), "wb");
    if (!f) { g_api->ConPrint("[WRAMX] nvault %s: cannot write %s", v->name.c_str(), v->path.c_str()); return; }
    for (auto &kv : v->kv)
        fprintf(f, "%s\t%s\t%d\n", vesc(kv.first).c_str(), vesc(kv.second.first).c_str(), kv.second.second);
    fclose(f);
    v->dirty = false;
}
static Vault *vault(AMX *amx, cell h)
{
    if (h < 0 || h >= (cell)g_vaults.size() || !g_vaults[(size_t)h] || !g_vaults[(size_t)h]->refs) {
        amx_error(amx, "invalid vault handle %d", (int)h);
        return nullptr;
    }
    return g_vaults[(size_t)h].get();
}
NATIVE(nvault_open)
{
    std::string name = amx_string(amx, P(1)), path;
    if (name.empty() || name.find_first_of("\\/:.") != std::string::npos) return amx_error(amx, "nvault_open: bad name \"%s\"", name.c_str()), -1;
    wramx_sandbox("data/vault/" + name + ".vault", path);
    int h = -1;
    for (size_t i = 0; i < g_vaults.size(); ++i)
        if (g_vaults[i] && !_stricmp(g_vaults[i]->name.c_str(), name.c_str())) h = (int)i;
    if (h < 0) {
        Vault *v = new Vault;
        v->name = name;
        v->path = path;
        if (FILE *f = fopen(path.c_str(), "rb")) {
            char line[4096];
            while (fgets(line, sizeof line, f)) {
                std::string l = line;
                while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) l.pop_back();
                size_t a = l.find('\t'), b = a == std::string::npos ? a : l.find('\t', a + 1);
                if (a == std::string::npos) continue;
                std::string k = vunesc(l.substr(0, a));
                std::string val = vunesc(l.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1));
                int ts = b == std::string::npos ? 0 : atoi(l.c_str() + b + 1);
                v->kv[k] = {val, ts};
            }
            fclose(f);
        }
        for (size_t i = 0; i < g_vaults.size() && h < 0; ++i) if (!g_vaults[i]) { g_vaults[i].reset(v); h = (int)i; }
        if (h < 0) { g_vaults.emplace_back(v); h = (int)g_vaults.size() - 1; }
    }
    g_vaults[(size_t)h]->refs++;
    g_vaultUsers[plugin_of(amx)].push_back(h);
    return h;
}
static void vault_release(int h)
{
    if (h < 0 || h >= (int)g_vaults.size() || !g_vaults[(size_t)h]) return;
    Vault *v = g_vaults[(size_t)h].get();
    vault_flush(v);
    if (--v->refs <= 0) g_vaults[(size_t)h].reset();
}
NATIVE(nvault_close)
{
    Plugin *p = plugin_of(amx);
    auto &mine = g_vaultUsers[p];
    auto it = std::find(mine.begin(), mine.end(), (int)P(1));
    if (it == mine.end()) return amx_error(amx, "nvault_close: vault %d is not open in this plugin", (int)P(1));
    mine.erase(it);
    vault_release((int)P(1));
    return 1;
}

NATIVE(nvault_get)
{
    Vault *v = vault(amx, P(1));
    if (!v) return 0;
    auto it = v->kv.find(amx_string(amx, P(2)));
    if (it == v->kv.end()) return 0;
    const std::string &val = it->second.first;
    if (NUMPARAMS == 2) return (cell)atoi(val.c_str());
    if (NUMPARAMS == 3) { ref_set(amx, P(3), f2c((float)atof(val.c_str()))); return 1; }
    int max = (int)ref_val(amx, P(4));
    amx_set_string(amx, P(3), val, max);
    return (cell)std::min((int)val.size(), max);
}

NATIVE(nvault_lookup)
{
    Vault *v = vault(amx, P(1));
    if (!v) return 0;
    auto it = v->kv.find(amx_string(amx, P(2)));
    if (it == v->kv.end()) return 0;
    amx_set_string(amx, P(3), it->second.first, (int)P(4));
    ref_set(amx, P(5), it->second.second);
    return 1;
}
static int vault_set(AMX *amx, const cell *params, bool permanent)
{
    Vault *v = vault(amx, P(1));
    if (!v) return 0;
    v->kv[amx_string(amx, P(2))] = {amx_string(amx, P(3)), permanent ? 0 : (int)time(nullptr)};
    v->dirty = true;
    return 1;
}
NATIVE(nvault_set)  { return vault_set(amx, params, false); }
NATIVE(nvault_pset) { return vault_set(amx, params, true); }
NATIVE(nvault_remove)
{
    Vault *v = vault(amx, P(1));
    if (!v) return 0;
    if (v->kv.erase(amx_string(amx, P(2)))) v->dirty = true;
    return 1;
}
NATIVE(nvault_touch)
{
    Vault *v = vault(amx, P(1));
    if (!v) return 0;
    std::string k = amx_string(amx, P(2));
    int ts = NUMPARAMS >= 3 && P(3) != -1 ? (int)P(3) : (int)time(nullptr);
    auto it = v->kv.find(k);
    if (it == v->kv.end()) v->kv[k] = {"", ts};
    else it->second.second = ts;
    v->dirty = true;
    return 1;
}
NATIVE(nvault_prune)
{
    Vault *v = vault(amx, P(1));
    if (!v) return 0;
    int n = 0;
    for (auto it = v->kv.begin(); it != v->kv.end();) {
        int ts = it->second.second;
        if (ts != 0 && ts >= P(2) && ts <= P(3)) { it = v->kv.erase(it); ++n; }
        else ++it;
    }
    if (n) v->dirty = true;
    return n;
}

struct Rx { std::regex re; std::smatch m; std::string subject; bool matched = false; };
static Handles<Rx> g_rx;
enum { REGEX_MATCH_FAIL = -2, REGEX_PATTERN_FAIL = -1, REGEX_NO_MATCH = 0 };

static bool rx_build(const std::string &pat, const std::string &flags, std::regex &out, std::string &err)
{
    auto f = std::regex::ECMAScript;
    for (char c : flags) if (c == 'i') f |= std::regex::icase;
    try { out = std::regex(pat, f); return true; }
    catch (const std::regex_error &e) { err = e.what(); return false; }
}

NATIVE(regex_compile)
{
    Rx *r = new Rx;
    std::string err;
    if (!rx_build(amx_string(amx, P(1)), NUMPARAMS >= 5 ? amx_string(amx, P(5)) : "", r->re, err)) {
        delete r;
        if (NUMPARAMS >= 3 && NUMPARAMS >= 4) amx_set_string(amx, P(3), err, (int)P(4));
        if (NUMPARAMS >= 2) ref_set(amx, P(2), 1);
        return REGEX_PATTERN_FAIL;
    }
    return g_rx.add(r, plugin_of(amx));
}

NATIVE(regex_match_c)
{
    Rx *r = g_rx.get(P(2));
    if (!r) return amx_error(amx, "invalid regex handle %d", (int)P(2)), REGEX_MATCH_FAIL;
    r->subject = amx_string(amx, P(1));
    r->matched = std::regex_search(r->subject, r->m, r->re);
    if (NUMPARAMS >= 3) ref_set(amx, P(3), 0);
    return r->matched ? (cell)r->m.size() : REGEX_NO_MATCH;
}

NATIVE(regex_match)
{
    Rx *r = new Rx;
    std::string err;
    if (!rx_build(amx_string(amx, P(2)), NUMPARAMS >= 6 ? amx_string(amx, P(6)) : "", r->re, err)) {
        delete r;
        if (NUMPARAMS >= 5) amx_set_string(amx, P(4), err, (int)P(5));
        return REGEX_PATTERN_FAIL;
    }
    r->subject = amx_string(amx, P(1));
    r->matched = std::regex_search(r->subject, r->m, r->re);
    if (NUMPARAMS >= 3) ref_set(amx, P(3), r->matched ? (cell)r->m.size() : 0);
    if (!r->matched) { delete r; return REGEX_NO_MATCH; }
    return g_rx.add(r, plugin_of(amx));
}

NATIVE(regex_match_simple)
{
    std::regex re;
    std::string err;
    if (!rx_build(amx_string(amx, P(2)), NUMPARAMS >= 3 ? amx_string(amx, P(3)) : "", re, err)) {
        if (NUMPARAMS >= 5) amx_set_string(amx, P(4), err, (int)P(5));
        return REGEX_PATTERN_FAIL;
    }
    std::smatch m;
    std::string s = amx_string(amx, P(1));
    return std::regex_search(s, m, re) ? (cell)m.size() : REGEX_NO_MATCH;
}

NATIVE(regex_substr)
{
    Rx *r = g_rx.get(P(1));
    if (!r) return amx_error(amx, "invalid regex handle %d", (int)P(1));
    if (!r->matched || P(2) < 0 || P(2) >= (cell)r->m.size()) return 0;
    amx_set_string(amx, P(3), r->m[(size_t)P(2)].str(), (int)P(4));
    return 1;
}

NATIVE(regex_replace)
{
    Rx *r = g_rx.get(P(1));
    if (!r) return amx_error(amx, "invalid regex handle %d", (int)P(1));
    std::string s = amx_string(amx, P(2)), rep = amx_string(amx, P(4));
    int n = (int)std::distance(std::sregex_iterator(s.begin(), s.end(), r->re), std::sregex_iterator());
    amx_set_string(amx, P(2), std::regex_replace(s, r->re, rep), (int)P(3));
    return n;
}
NATIVE(regex_free)
{
    cell h = ref_val(amx, P(1));
    g_rx.del(h);
    ref_set(amx, P(1), 0);
    return 1;
}

enum { JSONError = -1, JSONNull = 1, JSONString, JSONNumber, JSONObject, JSONArray, JSONBoolean };
struct JNode {
    int type = JSONNull;
    std::string s;
    double n = 0;
    bool b = false;
    std::vector<std::pair<std::string, std::shared_ptr<JNode>>> obj;
    std::vector<std::shared_ptr<JNode>> arr;
    std::weak_ptr<JNode> parent;
};
using JP = std::shared_ptr<JNode>;
struct JRef { JP node; };
static Handles<JRef> g_json;

static JP jdeep(const JP &src)
{
    JP d = std::make_shared<JNode>(*src);
    d->parent.reset();
    for (auto &kv : d->obj) { kv.second = jdeep(kv.second); kv.second->parent = d; }
    for (auto &e : d->arr) { e = jdeep(e); e->parent = d; }
    return d;
}

struct JParser {
    const std::string &t;
    size_t i = 0;
    bool comments;
    std::string err;
    JParser(const std::string &text, bool c) : t(text), comments(c) {}
    void ws()
    {
        for (;;) {
            while (i < t.size() && isspace((unsigned char)t[i])) ++i;
            if (comments && i + 1 < t.size() && t[i] == '/' && t[i + 1] == '/') { while (i < t.size() && t[i] != '\n') ++i; continue; }
            if (comments && i + 1 < t.size() && t[i] == '/' && t[i + 1] == '*') {
                size_t e = t.find("*/", i + 2);
                i = e == std::string::npos ? t.size() : e + 2;
                continue;
            }
            break;
        }
    }
    bool str(std::string &out)
    {
        if (t[i] != '"') return false;
        ++i;
        while (i < t.size() && t[i] != '"') {
            char c = t[i++];
            if (c != '\\') { out += c; continue; }
            if (i >= t.size()) return false;
            char e = t[i++];
            switch (e) {
            case 'n': out += '\n'; break; case 't': out += '\t'; break; case 'r': out += '\r'; break;
            case 'b': out += '\b'; break; case 'f': out += '\f'; break;
            case 'u': {
                if (i + 4 > t.size()) return false;
                unsigned cp = (unsigned)strtoul(t.substr(i, 4).c_str(), nullptr, 16);
                i += 4;
                if (cp < 0x80) out += (char)cp;
                else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
                else { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
                break;
            }
            default: out += e;
            }
        }
        if (i >= t.size()) return false;
        ++i;
        return true;
    }
    JP value(int depth)
    {
        ws();
        if (i >= t.size() || depth > 200) { err = "unexpected end"; return nullptr; }
        JP n = std::make_shared<JNode>();
        char c = t[i];
        if (c == '{') {
            n->type = JSONObject;
            ++i; ws();
            if (i < t.size() && t[i] == '}') { ++i; return n; }
            for (;;) {
                ws();
                std::string k;
                if (i >= t.size() || !str(k)) { err = "expected a key"; return nullptr; }
                ws();
                if (i >= t.size() || t[i] != ':') { err = "expected ':'"; return nullptr; }
                ++i;
                JP v = value(depth + 1);
                if (!v) return nullptr;
                v->parent = n;
                n->obj.emplace_back(k, v);
                ws();
                if (i < t.size() && t[i] == ',') { ++i; continue; }
                if (i < t.size() && t[i] == '}') { ++i; return n; }
                err = "expected ',' or '}'"; return nullptr;
            }
        }
        if (c == '[') {
            n->type = JSONArray;
            ++i; ws();
            if (i < t.size() && t[i] == ']') { ++i; return n; }
            for (;;) {
                JP v = value(depth + 1);
                if (!v) return nullptr;
                v->parent = n;
                n->arr.push_back(v);
                ws();
                if (i < t.size() && t[i] == ',') { ++i; continue; }
                if (i < t.size() && t[i] == ']') { ++i; return n; }
                err = "expected ',' or ']'"; return nullptr;
            }
        }
        if (c == '"') { n->type = JSONString; if (!str(n->s)) { err = "bad string"; return nullptr; } return n; }
        if (!t.compare(i, 4, "true"))  { n->type = JSONBoolean; n->b = true; i += 4; return n; }
        if (!t.compare(i, 5, "false")) { n->type = JSONBoolean; i += 5; return n; }
        if (!t.compare(i, 4, "null"))  { i += 4; return n; }
        char *end = nullptr;
        n->n = strtod(t.c_str() + i, &end);
        if (end == t.c_str() + i) { err = "unexpected character"; return nullptr; }
        n->type = JSONNumber;
        i = (size_t)(end - t.c_str());
        return n;
    }
};

static void jesc(std::string &o, const std::string &s)
{
    o += '"';
    for (unsigned char c : s) {
        if (c == '"') o += "\\\""; else if (c == '\\') o += "\\\\"; else if (c == '\n') o += "\\n";
        else if (c == '\t') o += "\\t"; else if (c == '\r') o += "\\r";
        else if (c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b; }
        else o += (char)c;
    }
    o += '"';
}
static void jser(std::string &o, const JNode &n, bool pretty, int ind)
{
    auto nl = [&](int k) { if (pretty) { o += '\n'; o.append((size_t)k * 4, ' '); } };
    switch (n.type) {
    case JSONString: jesc(o, n.s); break;
    case JSONBoolean: o += n.b ? "true" : "false"; break;
    case JSONNumber: {
        char b[64];
        if (std::fabs(n.n) < 1e15 && n.n == std::floor(n.n)) snprintf(b, sizeof b, "%lld", (long long)n.n);
        else snprintf(b, sizeof b, "%.9g", n.n);
        o += b;
        break;
    }
    case JSONObject:
        o += '{';
        for (size_t k = 0; k < n.obj.size(); ++k) {
            if (k) o += ',';
            nl(ind + 1);
            jesc(o, n.obj[k].first);
            o += pretty ? ": " : ":";
            jser(o, *n.obj[k].second, pretty, ind + 1);
        }
        if (!n.obj.empty()) nl(ind);
        o += '}';
        break;
    case JSONArray:
        o += '[';
        for (size_t k = 0; k < n.arr.size(); ++k) {
            if (k) o += ',';
            nl(ind + 1);
            jser(o, *n.arr[k], pretty, ind + 1);
        }
        if (!n.arr.empty()) nl(ind);
        o += ']';
        break;
    default: o += "null";
    }
}

static JP jget(AMX *amx, cell h, int want = 0)
{
    JRef *r = g_json.get(h);
    if (!r) { amx_error(amx, "invalid JSON handle %d", (int)h); return nullptr; }
    if (want && r->node->type != want) {
        static const char *names[] = { "?", "null", "string", "number", "object", "array", "boolean" };
        amx_error(amx, "JSON handle %d is a %s, not a %s", (int)h, names[r->node->type], names[want]);
        return nullptr;
    }
    return r->node;
}
static cell jnew(AMX *amx, const JP &n) { return n ? g_json.add(new JRef{n}, plugin_of(amx)) : -1; }
static JP jmake(int type) { JP n = std::make_shared<JNode>(); n->type = type; return n; }

static JP jfind(const JP &o, const std::string &name, bool dot, JP *parentOut = nullptr, std::string *lastOut = nullptr, bool create = false)
{
    JP cur = o;
    size_t pos = 0;
    for (;;) {
        size_t d = dot ? name.find('.', pos) : std::string::npos;
        std::string part = name.substr(pos, d == std::string::npos ? std::string::npos : d - pos);
        if (d == std::string::npos) {
            if (parentOut) *parentOut = cur;
            if (lastOut) *lastOut = part;
            if (cur->type != JSONObject) return nullptr;
            for (auto &kv : cur->obj) if (kv.first == part) return kv.second;
            return nullptr;
        }
        if (cur->type != JSONObject) return nullptr;
        JP next;
        for (auto &kv : cur->obj) if (kv.first == part) next = kv.second;
        if (!next) {
            if (!create) return nullptr;
            next = jmake(JSONObject);
            next->parent = cur;
            cur->obj.emplace_back(part, next);
        }
        cur = next;
        pos = d + 1;
    }
}
static bool jset(const JP &o, const std::string &name, bool dot, const JP &v)
{
    JP parent;
    std::string last;
    jfind(o, name, dot, &parent, &last, true);
    if (!parent || parent->type != JSONObject) return false;
    v->parent = parent;
    for (auto &kv : parent->obj) if (kv.first == last) { kv.second = v; return true; }
    parent->obj.emplace_back(last, v);
    return true;
}
static void jstr_out(AMX *amx, cell buf, int max, const JP &n)
{
    amx_set_string(amx, buf, n && n->type == JSONString ? n->s : std::string(), max);
}
static cell jnum(const JP &n)  { return n && (n->type == JSONNumber) ? (cell)n->n : 0; }
static cell jreal(const JP &n) { return f2c(n && n->type == JSONNumber ? (float)n->n : 0.0f); }
static cell jbool(const JP &n) { return n && n->type == JSONBoolean && n->b; }
static bool dotp(const cell *params, int i) { return NUMPARAMS >= i && P(i); }

NATIVE(json_parse)
{
    std::string text = amx_string(amx, P(1));
    if (NUMPARAMS >= 2 && P(2)) {
        std::string path;
        if (!wramx_sandbox(text, path)) return amx_error(amx, "json_parse: bad path %s", text.c_str()), -1;
        FILE *f = fopen(path.c_str(), "rb");
        if (!f) return -1;
        text.clear();
        char b[4096]; size_t n;
        while ((n = fread(b, 1, sizeof b, f)) > 0) text.append(b, n);
        fclose(f);
    }
    JParser jp(text, NUMPARAMS >= 3 && P(3));
    JP root = jp.value(0);
    if (root) { jp.ws(); if (jp.i != text.size()) { jp.err = "text after the value"; root = nullptr; } }
    if (!root) { g_api->ConPrint("[WRAMX] json_parse: %s at offset %u", jp.err.c_str(), (unsigned)jp.i); return -1; }
    return jnew(amx, root);
}
static bool jequal(const JNode &a, const JNode &b)
{
    if (a.type != b.type) return false;
    switch (a.type) {
    case JSONString: return a.s == b.s;
    case JSONNumber: return std::fabs(a.n - b.n) < 1e-9;
    case JSONBoolean: return a.b == b.b;
    case JSONArray:
        if (a.arr.size() != b.arr.size()) return false;
        for (size_t i = 0; i < a.arr.size(); ++i) if (!jequal(*a.arr[i], *b.arr[i])) return false;
        return true;
    case JSONObject:
        if (a.obj.size() != b.obj.size()) return false;
        for (auto &kv : a.obj) {
            bool found = false;
            for (auto &kw : b.obj) if (kw.first == kv.first) { found = jequal(*kv.second, *kw.second); break; }
            if (!found) return false;
        }
        return true;
    }
    return true;
}
NATIVE(json_equals) { JP a = jget(amx, P(1)), b = jget(amx, P(2)); return a && b && jequal(*a, *b); }
NATIVE(json_get_parent) { JP n = jget(amx, P(1)); JP p = n ? n->parent.lock() : nullptr; return p ? jnew(amx, p) : -1; }
NATIVE(json_get_type)   { JRef *r = g_json.get(P(1)); return r ? r->node->type : JSONError; }
NATIVE(json_init_object) { return jnew(amx, jmake(JSONObject)); }
NATIVE(json_init_array)  { return jnew(amx, jmake(JSONArray)); }
NATIVE(json_init_string) { JP n = jmake(JSONString); n->s = amx_string(amx, P(1)); return jnew(amx, n); }
NATIVE(json_init_number) { JP n = jmake(JSONNumber); n->n = (double)P(1); return jnew(amx, n); }
NATIVE(json_init_real)   { JP n = jmake(JSONNumber); n->n = (double)c2f(P(1)); return jnew(amx, n); }
NATIVE(json_init_bool)   { JP n = jmake(JSONBoolean); n->b = P(1) != 0; return jnew(amx, n); }
NATIVE(json_init_null)   { return jnew(amx, jmake(JSONNull)); }
NATIVE(json_deep_copy)   { JP n = jget(amx, P(1)); return n ? jnew(amx, jdeep(n)) : -1; }
NATIVE(json_free)
{
    cell h = ref_val(amx, P(1));
    bool ok = g_json.del(h);
    ref_set(amx, P(1), -1);
    return ok;
}
NATIVE(json_get_string) { JP n = jget(amx, P(1)); jstr_out(amx, P(2), (int)P(3), n); return n && n->type == JSONString ? (cell)std::min((int)n->s.size(), (int)P(3)) : 0; }
NATIVE(json_get_number) { return jnum(jget(amx, P(1))); }
NATIVE(json_get_real)   { return jreal(jget(amx, P(1))); }
NATIVE(json_get_bool)   { return jbool(jget(amx, P(1))); }

static JP jat(AMX *amx, cell h, cell i)
{
    JP a = jget(amx, h, JSONArray);
    if (!a) return nullptr;
    if (i < 0 || i >= (cell)a->arr.size()) { amx_error(amx, "JSON array index %d out of bounds (%d)", (int)i, (int)a->arr.size()); return nullptr; }
    return a->arr[(size_t)i];
}
NATIVE(json_array_get_value)  { JP n = jat(amx, P(1), P(2)); return n ? jnew(amx, n) : -1; }
NATIVE(json_array_get_string) { JP n = jat(amx, P(1), P(2)); jstr_out(amx, P(3), (int)P(4), n); return n && n->type == JSONString; }
NATIVE(json_array_get_number) { return jnum(jat(amx, P(1), P(2))); }
NATIVE(json_array_get_real)   { return jreal(jat(amx, P(1), P(2))); }
NATIVE(json_array_get_bool)   { return jbool(jat(amx, P(1), P(2))); }
NATIVE(json_array_get_count)  { JP a = jget(amx, P(1), JSONArray); return a ? (cell)a->arr.size() : 0; }

static JP jval_from(AMX *amx, int kind, cell v)
{
    switch (kind) {
    case 0: { JP n = jget(amx, v); return n ? jdeep(n) : nullptr; }
    case 1: { JP n = jmake(JSONString); n->s = amx_string(amx, v); return n; }
    case 2: { JP n = jmake(JSONNumber); n->n = (double)v; return n; }
    case 3: { JP n = jmake(JSONNumber); n->n = (double)c2f(v); return n; }
    case 4: { JP n = jmake(JSONBoolean); n->b = v != 0; return n; }
    }
    return jmake(JSONNull);
}
static cell jarr_replace(AMX *amx, const cell *params, int kind)
{
    JP a = jget(amx, P(1), JSONArray);
    if (!a) return 0;
    if (P(2) < 0 || P(2) >= (cell)a->arr.size()) return 0;
    JP v = jval_from(amx, kind, kind == 5 ? 0 : P(3));
    if (!v) return 0;
    v->parent = a;
    a->arr[(size_t)P(2)] = v;
    return 1;
}
static cell jarr_append(AMX *amx, const cell *params, int kind)
{
    JP a = jget(amx, P(1), JSONArray);
    if (!a) return 0;
    JP v = jval_from(amx, kind, kind == 5 ? 0 : P(2));
    if (!v) return 0;
    v->parent = a;
    a->arr.push_back(v);
    return 1;
}
NATIVE(json_array_replace_value)  { return jarr_replace(amx, params, 0); }
NATIVE(json_array_replace_string) { return jarr_replace(amx, params, 1); }
NATIVE(json_array_replace_number) { return jarr_replace(amx, params, 2); }
NATIVE(json_array_replace_real)   { return jarr_replace(amx, params, 3); }
NATIVE(json_array_replace_bool)   { return jarr_replace(amx, params, 4); }
NATIVE(json_array_replace_null)   { return jarr_replace(amx, params, 5); }
NATIVE(json_array_append_value)   { return jarr_append(amx, params, 0); }
NATIVE(json_array_append_string)  { return jarr_append(amx, params, 1); }
NATIVE(json_array_append_number)  { return jarr_append(amx, params, 2); }
NATIVE(json_array_append_real)    { return jarr_append(amx, params, 3); }
NATIVE(json_array_append_bool)    { return jarr_append(amx, params, 4); }
NATIVE(json_array_append_null)    { return jarr_append(amx, params, 5); }
NATIVE(json_array_remove)
{
    JP a = jget(amx, P(1), JSONArray);
    if (!a || P(2) < 0 || P(2) >= (cell)a->arr.size()) return 0;
    a->arr.erase(a->arr.begin() + (long)P(2));
    return 1;
}
NATIVE(json_array_clear) { JP a = jget(amx, P(1), JSONArray); if (a) a->arr.clear(); return a != nullptr; }

static JP jobj(AMX *amx, const cell *params, int dotIdx)
{
    JP o = jget(amx, P(1), JSONObject);
    return o ? jfind(o, amx_string(amx, P(2)), dotp(params, dotIdx)) : nullptr;
}
NATIVE(json_object_get_value)  { JP n = jobj(amx, params, 3); return n ? jnew(amx, n) : -1; }
NATIVE(json_object_get_string) { JP n = jobj(amx, params, 5); jstr_out(amx, P(3), (int)P(4), n); return n && n->type == JSONString ? (cell)std::min((int)n->s.size(), (int)P(4)) : 0; }
NATIVE(json_object_get_number) { return jnum(jobj(amx, params, 3)); }
NATIVE(json_object_get_real)   { return jreal(jobj(amx, params, 3)); }
NATIVE(json_object_get_bool)   { return jbool(jobj(amx, params, 3)); }
NATIVE(json_object_get_count)  { JP o = jget(amx, P(1), JSONObject); return o ? (cell)o->obj.size() : 0; }
NATIVE(json_object_get_name)
{
    JP o = jget(amx, P(1), JSONObject);
    if (!o || P(2) < 0 || P(2) >= (cell)o->obj.size()) return 0;
    amx_set_string(amx, P(3), o->obj[(size_t)P(2)].first, (int)P(4));
    return (cell)std::min((int)o->obj[(size_t)P(2)].first.size(), (int)P(4));
}
NATIVE(json_object_get_value_at)
{
    JP o = jget(amx, P(1), JSONObject);
    if (!o || P(2) < 0 || P(2) >= (cell)o->obj.size()) return -1;
    return jnew(amx, o->obj[(size_t)P(2)].second);
}

NATIVE(json_object_has_value)
{
    JP n = jobj(amx, params, 4);
    if (!n) return 0;
    return NUMPARAMS < 3 || P(3) == JSONError || P(3) == n->type;
}
static cell jobj_set(AMX *amx, const cell *params, int kind)
{
    JP o = jget(amx, P(1), JSONObject);
    if (!o) return 0;
    int dotIdx = kind == 5 ? 3 : 4;
    JP v = jval_from(amx, kind, kind == 5 ? 0 : P(3));
    return v && jset(o, amx_string(amx, P(2)), dotp(params, dotIdx), v);
}
NATIVE(json_object_set_value)  { return jobj_set(amx, params, 0); }
NATIVE(json_object_set_string) { return jobj_set(amx, params, 1); }
NATIVE(json_object_set_number) { return jobj_set(amx, params, 2); }
NATIVE(json_object_set_real)   { return jobj_set(amx, params, 3); }
NATIVE(json_object_set_bool)   { return jobj_set(amx, params, 4); }
NATIVE(json_object_set_null)   { return jobj_set(amx, params, 5); }
NATIVE(json_object_remove)
{
    JP o = jget(amx, P(1), JSONObject);
    if (!o) return 0;
    JP parent;
    std::string last;
    jfind(o, amx_string(amx, P(2)), dotp(params, 3), &parent, &last);
    if (!parent || parent->type != JSONObject) return 0;
    for (size_t i = 0; i < parent->obj.size(); ++i)
        if (parent->obj[i].first == last) { parent->obj.erase(parent->obj.begin() + (long)i); return 1; }
    return 0;
}
NATIVE(json_object_clear) { JP o = jget(amx, P(1), JSONObject); if (o) o->obj.clear(); return o != nullptr; }
NATIVE(json_serial_size)
{
    JP n = jget(amx, P(1));
    if (!n) return 0;
    std::string o;
    jser(o, *n, NUMPARAMS >= 2 && P(2), 0);
    return (cell)o.size() + (NUMPARAMS >= 3 && P(3) ? 1 : 0);
}
NATIVE(json_serial_to_string)
{
    JP n = jget(amx, P(1));
    if (!n) return 0;
    std::string o;
    jser(o, *n, NUMPARAMS >= 4 && P(4), 0);
    amx_set_string(amx, P(2), o, (int)P(3));
    return (cell)std::min((int)o.size(), (int)P(3));
}
NATIVE(json_serial_to_file)
{
    JP n = jget(amx, P(1));
    std::string path;
    if (!n || !wramx_sandbox(amx_string(amx, P(2)), path)) return 0;
    std::string o;
    jser(o, *n, NUMPARAMS >= 3 && P(3), 0);
    wramx_make_dirs(path);
    FILE *f = fopen(path.c_str(), "wb");
    if (!f) return 0;
    fwrite(o.data(), 1, o.size(), f);
    fclose(f);
    return 1;
}

static std::map<std::string, std::map<std::string, std::string>> g_lang;
static std::vector<std::string> g_dicts;
static int g_langCvar;

static std::string lang_unescape(const std::string &s)
{
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '^' || i + 1 >= s.size()) { o += s[i]; continue; }
        char c = s[++i];
        o += c == 'n' ? '\n' : c == 't' ? '\t' : c;
    }
    return o;
}
static bool load_dictionary(const std::string &file)
{
    std::string path;
    if (!wramx_sandbox("data/lang/" + file, path)) return false;
    FILE *f = fopen(path.c_str(), "rb");
    if (!f) return false;
    char line[2048];
    std::string lang = "en";
    while (fgets(line, sizeof line, f)) {
        std::string l = line;
        while (!l.empty() && (l.back() == '\n' || l.back() == '\r' || l.back() == ' ')) l.pop_back();
        size_t s = l.find_first_not_of(" \t");
        if (s == std::string::npos) continue;
        l = l.substr(s);
        if (l[0] == ';' || (l.size() > 1 && l[0] == '/' && l[1] == '/')) continue;
        if (l[0] == '[') { size_t e = l.find(']'); lang = l.substr(1, e == std::string::npos ? std::string::npos : e - 1); continue; }
        size_t eq = l.find('=');
        if (eq == std::string::npos) continue;
        std::string k = l.substr(0, eq), v = eq + 1 < l.size() ? l.substr(eq + 1) : "";
        while (!k.empty() && (k.back() == ' ' || k.back() == '\t')) k.pop_back();
        size_t vs = v.find_first_not_of(" \t");
        v = vs == std::string::npos ? "" : v.substr(vs);
        for (char &c : lang) c = (char)tolower((unsigned char)c);
        g_lang[lang][k] = lang_unescape(v);
    }
    fclose(f);
    return true;
}
static std::string server_lang()
{
    if (!g_langCvar) g_langCvar = g_api->CvarRegister("amx_language", "en", 1, "language of %L translations (en, de, ru ...)");
    std::string l = g_langCvar ? g_api->CvarGetString(g_langCvar) : "en";
    for (char &c : l) c = (char)tolower((unsigned char)c);
    return l;
}
std::string lang_translate(int langId, const std::string &key)
{
    (void)langId;
    std::string l = server_lang();
    for (const std::string &tryLang : { l, std::string("en") }) {
        auto it = g_lang.find(tryLang);
        if (it == g_lang.end()) continue;
        auto k = it->second.find(key);
        if (k != it->second.end()) return k->second;
    }
    return "ML_NOTFOUND: " + key;
}
NATIVE(register_dictionary)
{
    std::string f = amx_string(amx, P(1));
    for (auto &d : g_dicts) if (!_stricmp(d.c_str(), f.c_str())) return 1;
    if (!load_dictionary(f)) { g_api->ConPrint("[WRAMX] register_dictionary: wramx/data/lang/%s not found", f.c_str()); return 0; }
    g_dicts.push_back(f);
    return 1;
}
NATIVE(lang_exists)  { return g_lang.count([&] { std::string l = amx_string(amx, P(1)); for (char &c : l) c = (char)tolower((unsigned char)c); return l; }()) > 0; }
NATIVE(LookupLangKey)
{
    std::string t = lang_translate(0, amx_string(amx, P(3)));
    amx_set_string(amx, P(1), t, (int)P(2));
    return t.rfind("ML_NOTFOUND", 0) != 0;
}

static int cmp_impl(const std::string &a, const std::string &b, size_t n, bool icase)
{
    for (size_t i = 0; i < n; ++i) {
        int x = i < a.size() ? (unsigned char)a[i] : 0, y = i < b.size() ? (unsigned char)b[i] : 0;
        if (icase) { x = tolower(x); y = tolower(y); }
        if (x != y) return x < y ? -1 : 1;
        if (!x) return 0;
    }
    return 0;
}
NATIVE(strcmp)  { std::string a = amx_string(amx, P(1)), b = amx_string(amx, P(2)); return cmp_impl(a, b, std::max(a.size(), b.size()) + 1, NUMPARAMS >= 3 && P(3)); }
NATIVE(strncmp) { return cmp_impl(amx_string(amx, P(1)), amx_string(amx, P(2)), (size_t)std::max<cell>(P(3), 0), NUMPARAMS >= 4 && P(4)); }

NATIVE(vformat)
{
    AMX_HEADER *hdr = (AMX_HEADER *)amx->base;
    unsigned char *data = amx->data ? amx->data : amx->base + hdr->dat;
    cell *frame = (cell *)(data + amx->frm);
    cell nbytes = frame[2];
    if (nbytes < 0 || nbytes > 4096) return amx_error(amx, "vformat: no arguments to format");
    std::vector<cell> fp((size_t)(1 + nbytes / (cell)sizeof(cell)));
    fp[0] = nbytes;

    for (size_t i = 1; i < fp.size(); ++i) fp[i] = (cell)(intptr_t)(data + frame[2 + i]);
    std::string s = amx_format_with(amx, fp.data(), amx_string(amx, P(3)), (int)P(4));
    amx_set_string(amx, P(1), s, (int)P(2));
    return (cell)std::min((int)s.size(), (int)P(2));
}

void amxx_frame(float dt)
{
    cvars_poll();
    g_vaultFlushT += dt;
    if (g_vaultFlushT >= 2.0f) {
        g_vaultFlushT = 0.0f;
        for (auto &v : g_vaults) if (v) vault_flush(v.get());
    }
}
void amxx_flush()
{
    for (auto &v : g_vaults) if (v) vault_flush(v.get());
}
void amxx_remove_plugin(Plugin *p)
{
    g_arrays.drop(p); g_tries.drop(p); g_snaps.drop(p); g_packs.drop(p); g_stacks.drop(p);
    g_fwds.drop(p); g_rx.drop(p); g_json.drop(p); g_cvhooks.drop(p);
    for (size_t i = 0; i < g_binds.size();) {
        if (g_binds[i].plugin == p) g_binds.erase(g_binds.begin() + (long)i);
        else ++i;
    }
    for (int h : g_vaultUsers[p]) vault_release(h);
    g_vaultUsers.erase(p);
    g_nativeFilter.erase(p);
    if (g_cf.active && (g_cf.target == p || plugin_of(g_cf.caller) == p)) g_cf.active = false;
}

static const AMX_NATIVE_INFO g_natives[] = {

    {"ArrayCreate", n_ArrayCreate}, {"ArrayClone", n_ArrayClone}, {"ArrayClear", n_ArrayClear}, {"ArraySize", n_ArraySize},
    {"ArrayResize", n_ArrayResize}, {"ArrayGetArray", n_ArrayGetArray}, {"ArrayGetCell", n_ArrayGetCell},
    {"ArrayGetString", n_ArrayGetString}, {"ArraySetArray", n_ArraySetArray}, {"ArraySetCell", n_ArraySetCell},
    {"ArraySetString", n_ArraySetString}, {"ArrayPushArray", n_ArrayPushArray}, {"ArrayPushCell", n_ArrayPushCell},
    {"ArrayPushString", n_ArrayPushString}, {"ArrayInsertCellAfter", n_ArrayInsertCellAfter},
    {"ArrayInsertCellBefore", n_ArrayInsertCellBefore}, {"ArrayInsertStringAfter", n_ArrayInsertStringAfter},
    {"ArrayInsertStringBefore", n_ArrayInsertStringBefore}, {"ArrayInsertArrayAfter", n_ArrayInsertArrayAfter},
    {"ArrayInsertArrayBefore", n_ArrayInsertArrayBefore}, {"ArraySwap", n_ArraySwap}, {"ArrayDeleteItem", n_ArrayDeleteItem},
    {"ArrayFindString", n_ArrayFindString}, {"ArrayFindValue", n_ArrayFindValue}, {"ArrayDestroy", n_ArrayDestroy},
    {"ArraySort", n_ArraySort}, {"ArraySortEx", n_ArraySortEx},

    {"TrieCreate", n_TrieCreate}, {"TrieClear", n_TrieClear}, {"TrieGetSize", n_TrieGetSize}, {"TrieSetCell", n_TrieSetCell},
    {"TrieSetString", n_TrieSetString}, {"TrieSetArray", n_TrieSetArray}, {"TrieGetCell", n_TrieGetCell},
    {"TrieGetString", n_TrieGetString}, {"TrieGetArray", n_TrieGetArray}, {"TrieDeleteKey", n_TrieDeleteKey},
    {"TrieKeyExists", n_TrieKeyExists}, {"TrieDestroy", n_TrieDestroy}, {"TrieSnapshotCreate", n_TrieSnapshotCreate},
    {"TrieSnapshotLength", n_TrieSnapshotLength}, {"TrieSnapshotKeyBufferSize", n_TrieSnapshotKeyBufferSize},
    {"TrieSnapshotGetKey", n_TrieSnapshotGetKey}, {"TrieSnapshotDestroy", n_TrieSnapshotDestroy},

    {"CreateDataPack", n_CreateDataPack}, {"WritePackCell", n_WritePackCell}, {"WritePackFloat", n_WritePackFloat},
    {"WritePackString", n_WritePackString}, {"ReadPackCell", n_ReadPackCell}, {"ReadPackFloat", n_ReadPackFloat},
    {"ReadPackString", n_ReadPackString}, {"ResetPack", n_ResetPack}, {"GetPackPosition", n_GetPackPosition},
    {"SetPackPosition", n_SetPackPosition}, {"IsPackEnded", n_IsPackEnded}, {"DestroyDataPack", n_DestroyDataPack},

    {"CreateStack", n_CreateStack}, {"PushStackCell", n_PushStackCell}, {"PushStackString", n_PushStackString},
    {"PushStackArray", n_PushStackArray}, {"PopStackCell", n_PopStackCell}, {"PopStackString", n_PopStackString},
    {"PopStackArray", n_PopStackArray}, {"IsStackEmpty", n_IsStackEmpty}, {"DestroyStack", n_DestroyStack},

    {"CreateMultiForward", n_CreateMultiForward}, {"CreateOneForward", n_CreateOneForward}, {"PrepareArray", n_PrepareArray},
    {"ExecuteForward", n_ExecuteForward}, {"DestroyForward", n_DestroyForward},
    {"register_native", n_register_native}, {"set_native_filter", n_set_native_filter}, {"register_library", n_register_library}, {"LibraryExists", n_LibraryExists},
    {"get_param", n_get_param}, {"get_param_f", n_get_param_f}, {"get_param_byref", n_get_param_byref},
    {"get_float_byref", n_get_float_byref}, {"set_param_byref", n_set_param_byref}, {"set_float_byref", n_set_float_byref},
    {"get_string", n_get_string}, {"set_string", n_set_string}, {"get_array", n_get_array}, {"set_array", n_set_array},
    {"get_array_f", n_get_array}, {"set_array_f", n_set_array}, {"param_convert", n_param_convert}, {"vdformat", n_vdformat},
    {"callfunc_begin", n_callfunc_begin}, {"callfunc_begin_i", n_callfunc_begin_i}, {"get_func_id", n_get_func_id},
    {"callfunc_push_int", n_callfunc_push_int}, {"callfunc_push_float", n_callfunc_push_float},
    {"callfunc_push_intrf", n_callfunc_push_intrf}, {"callfunc_push_floatrf", n_callfunc_push_floatrf},
    {"callfunc_push_str", n_callfunc_push_str}, {"callfunc_push_array", n_callfunc_push_array}, {"callfunc_end", n_callfunc_end},
    {"get_plugin", n_get_plugin}, {"find_plugin_byfile", n_find_plugin_byfile},

    {"hook_cvar_change", n_hook_cvar_change}, {"disable_cvar_hook", n_disable_cvar_hook}, {"enable_cvar_hook", n_enable_cvar_hook},
    {"bind_pcvar_num", n_bind_pcvar_num}, {"bind_pcvar_float", n_bind_pcvar_float}, {"bind_pcvar_string", n_bind_pcvar_string},

    {"nvault_open", n_nvault_open}, {"nvault_close", n_nvault_close}, {"nvault_get", n_nvault_get}, {"nvault_lookup", n_nvault_lookup},
    {"nvault_set", n_nvault_set}, {"nvault_pset", n_nvault_pset}, {"nvault_remove", n_nvault_remove},
    {"nvault_touch", n_nvault_touch}, {"nvault_prune", n_nvault_prune},

    {"regex_compile", n_regex_compile}, {"regex_match_c", n_regex_match_c}, {"regex_match", n_regex_match},
    {"regex_match_simple", n_regex_match_simple}, {"regex_substr", n_regex_substr}, {"regex_replace", n_regex_replace},
    {"regex_free", n_regex_free},

    {"json_parse", n_json_parse}, {"json_equals", n_json_equals}, {"json_get_parent", n_json_get_parent},
    {"json_get_type", n_json_get_type}, {"json_init_object", n_json_init_object}, {"json_init_array", n_json_init_array},
    {"json_init_string", n_json_init_string}, {"json_init_number", n_json_init_number}, {"json_init_real", n_json_init_real},
    {"json_init_bool", n_json_init_bool}, {"json_init_null", n_json_init_null}, {"json_deep_copy", n_json_deep_copy},
    {"json_free", n_json_free}, {"json_get_string", n_json_get_string}, {"json_get_number", n_json_get_number},
    {"json_get_real", n_json_get_real}, {"json_get_bool", n_json_get_bool},
    {"json_array_get_value", n_json_array_get_value}, {"json_array_get_string", n_json_array_get_string},
    {"json_array_get_number", n_json_array_get_number}, {"json_array_get_real", n_json_array_get_real},
    {"json_array_get_bool", n_json_array_get_bool}, {"json_array_get_count", n_json_array_get_count},
    {"json_array_replace_value", n_json_array_replace_value}, {"json_array_replace_string", n_json_array_replace_string},
    {"json_array_replace_number", n_json_array_replace_number}, {"json_array_replace_real", n_json_array_replace_real},
    {"json_array_replace_bool", n_json_array_replace_bool}, {"json_array_replace_null", n_json_array_replace_null},
    {"json_array_append_value", n_json_array_append_value}, {"json_array_append_string", n_json_array_append_string},
    {"json_array_append_number", n_json_array_append_number}, {"json_array_append_real", n_json_array_append_real},
    {"json_array_append_bool", n_json_array_append_bool}, {"json_array_append_null", n_json_array_append_null},
    {"json_array_remove", n_json_array_remove}, {"json_array_clear", n_json_array_clear},
    {"json_object_get_value", n_json_object_get_value}, {"json_object_get_string", n_json_object_get_string},
    {"json_object_get_number", n_json_object_get_number}, {"json_object_get_real", n_json_object_get_real},
    {"json_object_get_bool", n_json_object_get_bool}, {"json_object_get_count", n_json_object_get_count},
    {"json_object_get_name", n_json_object_get_name}, {"json_object_get_value_at", n_json_object_get_value_at},
    {"json_object_has_value", n_json_object_has_value}, {"json_object_set_value", n_json_object_set_value},
    {"json_object_set_string", n_json_object_set_string}, {"json_object_set_number", n_json_object_set_number},
    {"json_object_set_real", n_json_object_set_real}, {"json_object_set_bool", n_json_object_set_bool},
    {"json_object_set_null", n_json_object_set_null}, {"json_object_remove", n_json_object_remove},
    {"json_object_clear", n_json_object_clear}, {"json_serial_size", n_json_serial_size},
    {"json_serial_to_string", n_json_serial_to_string}, {"json_serial_to_file", n_json_serial_to_file},

    {"vformat", n_vformat}, {"strcmp", n_strcmp}, {"strncmp", n_strncmp},
    {"register_dictionary", n_register_dictionary}, {"lang_exists", n_lang_exists}, {"LookupLangKey", n_LookupLangKey},
    {nullptr, nullptr}
};

int register_amxx_natives(AMX *amx)
{
    return amx_Register(amx, g_natives, -1);
}
