// myco_engine.dll —— 离线翻译/词典引擎的 C 接口，供 WPF 界面 P/Invoke 调用。全部 UTF-8。
// 返回的结构化文本：记录以 \x1e 分隔，字段以 \x1f 分隔；用 mt_free 释放。
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <memory>
#include <mutex>
#include <atomic>
#include <thread>
#include <unordered_map>
#include "dict.hpp"
#include "spore.hpp"
#define API extern "C" __declspec(dllexport)
using std::string; using std::vector; typedef std::shared_ptr<text::Glossary> G;

static Dict gD; static G gG = std::make_shared<text::Glossary>(); static std::wstring gData;
static nmt::Translator gT[2]; static int gTs[2]; static std::atomic<bool> gCancel{false}; static std::mutex gMx;
static std::mutex gCm; static std::unordered_map<string, string> gCache;      // 译过的句子直接复用：改一个字只重译那一句
static G gl() { return std::atomic_load(&gG); }

struct Map { const uint8_t* p = nullptr; size_t n = 0; };
static Map mapFile(const std::wstring& path) {
    Map m; HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0); if (f == INVALID_HANDLE_VALUE) return m;
    LARGE_INTEGER z; GetFileSizeEx(f, &z); HANDLE h = CreateFileMappingW(f, 0, PAGE_READONLY, 0, 0, 0);
    if (h) { m.p = (const uint8_t*)MapViewOfFile(h, FILE_MAP_READ, 0, 0, 0); if (m.p) m.n = (size_t)z.QuadPart; CloseHandle(h); }
    CloseHandle(f); return m;
}
// 优先用大模型（enzh4 / zhen4，随完整版提供），没有则用小模型（enzh / zhen，可联网下载）
static bool gBig[2];
static nmt::Translator* engine(int zh) {
    if (gTs[zh]) return &gT[zh];
    nmt::Translator& t = gT[zh];
    for (int big = 1; big >= 0; --big) {
        std::wstring d = gData + (zh ? L"zhen" : L"enzh") + (big ? L"4" : L"");
        Map m = mapFile(d + L".model"), a = mapFile(d + L".src.spm"), b = mapFile(d + (zh ? L".src.spm" : L".trg.spm"));
        if (!m.p || !a.p || !b.p) { for (auto& x : {m, a, b}) if (x.p) UnmapViewOfFile(x.p); continue; }      // 缺文件：换小模型；允许下载后重试
        if (!(t.model.load(m.p, m.n) && t.src.load(a.p, a.n) && t.trg.load(b.p, b.n))) continue;
        t.trgSpaces = zh; t.cancel = &gCancel; gTs[zh] = 1; gBig[zh] = big; return &t;
    }
    return nullptr;
}
static int cores() {                              // 物理核数：超线程对矩阵乘法没有帮助
    static int n = [] { DWORD z = 0; GetLogicalProcessorInformation(nullptr, &z); vector<SYSTEM_LOGICAL_PROCESSOR_INFORMATION> v(z / sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION) + 1); int k = 0;
        if (GetLogicalProcessorInformation(v.data(), &z)) for (size_t i = 0; i < z / sizeof v[0]; ++i) k += v[i].Relationship == RelationProcessorCore; return k > 0 ? k : std::max(1, (int)std::thread::hardware_concurrency()); }();
    return n;
}
static char* ret(const string& s) { char* p = (char*)malloc(s.size() + 1); memcpy(p, s.c_str(), s.size() + 1); return p; }
struct Out { string s; void rec(std::initializer_list<string> f) { bool first = true; for (auto& x : f) { if (!first) s += '\x1f'; first = false; s += x; } s += '\x1e'; } };
static string joinEn(const text::Entry& e) { string r; for (auto& x : e.en) r += (r.empty() ? "" : ", ") + x; return r; }
static string brief(string s, size_t lim = 110) { for (char& c : s) if (c == '\n') c = ' '; if (s.size() > lim) { while (lim && (s[lim] & 0xC0) == 0x80) --lim; s = s.substr(0, lim) + "…"; } return s; }

