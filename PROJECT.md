# KWin Bloom
## Project Specification and Development Handover

> **Development update** — The original handover below describes the 0.2 baseline. For current instructions use [development](docs/development.md), [configuration](docs/configuration.md) and the [roadmap](ROADMAP.md). The developer selected [Subtle Neon](recommended.ini) with Strength 1.6 after testing on the VM. Use [the recorded results](docs/performance.md) when evaluating the opt-in edge and Gaussian experiments.

**Current version:** 0.2.0  
**Next target:** 0.3.0  
**Project type:** Native KDE KWin compositor effect  
**Languages:** C++, GLSL, Nix  
**Development platform:** NixOS, KDE Plasma, Wayland

---

# 1. Project Vision

KWin Bloom is a native KWin compositor effect that introduces configurable, colour-preserving bloom and glow to individual application windows.

The original motivation was to achieve the attractive phosphor-like glow found in Cool Retro Term while using native graphical GNU Emacs, without running Emacs inside a terminal emulator or modifying Emacs itself.

The project has since evolved into a potentially general-purpose KDE desktop effect that can apply attractive, configurable neon-like glow to any selected application.

The primary objective is to make displayed elements appear to emit light while maintaining the sharpness, readability and original colours of the application.

This is not a CRT emulator.

## 1.1 Non-goals

The following features are explicitly outside the current project scope:

- CRT screen curvature.
- Scanlines.
- Simulated screen noise.
- Flickering.
- Phosphor persistence.
- Chromatic aberration.
- Monochrome colour conversion.
- Artificially limiting application colour palettes.
- Modifying Emacs source code.
- Replacing KWin.
- Requiring applications to use custom rendering backends.

The focus should remain on producing high-quality glow.

---

# 2. Development Environment

The project is currently developed and tested on the following system:

| Component | Version |
|---|---|
| Operating system | NixOS 26.11 |
| KDE Plasma | 6.8.4 |
| KWin | 6.8.4 |
| Session type | Wayland |
| GNU Emacs | 31.1 |
| Emacs rendering backend | X11 through XWayland |
| Cairo | 1.18.6 |
| Qt runtime | 6.12.1 |
| KDE Frameworks | 6.32.0 |
| OpenGL | OpenGL ES 3.2 |
| GLSL | GLSL ES 3.20 |
| Mesa | 26.3.2 |
| OpenGL renderer | LLVMpipe |
| LLVM | 21.1.8 |

Current system nixpkgs revision:

```text
1fbe61b5b2777efca71359c92e61e1a638760997
```

Current repository location:

```text
~/dev/cpp/kwin-bloom
```

Emacs window identification:

```text
WM_CLASS(STRING) = "emacs", "Emacs"
```

## 2.1 Important performance constraint

The current development system uses LLVMpipe software rendering rather than hardware-accelerated OpenGL.

Consequently:

- Shader performance is important.
- Excessive texture sampling should be avoided.
- Rendering resources should be reused wherever possible.
- Reduced-resolution intermediate textures should be investigated.
- Unnecessary full-window repaints should be avoided.
- Expensive rendering options should be configurable.
- A lightweight rendering fallback should remain available.

Do not assume GPU acceleration is available.

The effect should nevertheless be designed to take advantage of hardware acceleration when available on other systems.

---

# 3. Current Project Status

Version 0.2.0 has successfully:

- Compiled against KWin 6.8.4.
- Been packaged using Nix.
- Been installed into a Nix user profile.
- Been discovered by KWin.
- Been loaded and unloaded through D-Bus.
- Applied a visible bloom effect to graphical Emacs.
- Responded visibly to configuration changes.
- Executed its shaders under LLVMpipe.
- Supported selective colour emission.
- Supported separate inner and outer halo parameters.

The fundamental compositor integration is working.

The current challenge is visual quality.

The glow can still resemble slightly blurred text rather than convincing emitted light. The developer has experimented with configuration values but has not yet found an ideal visual balance.

The existing implementation should be treated as a functional baseline.

Avoid unnecessary architectural changes that jeopardise this working integration.

