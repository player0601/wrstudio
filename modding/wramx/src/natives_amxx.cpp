#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <ctime>
#include <map>
#include <memory>
#include <regex>
#include <algorithm>
#include <utility>
#include <array>
#include "wramx.h"
extern "C" {
#include "amxaux.h"
}

#define NATIVE(name) static cell AMX_NATIVE_CALL n_##name(AMX *amx, const cell *params)
#define P(i) params[i]
#define NUMPARAMS ((int)(params[0] / (cell)sizeof(cell)))

static cell *ref(AMX *amx, cell a) { return amx_Address(amx, a); }
static cell  ref_val(AMX *amx, cell a) { cell *c = amx_Address(amx, a); return c ? *c : 0; }
static void  ref_set(AMX *amx, cell a, cell v) { if (cell *c = amx_Address(amx, a)) *c = v; }

template <class T> struct Handles {
    struct E { std::unique_ptr<T> obj; Plugin *owner; };
    std::vector<E> v;
    int add(T *o, Plugin *p)
    {
        for (size_t i = 0; i < v.size(); ++i)
            if (!v[i].obj) { v[i].obj.reset(o); v[i].owner = p; return (int)i + 1; }
        v.push_back(E{std::unique_ptr<T>(o), p});
        return (int)v.size();
    }
    T *get(cell h) const { return (h >= 1 && h <= (cell)v.size()) ? v[(size_t)h - 1].obj.get() : nullptr; }
    bool del(cell h) { if (!get(h)) return false; v[(size_t)h - 1].obj.reset(); return true; }
    void drop(Plugin *p) { for (auto &e : v) if (e.obj && e.owner == p) e.obj.reset(); }
};

struct CellArray {
    int size;
    std::vector<cell> d;
    int count() const { return (int)(d.size() / (size_t)size); }
    cell *at(int i) { return &d[(size_t)i * (size_t)size]; }
};
static Handles<CellArray> g_arrays;

static CellArray *arr(AMX *amx, cell h)
{
    CellArray *a = g_arrays.get(h);
    if (!a) amx_error(amx, "invalid array handle %d", (int)h);
    return a;
}
static bool arr_index(AMX *amx, CellArray *a, cell i)
{
    if (i >= 0 && i < a->count()) return true;
    amx_error(amx, "array index %d out of bounds (size %d)", (int)i, a->count());
    return false;
}

static void put_string(CellArray *a, cell *dst, AMX *amx, cell src)
{
    std::string s = amx_string(amx, src);
    int n = std::min((int)s.size(), a->size - 1);
    for (int i = 0; i < n; ++i) dst[i] = (unsigned char)s[(size_t)i];
    for (int i = n; i < a->size; ++i) dst[i] = 0;
}
static void put_array(CellArray *a, cell *dst, AMX *amx, cell src, int size)
{
    if (size < 0 || size > a->size) size = a->size;
    cell *s = ref(amx, src);
    for (int i = 0; i < a->size; ++i) dst[i] = (s && i < size) ? s[i] : 0;
}
static int insert_at(CellArray *a, int i)
{
    a->d.insert(a->d.begin() + (long)i * a->size, (size_t)a->size, 0);
    return i;
}

NATIVE(ArrayCreate)
{
    int size = NUMPARAMS >= 1 ? (int)P(1) : 1;
    if (size < 1) return amx_error(amx, "invalid cellsize %d", size);
    CellArray *a = new CellArray{size, {}};
    a->d.reserve((size_t)size * (size_t)(NUMPARAMS >= 2 && P(2) > 0 ? P(2) : 32));
    return g_arrays.add(a, plugin_of(amx));
}
NATIVE(ArrayClone)    { CellArray *a = arr(amx, P(1)); return a ? g_arrays.add(new CellArray(*a), plugin_of(amx)) : 0; }
NATIVE(ArrayClear)    { if (CellArray *a = arr(amx, P(1))) a->d.clear(); return 0; }
NATIVE(ArraySize)     { CellArray *a = arr(amx, P(1)); return a ? a->count() : 0; }
NATIVE(ArrayResize)
{
    CellArray *a = arr(amx, P(1));
    if (!a || P(2) < 0) return 0;
    a->d.resize((size_t)P(2) * (size_t)a->size, 0);
    return 1;
}
NATIVE(ArrayGetArray)
{
    CellArray *a = arr(amx, P(1));
    if (!a || !arr_index(amx, a, P(2))) return 0;
    int n = NUMPARAMS >= 4 && P(4) >= 0 && P(4) < a->size ? (int)P(4) : a->size;
    cell *out = ref(amx, P(3));
    if (out) memcpy(out, a->at((int)P(2)), (size_t)n * sizeof(cell));
    return n;
}

