# Native effect architecture

## Ownership and lifetime

[CMake](../CMakeLists.txt) builds a prefix-free `kwin_bloom.so` module. [The factory](../src/main.cpp) uses `KWIN_EFFECT_FACTORY_SUPPORTED` and [embedded metadata](../src/metadata.json). The factory macro supplies `Q_OBJECT`, so CMake recognises it explicitly and `main.moc` stays included. The filename supplies the plugin ID. The default is disabled.

[BloomEffect](../src/bloom.cpp) inherits `OffscreenEffect` and requests chain position 95. It connects window addition, closure and deletion before reading `kwinrc` and scanning the stacking order. A set tracks normal windows matching [WindowClasses](configuration.md). Each match gets one redirection, the same non-owning shader pointer and a damage connection. Removal disconnects and unredirects once, then requests a full repaint. Destruction clears windows before resetting the owned shader with an OpenGL context requested.

KWin's [offscreen implementation](https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/effect/offscreeneffect.cpp) owns each capture. It snaps expanded geometry to the output scale and allocates an ARGB8888 EGL swapchain for that size. Damage marks the capture dirty. A guarded draw renders the window into a transparent target and the final draw samples that texture with the custom shader. Bloom also requests full **window** repaint on damage to cover neighbouring light. A recursion guard prevents repeated requests inside the handler. No plugin-owned intermediate textures exist.

## Settings changes

KWin 6.8.4 exports [reconfigureEffect](https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/org.kde.kwin.Effects.xml). [EffectsHandler](https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/effect/effecthandler.cpp) finds the loaded name, reparses settings, requests a current context and calls `reconfigure(ReconfigureAll)`. Bloom checks context availability before changing state. It reparses the group, clamps controls and binds the shader to upload uniforms. It repaints retained matches, unredirects former matches and adds new ones. No file watcher runs.

A zero master gain or empty class list drops redirections and the shader. Enabling again creates a new program from [shaders.qrc](../shaders.qrc). [ShaderManager](https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/opengl/glshadermanager.cpp) returns null on failure. The effect then remains inactive. `isActive()` requires a shader and at least one tracked window.

Legacy and Gaussian share a shader and the same window capture. Reconfiguration changes uniforms, including the renderer switch. The development resource is `:/kwin_bloom/0.3/bloom.frag` to distinguish it from earlier mapped libraries. A warning reports missing control uniforms. This avoids reusing the old resource name but cannot force KWin to unload a mapped library.

## Constraint for a second pass

Checked against the Nix 6.8.4 development headers and the matching upstream tag. [OffscreenEffect](https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/effect/offscreeneffect.h) exposes shader assignment and an `apply` hook for paint data and quads. Neither provides the captured texture. Its slot is private. Binding extra textures in `apply` would still leave the input to the first blur pass unresolved.

Before committing to a replacement, prototype a separately owned capture using the effect draw chain, retaining the current path as fallback. Verify recursion prevention, scale, orientation, paint transforms, clipping, alpha and colour description with a pass-through shader first. Do not double-apply opacity or capture the desktop behind the window.

- With a current context, allocate each output via [GLTexture::allocate](https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/opengl/gltexture.h). Check the pointer. Construct [GLFramebuffer](https://invent.kde.org/plasma/kwin/-/blob/v6.8.4/src/opengl/glframebuffer.h) with the texture pointer and check `valid()`. The texture must outlive the framebuffer.
- Use distinct read and write textures. Pair `pushFramebuffer` and `popFramebuffer` on every exit, restore changed GL state and keep resources local to the appropriate context. On failure discard incomplete targets before falling back.
- Cache by window, device/context, pixel size and format. Invalidate on damage, scale or format changes and recreate only when needed. Release framebuffers before textures on resize, close, unload and context teardown. Measure live allocations and verify the failure path before enabling the experiment.

These are design constraints for [0.3](../ROADMAP.md). The running sparse path needs no custom capture.
