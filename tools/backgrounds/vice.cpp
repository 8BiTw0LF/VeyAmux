// VeyAmux: renders the street behind the Vice start screen (a path tracer over boxes, cylinders and triangles).
// Build: g++ -O3 -march=native -ffast-math -std=c++20 -pthread vice.cpp -o vice
// Use:   python3 signs.py <font.ttf> signs.bin; ./vice <width> <height> <samples> signs.bin <out.f32>
// Writes 22 float32 per pixel: the street rgb | what the pink, cyan and gold signs add (3) | near palms rgb, cover |
// far palms rgb, cover | sky | normal xyz | distance | albedo rgb. bake.py makes the pictures of it.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>
struct V { float x = 0, y = 0, z = 0; float operator[](int i) const { return (&x)[i]; } float& operator[](int i) { return (&x)[i]; } };
static inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline V operator*(V a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static inline V operator*(V a, V b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
static inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static inline float len(V a) { return std::sqrt(dot(a, a)); }
static inline V norm(V a) { return a * (1.f / (len(a) + 1e-20f)); }
static inline V vmin(V a, V b) { return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}; }
static inline V vmax(V a, V b) { return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}; }
static inline float cl(float x, float a = 0, float b = 1) { return x < a ? a : x > b ? b : x; }
static inline float mix(float a, float b, float t) { return a + (b - a) * t; }
static inline V mix(V a, V b, float t) { return a + (b - a) * t; }
static inline float ss(float a, float b, float x) { x = cl((x - a) / (b - a)); return x * x * (3 - 2 * x); }
static inline float fr(float x) { return x - std::floor(x); }
static inline float hsh(int x, int y, int z = 0) { uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(z) * 1274126177u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 15; h *= 2246822519u; return float((h ^ (h >> 16)) & 0xffffff) / 16777216.f; }
static float noise(float x, float y) { const float fx = std::floor(x), fy = std::floor(y); const int i = int(fx), j = int(fy); float a = x - fx, b = y - fy; a = a * a * (3 - 2 * a); b = b * b * (3 - 2 * b); return mix(mix(hsh(i, j), hsh(i + 1, j), a), mix(hsh(i, j + 1), hsh(i + 1, j + 1), a), b); }
static float fbm(float x, float y, int n) { float v = 0, a = .5f; for (int i = 0; i < n; ++i) { v += a * noise(x, y); const float t = x * 1.6f + y * 1.2f + 7.3f; y = -x * 1.2f + y * 1.6f + 3.1f; x = t; a *= .5f; } return v; }
struct Rng { uint64_t s; float f() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return float(s >> 40) / 16777216.f; } };