NATIVE(ArrayGetCell)
{
    CellArray *a = arr(amx, P(1));
    if (!a || !arr_index(amx, a, P(2))) return 0;
    cell *it = a->at((int)P(2));
    int block = NUMPARAMS >= 3 ? (int)P(3) : 0;
    bool asChar = NUMPARAMS >= 4 && P(4);
    if (asChar) {
        if (block < 0 || block >= a->size * 4) return amx_error(amx, "byte %d out of the item", block);
        return ((unsigned char *)it)[block];
    }
    if (block < 0 || block >= a->size) return amx_error(amx, "block %d out of the item (%d cells)", block, a->size);
    return it[block];
}
NATIVE(ArrayGetString)
{
    CellArray *a = arr(amx, P(1));
    if (!a || !arr_index(amx, a, P(2))) return 0;
    cell *it = a->at((int)P(2));
    std::string s;
    for (int i = 0; i < a->size && it[i]; ++i) s += (char)it[i];
    amx_set_string(amx, P(3), s, (int)P(4));
    return (cell)std::min((int)s.size(), (int)P(4));
}
NATIVE(ArraySetArray)
{
    CellArray *a = arr(amx, P(1));
    if (!a || !arr_index(amx, a, P(2))) return 0;
    int n = NUMPARAMS >= 4 ? (int)P(4) : -1;
    cell *it = a->at((int)P(2));
    if (n < 0 || n > a->size) n = a->size;
    cell *s = ref(amx, P(3));
    if (s) memcpy(it, s, (size_t)n * sizeof(cell));
    return n;
}
NATIVE(ArraySetCell)
{
    CellArray *a = arr(amx, P(1));
    if (!a || !arr_index(amx, a, P(2))) return 0;
    cell *it = a->at((int)P(2));
    int block = NUMPARAMS >= 4 ? (int)P(4) : 0;
    bool asChar = NUMPARAMS >= 5 && P(5);
    if (asChar) {
        if (block < 0 || block >= a->size * 4) return amx_error(amx, "byte %d out of the item", block);
        ((unsigned char *)it)[block] = (unsigned char)P(3);
        return 1;
    }
    if (block < 0 || block >= a->size) return amx_error(amx, "block %d out of the item (%d cells)", block, a->size);
    it[block] = P(3);
    return 1;
}
NATIVE(ArraySetString)
{
    CellArray *a = arr(amx, P(1));
    if (!a || !arr_index(amx, a, P(2))) return 0;
    put_string(a, a->at((int)P(2)), amx, P(3));
    return 1;
}
NATIVE(ArrayPushArray)
{
    CellArray *a = arr(amx, P(1));
    if (!a) return -1;
    int i = insert_at(a, a->count());
    put_array(a, a->at(i), amx, P(2), NUMPARAMS >= 3 ? (int)P(3) : -1);
    return i;
}
NATIVE(ArrayPushCell)
{
    CellArray *a = arr(amx, P(1));
    if (!a) return -1;
    int i = insert_at(a, a->count());
    a->at(i)[0] = P(2);
    return i;
}
NATIVE(ArrayPushString)
{
    CellArray *a = arr(amx, P(1));
    if (!a) return -1;
    int i = insert_at(a, a->count());
    put_string(a, a->at(i), amx, P(2));
    return i;
}

