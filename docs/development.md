# Development and verification

## Build only

The flake targets `x86_64-linux`. Use the revision of the KWin host for ABI compatibility. On the NixOS VM, from the repository root with flakes and jq available, run

```sh
rev=$(nixos-version --json | jq -er .nixpkgsRevision)
nix build -L --no-write-lock-file --override-input nixpkgs "github:NixOS/nixpkgs/${rev:?}"
find -L result -name kwin_bloom.so
```

On a separate Linux builder such as WSL, supply the target revision directly. The [handover](../PROJECT.md) revision used for verification was

```sh
nix build -L --no-link --print-out-paths --no-write-lock-file \
  --override-input nixpkgs github:NixOS/nixpkgs/1fbe61b5b2777efca71359c92e61e1a638760997
```

The second command only prints a store path. Expect `lib/qt-6/plugins/kwin/effects/plugins/kwin_bloom.so` under the output. A build populates the Nix store and leaves the user profile unchanged. Git-backed flakes omit untracked sources. The standalone tests below run directly from the working tree.

CMake requires C++23, ECM, Qt 6 Core/Gui/Widgets, KF6 CoreAddons/Config and KWin 6.8.4. [package.nix](../package.nix) supplies the build dependencies. Inspect the matching `include/kwin/effect` and `include/kwin/opengl` headers for native changes. The [KWin tag](https://invent.kde.org/plasma/kwin/-/tree/v6.8.4/src) provides implementation details. See [architecture](architecture.md) for the shader and factory compatibility fixes.

## Headless shader checks

Use a Linux C++20 compiler, EGL and GLES 3 development libraries, Mesa software rendering and a KWin 6.8.4 source checkout. Point `KWIN_SRC` to its `src` directory. The test expands the two GLSL includes and uses KWin's GLES 3 preamble with a simple full-screen vertex shader and fixed SDR uniforms.

```sh
KWIN_SRC=/path/to/kwin-6.8.4/src
work=$(mktemp -d)
git show eb9dd76:shaders/bloom.frag > "$work/baseline.frag"
g++ -std=c++20 -Wall -Wextra -O2 tests/shader.cpp -o "$work/shader-test" -lEGL -lGLESv2
EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 \
  "$work/shader-test" "$KWIN_SRC/opengl" "$work/baseline.frag"
```

Omit the last argument to skip historical comparisons. Expect `Shader checks passed`. This exercises fragment compilation, linking and rendered pixels independent of KWin. It cannot verify the plugin factory, D-Bus, repaint behaviour or appearance of real text.

Prefix the test command with `BLOOM_BENCH=1` to time 512 × 256 draws. See [performance.md](performance.md) for the workload and limitations.

## Install or update on the VM

Run [install.sh](../install.sh) from the checkout as the logged-in desktop user, without sudo. This targets the standalone Bloom package in the default Nix user profile at `~/.nix-profile`. For declarative installations use the owning NixOS or Home Manager configuration instead.

```sh
bash install.sh
```

- Use `--enable` to set `kwin_bloomEnabled=true` and request live loading if safe. The normal update keeps the startup choice. If the effect was already running from an older library, the new build takes effect on a fresh login.
- Use `--preset` only to write the [Subtle Neon keys](../recommended.ini), including Emacs matching, Normal view and Legacy. Omit it to keep your custom settings. Combine both switches for a new setup.
- Use `--build-only` for the host-matched build and `result` link. Use `--status` separately to compare the installed path with KWin's mappings without building or changing settings. A successful status requires the matching plugin to be loaded. A matching Emacs window need not be open.

The script requires Bash, a flake-enabled Nix with `nix profile add` and JSON profile listing, `nixos-version` and jq. KDE writes require `kwriteconfig6`. The session check uses `qdbus` or `qdbus6` and read access to the compositor's process maps. A successful installation can report disk-only verification when the session is unavailable or still maps an old build. Check status from KDE after logging in. A change to ordinary shader controls only needs [live reconfiguration](configuration.md#live-comparisons).

The installer checks the output before modifying the profile. It finds the previous provider of `kwin_bloom.so` by store path and refuses ambiguous or shared packages. Re-running with the same output skips profile changes. An upgrade adds the new output at a different priority, then removes only the old store path. If removal fails it attempts to undo the add. Avoid concurrent profile edits. If interrupted between steps, inspect `nix profile list` and the printed paths before removing a duplicate. Keep the previous store path for rollback.

Run `bash tests/install.sh` on Linux with Nix and jq to test the workflow. This uses a disposable profile, small stand-in packages, and simulated NixOS and KDE commands. It does not load a plugin.

### Manual deployment on the VM

Use this alternative for manual recovery or testing. Save work and note the current profile generation, plugin store path and settings. Build on the target first using the command that creates `result`. Skip unloading for a first install.

```sh
nix profile history
nix profile list
qdbus org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect kwin_bloom
kwriteconfig6 --file kwinrc --group Plugins --key kwin_bloomEnabled false
```

For an upgrade remove only the previously identified Bloom entry with `nix profile remove NAME`, replacing NAME with its exact profile name. Then run

```sh
nix profile add ./result
readlink -f ~/.nix-profile/lib/qt-6/plugins/kwin/effects/plugins/kwin_bloom.so
```

Confirm the resolved path matches the new result. The development build still reports 0.2.0. KWin can retain a mapped native library after unload. If replacing a binary, plan a normal logout and login when convenient. Never restart the running Wayland compositor in place.

## Discovery and visual checks

```sh
qdbus org.kde.KWin /KWin reconfigure
qdbus org.kde.KWin /Effects org.kde.kwin.Effects.listOfEffects
qdbus org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect kwin_bloom
qdbus org.kde.KWin /Effects org.kde.kwin.Effects.loadedEffects
```

1. Confirm `kwin_bloom` is listed and loaded. In graphical Emacs use `M-x load-file` on [tests/bloom.el](../tests/bloom.el). Keep another, unmatched application visible.
2. Follow [configuration.md](configuration.md) to switch stages on the loaded effect. Compare the same crop at the same zoom. In Chromatic inspect the white and grey rows in Mask, the coloured blocks in Emission and the black gaps in GlowOnly. Watch thin stems, letter counters and adjacent colours in Normal.
3. Try All, Include and Exclude. Check empty palettes, a near match, a disabled ring and highlight protection. Change WindowClasses to a non-match and back. Try Strength zero, then restore the previous gain. Check that each change appears immediately and that other applications stay unchanged.
4. Resize, scroll, close and reopen matched windows. Restore Normal and the previous settings. Unload and reload to check stability. Record [observations and timings](performance.md).

## When settings appear to have no effect

Check the stored value, loaded effect and mapped library in the user's graphical session. On NixOS, wrapped process names can defeat `pgrep -x kwin_wayland`. Ask the session bus for its owner.

```sh
kreadconfig6 --file kwinrc --group Effect-kwin_bloom --key DebugMode
qdbus org.kde.KWin /Effects org.kde.kwin.Effects.isEffectLoaded kwin_bloom
qdbus org.kde.KWin /Effects org.kde.kwin.Effects.activeEffects
readlink -f ~/.nix-profile/lib/qt-6/plugins/kwin/effects/plugins/kwin_bloom.so
pid=$(qdbus org.freedesktop.DBus /org/freedesktop/DBus org.freedesktop.DBus.GetConnectionUnixProcessID org.kde.KWin)
if [ -n "$pid" ]; then
    awk '/kwin_bloom[.]so/ {print $6}' "/proc/$pid/maps" | sort -u
fi
```

During the VM upgrade, one KWin process mapped a 0.1 library and two different 0.2 store outputs. The profile pointed to the new binary. All seven views worked after a reboot. Multiple mappings alone cannot identify which shader ran or establish the cause. When upgrading, allow for a clean session between binaries. Ordinary setting changes use [reconfigureEffect](configuration.md#live-comparisons).

For visual checks capture the VM display from the host. In the reported session, KDE window captures omitted the shader. Match the zoom, font and scroll position. Include the green strings in the source of `tests/bloom.el` as well as the rendered reference buffer.

## Logs and recovery

```sh
journalctl --user -b --no-pager | grep -Ei 'bloom|shader|glsl|framebuffer' | tail -100
qdbus org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect kwin_bloom
```

If needed, use a text console to disable automatic loading with the `kwriteconfig6` command above. Restore the known-good store output in the profile and log in again when safe. A whole-profile rollback can also revert unrelated packages.
