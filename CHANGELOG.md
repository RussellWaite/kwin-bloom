# Changelog

## Unreleased · 0.3 development

- Restored the null check for KWin 6.8.4 shader creation and taught CMake to detect the factory macro for AutoMoc. The checkout already omitted `KPlugin.Id`.
- Added six diagnostic views alongside Normal. Settings refresh now reuses the active program and keeps matching windows redirected.
- Added standalone GLES pixel checks, an Emacs visual reference and development notes. The sparse rendering algorithm and package version remain unchanged.

## 0.2.0

Selective All, Chromatic, Include and Exclude emission, independent inner and outer rings and optional highlight protection. The developer reports successful NixOS operation. The imported snapshot (`82963fd`) still carried the incompatible shader validity call fixed above.

## 0.1.0

Initial native KWin effect with per-window glow and Nix packaging. Historical entries follow the [project handover](PROJECT.md).