static int ins(AMX *amx, const cell *params, bool after, int kind)
{
    CellArray *a = arr(amx, P(1));
    if (!a || !arr_index(amx, a, P(2))) return 0;
    int i = insert_at(a, (int)P(2) + (after ? 1 : 0));
    if (kind == 0) a->at(i)[0] = P(3);
    else if (kind == 1) put_string(a, a->at(i), amx, P(3));
    else put_array(a, a->at(i), amx, P(3), -1);
    return 1;
}
NATIVE(ArrayInsertCellAfter)    { return ins(amx, params, true, 0); }
NATIVE(ArrayInsertCellBefore)   { return ins(amx, params, false, 0); }
NATIVE(ArrayInsertStringAfter)  { return ins(amx, params, true, 1); }
NATIVE(ArrayInsertStringBefore) { return ins(amx, params, false, 1); }
NATIVE(ArrayInsertArrayAfter)   { return ins(amx, params, true, 2); }
NATIVE(ArrayInsertArrayBefore)  { return ins(amx, params, false, 2); }
NATIVE(ArraySwap)
{
    CellArray *a = arr(amx, P(1));
    if (!a || !arr_index(amx, a, P(2)) || !arr_index(amx, a, P(3))) return 0;
    std::swap_ranges(a->at((int)P(2)), a->at((int)P(2)) + a->size, a->at((int)P(3)));
    return 1;
}
NATIVE(ArrayDeleteItem)
{
    CellArray *a = arr(amx, P(1));
    if (!a || !arr_index(amx, a, P(2))) return 0;
    a->d.erase(a->d.begin() + (long)P(2) * a->size, a->d.begin() + ((long)P(2) + 1) * a->size);
    return 1;
}
NATIVE(ArrayFindString)
{
    CellArray *a = arr(amx, P(1));
    if (!a) return -1;
    std::string s = amx_string(amx, P(2));
    for (int i = 0; i < a->count(); ++i) {
        cell *it = a->at(i);
        int k = 0;
        while (k < a->size && k < (int)s.size() && it[k] == (unsigned char)s[(size_t)k]) ++k;
        if (k == (int)s.size() && (k == a->size || it[k] == 0)) return i;
    }
    return -1;
}
NATIVE(ArrayFindValue)
{
    CellArray *a = arr(amx, P(1));
    if (!a) return -1;
    for (int i = 0; i < a->count(); ++i) if (a->at(i)[0] == P(2)) return i;
    return -1;
}
NATIVE(ArrayDestroy)
{
    cell h = ref_val(amx, P(1));
    bool ok = g_arrays.del(h);
    ref_set(amx, P(1), 0);
    return ok;
}

static int sort_impl(AMX *amx, const cell *params, bool ex)
{
    CellArray *a = arr(amx, P(1));
    Plugin *p = plugin_of(amx);
    if (!a || !p) return 0;
    int fn;
    std::string name = amx_string(amx, P(2));
    if (amx_FindPublic(amx, name.c_str(), &fn) != AMX_ERR_NONE) return amx_error(amx, "sort function \"%s\" not found", name.c_str());
    std::vector<cell> data;
    int dsize = NUMPARAMS >= 4 ? (int)P(4) : 0;
    if (dsize > 0) if (cell *d = ref(amx, P(3))) data.assign(d, d + dsize);
    if (data.empty()) data.push_back(0);
    const int n = a->count();
    std::vector<int> idx((size_t)n);
    for (int i = 0; i < n; ++i) idx[(size_t)i] = i;
    CellArray copy = *a;
    bool failed = false;
    std::stable_sort(idx.begin(), idx.end(), [&](int x, int y) {
        if (failed) return false;
        cell *phys = nullptr;
        amx_Push(amx, dsize);
        amx_PushArray(amx, &phys, data.data(), (int)data.size());
        amx_Push(amx, ex ? copy.at(y)[0] : y);
        amx_Push(amx, ex ? copy.at(x)[0] : x);
        amx_Push(amx, P(1));
        cell r = 0;
        if (amx_Exec(amx, &r, fn) != AMX_ERR_NONE) failed = true;
        amx_Release(amx, phys);
        return r < 0;
    });
    if (failed) return amx_error(amx, "sort function \"%s\" failed", name.c_str());
    for (int i = 0; i < n; ++i) memcpy(a->at(i), copy.at(idx[(size_t)i]), (size_t)a->size * sizeof(cell));
    return 1;
}
NATIVE(ArraySort)   { return sort_impl(amx, params, false); }
NATIVE(ArraySortEx) { return sort_impl(amx, params, true); }