---

# 4. Existing Repository Structure

The current project structure is approximately:

```text
kwin-bloom/
├── CMakeLists.txt
├── flake.nix
├── package.nix
├── README.md
├── recommended.ini
├── configure-bloom.sh
├── shaders.qrc
├── shaders/
│   └── bloom.frag
└── src/
    ├── bloom.cpp
    ├── bloom.h
    ├── main.cpp
    └── metadata.json
```

Inspect the actual repository before making changes.

The repository contents take precedence over this document wherever implementation details differ.

---

# 5. Current Rendering Architecture

The current implementation uses KWin's native effect infrastructure, including its offscreen window rendering functionality.

The existing conceptual pipeline is:

```text
Original application window texture
                  |
                  v
           Colour selection
                  |
                  v
        Brightness extraction
                  |
          +-------+-------+
          |               |
          v               v
      Inner halo      Outer halo
          |               |
          +-------+-------+
                  |
                  v
       Composite with original
                  |
                  v
            Final window
```

Version 0.2 uses a relatively inexpensive single-pass, sparse sampling shader.

The inner and outer halos use independently configurable sampling radii and intensities.

This was selected primarily because of the software-rendered development environment.

## 5.1 Current limitations

The sparse sampling approach may introduce:

- Uneven glow distribution.
- Disconnected inner and outer halos.
- Visible sampling patterns at large radii.
- Excessive brightness around characters.
- Reduced apparent text sharpness.
- Limited control over halo falloff.
- Colour clipping or desaturation.
- Difficulty achieving smooth, natural-looking bloom.

These limitations should be investigated rather than assumed to be equally present in all configurations.

---

# 6. Existing Configuration

Configuration is stored in:

```text
~/.config/kwinrc
```

Configuration group:

```ini
[Effect-kwin_bloom]
```

Current recommended configuration:

```ini
[Effect-kwin_bloom]

WindowClasses=emacs

Radius=4.0
Strength=0.8
Threshold=0.1

InnerRadius=1.5
InnerStrength=0.35

OuterRadius=6.0
OuterStrength=0.65

ColourMode=Chromatic
ChromaThreshold=0.05
ColourTolerance=0.08

PreserveHighlights=true

IncludedColours=
ExcludedColours=
```

The `recommended.ini` file and configuration script currently provide the main mechanisms for experimenting with these values.

Inspect the source to establish the exact semantics of every setting.

## 6.1 Colour selection modes

The project currently supports four intended colour selection modes.

### All

All sufficiently bright pixels may emit glow.

### Chromatic

Only sufficiently non-neutral pixels emit glow.

Black, white and grey pixels should not independently emit light.

This is the preferred default for Emacs.

### Include

Only colours matching a configured inclusion list emit glow.

Example:

```ini
ColourMode=Include
IncludedColours=#FF5555,#50FA7B,#BD93F9
ColourTolerance=0.08
```

### Exclude

All otherwise eligible colours emit glow except those matching a configured exclusion list.

Example:

```ini
ColourMode=Exclude
ExcludedColours=#FFFFFF,#808080,#000000
ColourTolerance=0.08
```

Colour matching should support a tolerance rather than relying on exact RGB equality.

Antialiasing, colour management and interpolation may influence colour matching.

## 6.2 Foreground and background treatment

The effect operates on rendered pixels.

There should be no distinction between:

- Text foreground colours.
- Text background colours.
- Cursor colours.
- Selection backgrounds.
- Mode-line backgrounds.
- Application interface elements.
- Embedded images.

Any eligible pixel should be capable of emitting glow.

This is a fundamental project requirement.

---

# 7. Visual Design Principles

The most important objective is to distinguish between blurred content and emitted light.

## 7.1 Preserve the original image

The original application image should remain sharp.

Do not replace the original image with a blurred version.

The glow should be an additional contribution derived from eligible pixels.

Conceptually:

```text
Final image = Original image + Controlled illumination
```

The compositing operation should account for the actual working colour space and alpha representation.

## 7.2 Separate emission from illumination

There are two independent concepts:

