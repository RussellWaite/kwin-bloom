# Working on KWin Bloom

Read [PROJECT.md](PROJECT.md) for intent, [ROADMAP.md](ROADMAP.md) for the next experiment and the relevant [technical notes](docs/architecture.md). Check `git status` and inspect the current sources first. The checkout and matching KWin headers settle implementation questions. Preserve local changes. Keep each change reviewable. Prefer a `codex/` development branch for 0.3 and leave commits, tags and releases to the developer unless authorised.

## Protect the desktop

- The target is the developer's separate NixOS Wayland VM. Windows and WSL are development environments. A successful WSL build or surfaceless test says nothing about plugin discovery on the VM.
- Build against the target nixpkgs revision using [development.md](docs/development.md). Do not install experimental binaries, change the user's profile or desktop settings, or load/unload effects automatically. Runtime desktop testing requires explicit authorisation. Never restart the active Wayland compositor or end the session.
- Keep `kwin_bloom`, the CMake plugin destination, Qt Widgets dependency, factory and `main.moc`. Do not add `KPlugin.Id`. Check KWin's actual headers before using internal APIs. KWin 6.8.4 shader generation reports failure with a null pointer.

## Rendering changes

- Preserve the original sharp window, case-insensitive class matching, all four selection modes and support for foreground and background emission. Mask emitters only. Keep neutral destinations eligible to receive light and preserve premultiplied alpha.
- Keep the sparse path available while evaluating alternatives. Verify transfer functions before changing the colour pipeline. Document new maths, units, defaults, clamps and migration. Synchronise debug indices in C++ and GLSL.
- Treat LLVMpipe as a primary target. Reuse resources, bound work on damage and release GL objects with a current context. Explain additional passes, memory, fallback and rollback before changing the architecture.
- Use [Subtle Neon](recommended.ini) at Strength 1.6 as the visual reference. Preserve the glow of the green strings in the source of `tests/bloom.el` while reducing emission from neutral text. Evaluate the rendered buffer and real source separately. Use host-side VM captures when window captures omit the shader.
- Keep experimental controls opt-in. Compare one change at a time with Legacy and record the exact settings. For native upgrades check the mapped library as described in [development.md](docs/development.md). A matching package version alone is inconclusive.
- Build after significant edits. For shaders run the headless checks and compare against a known baseline. Record build, shader execution, desktop behaviour, visual feedback and timing as separate evidence. Update the relevant docs, roadmap and changelog. Leave unmeasured results explicitly open.