struct TrieVal { int kind; cell c; std::vector<cell> a; };
using Trie = std::map<std::string, TrieVal>;
static Handles<Trie> g_tries;
struct Snapshot { std::vector<std::string> keys; };
static Handles<Snapshot> g_snaps;

static Trie *trie(AMX *amx, cell h)
{
    Trie *t = g_tries.get(h);
    if (!t) amx_error(amx, "invalid trie handle %d", (int)h);
    return t;
}
static bool trie_put(Trie *t, const std::string &k, TrieVal &&v, bool replace)
{
    auto it = t->find(k);
    if (it != t->end() && !replace) return false;
    (*t)[k] = std::move(v);
    return true;
}

NATIVE(TrieCreate)  { return g_tries.add(new Trie, plugin_of(amx)); }
NATIVE(TrieClear)   { if (Trie *t = trie(amx, P(1))) t->clear(); return 1; }
NATIVE(TrieGetSize) { Trie *t = trie(amx, P(1)); return t ? (cell)t->size() : 0; }
NATIVE(TrieSetCell)
{
    Trie *t = trie(amx, P(1));
    return t && trie_put(t, amx_string(amx, P(2)), TrieVal{0, P(3), {}}, NUMPARAMS < 4 || P(4));
}
NATIVE(TrieSetString)
{
    Trie *t = trie(amx, P(1));
    if (!t) return 0;
    std::string s = amx_string(amx, P(3));
    TrieVal v{1, 0, std::vector<cell>(s.begin(), s.end())};
    return trie_put(t, amx_string(amx, P(2)), std::move(v), NUMPARAMS < 4 || P(4));
}
NATIVE(TrieSetArray)
{
    Trie *t = trie(amx, P(1));
    if (!t || P(4) < 0) return 0;
    cell *b = ref(amx, P(3));
    TrieVal v{2, 0, b ? std::vector<cell>(b, b + P(4)) : std::vector<cell>()};
    return trie_put(t, amx_string(amx, P(2)), std::move(v), NUMPARAMS < 5 || P(5));
}
NATIVE(TrieGetCell)
{
    Trie *t = trie(amx, P(1));
    if (!t) return 0;
    auto it = t->find(amx_string(amx, P(2)));
    if (it == t->end() || it->second.kind != 0) return 0;
    ref_set(amx, P(3), it->second.c);
    return 1;
}
NATIVE(TrieGetString)
{
    Trie *t = trie(amx, P(1));
    if (!t) return 0;
    auto it = t->find(amx_string(amx, P(2)));
    if (it == t->end() || it->second.kind != 1) return 0;
    std::string s(it->second.a.begin(), it->second.a.end());
    amx_set_string(amx, P(3), s, (int)P(4) - 1);
    if (NUMPARAMS >= 5) ref_set(amx, P(5), (cell)std::min((int)s.size(), (int)P(4) - 1));
    return 1;
}
NATIVE(TrieGetArray)
{
    Trie *t = trie(amx, P(1));
    if (!t) return 0;
    auto it = t->find(amx_string(amx, P(2)));
    if (it == t->end() || it->second.kind != 2) return 0;
    int n = std::min((int)it->second.a.size(), (int)P(4));
    if (cell *o = ref(amx, P(3))) memcpy(o, it->second.a.data(), (size_t)std::max(n, 0) * sizeof(cell));
    if (NUMPARAMS >= 5) ref_set(amx, P(5), n);
    return 1;
}
NATIVE(TrieDeleteKey) { Trie *t = trie(amx, P(1)); return t && t->erase(amx_string(amx, P(2))) > 0; }
NATIVE(TrieKeyExists) { Trie *t = trie(amx, P(1)); return t && t->count(amx_string(amx, P(2))) > 0; }
NATIVE(TrieDestroy)
{
    cell h = ref_val(amx, P(1));
    bool ok = g_tries.del(h);
    ref_set(amx, P(1), 0);
    return ok;
}
NATIVE(TrieSnapshotCreate)
{
    Trie *t = trie(amx, P(1));
    if (!t) return 0;
    Snapshot *s = new Snapshot;
    for (auto &kv : *t) s->keys.push_back(kv.first);
    return g_snaps.add(s, plugin_of(amx));
}
static Snapshot *snap(AMX *amx, cell h)
{
    Snapshot *s = g_snaps.get(h);
    if (!s) amx_error(amx, "invalid snapshot handle %d", (int)h);
    return s;
}
NATIVE(TrieSnapshotLength) { Snapshot *s = snap(amx, P(1)); return s ? (cell)s->keys.size() : 0; }
NATIVE(TrieSnapshotKeyBufferSize)
{
    Snapshot *s = snap(amx, P(1));
    if (!s || P(2) < 0 || P(2) >= (cell)s->keys.size()) return 0;
    return (cell)s->keys[(size_t)P(2)].size() + 1;
}
NATIVE(TrieSnapshotGetKey)
{
    Snapshot *s = snap(amx, P(1));
    if (!s) return 0;
    if (P(2) < 0 || P(2) >= (cell)s->keys.size()) return amx_error(amx, "snapshot index %d out of bounds", (int)P(2));
    const std::string &k = s->keys[(size_t)P(2)];
    amx_set_string(amx, P(3), k, (int)P(4) - 1);
    return (cell)std::min((int)k.size(), (int)P(4) - 1);
}
NATIVE(TrieSnapshotDestroy)
{
    cell h = ref_val(amx, P(1));
    bool ok = g_snaps.del(h);
    ref_set(amx, P(1), 0);
    return ok;
}