**Emission:** Which source pixels generate light.

**Illumination:** How surrounding destination pixels receive that light.

For example, white text should be able to remain non-emissive while still receiving a subtle coloured halo from adjacent coloured text.

Similarly, black backgrounds should not emit light, but must be capable of receiving coloured illumination.

Do not apply the emission mask directly to the final composited output.

Doing so would prevent glow from extending into surrounding neutral pixels.

## 7.3 Protect readability

The glow must not make text unnecessarily difficult to read.

Particular attention should be given to:

- Small fonts.
- Antialiased glyph boundaries.
- Adjacent characters.
- Dense source code.
- Bright white text.
- Highly saturated syntax highlighting.
- Coloured backgrounds.
- Large solid-colour regions.

## 7.4 Preserve colour identity

Red elements should produce red glow.

Green elements should produce green glow.

Blue elements should produce blue glow.

Original syntax highlighting should remain recognisable.

Avoid indiscriminate whitening of highlights or excessive desaturation caused by colour clipping.

## 7.5 Background behaviour

Large coloured regions should be capable of emitting glow around their edges.

However, they should not necessarily become significantly brighter throughout their interiors.

Investigate methods for controlling self-illumination and preserving solid-colour regions.

---

# 8. Version 0.3 — Rendering Quality

The primary objective of version 0.3 is to improve the quality of the bloom rendering.

Do not prioritise unrelated features or graphical configuration interfaces ahead of rendering quality.

## 8.1 Proposed multi-pass rendering architecture

Investigate replacing or supplementing the existing sparse sampling shader with a multi-pass Gaussian bloom implementation.

Proposed pipeline:

```text
Original window texture
          |
          v
   Colour selection mask
          |
          v
   Brightness extraction
          |
          v
     Emission texture
          |
          +----------------------+
          |                      |
          v                      v
   Half resolution        Quarter resolution
          |                      |
   Horizontal blur        Horizontal blur
          |                      |
   Vertical blur          Vertical blur
          |                      |
          v                      v
      Inner halo             Outer halo
          |                      |
          +----------+-----------+
                     |
                     v
             Halo composition
                     |
                     v
        Composite with original image
                     |
                     v
                Final output
```

This is a proposed architecture, not a mandatory implementation.

Alternative techniques should be considered where they offer better visual quality or performance.

## 8.2 Gaussian blur

Investigate separable Gaussian blur.

Rather than performing a large two-dimensional convolution, use independent horizontal and vertical passes.

Consider:

- Precomputed Gaussian weights.
- Bilinear sampling optimisation.
- Reduced-resolution textures.
- Adjustable kernel sizes.
- Resource reuse.
- Appropriate edge sampling.
- Smooth falloff.
- Avoiding visible discontinuities between halos.

## 8.3 Alternative blur algorithms

Evaluate alternatives where appropriate:

- Dual Kawase blur.
- Kawase blur.
- Tent filtering.
- Mipmap-based bloom.
- Optimised separable Gaussian blur.
- Hybrid sampling approaches.

The choice should be based on visual quality, implementation complexity and measured performance.

Do not select an algorithm solely because it is popular.

## 8.4 Retain a lightweight fallback

The existing v0.2 rendering approach should remain available until the new implementation has demonstrated sufficient reliability and performance.

Potential configuration:

```ini
RenderingMode=Legacy
```

or:

```ini
RenderingMode=Gaussian
```

Additional rendering modes may be introduced later.

---

# 9. Colour Management

Investigate the colour-space assumptions of the existing shader and KWin's rendering pipeline.

Bloom generally benefits from physically meaningful light blending.

However, KWin may already perform colour transformations or use a particular working colour space.

Do not blindly apply sRGB-to-linear conversions without understanding the existing pipeline.

Investigate:

- Texture colour-space representation.
- Linear-light compositing.
- Transfer functions.
- KWin colour management.
- Premultiplied alpha.
- Highlight clipping.
- HDR compatibility where relevant.
- Colour matching space.
- Correct output encoding.

The initial target remains the current SDR development environment.

