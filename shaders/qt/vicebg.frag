#version 440
// The Vice theme's start screen: a seaside street after rain, at sunset (rendered once by tools/backgrounds/vice.cpp).
//  - What the pink, the cyan and the gold signs light lies in a picture of its own, one colour channel each: the sign, its
//    glow on the walls and its reflection in the wet road. A sign that stutters therefore does so in all three at once.
//  - The palms are two layers of their own (near and far) and sway in one slow wind, each about its own foot.
//  - Stars twinkle, the wet road shimmers, haze drifts over the bay, and a shooting star crosses the sky now and then.
// The pictures hold light as its cube root (more steps in the dark), up to 4 times white.
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform buf { mat4 qt_Matrix; float qt_Opacity; float time; float aspect; };
layout(binding = 1) uniform sampler2D street;
layout(binding = 2) uniform sampler2D signs;     // R pink, G cyan, B gold
layout(binding = 3) uniform sampler2D palms0;    // near (premultiplied)
layout(binding = 4) uniform sampler2D palms1;    // far
layout(binding = 5) uniform sampler2D cover;     // R near palms, G far palms, B open sky

float h(float a, float b) { return fract(sin(a * 12.9898 + b * 20.1318) * 43758.5453); }
vec3 light(vec3 c) { return c * c * c * 4.0; }
// one slow wind for every palm: a steady lean with gusts
float wind(float t) { return 0.45 + 0.35 * sin(0.75 * t) + 0.15 * sin(1.6 * t + 1.3) + 0.05 * sin(2.9 * t + 0.4); }

// how bright the signs of kind i are now: mostly steady, now and then a stutter
float lit(float i) {
    float slot = 7.0 + 6.0 * h(i, 1.7), k = floor(time / slot), x = time - k * slot;
    float hum = 0.97 + 0.03 * sin(time * 31.0 + i * 9.0);
    if (h(i, k + 0.37) < 0.5) return hum;                    // quiet this time
    float start = slot * (0.1 + 0.6 * h(i + 0.5, k)), dur = 0.25 + 0.9 * h(i + 0.8, k);
    if (x < start || x > start + dur) return hum;
    return h(i + k, floor((x - start) * 12.0)) < 0.5 ? 0.10 : hum;
}

void main() {
    // cover the window, cropping the picture's sides (or top and bottom) as needed
    vec2 uv = qt_TexCoord0; const float pa = 16.0 / 9.0;
    if (aspect < pa) uv.x = 0.5 + (uv.x - 0.5) * aspect / pa; else uv.y = 0.6 + (uv.y - 0.6) * pa / aspect;
    float cx = uv.x - 0.5, below = uv.y - 0.6;               // the horizon lies at 0.6
    // the wet road shimmers a little, more towards you
    vec2 q = uv;
    float road = smoothstep(0.0, 0.02, below) * smoothstep(0.0, 0.03, 2.25 * below - abs(cx));
    if (road > 0.0) {
        float z = 0.9 / max(below, 0.004);                   // metres away
        q += road * below * vec2(0.0055 * sin(z * 5.0 + time * 1.4 + 3.0 * sin(cx * z * 0.9 + time * 0.3)), 0.0030 * sin(z * 3.1 - time * 1.1 + cx * z * 1.7));
    }
    vec3 col = light(texture(street, q).rgb);
    vec3 s = light(texture(signs, q).rgb);
    float right = smoothstep(0.42, 0.58, uv.x);              // the two sides of the street keep their own time
    s *= vec3(mix(lit(1.0), lit(2.0), right), mix(lit(3.0), lit(4.0), right), mix(lit(5.0), lit(6.0), right));
    col += vec3(1.0, 0.13, 0.50) * s.r + vec3(0.08, 0.80, 1.0) * s.g + vec3(1.0, 0.52, 0.10) * s.b;

    float open = texture(cover, uv).b;
    if (open > 0.5 && uv.y < 0.42) {
        vec2 g = vec2(uv.x * pa, uv.y) * 62.0, c = floor(g), f = fract(g) - 0.5; float r = h(c.x, c.y);
        if (r > 0.80) {
            vec2 o = vec2(h(c.y, c.x + 3.0), h(c.x + 7.0, c.y)) * 0.7 - 0.35; float d = dot(f - o, f - o), big = h(c.x + 1.0, c.y + 5.0);
            col += vec3(0.95, 0.90, 1.0) * exp(-d * mix(900.0, 260.0, big * big * big)) * (0.55 + 0.45 * sin(time * (0.8 + 2.2 * r) + 60.0 * r)) * smoothstep(0.40, 0.05, uv.y) * 0.8;
        }
        float st = floor(time / 14.0), x = (time - st * 14.0) / 0.9;   // a shooting star, about every quarter of a minute
        if (x < 1.0) {
            vec2 a = vec2(0.45 + 0.85 * h(st, 2.0), 0.03 + 0.10 * h(st, 5.0)), dir = normalize(vec2(h(st, 7.0) < 0.5 ? -1.0 : 1.0, 0.36));
            vec2 e = vec2(uv.x * pa, uv.y) - (a + dir * 0.42 * x); float along = dot(e, -dir), off = e.x * dir.y - e.y * dir.x;
            col += vec3(0.85, 0.80, 1.0) * step(0.0, along) * exp(-along / 0.06) * exp(-off * off * 6.0e5) * sin(3.14159 * x) * 1.5;
        }
    }
    // haze over the bay, drifting
    float hz = exp(-abs(below + 0.02) * 26.0) * exp(-abs(cx) * 9.0);
    col += vec3(0.95, 0.30, 0.42) * hz * (0.16 + 0.07 * sin(cx * 22.0 + time * 0.23) * sin(cx * 9.0 - time * 0.13));

    // the far palms: how far away they stand follows from where they are in the picture; then the two near ones
    float z = clamp(2.717 / max(abs(cx), 0.02), 12.0, 110.0);
    float up = clamp((0.6 + 0.891 / z - uv.y) * z / 5.3, 0.0, 1.4);      // 0 at the foot, 1 at the crown
    vec2 p = uv + vec2(-0.095 / z * up * up * (wind(time - z * 0.05) - 0.3), 0.0) + vec2(0.0, 0.010 / z * up * up * sin(time * 2.1 + uv.x * 160.0 + uv.y * 70.0));
    float a = texture(cover, p).g; if (a > 0.02) col = col * (1.0 - a) + light(texture(palms1, p).rgb);
    up = clamp((0.733 - uv.y) / 1.05, 0.0, 1.2);
    p = uv + vec2(-0.020 * up * up * (wind(time + (cx > 0.0 ? 0.5 : 0.0)) - 0.3), 0.0) + vec2(0.0008, 0.0018) * up * up * sin(time * 1.9 + uv.x * 46.0 + uv.y * 31.0);
    a = texture(cover, p).r; if (a > 0.02) col = col * (1.0 - a) + light(texture(palms0, p).rgb);

    // calmer behind the interface, darker towards the corners
    vec2 v = uv - 0.5;
    col *= 1.0 - 0.42 * smoothstep(0.42, 0.20, abs(cx)) * smoothstep(0.42, 0.62, uv.y);
    col *= (1.0 - 0.55 * dot(v, v)) * 0.62;
    col = col * (2.51 * col + 0.03) / (col * (2.43 * col + 0.59) + 0.14);      // film curve
    col = pow(clamp(col, 0.0, 1.0), vec3(1.0 / 2.2)) + (h(gl_FragCoord.x, gl_FragCoord.y) - 0.5) / 255.0;
    fragColor = vec4(max(col, 0.0), 1.0) * qt_Opacity;
}
