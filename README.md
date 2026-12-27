# KWin Bloom

KWin Bloom adds selective coloured glow to application windows on KDE Wayland. It started with graphical Emacs. Text, selections, cursors, images and solid backgrounds can all emit light. The default Chromatic mode keeps grey and white pixels from emitting while allowing colour to spread onto a dark background.

**0.2.0 is the working baseline.** Development towards 0.3 adds inspection views and live settings refresh. Normal still uses the sparse dual-ring shader. The developer has run 0.2 on NixOS with KWin 6.8.4 and LLVMpipe. The development build has passed separate [build and headless pixel checks](docs/performance.md). In-session validation on the VM is pending.

## Build on NixOS

From the project root, use the running system's nixpkgs revision.

```sh
rev=$(nixos-version --json | jq -er .nixpkgsRevision)
nix build -L --no-write-lock-file --override-input nixpkgs "github:NixOS/nixpkgs/${rev:?}"
find -L result -name kwin_bloom.so
```

The plugin is disabled by default. Follow the [development guide](docs/development.md) for manual installation, upgrades, loading, debugging and rollback. A native effect runs inside KWin. Save work before desktop testing.

## Inspect the glow

The default window class is `emacs`. Load [tests/bloom.el](tests/bloom.el) in Emacs with `M-x load-file` for a repeatable visual reference. On a loaded development build, inspect the emitted colours with

```sh
kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key DebugMode Emission
qdbus org.kde.KWin /Effects org.kde.kwin.Effects.reconfigureEffect kwin_bloom
```

Repeat with `Normal` to return to the composite. See [configuration](docs/configuration.md) for all seven views and colour controls. On LLVMpipe, try a small window and set `OuterStrength=0` to reduce texture lookups from 17 to 9 per fragment.

## Project notes

- [Architecture](docs/architecture.md) covers window capture, shader lifetime and KWin APIs.
- [Rendering](docs/rendering.md) explains the maths and why the glow can look like blurred text.
- [Performance](docs/performance.md) records measurements and the desktop benchmark protocol.
- [Roadmap](ROADMAP.md) tracks the next experiments and acceptance criteria.
- [Changelog](CHANGELOG.md) separates released behaviour from current work.
- [Project specification](PROJECT.md) and [agent instructions](AGENTS.md) describe the goals and development workflow.