Future HDR compatibility should not unnecessarily complicate the initial implementation.

---

# 10. Proposed Glow Controls

Investigate adding the following controls.

These are design proposals, not requirements to implement all settings immediately.

```ini
[Effect-kwin_bloom]

RenderingMode=Gaussian
Quality=Medium

Strength=0.8
Threshold=0.1

InnerRadius=1.5
InnerStrength=0.35

OuterRadius=6.0
OuterStrength=0.65

GlowGamma=1.0
GlowSaturation=1.0

PreserveHighlights=true
ProtectNeutrals=false
ProtectShadows=false

BackgroundPreservation=0.5

DebugMode=Normal
```

## 10.1 Glow gamma

Provide control over halo falloff and the apparent distribution of light.

Define the mathematical meaning and useful range before exposing the setting.

## 10.2 Glow saturation

Allow emitted light to be made more or less saturated without altering the original application image unnecessarily.

## 10.3 Highlight protection

Avoid excessive illumination of pixels that are already bright.

Preserve the sharp visual cores of characters.

## 10.4 Neutral protection

Optionally reduce incoming glow on neutral destination pixels.

This should not be enabled by default if it prevents coloured glow from appearing on black backgrounds.

## 10.5 Background preservation

Investigate methods to prevent large solid-colour areas from becoming washed out.

The setting should preserve glow around their boundaries.

## 10.6 Parameter consistency

Review existing parameters for redundancy.

In particular, establish the intended relationship between:

- Radius.
- InnerRadius.
- OuterRadius.
- Strength.
- InnerStrength.
- OuterStrength.

Avoid introducing multiple controls that produce indistinguishable results.

Document the units, defaults, valid ranges and mathematical interpretation of every exposed parameter.

---

# 11. Debug Rendering Modes

Debug rendering modes are a high-priority development feature.

They should allow individual stages of the rendering pipeline to be inspected visually.

Proposed modes:

| Mode | Output |
|---|---|
| Normal | Final composited image |
| Original | Unmodified window texture |
| Mask | Pixels eligible to emit light |
| Emission | Colour and intensity of emitted light |
| InnerHalo | Inner halo only |
| OuterHalo | Outer halo only |
| GlowOnly | Combined halo contribution |

Potential configuration:

```ini
DebugMode=Emission
```

These modes should help determine whether visual issues originate from:

- Colour selection.
- Brightness extraction.
- Halo generation.
- Sampling.
- Colour management.
- Highlight protection.
- Final composition.

Debug modes may also be useful in a future graphical configuration utility.

---

# 12. Performance Strategy

Software rendering is an important project constraint.

Performance must be considered throughout development.

## 12.1 Resource management

Investigate:

- Reusing framebuffer objects.
- Reusing intermediate textures.
- Allocating resources only when required.
- Reallocating resources only when dimensions change.
- Releasing resources when windows close.
- Releasing resources when the effect unloads.
- Correct handling of OpenGL context lifetime.
- Avoiding repeated shader compilation.
- Avoiding unnecessary texture copies.
- Minimising CPU-to-GPU transfers.
- Correct damage-region handling.

## 12.2 Quality presets

Consider configurable quality presets.

| Quality | Intended use |
|---|---|
| Legacy | Existing lightweight implementation |
| Low | Software rendering and low-powered systems |
| Medium | Balanced rendering quality |
| High | Hardware-accelerated systems |
| Ultra | Optional experimental high-quality rendering |

Each preset should have a documented rendering cost and behaviour where practical.

## 12.3 Benchmark scenarios

Measure performance under representative workloads:

- Stationary Emacs window.
- Typing.
- Continuous scrolling.
- Large source code buffers.
- Full-screen Emacs.
- Resizing windows.
- Multiple affected windows.
- Moving windows between displays.
- Loading and unloading the effect.

Compare against the existing implementation and against the effect being disabled.

Do not claim a performance improvement without supporting measurements.

---

# 13. Live Configuration Reloading

The existing development workflow involves repeatedly modifying configuration files and reloading the effect.

This introduces unnecessary friction when tuning glow parameters.

