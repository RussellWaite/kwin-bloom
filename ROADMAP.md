# KWin Bloom roadmap

## 0.3 · Rendering quality

Keep the 0.2 sparse renderer as the default through evaluation. The developer judges readability and colour on the NixOS VM. Use the [same fixture](tests/bloom.el) and [workloads](docs/performance.md) throughout.

### 1. Establish a comparison point

- [x] Reproduce and repair the 6.8.4 build, check metadata and resolve the factory AutoMoc warning.
- [x] Add stage views and reuse the shader and matching window captures for settings changes.
- [x] Test the compiled fragment shader against the original and measure a single-pixel response.
- [ ] On the VM, verify discovery, load/unload and [settings refresh](docs/development.md). Switch each view twice, change classes and restore them, then set strength to zero and back. Check for stale frames and errors.
- [ ] Capture identical crops of Original, Mask, Emission, both halos, GlowOnly and Normal. Record font, scale, settings and the disabled/sparse timings. Confirm that the reference application's text is sharp in Original.

### 2. Choose a filter with evidence

- [ ] Compare a separable Gaussian with a small tent or Kawase chain on the offscreen fixture first. Keep colour selection, composition and approximate total halo energy fixed. Compare axial and diagonal profiles, tiny glyphs and coloured edges. Check subpixel shifts before choosing downsampling.
- [ ] Require a continuous falloff on black after the first illuminated texel. At default spread, no zero gap followed by a second peak and no outward rise greater than one 8-bit code value. Check that the halo still reaches six pixels. Reject visible spokes, doubled glyphs and changes to alpha or protected uniform interiors.
- [ ] Separately compare encoded and linear-light addition at matched apparent strength. Count clipped channels and compare hue and stroke contrast with the developer. Change one variable per trial.

### 3. Integrate one opt-in path

- [ ] Prove safe access to the window image beyond `OffscreenEffect::setShader` before adding buffers. Follow the [resource plan](docs/architecture.md). Start with a pass-through capture and compare it with Original at two scales, including translucent edges.
- [ ] Add one opt-in renderer only after the capture test passes. Preserve the sparse fallback on unsupported hardware or allocation failure. Reuse targets across paints and keep settings changes independent of compilation.
- [ ] On the VM, compare disabled, sparse and candidate CPU and frame times. Run 20 resize/close cycles, two simultaneous windows, scale changes and unload. Require no persistent GL errors, stale captures or growing live allocations at a fixed size.
- [ ] Keep the candidate opt-in until scrolling meets the display frame budget at p95 on the target and the developer prefers the glow on small text and solid fills. If either fails, keep the sparse default and record the limiting case.

## Later

0.4 focuses on interactive tuning after the rendering controls settle. Evaluate KCM versus standalone Qt, then named presets. Per-colour and application profiles (0.5) and further optimisation (0.6) follow visual validation. For 1.0 require a documented compatibility range, repeatable packaging, recovery instructions and stability results.
