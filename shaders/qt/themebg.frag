#version 440
// VeyAmux's start screen background, one per theme, drawn at half the window's resolution and only while nothing
// plays (Main.qml pauses it then):
//   0 Vice:    a still screen-print sunset over a road between palms that sway in the wind
//   1 Code:    falling matrix code
//   2 Inferno: flames rising from below
//   3 Retro:   beige console plastic with a power LED that blinks now and then
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform buf { mat4 qt_Matrix; float qt_Opacity; float time; float theme; float aspect; float cells; };

float hash(float n) { return fract(sin(n) * 43758.5453123); }
float hash2(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453123); }
float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash2(i), hash2(i + vec2(1, 0)), f.x), mix(hash2(i + vec2(0, 1)), hash2(i + vec2(1, 1)), f.x), f.y);
}
float fbm(vec2 p) {
    float v = 0.0, a = 0.5;
    for (int i = 0; i < 4; ++i) { v += a * noise(p); p = p * 2.03 + vec2(1.7, 9.2); a *= 0.5; }
    return v;
}
// distance to a segment
float seg(vec2 p, vec2 a, vec2 b) { vec2 pa = p - a, ba = b - a; return length(pa - ba * clamp(dot(pa, ba) / dot(ba, ba), 0.0, 1.0)); }
float box(vec2 p, vec2 c, vec2 h, float r) { vec2 d = abs(p - c) - h + r; return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0) - r; }

// ---------------------------------------------------------------- Vice
// A still 80s sunset in a screen-print style: a road straight into a big sun, rows of palms on both sides that sway
// in the wind, a hazy city on the left horizon, bushes along the road and its wet asphalt catching the sun.

// a palm silhouette in its own space (base at 0, about 1 high), swaying with the wind; coverage
float palmShape(vec2 q, float sway, float flut, float aa) {
    if (q.y < -0.02 || q.y > 1.12 || abs(q.x) > 0.4) return 0.0;
    vec2 b = vec2(0.02 + sway * 0.15, 0.35), c = vec2(0.04 + sway * 0.5, 0.7), top = vec2(0.05 + sway, 1.0);
    float d = seg(q, vec2(0.0), b) - 0.013;
    d = min(d, seg(q, b, c) - 0.011);
    d = min(d, seg(q, c, top) - 0.009);
    d = min(d, length(q - top) - 0.022);
    for (int i = 0; i < 11; ++i) {
        float fi = float(i);
        float a = -0.25 + 3.64 * fi / 10.0 + sin(flut * 1.3 + fi * 1.9) * 0.08 + sway * 1.5;
        vec2 dir = vec2(cos(a), sin(a) * 0.5 + 0.10);
        float len = 0.21 + 0.06 * hash(fi * 7.3);
        float droop = 0.15 + 0.03 * sin(flut + fi) + 0.06 * (1.0 - abs(sin(a)));
        vec2 q0 = top;
        for (int k = 1; k <= 4; ++k) {
            float t = float(k) / 4.0;
            vec2 q1 = top + dir * len * t - vec2(0.0, droop * t * t);
            d = min(d, seg(q, q0, q1) - 0.017 * sin(3.1416 * (t - 0.12)) - 0.003);
            q0 = q1;
        }
    }
    return 1.0 - smoothstep(0.0, aa, d);
}