struct Pack { std::vector<TrieVal> items; size_t pos = 0; };
static Handles<Pack> g_packs;
static Pack *pack(AMX *amx, cell h)
{
    Pack *p = g_packs.get(h);
    if (!p) amx_error(amx, "invalid datapack handle %d", (int)h);
    return p;
}
static void pack_put(Pack *p, TrieVal &&v)
{
    if (p->pos < p->items.size()) p->items.resize(p->pos);
    p->items.push_back(std::move(v));
    p->pos = p->items.size();
}
NATIVE(CreateDataPack) { return g_packs.add(new Pack, plugin_of(amx)); }
NATIVE(WritePackCell)  { if (Pack *p = pack(amx, P(1))) pack_put(p, TrieVal{0, P(2), {}}); return 0; }
NATIVE(WritePackFloat) { if (Pack *p = pack(amx, P(1))) pack_put(p, TrieVal{3, P(2), {}}); return 0; }
NATIVE(WritePackString)
{
    Pack *p = pack(amx, P(1));
    if (!p) return 0;
    std::string s = amx_string(amx, P(2));
    pack_put(p, TrieVal{1, 0, std::vector<cell>(s.begin(), s.end())});
    return (cell)s.size();
}
static TrieVal *pack_next(AMX *amx, Pack *p, int kind)
{
    if (p->pos >= p->items.size()) { amx_error(amx, "datapack read past its end"); return nullptr; }
    TrieVal *v = &p->items[p->pos];
    if ((kind == 1) != (v->kind == 1)) { amx_error(amx, "datapack: reading a %s where a %s was written",
                                                    kind == 1 ? "string" : "cell", v->kind == 1 ? "string" : "cell"); return nullptr; }
    ++p->pos;
    return v;
}
NATIVE(ReadPackCell)  { Pack *p = pack(amx, P(1)); TrieVal *v = p ? pack_next(amx, p, 0) : nullptr; return v ? v->c : 0; }
NATIVE(ReadPackFloat) { Pack *p = pack(amx, P(1)); TrieVal *v = p ? pack_next(amx, p, 0) : nullptr; return v ? v->c : 0; }
NATIVE(ReadPackString)
{
    Pack *p = pack(amx, P(1));
    TrieVal *v = p ? pack_next(amx, p, 1) : nullptr;
    if (!v) return 0;
    std::string s(v->a.begin(), v->a.end());
    amx_set_string(amx, P(2), s, (int)P(3));
    return (cell)std::min((int)s.size(), (int)P(3));
}
NATIVE(ResetPack)
{
    Pack *p = pack(amx, P(1));
    if (!p) return 0;
    if (NUMPARAMS >= 2 && P(2)) p->items.clear();
    p->pos = 0;
    return 0;
}
NATIVE(GetPackPosition) { Pack *p = pack(amx, P(1)); return p ? (cell)p->pos : 0; }
NATIVE(SetPackPosition)
{
    Pack *p = pack(amx, P(1));
    if (!p) return 0;
    if (P(2) < 0 || P(2) > (cell)p->items.size()) return amx_error(amx, "datapack position %d out of bounds", (int)P(2));
    p->pos = (size_t)P(2);
    return 0;
}
NATIVE(IsPackEnded) { Pack *p = pack(amx, P(1)); return !p || p->pos >= p->items.size(); }
NATIVE(DestroyDataPack)
{
    cell h = ref_val(amx, P(1));
    bool ok = g_packs.del(h);
    ref_set(amx, P(1), 0);
    return ok;
}