// ---- shapes
enum { BOX, TRI, CAP, CYL };                 // CYL: upright, a = centre bottom, b.x radius, b.y height
struct Prim { V a, b, c; int kind; int mat; int id; };
struct Hit { float t = 1e30f; int p = -1; V n; };
struct Node { V lo, hi; int left, count; };  // count > 0: a leaf from left
struct Bvh {
    std::vector<Prim> P; std::vector<Node> N;
    static void bounds(const Prim& p, V& lo, V& hi) {
        if (p.kind == BOX) { lo = p.a; hi = p.b; }
        else if (p.kind == TRI) { lo = vmin(p.a, vmin(p.b, p.c)); hi = vmax(p.a, vmax(p.b, p.c)); }
        else if (p.kind == CAP) { const V r{p.c.x, p.c.x, p.c.x}; lo = vmin(p.a, p.b) - r; hi = vmax(p.a, p.b) + r; }
        else { lo = p.a - V{p.b.x, 0, p.b.x}; hi = p.a + V{p.b.x, p.b.y, p.b.x}; }
        lo = lo - V{1e-4f, 1e-4f, 1e-4f}; hi = hi + V{1e-4f, 1e-4f, 1e-4f};
    }
    void build() { N.clear(); N.reserve(P.size() * 2 + 2); N.push_back({}); split(0, 0, int(P.size())); }
    void split(int n, int a, int b) {
        V lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f}, cl0 = lo, ch = hi;
        for (int i = a; i < b; ++i) { V l, h; bounds(P[i], l, h); lo = vmin(lo, l); hi = vmax(hi, h); const V c = (l + h) * .5f; cl0 = vmin(cl0, c); ch = vmax(ch, c); }
        N[n].lo = lo; N[n].hi = hi; N[n].left = a; N[n].count = b - a; if (b - a <= 3) return;
        float best = 1e30f; int bax = -1; float bpos = 0; const int B = 12;
        for (int ax = 0; ax < 3; ++ax) { const float e = ch[ax] - cl0[ax]; if (e < 1e-5f) continue;
            V bl[B], bh[B]; int bc[B] = {}; for (int i = 0; i < B; ++i) { bl[i] = {1e30f, 1e30f, 1e30f}; bh[i] = {-1e30f, -1e30f, -1e30f}; }
            for (int i = a; i < b; ++i) { V l, h; bounds(P[i], l, h); const int k = std::min(B - 1, int(((l[ax] + h[ax]) * .5f - cl0[ax]) / e * B)); bl[k] = vmin(bl[k], l); bh[k] = vmax(bh[k], h); bc[k]++; }
            auto area = [](V l, V h) { const V d = h - l; return d.x < 0 ? 0.f : d.x * d.y + d.y * d.z + d.z * d.x; };
            for (int s = 1; s < B; ++s) { V l1{1e30f, 1e30f, 1e30f}, h1{-1e30f, -1e30f, -1e30f}, l2 = l1, h2 = h1; int c1 = 0, c2 = 0;
                for (int i = 0; i < s; ++i) if (bc[i]) { l1 = vmin(l1, bl[i]); h1 = vmax(h1, bh[i]); c1 += bc[i]; } for (int i = s; i < B; ++i) if (bc[i]) { l2 = vmin(l2, bl[i]); h2 = vmax(h2, bh[i]); c2 += bc[i]; }
                if (!c1 || !c2) continue; const float cost = area(l1, h1) * c1 + area(l2, h2) * c2; if (cost < best) { best = cost; bax = ax; bpos = cl0[ax] + e * s / B; } } }
        if (bax < 0) return;
        const int m = int(std::partition(P.begin() + a, P.begin() + b, [&](const Prim& p) { V l, h; bounds(p, l, h); return (l[bax] + h[bax]) * .5f < bpos; }) - P.begin());
        if (m == a || m == b) return;
        const int L = int(N.size()); N.push_back({}); N.push_back({}); N[n].left = L; N[n].count = 0; split(L, a, m); split(L + 1, m, b);
    }
    static bool one(const Prim& p, V o, V d, V inv, float tmin, Hit& h) {
        if (p.kind == BOX) {
            float t0 = -1e30f, t1 = 1e30f; int ax = 0, ax1 = 0;
            for (int i = 0; i < 3; ++i) { float a = (p.a[i] - o[i]) * inv[i], b = (p.b[i] - o[i]) * inv[i]; if (a > b) std::swap(a, b); if (a > t0) { t0 = a; ax = i; } if (b < t1) { t1 = b; ax1 = i; } }
            if (t0 > t1) return false; const bool in = t0 < tmin; const float t = in ? t1 : t0; if (t < tmin || t >= h.t) return false;
            h.t = t; h.n = {}; const int k = in ? ax1 : ax; h.n[k] = d[k] > 0 ? -1.f : 1.f; return true;
        }
        if (p.kind == TRI) {
            const V e1 = p.b - p.a, e2 = p.c - p.a, q = cross(d, e2); const float det = dot(e1, q); if (std::fabs(det) < 1e-12f) return false;
            const float i = 1 / det; const V s = o - p.a; const float u = dot(s, q) * i; if (u < 0 || u > 1) return false; const V r = cross(s, e1); const float v = dot(d, r) * i; if (v < 0 || u + v > 1) return false;
            const float t = dot(e2, r) * i; if (t < tmin || t >= h.t) return false; h.t = t; h.n = norm(cross(e1, e2)); if (dot(h.n, d) > 0) h.n = h.n * -1.f; return true;
        }
        if (p.kind == CAP) {   // the side only
            const V ba = p.b - p.a, oa = o - p.a; const float r = p.c.x, bb = dot(ba, ba), bd = dot(ba, d), bo = dot(ba, oa), a = bb - bd * bd, b = bb * dot(d, oa) - bo * bd, c = bb * dot(oa, oa) - bo * bo - r * r * bb; const float q = b * b - a * c;
            if (q < 0) return false; const float t = (-b - std::sqrt(q)) / a, y = bo + t * bd; if (t < tmin || t >= h.t || y < 0 || y > bb) return false;
            h.t = t; h.n = (oa + d * t - ba * (y / bb)) * (1 / r); return true;
        }
        const float ox = o.x - p.a.x, oz = o.z - p.a.z, r = p.b.x; const float a = d.x * d.x + d.z * d.z, b = ox * d.x + oz * d.z, c = ox * ox + oz * oz - r * r, q = b * b - a * c; bool hit = false;
        if (q > 0 && a > 1e-9f) for (float sg : {-1.f, 1.f}) { const float t = (-b + sg * std::sqrt(q)) / a, y = o.y + d.y * t - p.a.y; if (t > tmin && t < h.t && y > 0 && y < p.b.y) { h.t = t; h.n = V{(ox + d.x * t) / r, 0, (oz + d.z * t) / r} * (sg < 0 ? 1.f : -1.f); hit = true; break; } }
        for (int k = 0; k < 2; ++k) { const float yy = p.a.y + (k ? p.b.y : 0), t = (yy - o.y) * inv.y; const float x = ox + d.x * t, z = oz + d.z * t; if (t > tmin && t < h.t && x * x + z * z < r * r) { h.t = t; h.n = {0, d.y > 0 ? -1.f : 1.f, 0}; hit = true; } }
        return hit;
    }
    bool trace(V o, V d, Hit& h, float tmin = 1e-4f, bool any = false) const {
        if (P.empty()) return false;
        const V inv{1 / (std::fabs(d.x) < 1e-9f ? 1e-9f : d.x), 1 / (std::fabs(d.y) < 1e-9f ? 1e-9f : d.y), 1 / (std::fabs(d.z) < 1e-9f ? 1e-9f : d.z)};
        int st[64], n = 0; st[n++] = 0; bool got = false;
        auto enter = [&](const Node& k) { float t0 = tmin, t1 = h.t; for (int i = 0; i < 3; ++i) { const float a = (k.lo[i] - o[i]) * inv[i], b = (k.hi[i] - o[i]) * inv[i]; t0 = std::max(t0, std::min(a, b)); t1 = std::min(t1, std::max(a, b)); } return t0 <= t1 ? t0 : 1e30f; };
        while (n) { const Node& k = N[st[--n]];
            if (k.count) { for (int i = k.left; i < k.left + k.count; ++i) if (one(P[i], o, d, inv, tmin, h)) { h.p = i; got = true; if (any) return true; } continue; }
            const float a = enter(N[k.left]), b = enter(N[k.left + 1]); if (a < b) { if (b < h.t) st[n++] = k.left + 1; if (a < h.t) st[n++] = k.left; } else { if (a < h.t) st[n++] = k.left; if (b < h.t) st[n++] = k.left + 1; } }
        return got;
    }
};
// ---- the street
enum { M_WALL, M_TRIM, M_ROOF, M_TUBE, M_SIGN, M_TRUNK, M_LEAF, M_TOWER, M_DARK, M_UPLIGHT };
struct Bld { float side, z0, z1, H, floorH; V alb, trim, neon; int seed; };
struct Light { V c, u, v; V n; V e; int group; float power; bool two; };   // a rectangle: centre and half sides
struct Sign { int w, h; std::vector<uint8_t> px; float mean = 0; };
struct SignAt { V lo, hi; V e; int tex, group; };
static Bvh S, F0, F1;                       // street, near palms, far palms
static std::vector<Bld> B; static std::vector<Light> L; static std::vector<Sign> T; static std::vector<SignAt> A; static std::vector<V> tubeE;
static constexpr float kFace = 11.5f, kRoad = 6.3f, kEnd = 104.f;
static const V PINK{1.f, .13f, .50f}, CYAN{.08f, .80f, 1.f}, GOLD{1.f, .52f, .10f}, VIOL{.50f, .20f, 1.f};
static void box(V a, V b, int m, int id = 0) { S.P.push_back({vmin(a, b), vmax(a, b), {}, BOX, m, id}); }
static void light(V c, V u, V v, V e, int g, bool two = false) { Light l{c, u, v, norm(cross(u, v)), e, g, 0, two}; l.power = (e.x + e.y + e.z) * len(u) * len(v) * 4; L.push_back(l); }
static int tubeId(V e) { tubeE.push_back(e); return int(tubeE.size()) - 1; }
static void building(float side, float z0, float z1, int floors, V alb, V trim, V neon, int style) {
    const int id = int(B.size()); const float fh = 3.3f, H = 4.3f + fh * (floors - 1); B.push_back({side, z0, z1, H, fh, alb, trim, neon, id * 17 + 5});
    const float R = 1.9f, f = side * kFace, back = side * (kFace + 11); auto X = [&](float out) { return side * (kFace - out); };
    // the body, its corner towards us rounded
    box({f, 0, z0 + R}, {back, H, z1}, M_WALL, id); box({side * (kFace + R), 0, z0}, {back, H, z0 + R + .1f}, M_WALL, id);
    S.P.push_back({{side * (kFace + R), 0, z0 + R}, {R, H, 0}, {}, CYL, M_WALL, id});
    const int tid = tubeId(neon * 5.2f);
    for (int k = 0; k <= floors; ++k) {       // ledges over the windows, a neon tube along some
        const float y = k == 0 ? 3.55f : k == floors ? H - .12f : 4.3f + fh * (k - 1) + 2.75f; const float o = k == 0 ? 1.15f : .55f, th = k == floors ? .5f : .16f;
        box({X(o), y, z0 + R}, {f, y + th, z1 - .3f}, M_TRIM, id); S.P.push_back({{side * (kFace + R), y, z0 + R}, {R + o, th, 0}, {}, CYL, M_TRIM, id});
        box({side * (kFace + R), y, z0 - o}, {back, y + th, z0 + .1f}, M_TRIM, id);
        if (k == 0 || k == floors || (style & 1 && k % 2 == 1)) {
            const float ty = y + th * .5f; box({X(o + .07f), ty - .035f, z0 + R}, {X(o), ty + .035f, z1 - .3f}, M_TUBE, tid);
            S.P.push_back({{side * (kFace + R), ty - .035f, z0 + R}, {R + o + .07f, .07f, 0}, {}, CYL, M_TUBE, tid});
            box({side * (kFace + R), ty - .035f, z0 - o - .07f}, {back, ty + .035f, z0 - o}, M_TUBE, tid);
            light({X(o + .10f), ty, (z0 + R + z1) * .5f}, {0, .06f, 0}, {0, 0, (z1 - z0 - R) * .5f}, neon * 5.2f, 0, true);
            light({side * (kFace + R + 4.5f), ty, z0 - o - .1f}, {4.5f, 0, 0}, {0, .06f, 0}, neon * 5.2f, 0, true);
        }
    }
    // the middle of the front rises above the roof, with fins
    const float zm = mix(z0 + R, z1, .55f), w = style & 2 ? 2.3f : 1.6f, up = 2.2f + (style & 3) * .8f;
    box({X(.35f), 3.7f, zm - w}, {side * (kFace + 2.5f), H + up, zm + w}, M_TRIM, id); box({X(.35f), H + up, zm - w * .6f}, {side * (kFace + 2.f), H + up + .7f, zm + w * .6f}, M_TRIM, id);
    for (int i = -1; i <= 1; ++i) box({X(.75f), 4.4f, zm + i * w * .55f - .09f}, {X(.3f), H + up + .5f, zm + i * w * .55f + .09f}, M_TRIM, id);
    const int t2 = tubeId((style & 1 ? CYAN : PINK) * 5.f); for (int i = -1; i <= 1; i += 2) { const float z = zm + i * (w + .06f); box({X(.42f), 4.4f, z - .04f}, {X(.34f), H + up, z + .04f}, M_TUBE, t2); light({X(.46f), (4.4f + H + up) * .5f, z}, {0, 0, .06f}, {0, (H + up - 4.4f) * .5f, 0}, (style & 1 ? CYAN : PINK) * 5.f, 0, true); }
    box({side * (kFace + 3), H, z0 + 3}, {side * (kFace + 7), H + 1.8f, z0 + 6.5f}, M_ROOF, id);
}
static void sign(int tex, float side, float z, float y, float h, V e, int group, float out = .25f) {   // a blade sign, its face towards us
    const float w = h * T[tex].w / T[tex].h; const float x1 = side * (kFace - out), x0 = side * (kFace - out - w);
    const V lo = vmin({x0, y, z}, {x1, y + h, z + .3f}), hi = vmax({x0, y, z}, {x1, y + h, z + .3f}); box(lo, hi, M_SIGN, int(A.size())); A.push_back({lo, hi, e, tex, group});
    light({(lo.x + hi.x) * .5f, y + h * .5f, z - .06f}, {(hi.x - lo.x) * .5f, 0, 0}, {0, h * .5f, 0}, e * T[tex].mean, group, false);
    for (float q : {.15f, .85f}) box({side * (kFace - out), y + h * q - .04f, z + .1f}, {side * kFace, y + h * q + .04f, z + .2f}, M_DARK);
}
static void palm(Bvh& Q, float x, float z, float H, float lean, int seed, V up, V up2) {
    Rng r{uint64_t(seed) * 0x9E3779B97F4A7C15ull + 1234567}; for (int i = 0; i < 6; ++i) r.f();
    auto at = [&](float t) { return V{x + lean * t * t, H * t, z + .25f * lean * std::sin(t * 2.4f)}; };
    const int n = 44; for (int i = 0; i < n; ++i) { const float t = float(i) / n, u = float(i + 1) / n; const float rad = mix(.23f, .125f, t) * (1 + .035f * (i & 1)) + (i == 0 ? .04f : 0) + (i > n - 3 ? .06f : 0); Q.P.push_back({at(t), at(u) + V{0, .02f, 0}, {rad, 0, 0}, CAP, M_TRUNK, i}); }
    const V top = at(1);
    for (int i = 0; i < 30; ++i) {
        const float az = i * 2.39996f + r.f() * .3f, q = (i + .5f) / 30; float el = mix(1.40f, -.42f, std::pow(q, .9f)) + (r.f() - .5f) * .2f; const float Ln = mix(2.7f, 3.7f, std::min(1.f, q * 1.8f)) * (std::min(H, 10.f) / 9.5f) * (.9f + .2f * r.f());
        V d{std::cos(az) * std::cos(el), std::sin(el), std::sin(az) * std::cos(el)}, p = top; const int K = 26; const V sideways = norm(cross(d, V{0, 1, 0}) + V{1e-4f, 0, 0});
        for (int k = 0; k < K; ++k) {
            const float t = float(k) / K; const V p2 = p + d * (Ln / K); const float rw = mix(.030f, .006f, t); Q.P.push_back({p, p2, {rw, 0, 0}, CAP, M_LEAF, 1000 + i});
            if (k > 1) for (int s = -1; s <= 1; s += 2) for (int j = 0; j < 2; ++j) {   // leaflets: long in the middle, pointing out along the frond and hanging
                const float tt = t + j * .5f / K, ll = Ln * .30f * std::pow(std::sin(3.1416f * cl(tt * .86f + .10f)), .7f) * (.85f + .3f * r.f()); const V b0 = p + d * (Ln / K * .5f * j);
                V ld = norm(sideways * float(s) + d * mix(.45f, 1.5f, tt) + V{0, -.38f - .35f * tt - .2f * r.f(), 0}); const V wv = norm(cross(ld, cross(d, ld)) + V{0, .1f, 0}) * (Ln * .0125f);
                const V mid = b0 + ld * (ll * .55f), tip = b0 + ld * ll + V{0, -.16f * ll, 0}; Q.P.push_back({b0 - wv * .6f, b0 + wv * .6f, mid + wv, TRI, M_LEAF, i}); Q.P.push_back({mid - wv * .8f, mid + wv, tip, TRI, M_LEAF, i}); Q.P.push_back({b0 - wv * .6f, mid + wv, mid - wv * .8f, TRI, M_LEAF, i}); }
            p = p2; d = norm(d + V{0, -(.045f + .05f * t) * (1.0f + .5f * std::cos(el)), 0});
        }
    }
    // a lamp in the ground on each side
    light({x - .75f, .06f, z - .7f}, {.14f, 0, 0}, {0, 0, -.14f}, up * 1100.f, 0); light({x + .75f, .06f, z - .3f}, {.14f, 0, 0}, {0, 0, -.14f}, up2 * 700.f, 0);
}
static V sky(V d) {
    const float e = d.y, az = std::atan2(d.x, d.z); const float sunE = .205f, r = std::sqrt((az * az) * .98f + (e - sunE) * (e - sunE));
    const float f = cl(.5f + .5f * d.z); V c = mix(V{1.25f, .46f, .34f}, V{.86f, .17f, .46f}, ss(-.02f, .17f, e)); c = mix(c, V{.33f, .075f, .44f}, ss(.10f, .42f, e)); c = mix(c, V{.055f, .025f, .19f}, ss(.33f, .80f, e)); c = mix(c, V{.014f, .010f, .06f}, ss(.7f, 1.f, e));
    c = c * mix(.35f, 1.f, f * f);
    c = c + V{1.3f, .42f, .32f} * (.42f * std::exp(-r * 5.5f)) + V{1.2f, .5f, .4f} * (.30f * std::exp(-r * 13.f));
    // thin evening clouds, long and flat, lit from below by the sun
    if (e > .01f) { const float q = 1 / (e + .16f); const float cx = az * q * 1.7f + 3.1f, cy = q * 2.1f; const float m = fbm(cx * 1.1f, cy * 3.6f, 5), m2 = fbm(cx * 1.1f, cy * 3.6f + .22f, 5); const float cov = ss(.50f, .72f, m + .05f * std::sin(cx)) * ss(.02f, .10f, e) * ss(.95f, .45f, e); const float lit = cl(.5f + (m - m2) * 7.f);
        const V dark = mix(V{.42f, .10f, .36f}, V{.10f, .04f, .22f}, ss(.15f, .6f, e)), bright = mix(V{2.0f, .70f, .46f}, V{.80f, .20f, .52f}, ss(.08f, .5f, e)); c = mix(c, mix(dark, bright, lit) * mix(.4f, 1.f, f), cov * .82f); }
    // the sun: large and low, thin bands of haze across its lower half
    const float R = .172f; if (r < R + .004f) { const float h = (e - (sunE - R)) / (2 * R); V s = mix(V{2.3f, .24f, .50f}, V{2.7f, .68f, .22f}, ss(.05f, .55f, h)); s = mix(s, V{3.0f, 1.62f, .42f}, ss(.45f, 1.f, h));
        const float band = fr((h + .012f * (fbm(az * 14, h * 5, 3) - .5f)) * 8.5f), wd = mix(.62f, .04f, ss(.0f, .60f, h)); const float cut = h < .62f ? ss(wd, wd - .10f, band) : 0; s = mix(s, V{.98f, .22f, .42f}, cut * .92f); c = mix(c, s, ss(R + .003f, R - .003f, r)); }
    return c;
}
struct Mat { V alb, e; float f0 = .04f, rough = .3f; float coat = 0; int group = 0; bool lamp = false, thin = false; };
static V kNeonWin[5] = {{1.f, .55f, .22f}, {1.f, .62f, .32f}, {1.f, .20f, .55f}, {.15f, .70f, .95f}, {.60f, .28f, 1.f}};
static Mat wall(const Bld& b, V p, V n, V d) {
    Mat m; m.alb = b.alb * (.93f + .14f * fbm(p.z * .9f + p.x, p.y * .7f, 3)); m.f0 = 0;
    if (std::fabs(n.y) > .5f) { m.alb = {.12f, .11f, .13f}; return m; }
    // along the wall, whatever way it faces
    const bool front = std::fabs(n.x) > .7f; const float s = front ? p.z - b.z0 : std::fabs(p.x) - kFace; const float L0 = front ? b.z1 - b.z0 : 11.f; const float R = 1.9f; if (s < R + .1f && std::fabs(n.x) > .02f && std::fabs(n.z) > .02f) return m;
    if (s < R || s > L0 - .5f) return m;
    if (p.y > 3.5f && p.y < 4.3f) return m;
    const bool shop = p.y < 3.5f; const float bw = shop ? 3.6f : 2.35f; const int nb = std::max(1, int((L0 - R - .5f) / bw)); const float w = (L0 - R - .5f) / nb; const float u = (s - R) / w; const int ui = int(u); const float uu = u - ui;
    const float y = shop ? p.y / 3.5f : fr((p.y - 4.3f) / b.floorH); const int fl = shop ? 0 : 1 + int((p.y - 4.3f) / b.floorH); if (p.y > b.H - .6f) return m;
    const float a0 = shop ? .07f : .17f, a1 = 1 - a0, y0 = shop ? .14f : .24f, y1 = shop ? .93f : .80f; if (uu < a0 || uu > a1 || y < y0 || y > y1) return m;
    const float fx = (uu - a0) / (a1 - a0), fy = (y - y0) / (y1 - y0); const float mull = shop ? .02f : .035f; const float px = fr(fx * (shop ? 2 : 3)), py = fr(fy * (shop ? 1.35f : 2));
    if (px < mull * 2 || px > 1 - mull * 2 || (!shop && (py < mull * 2.4f || py > 1 - mull * 2.4f)) || fx < .02f || fx > .98f || fy < .02f || fy > .97f) { m.alb = b.trim * .8f; return m; }
    m.alb = {.012f, .012f, .018f}; m.f0 = .08f; m.rough = .004f; m.coat = 1;
    const float h1 = hsh(ui, fl, b.seed), h2 = hsh(ui, fl, b.seed + 99); const bool on = shop ? h1 < .88f : h1 < .40f;
    if (on) {   // a room behind the glass: seen at an angle, its back wall lies deeper
        const float along = front ? d.z : d.x * b.side, into = front ? d.x * b.side : d.z; const float dep = shop ? 2.6f : 1.8f; const float sh = into > .05f ? cl(along / into, -4, 4) * dep / w : 0; const float bx = fx + sh, by = fy + (into > .05f ? cl(d.y / into, -3, 3) * dep / b.floorH : 0);
        const V c = shop ? (h2 < .4f ? kNeonWin[0] : h2 < .62f ? PINK : h2 < .85f ? CYAN : VIOL) : kNeonWin[h2 < .72f ? int(h2 * 2.7f) : 2 + int((h2 - .72f) / .0934f)];
        float k = (shop ? 1.0f : .75f) * (.55f + .6f * hsh(ui, fl, b.seed + 7)); k *= .45f + .75f * ss(-.6f, 1.f, by) * (.8f + .2f * std::sin(bx * 7 + h1 * 40)); if (shop) { const float lx = fr(bx * 2.2f + h1) - .5f, ly = by - .74f; k = k * .62f * (by < .30f ? .22f + .1f * std::sin(bx * 23) : 1.f) + 1.5f * std::exp(-(lx * lx * 34 + ly * ly * 190)) + .35f * std::exp(-(lx * lx * 6 + ly * ly * 14)); } else if (h2 > .3f && h2 < .55f) k *= fr(fy * 11) < .5f ? .45f : 1.f;   // (shelves; blinds)
        m.e = mix(c, V{1, .8f, .6f}, .15f) * (k * 1.15f); }
    return m;
}
static Mat ground(V p, V& n) {
    Mat m; const float ax = std::fabs(p.x);
    if (p.z > kEnd + 14) { // the sea
        const float w = .035f; n = norm(V{(noise(p.x * .8f, p.z * .5f) - .5f) * w, 1, (noise(p.x * .35f + 9, p.z * 1.4f) - .5f) * w * 3.2f + (noise(p.x * .1f, p.z * .22f) - .5f) * w * 2}); m.alb = {.01f, .012f, .03f}; m.f0 = .03f; m.rough = .02f; m.coat = 1; return m; }
    if (p.z > kEnd) { const float g = .8f + .4f * fbm(p.x, p.z, 3); m.alb = V{.42f, .33f, .27f} * g; return m; }
    if (ax < kRoad) {
        const float g = noise(p.x * 38, p.z * 38) * .6f + noise(p.x * 90, p.z * 90) * .4f, big = fbm(p.x * .35f + 4, p.z * .16f, 4); m.alb = V{.040f, .037f, .046f} * (.65f + .7f * g) * (.7f + .6f * big);
        const float worn = ss(.30f, .50f, noise(p.x * 9, p.z * 9) * .5f + g * .5f);
        if ((ax < .09f && fr(p.z / 6.f) < .5f) || std::fabs(ax - (kRoad - .45f)) < .06f) m.alb = mix(m.alb, V{.62f, .58f, .54f}, worn);
        // it has rained: a film everywhere, pools where the road is low (along the kerbs and in the wheel tracks)
        const float low = .10f * ss(kRoad - 2.2f, kRoad, ax) + .06f * std::exp(-(ax - 2.4f) * (ax - 2.4f) * 2.2f); const float pool = ss(.50f, .60f, fbm(p.x * .42f, p.z * .27f + 11, 4) + low);
        m.coat = 1; m.f0 = .032f; m.rough = mix(.105f + .05f * g, .010f, pool); const float bump = mix(.055f, .0035f, pool); n = norm(V{(noise(p.x * 26 + 3, p.z * 26) - .5f) * bump, 1, (noise(p.x * 26, p.z * 26 + 7) - .5f) * bump}); m.alb = m.alb * mix(1.f, .45f, pool); return m;
    }
    if (ax < kRoad + .28f) { m.alb = {.30f, .28f, .29f}; m.coat = 1; m.f0 = .02f; m.rough = .12f; return m; }
    const float tx = fr(ax / 1.2f), tz = fr(p.z / 1.2f); const float jt = std::min(std::min(tx, 1 - tx), std::min(tz, 1 - tz)); const float v = hsh(int(ax / 1.2f), int(p.z / 1.2f), int(p.x > 0)); m.alb = V{.30f, .25f, .29f} * (.75f + .35f * v) * (jt < .012f ? .35f : 1.f);
    const float wet = ss(.46f, .60f, fbm(p.x * .5f + 8, p.z * .4f, 4)); m.coat = 1; m.f0 = .025f; m.rough = mix(.16f, .02f, wet); m.alb = m.alb * mix(1.f, .6f, wet); return m;
}
static Mat tower(int id, V p, V n) { Mat m; m.alb = {.035f, .025f, .06f}; if (std::fabs(n.y) > .5f) return m; const float s = std::fabs(n.x) > .5f ? p.z : p.x; const int i = int(std::floor(s / 2.2f)), j = int(p.y / 3.2f); const float a = fr(s / 2.2f), b = fr(p.y / 3.2f); if (a > .2f && a < .85f && b > .25f && b < .8f && hsh(i, j, id * 31) < .30f) m.e = (hsh(i, j, id + 5) < .7f ? V{1.f, .55f, .28f} : V{.4f, .6f, 1.f}) * (.45f + .7f * hsh(i, j, id + 9)); return m; }
static Mat shade(const Prim& p, V x, V& n, V d) {
    switch (p.mat) {
        case M_WALL: return wall(B[p.id], x, n, d);
        case M_TRIM: { Mat m; m.alb = B[p.id].trim * (.94f + .1f * noise(x.z * 3, x.y * 3)); return m; }
        case M_ROOF: { Mat m; m.alb = {.2f, .18f, .22f}; return m; }
        case M_TUBE: { Mat m; m.alb = {.2f, .2f, .2f}; m.e = tubeE[p.id]; m.lamp = true; return m; }
        case M_SIGN: { Mat m; m.alb = {.030f, .022f, .045f}; m.f0 = .04f; m.rough = .1f; m.coat = 1; const SignAt& s = A[p.id]; if (n.z < -.5f) { const Sign& t = T[s.tex]; const int u = std::clamp(int((x.x - s.lo.x) / (s.hi.x - s.lo.x) * t.w), 0, t.w - 1), v = std::clamp(int((s.hi.y - x.y) / (s.hi.y - s.lo.y) * t.h), 0, t.h - 1); const float k = t.px[size_t(v) * t.w + u] / 255.f; if (k > .02f) { m.e = s.e * k; m.group = s.group; m.lamp = true; m.coat = 0; } } return m; }
        case M_TRUNK: { Mat m; m.alb = V{.23f, .17f, .14f} * (.6f + .5f * float(p.id & 1) + .3f * noise(x.x * 30 + x.z * 30, x.y * 8)); return m; }
        case M_LEAF: { Mat m; m.alb = mix(V{.22f, .46f, .28f}, V{.36f, .52f, .24f}, hsh(p.id, 3)); m.thin = p.id < 1000; return m; }
        case M_TOWER: return tower(p.id, x, n);
        default: { Mat m; m.alb = {.03f, .03f, .035f}; return m; }
    }
}
static bool scene(V o, V d, Hit& h, const Bvh*& w, bool palms) {
    h = {}; w = nullptr; if (S.trace(o, d, h, 1e-3f)) w = &S; if (palms) { if (F0.trace(o, d, h, 1e-3f)) w = &F0; if (F1.trace(o, d, h, 1e-3f)) w = &F1; }
    if (d.y < -1e-6f) { const float t = -o.y / d.y; if (t > 1e-3f && t < h.t && t < 4000) { h.t = t; h.n = {0, 1, 0}; h.p = -2; w = nullptr; return true; } }
    return w != nullptr;
}
static bool dark(V o, V d, float t) { Hit h; h.t = t; return S.trace(o, d, h, 2e-3f, true) || F0.trace(o, d, h, 2e-3f, true) || F1.trace(o, d, h, 2e-3f, true); }
static V cosdir(V n, Rng& r) { const float a = 6.2831853f * r.f(), z = 2 * r.f() - 1, s = std::sqrt(std::max(0.f, 1 - z * z)); return norm(n + V{s * std::cos(a), s * std::sin(a), z} * .999f); }
static float peak(V c) { return std::max(c.x, std::max(c.y, c.z)); }
struct Out { V c; float g[4] = {}; void add(V e, int group) { const float k = peak(e); if (k > 14) e = e * (14 / k); if (group == 0) c = c + e; else g[group] += peak(e); } };
// one path from a point that has been hit
static void path(V o, V d, Hit h, const Bvh* w, Rng& r, Out& out, V* N, V* AL) {
    V th{1, 1, 1}; bool sharp = true;
    for (int b = 0; b < 5; ++b) {
        if (b > 0 && !scene(o, d, h, w, true)) { V e = sky(d); if (!sharp && peak(e) > 1.6f) e = e * (1.6f / peak(e)) * 1.4f; out.add(th * e, 0); return; }
        const V p = o + d * h.t; V n = h.n; const Mat m = h.p == -2 ? ground(p, n) : shade(w->P[h.p], p, n, d); if (b == 0 && N) { *N = *N + n; *AL = *AL + m.alb; }
        if (peak(m.e) > 0 && (sharp || !m.lamp)) out.add(th * m.e, m.group); if (m.lamp) return;
        if (m.coat > 0) { const float c = cl(std::fabs(dot(n, d))); const float F = m.f0 + (1 - m.f0) * std::pow(1 - c, 5.f); const float P = cl(F * 1.6f, .18f, .9f);
            if (r.f() < P) { V a{r.f() + r.f() + r.f() - 1.5f, r.f() + r.f() + r.f() - 1.5f, r.f() + r.f() + r.f() - 1.5f}; const V mn = norm(n + a * (m.rough * 1.4f)); d = norm(d - mn * (2 * dot(d, mn))); if (dot(d, h.n) <= .0005f) d = norm(d + h.n * (.01f - dot(d, h.n))); th = th * (F / P); o = p + h.n * .002f; sharp = true; continue; } th = th * ((1 - F) / (1 - P)); }
        if (m.thin && r.f() < .5f) n = n * -1.f;
        // light straight from one lamp, chosen by what it can give here
        const V q = p + (m.thin ? n : h.n) * .004f; float sum = 0; int pick = -1; float pw = 0; for (int i = 0; i < int(L.size()); ++i) { const V e = L[i].c - q; const float ext = dot(L[i].v, L[i].v) + dot(L[i].u, L[i].u); if (dot(e, n) < -std::sqrt(ext)) continue; const float k = L[i].power / (dot(e, e) + ext * .35f + .2f); sum += k; if (r.f() * sum < k) { pick = i; pw = k; } }
        if (pick >= 0) { const Light& l = L[pick]; const V e = l.c + l.u * (2 * r.f() - 1) + l.v * (2 * r.f() - 1) - q; const float d2 = dot(e, e), di = std::sqrt(d2); const V w2 = e * (1 / di); const float c = dot(n, w2); float cs = -dot(l.n, w2); if (l.two) cs = std::max(std::fabs(cs), .5f);
            if (c > 0 && cs > 0 && !dark(q, w2, di - .12f)) { const float G = c * cs * len(l.u) * len(l.v) * 4 / (std::max(d2, .02f) * 3.14159f); out.add(th * m.alb * l.e * (G * sum / pw), l.group); } }
        th = th * m.alb; const float k = peak(th); if (b > 0) { const float s = std::min(.95f, k * 2.5f + .08f); if (r.f() > s) return; th = th * (1 / s); } d = cosdir(n, r); o = q; sharp = false;
    }
}
int main(int c, char** v) {
    if (c < 6) return 2; const int W = atoi(v[1]), H = atoi(v[2]), SP = atoi(v[3]);
    { FILE* f = fopen(v[4], "rb"); if (!f) return 3; int32_t n; if (fread(&n, 4, 1, f) != 1) return 3; for (int i = 0; i < n; ++i) { int32_t wh[2]; if (fread(wh, 4, 2, f) != 2) return 3; Sign s{wh[0], wh[1], std::vector<uint8_t>(size_t(wh[0]) * wh[1])}; if (fread(s.px.data(), 1, s.px.size(), f) != s.px.size()) return 3; double m = 0; for (auto q : s.px) m += q; s.mean = float(m / s.px.size() / 255); T.push_back(std::move(s)); } fclose(f); }
    const V coral{.78f, .40f, .38f}, mint{.36f, .66f, .60f}, cream{.80f, .70f, .56f}, lilac{.55f, .46f, .74f}, sky2{.38f, .56f, .76f}, white{.80f, .76f, .76f}, rose{.80f, .46f, .58f};
    //        side  z0    z1   floors  wall   trim   neon  style
    building(-1, 7.4f, 25, 4, coral, white, CYAN, 1); building(-1, 27.5f, 43, 3, mint, cream, PINK, 2); building(-1, 45, 60, 5, lilac, white, GOLD, 3); building(-1, 62, 79, 4, cream, rose, PINK, 0); building(-1, 81, 99, 3, sky2, white, CYAN, 1);
    building(-1, -9, 5.2f, 3, sky2, white, PINK, 0); building(1, -9, 4.8f, 3, rose, cream, CYAN, 0);
    building(1, 7.0f, 24, 3, sky2, white, PINK, 1); building(1, 26.5f, 41, 5, cream, coral, CYAN, 3); building(1, 43, 59, 4, rose, white, PINK, 0); building(1, 61, 78, 3, mint, white, VIOL, 1); building(1, 80, 99, 5, coral, cream, CYAN, 2);
    // signs: texture, side, z, bottom, height, light, group
    sign(0, -1, 8.6f, 3.95f, 4.3f, PINK * 9.f, 1, .75f); sign(1, 1, 8.4f, 3.95f, 4.3f, CYAN * 7.f, 2, .75f); sign(2, -1, 26.6f, 4.6f, 7.2f, GOLD * 8.f, 3); sign(3, 1, 25.6f, 5.f, 6.4f, PINK * 9.f, 1); sign(4, -1, 44, 5.2f, 6.5f, CYAN * 7.f, 2); sign(5, 1, 42, 4.8f, 6.5f, GOLD * 8.f, 3); sign(3, -1, 61, 5, 6, PINK * 9.f, 1); sign(4, 1, 60, 5, 6, CYAN * 7.f, 2);
    // the city across the bay
    { Rng r{777}; for (int i = 0; i < 6; ++i) r.f(); for (int i = 0; i < 46; ++i) { const float x = (r.f() * 2 - 1) * 300; if (std::fabs(x) < 34) continue; const float z = 330 + r.f() * 140, h = (22 + 95 * r.f() * r.f()) * (1 + .35f * std::exp(-std::fabs(std::fabs(x) - 95) / 40)), w = 7 + 9 * r.f(); box({x - w, 0, z}, {x + w, h, z + 18}, M_TOWER, i); if (r.f() < .5f) box({x - w * .6f, h, z + 3}, {x + w * .6f, h + 9 + 8 * r.f(), z + 14}, M_TOWER, i + 60); if (r.f() < .35f) box({x - .3f, h, z + 8}, {x + .3f, h + 24, z + 8.6f}, M_DARK); } }
    palm(F0, -9.2f, 6.7f, 12.2f, .5f, 11, CYAN, PINK); palm(F0, 9.1f, 6.5f, 11.9f, -.5f, 23, PINK, CYAN);
    { const float zs[] = {16, 24.5f, 34, 46, 60, 76, 94}; for (int i = 0; i < 7; ++i) { palm(F1, -8.4f, zs[i] + 1.5f, 8.8f + 1.4f * hsh(i, 1), (hsh(i, 2) - .4f) * 1.6f, 31 + i, i & 1 ? CYAN : PINK, i & 1 ? PINK : CYAN); palm(F1, 8.4f, zs[i], 8.6f + 1.6f * hsh(i, 5), -(hsh(i, 6) - .4f) * 1.6f, 61 + i, i & 1 ? PINK : CYAN, i & 1 ? CYAN : PINK); } }
    S.build(); F0.build(); F1.build(); fprintf(stderr, "shapes %zu + %zu + %zu, lamps %zu\n", S.P.size(), F0.P.size(), F1.P.size(), L.size());
    const int C = 22; std::vector<float> out(size_t(W) * H * C); std::atomic<int> row{0}; const V eye{0, 1.55f, 0}; const float f = 1.15f, shift = .20f;   // (a shifted lens: walls stay upright)
    auto work = [&] { for (int y; (y = row++) < H;) for (int x = 0; x < W; ++x) {
        Rng r{(uint64_t(y) * 7919 + x) * 0x9E3779B97F4A7C15ull + 88172645463325252ull}; for (int i = 0; i < 4; ++i) r.f(); Out st, p0, p1; V N, AL; float dist = 0, sk = 0; int a0 = 0, a1 = 0;
        for (int s = 0; s < SP; ++s) {
            const float px = (x + r.f() - W * .5f) / (H * .5f), py = (H * .5f - y - r.f()) / (H * .5f) + shift; const V d = norm({px, py, f}); Hit h; const Bvh* w;
            const bool any = scene(eye, d, h, w, false); const float wt = any ? h.t : 1e30f;   // (a frond that reaches into a wall is not seen)
            Hit k; k.t = wt; if (F0.trace(eye, d, k)) { path(eye, d, k, &F0, r, p0, nullptr, nullptr); a0++; } k = {}; k.t = wt; if (F1.trace(eye, d, k)) { path(eye, d, k, &F1, r, p1, nullptr, nullptr); a1++; }
            if (!any) { st.c = st.c + sky(d); sk += 1; dist += 900; N = N + V{0, 0, -1}; AL = AL + V{1, 1, 1}; continue; }
            dist += std::min(h.t, 900.f); path(eye, d, h, w, r, st, &N, &AL);
        }
        const float q = 1.f / SP; auto tot = [&](Out& o) { return (o.c + PINK * o.g[1] + CYAN * o.g[2] + GOLD * o.g[3]) * q; }; const V c0 = tot(p0), c1 = tot(p1);
        const float o[C] = {st.c.x * q, st.c.y * q, st.c.z * q, st.g[1] * q, st.g[2] * q, st.g[3] * q, c0.x, c0.y, c0.z, a0 * q, c1.x, c1.y, c1.z, a1 * q, sk * q, N.x * q, N.y * q, N.z * q, dist * q, AL.x * q, AL.y * q, AL.z * q}; std::memcpy(&out[(size_t(y) * W + x) * C], o, sizeof o);
    } };
    std::vector<std::thread> th; for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency()); ++i) th.emplace_back(work); for (auto& t : th) t.join();
    FILE* o = fopen(v[5], "wb"); fwrite(out.data(), 4, out.size(), o); fclose(o); return 0;
}
