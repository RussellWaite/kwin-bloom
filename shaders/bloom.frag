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
uniform int useGaussian;
uniform int protectEdges;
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
float chromaOf(vec3 c) { return peakOf(c) - min(c.r, min(c.g, c.b)); }
float colourMask(vec3 c)
{
    if (colourMode == 0) return 1.0;
    if (colourMode == 1) {
        return smoothstep(chromaThreshold, chromaThreshold + 0.08, chromaOf(c));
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
// RGB fringes on either side of a neutral stroke tend to cancel horizontally.
// Use their sum only as evidence for the mask. Keep the source colour intact.
float edgeMask(vec3 source, vec3 sum)
{
    // Compare relative saturation so a thin coloured line on black survives.
    float local = chromaOf(source) / max(peakOf(source), 0.001);
    float neighbourhood = chromaOf(sum) / max(peakOf(sum), 0.001);
    return smoothstep(0.65, 0.90, neighbourhood / max(local, 0.001));
}
vec3 emission(vec4 p)
{
    vec3 c = p.rgb / max(p.a, 0.001);
    return c * colourMask(c) * brightnessMask(c) * p.a;
}
vec4 sampleWindow(vec2 uv)
{
    return texture(sampler, clamp(uv, vec2(0.0), vec2(1.0)));
}
float edgeAt(vec2 uv, vec4 p)
{
    if (protectEdges == 0 || colourMode != 1) return 1.0;
    vec2 dx = vec2(1.0 / float(textureSize(sampler, 0).x), 0.0);
    return edgeMask(p.rgb, sampleWindow(uv - dx).rgb + p.rgb + sampleWindow(uv + dx).rgb);
}
vec3 sampleEmission(vec2 uv)
{
    vec4 p = sampleWindow(uv);
    return emission(p) * edgeAt(uv, p);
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
// Evaluate both separable weight products in one pass over the captured window.
// Each channel of the weight vector represents one halo. No intermediate FBOs.
void gaussianHalos(vec2 pixel, bool useInner, bool useOuter, out vec3 inner, out vec3 outer)
{
    vec2 radius = vec2(useInner ? innerRadius : 0.0, useOuter ? outerRadius : 0.0);
    int extent = min(6, int(ceil(max(radius.x, radius.y))));
    vec2 sigma = max(0.5 * radius, vec2(0.5));
    vec2 weight[7];
    weight[0] = vec2(1.0);
    vec2 total = weight[0];
    for (int i = 1; i <= extent; ++i) {
        vec2 t = float(i) / sigma;
        weight[i] = exp(-0.5 * t * t) * step(vec2(float(i)), ceil(radius));
        total += 2.0 * weight[i];
    }
    inner = outer = vec3(0.0);
    bool protect = protectEdges != 0 && colourMode == 1;
    vec2 dx = vec2(pixel.x, 0.0);
    for (int y = -extent; y <= extent; ++y) {
        vec2 row = texcoord0 + vec2(0.0, float(y) * pixel.y);
        // Slide a three-texel window to share neighbouring samples along the row.
        vec4 left = protect ? sampleWindow(row - float(extent + 1) * dx) : vec4(0.0);
        vec4 p = sampleWindow(row - float(extent) * dx);
        for (int x = -extent; x <= extent; ++x) {
            vec4 right = sampleWindow(row + float(x + 1) * dx);
            vec3 e = emission(p);
            if (protect) e *= edgeMask(p.rgb, left.rgb + p.rgb + right.rgb);
            vec2 w = weight[abs(x)] * weight[abs(y)];
            inner += e * w.x;
            outer += e * w.y;
            left = p;
            p = right;
        }
    }
    inner /= total.x * total.x;
    outer /= total.y * total.y;
}
vec3 bloom(vec4 base)
{
    if (debugMode == Original) return base.rgb;
    if (debugMode == Mask) {
        vec3 c = base.rgb / max(base.a, 0.001);
        return vec3(colourMask(c) * brightnessMask(c) * edgeAt(texcoord0, base) * base.a);
    }
    vec3 centre = emission(base) * edgeAt(texcoord0, base);
    if (debugMode == Emission) return centre;

    vec2 pixel = 1.0 / vec2(textureSize(sampler, 0));
    bool useInner = innerStrength > 0.0 && debugMode != OuterHalo;
    bool useOuter = outerStrength > 0.0 && debugMode != InnerHalo;
    vec3 inner = vec3(0.0);
    vec3 outer = vec3(0.0);
    if (useGaussian != 0 && (useInner || useOuter)) {
        gaussianHalos(pixel, useInner, useOuter, inner, outer);
    } else {
        if (useInner) inner = centre * 0.2 + ring(texcoord0, pixel * innerRadius);
        if (useOuter) outer = centre * 0.2 + ring(texcoord0, pixel * outerRadius);
    }
    vec3 halo = vec3(0.0);
    if (useInner) {
        halo += innerStrength * (preserveHighlights != 0 ? max(inner - centre, vec3(0.0)) : inner);
    }
    if (useOuter) {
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
