// 孢子印：把菌盖扣在卡纸上过夜，孢子从菌褶间落下留下的放射状印痕。这里按菌褶的几何结构生成，
// 输出 n×n 的不透明度图（0..255）。同一 seed 得到同一枚印。
// 印会动：褶线像水里的菌丝一样缓缓摆动，浓淡顺着褶线向外流；鼠标划过时，近处的褶线被带动、向两边分开，再慢慢荡回来。
// 与时间无关的几何量只在建立时算一次；每帧先在粗网格上算出各处偏了多少，再逐像素取用。
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <vector>
#include <thread>
#include <emmintrin.h>
namespace spore {
inline uint32_t mix(uint32_t h) { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; return h ^ (h >> 16); }
inline float rnd(uint32_t a, uint32_t b, uint32_t s) { return (mix(a * 374761393u + mix(b * 668265263u + s)) >> 8) * (1.f / 16777216.f); }
inline float noise(float x, float y, uint32_t s) {                    // 平滑噪声 0..1
    float fx = std::floor(x), fy = std::floor(y), u = x - fx, v = y - fy; uint32_t i = (uint32_t)(int)fx, j = (uint32_t)(int)fy; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
    float a = rnd(i, j, s), b = rnd(i + 1, j, s), c = rnd(i, j + 1, s), d = rnd(i + 1, j + 1, s); return (a + (b - a) * u) * (1 - v) + (c + (d - c) * u) * v;
}
inline float step(float a, float b, float x) { float t = (x - a) / (b - a); t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3 - 2 * t); }
template <class F> void parallel(int n, F f) { int T = std::max(1u, std::min(8u, std::thread::hardware_concurrency())); std::vector<std::thread> ts; for (int i = 0; i < T; ++i) ts.emplace_back(f, (int)((int64_t)n * i / T), (int)((int64_t)n * (i + 1) / T)); for (auto& t : ts) t.join(); }

struct Print {
    static constexpr float PI = 3.14159265f; static constexpr int M = 64, S = M + 1, FLOW = 64;                // 偏移量在 64×64 的网格上算，中间插值；流动纹理沿半径 64 格一循环
    struct Px { float g, sr, arc, env, add; }; struct Row { int x, n; size_t at; }; struct Node { float s, a, b, tx, ty, pull; };   // 褶线区内每个像素的几何量
    uint32_t seed; int n, G; std::vector<Px> px; std::vector<Row> rows; std::vector<uint8_t> dust; std::vector<float> warp, len, flow, gap, bend, u, v; std::vector<Node> node; double now = 0; bool calm = true;

