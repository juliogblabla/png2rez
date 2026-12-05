# png2rez: design, decisions and development log

This document describes how png2rez is built and why. It has five parts:

1. [Overview](#1-overview): the problem, the goals and the workflow.
2. [Architecture](#2-architecture): the command line, the conversion steps,
   the resource formats and the build integration.
3. [Decisions](#3-decisions): a summary of the choices made; the details
   are in [adr/](adr/README.md).
4. [Future work](#4-future-work): what is not in the first version.
5. [Development log](#5-development-log): how the tool got to where it is,
   step by step.

The [tools](#6-tools) used, including the AI assistant, are listed at the
end.

Version described: none yet (December 2026: design proposed, no code).
Decisions marked "proposed" are not final.

---

## 1. Overview

### 1.1 The problem

Modern authoring and development tools don't fit well with the classic
Macintosh development environment, because the file formats have changed
so much. When developing classic Mac applications with a modern
cross-compiler such as [Retro68](https://github.com/autc04/Retro68),
there is no standard or widely accepted way to keep icons and pictures in
a source repository.

Modern tools such as GIMP, and source hosting such as GitHub, make PNG
files easy to edit, commit, share, preview and compare. The classic
toolchain doesn't accept PNG: icons must be resources in very specific
formats, with very specific color palettes. Today they are made in
classic resource editors (ResEdit, Resorcerer) on an emulated Mac, or
written by hand as hexadecimal data in `.r` files. Neither can be
reviewed or diffed as an image.

### 1.2 The goal

png2rez lets developers of classic Mac applications draw icons with modern
tools and commit them as PNG files. During the Retro68 build, CMake helpers
convert them into the formats the classic environment needs, and Rez puts
them into the application's resource fork.

The long-term goal is for png2rez to become part of Retro68, next to its
`Rez` tool. This shapes the choices: the same license
([ADR-0002](adr/0002-license-gpl-3.0-or-later.md)), and the same kind of
language and build ([ADR-0011](adr/0011-language-and-build.md)).

### 1.3 The workflow

1. The developer draws the icon in a modern editor, with transparency,
   and commits the PNG files: at least one 32×32 and one 16×16 image,
   usually in full color. png2rez reduces each one to 8, 4 and 1 bits.
   Where the automatic reduction doesn't look good enough (often at
   1 bit), the developer can draw that depth by hand as a separate PNG.
2. The project's `CMakeLists.txt` lists the PNGs and the resource types
   each one becomes, with the png2rez CMake helper.
3. The developer commits a `.r` file that includes the generated data as
   resources of the icon family, for example:

   ```
   data 'ICN#' (128) { $$read("myicon-ICN.bin") };
   data 'icl4' (128) { $$read("myicon-icl4.bin") };
   data 'icl8' (128) { $$read("myicon-icl8.bin") };
   data 'ics#' (128) { $$read("myicon-ics.bin") };
   data 'ics4' (128) { $$read("myicon-ics4.bin") };
   data 'ics8' (128) { $$read("myicon-ics8.bin") };
   ```

4. The build runs png2rez, then Rez, and links the application. Changing
   a PNG rebuilds the resources.

### 1.4 Not in the first version

PICT pictures and a family validator: see [Future work](#4-future-work).

---

## 2. Architecture

### 2.1 The command line

```sh
png2rez INPUT.png -t TYPE [-f raw|hex] -o OUTPUT
```

| Option | Meaning |
|---|---|
| `-t TYPE` | The resource type to make: `ICON`, `ICN` (for `ICN#`), `icl4`, `icl8`, `ics` (for `ics#`), `ics4`, `ics8`. Case-sensitive. Required. The `#` is left out so the value needs no quoting in shells, CMake and Makefiles ([ADR-0012](adr/0012-type-names-without-pound-sign.md)). |
| `-f raw` | Write the resource's bytes exactly (default). For the build. |
| `-f hex` | Write Rez hexadecimal string literals (`$"..."`) in DeRez's layout, ready to paste into a `data` statement. |
| `-o OUTPUT` | The output file. |

Example: `png2rez myicon-16.png -t ics8 -f raw -o myicon-ics8.bin`.

One run makes the data of one resource
([ADR-0003](adr/0003-one-resource-per-run-cli.md)).
png2rez only checks the size, so the same PNG can be used for several
types: one PNG per size, or one per depth, is the developer's choice
([ADR-0004](adr/0004-any-png-for-any-type.md)). png2rez
exits with an error, and writes nothing, if the input can't be read or has
the wrong size.

### 2.2 The conversion steps

1. **Read** the image with stb_image into an array of 8-bit RGBA pixels
   ([ADR-0005](adr/0005-decode-with-stb-image.md)).
2. **Check the size** against the type: 32×32 for `ICON`, `ICN#`, `icl4`,
   `icl8`; 16×16 for `ics#`, `ics4`, `ics8`. Any other size is an error:
   png2rez never resizes or resamples images, it only remaps colors
   ([ADR-0004](adr/0004-any-png-for-any-type.md)).
3. **Make the mask** from alpha: a pixel is opaque when alpha ≥ 128
   ([ADR-0007](adr/0007-mask-from-alpha.md)).
4. **Map the colors** of opaque pixels to the nearest color of the type's
   palette, by redmean distance, without dithering. Transparent pixels
   become index 0, white
   ([ADR-0006](adr/0006-nearest-color-redmean.md)).
5. **Pack** the indexes into the resource layout (below), adding the mask
   for `ICN#` and `ics#`.
6. **Write** raw bytes or hex text
   ([ADR-0008](adr/0008-output-formats-raw-and-hex.md)).

### 2.3 Resource formats

All rows are stored top to bottom, with no padding. In 1-bit data the
leftmost pixel is the highest bit of a byte, and 1 means black (or, in a
mask, "part of the icon"). In 4-bit data the leftmost pixel is the high
nibble.

| Type | Size | Bits | Contents | Bytes |
|---|---|---|---|---|
| `ICON` | 32×32 | 1 | bitmap | 128 |
| `ICN#` | 32×32 | 1 | bitmap, then mask | 256 (128 + 128) |
| `icl4` | 32×32 | 4 | indexes into the 16-color palette | 512 |
| `icl8` | 32×32 | 8 | indexes into the 256-color palette | 1024 |
| `ics#` | 16×16 | 1 | bitmap, then mask | 64 (32 + 32) |
| `ics4` | 16×16 | 4 | indexes into the 16-color palette | 128 |
| `ics8` | 16×16 | 8 | indexes into the 256-color palette | 256 |

`ICN#`, `icl4` and `icl8` with the same ID form the large icons of an
**icon family**, and `ics#`, `ics4`, `ics8` the small ones. The mask in
`ICN#` (or `ics#`) is used for every depth of that size. `ICON` is not part
of a family; it is used in alerts and dialogs.

### 2.4 Palettes

| Depth | Palette | Notes |
|---|---|---|
| 1 bit | white (0), black (1) | |
| 4 bits | the system's default 16-color table (`clut` 4) | index 0 is white (`FFFFFF`), 15 is black (`000000`) |
| 8 bits | the system's default 256-color table (`clut` 8) | index 0 is white, 255 is black: a 6×6×6 color cube, then ramps of red, green, blue and gray |

Pixel values are indexes, so the order must be exactly the system's.

**Sources.** The author found the palettes on Lospec and downloaded them
as `.hex` files (one `RRGGBB` color per line):

| Palette | Source | Colors | Order |
|---|---|---|---|
| 4 bits | [Macintosh Default 16 Color](https://lospec.com/palette-list/macintosh-default-16-color) (`macintosh-default-16-color.hex`) | 16 | matches `clut` 4: white first, black last |
| 8 bits | [Macintosh 8-bit System Palette](https://lospec.com/palette-list/macintosh-8-bit-system-palette) (`macintosh-8-bit-system-palette.hex`) | 256 | **reversed**: black first, white last |

These are community copies, not Apple's own data. The palettes will be
committed to the repository as data files, with these sources.

**Verification: later.** Some values of the 8-bit file look different from
`clut` 8 as documented (for example `0b0b0b` and `00000b`, where the gray
and blue ramps would have `111111` and `000011`), and its order is
reversed. Two checks are planned, not urgent:

- **Manual, first:** convert test icons, put them on a real Mac, and check
  that the colors look right.
- **Exact:** compare with a real `clut` 8 resource, for example from the
  System 7.5.3 disk image (`~/quadra800/system753.img`) with Retro68's
  hfsutils and DeRez or ResInfo.

### 2.5 Build integration

- **Rez:** the `.r` file includes each generated file with
  `data 'TYPE' (ID) { $$read("FILE") };`. Retro68's Rez does not support
  MPW's `read` statement yet, and crashes if a `$$read` file is missing
  ([ADR-0009](adr/0009-include-with-rez-read-function.md)).
- **CMake:** a helper function runs png2rez for each PNG and type, into
  the build directory, and makes the Rez step depend on the outputs:
  Retro68's `add_application` otherwise rebuilds a `.r` file only when
  that file itself changes ([ADR-0010](adr/0010-cmake-helper.md)).
- **Open:** how the `.r` file names the generated files reliably (`$$read`
  paths are relative to where Rez runs). Decided when the CMake helper is
  written.

---

## 3. Decisions

| Decision | Summary | ADR | Status |
|---|---|---|---|
| Record decisions | One MADR file per decision in `docs/adr/` | [0001](adr/0001-record-decisions-as-adrs.md) | accepted |
| License | GPL-3.0-or-later, like Retro68 | [0002](adr/0002-license-gpl-3.0-or-later.md) | accepted |
| Tool shape | Command line; one PNG into one resource's data per run | [0003](adr/0003-one-resource-per-run-cli.md) | proposed |
| Inputs | Any PNG of the right size for any type: one per size, or one per depth | [0004](adr/0004-any-png-for-any-type.md) | proposed |
| Decoding | stb_image v2.34 (PNG only), as a git submodule in `third_party/stb` | [0005](adr/0005-decode-with-stb-image.md) | accepted |
| Colors | Nearest palette color by redmean, no dithering; transparent is white | [0006](adr/0006-nearest-color-redmean.md) | proposed |
| Mask | From alpha, opaque at ≥ 50% | [0007](adr/0007-mask-from-alpha.md) | proposed |
| Output | `raw` (default) and `hex` | [0008](adr/0008-output-formats-raw-and-hex.md) | proposed |
| Rez | `data` with `$$read`, since Retro68's Rez lacks `read` | [0009](adr/0009-include-with-rez-read-function.md) | proposed |
| CMake | A helper function that also fixes Rez dependencies | [0010](adr/0010-cmake-helper.md) | proposed |
| Language | C++ with CMake and Boost (`program_options`), like Retro68's host tools | [0011](adr/0011-language-and-build.md) | proposed |
| Type names | `-t ICN` and `-t ics` for `ICN#` and `ics#`, no `#` on the command line | [0012](adr/0012-type-names-without-pound-sign.md) | proposed |

---

## 4. Future work

- **PICT:** convert PNGs of any size into `PICT` resources, for About
  boxes and other pictures.
- **Family validator:** when a family uses separate PNGs per depth, check
  that they agree:
  the same mask (alpha) at every depth of a size, since the family has only
  one mask per size.
- **`--strict`:** fail when a pixel's color is not exactly in the palette.
- **Retro68 Rez:** add the `read` statement and fix the crash on a missing
  `$$read` file, as contributions to Retro68.
- **Integration into Retro68** itself.

---

## 5. Development log

1. **Repository set up** (December 2026): README, license, changelog,
   this document, ADRs and notes for AI assistants, following the layout of
   the author's piscsi-client-mac project.
2. **Design proposed** (December 2026): the author's research written up
   as this document and ADR-0003 to ADR-0012. Retro68's Rez was tested:
   `read` is not supported, `$$read` works.
3. **stb_image added** (December 2026) as a git submodule pinned to v2.34,
   after comparing a submodule, a copied file, CMake `FetchContent`,
   system packages and `git subtree` (ADR-0005).

---

## 6. Tools

- [Retro68](https://github.com/autc04/Retro68): the cross-compiler for
  classic Mac OS that png2rez is meant to join.
- [stb_image](https://github.com/nothings/stb): the image decoder, a git
  submodule in `third_party/stb`.
- [Claude Code](https://claude.com/claude-code), an AI coding assistant,
  helped set up the repository and write the documents.
