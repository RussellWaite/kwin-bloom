# KWin Bloom

KWin Bloom adds selective coloured glow to application windows on KDE Wayland. It started with graphical Emacs. Text, selections, cursors, images and solid backgrounds can all emit light. The default Chromatic mode keeps grey and white pixels from emitting while allowing colour to spread onto a dark background.

**Subtle Neon** is the recommended starting point for Emacs. The reference is the green string text in the colour list in [tests/bloom.el](tests/bloom.el), with a short, visible halo and readable white and grey text. The developer selected `Strength=1.6` on the NixOS VM. The default renderer remains Legacy.

The 0.3 development build adds optional protection for fringes on neutral text and a much more expensive Gaussian comparison. The developer verified the seven Legacy views on KWin 6.8.4. The new options have [headless test results](docs/performance.md) and still need VM evaluation.

## Install or update on NixOS

Run the following in the project directory on the VM as your KDE user. Save work before testing a native compositor plugin.

```sh
bash install.sh
```

This builds against your NixOS revision, updates the Bloom entry in your Nix profile, verifies the library and checks the running compositor. It preserves your settings and startup choice.

| Task | Command |
| --- | --- |
| First install with Subtle Neon and startup enabled | `bash install.sh --enable --preset` |
| Update and enable while keeping your tuning | `bash install.sh --enable` |
| Check the installed and loaded versions without building | `bash install.sh --status` |
| Build only | `bash install.sh --build-only` |

If the script reports an older library still mapped, log out and back in when ready, then run `bash install.sh --status`. The script never restarts KWin or ends your session. See the [deployment guide](docs/development.md#install-or-update-on-the-vm) for prerequisites, recovery and manual steps.

## Apply Subtle Neon

On the VM with Bloom loaded, save any custom settings first. These commands write [recommended.ini](recommended.ini) into the Bloom group, select Emacs and return to Normal view.

```sh
bash configure-bloom.sh
qdbus org.kde.KWin /Effects org.kde.kwin.Effects.reconfigureEffect kwin_bloom
```

The preset also works on the previous debug build, which ignores the new experimental keys. See [live comparisons](docs/configuration.md#live-comparisons) for switching the new controls independently.

## Inspect the glow

The default window class is `emacs`. Load [tests/bloom.el](tests/bloom.el) in Emacs with `M-x load-file` for a repeatable visual reference. On a loaded development build, inspect the emitted colours with

```sh
kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key DebugMode Emission
qdbus org.kde.KWin /Effects org.kde.kwin.Effects.reconfigureEffect kwin_bloom
```

Repeat with `Normal` to return to the composite. See [configuration](docs/configuration.md) for all seven views and colour controls. With the preset, `OuterStrength=0` reduces texture lookups from 17 to 9 per fragment.

## Project notes

- [Architecture](docs/architecture.md) covers window capture, shader lifetime and KWin APIs.
- [Rendering](docs/rendering.md) explains the maths and why the glow can look like blurred text.
- [Performance](docs/performance.md) records measurements and the desktop benchmark protocol.
- [Roadmap](ROADMAP.md) tracks the next experiments and acceptance criteria.
- [Changelog](CHANGELOG.md) separates released behaviour from current work.
- [Project specification](PROJECT.md) and [agent instructions](AGENTS.md) describe the goals and development workflow.