    Print(uint32_t seed, int n) : seed(seed), n(n), G(78 + mix(seed) % 26) {
        const float R = .40f, ex = .035f * (rnd(1, 1, seed) - .5f), ey = .035f * (rnd(2, 1, seed) - .5f), wind = rnd(3, 1, seed) * 2 * PI;   // 菌柄略偏心；孢子随气流飘向一侧
        warp.resize(3 * G + 2); len.resize(3 * G * 3 + 3); for (int i = 0; i < 3 * G + 2; ++i) warp[i] = (rnd(i % G, 7, seed) - .5f) * .55f;       // 按褶编号的参数各铺三圈，查表时不必取余
        for (int i = 0; i <= 3 * G; ++i) { int k = i % G; len[i * 3] = .40f + .30f * rnd(k, 9, seed); len[i * 3 + 1] = .62f + .30f * rnd(G + k, 9, seed); len[i * 3 + 2] = .74f + .26f * rnd(G * 2 + k, 9, seed); }
        flow.resize((3 * G * 3 + 2) * FLOW); for (int i = 0; i < 3 * G * 3 + 2; ++i) for (int j = 0; j < FLOW; ++j) flow[i * FLOW + j] = rnd(j, i % (3 * G), seed + 2);
        // 摆动：两列沿半径向外传的慢波。相邻的褶一起动，不同方向先后不一；近菌柄处不动，越往外幅度越大
        float ph[4]; for (int i = 0; i < 4; ++i) ph[i] = rnd(i, 11, seed) * 2 * PI; node.resize(S * S); bend.assign(S * S, 0); u.assign(S * S, 0); v.assign(S * S, 0); gap = warp;
        for (int j = 0; j < S; ++j) for (int i = 0; i < S; ++i) {
            float x = (float)i / M - .5f, y = (float)j / M - .5f, d = std::max(1e-4f, std::sqrt(x * x + y * y)), r = d / R, a = std::atan2(y, x);
            node[j * S + i] = {G / (2 * PI) * step(.10f, 1.f, r), 3.4f * r + ph[0] + 1.3f * std::sin(a + ph[1]), 5.6f * r + ph[2] + 1.7f * std::sin(a * 2 + ph[3]), -y / d, x / d, G / (2 * PI) / d * step(.05f, .30f, d)};
        }
        rows.assign(n, Row{0, 0, 0}); dust.assign((size_t)n * n, 0); std::vector<std::vector<Px>> got(n);
        parallel(n, [&](int a0, int a1) { for (int r = a0; r < a1; ++r) line(r, got[r], R, ex, ey, wind); });
        size_t all = 0; for (int r = 0; r < n; ++r) { rows[r].at = all; all += got[r].size(); } px.resize(all); for (int r = 0; r < n; ++r) if (!got[r].empty()) memcpy(&px[rows[r].at], got[r].data(), got[r].size() * sizeof(Px));
    }
    void line(int y, std::vector<Px>& out, float R, float ex, float ey, float wind) {
        int first = -1, last = -1; out.resize(n);
        for (int x = 0; x < n; ++x) {
            float px = (x + .5f) / n - .5f, py = (y + .5f) / n - .5f, th = std::atan2(py, px), rr = std::sqrt(px * px + py * py);
            float rim = R * (1 + .022f * std::sin(th * 2 + seed % 7) + .012f * std::sin(th * 5 + seed % 11) + .010f * (noise(th * 9 + 40, 3, seed) - .5f)), t = rr / rim;
            float k = 1 - (t > 1 ? 1 : t), sx = px - ex * k, sy = py - ey * k, sr = std::sqrt(sx * sx + sy * sy) / rim, a = std::atan2(sy, sx);
            a += .030f * std::sin(sr * 5.2f + seed % 5) + .012f * (noise(sr * 7, a * 3 + 20, seed + 1) - .5f);     // 菌褶微微弯曲
            float inner = step(.125f, .23f, sr), outer = 1 - step(.93f, 1.015f, t), rub = (.90f + .20f * rnd(y, x, seed + 6)) * (1 - step(.44f, .5f, rr));
            float env = inner * outer * (.70f + .30f * step(.2f, .8f, sr)) * (.50f + .50f * step(.15f, .85f, noise(px * 6 + 9, py * 6 + 9, seed + 3))) * 1.42f * rub;       // 落粉的浓淡
            float halo = t > .9f ? std::exp(-(t - .9f) * (9.5f - 4.5f * std::cos(th - wind))) * .42f : .10f * step(.09f, .22f, sr), grain = rnd(x, y, seed + 5);                // 飘散的粉尘
            float add = halo * (grain > .55f ? (grain - .55f) * 2.4f : .12f) * (t < .985f ? .45f : 1) * rub;
            if (env > 0) { if (first < 0) first = x; last = x; }
            dust[(size_t)y * n + x] = (uint8_t)(add <= 0 ? 0 : add >= 1 ? 255 : add * 255); out[x] = {(a / (2 * PI) + 2) * G, sr, 2 * PI / G * sr * rim * n, env * 255, add * 255};
        }
        if (first < 0) { out.clear(); return; } rows[y].x = first; rows[y].n = last - first + 1; out.resize(last + 1); out.erase(out.begin(), out.begin() + first);
    }
    // 鼠标在这一帧里从 (x-dx, y-dy) 移到 (x, y)（以图宽为 1）。沿途的褶线得到一个推力：顺着鼠标的方向带动，同时向两边分开；走得越快推得越重
    void push(float x, float y, float dx, float dy, float dt) {
        const float W = .085f, l2 = dx * dx + dy * dy, l = std::sqrt(l2); if (l < 1e-4f) return; const float hard = .5f + std::min(1.f, l / std::max(dt, .01f) / 1.2f); calm = false;
        for (int j = 0; j < S; ++j) for (int i = 0; i < S; ++i) {
            const Node& q = node[j * S + i]; float px = (float)i / M - (x - dx), py = (float)j / M - (y - dy), k = std::max(0.f, std::min(1.f, (px * dx + py * dy) / l2)), ex = px - dx * k, ey = py - dy * k, d2 = ex * ex + ey * ey;
            if (d2 > 9 * W * W) continue;
            v[j * S + i] += std::exp(-d2 / (2 * W * W)) * hard * (.62f * (dx * q.tx + dy * q.ty) + .38f * l * (ex * q.tx + ey * q.ty) / W);
        }
    }
    // 推力过后：像浸在水里的弹性细丝，越弯越硬，带着余波荡回原处，三四秒后平静
    void settle(float dt) {
        if (calm) return;
        const float C = .10f * M, K = 6.2f, D = 1.7f; int k = std::max(1, (int)std::ceil(dt / .017f)); float h = dt / k, top = 0;
        for (; k-- > 0;) {
            for (int j = 0; j < S; ++j) for (int i = 0; i < S; ++i) { int c = j * S + i; float o = u[c], lap = u[i ? c - 1 : c] + u[i < M ? c + 1 : c] + u[j ? c - S : c] + u[j < M ? c + S : c] - 4 * o; v[c] += h * (C * C * lap - K * o * (1 + 900 * o * o) - D * v[c]); }
            for (int c = 0; c < S * S; ++c) u[c] = std::max(-.05f, std::min(.05f, u[c] + h * v[c]));
        }
        for (int c = 0; c < S * S; ++c) top = std::max(top, std::fabs(u[c]) + std::fabs(v[c]));
        if (top < 2e-4f) { calm = true; std::fill(u.begin(), u.end(), 0.f); std::fill(v.begin(), v.end(), 0.f); }
    }
    // 摆出第 t 秒的姿势
    void pose(double t) {
        now = t; auto turn = [&](double period) { return (float)std::fmod(t / period, 1.0) * 2 * PI; }; const float ta = turn(9), tb = turn(14);
        for (int c = 0; c < S * S; ++c) { const Node& q = node[c]; bend[c] = (q.s <= 0 ? 0 : q.s * (.050f * std::sin(q.a - ta) + .028f * std::sin(q.b - tb))) - q.pull * u[c]; }
        for (int i = 0; i < 3 * G + 2; ++i) { int k = i % G; gap[i] = warp[i] + .20f * std::sin(turn(5 + 6 * rnd(k, 13, seed)) + 2 * PI * rnd(k, 14, seed)); }                                          // 每根褶另有自己的节奏，疏密随之变化
    }
    // 画出第 y0..y1 行的褶线区。put(像素序号, 不透明度)
    template <class Put> void frame(int y0, int y1, Put put) const {
        const float full = std::max(.0024f * n, 2.1f), drift = FLOW - (float)std::fmod(now * .9, (double)FLOW), cell = (float)M / n; const float *W = gap.data(), *L = len.data(), *F = flow.data();
        for (int y = std::max(0, y0); y < std::min(n, y1); ++y) {
            const Row& q = rows[y]; if (!q.n) continue; const int j = (int)(y * cell); const float *A = &bend[j * S], *B = A + S;
            const float fy = y * cell - j; constexpr int N = 256; alignas(16) float g[N], gf[N], w0[N], w1[N], l2[N], l3[N], tone[N], m[4][N], uf[N], vf[N]; alignas(16) int gi[N], ui[N], vi[N], o[N];
            for (int at = 0; at < q.n; at += N) {                                                                // 分成几段小循环：查表一段，其余向量化
                const Px* p = &px[q.at + at]; const int c = std::min(N, q.n - at);
                for (int i = 0; i < c; ++i) { float x = (q.x + at + i) * cell; int k = (int)x; float fx = x - k, up = A[k] + (A[k + 1] - A[k]) * fx, dn = B[k] + (B[k + 1] - B[k]) * fx; g[i] = up + (dn - up) * fy; }
                for (int i = 0; i < c; ++i) { float h = p[i].g + g[i], u = p[i].sr * 30 + drift, v = h * 3; gi[i] = (int)h; ui[i] = (int)u; vi[i] = (int)v; float a = h - gi[i], b = u - ui[i], d = v - vi[i]; gf[i] = a; uf[i] = b * b * (3 - 2 * b); vf[i] = d * d * (3 - 2 * d); }
                for (int i = 0; i < c; ++i) {
                    const float* l = L + gi[i] * 3; w0[i] = W[gi[i]]; w1[i] = W[gi[i] + 1]; l2[i] = l[0]; l3[i] = l[1]; tone[i] = l[2];
                    const float* f = F + (size_t)vi[i] * FLOW; int a = ui[i] & (FLOW - 1), b = (ui[i] + 1) & (FLOW - 1); m[0][i] = f[a]; m[1][i] = f[b]; m[2][i] = f[a + FLOW]; m[3][i] = f[b + FLOW];
                }
                typedef __m128 V; auto K = [](float v) { return _mm_set1_ps(v); }; const V one = K(1), half = K(.5f), abs = _mm_castsi128_ps(_mm_set1_epi32(0x7fffffff));
                auto mul = [](V a, V b) { return _mm_mul_ps(a, b); }; auto add = [](V a, V b) { return _mm_add_ps(a, b); }; auto sub = [](V a, V b) { return _mm_sub_ps(a, b); }; auto low = [](V a, V b) { return _mm_min_ps(a, b); };
                auto sat = [&](V v) { return low(_mm_max_ps(v, _mm_setzero_ps()), one); }; auto ease = [&](V v) { v = sat(v); return mul(mul(v, v), sub(K(3), add(v, v))); }; auto pick = [](V m, V a, V b) { return _mm_or_ps(_mm_and_ps(m, a), _mm_andnot_ps(m, b)); };
                for (int i = 0; i < c; i += 4) {                                                                  // 一次 4 个像素
                    float h[4][4]; for (int k = 0; k < 4; ++k) { const Px& z = p[std::min(i + k, c - 1)]; h[0][k] = z.sr; h[1][k] = z.arc; h[2][k] = z.env; h[3][k] = z.add; } const V sr = _mm_loadu_ps(h[0]), arc = _mm_loadu_ps(h[1]), env = _mm_loadu_ps(h[2]), dst = _mm_loadu_ps(h[3]);
                    const V f = _mm_load_ps(gf + i), x = sat(add(f, mul(half, add(mul(_mm_load_ps(w0 + i), sub(one, f)), mul(_mm_load_ps(w1 + i), f))))), L2 = _mm_load_ps(l2 + i), L3 = _mm_load_ps(l3 + i), off = _mm_and_ps(abs, sub(x, half));
                    // 到最近菌褶的角距离；短菌褶从半径 l2、l3 处开始插入
                    V d = low(x, sub(one, x)), b2 = _mm_cmpgt_ps(sr, L2), b3 = _mm_cmpgt_ps(sr, L3);
                    V e2 = add(off, mul(K(.16f), sub(one, ease(mul(K(1 / .18f), add(sub(sr, L2), K(.02f))))))), e3 = add(_mm_and_ps(abs, sub(off, K(.25f))), mul(K(.08f), sub(one, ease(mul(K(1 / .16f), add(sub(sr, L3), K(.02f)))))));
                    d = low(low(d, pick(b2, e2, one)), pick(b3, e3, one)); V cap = pick(b3, K(.125f), pick(b2, K(.25f), half));
                    V hi = low(K(full), mul(mul(cap, arc), K(.92f))), k = ease(_mm_div_ps(sub(mul(d, arc), mul(hi, K(.08f))), mul(hi, K(.92f))));                      // 褶缘处留白的宽度（像素）
                    V u = _mm_load_ps(uf + i), m0 = _mm_load_ps(m[0] + i), m2 = _mm_load_ps(m[2] + i), t0 = add(m0, mul(u, sub(_mm_load_ps(m[1] + i), m0))), t1 = add(m2, mul(u, sub(_mm_load_ps(m[3] + i), m2)));
                    V run = add(K(.62f), mul(K(.38f), add(t0, mul(_mm_load_ps(vf + i), sub(t1, t0)))));                                                                // 顺着褶线向外流的浓淡
                    _mm_store_si128((__m128i*)(o + i), _mm_cvttps_epi32(low(add(mul(mul(k, run), mul(_mm_load_ps(tone + i), env)), dst), K(255))));
                }
                size_t to = (size_t)y * n + q.x + at; for (int i = 0; i < c; ++i) put(to + i, o[i]);
            }
        }
    }
};
inline void draw(uint32_t seed, int n, uint8_t* out) { Print p(seed, n); memcpy(out, p.dust.data(), p.dust.size()); p.pose(0); p.frame(0, n, [&](size_t i, int v) { out[i] = (uint8_t)v; }); }
}
