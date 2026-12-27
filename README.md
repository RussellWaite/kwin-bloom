# Window Bloom 0.2.0 (experimental)

Native KWin Wayland effect, based on the 0.1 plugin successfully run on KWin 6.8.4 under NixOS 26.11. No Emacs changes. The effect ID and plugin filename are unchanged. This revision adds two independently weighted sparse blur rings, highlight protection, and colour selection before blur. Both foreground and background pixels can emit glow; neutral pixels may receive a coloured halo even if they cannot emit one. Uniform coloured areas do not brighten internally with highlight protection enabled; their edges can emit a halo. Glow is confined to the window texture.

## Build and upgrade

Build against the same nixpkgs revision as the running KWin. The revision below is the one used for the successful 0.1 build in this session:

    nix build -L --override-input nixpkgs github:NixOS/nixpkgs/dd3cfcafd3168dacca0c76edcb40f60247041ade

If the system was updated, use its matching revision instead. The Qt Widgets CMake fix is included. Verify `find -L result -name '*.so'`.

Save work, unload the old effect and disable automatic loading during the upgrade:

    qdbus org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect kwin_bloom
    kwriteconfig6 --file kwinrc --group Plugins --key kwin_bloomEnabled false
    nix profile list

Remove the old entry using the Name shown by `nix profile list` (do not remove unrelated packages). For example if it is named result:

    nix profile remove result
    nix profile add ./result

Use the new build directory for the second command. Verify the installed file with:

    readlink -f ~/.nix-profile/lib/qt-6/plugins/kwin/effects/plugins/kwin_bloom.so

It should point into a kwin-bloom-0.2.0 store output. Keep the previous source/build or profile generation for rollback. Log out and back in to ensure KWin cannot reuse the already mapped old native library. Do not restart kwin_wayland in place.

## Configure and enable

    ./configure-bloom.sh

This changes only the bloom keys in recommended.ini, not unrelated KWin settings. It is optional; defaults are nearly identical (an existing Radius key affects the fallback OuterRadius). Then:

    qdbus org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect kwin_bloom
    qdbus org.kde.KWin /Effects org.kde.kwin.Effects.loadedEffects

The effect remains disabled by default on startup unless enabled in Desktop Effects or through the Plugins group. Save work before testing.

## Colour selection

Set values in ~/.config/kwinrc under [Effect-kwin_bloom], or use kwriteconfig6. The default mode Chromatic rejects neutral colours using max(R,G,B)-min(R,G,B), with a soft transition of 0.08 above ChromaThreshold. All modes also obey the brightness threshold (maximum RGB channel, not perceptual luminance).

- All: all sufficiently bright pixels emit.
- Chromatic: only sufficiently chromatic pixels emit; greys, white and black do not.
- Include: only colours near IncludedColours emit. An empty list emits nothing.
- Exclude: all colours except those near ExcludedColours emit. An empty list excludes nothing.

Example commands (quote hex lists):

    kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key ColourMode Include
    kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key IncludedColours '#FF5555,#50FA7B,#BD93F9,#FFB86C'

    kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key ColourMode Exclude
    kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key ExcludedColours '#FFFFFF,#808080,#000000'

Lists are limited to 16 valid colours; matching uses RGB distance in the sampled texture encoding, not a perceptual metric. Exact theme hex matching assumes ordinary SDR RGB texture values; antialiasing, colour management, and opacity can change sampled values. Increase ColourTolerance if needed. Excluding just three neutral colours does not exclude every shade of grey; use Chromatic for that.

## Parameters

| Key | Default | Range / meaning |
|---|---|---|
| WindowClasses | emacs | Comma-separated WM_CLASS tokens |
| Radius | 4 | Legacy outer radius fallback, multiplied by 1.5 |
| Strength | 0.8 | 0-2, global gain |
| Threshold | 0.1 | 0-0.95, soft brightness cutoff |
| InnerRadius | 1.5 | 0.5-12 texture pixels |
| OuterRadius | 6 | 0.5-24 texture pixels |
| InnerStrength | 0.35 | 0-2, zero skips ring |
| OuterStrength | 0.65 | 0-2, zero skips ring |
| ColourMode | Chromatic | All / Chromatic / Include / Exclude |
| ChromaThreshold | 0.05 | 0-0.9 |
| ColourTolerance | 0.08 | 0.001-1, RGB distance |
| PreserveHighlights | true | Suppress self-emission and protect bright cores |

After editing settings, unload and reload the effect, or use reconfigureEffect if available. No new plugin installation is required for settings changes.

## Performance and recovery

Two sparse eight-neighbour rings share one centre sample (17 texture samples total); this is not a full Gaussian or multipass bloom. Wide rings can produce discrete halos. On llvmpipe try a small window; set OuterStrength=0 for a nine-sample mode. Explicit palettes require additional per-sample comparisons. Full window damage is still repainted, as in 0.1.

    qdbus org.kde.KWin /Effects org.kde.kwin.Effects.unloadEffect kwin_bloom
    journalctl --user -b --no-pager | grep -Ei 'bloom|shader|glsl' | tail -n 60

If Plasma becomes unusable, use Ctrl+Alt+F3, log in, disable kwin_bloomEnabled in the Plugins group via kwriteconfig6, then log out/reboot. To roll back the profile use `nix profile history` and `nix profile rollback --to GENERATION` (this also rolls back other changes to that profile). Log out/in after switching native binaries.

## Verification status

0.2 source has been reviewed against the original 0.1 project. It has not been compiled or run against KWin in this environment. Runtime shader validity, exact palette matching and performance remain to be verified on the target system. The original KWin colour management and window matching paths are retained.


## Rebuild over the same build with

These are instructions for the user, follow these on the target machine to reload and reconfigure the utility.

```sh
nix build --override-input nixpkgs "github:NixOS/nixpkgs/$(nixos-version --json | jq -r .nixpkgsRevision)"
```

unload previous version
```sh
qdbus org.kde.KWin /Effects \
    org.kde.kwin.Effects.unloadEffect kwin_bloom
```

check installed packages
```sh
nix profile list
```

should give something like
Name:               kwin-bloom
Store paths:        /nix/store/ms9r3lz6i6w2sjv4sxr3jqlhbxrdk8cg-kwin-bloom-0.1.0

so it shows us the version, you can see above version is 0.1.0 but I have a 0.2.0, so we need to remove the old one...

```sh
nix profile remove kwin-bloom
nix profile add ./kwin-bloom

```
the second is run from just outside of the project's directory. I guess you could do it from within and change the path to be `.`


Then we need to config and then enable, so we can use the script:

```sh
./configure-bloom.sh
```

or do it setting by setting

```sh
kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key ColourMode Chromatic
kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key ChromaThreshold 0.05
kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key InnerRadius 1.5
kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key InnerStrength 0.35
kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key OuterRadius 6.0
kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key OuterStrength 0.65
kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key PreserveHighlights true
```

then enable...

```sh
qdbus org.kde.KWin /Effects org.kde.kwin.Effects.loadEffect kwin_bloom
```