Investigate using KWin's existing effect reconfiguration facilities to update the running effect without unloading the plugin.

Where possible:

- Update shader uniforms without recompilation.
- Reuse existing textures.
- Repaint affected windows immediately.
- Reallocate resources only when required.
- Avoid restarting KWin.
- Avoid restarting Emacs.
- Validate configuration inputs.

Prefer existing KWin and KDE mechanisms over introducing a custom D-Bus service unnecessarily.

If additional D-Bus functionality is required, keep the interface small and documented.

---

# 14. Version 0.4 — KWin Bloom Studio

Once rendering quality and live configuration are established, develop an interactive graphical configuration utility.

Working name:

**KWin Bloom Studio**

Potential implementation options include:

- Native KDE configuration module.
- Qt 6 standalone application.
- Qt Quick/QML application.

Investigate whether a native KWin effect configuration module would provide better desktop integration than a standalone application.

## 14.1 Proposed interface

The interface should provide:

- Effect enable/disable toggle.
- Application window matching.
- Master glow strength.
- Brightness threshold.
- Inner halo radius and intensity.
- Outer halo radius and intensity.
- Colour selection mode.
- Chroma threshold.
- Included colour picker list.
- Excluded colour picker list.
- Colour tolerance.
- Glow gamma.
- Glow saturation.
- Highlight protection.
- Background preservation.
- Quality preset selection.
- Debug rendering mode.
- Reset to defaults.

## 14.2 Presets

Support saving and restoring named configurations.

Possible initial presets:

- Subtle Neon.
- Balanced Neon.
- Strong Neon.
- Wide Ambient.
- Phosphor.
- Syntax Highlighting.
- Low Performance Cost.

Preset values should be developed through visual experimentation rather than arbitrary assumptions.

## 14.3 Interactive behaviour

Ideally, modifying a slider should visibly update the affected application windows.

Consider debouncing frequent changes to avoid unnecessary reconfiguration.

The developer should be able to experiment rapidly without repeatedly editing INI files.

---

# 15. Future Features

The following features may be investigated after the core rendering quality is satisfactory.

## 15.1 Per-colour properties

Allow individual colours or colour groups to have independent emission strengths.

For example:

```ini
RedStrength=0.8
GreenStrength=1.2
BlueStrength=1.0
```

Alternatively, a structured palette-based configuration may be more appropriate.

Independent per-colour glow radii could be investigated later, but may introduce additional rendering complexity.

## 15.2 Application-specific profiles

Allow different glow configurations for different applications.

Potential applications:

- Emacs.
- Konsole.
- Kate.
- Other graphical editors.
- Selected desktop utilities.

## 15.3 Improved window matching

Investigate matching against:

- X11 window class.
- Wayland application ID.
- Desktop file name.
- Window role.
- Explicit user-configured rules.

Preserve compatibility with existing Emacs window matching.

---

# 16. Known Build and Integration Issues

## 16.1 Missing Qt Widgets dependency

The initial version failed because `KWin::kwin` referenced `Qt6::Widgets` without the project explicitly loading that component.

The successful fix was to include Widgets:

```cmake
find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
```

Preserve this fix.

## 16.2 GLShader API compatibility

Version 0.2 initially failed to compile because it referenced:

```cpp
m_shader->isValid()
```

The installed KWin 6.8.4 GLShader API does not expose this member.

The successful fix was:

```cpp
if (!m_shader) {
```

Do not reintroduce unsupported API calls.

Inspect the current KWin headers before implementing new rendering functionality.

## 16.3 Metadata warning

KWin currently reports:

```text
The plugin explicitly states an 'Id' in the embedded
metadata. This value should be removed, the resulting
pluginId will not be affected by it.
```

Remove the redundant plugin ID from `src/metadata.json`, after confirming the metadata structure.

The plugin identity should remain:

```text
kwin_bloom
```

## 16.4 AutoMoc warning

Previous builds have reported an AutoMoc warning involving `main.cpp` and `main.moc`.

The plugin has nevertheless built and loaded successfully.