vec3 vice(vec2 uv) {
    vec2 p = vec2((uv.x - 0.5) * aspect, 1.0 - uv.y);   // y up, 0 at the bottom, x 0 in the middle
    const float h = 0.40;                                 // the horizon
    const float camH = 0.10;                              // the camera's height over the road
    vec2 sc = vec2(0.02, h + 0.07);                       // the sun, sitting on the road's end
    float px = fwidth(p.y);
    vec3 col;
    if (p.y >= h) {
        // the sky: yellow at the sun, orange, deep red above, with flat screen-printed clouds
        float t = (p.y - h) / (1.0 - h);
        col = mix(vec3(1.0, 0.78, 0.42), vec3(0.98, 0.45, 0.18), smoothstep(0.0, 0.35, t));
        col = mix(col, vec3(0.70, 0.22, 0.14), smoothstep(0.3, 0.9, t));
        float cl = fbm(vec2(p.x * 2.2, p.y * 7.0) + vec2(3.1, 0.0));
        float band = smoothstep(0.05, 0.25, t) * smoothstep(0.75, 0.45, t);
        col = mix(col, vec3(1.0, 0.80, 0.55), step(0.58, cl) * band * 0.85);
        col = mix(col, vec3(0.80, 0.30, 0.16), step(cl, 0.36) * smoothstep(0.3, 0.6, t) * 0.7);
        // a teal cloud bank low on the right
        float tb = fbm(vec2(p.x * 3.0, p.y * 6.0) + vec2(8.0, 2.0)) + smoothstep(0.2, 0.7, p.x) * 0.35 - t * 1.6;
        col = mix(col, vec3(0.16, 0.42, 0.48), step(0.62, tb));
        // the sun and its glow
        float r = length(p - sc);
        col = mix(col, vec3(1.0, 0.95, 0.70), 1.0 - smoothstep(0.155 - px, 0.155 + px, r));
        col += vec3(1.0, 0.7, 0.4) * 0.25 * exp(-r * 6.0);
        // a hazy city low on the left
        float bx = floor(p.x * 70.0);
        float bh = h + (0.008 + 0.022 * hash(bx)) * smoothstep(-0.12, -0.3, p.x) * smoothstep(-0.95, -0.6, p.x);
        col = mix(col, vec3(0.32, 0.42, 0.50), step(p.y, bh) * 0.8);
        // low bushes along both sides of the road, rising towards us
        float bush = h + 0.025 * smoothstep(0.25, 0.9, abs(p.x)) + 0.012 * fbm(vec2(p.x * 18.0, 0.0));
        if (abs(p.x) > 0.16 && p.y < bush)
            col = mix(vec3(0.10, 0.05, 0.05), vec3(0.45, 0.18, 0.10), smoothstep(bush - 0.02, bush, p.y));
    } else {
        float d = h - p.y + 0.0005;
        float z = camH / d;                       // distance
        float x = p.x * z;                        // sideways in the world
        float ax = abs(x - 0.0);
        if (ax < 0.24) {
            // the road: dark teal asphalt, the sun's warm streak on it, pale teal lines along the edges
            col = mix(vec3(0.03, 0.08, 0.10), vec3(0.08, 0.13, 0.15), smoothstep(0.4, 0.0, d));
            float streak = exp(-abs(x - 0.07) * 9.0) * (0.55 + 0.45 * smoothstep(0.3, 0.0, d));
            col = mix(col, vec3(0.95, 0.42, 0.22), streak * 0.75);
            col = mix(col, vec3(1.0, 0.80, 0.50), exp(-abs(x - 0.06) * 30.0) * smoothstep(0.25, 0.0, d) * 0.6);
            float lw = max(fwidth(x) * 1.2, 0.003);
            float line = 1.0 - smoothstep(0.0, lw, abs(ax - 0.21) - 0.006);
            col = mix(col, vec3(0.55, 0.82, 0.82), line * 0.85);
        } else {
            // the verges: dark brush, lit orange towards the sun
            float n = fbm(vec2(x * 6.0, z * 2.0));
            col = mix(vec3(0.07, 0.04, 0.05), vec3(0.55, 0.20, 0.10), smoothstep(0.35, 0.75, n) * smoothstep(0.35, 0.0, d));
            col = mix(col, vec3(0.30, 0.10, 0.07), step(0.62, n) * 0.5);
        }
        col += vec3(1.0, 0.6, 0.3) * 0.15 * exp(-d * 30.0);   // the horizon's glow
    }
    // rows of palms on both sides, far ones first; they only sway
    for (int j = 11; j >= 0; --j) {
        float fj = float(j);
        float z = 1.25 * pow(1.3, fj);
        float sx = 1.0 / z;
        float yb = h - camH * sx;
        for (int s = 0; s < 2; ++s) {
            float side = s == 0 ? -1.0 : 1.0;
            float id = fj * 2.0 + float(s);
            float xb = (side * (0.48 + 0.08 * hash(id * 3.1))) * sx;
            float size = (0.68 + 0.12 * hash(id * 5.7)) * sx;
            vec2 q = (p - vec2(xb, yb)) / size;
            q.x *= side;                                  // (leaning a little out from the road)
            float wind = sin(time * 0.7 + id * 0.9) * 0.025 + sin(time * 1.9 + id) * 0.008;
            float cov = palmShape(q, wind + 0.02, time * 1.6 + id, px * 1.5 / size);
            vec3 pc = mix(vec3(0.04, 0.10, 0.11), vec3(0.62, 0.24, 0.16), smoothstep(1.5, 11.0, z) * 0.75);
            col = mix(col, pc, cov);
        }
    }
    return col * 0.62;   // (behind the interface: kept quiet)
}

