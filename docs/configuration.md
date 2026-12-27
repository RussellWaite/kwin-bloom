# Configuration

[BloomEffect::reconfigure](../src/bloom.cpp) reads `[Effect-kwin_bloom]` in `~/.config/kwinrc`. Run `bash configure-bloom.sh` on the target only when you intend to write [recommended.ini](../recommended.ini). Keys absent from that file retain previous values, including palettes and DebugMode. Reconfigure the loaded effect after edits.

| Key | Default | Behaviour |
| --- | --- | --- |
| WindowClasses | emacs | Comma-separated list. Match a trimmed entry to a space-separated token in `windowClass()`, ignoring case. Only normal windows qualify. An empty list disables redirection. |
| Strength | 0.8 | 0–2, master multiplier. Zero disables the effect, including diagnostics. |
| Threshold | 0.1 | 0–0.95, lower edge of brightness selection. |
| Radius | 4 | 0.5–8 texture pixels. Only supplies the default for absent OuterRadius. |
| InnerRadius | 1.5 | 0.5–12 texture pixels. |
| OuterRadius | 1.5 × clamped Radius (normally 6) | 0.5–24 texture pixels. The recommended file sets 6 explicitly. |
| InnerStrength | 0.35 | 0–2, inner ring weight. Zero skips its eight neighbours. |
| OuterStrength | 0.65 | 0–2, outer ring weight. Zero skips its eight neighbours. |
| ColourMode | Chromatic | All, Chromatic, Include or Exclude. |
| ChromaThreshold | 0.05 | 0–0.9, lower edge of the Chromatic transition. |
| ColourTolerance | 0.08 | 0.001–1, Euclidean distance in normalised sampled RGB. |
| IncludedColours | empty | Comma-separated QColor values for Include. |
| ExcludedColours | empty | Comma-separated QColor values for Exclude. |
| PreserveHighlights | true | Subtracts centre emission per ring and reduces incoming light on bright destinations. |
| DebugMode | Normal | Selects the displayed stage below. |

Numeric controls are clamped. Mode names ignore surrounding whitespace and case. Unknown modes log a warning and use the corresponding default. No RenderingMode or Quality key is implemented.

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