Investigate whether this can be resolved cleanly without breaking the KWin plugin factory.

## 16.5 Dependency consistency

Build against the exact nixpkgs revision used by the running system where possible.

KWin plugins depend on internal compositor APIs and may be sensitive to ABI differences.

---

# 17. Build and Deployment

## 17.1 Build

Current known working build command:

```bash
nix build --override-input nixpkgs \
    github:NixOS/nixpkgs/26.11
```

Preferred system-matched build:

```bash
nix build -L --override-input nixpkgs \
    "github:NixOS/nixpkgs/$(nixos-version --json | jq -r .nixpkgsRevision)"
```

Expected output:

```text
result/lib/qt-6/plugins/kwin/effects/plugins/kwin_bloom.so
```

## 17.2 Install

The effect can be installed into the user's Nix profile.

```bash
nix profile add ./result
```

Installed plugin location:

```text
~/.nix-profile/lib/qt-6/plugins/kwin/effects/plugins/kwin_bloom.so
```

This location is already included in the development system's Qt plugin search paths.

Remove or replace the previous profile entry before installing a conflicting version.

## 17.3 Discover

```bash
qdbus org.kde.KWin /KWin reconfigure
```

```bash
qdbus org.kde.KWin /Effects \
    org.kde.kwin.Effects.listOfEffects
```

## 17.4 Load

```bash
qdbus org.kde.KWin /Effects \
    org.kde.kwin.Effects.loadEffect kwin_bloom
```

## 17.5 Unload

```bash
qdbus org.kde.KWin /Effects \
    org.kde.kwin.Effects.unloadEffect kwin_bloom
```

## 17.6 Inspect loaded effects

```bash
qdbus org.kde.KWin /Effects \
    org.kde.kwin.Effects.loadedEffects
```

## 17.7 Inspect logs

```bash
journalctl --user -b --no-pager \
    | grep -Ei 'bloom|shader|glsl' \
    | tail -n 100
```

## 17.8 Native plugin upgrades

When replacing the native shared library, a complete logout and login may be necessary to ensure the previous library is no longer retained by KWin.

Do not automatically restart or terminate the user's active Wayland compositor.

---

# 18. Testing Requirements

Every significant change should be evaluated against the following requirements.

## 18.1 Functional

- Plugin compiles successfully.
- Plugin is discovered by KWin.
- Plugin loads successfully.
- Plugin unloads successfully.
- Only configured applications are affected.
- Configuration changes are applied.
- Colour selection modes behave correctly.
- Coloured background regions can emit glow.
- Neutral pixels can receive glow.
- Neutral pixels do not emit glow in Chromatic mode.
- Existing configuration remains compatible or is explicitly migrated.

## 18.2 Visual

- Original text remains sharp.
- Glow extends smoothly beyond character boundaries.
- Inner and outer halos blend naturally.
- No obvious sparse sampling patterns.
- Original colours remain recognisable.
- Solid coloured backgrounds are not excessively brightened.
- White text remains readable.
- Black backgrounds receive coloured illumination.
- No unexpected window transparency.
- No unintended changes to unaffected applications.

## 18.3 Stability

- No compositor crashes.
- No persistent OpenGL errors.
- No invalid framebuffer operations.
- No resource leaks during resizing.
- No resource leaks when windows close.
- Safe effect unloading.
- Graceful handling of shader compilation failures.
- Graceful handling of unavailable rendering capabilities.

## 18.4 Test fixture

Consider adding a small standalone test application or Emacs Lisp test buffer containing:

- Pure RGB primary colours.
- Secondary colours.
- Pastel colours.
- White text.
- Grey text.
- Black backgrounds.
- Coloured background rectangles.
- Thin lines.
- Small text.
- Large text.
- Antialiased shapes.
- Adjacent contrasting colours.
- Colour gradients.

This would provide a consistent visual reference during shader development.

---

# 19. Development Roadmap