static Handles<CellArray> g_stacks;
static CellArray *stk(AMX *amx, cell h)
{
    CellArray *a = g_stacks.get(h);
    if (!a) amx_error(amx, "invalid stack handle %d", (int)h);
    return a;
}
NATIVE(CreateStack)
{
    int size = NUMPARAMS >= 1 ? (int)P(1) : 1;
    if (size < 1) return amx_error(amx, "invalid blocksize %d", size);
    return g_stacks.add(new CellArray{size, {}}, plugin_of(amx));
}
NATIVE(PushStackCell)   { if (CellArray *a = stk(amx, P(1))) a->at(insert_at(a, a->count()))[0] = P(2); return 1; }
NATIVE(PushStackString) { if (CellArray *a = stk(amx, P(1))) put_string(a, a->at(insert_at(a, a->count())), amx, P(2)); return 1; }
NATIVE(PushStackArray)  { if (CellArray *a = stk(amx, P(1))) put_array(a, a->at(insert_at(a, a->count())), amx, P(2), NUMPARAMS >= 3 ? (int)P(3) : -1); return 1; }
NATIVE(PopStackCell)
{
    CellArray *a = stk(amx, P(1));
    if (!a || !a->count()) return 0;
    cell *it = a->at(a->count() - 1);
    int block = NUMPARAMS >= 3 ? (int)P(3) : 0;
    bool asChar = NUMPARAMS >= 4 && P(4);
    if (asChar) ref_set(amx, P(2), (block >= 0 && block < a->size * 4) ? ((unsigned char *)it)[block] : 0);
    else ref_set(amx, P(2), (block >= 0 && block < a->size) ? it[block] : 0);
    a->d.resize(a->d.size() - (size_t)a->size);
    return 1;
}
NATIVE(PopStackString)
{
    CellArray *a = stk(amx, P(1));
    if (!a || !a->count()) return 0;
    cell *it = a->at(a->count() - 1);
    std::string s;
    for (int i = 0; i < a->size && it[i]; ++i) s += (char)it[i];
    amx_set_string(amx, P(2), s, (int)P(3));
    if (NUMPARAMS >= 4) ref_set(amx, P(4), (cell)std::min((int)s.size(), (int)P(3)));
    a->d.resize(a->d.size() - (size_t)a->size);
    return 1;
}
NATIVE(PopStackArray)
{
    CellArray *a = stk(amx, P(1));
    if (!a || !a->count()) return 0;
    int n = NUMPARAMS >= 3 && P(3) >= 0 && P(3) < a->size ? (int)P(3) : a->size;
    if (cell *o = ref(amx, P(2))) memcpy(o, a->at(a->count() - 1), (size_t)n * sizeof(cell));
    a->d.resize(a->d.size() - (size_t)a->size);
    return 1;
}
NATIVE(IsStackEmpty) { CellArray *a = stk(amx, P(1)); return !a || !a->count(); }
NATIVE(DestroyStack)
{
    cell h = ref_val(amx, P(1));
    bool ok = g_stacks.del(h);
    ref_set(amx, P(1), 0);
    return ok;
}

#include "natives_amxx_2.inc"
