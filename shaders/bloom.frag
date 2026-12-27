#version 140
#include "colormanagement.glsl"
#include "saturation.glsl"
uniform sampler2D sampler;
uniform vec4 modulation;
uniform float bloomStrength;
uniform float bloomThreshold;
uniform float innerRadius;
uniform float outerRadius;
uniform float innerStrength;
uniform float outerStrength;
uniform float chromaThreshold;
uniform float colourTolerance;
uniform int colourMode;
uniform int debugMode;
const int Original = 1;
const int Mask = 2;
const int Emission = 3;
const int InnerHalo = 4;
const int OuterHalo = 5;
const int GlowOnly = 6;
uniform int preserveHighlights;
uniform int paletteCount;
uniform vec3 palette[16];
in vec2 texcoord0;
out vec4 fragColor;

float peakOf(vec3 c) { return max(c.r, max(c.g, c.b)); }
float colourMask(vec3 c)
{
    if (colourMode == 0) return 1.0;
    if (colourMode == 1) {
        float chroma = peakOf(c) - min(c.r, min(c.g, c.b));
        return smoothstep(chromaThreshold, chromaThreshold + 0.08, chroma);
    }
    float match = 0.0;
    for (int i = 0; i < 16; ++i) {
        if (i >= paletteCount) break;
        float d = distance(c, palette[i]);
        match = max(match, 1.0 - smoothstep(colourTolerance * 0.5, colourTolerance, d));
    }
    return colourMode == 2 ? match : 1.0 - match;
}
float brightnessMask(vec3 c)
{
    return smoothstep(bloomThreshold, min(bloomThreshold + 0.15, 1.0), peakOf(c));
}
vec3 emission(vec4 p)
{
    vec3 c = p.rgb / max(p.a, 0.001);
    return c * colourMask(c) * brightnessMask(c) * p.a;
}
vec3 sampleEmission(vec2 uv)
{
    return emission(texture(sampler, clamp(uv, vec2(0.0), vec2(1.0))));
}
// Eight neighbours plus shared centre; diagonals stay on the same radius.
vec3 ring(vec2 uv, vec2 d)
{
    vec2 q = d * 0.70710678;
    return 0.1 * (sampleEmission(uv + vec2(d.x, 0.0)) + sampleEmission(uv - vec2(d.x, 0.0))
                + sampleEmission(uv + vec2(0.0, d.y)) + sampleEmission(uv - vec2(0.0, d.y))
                + sampleEmission(uv + q) + sampleEmission(uv - q)
                + sampleEmission(uv + vec2(q.x, -q.y)) + sampleEmission(uv + vec2(-q.x, q.y)));
}
vec3 bloom(vec4 base)
{
    if (debugMode == Original) return base.rgb;
    if (debugMode == Mask) {
        vec3 c = base.rgb / max(base.a, 0.001);
        return vec3(colourMask(c) * brightnessMask(c) * base.a);
    }
    vec3 centre = emission(base);
    if (debugMode == Emission) return centre;

    vec2 pixel = 1.0 / vec2(textureSize(sampler, 0));
    vec3 halo = vec3(0.0);
    if (innerStrength > 0.0 && debugMode != OuterHalo) {
        vec3 inner = centre * 0.2 + ring(texcoord0, pixel * innerRadius);
        halo += innerStrength * (preserveHighlights != 0 ? max(inner - centre, vec3(0.0)) : inner);
    }
    if (outerStrength > 0.0 && debugMode != InnerHalo) {
        vec3 outer = centre * 0.2 + ring(texcoord0, pixel * outerRadius);
        halo += outerStrength * (preserveHighlights != 0 ? max(outer - centre, vec3(0.0)) : outer);
    }
    float peak = peakOf(base.rgb) / max(base.a, 0.001);
    float protection = preserveHighlights != 0 ? 1.0 - smoothstep(0.35, 1.0, peak) : 1.0;
    // Isolate a ring before destination protection, then show the combined added light.
    if (debugMode == InnerHalo || debugMode == OuterHalo) return min(vec3(base.a), halo * base.a);
    vec3 light = halo * bloomStrength * protection * base.a;
    if (debugMode == GlowOnly) return min(vec3(base.a), light);
    return min(vec3(base.a), base.rgb + light);
}
void main()
{
    vec4 base = texture(sampler, texcoord0);
    base.rgb = bloom(base);
    vec4 managed = sourceEncodingToNitsInDestinationColorspace(base);
    managed = adjustSaturation(managed);
    fragColor = nitsToDestinationEncoding(managed * modulation);
}