// 1 = 词典可用
API int mt_init(const wchar_t* dataDir) { gData = dataDir; static Map m = mapFile(gData + L"dict.bin"); return m.p && gD.load(m.p, m.n); }
API void mt_free(char* p) { free(p); }
API void mt_terms_load(const char* builtin, const char* user) { auto g = std::make_shared<text::Glossary>(); g->load(builtin, false); g->load(user, true); g->dict = [](const string& w) { int k = gD.find(w); return k >= 0 ? string(gD.get(k).zh) : string(); }; std::atomic_store(&gG, g); std::lock_guard<std::mutex> lk(gCm); gCache.clear(); }
API int mt_kind(const char* s) { return (text::isPhrase(s) ? 1 : 0) | (text::isChinese(s) ? 2 : 0); }   // bit0 单词/短语  bit1 中文

// 查词。记录: W 词 音标 标签 词频 | T 分类 译名 词形 | B 释义 | L 原形 术语译名 释义 | X 词形变化 | E 英文释义 | R 相关术语 译名 | Z 专业(反查) 英文 中文 | Y 英文 释义
API char* mt_lookup(const char* query) {
    string q = query; Out o; auto g = gl(); if (q.empty()) return ret("");
    if (text::isChinese(q)) {
        o.rec({"W", q, "", "", "0"}); size_t n = 0; const text::Entry* a = nullptr; auto it = g->zh.find(q); if (it != g->zh.end()) a = &g->e[it->second], o.rec({"Z", joinEn(*a), a->zh, a->cat}); else if (auto z = g->ze.find(q); z != g->ze.end() && !z->second.empty()) o.rec({"Z", z->second[0], q, "中译英"});
        for (auto& e : g->e) if (&e != a && text::has(e.zh, q.c_str()) && ++n <= 40) o.rec({"Z", joinEn(e), e.zh, e.cat});
        for (auto i : gD.zhFind(q)) { auto t = gD.get(i); o.rec({"Y", t.word, brief(t.zh)}); }
        return ret(o.s);
    }
    int k = gD.find(q), t = g->find(q), l = gD.lemma(q); if (k < 0 && t < 0 && l < 0) return ret("");
    Dict::Item it; if (k >= 0) it = gD.get(k);
    if (t >= 0) for (auto& x : g->e[t].en) if (text::lower(x) == text::lower(q)) q = x;                  // 学名按规范大小写显示
    o.rec({"W", k >= 0 && !(t >= 0 && g->e[t].latin) ? it.word : q, it.phonetic, it.tag, std::to_string(it.rank)});
    if (t >= 0) o.rec({"T", g->e[t].cat, g->e[t].zh, g->e[t].en.size() > 1 || text::lower(g->e[t].en[0]) != text::lower(q) ? joinEn(g->e[t]) : ""});
    if (!it.zh.empty()) o.rec({"B", it.zh});
    if (l >= 0) { auto b = gD.get(l); int bt = g->find(b.word); o.rec({"L", b.word, bt >= 0 && bt != t ? g->e[bt].zh : "", b.zh}); }
    if (!it.exchange.empty()) o.rec({"X", it.exchange});
    if (!it.en.empty()) o.rec({"E", it.en});
    if (t >= 0) { string lq = " " + text::lower(g->e[t].en[0]); int n = 0; for (size_t i = 0; i < g->e.size() && n < 14; ++i) if ((int)i != t && text::has(" " + text::lower(g->e[i].en[0]), lq.c_str())) ++n, o.rec({"R", g->e[i].en[0], text::Glossary::first(g->e[i].zh)}); }
    return ret(o.s);
}
static string gloss(const text::Glossary& g, const string& w) { int t = g.find(w); if (t >= 0) return text::Glossary::first(g.e[t].zh); int k = gD.find(w); return k >= 0 ? brief(gD.get(k).zh, 60) : ""; }
// 候选词。记录: 词 简释 是否专业
API char* mt_suggest(const char* query, int lim) {
    string q = query; Out o; auto g = gl(); std::set<string> seen; int n = 0;
    auto add = [&](const string& w, const string& z, bool star) { if (n < lim && seen.insert(text::lower(w)).second) ++n, o.rec({w, z, star ? "1" : "0"}); };
    if (q.empty()) return ret("");
    if (text::isChinese(q)) {
        vector<std::pair<string, int>> v; for (auto& e : g->zh) if (!e.first.compare(0, q.size(), q)) v.push_back(e);
        std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.first.size() != b.first.size() ? a.first.size() < b.first.size() : a.first < b.first; });
        for (auto& e : v) add(e.first, g->e[e.second].en[0], true);
        for (auto& z : gD.zhPrefix(q, lim)) { auto f = gD.zhFind(z); add(z, f.empty() ? "" : gD.word(f[0]), false); }
    } else {
        string l = text::lower(q); vector<string> v; for (auto& e : g->e) for (auto& w : e.en) if (!text::lower(w).compare(0, l.size(), l)) v.push_back(w);
        std::stable_sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.size() < b.size(); }); if (v.size() > 20) v.resize(20);
        for (auto& w : v) add(w, gloss(*g, w), true);
        for (auto i : gD.prefix(q, lim)) add(gD.word(i), gloss(*g, gD.word(i)), false);
    }
    return ret(o.s);
}
// 文中术语。记录: 原文 译名 查询词
API char* mt_scan(const char* s) {
    string q = s; Out o; auto g = gl(); bool zh = text::isChinese(q); std::set<int> seen; if (zh) q = text::zhNorm(q); vector<std::pair<size_t, size_t>> own;
    if (zh) { text::Doc d; text::learnZh(q, d); for (auto& x : d.gloss) { string f = x.second.substr(0, x.second.find(" (")); o.rec({x.first, f, f}); for (size_t i = 0; (i = q.find(x.first, i)) != string::npos; i += x.first.size()) own.push_back({i, i + x.first.size()}); } }      // 论文自带的对照优先
    for (auto& h : g->scan(q, zh)) if (h.id >= 0 && !std::any_of(own.begin(), own.end(), [&](const std::pair<size_t, size_t>& x) { return h.beg < x.second && x.first < h.end; }) && seen.insert(h.id).second) { auto& e = g->e[h.id]; o.rec({q.substr(h.beg, h.end - h.beg), zh ? g->enOf(q.substr(h.beg, h.end - h.beg), h.id) : text::Glossary::first(e.zh), e.en[0]}); }
    return ret(o.s);
}
API char* mt_fuzzy(const char* s) { Out o; auto g = gl(); string q = s; if (!text::isChinese(q) && q.size() > 2) for (auto& w : gD.fuzzy(q, *g, 8)) o.rec({w, gloss(*g, w)}); return ret(o.s); }
// 全部术语。记录: 分类 英文 中文 是否用户自定义
API char* mt_terms_all() { Out o; auto g = gl(); for (auto& e : g->e) o.rec({e.cat, joinEn(e), e.zh, e.user ? "1" : "0"}); return ret(o.s); }

