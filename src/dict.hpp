// dict.bin 只读访问（内存映射）：英文前缀/精确/模糊查询，中文反查。可移植，UTF-8。
#pragma once
#include "text.hpp"
#include <set>

class Dict {
    const uint8_t* d_ = nullptr; const uint32_t *eo_ = nullptr, *po_ = nullptr; const char *en_ = nullptr, *ph_ = nullptr;
public:
    uint32_t n = 0, m = 0;
    struct Item { std::string word, phonetic, zh, en, exchange, tag; uint32_t rank = 0; };
    bool ok() const { return d_; }
    bool load(const uint8_t* d, size_t size) {
        if (size < 32 || memcmp(d, "MYCD0001", 8)) return false;
        uint32_t h[6]; memcpy(h, d + 8, 24); if (h[5] >= size) return false;
        n = h[0]; m = h[1]; eo_ = (const uint32_t*)(d + h[2]); en_ = (const char*)d + h[3]; po_ = (const uint32_t*)(d + h[4]); ph_ = (const char*)d + h[5]; d_ = d;
        return true;
    }
    const char* word(uint32_t i) const { return en_ + eo_[i]; }
    uint32_t rank(uint32_t i) const { const char* p = word(i); for (int k = 0; k < 6; ++k) p += strlen(p) + 1; uint32_t r; memcpy(&r, p, 4); return r; }
    Item get(uint32_t i) const {
        Item t; const char* p = word(i); for (std::string* s : {&t.word, &t.phonetic, &t.zh, &t.en, &t.exchange, &t.tag}) { *s = p; p += s->size() + 1; }
        memcpy(&t.rank, p, 4); return t;
    }
    static int cmp(const char* a, const char* b) { for (;; ++a, ++b) { uint8_t x = text::lo(*a), y = text::lo(*b); if (x != y) return x < y ? -1 : 1; if (!x) return 0; } }
    uint32_t lower(const std::string& k) const { uint32_t a = 0, b = n; while (a < b) { uint32_t c = (a + b) / 2; if (cmp(word(c), k.c_str()) < 0) a = c + 1; else b = c; } return a; }
    // 精确匹配（忽略大小写，大小写一致者优先）；无则 -1
    int find(const std::string& w) const {
        if (!d_ || w.empty()) return -1;
        uint32_t i = lower(w); int r = -1;
        for (; i < n && cmp(word(i), w.c_str()) == 0; ++i) { if (r < 0) r = (int)i; if (w == word(i)) return (int)i; }
        return r;
    }
    // 屈折变化还原：exchange 中的 0:原形，或简单规则
    int lemma(const std::string& w0) const {
        std::string w = text::lower(w0); int i = find(w);
        if (i >= 0) { for (auto& x : text::Glossary::split(get(i).exchange, "/")) if (x.compare(0, 2, "0:") == 0 && text::lower(x.substr(2)) != w) return find(x.substr(2)); return -1; }
        size_t n = w.size();
        auto tr = [&](const char* suf, const char* add) { size_t k = strlen(suf); if (n < k + 3 || w.compare(n - k, k, suf)) return -1; return find(w.substr(0, n - k) + add); };
        static const char* r[][2] = {{"ies", "y"}, {"es", ""}, {"es", "is"}, {"s", ""}, {"ied", "y"}, {"ed", ""}, {"ed", "e"}, {"ing", ""}, {"ing", "e"}, {"ae", "a"}, {"ia", "ium"}, {"a", "um"}, {"i", "us"}, {"ly", ""}};
        for (auto& x : r) { int k = tr(x[0], x[1]); if (k >= 0) return k; }
        if (n > 6 && w[n - 1] == 'd' && w[n - 4] == w[n - 3] && !w.compare(n - 2, 2, "ed")) return find(w.substr(0, n - 3));
        if (n > 7 && w[n - 5] == w[n - 4] && !w.compare(n - 3, 3, "ing")) return find(w.substr(0, n - 4));
        return -1;
    }
    std::vector<uint32_t> prefix(const std::string& p, size_t lim) const {   // 前缀候选，按词频排序
        std::vector<std::pair<uint32_t, uint32_t>> c; std::vector<uint32_t> r; if (!d_ || p.empty()) return r;
        std::string k = text::lower(p); uint32_t cap = 0;
        for (uint32_t i = lower(k); i < n && cap < 90000; ++i, ++cap) {
            const char* w = word(i); size_t j = 0; while (j < k.size() && text::lo(w[j]) == k[j]) ++j; if (j < k.size()) break;
            uint32_t q = rank(i); size_t len = strlen(w);
            c.push_back({len == k.size() ? 0 : q ? q : 100000 + (uint32_t)len * 1000 + (strchr(w, ' ') ? 20000 : 0), i});
        }
        size_t t = std::min(lim, c.size()); std::partial_sort(c.begin(), c.begin() + t, c.end());
        for (size_t i = 0; i < t; ++i) r.push_back(c[i].second);
        return r;
    }
    static int dist(const char* a, size_t la, const char* b, size_t lb, int mx) {  // Damerau-Levenshtein，超过 mx 提前退出
        if (la > 40 || lb > 40 || (la > lb ? la - lb : lb - la) > (size_t)mx) return mx + 1;
        int d[42][42]; for (size_t j = 0; j <= lb; ++j) d[0][j] = (int)j;
        for (size_t i = 1; i <= la; ++i) {
            d[i][0] = (int)i; int best = 99;
            for (size_t j = 1; j <= lb; ++j) {
                char x = text::lo(a[i - 1]), y = text::lo(b[j - 1]);
                int v = std::min(std::min(d[i - 1][j], d[i][j - 1]) + 1, d[i - 1][j - 1] + (x != y));
                if (i > 1 && j > 1 && x == text::lo(b[j - 2]) && text::lo(a[i - 2]) == y) v = std::min(v, d[i - 2][j - 2] + 1);
                d[i][j] = v; best = std::min(best, v);
            }
            if (best > mx) return mx + 1;
        }
        return d[la][lb];
    }
    std::vector<std::string> fuzzy(const std::string& w, const text::Glossary& g, size_t lim) const {
        std::vector<std::pair<uint32_t, std::string>> c; int mx = w.size() <= 4 ? 1 : w.size() <= 11 ? 2 : 3;
        for (auto& e : g.e) for (auto& s : e.en) { int k = dist(w.c_str(), w.size(), s.c_str(), s.size(), mx); if (k <= mx) c.push_back({uint32_t(k * 100000), s}); }
        for (uint32_t i = 0; i < n; ++i) {
            const char* s = word(i); size_t l = strlen(s); if (l + mx < w.size() || l > w.size() + mx) continue;
            int k = dist(w.c_str(), w.size(), s, l, mx); if (k > mx) continue;
            uint32_t q = rank(i); c.push_back({uint32_t(k * 100000) + (q ? std::min(q, 60000u) + 1 : 80000) + (text::lo(*s) != text::lo(w[0]) ? 30000 : 0), s});
        }
        std::sort(c.begin(), c.end()); std::vector<std::string> r; std::set<std::string> seen;
        for (auto& x : c) if (seen.insert(text::lower(x.second)).second) { r.push_back(x.second); if (r.size() >= lim) break; }
        return r;
    }
    // 中文反查：exact 为完全匹配的英文词条；prefix 为以其开头的中文短语
    std::vector<uint32_t> zhFind(const std::string& z) const {
        std::vector<uint32_t> r; uint32_t i = zhLower(z); if (i >= m || z != ph_ + po_[i]) return r;
        const uint8_t* p = (const uint8_t*)ph_ + po_[i] + z.size() + 1; r.resize(*p); memcpy(r.data(), p + 1, 4 * r.size()); return r;
    }
    std::vector<std::string> zhPrefix(const std::string& z, size_t lim) const {
        std::vector<std::string> r; if (!d_) return r;
        for (uint32_t i = zhLower(z); i < m && r.size() < 3000; ++i) { const char* p = ph_ + po_[i]; if (strncmp(p, z.c_str(), z.size())) break; r.push_back(p); }
        std::stable_sort(r.begin(), r.end(), [](auto& a, auto& b) { return a.size() < b.size(); }); if (r.size() > lim) r.resize(lim); return r;
    }
private:
    uint32_t zhLower(const std::string& z) const { uint32_t a = 0, b = m; if (!d_) return 0; while (a < b) { uint32_t c = (a + b) / 2; if (strcmp(ph_ + po_[c], z.c_str()) < 0) a = c + 1; else b = c; } return a; }
};