| Version | Primary objective | Status |
|---|---|---|
| 0.1 | Native KWin integration | Working |
| 0.2 | Selective colour masking and dual halos | Working baseline |
| 0.3 | Improved bloom rendering and debugging | Next |
| 0.4 | Live graphical configuration | Planned |
| 0.5 | Per-colour properties and application profiles | Proposed |
| 0.6 | Performance and rendering optimisation | Proposed |
| 1.0 | Stable general-purpose KDE bloom effect | Long-term goal |

The roadmap is flexible.

Prioritise quality and maintainability over arbitrary version milestones.

---

# 20. Instructions for the Coding Agent

Act as a collaborative software engineering agent working within the existing repository.

The developer intends to participate actively in visual testing, configuration experimentation and design decisions.

## 20.1 Before implementation

1. Inspect the repository.
2. Inspect Git status and existing changes.
3. Understand the current implementation.
4. Inspect the installed KWin headers and relevant source code.
5. Identify the actual rendering pipeline.
6. Verify assumptions made in this document.
7. Establish the current build baseline.
8. Identify potential performance and stability risks.
9. Produce a concise implementation plan.

Do not regenerate the project from scratch.

## 20.2 Implementation principles

- Preserve working functionality.
- Prefer incremental changes.
- Avoid unrelated refactoring.
- Use actual KWin 6.8.4 APIs.
- Do not invent unavailable API methods.
- Keep Nix packaging functional.
- Preserve existing window matching.
- Preserve colour selection functionality.
- Keep shaders understandable and maintainable.
- Document non-obvious mathematical operations.
- Validate configuration values.
- Handle failures gracefully.
- Maintain a working fallback rendering mode.
- Update relevant documentation alongside code changes.

Use existing repository conventions where appropriate.

## 20.3 Testing principles

Run a build after significant changes.

Where runtime testing is possible and explicitly authorised, perform it.

Otherwise, provide precise instructions for the developer to test the changes.

Do not claim that a shader has executed successfully merely because its containing C++ project compiled.

Do not claim visual improvements without observation.

Do not automatically install experimental native plugins, restart KWin or terminate the active desktop session.

## 20.4 Git workflow

Preserve the working baseline.

Recommend creating a development branch for v0.3.

Keep changes logically separated into small reviewable units.

Do not discard existing uncommitted developer changes.

Do not create commits, tags or releases without the developer's authorisation or an agreed repository workflow.

## 20.5 Collaboration

When making significant architectural decisions, explain:

- What problem is being addressed.
- Why the proposed solution is appropriate.
- Alternatives considered.
- Expected visual impact.
- Expected performance impact.
- Compatibility implications.
- How the change can be tested.
- How the change can be reverted.

Distinguish verified facts from assumptions.

---

# 21. Initial Agent Assignment

Begin development of KWin Bloom v0.3.

The first assignment is to investigate the existing rendering implementation and establish the best incremental route towards higher-quality bloom.

Specifically:

1. Inspect the repository and establish a working build baseline.
2. Review the current fragment shader and C++ rendering integration.
3. Remove the redundant metadata ID warning.
4. Investigate the current colour-space and compositing behaviour.
5. Identify why the existing effect can appear blurry.
6. Introduce debug rendering modes where practical.
7. Investigate live configuration reloading.
8. Evaluate multi-pass Gaussian bloom and alternative blur algorithms.
9. Establish how intermediate textures and framebuffer objects can be safely managed using the actual KWin 6.8.4 APIs.
10. Propose an incremental rendering implementation with measurable acceptance criteria.
11. Preserve the existing renderer as a fallback.
12. Document findings and development decisions.

Do not attempt to implement the entire long-term roadmap in a single change.

The first major milestone should be a reliable, inspectable rendering pipeline that produces smooth, colour-preserving glow while retaining crisp original text.

---

# 22. Definition of Success

The project succeeds when a native graphical Emacs window can display ordinary text, syntax highlighting and coloured background elements with convincing selective neon-like glow, without sacrificing readability or requiring changes to Emacs.

The effect should feel like light is emitted by the displayed colours.

It should not feel like the application window has simply been blurred.

The implementation should remain configurable, maintainable, reasonably efficient and suitable for eventual use with other KDE applications.

**Glow, not blur.**
