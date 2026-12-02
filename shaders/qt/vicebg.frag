#version 440
// The Vice theme's start screen background: the user's own picture of a neon seafront at sunset (assets/vice), with
// its palms swaying in one slow wind. The three big palms and the one by the Synthwave sign are a layer of their own
// over a background painted in behind them, so buildings and the sun stay still; the small palms down the street only
// bend the picture a little. Both motions are baked as fields linear in the wind (a trunk's bend, a crown's turn).
layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;
layout(std140, binding = 0) uniform buf { mat4 qt_Matrix; float qt_Opacity; float time; float aspect; };
layout(binding = 1) uniform sampler2D bg;        // the street without the big palms
layout(binding = 2) uniform sampler2D palms;     // the big palms (premultiplied)
layout(binding = 3) uniform sampler2D windPalms; // their bend x, turn x, turn y in pixels, mapped from -24..24 to 0..1
layout(binding = 4) uniform sampler2D windSmall; // the same for the small palms

const vec2 size = vec2(1408.0, 768.0);
const float range = 24.0;

// one slow wind for every palm: a steady lean with gusts
float wind(float t) {
    return 0.45 + 0.35 * sin(0.75 * t) + 0.15 * sin(1.6 * t + 1.3) + 0.05 * sin(2.9 * t + 0.4);
}

vec2 shift(sampler2D f, vec2 uv, float s, float late) {
    vec3 v = (texture(f, uv).rgb * 2.0 - 1.0) * range;
    return vec2(v.x * s + v.y * late, v.x * s * 0.08 + v.z * late) / size;
}

void main() {
    // cover the window, cropping the picture's sides (or top and bottom) as needed
    vec2 uv = qt_TexCoord0;
    float pa = size.x / size.y;
    if (aspect < pa) uv.x = 0.5 + (uv.x - 0.5) * aspect / pa;
    else uv.y = 0.5 + (uv.y - 0.5) * pa / aspect;
    float s = wind(time), late = wind(time - 0.35) - 0.45;   // the crowns follow the trunks a moment late
    vec3 b = texture(bg, uv - shift(windSmall, uv, s, late)).rgb;
    vec4 p = texture(palms, uv - shift(windPalms, uv, s, late));
    fragColor = vec4((b * (1.0 - p.a) + p.rgb) * 0.72, 1.0) * qt_Opacity;   // (behind the interface: a little dimmed)
}
