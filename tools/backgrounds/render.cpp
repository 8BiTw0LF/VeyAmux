// VeyAmux: renders the pictures behind the Inferno and Retro start screens (a small path tracer over distance fields).
// Build: g++ -O3 -march=native -ffast-math -std=c++20 -pthread render.cpp -o render
// Use:   ./render inferno|retro <width> <height> <samples> <out.f32>
// Writes float32 per pixel: light A rgb, light B rgb, normal xyz, distance, mask, albedo rgb (14 values). bake.py makes the assets of it.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <thread>
#include <vector>
#include <algorithm>
struct V { float x = 0, y = 0, z = 0; };
static inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline V operator*(V a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static inline V operator*(V a, V b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
static inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V norm(V a) { return a * (1.f / std::sqrt(dot(a, a) + 1e-20f)); }
static inline V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static inline float cl(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float mix(float a, float b, float t) { return a + (b - a) * t; }
static inline float ss(float a, float b, float x) { x = cl((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
static inline float fl(float x) { return std::floor(x); }
static inline float hsh(int x, int y, int z = 0) { uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(z) * 2147483647u; h = (h ^ (h >> 13)) * 1274126177u; return float((h ^ (h >> 16)) & 0xffffff) / 16777216.f; }
static float noise(V p) {
    const float fx = fl(p.x), fy = fl(p.y), fz = fl(p.z); const int x = int(fx), y = int(fy), z = int(fz);
    float a = p.x - fx, b = p.y - fy, c = p.z - fz; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); c = c * c * (3 - 2 * c);
    auto L = [&](int k) { return mix(mix(hsh(x, y, z + k), hsh(x + 1, y, z + k), a), mix(hsh(x, y + 1, z + k), hsh(x + 1, y + 1, z + k), a), b); };
    return mix(L(0), L(1), c);
}
static float fbm(V p, int n) { float v = 0, a = .5f; for (int i = 0; i < n; ++i) { v += a * noise(p); p = p * 2.03f + V{1.7f, 9.2f, 3.1f}; a *= .5f; } return v; }
struct Rng { uint64_t s; float f() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return float(s >> 40) / 16777216.f; } };
struct Mat { V alb; float gloss = 0, rough = .3f; int emit = 0; V e; };   // emit 1: light A, 2: light B
static bool retro = false;
static float sbox(V p, V h, float r) { V d{std::fabs(p.x) - h.x + r, std::fabs(p.y) - h.y + r, std::fabs(p.z) - h.z + r}; V m{std::max(d.x, 0.f), std::max(d.y, 0.f), std::max(d.z, 0.f)}; return std::sqrt(dot(m, m)) + std::min(std::max(d.x, std::max(d.y, d.z)), 0.f) - r; }
static float smin(float a, float b, float k) { const float h = std::max(k - std::fabs(a - b), 0.f) / k; return std::min(a, b) - h * h * k * .25f; }
static float smax(float a, float b, float k) { return -smin(-a, -b, k); }

// ------------------------------------------------------------------ Inferno: a stone hall over a river of lava
static float river(float z) { return 1.35f + .45f * std::sin(z * .33f + .6f) + .3f * std::sin(z * .81f) + std::max(0.f, z - 20) * .03f; }
static float ground(float x, float z) {   // basalt columns: hexagonal cells, each with its own height
    const float s = .62f; const float qx = x / s, qz = z / s;
    const float r3 = 1.7320508f;
    auto c1x = fl(qx) + .5f, c1z = (fl(qz / r3) + .5f) * r3; auto c2x = fl(qx + .5f), c2z = fl(qz / r3 + .5f) * r3;
    const float d1 = (qx - c1x) * (qx - c1x) + (qz - c1z) * (qz - c1z), d2 = (qx - c2x) * (qx - c2x) + (qz - c2z) * (qz - c2z);
    const float cx = d1 < d2 ? c1x : c2x, cz = d1 < d2 ? c1z : c2z;
    const float ex = std::fabs(qx - cx), ez = std::fabs(qz - cz);
    const float edge = .5f - std::max(ex, ex * .5f + ez * .8660254f);
    const float wx = cx * s, wz = cz * s, side = std::fabs(wx) - river(wz);
    const float rnd = hsh(int(fl(cx * 2 + .1f)), int(fl(cz * 4 + .1f)), 7);
    float h = side < 0 ? -1.2f : .12f + rnd * .55f + std::min(side * .16f, 1.1f) + (rnd > .9f ? .5f : 0);
    if (side < 0 && side > -.9f && rnd > .72f) h = .06f + rnd * .1f;    // a few low stones in the river
    return h - .05f * (1 - ss(0.f, .07f, edge));
}
static float arch(float x, float y) {   // a pointed arch between the pillars: distance to its line
    const float R = 9.4f, cx = 2.9f; const float ax = std::fabs(x) + cx, ay = y - 6.2f;
    if (ay < 0) return std::hypot(std::fabs(x) - (R - cx), 0.f);
    return std::fabs(std::hypot(ax, ay) - R);
}
static float infernoMap(V p, bool fine) {
    float d = (p.y - ground(p.x, p.z)) * .55f;
    const float cell = 6.5f; const float k = fl(p.z / cell + .5f); const float kz = cl(k, 0, 9) * cell;
    const V q{std::fabs(p.x) - 6.5f, p.y, p.z - kz};
    // pillars: eight sides, a foot and a head, shafts along the edges
    const float a = std::max(std::max(std::fabs(q.x), std::fabs(q.z)), (std::fabs(q.x) + std::fabs(q.z)) * .7071f);
    const float w = .78f + .38f * ss(1.9f, .9f, q.y) + .12f * ss(.12f, 0, std::fabs(q.y - 2.1f)) + .3f * ss(5.3f, 6.3f, q.y) + .1f * ss(.12f, 0, std::fabs(q.y - 5.2f));
    float pil = a - w; const float shaft = std::hypot(std::fabs(q.x) - w * .75f, std::fabs(q.z) - w * .75f) - .17f;
    pil = smin(pil, shaft, .1f);
    d = std::min(d, pil * .85f);
    // a fire bowl on an arm on every pillar, towards the river
    const float bx = std::fabs(p.x) - 4.95f, by = p.y - 3.05f, br = std::hypot(bx, q.z);
    float bowl = std::max(std::fabs(std::hypot(br, by - .18f) - .36f) - .04f, by - .16f); bowl = std::min(bowl, sbox({bx - .45f, by + .16f, q.z}, {.5f, .045f, .06f}, .02f));
    bowl = std::min(bowl, std::max(br - .05f, std::fabs(by + .32f) - .16f)); d = std::min(d, bowl * .8f);
    // ribs across the hall, and the wall behind the pillars with tall niches
    const float rib = std::max(arch(p.x, p.y) - .42f, std::fabs(q.z) - .45f); d = std::min(d, smax(rib, 5.8f - p.y, .1f) * .9f);
    const float rib2 = std::max(arch(p.x, p.y) - .24f, std::fabs(q.z) - .62f); d = std::min(d, smax(rib2, 5.8f - p.y, .1f) * .9f);
    const float nz = std::fabs(p.z - (fl(p.z / cell) + .5f) * cell);
    float wall = 9.6f - std::fabs(p.x); const float ny = p.y - 5.2f; const float niche = (ny > 0 ? std::hypot(nz, ny) : nz) - 1.55f;
    wall = smax(wall, -std::max(niche, 8.8f - std::fabs(p.x) - 2.2f), .15f); d = std::min(d, wall * .8f);
    d = std::min(d, (std::hypot(std::max(std::fabs(p.x) + 1.6f, 0.f), std::max(p.y - 6.2f, 0.f)) > 5 ? 11.6f - std::hypot(std::fabs(p.x) + 1.6f, std::max(p.y - 6.2f, 0.f) * 1.04f) : 5.f) * .8f);
    // the gate at the far end: a round opening with teeth, the fire is behind it
    const float gr = std::hypot(p.x, p.y - 4.4f), ga = std::atan2(p.x, p.y - 4.4f);
    const float teeth = .35f * ss(.3f, .8f, std::cos(ga * 12));
    d = std::min(d, std::max(std::fabs(p.z - 61) - .8f, (3.9f - teeth) - gr) * .8f);
    if (fine && d < .25f) d += (fbm(p * 2.3f, 3) - .45f) * .12f * .5f + (noise(p * 11) - .5f) * .012f;
    d = std::min(d, p.y + 0.f);   // the lava
    return d;
}
static Mat infernoMat(V p) {
    Mat m;
    if (p.y < .012f && std::fabs(p.x) < river(p.z) + .9f) { m.emit = 1; m.e = {7.5f, 1.9f, .28f}; return m; }
    { const float cell = 6.5f, kz = cl(fl(p.z / cell + .5f), 0, 9) * cell, bx = std::fabs(p.x) - 4.95f; if (std::hypot(std::hypot(bx, p.z - kz), p.y - 3.1f) < .6f) { m.alb = {.05f, .045f, .04f}; m.gloss = .45f; m.rough = .25f; return m; } }
    const float n = fbm(p * 1.7f, 4), v = fbm(p * 6.f, 3);
    const float g = .10f + .13f * n; m.alb = {g * 1.05f + .02f * v, g * .96f, g * .93f}; m.gloss = .10f + .16f * ss(.45f, .7f, v); m.rough = .22f; return m;
}
// ------------------------------------------------------------------ Retro: a games console's top, seen close
static float retroMap(V p, bool fine) {   // x -8..8, y is up out of the plastic, z -4.5 (near) .. 4.5 (far)
    float top = p.y;
    // a raised centre plate with a soft edge, leaving a channel round it
    const float plate = sbox({p.x, p.y + .32f, p.z + .25f}, {6.55f, .5f, 3.05f}, .16f);
    float d = std::min(top, plate);
    // vents along the far edge: deep slots with rounded lips
    const float sx = p.x - cl(fl(p.x / .42f + .5f), -17, 17) * .42f;
    d = smax(d, -sbox({sx, p.y, p.z - 3.72f}, {.115f, .55f, .52f}, .10f), .05f);
    // near edge: a step down, with the power light, a round button and a slide switch in wells
    d = smax(d, -sbox({p.x, p.y, p.z + 3.86f}, {7.35f, .10f, .34f}, .07f), .05f);
    const float led = std::hypot(p.x + 6.75f, p.z + 3.86f);
    d = smax(d, -std::max(led - .17f, -p.y - .5f), .03f);
    d = std::min(d, std::sqrt((p.x + 6.75f) * (p.x + 6.75f) + (p.y + .13f) * (p.y + .13f) + (p.z + 3.86f) * (p.z + 3.86f)) - .125f);
    for (int i = 0; i < 2; ++i) {
        const float bx = p.x - (5.65f + i * 1.0f), r = std::hypot(bx, p.z + 3.86f);
        d = smax(d, -std::max(r - .27f, -p.y - .4f), .03f);
        const float cap = std::hypot(std::max(r - .19f, 0.f), std::max(p.y + .02f, 0.f)) - .045f; d = std::min(d, std::max(cap, r - .235f));
    }
    // seams of the shell, and screws in the corners of the plate
    d = smax(d, -std::max(std::fabs(std::fabs(p.x) - 7.55f) - .025f, -p.y - .14f), .03f);
    const float cr = std::hypot(std::fabs(p.x) - 6.2f, std::fabs(p.z + .25f) - 2.7f);
    if (cr < .4f) { d = smax(d, -std::max(cr - .15f, .1f - p.y), .02f);
        const float ang = .6f + (p.x > 0 ? 1.1f : 0) + (p.z > 0 ? .5f : 0), ux = std::fabs(p.x) - 6.2f, uz = std::fabs(p.z + .25f) - 2.7f; const float a = ux * std::cos(ang) + uz * std::sin(ang), b = -ux * std::sin(ang) + uz * std::cos(ang);
        float head = std::max(cr - .125f, p.y - .145f); head = std::max(head, -std::max(std::min(std::max(std::fabs(a) - .02f, std::fabs(b) - .085f), std::max(std::fabs(b) - .02f, std::fabs(a) - .085f)), .09f - p.y)); d = std::min(d, head); }
    if (fine && d < .03f) d += (noise(p * 46) - .5f) * .0022f + (noise(p * 21) - .5f) * .0018f;
    return d * .9f;
}
static Mat retroMat(V p) {
    Mat m; const float led = std::hypot(p.x + 6.75f, p.z + 3.86f);
    if (led < .135f && p.y > -.2f) { m.emit = 2; m.e = {14, 14, 14}; m.alb = {.3f, .02f, .02f}; m.gloss = .3f; m.rough = .1f; return m; }
    const float bx = p.x > 6.15f ? p.x - 6.65f : p.x - 5.65f, r = std::hypot(bx, p.z + 3.86f);
    if (r < .24f && p.y > -.2f) { m.alb = p.x > 6.15f ? V{.13f, .13f, .14f} : V{.50f, .055f, .05f}; m.gloss = .06f; m.rough = .25f; return m; }
    const float cr = std::hypot(std::fabs(p.x) - 6.2f, std::fabs(p.z + .25f) - 2.7f);
    if (cr < .13f && p.y > .08f) { m.alb = {.33f, .32f, .31f}; m.gloss = .4f; m.rough = .25f; return m; }
    const float n = fbm({p.x * .5f, 0, p.z * .5f}, 3), g = noise(p * 60);
    const float k = .96f + .06f * n + .02f * g; m.alb = {.70f * k, .655f * k, .565f * k};
    if (std::fabs(p.z + 3.86f) < .36f && std::fabs(p.x) < 7.36f && p.y < -.05f) m.alb = {.17f, .165f, .16f};
    m.gloss = .05f; m.rough = .22f; return m;
}
// ------------------------------------------------------------------
static float mapd(V p, bool f) { return retro ? retroMap(p, f) : infernoMap(p, f); }
static bool march(V o, V d, float tmax, float& t, bool fine) {
    t = retro ? .002f : .01f;
    for (int i = 0; i < 220; ++i) { const float h = mapd(o + d * t, fine); if (h < (retro ? .0006f : .0012f) * (1 + t * .25f)) return true; t += h; if (t > tmax) return false; }
    return true;
}
static V normal(V p, float t) { const float e = (retro ? .0012f : .003f) * (1 + t * .12f); const V a{1, -1, -1}, b{-1, -1, 1}, c{-1, 1, -1}, d{1, 1, 1};
    return norm(a * mapd(p + a * e, true) + b * mapd(p + b * e, true) + c * mapd(p + c * e, true) + d * mapd(p + d * e, true)); }
// light from outside. A: retro's window light. B: retro's television (kept apart, bluish later)
static const V kWin = norm(V{-.72f, .42f, .55f});
static void sky(V d, V& A, V& B, bool sharp) {
    if (retro) { const float u = d.x, v = d.z, y = d.y; if (y <= 0) return;
        const float k = ss(.90f, .96f, u * -.72f + v * .55f + y * .42f); const V w{26.f, 22.5f, 17.5f}; A = A + (sharp ? w * k : V{}) + V{.36f, .38f, .43f};
        if (v > .55f && y < .62f && std::fabs(u - .12f) < .5f) B = B + V{0, 4.2f, 0}; }
    else if (d.z > .9f) { const float g = ss(.93f, 1, d.z); A = A + V{9.f, 3.4f, .8f} * g; }
}
static V cosdir(V n, Rng& r) { const float a = 6.2831853f * r.f(), z = 2 * r.f() - 1, s = std::sqrt(std::max(0.f, 1 - z * z)); return norm(n + V{s * std::cos(a), s * std::sin(a), z} * .999f); }
static bool blocked(V o, V d, float tmax) { float t = retro ? .004f : .02f; for (int i = 0; i < 120; ++i) { const float h = mapd(o + d * t, false); if (h < (retro ? .0005f : .002f)) return true; t += h; if (t > tmax) return false; } return true; }
// light straight from the lamps: retro's window, inferno's fire bowls
static void direct(V p, V n, V th, Rng& r, V& A, V& B) {
    if (retro) { const V L = norm(kWin + V{r.f() - .5f, r.f() - .5f, r.f() - .5f} * .26f); const float c = dot(n, L); if (c > 0 && !blocked(p, L, 40)) A = A + th * V{1.45f, 1.27f, 1.0f} * c; return; }
    const int k0 = int(cl(fl(p.z / 6.5f + .5f) - 1, 0, 9)); const int k = std::min(9, k0 + int(r.f() * 3)); const float sd = r.f() < .5f ? -1.f : 1.f;
    const V l{sd * 4.95f + (r.f() - .5f) * .4f, 3.55f + (r.f() - .5f) * .6f, k * 6.5f + (r.f() - .5f) * .4f}; const V e = l - p; const float d2 = dot(e, e), d = std::sqrt(d2); const V L = e * (1 / d); const float c = dot(n, L);
    if (c > 0 && !blocked(p, L, d - .5f)) B = B + th * V{3.4f, 1.15f, .28f} * (c * 6 / (d2 + .15f));
}
int main(int c, char** v) {
    if (c < 6) return 2;
    retro = !std::strcmp(v[1], "retro"); const int W = atoi(v[2]), H = atoi(v[3]), S = atoi(v[4]); const int C = 14;
    std::vector<float> out(size_t(W) * H * C); std::atomic<int> row{0};
    const V eye = retro ? V{0, 15.5f, -2.6f} : V{.5f, 3.3f, -3.4f}, at = retro ? V{0, 0, -.02f} : V{0, 4.3f, 14};
    const float f = retro ? 3.42f : 1.0f; const V fw = norm(at - eye), rt = norm(cross({0, 1, 0}, fw)), up = cross(fw, rt);
    auto work = [&] { for (int y; (y = row++) < H;) for (int x = 0; x < W; ++x) {
        Rng r{(uint64_t(y) * 7919 + x) * 0x9E3779B97F4A7C15ull + 88172645463325252ull}; for (int i = 0; i < 4; ++i) r.f();
        V A, B, N, AL; float dist = 0, mask = 0;
        for (int s = 0; s < S; ++s) {
            const float px = (x + r.f() - W * .5f) / (H * .5f), py = (H * .5f - y - r.f()) / (H * .5f);
            V o = eye, d = norm(fw * f + rt * px + up * py), th{1, 1, 1}; bool sharp = true;
            for (int b = 0; b < 4; ++b) {
                float t; const float far = retro ? 60.f : 90.f;
                if (!march(o, d, far, t, b == 0)) { V a, q; sky(d, a, q, sharp); if (b == 0) { dist += far; if (!retro) { mask += 0; A = A + a; } } else { A = A + th * a; B = B + th * q; } break; }
                const V p = o + d * t; const Mat m = retro ? retroMat(p) : infernoMat(p); const V n = normal(p, t);
                if (b == 0) { N = N + n; dist += t; AL = AL + m.alb; if (m.emit) mask += 1; }
                if (m.emit) { if (b > 0 || retro) { if (m.emit == 1) A = A + th * m.e; else B = B + th * V{m.e.x * (b ? 1.f : .18f), 0, 0}; } if (!retro) break; }
                if (r.f() < m.gloss + (1 - m.gloss) * .5f * std::pow(1 - std::fabs(dot(n, d)), 5.f)) { const V R = d - n * (2 * dot(d, n)); d = norm(R + cosdir(n, r) * m.rough); if (dot(d, n) <= 0) break; sharp = true; }
                else { th = th * m.alb; if (b < 3) direct(p + n * (retro ? .003f : .01f), n, th, r, A, B); d = cosdir(n, r); sharp = false; }
                o = p + n * (retro ? .002f : .006f);
                if (b > 1) { const float k = std::max(th.x, std::max(th.y, th.z)); if (r.f() > k + .05f) break; th = th * (1 / (k + .05f)); }
                auto lim = [](V& c) { c = c; }; lim(th);
            }
        }
        const float k = 1.f / S; float* q = &out[(size_t(y) * W + x) * C];
        const float vals[C] = {A.x * k, A.y * k, A.z * k, B.x * k, B.y * k, B.z * k, N.x * k, N.y * k, N.z * k, dist * k, mask * k, AL.x * k, AL.y * k, AL.z * k}; std::memcpy(q, vals, sizeof vals);
    } };
    std::vector<std::thread> T; for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency()); ++i) T.emplace_back(work); for (auto& t : T) t.join();
    FILE* o = fopen(v[5], "wb"); fwrite(out.data(), 4, out.size(), o); fclose(o); return 0;
}
