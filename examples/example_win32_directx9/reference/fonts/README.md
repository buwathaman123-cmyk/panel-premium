# Reference fonts

Three TTFs vendored for reference and comparison. **None of them is loaded by the application** —
`RebuildFonts` still loads Poppins, PingFang, Museo Sans Cyrillic and the icon font, so nothing below
changes what is on screen.

| File | Upstream | Licence | Notes |
| --- | --- | --- | --- |
| `Cousine-Regular.ttf` | `google/fonts` `ofl/cousine/Cousine-Regular.ttf` (blob `e01ff6f0…`) | SIL OFL 1.1 | Static instance; monospace. Matches the name you listed exactly. |
| `Roboto-Variable.ttf` | `google/fonts` `ofl/roboto/Roboto[wdth,wght].ttf` (blob `5522a368…`) | SIL OFL 1.1 | Variable width/weight. There is no static `Roboto-Medium.ttf` in that repository, so this is the only Roboto obtainable there. |
| `Karla-Variable.ttf` | `google/fonts` `ofl/karla/Karla[wght].ttf` (blob `939d29ef…`) | SIL OFL 1.1 | Variable weight; same caveat. |

The matching `*-OFL.txt` files are included. The OFL requires that the licence travel with any
redistribution and that the fonts not be sold on their own; both files are retained here for that
reason. Sizes are 296 KB, 489 KB and 94 KB respectively.

## Two caveats that matter for rendering

- **Variable fonts render at their default instance.** Dear ImGui's bundled `stb_truetype` rasteriser
  has no per-face instance selection, so `Roboto-Variable.ttf` and `Karla-Variable.ttf` would draw at
  the default weight (400) — not "Medium" — and heading faces could not pick a heavier instance.
- **They duplicate coverage already loaded.** All three cover Latin, which Poppins already renders.
  Merging them adds no glyphs; swapping one in changes the entire menu's typography and metrics.

## Not included, and why

- `ProggyClean.ttf` — already embedded in `imgui_draw.cpp` (`proggy_clean_ttf_compressed_data_base85`,
  41 KB, MIT). `AddFontDefault` returns it; no file is needed.
- `ProggyTiny.ttf` — this ImGui version bundles only ProggyClean; ProggyTiny is not in `google/fonts`
  either (`ofl/proggytiny` and `ofl/proggy-tiny` both 404).
- `DroidSans.ttf` — not present in `google/fonts` under `ofl/droidsans`, `ofl/droid-sans`,
  `apache/droid-sans` or `apache/droidsans`. It would have to come from another source.

## If these should become selectable

That is a font-family setting, not a loader change: a persisted value, a choice in the UI, and
`RebuildFonts` building the chosen family instead of the hard-coded Poppins paths. It is a
layout-visible change across every card and popup, and none of it can be exercised in this sandbox
(no Windows runtime), so I would not fold it into an unattended edit. The alternative — merging one
of them as an optional face — produces no visible difference at all.