// 翻译（在后台线程调用，内部串行）。dir: 0 自动 1 英→中 2 中→英。每句回调一次；返回 1 完成 0 取消 -1 缺模型
// doubt：与原文对不上的数字、学名，以 \x1f 分隔，首字符 + 译文多出的数 - 译文漏掉的数 ? 没有依据的学名
typedef void(__stdcall* Cb)(int para, int last, const char* src, const char* dst, const char* doubt);
API void mt_cancel() { gCancel = true; }
API int mt_translate(const char* s, int dir, Cb cb) {
    std::lock_guard<std::mutex> lk(gMx); gCancel = false; string t = s; auto g = gl(); bool zh = dir == 2 || (dir == 0 && text::isChinese(t));
    text::Engine E; E.fwd = engine(zh); if (!E.fwd) return -1; E.rev = engine(!zh); E.big = gBig[zh];
    struct Job { int para; string src, dst; bool hit; }; vector<Job> js; { auto ps = text::paragraphs(t); for (size_t p = 0; p < ps.size(); ++p) for (auto& x : text::sentences(ps[p])) js.push_back({(int)p, x, "", false}); }
    text::Doc known; if (zh) text::learnZh(t, known); else text::learnGenera(t, known);                 // 先通读全文，记住出现过的属名和语境
    string ctx = zh ? string(known.count("#fungi") ? "f" : "z") + (known.count("#heads") ? "h" : "") + (known.count("#sharp") ? "s" : "") : string(known.count("#plant") ? "p" : "e") + (known.count("#heads") ? "h" : "") + (known.count("#bug") ? "b" : ""); for (auto& x : known.gloss) ctx += x.first + "=" + x.second + ";";
    { std::lock_guard<std::mutex> c(gCm); for (auto& j : js) { auto it = gCache.find(ctx + j.src); if (it != gCache.end()) j.dst = it->second, j.hit = true; } }
    nmt::Team team(std::min(8, cores())); nmt::Team::cur() = &team; struct Off { ~Off() { nmt::Team::cur() = nullptr; } } off;
    size_t at = 0, batch = 1; auto flush = [&] { for (; at < js.size() && js[at].hit && !gCancel; ++at) { string q; for (auto& x : text::doubts(*g, js[at].src, js[at].dst, zh, known)) q += (q.empty() ? "" : "\x1f") + string(1, x.kind) + x.text; cb(js[at].para, at + 1 == js.size(), js[at].src.c_str(), js[at].dst.c_str(), q.c_str()); } };
    for (flush(); at < js.size() && !gCancel; flush()) {                                         // 首批只有一句，尽快出结果；之后成批翻译，更快
        vector<size_t> id; vector<string> in; size_t len = 0; for (size_t i = at; i < js.size() && id.size() < batch && len < 1600; ++i) if (!js[i].hit) id.push_back(i), in.push_back(js[i].src), len += js[i].src.size();
        auto r = text::translate(E, g.get(), in, zh, known); if (gCancel || r.size() != in.size()) break;
        std::lock_guard<std::mutex> c(gCm); if (gCache.size() > 4000) gCache.clear();
        for (size_t k = 0; k < id.size(); ++k) { js[id[k]].dst = r[k]; js[id[k]].hit = true; if (g == gl()) gCache[ctx + js[id[k]].src] = r[k]; }
        batch = batch == 1 ? 3 : 6;
    }
    return gCancel ? 0 : 1;
}
// 空闲时预先装入模型并试译一句，使第一次翻译没有等待
API void mt_warm() {
    std::lock_guard<std::mutex> lk(gMx); if (gTs[0]) return; text::Engine E; E.fwd = engine(false); if (!E.fwd) return; E.rev = engine(true); E.big = gBig[0]; gCancel = false;
    nmt::Team team(std::min(8, cores())); nmt::Team::cur() = &team; text::translate(E, nullptr, {"The fungus infects rice."}, false, {}); nmt::Team::cur() = nullptr;
}
// 当前引擎：0 无模型 1 小模型 2 大模型
API int mt_model() { auto ex = [](const wchar_t* f) { return GetFileAttributesW((gData + f).c_str()) != INVALID_FILE_ATTRIBUTES; }; return ex(L"enzh4.model") ? 2 : ex(L"enzh.model") ? 1 : 0; }

