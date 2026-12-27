# Performance and visual evidence

## Measurements so far

No compositor frame times or VM CPU measurements have been collected. The developer reports that 0.2 runs on LLVMpipe in a NixOS Wayland VM. The following separate checks ran under Arch WSL.

| Check | Result |
| --- | --- |
| Nix, revision `1fbe61b5b2777efca71359c92e61e1a638760997` | Imported source failed at `GLShader::isValid`. Corrected baseline and development plugin both built against KWin 6.8.4. |
| Surfaceless GLES 3.2, Mesa 25.2.4, LLVMpipe LLVM 20.1.8 | [Pixel tests](../tests/shader.cpp) passed with KWin v6.8.4 GLSL includes and an identity SDR output transform. |
| Normal against `82963fd` | Identical RGBA8 results on a 17 × 17 varying-alpha input in four selection modes with protection on and off. |
| Emacs 31.1 batch | [Reference buffer](../tests/bloom.el) loaded. Desktop appearance remains untested. |

For a full red point on opaque black, default settings, linear texture filtering and GlowOnly, the horizontal red values were as follows.

| Distance in texture pixels | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Added red, 8-bit | 0 | 4 | 4 | 0 | 0 | 0 | 13 | 0 |

This isolates the [gap between rings](rendering.md). It is a spatial measurement. The small test surface and synchronous readback are unsuitable for predicting compositor speed.

## Cost model

Normal and GlowOnly perform one centre lookup plus eight per enabled ring, up to 17 per fragment. A single halo view uses up to nine. Original, Mask and Emission need just the centre. Include and Exclude can add 16 distances per evaluated sample, up to 272 with both rings. These are source-level counts. Actual execution depends on compilation, filtering and hardware. Full-window damage can make a cursor update expensive even with a single ring.

## VM benchmark protocol

1. Record commit, nixpkgs revision, renderer, VM CPU allocation, output size, refresh rate, scale, application dimensions, font, theme, configuration and measurement tool. Keep those fixed across runs.
2. Compare effect unloaded, sparse Normal, sparse with OuterStrength zero and any candidate at similar apparent spread. Original still incurs capture costs. Use the same buffer and repeatable input sequence.
3. Warm up for 10 seconds, then sample 30 seconds three times per condition. Record KWin CPU usage and frame intervals from the same profiler. Report p50 and p95 in milliseconds and missed refreshes during motion. For idle record CPU and unexpected redraws.
4. Exercise idle, typing, continuous scrolling in a large buffer, full screen, resize, two matching windows and moving between displays where available. Separately track memory and GL errors across repeated close and unload cycles.
5. Save like-for-like crops and flag contrast loss, edge copies, flicker and colour shifts. Compare the measured p95 with `1000 / refresh_Hz`. Append actual results here with any missing metrics marked unavailable.
