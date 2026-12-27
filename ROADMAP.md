# KWin Bloom roadmap

## 0.3 · Rendering quality

Keep Legacy as the default through evaluation. Preserve the green string glow in the source of [tests/bloom.el](tests/bloom.el) at [Subtle Neon](recommended.ini) strength 1.6. The developer judges readability and colour on the NixOS VM. Use the same fixture and [workloads](docs/performance.md) throughout.

### 1. Establish a comparison point

- [x] Reproduce and repair the 6.8.4 build, check metadata and resolve the factory AutoMoc warning.
- [x] Add stage views and reuse the shader and matching window captures for settings changes.
- [x] Test the compiled fragment shader against the original and measure a single-pixel response.
- [ ] On the VM, verify discovery, load/unload and [settings refresh](docs/development.md). Switch each view twice, change classes and restore them, then set strength to zero and back. Check for stale frames and errors.
- [x] Compare all seven VM views of the reference buffer and [record the edge response](docs/performance.md#nixos-vm-visual-baseline).
- [ ] Record font, display scale, confirmed settings and disabled/sparse timings. Check neutral glyph edges with greyscale versus subpixel antialiasing.

### 2. Protect readability and choose a filter

- [x] Record the developer's preset, test equal-peak RGB balance and preserve isolated green emission with edge protection.
- [x] Compare the sparse halo with a bounded single-pass Gaussian on LLVMpipe. Keep the latter experimental given its [cost](docs/performance.md#subtle-neon-reference).
- [ ] On a small VM window, test NeutralEdgeProtection independently in Mask, Emission and Normal. Reject loss of real syntax colours or interference with black receiving light. Compare green strings on the actual theme.

- [ ] Compare a separable Gaussian with a small tent or Kawase chain on the offscreen fixture first. Keep colour selection, composition and approximate total halo energy fixed. Compare axial and diagonal profiles, tiny glyphs and coloured edges. Check subpixel shifts before choosing downsampling.
- [ ] Require a continuous falloff on black after the first illuminated texel. At default spread, no zero gap followed by a second peak and no outward rise greater than one 8-bit code value. Check that the halo still reaches six pixels. Reject visible spokes, doubled glyphs and changes to alpha or protected uniform interiors.
- [ ] Separately compare encoded and linear-light addition at matched apparent strength. Count clipped channels and compare hue and stroke contrast with the developer. Change one variable per trial.

### 3. Evaluate a lower-cost multi-pass path

- [ ] Prove safe access to the window image beyond `OffscreenEffect::setShader` before adding buffers. Follow the [resource plan](docs/architecture.md). Start with a pass-through capture and compare it with Original at two scales, including translucent edges.
- [ ] Add one opt-in renderer only after the capture test passes. Preserve the sparse fallback on unsupported hardware or allocation failure. Reuse targets across paints and keep settings changes independent of compilation.
- [ ] On the VM, compare disabled, sparse and candidate CPU and frame times. Run 20 resize/close cycles, two simultaneous windows, scale changes and unload. Require no persistent GL errors, stale captures or growing live allocations at a fixed size.
- [ ] Keep the candidate opt-in until scrolling meets the display frame budget at p95 on the target and the developer prefers the glow on small text and solid fills. If either fails, keep the sparse default and record the limiting case.

## Later

0.4 focuses on interactive tuning after the rendering controls settle. Evaluate KCM versus standalone Qt, then named presets. Per-colour and application profiles (0.5) and further optimisation (0.6) follow visual validation. For 1.0 require a documented compatibility range, repeatable packaging, recovery instructions and stability results.
