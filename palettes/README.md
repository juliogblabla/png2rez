# Palettes

The system color tables that png2rez maps colors to. Each file has one
color per line, as six lowercase hexadecimal digits `rrggbb`. The line
number (from 0) is the color's index in the table, which is the value
stored in the icon's pixels, so **the order matters**. The build compiles
these files into png2rez (see `src/palettes.cpp.in`).

| File | Table | Source |
|---|---|---|
| `mac-16-colors.hex` | `clut` 4, the default 16-color table (`ics4`, `icl4`) | [Macintosh Default 16 Color](https://lospec.com/palette-list/macintosh-default-16-color) on Lospec, unchanged (line endings converted to LF) |
| `mac-256-colors.hex` | `clut` 8, the default 256-color table (`ics8`, `icl8`) | [Macintosh 8-bit System Palette](https://lospec.com/palette-list/macintosh-8-bit-system-palette) on Lospec, **in reverse order**: Lospec lists black first, the system table has white at index 0 and black at 255 |

Not verified yet against a real `clut` resource (see
[docs/DESIGN.md](../docs/DESIGN.md#24-palettes)). Compared with the
layout documented for `clut` 8 (a 6×6×6 cube from `ffffff`, then ramps of
red, green, blue and gray from `ee` down to `11`, then black), the file
matches except for four entries: the darkest step of each ramp is `0b`
instead of `11` (indexes 224 `0b0000`, 234 `000b00`, 244 `00000b`,
254 `0b0b0b`).
