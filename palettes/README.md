# Palettes

The system color tables that png2rez maps colors to. Each file has one
color per line, as six lowercase hexadecimal digits `rrggbb`. The line
number (from 0) is the color's index in the table, which is the value
stored in the icon's pixels, so **the order matters**. The build compiles
these files into png2rez (see `src/palettes.cpp.in`).

| File | Table | Source |
|---|---|---|
| `mac-16-colors.hex` | `clut` 4, the default 16-color table (`ics4`, `icl4`) | [Macintosh Default 16 Color](https://lospec.com/palette-list/macintosh-default-16-color) on Lospec, unchanged (line endings converted to LF) |
| `mac-256-colors.hex` | `clut` 8, the default 256-color table (`ics8`, `icl8`) | [Macintosh 8-bit System Palette](https://lospec.com/palette-list/macintosh-8-bit-system-palette) on Lospec, **in reverse order**: Lospec lists black first, the system table has white at index 0 and black at 255; four colors corrected (below) |

Both were verified on 2026-12-31 against Apple's own tables, the `clut` 4
and 8 resources in a Quadra 800's ROM (see
[docs/DESIGN.md](../docs/DESIGN.md#24-palettes)). Lospec's 8-bit palette
had four wrong colors, corrected here: the darkest step of each ramp is
`11`, not `0b` (indexes 224 `110000`, 234 `001100`, 244 `000011`,
254 `111111`). Everything else matched.
