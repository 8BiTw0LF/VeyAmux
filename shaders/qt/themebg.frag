#version 440
// VeyAmux's start screen background, one per theme, drawn at half the window's resolution and only while nothing
// plays (Main.qml pauses it then):
//   0 Vice:    a synthwave sunset in vector style: sun, neon grid, palms swaying, a sports car seen from behind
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
// a palm: a leaning trunk and drooping fronds, its top at 'top'; returns coverage
float palm(vec2 p, vec2 base, vec2 top, float sway) {
    top.x += sway;
    float d = 1e9;
    // the trunk, slightly bent
    vec2 mid = mix(base, top, 0.5) + vec2(0.03 + sway * 0.3, 0.0);
    d = min(d, seg(p, base, mid) - 0.010);
    d = min(d, seg(p, mid, top) - 0.008);
    // fronds: arcs falling away from the top
    for (int i = 0; i < 7; ++i) {
        float a = -2.6 + float(i) * 0.85 + sway * 2.0;
        vec2 dir = vec2(cos(a), sin(a) * 0.35 + 0.25);
        vec2 q0 = top;
        for (int k = 1; k <= 4; ++k) {
            float t = float(k) / 4.0;
            vec2 q1 = top + dir * 0.17 * t - vec2(0.0, 0.10 * t * t);
            d = min(d, seg(p, q0, q1) - 0.010 * (1.0 - t * 0.7));
            q0 = q1;
        }
    }
    return 1.0 - smoothstep(0.0, 0.004, d);
}

vec3 vice(vec2 uv) {
    vec2 p = vec2((uv.x - 0.5) * aspect, 1.0 - uv.y);   // y up, 0 at the bottom
    const float h = 0.40;                                 // the horizon
    vec3 col;
    if (p.y > h) {
        float t = (p.y - h) / (1.0 - h);
        col = mix(vec3(1.0, 0.20, 0.45), vec3(0.10, 0.03, 0.20), pow(t, 0.6));
        // the sun, striped in its lower half
        vec2 sc = vec2(0.0, h + 0.17);
        float r = length(p - sc);
        if (r < 0.19) {
            vec3 sun = mix(vec3(1.0, 0.85, 0.30), vec3(1.0, 0.25, 0.55), clamp((sc.y + 0.19 - p.y) / 0.38, 0.0, 1.0));
            float y = (sc.y - p.y) / 0.19;   // 0 at the centre, 1 at the bottom
            float stripes = y > 0.0 ? step(0.5 + 0.4 * y, fract(p.y * 38.0 + time * 0.25)) : 0.0;
            col = mix(col, sun, (1.0 - stripes) * (1.0 - smoothstep(0.185, 0.19, r)));
        }
        col += vec3(1.0, 0.3, 0.6) * 0.25 * exp(-r * 6.0);
    } else {
        // the floor: a neon grid running towards the viewer
        float d = h - p.y + 0.002;
        float depth = 0.12 / d;
        vec2 g = vec2(p.x * depth * 1.6, depth + time * 0.9);
        vec2 w = max(fwidth(g), vec2(0.002)) * 1.5;
        vec2 dd = abs(fract(g - 0.5) - 0.5);               // distance to the nearest line
        vec2 l = 1.0 - smoothstep(vec2(0.0), w, dd);
        float line = max(l.x, l.y) * (1.0 - smoothstep(0.0, 0.02, -d + 0.03));   // (no moire at the horizon)
        col = mix(vec3(0.06, 0.015, 0.10), vec3(0.95, 0.25, 0.9), line);
        col += vec3(1.0, 0.25, 0.6) * 0.30 * exp(-d * 22.0);
    }
    // palms on both sides, against the sky
    float sway = sin(time * 0.7) * 0.012;
    float pal = palm(p, vec2(-0.78 * aspect * 0.5 - 0.15, 0.0), vec2(-0.62 * aspect * 0.5, 0.78), sway);
    pal = max(pal, palm(p, vec2(-0.55 * aspect * 0.5 - 0.1, 0.0), vec2(-0.45 * aspect * 0.5, 0.62), sway * 0.8));
    pal = max(pal, palm(vec2(-p.x, p.y), vec2(-0.78 * aspect * 0.5 - 0.12, 0.0), vec2(-0.64 * aspect * 0.5, 0.74), -sway));
    col = mix(col, vec3(0.05, 0.0, 0.09), pal);
    // a sports car from behind on the road, bobbing a little
    vec2 c = (p - vec2(sin(time * 0.35) * 0.03, 0.165 + 0.002 * sin(time * 9.0))) / 0.55;
    float body = box(c, vec2(0.0, 0.0), vec2(0.16, 0.035), 0.02);
    float cabin = box(c, vec2(0.0, 0.05), vec2(0.09, 0.03), 0.025);
    float car = min(body, cabin);
    float wheels = min(box(c, vec2(-0.12, -0.04), vec2(0.03, 0.025), 0.01), box(c, vec2(0.12, -0.04), vec2(0.03, 0.025), 0.01));
    col = mix(col, vec3(0.02, 0.0, 0.04), 1.0 - smoothstep(0.0, 0.003, min(car, wheels)));
    // its neon outline, window and tail lights
    col += vec3(0.2, 0.9, 1.0) * (1.0 - smoothstep(0.0, 0.004, abs(car))) * 0.8;
    float win = box(c, vec2(0.0, 0.055), vec2(0.065, 0.017), 0.012);
    col = mix(col, vec3(0.25, 0.1, 0.35), 1.0 - smoothstep(0.0, 0.003, win));
    float tail = min(box(c, vec2(-0.105, 0.012), vec2(0.04, 0.007), 0.004), box(c, vec2(0.105, 0.012), vec2(0.04, 0.007), 0.004));
    col = mix(col, vec3(1.0, 0.15, 0.3), 1.0 - smoothstep(0.0, 0.003, tail));
    col += vec3(1.0, 0.1, 0.3) * 0.5 * exp(-max(tail, 0.0) * 40.0);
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
