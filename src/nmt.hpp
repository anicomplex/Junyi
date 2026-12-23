// 神经机器翻译推理引擎，纯 C++17，无第三方依赖。两种模型：
//   小模型  Firefox Translations 的 int8 模型（Transformer 编码器 + SSRU 解码器，约 40 MB）
//   大模型  Mozilla 教师模型，由 tools/build_model.py 转换（编码器、解码器各 6 层自注意力，2.4 亿参数）
// 束内各假设合并计算；单句时矩阵按行分给多个线程。运行时选用 VNNI / AVX2 / SSE2。
#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <atomic>
#include <memory>
#include <thread>
#include <immintrin.h>
#include <cpuid.h>

namespace nmt {
typedef std::vector<float> Vec;

// ---------------------------------------------------------------- 整数点积核
// Y[k][o] = Σ W[o][i]·X[k][i]，o∈[r0,r1)，k<nx
typedef void (*DotFn)(const int8_t* W, const int8_t* X, int in, int out, int r0, int r1, int nx, int32_t* Y);

inline void dotSse2(const int8_t* W0, const int8_t* X, int in, int out, int r0, int r1, int nx, int32_t* Y) {
    for (int o = r0; o < r1; ++o) for (int k = 0; k < nx; ++k) {
        const int8_t *W = W0 + (size_t)o * in, *x = X + (size_t)k * in; __m128i s = _mm_setzero_si128(); int i = 0;
        for (; i + 16 <= in; i += 16) {
            __m128i a = _mm_loadu_si128((const __m128i*)(x + i)), b = _mm_loadu_si128((const __m128i*)(W + i));
            __m128i al = _mm_srai_epi16(_mm_unpacklo_epi8(a, a), 8), ah = _mm_srai_epi16(_mm_unpackhi_epi8(a, a), 8);
            __m128i bl = _mm_srai_epi16(_mm_unpacklo_epi8(b, b), 8), bh = _mm_srai_epi16(_mm_unpackhi_epi8(b, b), 8);
            s = _mm_add_epi32(s, _mm_add_epi32(_mm_madd_epi16(al, bl), _mm_madd_epi16(ah, bh)));
        }
        s = _mm_add_epi32(s, _mm_shuffle_epi32(s, 0x4E)); s = _mm_add_epi32(s, _mm_shuffle_epi32(s, 0xB1));
        int32_t r = _mm_cvtsi128_si32(s); for (; i < in; ++i) r += int(x[i]) * W[i];
        Y[(size_t)k * out + o] = r;
    }
}
#define NMT_HSUM(v) __extension__({ __m128i t_ = _mm_add_epi32(_mm256_castsi256_si128(v), _mm256_extracti128_si256(v, 1)); t_ = _mm_add_epi32(t_, _mm_shuffle_epi32(t_, 0x4E)); t_ = _mm_add_epi32(t_, _mm_shuffle_epi32(t_, 0xB1)); _mm_cvtsi128_si32(t_); })
// 每行权重只读一遍，同时与最多 4 个向量相乘（瓶颈在内存带宽）。两种算法：
//   有符号  |x|·sign(w,x)，适用于任意权重
//   平移    (x+128)·w，结果由调用者扣除 128·Σw，每次乘加只要一条指令；AVX2 下要求 |w|≤64 才不会溢出（大模型满足）
#define NMT_KERNEL(NAME, TARGET, ACC) \
__attribute__((target(TARGET))) inline void NAME(const int8_t* W0, const int8_t* X, int in, int out, int r0, int r1, int nx, int32_t* Y) { \
    const __m256i c1 = _mm256_set1_epi16(1); (void)c1; \
    for (int k = 0; k < nx;) { \
        int m = nx - k >= 4 ? 4 : 1; const int8_t* x = X + (size_t)k * in; \
        for (int o = r0; o < r1; ++o) { \
            const int8_t* W = W0 + (size_t)o * in; __m256i s[4]; for (int j = 0; j < 4; ++j) s[j] = _mm256_setzero_si256(); int i = 0; \
            if (m == 4) for (; i + 32 <= in; i += 32) { if (!(i & 63)) _mm_prefetch((const char*)W + i + 1536, _MM_HINT_T0); __m256i w = _mm256_loadu_si256((const __m256i*)(W + i)); \
                __m256i a0 = _mm256_loadu_si256((const __m256i*)(x + i)), a1 = _mm256_loadu_si256((const __m256i*)(x + in + i)), a2 = _mm256_loadu_si256((const __m256i*)(x + 2 * (size_t)in + i)), a3 = _mm256_loadu_si256((const __m256i*)(x + 3 * (size_t)in + i)); \
                ACC(s[0], a0, w); ACC(s[1], a1, w); ACC(s[2], a2, w); ACC(s[3], a3, w); } \
            else for (; i + 32 <= in; i += 32) { if (!(i & 63)) _mm_prefetch((const char*)W + i + 1536, _MM_HINT_T0); __m256i w = _mm256_loadu_si256((const __m256i*)(W + i)), a0 = _mm256_loadu_si256((const __m256i*)(x + i)); ACC(s[0], a0, w); } \
            for (int j = 0; j < m; ++j) { int32_t r = NMT_HSUM(s[j]); /* 各层维数均为 32 的倍数 */ Y[(size_t)(k + j) * out + o] = r; } \
        } \
        k += m; \
    } \
}
#define ACC_AVX2(s, a, w) s = _mm256_add_epi32(s, _mm256_madd_epi16(_mm256_maddubs_epi16(_mm256_abs_epi8(a), _mm256_sign_epi8(w, a)), c1))   /* |x|,|w|≤127，不会溢出 */
#define ACC_AVX2U(s, a, w) s = _mm256_add_epi32(s, _mm256_madd_epi16(_mm256_maddubs_epi16(a, w), c1))
#define ACC_V512U(s, a, w) s = _mm256_dpbusd_epi32(s, a, w)
#define ACC_VAVXU(s, a, w) s = _mm256_dpbusd_avx_epi32(s, a, w)
NMT_KERNEL(dotAvx2, "avx2", ACC_AVX2)
NMT_KERNEL(dotAvx2U, "avx2", ACC_AVX2U)
NMT_KERNEL(dotVnni512U, "avx2,avx512vnni,avx512vl", ACC_V512U)
NMT_KERNEL(dotVnniU, "avx2,avxvnni", ACC_VAVXU)

inline bool cpuVnni() { unsigned a, b, c, d; if (__get_cpuid_max(0, nullptr) < 7) return false; __cpuid_count(7, 1, a, b, c, d); return (a >> 4) & 1; }
struct Kernels { DotFn any, small; bool anyU, smallU; const char* name; };      // any 任意权重；small 权重 |w|≤64；U 表示用平移算法
inline Kernels pick(const std::string& want = "") {
    __builtin_cpu_init(); bool a = __builtin_cpu_supports("avx2"), v = a && cpuVnni(), z = a && __builtin_cpu_supports("avx512vnni") && __builtin_cpu_supports("avx512vl");
    if (v && (want.empty() || want == "vnni")) return {dotVnniU, dotVnniU, true, true, "vnni"};
    if (z && (want.empty() || want == "vnni512")) return {dotVnni512U, dotVnni512U, true, true, "vnni512"};
    if (a && want != "sse2") return {dotAvx2, dotAvx2U, false, true, "avx2"};
    return {dotSse2, dotSse2, false, false, "sse2"};
}
inline Kernels& kern() { static Kernels k = pick(); return k; }

// 浮点：点积与 y += g·x
struct Fl { float (*dot)(const float*, const float*, int); void (*axpy)(float, const float*, float*, int); };
inline float fdotSse(const float* a, const float* b, int n) {
    __m128 s = _mm_setzero_ps(); int i = 0; for (; i + 4 <= n; i += 4) s = _mm_add_ps(s, _mm_mul_ps(_mm_loadu_ps(a + i), _mm_loadu_ps(b + i)));
    s = _mm_add_ps(s, _mm_movehl_ps(s, s)); s = _mm_add_ss(s, _mm_shuffle_ps(s, s, 1)); float r = _mm_cvtss_f32(s); for (; i < n; ++i) r += a[i] * b[i]; return r;
}
inline void faxpySse(float g, const float* x, float* y, int n) { for (int i = 0; i < n; ++i) y[i] += g * x[i]; }
__attribute__((target("avx2,fma"))) inline float fdotAvx(const float* a, const float* b, int n) {
    __m256 s = _mm256_setzero_ps(), t = s; int i = 0; for (; i + 16 <= n; i += 16) s = _mm256_fmadd_ps(_mm256_loadu_ps(a + i), _mm256_loadu_ps(b + i), s), t = _mm256_fmadd_ps(_mm256_loadu_ps(a + i + 8), _mm256_loadu_ps(b + i + 8), t);
    s = _mm256_add_ps(s, t); __m128 q = _mm_add_ps(_mm256_castps256_ps128(s), _mm256_extractf128_ps(s, 1)); q = _mm_add_ps(q, _mm_movehl_ps(q, q)); q = _mm_add_ss(q, _mm_shuffle_ps(q, q, 1)); float r = _mm_cvtss_f32(q); for (; i < n; ++i) r += a[i] * b[i]; return r;
}
__attribute__((target("avx2,fma"))) inline void faxpyAvx(float g, const float* x, float* y, int n) { __m256 k = _mm256_set1_ps(g); int i = 0; for (; i + 8 <= n; i += 8) _mm256_storeu_ps(y + i, _mm256_fmadd_ps(k, _mm256_loadu_ps(x + i), _mm256_loadu_ps(y + i))); for (; i < n; ++i) y[i] += g * x[i]; }
inline const Fl& fl() { static Fl f = [] { __builtin_cpu_init(); return __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma") ? Fl{fdotAvx, faxpyAvx} : Fl{fdotSse, faxpySse}; }(); return f; }

// ---------------------------------------------------------------- 单句内的多线程
class Team {        // 固定线程，自旋等待任务（每步计算只有几百微秒，睡眠唤醒太慢）；翻译一句的期间存在
    std::vector<std::thread> t_; std::atomic<unsigned> epoch_{0}; std::atomic<int> left_{0}; std::atomic<bool> stop_{false};
    void (*fn_)(void*, int, int) = nullptr; void* arg_ = nullptr;
public:
    int n;
    explicit Team(int k) : n(std::max(1, k)) {
        for (int i = 1; i < n; ++i) t_.emplace_back([this, i] {
            unsigned seen = 0;
            for (;;) {
                for (int spin = 0; epoch_.load(std::memory_order_acquire) == seen && !stop_.load(std::memory_order_relaxed); ++spin) if (spin < 4000) _mm_pause(); else std::this_thread::yield();
                if (stop_) return;
                ++seen; fn_(arg_, i, n); left_.fetch_sub(1, std::memory_order_release);
            }
        });
    }
    ~Team() { stop_ = true; for (auto& t : t_) t.join(); }
    template <class F> void run(F& f) {
        if (n == 1) { f(0, 1); return; }
        fn_ = [](void* a, int i, int k) { (*(F*)a)(i, k); }; arg_ = &f; left_.store(n - 1, std::memory_order_relaxed); epoch_.fetch_add(1, std::memory_order_release);
        f(0, n); for (int spin = 0; left_.load(std::memory_order_acquire); ++spin) if (spin < 4000) _mm_pause(); else std::this_thread::yield();
    }
    static Team*& cur() { thread_local Team* t = nullptr; return t; }
};
template <class F> void each(int n, F f) {        // 并行执行 f(0..n-1)
    Team* t = Team::cur(); if (!t || t->n < 2 || n < 2) { for (int i = 0; i < n; ++i) f(i); return; }
    std::atomic<int> next{0}; auto g = [&](int, int) { for (int i; (i = next.fetch_add(1, std::memory_order_relaxed)) < n;) f(i); }; t->run(g);
}

// ---------------------------------------------------------------- 基本算子
struct Dense {              // y = xW + b，W 以 [out][in] 顺序存放；row 为每行的步长（空则全部为 1/qm）
    int in = 0, out = 0;
    std::vector<int8_t> own;
    const int8_t* W = nullptr;
    const float *b = nullptr, *row = nullptr;
    const int32_t* sum = nullptr; std::vector<int32_t> ownSum;     // 每行权重之和
    float qm = 1; bool small = false;                              // small：|w|≤64
    void run(const float* x, float* y, int n = 1) const {        // x: [n][in]  y: [n][out]
        thread_local std::vector<int8_t> q; thread_local std::vector<int32_t> r; thread_local Vec u;
        const Kernels& kr = kern(); DotFn dot = small ? kr.small : kr.any; bool U = small ? kr.smallU : kr.anyU; int off = U ? 128 : 0;
        q.resize((size_t)n * in); r.resize((size_t)n * out); u.resize(n);
        for (int k = 0; k < n; ++k) {
            const float* a = x + (size_t)k * in; int8_t* d = &q[(size_t)k * in]; float m = 0;
            for (int i = 0; i < in; ++i) m = std::max(m, std::fabs(a[i]));
            float s = m > 0 ? 127.f / m : 0; for (int i = 0; i < in; ++i) d[i] = (int8_t)(_mm_cvtss_si32(_mm_set_ss(a[i] * s)) + off);
            u[k] = m / 127.f;
        }
        const int8_t* X = q.data(); int32_t* R = r.data(); const float* un = u.data(); const int32_t* ws = sum ? sum : ownSum.data();      // 大模型的行和在文件里，小模型的在载入时算出
        std::atomic<int> next{0}; int grain = std::max(64, out / 256);
        auto part = [&](int, int) {                              // 动态领取：大小核混合的处理器上，快核多做
            for (int o0; (o0 = next.fetch_add(grain, std::memory_order_relaxed)) < out;) {      // 分块：同一块权重留在缓存里供所有向量使用
                int o1 = std::min(out, o0 + grain); dot(W, X, in, out, o0, o1, n, R);
                for (int k = 0; k < n; ++k) {
                    int32_t* a = R + (size_t)k * out; float* d = y + (size_t)k * out; float g = un[k] / qm;
                    if (U) for (int o = o0; o < o1; ++o) a[o] -= ws[o] * 128;
                    if (row) for (int o = o0; o < o1; ++o) d[o] = a[o] * un[k] * row[o]; else for (int o = o0; o < o1; ++o) d[o] = a[o] * g;
                    if (b) for (int o = o0; o < o1; ++o) d[o] += b[o];
                }
            }
        };
        Team* t = Team::cur();
        if (t && t->n > 1 && (int64_t)in * out * n > 200000) t->run(part); else part(0, 1);
    }
};

struct Norm {
    const float *scale = nullptr, *bias = nullptr;
    void run(float* x, int n) const {
        float m = 0, v = 0;
        for (int i = 0; i < n; ++i) m += x[i];
        m /= n;
        for (int i = 0; i < n; ++i) v += (x[i] - m) * (x[i] - m);
        float s = 1.f / std::sqrt(v / n + 1e-9f);
        for (int i = 0; i < n; ++i) x[i] = (x[i] - m) * s * scale[i] + bias[i];
    }
};

struct Attn { Dense q, k, v, o; Norm ln; };
struct Ffn  { Dense w1, w2; Norm ln; };
struct Ssru { Dense w, f; Norm ln; };

// ---------------------------------------------------------------- 模型
class Model {
public:
    int dim = 0, heads = 8, vocab = 0, srcVocab = 0;
    std::vector<Attn> encSelf, decCtx, decSelf;       // decSelf 与 decRnn 二选一
    std::vector<Ffn> encFfn, decFfn;
    std::vector<Ssru> decRnn;
    const int8_t *srcEmb = nullptr, *trgEmb = nullptr;
    const float *srcRow = nullptr, *trgRow = nullptr;
    float srcQ = 1, trgQ = 1;
    Dense out;
    Vec posTab;                                        // 正弦位置编码
    int layers() const { return (int)decCtx.size(); }

    // data 在模型生命周期内必须保持有效（内存映射）
    bool load(const uint8_t* data, size_t size) {
        if (!(size > 64 && !memcmp(data, "MYCONMT1", 8) ? loadBig(data, size) : loadSmall(data, size))) return false;
        posTab.resize((size_t)1024 * dim); int h = dim / 2;
        for (int j = 0; j < h; ++j) { float f = std::pow(10000.f, 2.f * j / dim); for (int p = 0; p < 1024; ++p) posTab[(size_t)p * dim + j] = std::sin(p / f), posTab[(size_t)p * dim + h + j] = std::cos(p / f); }
        return true;
    }

private:
    // 大模型：int8 权重 + 每行步长。各张量按固定顺序存放，64 字节对齐
    bool loadBig(const uint8_t* data, size_t size) {
        int32_t h[8]; memcpy(h, data + 8, 32); dim = h[0]; heads = h[1]; int ffn = h[2], ne = h[3], nd = h[4]; srcVocab = h[5]; vocab = h[6]; bool tied = h[7];
        if (dim < 64 || dim > 4096 || heads < 1 || dim % heads || ne < 1 || nd < 1 || ne > 24 || nd > 24 || ffn > 65536 || srcVocab > 500000 || vocab > 500000) return false;
        size_t at = 64; bool ok = true;
        auto take = [&](size_t n) -> const uint8_t* { const uint8_t* p = data + at; if (at + n > size) { ok = false; return data; } at = (at + n + 63) & ~(size_t)63; return p; };
        auto fl = [&](int n) { return (const float*)take((size_t)n * 4); };
        auto dense = [&](int in, int o) { Dense d; d.in = in; d.out = o; d.W = (const int8_t*)take((size_t)in * o); d.row = fl(o); d.sum = (const int32_t*)fl(o); d.b = fl(o); d.small = true; return d; };
        auto norm = [&] { Norm n; n.scale = fl(dim); n.bias = fl(dim); return n; };
        auto attn = [&] { Attn a; a.q = dense(dim, dim); a.k = dense(dim, dim); a.v = dense(dim, dim); a.o = dense(dim, dim); a.ln = norm(); return a; };
        auto feed = [&] { Ffn f; f.w1 = dense(dim, ffn); f.w2 = dense(ffn, dim); f.ln = norm(); return f; };
        trgEmb = (const int8_t*)take((size_t)vocab * dim); trgRow = fl(vocab); out.sum = (const int32_t*)fl(vocab); out.small = true;
        if (tied) srcEmb = trgEmb, srcRow = trgRow; else srcEmb = (const int8_t*)take((size_t)srcVocab * dim), srcRow = fl(srcVocab), fl(srcVocab);
        out.in = dim; out.out = vocab; out.W = trgEmb; out.row = trgRow; out.b = fl(vocab);
        for (int l = 0; l < ne && ok; ++l) { encSelf.push_back(attn()); encFfn.push_back(feed()); }
        for (int l = 0; l < nd && ok; ++l) { decSelf.push_back(attn()); decCtx.push_back(attn()); decFfn.push_back(feed()); }
        return ok;
    }
    bool loadSmall(const uint8_t* data, size_t size) {
        struct T { const uint8_t* p; int r, c; size_t len; };
        std::unordered_map<std::string, T> t;
        auto u64 = [&](size_t o) { uint64_t v; memcpy(&v, data + o, 8); return v; };
        if (size < 16 || u64(0) != 1) return false;
        size_t n = u64(8), o = 16;
        if (n > 10000 || size < 16 + n * 32) return false;
        struct H { uint64_t nl, ty, sl, dl; };
        std::vector<H> h(n);
        memcpy(h.data(), data + o, n * 32); o += n * 32;
        std::vector<std::string> names; std::vector<std::pair<int, int>> sh;
        for (auto& x : h) { if (o + x.nl > size || !x.nl) return false; names.emplace_back((const char*)data + o, x.nl - 1); o += x.nl; }
        for (auto& x : h) {
            if (o + x.sl * 4 > size) return false;
            std::vector<int> s(x.sl); memcpy(s.data(), data + o, x.sl * 4); o += x.sl * 4;
            sh.push_back({s.size() > 1 ? s[s.size() - 2] : 1, s.empty() ? 0 : s.back()});
        }
        if (o + 8 > size) return false;
        o += 8 + u64(o);
        for (size_t i = 0; i < n; ++i) {
            if (o + h[i].dl > size) return false;
            t[names[i]] = {data + o, sh[i].first, sh[i].second, (size_t)h[i].dl}; o += h[i].dl;
        }
        bool ok = true;
        auto sums = [](Dense& d) { d.ownSum.resize(d.out); for (int o = 0; o < d.out; ++o) { int32_t q = 0; for (int i = 0; i < d.in; ++i) q += d.W[(size_t)o * d.in + i]; d.ownSum[o] = q; } };
        auto fl = [&](const std::string& s) -> const float* {
            auto it = t.find(s); if (it == t.end()) { ok = false; return nullptr; }
            return (const float*)it->second.p;
        };
        auto qmult = [&](const T& x) { float f; memcpy(&f, x.p + (size_t)x.r * x.c, 4); return f; };
        auto dense = [&](const std::string& w, const std::string& b) {
            Dense d; auto it = t.find(w); if (it == t.end()) { ok = false; return d; }
            const T& x = it->second; d.in = x.r; d.out = x.c; d.qm = qmult(x);
            const int8_t* s = (const int8_t*)x.p;
            d.own.resize((size_t)x.r * x.c);
            // 文件中的 _W 矩阵已按 intgemm 约定转置存放，即每个输出单元的权重连续
            for (size_t i = 0; i < d.own.size(); ++i) d.own[i] = std::max<int8_t>(s[i], -127);
            d.W = d.own.data(); sums(d);
            if (!b.empty()) d.b = fl(b);
            return d;
        };
        auto attn = [&](const std::string& p) {
            Attn a; a.q = dense(p + "_Wq", p + "_bq"); a.k = dense(p + "_Wk", p + "_bk"); a.v = dense(p + "_Wv", p + "_bv");
            a.o = dense(p + "_Wo", p + "_bo"); a.ln = {fl(p + "_Wo_ln_scale"), fl(p + "_Wo_ln_bias")}; return a;
        };
        auto ffn = [&](const std::string& p) {
            Ffn f; f.w1 = dense(p + "_W1", p + "_b1"); f.w2 = dense(p + "_W2", p + "_b2");
            f.ln = {fl(p + "_ffn_ln_scale"), fl(p + "_ffn_ln_bias")}; return f;
        };
        for (int l = 1; t.count("encoder_l" + std::to_string(l) + "_self_Wq"); ++l) {
            std::string p = "encoder_l" + std::to_string(l);
            encSelf.push_back(attn(p + "_self")); encFfn.push_back(ffn(p + "_ffn"));
        }
        for (int l = 1; t.count("decoder_l" + std::to_string(l) + "_rnn_W"); ++l) {
            std::string p = "decoder_l" + std::to_string(l);
            Ssru r; r.w = dense(p + "_rnn_W", ""); r.f = dense(p + "_rnn_Wf", p + "_rnn_bf");
            r.ln = {fl(p + "_rnn_ffn_ln_scale"), fl(p + "_rnn_ffn_ln_bias")};
            decRnn.push_back(std::move(r)); decCtx.push_back(attn(p + "_context")); decFfn.push_back(ffn(p + "_ffn"));
        }
        auto se = t.find(t.count("Wemb") ? "Wemb" : "encoder_Wemb"), te = t.find(t.count("Wemb") ? "Wemb" : "decoder_Wemb");
        if (se == t.end() || te == t.end() || encSelf.empty() || decRnn.empty()) return false;
        srcEmb = (const int8_t*)se->second.p; srcQ = qmult(se->second); srcVocab = se->second.r;
        trgEmb = (const int8_t*)te->second.p; trgQ = qmult(te->second);
        dim = te->second.c; vocab = te->second.r;
        out.in = dim; out.out = vocab; out.W = trgEmb; out.qm = trgQ; sums(out); out.b = fl("decoder_ff_logit_out_b");
        return ok;
    }

public:
    void addPos(float* x, int pos) const {
        if (pos < 1024) { const float* p = &posTab[(size_t)pos * dim]; for (int j = 0; j < dim; ++j) x[j] += p[j]; }
    }
    void embed(bool src, int id, int pos, float* x) const {
        const int8_t* E = src ? srcEmb : trgEmb; const float* R = src ? srcRow : trgRow;
        if (id < 0) std::fill(x, x + dim, 0.f);
        else { float s = std::sqrt((float)dim) * (R ? R[id] : 1 / (src ? srcQ : trgQ)); const int8_t* e = E + (size_t)id * dim; for (int i = 0; i < dim; ++i) x[i] = e[i] * s; }
        addPos(x, pos);
    }
    // 多头注意力的加权求和（q 已投影）；key(i)/val(i) 返回第 i 个位置的向量
    template <class K, class V> void mix(const float* q, K key, V val, int len, float* c) const {
        int dh = dim / heads; float sc = 1.f / std::sqrt((float)dh); const Fl& F = fl(); thread_local Vec w; w.resize(len); std::fill(c, c + dim, 0.f);
        for (int h = 0; h < heads; ++h) {
            float mx = -1e30f, sum = 0;
            for (int i = 0; i < len; ++i) { w[i] = F.dot(q + h * dh, key(i) + h * dh, dh) * sc; mx = std::max(mx, w[i]); }
            for (int i = 0; i < len; ++i) { w[i] = std::exp(w[i] - mx); sum += w[i]; }
            for (int i = 0; i < len; ++i) { w[i] /= sum; if (w[i] < 1e-7f) continue; F.axpy(w[i], val(i) + h * dh, c + h * dh, dh); }
        }
    }
    void addNorm(Vec& x, const Vec& y, const Norm& ln, int n) const { each(n, [&](int i) { float* p = &x[(size_t)i * dim]; const float* q = &y[(size_t)i * dim]; for (int j = 0; j < dim; ++j) p[j] += q[j]; ln.run(p, dim); }); }
    void feed(const Ffn& f, Vec& x, int n) const {
        thread_local Vec h, y; h.resize((size_t)n * f.w1.out); y.resize((size_t)n * dim);
        f.w1.run(x.data(), h.data(), n); for (float& v : h) v = v > 0 ? v : 0;
        f.w2.run(h.data(), y.data(), n); addNorm(x, y, f.ln, n);
    }

    struct Ctx { int len; std::vector<Vec> K, V; };       // 编码结果：每个解码层的 K/V
    Ctx encode(const std::vector<int>& ids) const {
        int n = (int)ids.size(); size_t N = (size_t)n * dim; Vec x(N), y(N), Q(N), K(N), V(N), C(N);
        for (int i = 0; i < n; ++i) embed(true, ids[i] < srcVocab ? ids[i] : 1, i, &x[(size_t)i * dim]);
        for (size_t l = 0; l < encSelf.size(); ++l) {
            const Attn& a = encSelf[l]; a.q.run(x.data(), Q.data(), n); a.k.run(x.data(), K.data(), n); a.v.run(x.data(), V.data(), n);
            each(n, [&](int i) { mix(&Q[(size_t)i * dim], [&](int p) { return &K[(size_t)p * dim]; }, [&](int p) { return &V[(size_t)p * dim]; }, n, &C[(size_t)i * dim]); });
            a.o.run(C.data(), y.data(), n); addNorm(x, y, a.ln, n); feed(encFfn[l], x, n);
        }
        Ctx c; c.len = n;
        for (auto& a : decCtx) { Vec k(N), v(N); a.k.run(x.data(), k.data(), n); a.v.run(x.data(), v.data(), n); c.K.push_back(std::move(k)); c.V.push_back(std::move(v)); }
        return c;
    }
    // 解码状态。小模型：SSRU 记忆 [层][dim]；大模型：历史各位置的 K/V，前缀由各假设共享
    struct State { Vec rnn; std::vector<std::shared_ptr<Vec>> kv; };
    State start() const { State s; if (!decRnn.empty()) s.rnn.assign((size_t)layers() * dim, 0.f); return s; }
    // 一步：n 个假设（位置相同）一起算。logp [n][vocab]
    void step(const Ctx* const* c, const std::vector<int>& prev, int pos, const std::vector<State*>& st, Vec& logp) const {
        int n = (int)prev.size(), L = layers(); size_t N = (size_t)n * dim; Vec x(N), y(N), q(N), k(N), v(N), m(N);
        for (int i = 0; i < n; ++i) { embed(false, prev[i], pos, &x[(size_t)i * dim]); if (!decSelf.empty()) st[i]->kv.push_back(std::make_shared<Vec>((size_t)L * 2 * dim)); }
        for (int l = 0; l < L; ++l) {
            if (!decRnn.empty()) {
                decRnn[l].f.run(x.data(), q.data(), n); decRnn[l].w.run(x.data(), m.data(), n);
                for (int i = 0; i < n; ++i) { float *s = &st[i]->rnn[(size_t)l * dim], *p = &x[(size_t)i * dim]; for (int j = 0; j < dim; ++j) { float g = 1.f / (1.f + std::exp(-q[(size_t)i * dim + j])); s[j] = g * s[j] + (1 - g) * m[(size_t)i * dim + j]; p[j] += s[j] > 0 ? s[j] : 0; } decRnn[l].ln.run(p, dim); }
            } else {
                const Attn& a = decSelf[l]; a.q.run(x.data(), q.data(), n); a.k.run(x.data(), k.data(), n); a.v.run(x.data(), v.data(), n); size_t o = (size_t)l * 2 * dim;
                each(n, [&](int i) {
                    auto& h = st[i]->kv; float* d = h.back()->data() + o; memcpy(d, &k[(size_t)i * dim], dim * 4); memcpy(d + dim, &v[(size_t)i * dim], dim * 4);
                    mix(&q[(size_t)i * dim], [&](int p) { return h[p]->data() + o; }, [&](int p) { return h[p]->data() + o + dim; }, (int)h.size(), &m[(size_t)i * dim]);
                });
                a.o.run(m.data(), y.data(), n); addNorm(x, y, a.ln, n);
            }
            const Attn& a = decCtx[l]; a.q.run(x.data(), q.data(), n);
            each(n, [&](int i) { const float *K = c[i]->K[l].data(), *V = c[i]->V[l].data(); mix(&q[(size_t)i * dim], [&](int p) { return K + (size_t)p * dim; }, [&](int p) { return V + (size_t)p * dim; }, c[i]->len, &m[(size_t)i * dim]); });
            a.o.run(m.data(), y.data(), n); addNorm(x, y, a.ln, n); feed(decFfn[l], x, n);
        }
        logp.resize((size_t)n * vocab); out.run(x.data(), logp.data(), n);
        each(n, [&](int i) {
            float *p = &logp[(size_t)i * vocab], mx = -1e30f; for (int j = 0; j < vocab; ++j) mx = std::max(mx, p[j]);
            double sum = 0; for (int j = 0; j < vocab; ++j) if (p[j] > mx - 16) sum += std::exp(p[j] - mx);
            float z = mx + (float)std::log(sum); for (int j = 0; j < vocab; ++j) p[j] -= z;
        });
    }
};

// ---------------------------------------------------------------- SentencePiece (unigram)
class Spm {
    struct P { int id; float score; };
    std::vector<std::string> piece_; std::vector<uint8_t> type_;
    std::unordered_map<std::string_view, P> map_;
    std::vector<uint32_t> trie_; std::string norm_;
    size_t maxLen_ = 1; float minScore_ = 0; int byteId_[256];
    static uint64_t varint(const uint8_t*& p, const uint8_t* e) { uint64_t v = 0; int s = 0; while (p < e) { uint8_t b = *p++; v |= uint64_t(b & 127) << s; if (b < 128) break; s += 7; } return v; }
    template <class F> static void fields(const uint8_t* p, const uint8_t* e, F f) {
        while (p < e) {
            uint64_t k = varint(p, e); int wt = k & 7; const uint8_t* b = p; size_t n = 0; uint64_t v = 0;
            if (wt == 0) v = varint(p, e);
            else if (wt == 2) { n = varint(p, e); b = p; if (n > size_t(e - p)) return; p += n; }
            else if (wt == 5) { n = 4; b = p; p += 4; } else if (wt == 1) { n = 8; b = p; p += 8; } else return;
            f(int(k >> 3), b, n, v);
        }
    }
public:
    static int u8len(unsigned char c) { return c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; }
    bool load(const uint8_t* d, size_t n) {
        std::vector<float> sc; std::fill(byteId_, byteId_ + 256, 1);
        fields(d, d + n, [&](int f, const uint8_t* b, size_t len, uint64_t) {
            if (f == 1) {
                std::string s; float score = 0; int ty = 1;
                fields(b, b + len, [&](int g, const uint8_t* q, size_t m, uint64_t v) {
                    if (g == 1) s.assign((const char*)q, m); else if (g == 2) memcpy(&score, q, 4); else if (g == 3) ty = (int)v; });
                for (size_t i; (i = s.find("\xE2\x96\x81")) != std::string::npos;) s.replace(i, 3, " ");
                piece_.push_back(s); type_.push_back((uint8_t)ty); sc.push_back(score);
            } else if (f == 3) fields(b, b + len, [&](int g, const uint8_t* q, size_t m, uint64_t) {
                if (g == 2 && m > 4) {
                    uint32_t ts; memcpy(&ts, q, 4); if (ts + 4 > m) return;
                    trie_.resize(ts / 4); memcpy(trie_.data(), q + 4, ts); norm_.assign((const char*)q + 4 + ts, m - 4 - ts);
                } });
        });
        if (piece_.size() < 100) return false;
        for (size_t i = 0; i < piece_.size(); ++i) {
            if (type_[i] == 6) byteId_[strtol(piece_[i].c_str() + 3, nullptr, 16) & 255] = (int)i;
            if (type_[i] != 1) continue;
            map_[piece_[i]] = {(int)i, sc[i]}; maxLen_ = std::max(maxLen_, piece_[i].size()); minScore_ = std::min(minScore_, sc[i]);
        }
        return true;
    }
    // 规范化 (NFKC)，压缩空白，首部补一个空格
    std::string normalize(const std::string& s) const {
        std::string r = " ";
        auto put = [&](const char* p, size_t n) { for (size_t i = 0; i < n; ++i) { if (p[i] == ' ' && r.back() == ' ') continue; r += p[i]; } };
        for (size_t i = 0; i < s.size();) {
            size_t best = 0; uint32_t val = 0;
            if (!trie_.empty()) {
                auto off = [](uint32_t u) { return (u >> 10) << ((u & (1u << 9)) >> 6); };
                size_t pos = off(trie_[0]);
                for (size_t k = i; k < s.size(); ++k) {
                    uint8_t c = s[k]; pos ^= c; if (pos >= trie_.size()) break;
                    uint32_t u = trie_[pos]; if ((u & ((1u << 31) | 0xFF)) != c) break;
                    pos ^= off(u); if (pos >= trie_.size()) break;
                    if ((u >> 8) & 1) { best = k + 1 - i; val = trie_[pos] & 0x7FFFFFFF; }
                }
            }
            if (best && val < norm_.size()) { const char* p = norm_.c_str() + val; put(p, strlen(p)); i += best; }
            else { size_t n = std::min<size_t>(u8len(s[i]), s.size() - i); put(&s[i], n); i += n; }
        }
        while (r.size() > 1 && r.back() == ' ') r.pop_back();
        return r;
    }
    struct Tok { int id; uint32_t beg, end; };
    std::vector<Tok> encode(const std::string& t) const {     // t 已规范化；Viterbi 最优切分
        size_t n = t.size(); std::vector<float> best(n + 1, -1e30f); std::vector<int> from(n + 1, -1), id(n + 1, 1);
        best[0] = 0;
        for (size_t i = 0; i < n;) {
            size_t cl = std::min<size_t>(u8len(t[i]), n - i); bool single = false;
            for (size_t e = i + cl; e <= n && e - i <= maxLen_;) {
                auto it = map_.find(std::string_view(t).substr(i, e - i));
                if (it != map_.end()) { if (e == i + cl) single = true; float s = best[i] + it->second.score; if (s > best[e]) best[e] = s, from[e] = (int)i, id[e] = it->second.id; }
                if (e == n) break;
                e = std::min(n, e + u8len(t[e]));
            }
            if (!single) { float s = best[i] + minScore_ - 10; if (s > best[i + cl]) best[i + cl] = s, from[i + cl] = (int)i, id[i + cl] = 1; }
            i += cl;
        }
        std::vector<Tok> r;
        for (int e = (int)n; e > 0; e = from[e]) {
            if (id[e] == 1) for (int k = e - 1; k >= from[e]; --k) r.push_back({byteId_[(uint8_t)t[k]], (uint32_t)from[e], (uint32_t)e});
            else r.push_back({id[e], (uint32_t)from[e], (uint32_t)e});
        }
        std::reverse(r.begin(), r.end()); return r;
    }
    std::string decode(const std::vector<int>& ids) const {
        std::string r;
        for (int i : ids) { if (type_[i] == 6) r += (char)strtol(piece_[i].c_str() + 3, nullptr, 16); else if (type_[i] == 1) r += piece_[i]; }
        for (size_t i = 0; i < r.size();) {                                  // 生僻字按字节生成，偶尔少一个字节：不完整的字去掉
            uint8_t c = r[i]; size_t n = c < 0x80 ? 1 : c >= 0xC2 && c < 0xE0 ? 2 : c >= 0xE0 && c < 0xF0 ? 3 : c >= 0xF0 && c < 0xF5 ? 4 : 0; bool ok = n && i + n <= r.size(); for (size_t k = 1; ok && k < n; ++k) ok = ((uint8_t)r[i + k] & 0xC0) == 0x80;
            if (ok) i += n; else r.erase(i, 1);
        }
        size_t b = r.find_first_not_of(' '); return b == std::string::npos ? "" : r.substr(b);
    }
    bool control(int i) const { return type_[i] != 1 && type_[i] != 6; }
    size_t size() const { return piece_.size(); }
};

// ---------------------------------------------------------------- 翻译器
class Translator {
public:
    Model model; Spm src, trg; int beam = 4; bool trgSpaces = false;   // trgSpaces: 目标语言用空格分词（英语）
    std::atomic<bool>* cancel = nullptr;
    struct Best { std::string text; float score; };                    // score：每词平均对数概率

    std::string sentence(const std::string& t) const { auto r = batch({t}, 1); return r.empty() || r[0].empty() ? "" : r[0][0].text; }
    // 若干句一起做束搜索：每步各句的候选合成一批，权重只从内存读一遍（大模型的瓶颈是内存带宽）
    std::vector<std::vector<Best>> batch(const std::vector<std::string>& texts, int want) const {
        struct Hyp { std::vector<int> out; float score = 0; Model::State st; };
        struct Job { Model::Ctx ctx; int maxOut = 0; std::vector<Hyp> live, done; };
        std::vector<Job> js(texts.size()); std::vector<std::vector<Best>> res(texts.size()); Vec LP; size_t V = model.vocab;
        auto normScore = [](const Hyp& h) { return h.score / ((float)h.out.size() + 1.f); };
        for (size_t i = 0; i < texts.size(); ++i) {
            if (cancel && *cancel) return {};
            std::vector<int> ids; for (auto& t : src.encode(src.normalize(texts[i]))) ids.push_back(t.id);
            if (ids.empty()) continue;
            ids.push_back(0); js[i].ctx = model.encode(ids); js[i].maxOut = std::min(400, (int)ids.size() * 3 + 12);
            js[i].live.resize(1); js[i].live[0].st = model.start();
        }
        for (int pos = 0;; ++pos) {
            if (cancel && *cancel) return {};
            std::vector<int> prev; std::vector<Model::State*> st; std::vector<const Model::Ctx*> cx;
            for (auto& j : js) if (pos < j.maxOut) for (auto& h : j.live) prev.push_back(h.out.empty() ? -1 : h.out.back()), st.push_back(&h.st), cx.push_back(&j.ctx);
            if (prev.empty()) break;
            model.step(cx.data(), prev, pos, st, LP); size_t at = 0;
            for (auto& j : js) if (pos < j.maxOut && !j.live.empty()) {
                struct Cand { float s; int h, tok; }; std::vector<Cand> cand;
                for (size_t hi = 0; hi < j.live.size(); ++hi, ++at) {
                    float* lp = &LP[at * V]; for (int i = 1; i < 7; ++i) lp[i] = -1e9f;
                    std::vector<int> top; int k = beam + 1; float thr = -1e30f;
                    for (int i = 0; i < (int)V; ++i) if (lp[i] > thr || (int)top.size() < k) {
                        top.insert(std::upper_bound(top.begin(), top.end(), i, [&](int a, int b) { return lp[a] > lp[b]; }), i);
                        if ((int)top.size() > k) top.pop_back();
                        if ((int)top.size() == k) thr = lp[top.back()];
                    }
                    for (int i : top) cand.push_back({j.live[hi].score + lp[i], (int)hi, i});
                }
                std::stable_sort(cand.begin(), cand.end(), [](const Cand& a, const Cand& b) { return a.s > b.s; });
                std::vector<Hyp> next;
                for (auto& c : cand) {
                    if ((int)(next.size() + j.done.size()) >= beam) break;
                    Hyp h = j.live[c.h]; h.score = c.s;
                    if (c.tok == 0) { h.st = {}; j.done.push_back(std::move(h)); continue; }
                    h.out.push_back(c.tok);
                    size_t n = h.out.size(); bool loop = false;                 // 抑制循环复读
                    for (size_t p = 1; p <= 8 && !loop; ++p) if (n >= p * 4) { loop = true; for (size_t i = 0; i < p * 3; ++i) if (h.out[n - 1 - i] != h.out[n - 1 - i - p]) { loop = false; break; } }
                    if (loop) h.score -= 20;
                    next.push_back(std::move(h));
                }
                j.live.swap(next);
            }
        }
        for (size_t i = 0; i < js.size(); ++i) {
            auto& d = js[i].done; for (auto& h : js[i].live) d.push_back(h);
            std::stable_sort(d.begin(), d.end(), [&](const Hyp& a, const Hyp& c) { return normScore(a) > normScore(c); });
            for (auto& h : d) if ((int)res[i].size() < want) res[i].push_back({trg.decode(h.out), normScore(h)});
        }
        return res;
    }
    // 打分：本模型认为 text 译成各候选的每词平均对数概率（用于回译核对）
    // gap：outs 里连续多少个词元都“推不出来”（多半是漏译的一截），0 为没有
    std::vector<float> score(const std::vector<std::string>& texts, const std::vector<std::string>& outs, std::vector<int>* gap = nullptr) const {
        size_t n = texts.size(); std::vector<Model::Ctx> cs; std::vector<std::vector<int>> y; size_t mx = 0;
        for (size_t i = 0; i < n; ++i) {
            std::vector<int> a, b; for (auto& t : src.encode(src.normalize(texts[i]))) a.push_back(t.id);
            a.push_back(0); if (a.size() > 400) a.resize(400);
            cs.push_back(i && texts[i] == texts[i - 1] ? cs.back() : model.encode(a));
            for (auto& t : trg.encode(trg.normalize(outs[i]))) b.push_back(t.id);
            b.push_back(0); if (b.size() > 400) b.resize(400);
            mx = std::max(mx, b.size()); y.push_back(b);
        }
        std::vector<Model::State> st(n, model.start()); std::vector<float> r(n, 0.f); Vec LP; std::vector<std::vector<float>> each(gap ? n : 0);
        for (size_t p = 0; p < mx; ++p) {
            std::vector<int> prev, id; std::vector<Model::State*> s; std::vector<const Model::Ctx*> cx;
            for (size_t i = 0; i < n; ++i) if (p < y[i].size()) id.push_back((int)i), prev.push_back(p ? y[i][p - 1] : -1), s.push_back(&st[i]), cx.push_back(&cs[i]);
            if (cancel && *cancel) return {};
            model.step(cx.data(), prev, (int)p, s, LP);
            for (size_t k = 0; k < id.size(); ++k) { float q = std::max(-20.f, LP[k * model.vocab + y[id[k]][p]]); r[id[k]] += q; if (gap) each[id[k]].push_back(q); }
        }
        if (gap) { gap->assign(n, 0); for (size_t i = 0; i < n; ++i) { auto& e = each[i]; for (size_t a = 0; a < e.size();) { if (e[a] >= -3.5f) { ++a; continue; } size_t j = a; int low = 0; while (j < e.size() && (e[j] < -3.5f || (j + 1 < e.size() && e[j + 1] < -3.5f))) low += e[j] < -3.5f, ++j; (*gap)[i] = std::max((*gap)[i], low); a = j; } } }
        for (size_t i = 0; i < n; ++i) r[i] /= y[i].size();
        return r;
    }
};
} // namespace nmt
