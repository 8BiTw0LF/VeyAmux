#version 440
// VeyAmux's start screen background, one per theme, drawn at half the window's resolution and only while nothing
// plays (Main.qml pauses it then):
//   0 Vice:    a synthwave sunset in vector style: sun, neon grid, palms passing by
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
// An 80s drive at sunset: the road runs to a striped sun, palms pass by on both sides, the sea on the right shines
// with the sun's reflection, wire mountains on the left.

// a palm silhouette in its own space (base at 0, about 1 high); coverage
float palmShape(vec2 q, float sway) {
    if (q.y < -0.02 || q.y > 1.25 || abs(q.x) > 0.75) return 0.0;
    vec2 top = vec2(0.12 + sway, 1.0);
    float d = seg(q, vec2(0.0), vec2(0.10, 0.5)) - 0.028;
    d = min(d, seg(q, vec2(0.10, 0.5), top) - 0.020);
    for (int i = 0; i < 6; ++i) {
        float a = -2.7 + float(i) * 1.0 + sway * 3.0;
        vec2 dir = vec2(cos(a), sin(a) * 0.3 + 0.3);
        vec2 q0 = top;
        for (int k = 1; k <= 3; ++k) {
            float t = float(k) / 3.0;
            vec2 q1 = top + dir * 0.48 * t - vec2(0.0, 0.26 * t * t);
            d = min(d, seg(q, q0, q1) - 0.030 * (1.0 - t * 0.75));
            q0 = q1;
        }
    }
    return 1.0 - smoothstep(0.0, 0.012, d);
}

vec3 vice(vec2 uv) {
    vec2 p = vec2((uv.x - 0.5) * aspect, 1.0 - uv.y);   // y up, 0 at the bottom, x 0 in the middle
    const float h = 0.42;                                 // the horizon
    const float camH = 0.12;                              // the camera's height over the road
    vec3 col;
    float sunX = 0.0;
    vec2 sc = vec2(sunX, h + 0.13);
    if (p.y >= h) {
        // the sky: deep violet above, hot pink at the horizon, a few stars
        float t = (p.y - h) / (1.0 - h);
        col = mix(vec3(1.0, 0.32, 0.45), vec3(0.16, 0.04, 0.28), pow(t, 0.55));
        col = mix(col, vec3(0.05, 0.01, 0.12), smoothstep(0.55, 1.0, t));
        col += step(0.9975, hash2(floor(uv * vec2(aspect, 1.0) * 220.0))) * smoothstep(0.4, 0.9, t) * 0.6;
        // the sun with its stripes
        float r = length(p - sc);
        float y = (sc.y - p.y) / 0.2;
        float cut = y > -0.1 ? step(0.62 + 0.3 * y, fract(p.y * 30.0 - time * 0.15)) : 0.0;
        vec3 sun = mix(vec3(1.0, 0.92, 0.35), vec3(1.0, 0.25, 0.55), clamp((sc.y + 0.2 - p.y) / 0.4, 0.0, 1.0));
        col = mix(col, sun, (1.0 - cut) * (1.0 - smoothstep(0.195, 0.2, r)));
        col += vec3(1.0, 0.35, 0.55) * 0.22 * exp(-r * 5.0);
        // wire mountains on the left horizon
        float mx = p.x;
        float m = h + 0.11 * max(0.0, fbm(vec2(mx * 3.0, 1.0)) - 0.25) * smoothstep(0.1, -0.5, mx) * 2.2;
        if (p.y < m) {
            col = mix(vec3(0.08, 0.02, 0.14), vec3(0.12, 0.03, 0.2), (p.y - h) / 0.1);
            float wire = 1.0 - smoothstep(0.0, 0.004, abs(fract(mx * 14.0) - 0.5) - 0.48);
            col += vec3(0.9, 0.2, 0.9) * 0.25 * wire;
            col += vec3(1.0, 0.3, 0.9) * (1.0 - smoothstep(0.0, 0.004, m - p.y)) * 0.8;
        }
    } else {
        // below the horizon: depth along the road, and where the road is
        float d = h - p.y + 0.0005;
        float z = camH / d;                       // distance
        float x = p.x * z;                        // sideways in the world
        float road = 1.0 - smoothstep(0.30, 0.31, abs(x + 0.05));
        float run = z - time * 2.2;               // the road coming towards us
        if (x > 0.35) {
            // the sea, with the sun's reflection breaking into stripes
            col = mix(vec3(0.20, 0.05, 0.30), vec3(0.03, 0.01, 0.10), clamp(d * 4.0, 0.0, 1.0));
            float refl = exp(-abs(p.x - sunX - 0.06) * 4.0) * (1.0 - smoothstep(0.0, 0.3, d));
            float wave = step(0.55, fract(z * 3.0 + time * 0.8 + noise(vec2(p.x * 25.0, z * 4.0)) * 0.6));
            col += vec3(1.0, 0.45, 0.5) * refl * wave * 0.9;
            col += vec3(1.0, 0.3, 0.6) * 0.25 * exp(-d * 30.0);
        } else {
            // the land: dark sand with a faint neon grid
            col = vec3(0.07, 0.02, 0.10);
            vec2 g = vec2(x * 2.0, run * 0.5);
            vec2 w = max(fwidth(g), vec2(0.002)) * 1.5;
            vec2 dd = abs(fract(g - 0.5) - 0.5);
            float line = max(1.0 - smoothstep(0.0, w.x, dd.x), 1.0 - smoothstep(0.0, w.y, dd.y)) * smoothstep(0.0, 0.05, d);
            col += vec3(0.8, 0.15, 0.8) * line * 0.35;
        }
        // the road: dark asphalt, neon edges, the centre line rushing by
        vec3 asph = vec3(0.05, 0.03, 0.08);
        float edge = 1.0 - smoothstep(0.0, max(fwidth(x) * 1.5, 0.004), abs(abs(x + 0.05) - 0.29));
        float dash = step(0.5, fract(run * 0.8)) * (1.0 - smoothstep(0.0, max(fwidth(x) * 1.5, 0.004), abs(x + 0.05) - 0.008));
        vec3 r = asph + vec3(0.1, 0.9, 1.0) * edge * 0.9 + vec3(1.0, 0.85, 0.5) * dash * 0.8;
        col = mix(col, r, road);
        col += vec3(1.0, 0.3, 0.6) * 0.18 * exp(-d * 25.0);   // the horizon's glow
    }
    // palms along both sides of the road, passing by: each at its own distance, a step of 1.4
    float pal = 0.0;
    for (int i = 0; i < 7; ++i) {
        float zi = 1.0 + mod(float(i) * 1.4 - time * 2.2, 9.8);
        float sx = 1.0 / zi;                          // screen scale at that distance
        float yb = h - camH * sx;                     // the ground under it on the screen
        for (int s = 0; s < 2; ++s) {
            float side = s == 0 ? -1.0 : 1.0;
            float xb = (side * 0.95 - 0.05) * sx;
            float size = 0.55 * sx;
            vec2 q = (p - vec2(xb, yb)) / size;
            q.x *= -side;                            // (leaning away from the road)
            pal = max(pal, palmShape(q, sin(time * 0.9 + float(i)) * 0.03) * smoothstep(10.8, 8.0, zi) * smoothstep(1.0, 1.5, zi));
        }
    }
    col = mix(col, vec3(0.04, 0.0, 0.07), pal);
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
