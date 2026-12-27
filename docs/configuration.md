# Configuration

[BloomEffect::reconfigure](../src/bloom.cpp) reads `[Effect-kwin_bloom]` in `~/.config/kwinrc`. [Subtle Neon](../recommended.ini) is an explicit preset. The table below lists the built-in defaults used when keys are absent. Running `bash configure-bloom.sh` writes only the preset keys, including WindowClasses and DebugMode. It leaves palettes and the legacy Radius fallback untouched. Reconfigure the loaded effect after edits.

## Subtle Neon

The reference uses Chromatic on Emacs with Strength 1.6, Threshold 0.12, ChromaThreshold 0.20 and ColourTolerance 0.08. The inner radius and weight are 1.5 and 0.35. The outer pair is 4.5 and 0.40. Highlight protection is on. Legacy, Normal and NeutralEdgeProtection=false reproduce the reference setup. Typing 4.0 into the master strength setting has the same effect as 2.0 because the reader clamps it.

## Live comparisons

In Bash or Zsh on the VM, define these helpers once per terminal. The second preserves the short `bloom Mask` command. Changes persist in kwinrc.

```sh
bloom_set() {
    kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key "$1" "$2" &&
        qdbus org.kde.KWin /Effects org.kde.kwin.Effects.reconfigureEffect kwin_bloom
}
bloom() { bloom_set DebugMode "$1"; }
```

1. Apply the [preset](../README.md#apply-subtle-neon). Open the reference buffer and then the actual source of `tests/bloom.el`. Keep the font, window and scroll position fixed.
2. Try `bloom Mask` and `bloom Emission` before and after `bloom_set NeutralEdgeProtection true`. Check white and grey lettering, then the green strings, purple text and alternating thin lines. Return with `bloom Normal`. Restore `bloom_set NeutralEdgeProtection false` before comparing filters.
3. For the optional Gaussian trial use a small window. On LLVMpipe even a 512 × 256 draw was [expensive](performance.md). Run `bloom_set RenderingMode Gaussian`, compare `bloom GlowOnly` and `bloom Normal`, and watch the parentheses and spaces inside letters. Restore `bloom_set RenderingMode Legacy`. Do not enable Gaussian at login before testing responsiveness.
4. For a full reset to the reference, reapply the preset. No native rebuild is needed between settings trials on the same binary.

## Settings

| Key | Default | Behaviour |
| --- | --- | --- |
| WindowClasses | emacs | Comma-separated list. Match a trimmed entry to a space-separated token in `windowClass()`, ignoring case. Only normal windows qualify. An empty list disables redirection. |
| Strength | 0.8 | 0–2, master multiplier. Zero disables the effect, including diagnostics. |
| Threshold | 0.1 | 0–0.95, lower edge of brightness selection. |
| Radius | 4 | 0.5–8 texture pixels. Only supplies the default for absent OuterRadius. |
| InnerRadius | 1.5 | 0.5–12 texture pixels. |
| OuterRadius | 1.5 × clamped Radius (normally 6) | 0.5–24 texture pixels. Subtle Neon sets 4.5 explicitly. |
| InnerStrength | 0.35 | 0–2, inner ring weight. Zero skips its eight neighbours. |
| OuterStrength | 0.65 | 0–2, outer ring weight. Zero skips its eight neighbours. |
| ColourMode | Chromatic | All, Chromatic, Include or Exclude. |
| ChromaThreshold | 0.05 | 0–0.9, lower edge of the Chromatic transition. |
| ColourTolerance | 0.08 | 0.001–1, Euclidean distance in normalised sampled RGB. |
| IncludedColours | empty | Comma-separated QColor values for Include. |
| ExcludedColours | empty | Comma-separated QColor values for Exclude. |
| PreserveHighlights | true | Subtracts centre emission per ring and reduces incoming light on bright destinations. |
| NeutralEdgeProtection | false | Chromatic only. Reduces emission where nearby pixels cancel a colour fringe. Can also dim real colours close to white or complementary neighbours. |
| RenderingMode | Legacy | Legacy samples sparse rings. Gaussian evaluates a dense kernel. If an enabled radius exceeds 6 texture pixels the entire draw falls back to Legacy and logs a warning. |
| DebugMode | Normal | Selects the displayed stage below. |

Numeric controls are clamped. Mode names ignore surrounding whitespace and case. Unknown modes log a warning and use the corresponding default. Both renderers support the same debug views.

## Selection

All modes multiply by `smoothstep(Threshold, min(Threshold + 0.15, 1), peak)` where peak is the largest straight RGB component. All adds no further restriction. Chromatic multiplies by `smoothstep(ChromaThreshold, ChromaThreshold + 0.08, peak - minimum)`. Neutral greys have zero chroma.

Include takes the strongest palette match. A match is full up to half the tolerance, falls smoothly to zero at the tolerance and stays zero beyond. Exclude takes one minus that strongest match. Empty Include emits nothing and empty Exclude behaves like All. The active palette uses the first 16 valid entries. Invalid colours are skipped with a warning. Palette alpha is ignored.

```ini
[Effect-kwin_bloom]
ColourMode=Include
IncludedColours=#FF5555,#50FA7B,#BD93F9
ColourTolerance=0.08
```

## Stage views

| DebugMode | Displayed value |
| --- | --- |
| Normal | Sharp base plus protected light, clamped to alpha |
| Original | Captured window before bloom, still subject to KWin output processing |
| Mask | Combined colour and brightness eligibility in greyscale, weighted by alpha |
| Emission | Premultiplied source RGB after both masks |
| InnerHalo / OuterHalo | Single weighted ring including optional centre subtraction and destination alpha, before master gain and destination brightness protection |
| GlowOnly | Combined light after master gain, protection and alpha, before adding the base |

Views preserve window alpha. Light shown in isolation can be brighter than the actual change where Normal clips. For one comparison, run the following on a loaded development build. Change `GlowOnly` to `Normal` and repeat to restore the final view.

```sh
kwriteconfig6 --file kwinrc --group Effect-kwin_bloom --key DebugMode GlowOnly
qdbus org.kde.KWin /Effects org.kde.kwin.Effects.reconfigureEffect kwin_bloom
```

See [rendering](rendering.md) for the equations and [development](development.md) for deployment and recovery.
