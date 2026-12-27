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
vec3 emission(vec4 p)
{
    vec3 c = p.rgb / max(p.a, 0.001);
    float brightness = smoothstep(bloomThreshold, min(bloomThreshold + 0.15, 1.0), peakOf(c));
    return c * colourMask(c) * brightness * p.a;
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
void main()
{
    vec4 base = texture(sampler, texcoord0);
    vec2 pixel = 1.0 / vec2(textureSize(sampler, 0));
    vec3 centre = emission(base);
    vec3 halo = vec3(0.0);
    if (innerStrength > 0.0) {
        vec3 inner = centre * 0.2 + ring(texcoord0, pixel * innerRadius);
        halo += innerStrength * (preserveHighlights != 0 ? max(inner - centre, vec3(0.0)) : inner);
    }
    if (outerStrength > 0.0) {
        vec3 outer = centre * 0.2 + ring(texcoord0, pixel * outerRadius);
        halo += outerStrength * (preserveHighlights != 0 ? max(outer - centre, vec3(0.0)) : outer);
    }
    float peak = peakOf(base.rgb) / max(base.a, 0.001);
    float protection = preserveHighlights != 0 ? 1.0 - smoothstep(0.35, 1.0, peak) : 1.0;
    base.rgb = min(vec3(base.a), base.rgb + halo * bloomStrength * protection * base.a);
    vec4 managed = sourceEncodingToNitsInDestinationColorspace(base);
    managed = adjustSaturation(managed);
    fragColor = nitsToDestinationEncoding(managed * modulation);
}
