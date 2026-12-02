// VeyAmux for Linux: VeyAmux's own frame interpolation (experimental; measured against FSR 3.1.6 and afmf-linux's).
// Input: the dense sub-pixel motion field of the current frame (MotionEstimator: "this pixel was at p + mv in the
// previous frame"). For the in-between frame at a pixel y we want the motion of the content that is at y half-way:
// a fixed point v = field(y - v/2), found in a few steps (with the block field this was a blur of both sides of an
// edge). Both real frames are then fetched half-way along v; where they agree they are averaged, where they do not
// (occlusion, a wrong vector) the sample that matches its own neighbourhood in the other frame better is taken,
// instead of a ghost of both.
cbuffer InterpParams : register(b0) { uint width; uint height; float hudThreshold; uint iterations; };
Texture2D<float4> cur : register(t0);
Texture2D<float4> prev : register(t1);
Texture2D<float4> field : register(t2);     // RGBA16F: mv.xy (pixels), confidence
RWTexture2D<float4> outImg : register(u0);
SamplerState linearClamp : register(s1);

float Diff(float3 a, float3 b) { const float3 d = abs(a - b); return max(max(d.r, d.g), d.b); }

[numthreads(8, 8, 1)]
void main(uint3 id : SV_DispatchThreadID) {
    if (id.x >= width || id.y >= height) return;
    const int2 pix = int2(id.xy);
    const float2 inv = 1.0 / float2(width, height);
    const float2 y = float2(pix) + 0.5;
    // the motion of what is at y half-way: v such that the current frame's pixel at y - v/2 carries v
    float2 v = field.SampleLevel(linearClamp, y * inv, 0).xy;
    [loop] for (uint i = 0; i < iterations; ++i) v = field.SampleLevel(linearClamp, (y - 0.5 * v) * inv, 0).xy;
    // static overlay (HUD): unchanged pixel on moving content
    if (hudThreshold > 0.0 && dot(v, v) > 0.25 && Diff(cur[pix].rgb, prev[pix].rgb) <= hudThreshold) { outImg[pix] = cur[pix]; return; }
    const float2 qa = y - 0.5 * v, qb = y + 0.5 * v;
    const float4 a = cur.SampleLevel(linearClamp, qa * inv, 0);
    const float4 b = prev.SampleLevel(linearClamp, qb * inv, 0);
    // content entering or leaving the picture exists in one frame only: take that one
    const float2 lim = float2(width, height);
    const bool aIn = all(qa >= 0.0) && all(qa <= lim), bIn = all(qb >= 0.0) && all(qb <= lim);
    if (aIn != bIn) { outImg[pix] = aIn ? a : b; return; }
    const float d = Diff(a.rgb, b.rgb);
    const float level = 0.5 * (dot(a.rgb, 1.0 / 3.0) + dot(b.rgb, 1.0 / 3.0));
    const float dis = smoothstep(0.12, 0.45, d / (level + 0.05));
    float4 c = 0.5 * (a + b);
    if (dis > 0.0) {
        // which side is the visible one: the content that is in both frames moves consistently with the field at its
        // own position in that frame; an occluded side lands on pixels that carry other motion
        const float2 va = field.SampleLevel(linearClamp, qa * inv, 0).xy;   // motion where the current sample sits
        const float2 vb = field.SampleLevel(linearClamp, qb * inv, 0).xy;   // (approximation for the previous side)
        const float ea = length(va - v), eb = length(vb - v);
        const float4 pick = ea <= eb ? a : b;
        c = lerp(c, pick, dis);
    }
    outImg[pix] = c;
}