// ---------------------------------------------------------------- Code
vec3 code(vec2 uv) {
    vec2 grid = vec2(cells, cells / aspect * 0.62);       // columns, rows (characters are taller than wide)
    vec2 cell = floor(uv * grid), f = fract(uv * grid);
    float col = cell.x;
    float speed = 0.35 + hash(col * 3.1) * 0.9;
    float len = 8.0 + hash(col * 7.7) * 18.0;
    float head = fract(time * speed * 0.12 + hash(col)) * (grid.y + len);
    float dist = head - cell.y;
    if (dist < 0.0 || dist > len) return vec3(0.0);
    // a 5 x 7 glyph, changing now and then
    float glyph = hash2(cell + floor(time * (1.0 + hash(col * 1.3) * 3.0)) * 0.37);
    vec2 px = floor(vec2(f.x * 6.0, f.y * 8.0));
    float on = (px.x < 5.0 && px.y < 7.0) ? step(0.5, hash2(px + glyph * 91.0)) : 0.0;
    float k = 1.0 - dist / len;
    vec3 c = mix(vec3(0.0, 0.55, 0.2), vec3(0.75, 1.0, 0.8), step(dist, 1.0));
    return c * on * k * k * 0.40;
}

// ---------------------------------------------------------------- Inferno
vec3 inferno(vec2 uv) {
    vec2 p = vec2(uv.x * aspect, 1.0 - uv.y);
    float n = fbm(vec2(p.x * 3.0, p.y * 2.2 - time * 1.1));
    n += 0.5 * fbm(vec2(p.x * 7.0 + 3.0, p.y * 5.0 - time * 2.0));
    float f = clamp(n * 1.1 - p.y * 1.8 + 0.12, 0.0, 1.0);
    f = pow(f, 1.6);
    vec3 c = mix(vec3(0.0), vec3(0.5, 0.03, 0.0), smoothstep(0.0, 0.3, f));
    c = mix(c, vec3(1.0, 0.35, 0.0), smoothstep(0.3, 0.65, f));
    c = mix(c, vec3(1.0, 0.85, 0.4), smoothstep(0.65, 1.0, f));
    return c * 0.55 + vec3(0.04, 0.01, 0.01);
}

// ---------------------------------------------------------------- Retro
vec3 retro(vec2 uv) {
    vec2 p = vec2(uv.x * aspect, uv.y);
    vec3 c = mix(vec3(0.80, 0.77, 0.70), vec3(0.72, 0.69, 0.62), uv.y);   // beige plastic, a little darker below
    c *= 0.97 + 0.03 * noise(p * 400.0);                                    // its fine texture
    // vent grooves at the top, as on the consoles
    float gy = uv.y * 60.0;
    if (uv.y < 0.10) c *= 1.0 - 0.10 * (1.0 - smoothstep(0.0, 0.15, abs(fract(gy) - 0.5)));
    // the power LED (lower left): dark red, lit for a moment every few seconds
    vec2 led = vec2(0.055 * aspect, 0.93);
    float r = length(p - led);
    float cyc = fract(time / 6.5);
    float lit = smoothstep(0.0, 0.03, cyc) * (1.0 - smoothstep(0.10, 0.18, cyc));
    vec3 ledCol = mix(vec3(0.35, 0.05, 0.04), vec3(1.0, 0.12, 0.08), lit);
    c = mix(c, ledCol, 1.0 - smoothstep(0.009, 0.011, r));
    c = mix(c, vec3(0.25, 0.23, 0.21), (1.0 - smoothstep(0.011, 0.013, r)) * smoothstep(0.009, 0.011, r));   // its rim
    c += vec3(1.0, 0.15, 0.1) * lit * 0.35 * exp(-r * 55.0);
    return c;
}

void main() {
    vec2 uv = qt_TexCoord0;
    vec3 c = theme < 0.5 ? vice(uv) : theme < 1.5 ? code(uv) : theme < 2.5 ? inferno(uv) : retro(uv);
    fragColor = vec4(c, 1.0) * qt_Opacity;
}