// 把文本切成“学名 / 其他”片段，供界面将拉丁学名排为斜体。记录: 1|0 文本
API char* mt_latin(const char* s) {
    using namespace text; string q = s; Out o; auto g = gl(); vector<std::pair<size_t, size_t>> v; bool zh = cjkCount(q) > 0; string m = q; m = plainPunct(m); if (zh) for (char& c : m) if (c & 0x80) c = '|';     // 汉字换成分隔符，使紧挨汉字的学名也有词边界
    for (auto& h : g->scan(m, false)) {
        if (h.id >= 0 && !g->e[h.id].latin) continue; string w = q.substr(h.beg, h.end - h.beg); string f = w.substr(0, w.find(' '));
        bool rank = false; for (const char* x : {"aceae", "ales", "mycota", "mycetes", "mycetidae", "mycotina"}) { size_t n = strlen(x); rank |= f.size() > n && !f.compare(f.size() - n, n, x); }   // 属以上的阶元不用斜体
        if (h.id >= 0) { string z = text::Glossary::first(g->e[h.id].zh); for (const char* x : {"门", "纲", "目", "科"}) rank |= z.size() > 6 && !z.compare(z.size() - 3, 3, x); }
        if (!rank && isUp(w[0])) v.push_back({h.beg, h.end});
    }
    text::Doc known; static_cast<std::unordered_map<string, int>&>(known) = g->genera; learnGenera(m, known);
    if (zh) for (size_t i = 0; i < q.size(); ++i) if (isUp(q[i]) && !(i && isWd(m[i - 1]))) { size_t a = i + 1; while (a < q.size() && isLo(q[a])) ++a; size_t b = a + (a < q.size() && q[a] == ' '); if (a - i > 4 && !q.compare(b, 3, "属")) known[q.substr(i, a - i)] = 1; }      // “Bipolaris 属”
    for (auto& n : latinNames(m, &known)) {                                                                  // 术语库没有收录的学名，按词尾规则认
        string f = m.substr(n.beg, std::min(m.find(' ', n.beg), n.end) - n.beg); bool skip = f.size() < 2; for (const char* x : {"aceae", "ales", "mycota", "mycetes", "mycetidae", "mycotina"}) skip |= ends(f, {x}); for (auto& x : v) if (x.first < n.end && n.beg < x.second) { skip = true; if (x.first == n.beg && x.second < n.end) x.second = n.end; } if (!skip) v.push_back({n.beg, n.end}); }     // 术语库只认出属名的，补上种加词
    if (zh) for (size_t i = 0; i < q.size(); ++i) if (isUp(q[i]) && !(i && isWd(m[i - 1]))) {          // 中文里未译出的“属名 种加词”
        size_t a = i + 1; while (a < q.size() && isLo(q[a])) ++a; if (a - i < 5 || a >= q.size() || q[a] != ' ') continue; size_t b = a + 1; while (b < q.size() && isLo(q[b])) ++b; if (b - a < 5 || (b < q.size() && isWd(m[b]))) continue;
        bool in = false; for (auto& x : v) if (x.first < b && i < x.second) { in = true; if (x.first == i && x.second < b) x.second = b; } if (!in) v.push_back({i, b}); i = b;
    }
    std::sort(v.begin(), v.end()); size_t at = 0; auto put = [&](size_t a, size_t b, const char* k) { if (b > a) o.rec({k, q.substr(a, b - a)}); };
    for (auto& x : v) {
        if (x.first < at) continue; put(at, x.first, "0"); at = x.first; string w = q.substr(x.first, x.second - x.first);
        for (const char* k : {" f. sp. ", " var. ", " subsp. ", " pv. ", " (L.)", " L."}) { size_t p = w.find(k); if (p == string::npos) continue; put(at, at + p, "1"); put(at + p, at + p + strlen(k), "0"); at += p + strlen(k); w = w.substr(p + strlen(k)); }
        put(at, x.second, "1"); at = x.second;
    }
    put(at, q.size(), "0"); return ret(o.s);
}
// 孢子印（预乘 BGRA）。all 非 0 时连同褶线区以外不动的粉尘一起画
API void* spore_new(unsigned seed, int n) { return new spore::Print(seed, n); }
API void spore_free(void* p) { delete (spore::Print*)p; }
// 走一步：t 为动画时刻，dt 为距上一帧的秒数；鼠标移到 (x, y)，这一帧里移动了 (dx, dy)，以图宽为 1
API void spore_step(void* p, double t, float dt, float x, float y, float dx, float dy) { auto& k = *(spore::Print*)p; k.push(x, y, dx, dy, dt); k.settle(dt); k.pose(t); }
API void spore_draw(void* p, unsigned rgb, int all, int y0, int y1, uint32_t* bgra) {
    auto& k = *(spore::Print*)p; uint32_t c[256]; for (unsigned v = 0; v < 256; ++v) c[v] = v << 24 | (rgb >> 16 & 255) * v / 255 << 16 | (rgb >> 8 & 255) * v / 255 << 8 | (rgb & 255) * v / 255;
    if (all) for (size_t i = 0; i < k.dust.size(); ++i) bgra[i] = c[k.dust[i]];
    k.frame(y0, y1, [&](size_t i, int v) { bgra[i] = c[v]; });
}

