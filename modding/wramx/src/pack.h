#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <cstring>

#define WRPACK_MAGIC "WRPACK01"
#define WRPACK_TAIL 16
#define WRRUNTIME_MARK "WRAMX-RUNTIME:"

struct PackEntry { std::string name, data; };

static inline uint32_t pack_sum(const char *p, size_t n)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; ++i) h = (h ^ (uint8_t)p[i]) * 16777619u;
    return h;
}
static inline void pack_u32(std::string &o, uint32_t v) { o.append((const char *)&v, 4); }

static inline std::string pack_write(const std::vector<PackEntry> &list)
{
    std::string o;
    for (auto &e : list) {
        pack_u32(o, (uint32_t)e.name.size());
        o += e.name;
        pack_u32(o, (uint32_t)e.data.size());
        o += e.data;
    }
    const uint32_t n = (uint32_t)o.size(), s = pack_sum(o.data(), o.size());
    pack_u32(o, n);
    pack_u32(o, s);
    return o + WRPACK_MAGIC;
}

static inline bool pack_read(const std::string &file, std::vector<PackEntry> &out)
{
    out.clear();
    if (file.size() < WRPACK_TAIL || file.compare(file.size() - 8, 8, WRPACK_MAGIC)) return false;
    uint32_t n, s;
    memcpy(&n, file.data() + file.size() - 16, 4);
    memcpy(&s, file.data() + file.size() - 12, 4);
    if (n > file.size() - WRPACK_TAIL) return false;
    const char *p = file.data() + file.size() - WRPACK_TAIL - n;
    if (pack_sum(p, n) != s) return false;
    size_t at = 0;
    while (at < n) {
        PackEntry e;
        for (std::string *t : { &e.name, &e.data }) {
            uint32_t len;
            if (n - at < 4) return false;
            memcpy(&len, p + at, 4);
            at += 4;
            if (len > n - at) return false;
            t->assign(p + at, len);
            at += len;
        }
        out.push_back(e);
    }
    return true;
}

static inline int pack_runtime(const std::string &file)
{
    const std::string mark = std::string("WRAMX-RUN") + "TIME:";
    size_t p = 0;
    while ((p = file.find(mark, p)) != std::string::npos) {
        p += mark.size();
        int v = 0, k = 0;
        for (; k < 4 && p + k < file.size() && file[p + k] >= '0' && file[p + k] <= '9'; ++k) v = v * 10 + file[p + k] - '0';
        if (k == 4) return v;
    }
    return 0;
}
