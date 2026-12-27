# Performance and visual evidence

## Measurements so far

No compositor frame times or VM CPU measurements have been collected. The developer reports that 0.2 runs on LLVMpipe in a NixOS Wayland VM. The following separate checks ran under Arch WSL.

| Check | Result |
| --- | --- |
| Nix, revision `1fbe61b5b2777efca71359c92e61e1a638760997` | Imported source failed at `GLShader::isValid`. Corrected baseline and development plugin both built against KWin 6.8.4. |
| Surfaceless GLES 3.2, Mesa 25.2.4, LLVMpipe LLVM 20.1.8 | [Pixel tests](../tests/shader.cpp) passed with KWin v6.8.4 GLSL includes and an identity SDR output transform. |
| Legacy Normal against `eb9dd76` | Identical RGBA8 results on a 17 × 17 varying-alpha input in four selection modes with highlight protection on and off. |
| Emacs 31.1 batch | [Reference buffer](../tests/bloom.el) loaded. |

For a full red point on opaque black, default settings, linear texture filtering and GlowOnly, the horizontal red values were as follows.

| Distance in texture pixels | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Added red, 8-bit | 0 | 4 | 4 | 0 | 0 | 0 | 13 | 0 |

This isolates the [gap between rings](rendering.md). It is a spatial measurement. The small test surface and synchronous readback are unsuitable for predicting compositor speed.

## NixOS VM visual baseline

After reboot the developer captured all seven distinct views of the Emacs fixture through Remote Desktop. The KDE window captures tried in this session omitted the effect. Use the same VM view for comparisons. These 1271 × 961 PNGs include the remote display path, so the numbers describe displayed pixels. The last reported settings were Chromatic, threshold 0.02, chroma threshold 0.05, strength 1.8, radii 2.5 and 8, weights 0.35 and 0.65, with highlight protection on.

Median red channel (8-bit) across rows 127–135 at the left of the red swatch. Columns run outward from x=956 through x=948, starting at the first nearly black pixel in Original. Coordinates are zero-based from the top left.

| View | 956 | 955 | 954 | 953 | 952 | 951 | 950 | 949 | 948 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Original | 1 | 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| InnerHalo | 23 | 15 | 3 | 1 | 0 | 0 | 0 | 0 | 0 |
| OuterHalo | 48 | 49 | 50 | 47 | 42 | 31 | 12 | 8 | 0 |
| GlowOnly | 134 | 119 | 93 | 87 | 78 | 59 | 29 | 18 | 0 |

OuterHalo has a broad plateau at a straight edge. Around the parentheses and large Aa glyphs it produces displaced outlines that remain visible in Normal. Original retains distinct strokes. The solid purple interior stays dark in GlowOnly while its edges light up. This edge test complements the isolated point test above.

The white and grey swatch interiors are black in Mask and Emission. Some nominally white text still emits along its edges. Coloured edge samples in Original are consistent with subpixel antialiasing, but the captures cannot establish the cause. Compare greyscale and subpixel text rendering separately from changing the halo filter.

## Subtle Neon reference

The first VM captures used wide radii and the developer found the result too blurry. The second trial narrowed the radii to 1.5 and 4.5, raised the chroma threshold to 0.20 and the brightness threshold to 0.12, and reduced the outer weight to 0.40. The green strings in the colour list in `tests/bloom.el` were close to the desired appearance. Some neutral letter edges remained visible in Mask and Emission. After separate gain trials the developer preferred 1.6. Treat that as the [reference preset](../recommended.ini). The screenshots predate that final gain choice.

### Headless comparison on Arch WSL

With the preset, a single `#50FA7B` pixel on opaque black gave these 8-bit green values along one axis in GlowOnly. NeutralEdgeProtection on and off produced identical profiles for this isolated source.

| Offset | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Legacy | 0 | 7 | 7 | 0 | 8 | 8 | 0 | 0 |
| Gaussian | 0 | 21 | 5 | 2 | 1 | 0 | 0 | 0 |

The Gaussian profile decreases continuously after the first lit texel but concentrates more energy close to the source. The comparison holds controls constant. It does not establish equal perceived brightness. The tests also check symmetry and falloff on both axes and diagonals. Pure red, green and blue point sources gave identical footprints after swapping channels. This rules out different numeric gains in that fixture. Perceived brightness in the real theme still needs visual comparison.

The optional edge test removed a synthetic pair of opposing RGB fringes around a white stroke in Mask, Emission and GlowOnly. Real font rendering, mixed-colour neighbours and the dark theme background still need VM testing.

One run of [the timing test](development.md#headless-shader-checks) used the same WSL LLVMpipe environment as above. These are median milliseconds for 11 synchronised 512 × 256 draws after three warm-ups, using a synthetic green pattern on black. The timer excludes uploads and readback.

| Fragment shader | Median ms |
| --- | ---: |
| 0.2 reference | 2.08 |
| Legacy | 2.18 |
| Legacy with edge protection | 4.76 |
| Gaussian | 29.42 |
| Gaussian with edge protection | 31.23 |

Keep Legacy as the default. The dense Gaussian provides a visual comparison at high cost even on a small surface. These draw timings omit KWin capture, damage and presentation. No VM frame-rate claim follows from them.

## Cost model

Legacy Normal and GlowOnly perform one centre lookup plus eight per enabled ring, up to 17 per fragment. A single halo view uses up to nine. In Chromatic mode edge protection adds two horizontal neighbours per sample. Gaussian shares a square of emission samples between both halos, 11 × 11 for the preset and up to 13 × 13, reusing horizontal neighbours within a row. Include and Exclude can add 16 distances per evaluated sample. These are source-level counts. Actual execution depends on compilation, filtering and hardware. Full-window damage can make a cursor update expensive even with a single ring.

## VM benchmark protocol

1. Record commit, nixpkgs revision, renderer, VM CPU allocation, output size, refresh rate, scale, application dimensions, font, theme, configuration and measurement tool. Keep those fixed across runs.
2. Compare effect unloaded, sparse Normal, sparse with OuterStrength zero and any candidate at similar apparent spread. Original still incurs capture costs. Use the same buffer and repeatable input sequence.
3. Warm up for 10 seconds, then sample 30 seconds three times per condition. Record KWin CPU usage and frame intervals from the same profiler. Report p50 and p95 in milliseconds and missed refreshes during motion. For idle record CPU and unexpected redraws.
4. Exercise idle, typing, continuous scrolling in a large buffer, full screen, resize, two matching windows and moving between displays where available. Separately track memory and GL errors across repeated close and unload cycles.
5. Save like-for-like crops and flag contrast loss, edge copies, flicker and colour shifts. Compare the measured p95 with `1000 / refresh_Hz`. Append actual results here with any missing metrics marked unavailable.
