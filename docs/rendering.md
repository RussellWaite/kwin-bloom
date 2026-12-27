# Rendering and the blur diagnosis

[The fragment shader](../shaders/bloom.frag) reads the sharp window once and adds a separate light contribution. All operations below are per destination texel. The actual soft thresholds are listed in [configuration.md](configuration.md).

## One pass, two radii

For a premultiplied sample `p` with alpha `a`, compute straight colour `c = p.rgb / max(a, 0.001)`. Selection and brightness act on that colour. The source value `E = c × colourMask(c) × brightnessMask(c) × a` can come from a foreground, cursor, selection, background or image. Selection happens **after** each texture lookup, so interpolation can change palette matches.

For each enabled radius `r`, Legacy samples eight directions spaced 45° apart. Diagonal offsets use `r / √2` per axis. Coordinates are clamped to the unit square. Radii refer to texture pixels.

```text
R(r) = 0.2 E(centre) + 0.1 sum(E(neighbour), 8 directions)
H(r) = max(R(r) - E(centre), 0)    with PreserveHighlights
     = R(r)                         otherwise
halo = InnerStrength H(inner) + OuterStrength H(outer)
P    = 1 - smoothstep(0.35, 1, max(c.r, c.g, c.b))   with protection, else 1
light = halo × Strength × P × a
output.rgb = min(a, p.rgb + light)
output.a   = a
```

Subtraction and clamping are component-wise. A constant patch cancels in its interior when protected. A black destination can receive light. Pure white gets none with protection enabled because its peak is one. The output never applies the source selection mask to the destination.

## Optional neutral edge protection

In Chromatic mode, multiply both the mask and each emission sample by a horizontal colour consistency factor. For premultiplied RGB `p`, let `S(p) = (max(p) - min(p)) / max(max(p), 0.001)`. With samples one texture pixel to either side, the factor is `smoothstep(0.65, 0.90, S(left + p + right) / max(S(p), 0.001))`.

Opposing coloured edges around a white stroke tend to cancel. An isolated coloured stroke on black retains its saturation. Only the emission weight changes. The base stays sharp and the destination can receive light. This is a heuristic for horizontal fringes. Real neighbouring colours can also cancel. Apply it at every lookup because fractional ring offsets can create emission even when the centre mask looks clean.

## Experimental Gaussian

Gaussian replaces only `R(r)` above. The one-dimensional weights are proportional to `exp(-0.5 × (i / sigma)²)` for integer offsets up to `ceil(r)` on each side, with `sigma = max(0.5, r / 2)`. Divide the weighted two-dimensional sum by the square of the one-dimensional weight sum. Both halos share one traversal. Each uses its own weights and the same highlight protection as Legacy.

This full-resolution, single-pass comparison fits the existing window capture. It avoids intermediate framebuffers but evaluates many more samples than separate horizontal and vertical passes would require. The active radius limit of six caps the square at 169 positions. Wider requests select Legacy. See [measured profiles and cost](performance.md#subtle-neon-reference).

## Why glyphs can look soft

The [headless test](performance.md) found two separated bands along the horizontal axis from a red point. The inner samples brighten pixels immediately beside a stroke. The outer ring can create displaced copies with little energy between them. Adjacent strokes overlap, filling counters and lowering local contrast even though the original texture stays sharp. Raising strength amplifies both bands and cannot fill a sampling gap.

Other hypotheses to test on the VM include partial emission from antialiased edges, different suppression across RGB channels and clipping during addition. Compare Original with the disabled effect first. If both look sharp, inspect Mask and Emission for unexpectedly broad strokes. Compare InnerHalo and OuterHalo for separated copies. Compare GlowOnly with Normal for clipping and loss of contrast.

## Colour and alpha

The [offscreen draw](https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/effect/offscreeneffect.cpp) uses `ColorDescription::sRGB` as source. In [KWin 6.8.4](https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/core/colorspace.cpp) that description uses BT.709 primaries and a gamma 2.2 transfer function. The shader selects, averages, adds and clamps in the sampled **encoded** values. Only then does it call `sourceEncodingToNitsInDestinationColorspace`, adjust saturation, apply modulation and call `nitsToDestinationEncoding`. All diagnostic views use this same final route.

An encoded sum differs from adding light in linear space. Test decoding once for filtering and addition while retaining palette matching in encoded RGB. Convert back consistently with [KWin's helpers](https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/opengl/colormanagement.glsl) and preserve premultiplication. Avoid decoding twice. Target SDR first.

## Next comparison

Try normalised separable Gaussian filtering at half resolution for the inner band and quarter resolution for the outer. Extract before shrinking so that thin coloured strokes survive selection. Check whether the inner band needs full resolution. Horizontal and vertical passes give explicit weights and smooth falloff but require extra writes. A tent or Kawase chain can share reductions and use fewer taps per stage, with possible directional patterns or shimmer. Mipmaps offer limited control over falloff. Compare equal-energy point profiles, moving text and measured frame cost before choosing. Keep the [capture constraint](architecture.md) separate from the filter experiment.
