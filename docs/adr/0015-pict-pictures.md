---
status: proposed
date: 2026-12-19
---

# ADR-0015: PICT pictures: one pixel-image opcode, system palettes, chosen depth, mask region

## Context and problem

Applications show pictures, for example in an About box, from `PICT`
resources: `GetPicture(id)` then `DrawPicture`, or a `picItem` in a `DITL`
(Retro68's `Dialogs.r` has the template). png2rez should turn a PNG of
any size into a `PICT` resource's data. A PICT is not a bitmap format: it
is a recording of QuickDraw calls (opcodes), played back by `DrawPicture`.
To store an image, one opcode carries a whole pixel image. What has to be
decided: which picture format and opcodes, which pixel depth, which
colors, and what to do with transparency.

### What the format offers (research, December 2026)

Sources: *Inside Macintosh: Imaging With QuickDraw* (1994), appendix A
"Picture Opcodes" and the Color QuickDraw chapter; Technical Note 1023
"Understanding PackBits"; "All About the Palette Manager" (*develop* 1,
1990). Links are in the References section below.

- **Picture formats.** Version 1 (byte opcodes, black and white only,
  32 KB at most); version 2 and **extended version 2** (word opcodes,
  word-aligned, color, any size). System 4.1 and later can draw version 2
  and extended version 2; earlier systems stop without drawing anything.
  Extended version 2 is what `OpenCPicture` makes on any System 7 Mac,
  even one without Color QuickDraw.
- **Layout of a resource** (the same as a PICT file without its 512-byte
  header): `picSize` (2 bytes, the low 16 bits of the size only; readers
  use the handle size), `picFrame` (Rect), then the opcodes:
  `0011 02FF` (version), `0C00` HeaderOp plus 24 bytes (`FFFE 0000`,
  hRes and vRes as Fixed, srcRect, 4 reserved bytes), then drawing
  opcodes, ending with `00FF`. A zero byte follows odd-sized data.
- **Pixel-image opcodes:**
  - `0090` BitsRect / `0098` PackBitsRect: a BitMap (1 bit, rowBytes high
    bit clear) or a PixMap (rowBytes high bit set; 1, 2, 4 or 8 bits per
    pixel, **with its own color table**), then srcRect, dstRect, transfer
    mode, pixel data. With PackBitsRect each row is PackBits-compressed
    and preceded by its byte count (a byte if rowBytes ≤ 250, else a word);
    rows shorter than 8 bytes are stored unpacked.
  - `009A` DirectBitsRect: a 16- or 32-bit direct PixMap (no color table),
    32-bit rows packed one component at a time (packType 4). Needs
    32-Bit QuickDraw (in System 7; an extension on System 6.0.5+);
    elsewhere the picture stops at this opcode, drawing nothing.
  - `0099`/`009B` are the same with a clip region (a mask).
- **How the colors reach the screen.** An indexed PixMap's color table can
  hold any 2–256 colors; the picture does not need the system palette.
  But `DrawPicture` copies it like `CopyBits`: for each pixel, the Color
  Manager picks the **nearest color available in the screen's current
  color table**. On an 8-bit screen that is the system palette (`clut` 8),
  unless a window palette (`pltt`, Palette Manager) has changed it; on a
  4-bit screen, 16 colors; on a 1-bit screen, black or white (by
  luminance, for gray screens). On a Mac without Color QuickDraw, a
  pixel image is converted to a bitmap. Adding `ditherCopy` (64) to the
  transfer mode makes `CopyBits` dither (System 7); whether
  `DrawPicture` honors it stored in a picture's mode is not documented.
- **Exact custom colors on an indexed screen** need the Palette Manager
  (*Advanced Color Imaging*, chapter 1):
  - A **`pltt` resource** lists colors, each with a usage and a
    tolerance. `pmTolerant` with tolerance 0 asks for an exact color;
    the Palette Manager loads it into the screen's color table while the
    window is in front, and `CopyBits` then finds it.
  - **No code needed:** when a color window opens, "it looks in the
    resource fork for a palette resource with the same ID as that of the
    window"; without one, it uses the **application's default palette,
    `pltt` 0**, loaded by `InitPalettes` (called by `InitWindows`).
    Whether dialogs (`GetNewDialog`) get the same-ID palette is not
    stated; the default palette would cover them if they are color
    windows.
  - **Limits:** white and black stay first and last in every screen's
    table, so a palette gets at most **254 colors on an 8-bit screen and
    14 on a 4-bit screen**, besides black and white. Requests beyond that
    fall back to the nearest available color.
  - **Side effects:** while the window is in front, the screen's other
    colors change, which can shift the colors of other windows and of
    the desktop. Palettes don't matter on direct (16- and 32-bit)
    screens, where colors are exact anyway.
  - **Layout:** a 16-byte header (the entry count, then reserved bytes),
    then 16 bytes per color: red, green, blue (16 bits each), usage,
    tolerance, 6 reserved bytes. Retro68's `Palettes.r` has the
    template.
- **A PNG's own palette.** An indexed PNG (color type 3) stores up to 256
  colors in its `PLTE` chunk and each pixel's index into it. stb_image
  expands the indexes into colors and gives no access to the palette, so
  keeping it means reading `PLTE` (and `tRNS`, its alpha) with a small
  chunk reader of our own (the chunks are not compressed) and mapping
  each decoded pixel back to its index.

### Transparency (research, December 2026)

A pixel image in a picture has no alpha channel: `srcCopy` paints its
whole rectangle. What a picture can do instead:

- **A mask region.** `0091` BitsRgn, `0099` PackBitsRgn and `009B`
  DirectBitsRgn are the recorded form of `CopyBits` with a mask region:
  the same data as `0090`/`0098`/`009A`, with a region (`maskRgn`) between
  the mode and the pixel data. The image is drawn only inside the region.
  Regions are 1-bit shapes, so this is a threshold, like the icon masks
  (ADR-0007); there are no partly transparent pixels. Basic QuickDraw
  also clips `CopyBits` to a region, so it works on every Mac. The region
  is in the same coordinates as dstRect (evidence from Executor's
  recorder, not stated by Apple); with dstRect = picFrame = the image,
  that is pixel coordinates.
- **No bitmap mask.** `CopyMask` and `CopyDeepMask` take a bitmap mask,
  but Apple says their calls "are not recorded in pictures"; no opcode
  carries one.
- **The `transparent` transfer mode (36)** skips source pixels equal to
  the background color. Color QuickDraw only, it reverts to `srcOr` on
  1-bit screens, and it would also drop opaque pixels of that color.
- **Two passes** (the mask with `srcBic`, then the image with `srcOr`):
  on indexed screens Color QuickDraw applies these modes to indexes, not
  colors, and Apple warns of "unexpected colors".

**The region format.** Apple calls it proprietary, but its layout is
known (Apple's Region record and Q&A QD25, and Executor, a
reimplementation of the Toolbox):
`rgnSize` (16 bits, the total size, header included), `rgnBBox` (Rect),
then, for a region that is not a rectangle, one record per scanline
where something changes: `y`, the x positions where the inside/outside
state differs from the line above (inversion points, in pairs), `7FFF`;
and a final `7FFF`. A rectangle, or an empty region, is the 10-byte
header alone. For example, an L shape, x 0–10 for y 0–5 plus x 0–4 for
y 5–10:

```
0024 0000 0000 000A 000A  size 36, bbox (0,0)-(10,10)
0000 0000 000A 7FFF       y 0: inside from 0 to 10
0005 0004 000A 7FFF       y 5: 4 to 10 changes (now 0 to 4)
000A 0000 0004 7FFF       y 10: 0 to 4 changes (now empty)
7FFF
```

Regions are limited to 32 KB with basic QuickDraw (64 KB with Color
QuickDraw). Each changing row costs 4 bytes plus 2 per inversion point,
so a smooth shape is small, but a ragged or dithered alpha channel can
exceed the limit.

## Considered options

Picture format:
- Version 1 (works before System 4.1; black and white, 32 KB)
- **Extended version 2**, opcodes: header, `001E` DefHilite, `0001` Clip
  (the frame), one `0098` PackBitsRect (or `009A`), `00FF`

Depth and colors:
- A. **8 bits with the system palette** (`clut` 8), mapped as for `icl8`
  (ADR-0006), stored in the picture's color table
- B. 4 or 8 bits with **the PNG's own palette**, unchanged, and a
  matching `pltt` resource made by a second run (`-t pltt`)
  - B'. the same from any PNG, with a palette built from its colors
    (quantized if more than 256): no control over the order, so images
    can't share a palette; quantizing is a project of its own
- C. **32-bit direct** (`009A`): the PNG's colors unchanged
- D. **1 or 4 bits with the system palettes** (white/black, `clut` 4),
  for black-and-white and 16-color Macs
- A choice among these by a command-line option:
  - a numeric depth (`-d 1|4|8|32`): ambiguous once 4 and 8 bits can
    mean either the system palette or the PNG's own
  - **a color mode naming the palette** (`-c bw|mac16|mac256|png|rgb`)

Transparency:
- Make transparent pixels white, as for icons (ADR-0006), with no mask
- **A mask region from alpha** (opaque at ≥ 50%, ADR-0007), with the
  `…Rgn` opcodes
- The `transparent` transfer mode
- Two passes, `srcBic` then `srcOr`

## Decision

To be agreed. Proposed. The author agreed on the color option's name and
values, `-c`/`--colors` with `bw`, `mac16`, `mac256`, `png` and `rgb`
(2026-12-19); the rest is still proposed.

- **Extended version 2**, 72 dpi, with the opcodes listed above. Version 1
  only matters for systems older than 4.1.
- **`-t PICT` with a color mode, `-c MODE` (`--colors MODE`)**, because no
  single choice looks right everywhere and the developer knows which
  Macs the application targets. The values name the palette, not only
  the depth, so the two kinds of 4- and 8-bit pictures can't be confused:

  | Mode | Bits | Colors | Opcode |
  |---|---|---|---|
  | `bw` | 1 | black and white, nearest by redmean | BitMap in `0098`/`0099` (no color table), drawn natively by every QuickDraw |
  | `mac16` | 4 | system 16-color palette (`clut` 4), ADR-0006 | PixMap in `0098`/`0099` |
  | `mac256` (default) | 8 | system 256-color palette (`clut` 8), ADR-0006 | PixMap in `0098`/`0099` |
  | `png` | 4 or 8 | the PNG's own palette, in its order; the input must be an indexed PNG; 4 bits if it has up to 16 colors | PixMap in `0098`/`0099` |
  | `rgb` | 32 | the PNG's colors, unchanged | `009A`/`009B` |

  With the system palettes png2rez, not the Mac, decides each pixel's
  color, and the result is exact on screens with the default palette,
  with no window palette. `png` keeps the artist's palette exactly; it is
  for pictures shown with a `pltt`. An application that wants several
  can include several `PICT`s and choose by the screen depth.
  `-c` is only valid with `-t PICT` (and `-t pltt`, below): the icon types
  keep their fixed palettes, and `-c` with them is an error.
- **`-t pltt`**, a second run on the same indexed PNG, makes a palette
  resource from its `PLTE`, in order: every color `pmTolerant` with
  tolerance 0 (exact). As `pltt` 0 it becomes the application's default
  palette, or with a window's ID that window's, with no code. A
  non-indexed PNG is an error. Since several pictures can share one
  `PLTE` (the artist uses the same indexed palette in each), one `pltt`
  can serve them all. png2rez warns when the palette has more than 254
  colors besides black and white (14 for a 4-bit picture), since the
  rest can't be shown exactly.
- **Any size** up to what QuickDraw allows (rowBytes < $4000, coordinates
  ≤ 32767). As with icons, png2rez never resizes.
- **Transparency as a mask region**, made from alpha with ADR-0007's
  threshold, the same mask as the icons:
  - an image with no transparent pixel gets the `…Rect` opcode and no
    region; otherwise the `…Rgn` opcode (`0091`, `0099` or `009B`) with
    the region of the opaque pixels;
  - transparent pixels are still written as white (index 0 of the system
    palettes), which packs well and is what shows if the region is
    ignored; with `png`, as their own index;
  - an image with no opaque pixel, or a region over 32 KB (the basic
    QuickDraw limit), is an error, so nothing is silently lost;
  - the `transparent` mode and two passes are rejected: they depend on
    the colors and fail on indexed or 1-bit screens.
- B' (a palette built from a non-indexed PNG) and 16-bit direct color
  are future work.

## Consequences

- Good: reuses the palettes and the color mapping of the icons; the
  default output looks as intended on the common 8-bit screen.
- Good: a small, fixed set of opcodes, so the byte layout can be worked
  out by hand for the tests (ADR-0014).
- Bad: photos and gradients band at 8 bits and below (no dithering,
  ADR-0006); 32 bits avoids it on deep screens only.
- Bad: a 32-bit picture draws nothing without 32-Bit QuickDraw, and on
  an 8-bit screen QuickDraw maps it to the nearest colors without
  png2rez's control.
- Good: `png` with `pltt` gives the artist's exact colors on an 8-bit
  screen, with no code in the application, and one `pltt` can serve
  several pictures drawn with the same indexed palette.
- Bad: with `png`, other windows and the desktop may change color while
  the picture's window is in front; without a `pltt`, the Mac maps the
  colors to its palette itself, usually worse than `mac256`.
- Bad: `png` and `pltt` need our own reader for the `PLTE` and `tRNS`
  chunks, next to stb_image.
- Good: transparent PNGs work as they do for icons, on any background
  (dialogs are not always white, for example with the Appearance
  Manager).
- Bad: no partial transparency: antialiased edges become a hard edge
  over a background color, as in the icons.
- Bad: the region encoder is new code, in a format Apple never
  documented; its tests need regions worked out by hand.
- Open, to check on a Mac: the `ctFlags` value in a picture's color table
  (Apple's sample in TN1023 has `$8000`, the ColorTable reference says
  it is clear for a pixel map); how a color picture looks on a
  black-and-white Mac; that the mask region is drawn in place, and scaled
  with the picture when it is drawn into a larger rectangle; that a
  dialog picks up `pltt` 0 (or a `pltt` with its own ID).

## References

- [Imaging With QuickDraw, appendix A: Picture Opcodes](https://developer.apple.com/library/archive/documentation/mac/QuickDraw/QuickDraw-458.html)
  (pages 458–463), and [About Pictures](https://developer.apple.com/library/archive/documentation/mac/QuickDraw/QuickDraw-333.html)
- Color QuickDraw: [Copying Pixels, Dithering](https://developer.apple.com/library/archive/documentation/mac/QuickDraw/QuickDraw-199.html),
  [PixMap](https://developer.apple.com/library/archive/documentation/mac/QuickDraw/QuickDraw-202.html),
  [ColorTable](https://developer.apple.com/library/archive/documentation/mac/QuickDraw/QuickDraw-206.html)
- [TN1023: Understanding PackBits](https://developer.apple.com/library/archive/technotes/tn/tn1023.html),
  with a complete PackBitsRect picture in hex
- [CopyBits](https://developer.apple.com/library/archive/documentation/mac/QuickDraw/QuickDraw-166.html),
  [CopyMask](https://developer.apple.com/library/archive/documentation/mac/QuickDraw/QuickDraw-167.html),
  [CopyDeepMask](https://developer.apple.com/library/archive/documentation/mac/QuickDraw/QuickDraw-168.html)
- *Advanced Color Imaging*, Palette Manager:
  [About](https://developer.apple.com/library/archive/documentation/mac/ACI/ACI-14.html),
  [usage and tolerance](https://developer.apple.com/library/archive/documentation/mac/ACI/ACI-18.html),
  [creating palettes](https://developer.apple.com/library/archive/documentation/mac/ACI/ACI-22.html),
  [default palettes](https://developer.apple.com/library/archive/documentation/mac/ACI/ACI-23.html)
- Regions: [the Region record](https://developer.apple.com/library/archive/documentation/mac/QuickDraw/QuickDraw-25.html),
  [Creating and Managing Regions](https://developer.apple.com/library/archive/documentation/mac/QuickDraw/QuickDraw-131.html),
  [Q&A QD25](https://developer.apple.com/library/archive/qa/qd/qd25.html);
  Executor's [qRegion.c](https://git.applefritter.com/Macintosh-Tools/executor/src/branch/master/src/qRegion.c)
  (read for the format only, no code taken)
- [All About the Palette Manager](https://gferrara.github.io/apple-develop-articles/1990/january_90_all_about_the_palette_manager.html), *develop* 1, 1990
