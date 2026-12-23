// 孢子印：把菌盖扣在卡纸上过夜，孢子从菌褶间落下留下的放射状印痕。这里按菌褶的几何结构生成，
// 输出 n×n 的不透明度图（0..255）。同一 seed 得到同一枚印。
#pragma once
#include <cmath>
#include <cstdint>
#include <vector>
#include <thread>
namespace spore {
inline uint32_t mix(uint32_t h) { h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; return h ^ (h >> 16); }
inline float rnd(uint32_t a, uint32_t b, uint32_t s) { return (mix(a * 374761393u + mix(b * 668265263u + s)) >> 8) * (1.f / 16777216.f); }
inline float noise(float x, float y, uint32_t s) {                    // 平滑噪声 0..1
    float fx = std::floor(x), fy = std::floor(y), u = x - fx, v = y - fy; uint32_t i = (uint32_t)(int)fx, j = (uint32_t)(int)fy; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
    float a = rnd(i, j, s), b = rnd(i + 1, j, s), c = rnd(i, j + 1, s), d = rnd(i + 1, j + 1, s); return (a + (b - a) * u) * (1 - v) + (c + (d - c) * u) * v;
}
inline float step(float a, float b, float x) { float t = (x - a) / (b - a); t = t < 0 ? 0 : t > 1 ? 1 : t; return t * t * (3 - 2 * t); }
inline void draw(uint32_t seed, int n, uint8_t* out) {
    const float PI = 3.14159265f; const int G = 78 + mix(seed) % 26;                                      // 完整菌褶数
    const float R = .40f, ex = .035f * (rnd(1, 1, seed) - .5f), ey = .035f * (rnd(2, 1, seed) - .5f), wind = rnd(3, 1, seed) * 2 * PI;   // 菌柄略偏心；孢子随气流飘向一侧
    std::vector<float> warp(G), len(G * 4); for (int i = 0; i < G; ++i) warp[i] = (rnd(i, 7, seed) - .5f) * .55f; for (int i = 0; i < G * 4; ++i) len[i] = rnd(i, 9, seed);
    auto rows = [&](int y0, int y1) {
        for (int y = y0; y < y1; ++y) for (int x = 0; x < n; ++x) {
            float px = (x + .5f) / n - .5f, py = (y + .5f) / n - .5f, th = std::atan2(py, px), rr = std::sqrt(px * px + py * py);
            float rim = R * (1 + .022f * std::sin(th * 2 + seed % 7) + .012f * std::sin(th * 5 + seed % 11) + .010f * (noise(th * 9 + 40, 3, seed) - .5f)), t = rr / rim;
            float k = 1 - (t > 1 ? 1 : t), sx = px - ex * k, sy = py - ey * k, sr = std::sqrt(sx * sx + sy * sy) / rim, a = std::atan2(sy, sx);
            a += .030f * std::sin(sr * 5.2f + seed % 5) + .012f * (noise(sr * 7, a * 3 + 20, seed + 1) - .5f);     // 菌褶微微弯曲
            float g = (a / (2 * PI) + 1) * G; int gi = (int)g; float gf = g - gi; gi %= G; gf += (warp[gi] * (1 - gf) + warp[(gi + 1) % G] * gf) * .5f; if (gf < 0) gf = 0; if (gf > 1) gf = 1;
            float d = std::min(gf, 1 - gf), l2 = .40f + .30f * len[gi], l3 = .62f + .30f * len[G + gi], cap = .5f;     // 到最近菌褶的角距离；短菌褶从半径 l2、l3 处开始插入
            if (sr > l2) { cap = .25f; float e = std::fabs(gf - .5f); d = std::min(d, e + (1 - step(l2 - .02f, l2 + .16f, sr)) * .16f); }
            if (sr > l3) { cap = .125f; float e = std::min(std::fabs(gf - .25f), std::fabs(gf - .75f)); d = std::min(d, e + (1 - step(l3 - .02f, l3 + .14f, sr)) * .08f); }
            float w = d * 2 * PI / G * sr * rim * n, gap = cap * 2 * PI / G * sr * rim * n, hi = std::min(.0024f * n, gap * .92f), line = step(hi * .08f, hi, w);          // 褶缘处留白的宽度（像素）
            float dep = line * (.62f + .38f * noise(sr * 30, a * G * .5f, seed + 2)) * (.50f + .50f * step(.15f, .85f, noise(px * 6 + 9, py * 6 + 9, seed + 3))) * (.74f + .26f * len[G * 2 + gi]) * 1.42f;   // 落粉的浓淡
            float inner = step(.125f, .23f, sr), outer = 1 - step(.93f, 1.015f, t); float v = dep * inner * outer * (.70f + .30f * step(.2f, .8f, sr));
            float halo = t > .9f ? std::exp(-(t - .9f) * (9.5f - 4.5f * std::cos(th - wind))) * .42f : .10f * step(.09f, .22f, sr);   // 飘散的粉尘
            float grain = rnd(x, y, seed + 5); v += halo * (grain > .55f ? (grain - .55f) * 2.4f : .12f) * (t < .985f ? .45f : 1); v *= .90f + .20f * rnd(y, x, seed + 6);
            float e2 = 1 - step(.44f, .5f, rr); v *= e2; out[y * n + x] = (uint8_t)(v <= 0 ? 0 : v >= 1 ? 255 : v * 255);
        }
    };
    int T = std::max(1u, std::min(8u, std::thread::hardware_concurrency())); std::vector<std::thread> ts; for (int i = 0; i < T; ++i) ts.emplace_back(rows, n * i / T, n * (i + 1) / T); for (auto& t : ts) t.join();
}
}