// ================================================================ 划词支持
static string U(const std::wstring& s) { int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), 0, 0, 0, 0); string r(n, 0); WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), &r[0], n, 0, 0); return r; }
static HWND gMain, gPop, gIco; static UINT gMsgSel, gMsgClick; static std::atomic<DWORD> gIgnore{0};
API void ui_ignore_clip(int ms) { gIgnore = GetTickCount() + ms; }
API int ui_clip_ignored() { return (int)(gIgnore - GetTickCount()) > 0; }
static std::wstring getClip() {
    std::wstring r; for (int i = 0; i < 10; ++i) { if (OpenClipboard(gMain)) { HANDLE h = GetClipboardData(CF_UNICODETEXT); if (h) { if (auto p = (const wchar_t*)GlobalLock(h)) { r.assign(p, wcsnlen(p, GlobalSize(h) / 2)); GlobalUnlock(h); } } CloseClipboard(); break; } Sleep(15); }
    return r;
}
API char* ui_clip_text() { return ret(U(getClip())); }
// 复制文本；rtf 非空时同时放入富文本，粘贴到 Word 保留学名斜体
API int ui_set_clip(const wchar_t* s, const char* rtf) {
    ui_ignore_clip(400); auto put = [](UINT f, const void* p, size_t n) { HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, n); memcpy(GlobalLock(h), p, n); GlobalUnlock(h); if (SetClipboardData(f, h)) return true; GlobalFree(h); return false; };
    for (int i = 0; i < 10; ++i) { if (OpenClipboard(gMain)) { EmptyClipboard(); if (rtf && *rtf) put(RegisterClipboardFormatW(L"Rich Text Format"), rtf, strlen(rtf) + 1); bool ok = put(CF_UNICODETEXT, s, (wcslen(s) + 1) * 2); CloseClipboard(); return ok; } Sleep(15); } return 0;
}
// 取其他程序中选中的文本：备份剪贴板 → 模拟 Ctrl+C → 读取 → 还原。须在后台线程调用
API char* ui_grab() {
    HWND fg = GetForegroundWindow(); wchar_t cls[64] = L""; GetClassNameW(fg, cls, 64);
    if (!wcscmp(cls, L"ConsoleWindowClass") || !wcscmp(cls, L"CASCADIA_HOSTING_WINDOW_CLASS") || !wcscmp(cls, L"mintty")) return ret("");   // 终端中 Ctrl+C 会中断程序
    ui_ignore_clip(4000);
    for (int i = 0; i < 100; ++i) { bool d = false; for (int k : {VK_CONTROL, VK_MENU, VK_SHIFT, VK_LWIN, VK_RWIN}) d |= (GetAsyncKeyState(k) & 0x8000) != 0; if (!d) break; Sleep(15); }
    vector<std::pair<UINT, HGLOBAL>> bak; size_t total = 0;
    if (OpenClipboard(gMain)) {
        for (UINT f = 0; (f = EnumClipboardFormats(f));) {
            if (f == CF_BITMAP || f == CF_PALETTE || f == CF_METAFILEPICT || f == CF_ENHMETAFILE || f == CF_OWNERDISPLAY || (f >= CF_DSPTEXT && f <= 0x3FF)) continue;
            HGLOBAL h = GetClipboardData(f); size_t n = h ? GlobalSize(h) : 0; if (!n || (total += n) > (32u << 20)) continue;
            void* p = GlobalLock(h); if (!p) continue; HGLOBAL c = GlobalAlloc(GMEM_MOVEABLE, n); memcpy(GlobalLock(c), p, n); GlobalUnlock(c); GlobalUnlock(h); bak.push_back({f, c});
        }
        CloseClipboard();
    }
    DWORD seq = GetClipboardSequenceNumber();
    INPUT in[4]{}; for (auto& x : in) x.type = INPUT_KEYBOARD; in[0].ki.wVk = in[3].ki.wVk = VK_CONTROL; in[1].ki.wVk = in[2].ki.wVk = 'C'; in[2].ki.dwFlags = in[3].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(4, in, sizeof(INPUT));
    int i = 0; while (GetClipboardSequenceNumber() == seq && i++ < 80) Sleep(12);
    std::wstring r;
    if (GetClipboardSequenceNumber() != seq) {
        Sleep(20); r = getClip();
        if (OpenClipboard(gMain)) { EmptyClipboard(); for (auto& b : bak) if (SetClipboardData(b.first, b.second)) b.second = nullptr; CloseClipboard(); }
    }
    for (auto& b : bak) if (b.second) GlobalFree(b.second);
    ui_ignore_clip(300); return ret(U(r));
}
// 鼠标钩子在独立线程，界面繁忙时也不会拖慢鼠标；只判断“拖选/双击”手势，不记录内容
static LRESULT CALLBACK mouseHook(int c, WPARAM w, LPARAM l) {
    static POINT dn, lu; static DWORD tu = 0; static bool arrow = false;
    if (c == HC_ACTION && (w == WM_LBUTTONDOWN || w == WM_LBUTTONUP || w == WM_RBUTTONDOWN || w == WM_MOUSEWHEEL)) {
        POINT p = ((MSLLHOOKSTRUCT*)l)->pt; HWND at = WindowFromPoint(p), root = at ? GetAncestor(at, GA_ROOT) : 0; bool own = root && (root == gIco || root == gPop);
        CURSORINFO ci{}; ci.cbSize = sizeof ci; static HCURSOR bad[8] = {LoadCursor(0, IDC_ARROW), LoadCursor(0, IDC_HAND), LoadCursor(0, IDC_SIZEWE), LoadCursor(0, IDC_SIZENS), LoadCursor(0, IDC_SIZENWSE), LoadCursor(0, IDC_SIZENESW), LoadCursor(0, IDC_SIZEALL), LoadCursor(0, IDC_WAIT)};
        bool a = false; if (GetCursorInfo(&ci)) for (auto b : bad) a |= ci.hCursor == b;
        if (w == WM_LBUTTONUP) {
            DWORD t = GetTickCount(); bool drag = std::abs(p.x - dn.x) + std::abs(p.y - dn.y) > 10, dbl = t - tu < GetDoubleClickTime() && std::abs(p.x - lu.x) + std::abs(p.y - lu.y) < 6;
            if (!own && (drag || dbl) && !(a && arrow)) PostMessageW(gMain, gMsgSel, (WPARAM)p.x, (LPARAM)p.y); tu = t; lu = p;
        } else { if (w == WM_LBUTTONDOWN) dn = p, arrow = a; if (!own) PostMessageW(gMain, gMsgClick, 0, 0); }
    }
    return CallNextHookEx(0, c, w, l);
}
static DWORD WINAPI hookThread(void*) { HHOOK k = SetWindowsHookExW(WH_MOUSE_LL, mouseHook, GetModuleHandleW(0), 0); MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) DispatchMessageW(&m); if (k) UnhookWindowsHookEx(k); return 0; }
API void ui_start(HWND main, HWND pop, HWND ico, UINT msgSel, UINT msgClick) { gMain = main; gPop = pop; gIco = ico; gMsgSel = msgSel; gMsgClick = msgClick; CloseHandle(CreateThread(0, 0, hookThread, 0, 0, 0)); }
