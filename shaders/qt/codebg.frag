#version 440
// The Code theme's start screen: a corridor whose walls are falling code, mirrored in a polished floor.
// The walls are two planes seen in perspective, so one reading of the character table per pixel draws both, and the floor's
// mirror image is the same wall read upside down. A second reading draws the sparse code that falls in front.
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform buf { mat4 qt_Matrix; float qt_Opacity; float time; float aspect; };
layout(binding = 1) uniform sampler2D glyphs;    // 8 x 8 characters, a distance field

float h1(float n) { return fract(sin(n * 12.9898) * 43758.5453); }
float h2(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }

// falling code at g (in characters: x column, y down). px: characters per screen pixel. Returns light and whiteness.
vec2 rain(vec2 g, float rows, float seed, float density, float px) {
    vec2 c = floor(g), f = g - c;
    float a = h1(c.x + seed), b = h1(c.x * 1.7 + seed + 3.1);
    if (b > density) return vec2(0.0);
    float len = 12.0 + 30.0 * h1(c.x * 2.3 + seed);
    float head = fract(time * (0.035 + 0.06 * a) + b * 7.0) * (rows + len);
    float d = head - c.y;
    if (d < 0.0 || d > len) return vec2(0.0);
    float k = 1.0 - d / len; k *= k;
    float id = floor(64.0 * h2(vec2(c.x + seed, c.y + 17.0 * floor(time * (0.4 + 1.6 * a) + 9.0 * h2(c)))));
    vec2 cell = vec2(mod(id, 8.0), floor(id / 8.0));
    float sd = (texture(glyphs, (cell + vec2(0.17 + 0.66 * f.x, 0.02 + 0.96 * f.y)) / 8.0).r - 0.5) * 28.0;   // in table pixels
    float w = max(0.8, 64.0 * px * 0.7);                       // an edge as wide as a pixel on the screen
    float ink = smoothstep(-w, w, sd) / (1.0 + max(0.0, w - 6.0) * 0.12);
    vec2 e = min(f, 1.0 - f) * vec2(4.0, 6.0);                 // (the glow ends before the next character's cell)
    float glow = exp(-max(-sd, 0.0) * 0.16) * 0.30 * clamp(min(e.x, e.y), 0.0, 1.0);
    float first = exp(-d * 1.4);
    return vec2((ink + glow) * (k * 0.75 + first * 0.9), ink * first);
}

void main() {
    vec2 uv = qt_TexCoord0;
    vec2 p = vec2((uv.x - 0.5) * aspect, uv.y - 0.44);         // the vanishing point, a little above the middle
    p.x += 0.012 * sin(time * 0.21); p.y += 0.008 * sin(time * 0.17);
    const float halfW = 0.62, below = 0.42, above = 0.95;      // the corridor
    float t = halfW / max(abs(p.x), 1e-3);                     // distance to the wall along this ray
    float y = p.y * t;                                         // height there (down is positive)
    float fl = 0.0, dist = t;
    vec3 col = vec3(0.0);
    if (y > below) { fl = 1.0; dist = below / p.y; y = 2.0 * below - y; }                    // the floor: the wall mirrored in it
    float ceilK = 1.0 - smoothstep(above * 0.55, above, -y);
    float side = p.x < 0.0 ? 0.0 : 500.0;
    float z = t + time * 0.035;                                // walking slowly forward
    float n = 17.0;                                            // characters per unit of wall
    float px = n * t * t / halfW / 1080.0;                     // characters per pixel, along the wall
    float fade = exp(-t * 0.33);
    float wob = fl * 0.012 * sin(p.y * 160.0 + time * 1.3) * (p.y);
    vec2 r = rain(vec2((z + wob) * n + side, (y + above) * n * 0.62), (above + below) * n * 0.62, side, 0.88, px) * fade * ceilK;
    float mirror = mix(1.0, 0.34 * smoothstep(1.0, 0.05, (dist > 0.0 ? (t - dist) * 0.8 : 0.0)), fl);
    col += (vec3(0.03, 0.85, 0.28) * r.x + vec3(0.65, 0.95, 0.75) * r.y) * mirror;
    // the light the code throws into the air: strongest far away, and along the foot of the walls
    float haze = exp(-abs(p.x) * 2.6) * exp(-abs(p.y) * 3.2);
    col += vec3(0.0, 0.16, 0.075) * haze * (0.9 + 0.1 * sin(time * 0.6));
    float foot = abs(p.y * halfW - abs(p.x) * below);
    col += vec3(0.05, 0.75, 0.32) * exp(-foot * 260.0) * 0.38 * smoothstep(0.05, 0.5, length(p)) * smoothstep(0.0, 0.10, p.y);
    col += vec3(0.0, 0.10, 0.045) * exp(-foot * 14.0) * smoothstep(0.0, 0.10, p.y);
    // floor joints
    if (fl > 0.5) {
        vec2 q = vec2(p.x * dist, dist + time * 0.035) * 2.4;
        vec2 e = abs(fract(q) - 0.5), aa = vec2(0.012) + dist * vec2(0.004, 0.012);
        float line = max(smoothstep(0.5 - aa.x, 0.5, e.x), smoothstep(0.5 - aa.y, 0.5, e.y));
        col += vec3(0.0, 0.20, 0.09) * line * exp(-dist * 0.55) * 0.55;
    }
    // sparse code in front, large and soft
    vec2 fr = rain(vec2(uv.x * aspect * 13.0, uv.y * 13.0 * 0.62), 8.1, 91.0, 0.20, 0.10);
    col += vec3(0.02, 0.50, 0.20) * fr.x * 0.16 * smoothstep(0.25, 0.7, abs(uv.x - 0.5) * 2.0);
    vec2 v = uv - 0.5;
    col *= 1.0 - 0.75 * dot(v, v);
    col += (h2(gl_FragCoord.xy) - 0.5) / 255.0;                // no banding in the dark
    fragColor = vec4(max(col, 0.0), 1.0) * qt_Opacity;
}
