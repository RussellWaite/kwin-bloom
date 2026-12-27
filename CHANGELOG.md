# Changelog

## Unreleased · 0.3 development

- Added `bash install.sh` for NixOS user-profile installs and updates, with opt-in startup and preset changes, build-only mode and a check for stale KWin library mappings.

- Adopted Subtle Neon at Strength 1.6 in `recommended.ini`. Applying the preset restores Normal, Legacy and the reference colour selection. Built-in defaults stay compatible.
- Added optional Chromatic neutral edge protection and a bounded single-pass Gaussian comparison. Both are off in the reference preset. Added shader checks for neutral fringes, primary gains, green halo shape and an optional timing run.
- Separated the development shader resource path from earlier libraries. Documented VM capture, diagnosis of mapped libraries and live tuning.

### First 0.3 candidate

- Restored the null check for KWin 6.8.4 shader creation and taught CMake to detect the factory macro for AutoMoc. The checkout already omitted `KPlugin.Id`.
- Added six diagnostic views alongside Normal. Settings refresh now reuses the active program and keeps matching windows redirected.
- Added standalone GLES pixel checks, an Emacs visual reference and development notes. The sparse rendering algorithm and package version remain unchanged.

## 0.2.0

Selective All, Chromatic, Include and Exclude emission, independent inner and outer rings and optional highlight protection. The developer reports successful NixOS operation. The imported snapshot (`eb9dd76`) still carried the incompatible shader validity call fixed above.

## 0.1.0

Initial native KWin effect with per-window glow and Nix packaging. Historical entries follow the [project handover](PROJECT.md).
