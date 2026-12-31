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

Version described: 0.1.0, in development (December 2026): the command-line
tools (png2rez and rez2png) and the CMake module (`png2rez_convert`) work.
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
png2rez INPUT.png -t TYPE [-f raw|hex] [-o OUTPUT]
```

| Option | Meaning |
|---|---|
| `-t TYPE` | The resource type to make: `ICON`, `ICN` (for `ICN#`), `icl4`, `icl8`, `ics` (for `ics#`), `ics4`, `ics8`. Case-sensitive. Required. The `#` is left out so the value needs no quoting in shells, CMake and Makefiles ([ADR-0012](adr/0012-type-names-without-pound-sign.md)). |
| `-f raw` | Write the resource's bytes exactly (default). For the build. |
| `-f hex` | Write Rez hexadecimal string literals (`$"..."`) in DeRez's layout, ready to paste into a `data` statement. |
| `-o OUTPUT` | The output file. Without `-o`, or with `-o -`, the standard output (handy with `-f hex`). |
| `-h`, `--help` | Usage, options and the list of types. |
| `--version` | The version, from `project()` in `CMakeLists.txt`. |

Example: `png2rez myicon-16.png -t ics8 -f raw -o myicon-ics8.bin`.

One run makes the data of one resource
([ADR-0003](adr/0003-one-resource-per-run-cli.md)).
png2rez only checks the size, so the same PNG can be used for several
types: one PNG per size, or one per depth, is the developer's choice
([ADR-0004](adr/0004-any-png-for-any-type.md)).

The exit status is 0 on success and 1 on any error, like Rez. On an error
(unknown option or type, input that can't be read or isn't a PNG, wrong
size) png2rez prints a message starting with `png2rez:` and writes
nothing; a file that couldn't be written completely is removed. Given
`ICN#` or `ics#`, it reminds the user to leave out the `#`.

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

These are community copies, not Apple's own data. They are in
[`palettes/`](../palettes/README.md), the 8-bit one turned into the
system's order, and compiled into png2rez by CMake
([ADR-0013](adr/0013-palettes-as-data-files.md)).

**Verified** (2026-12-31) against the `clut` 4 ("4BitStd") and `clut` 8
("8BitStd") resources in a Quadra 800's ROM, whose own checksum is correct.
The 4-bit palette matched. In the 8-bit one, four of Lospec's colors were
wrong and are corrected in `palettes/`: the darkest step of the red, green,
blue and gray ramps is `11`, not `0b` (indexes 224, 234, 244 and 254). The
tables are in the ROM only: the files of the System 7.5.3 disk don't have
them. A 16-bit component in the ROM is reduced to its high byte: in
`clut` 8 both bytes are always equal, but not in `clut` 4 (its yellow is
`FC00 F37D 052F`), so that one is rounded down to 8 bits.

Still to check by eye on a Mac: an image with many palette colors. The
`samples/icon-family` icons look right in ResEdit, but use only five.

### 2.5 Source tree

| Path | What it is |
|---|---|
| `CMakeLists.txt` | The build: C++17, Boost `program_options`, the palettes, the tests. |
| `src/main.cpp` | The command line: options, messages, writing the output. |
| `src/image.cpp` | Reads a PNG into RGBA pixels with stb_image. |
| `src/stb_image.c` | Compiles stb_image, PNG decoder only (`STBI_ONLY_PNG`). |
| `src/icon.cpp` | The resource types, the size check, the mask and the packing. |
| `src/palette.cpp` | Redmean distance, nearest color, the 1-bit palette. |
| `src/palettes.cpp.in` | Template for the 16- and 256-color tables, filled in by CMake from `palettes/`. |
| `src/output.cpp` | Hex output in DeRez's layout; writing files. |
| `src/stb_image_write.c` | Compiles stb_image_write, for rez2png and the tests. |
| `src/extract.cpp` | rez2png: turns icon data and a mask into an image, and an image into a PNG. |
| `src/resources.cpp` | rez2png: reads a file with Retro68's `ResourceFile`, finds the icons and their masks. |
| `src/rez2png.cpp` | rez2png's command line. |
| `palettes/` | The color tables, one `rrggbb` per line, and their sources. |
| `tests/` | Unit tests, command-line tests and their images ([TESTING.md](TESTING.md)). |
| `cmake/png2rez.cmake` | The CMake module for other projects: `png2rez_convert` ([2.6](#26-build-integration)). |
| `samples/` | png2rez with Retro68 ([samples/README.md](../samples/README.md)): `icon-family` builds a resource file with an icon family to open in ResEdit; `retro68-app` is a Retro68 application using the CMake module, built as an external project. Built when CMake finds Rez (and Retro68's toolchain file). |
| `cmake/rez2png-build.cmake` | Builds rez2png, if Boost.Filesystem and Retro68's `libhfs` are found. |
| `third_party/stb` | stb, a git submodule (ADR-0005). |
| `third_party/retro68-resourcefiles` | Retro68's `ResourceFiles` library, an unmodified copy (ADR-0016). |

The conversion code is a static library, `png2rez_core`, shared by the
tools and the unit tests; `rez2png_core` adds `resources.cpp` and Retro68's
library for rez2png only.

### 2.6 Build integration

How a Retro68 project uses png2rez ([ADR-0010](adr/0010-cmake-helper.md));
[`samples/retro68-app`](../samples/retro68-app/README.md) is a complete
example.

- **png2rez as a git submodule**, for example `third_party/png2rez` (with
  `--recursive`, for png2rez's own stb submodule).
- **The CMake module** `cmake/png2rez.cmake`, included by the project.
  `png2rez_convert(INPUT png TYPES ... [NAME] [FORMAT] [OUTPUT_DIRECTORY]
  [OUTPUTS var])` adds one build step per type, writing
  `<NAME>-<TYPE>.bin` into `CMAKE_CURRENT_BINARY_DIR`. png2rez itself is a
  program for the development machine, so the module builds it from the
  submodule with `ExternalProject_Add`, as a separate project without
  Retro68's toolchain file. With `PNG2REZ_EXECUTABLE`, or installed (later
  with Retro68), it uses that program instead.
- **Rez:** the `.r` file includes each file by name,
  `data 'TYPE' (ID) { $$read("NAME-TYPE.bin") };`. `add_application` runs
  Rez in `CMAKE_CURRENT_BINARY_DIR`, where the files are
  ([ADR-0009](adr/0009-include-with-rez-read-function.md)). Retro68's Rez
  has no `read` statement and crashes if a `$$read` file is missing.
- **Dependencies:** `add_application` makes the Rez step depend on the
  `.r` file only; after it, the project adds the converted files with
  `add_custom_command(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/app.r.rsrc.bin
  DEPENDS ${icon_files} APPEND)`.
- **Application icons** also need a signature resource (the creator code
  given to `add_application`), `FREF` and `BNDL` in the `.r` file, as in
  [ssheven](https://github.com/cy384/ssheven), which shows its icons in the
  Finder this way with no other step.

### 2.7 rez2png, the inverse tool

```sh
rez2png INPUT [-o DIRECTORY] [-t TYPE ...] [-i ID ...] [-l] [--overwrite]
```

Extracts the icons of a file's resource fork
([ADR-0016](adr/0016-rez2png-extract-icons.md)), to move an existing
application's icons into a source repository.

1. **Read** the file with Retro68's `ResourceFile`: MacBinary II or III
   (`.bin`), AppleSingle (`.as`), AppleDouble, or on macOS a file with a
   real resource fork. MacBinary I and disk images are refused.
2. **Find the icons** of the seven types, limited by `-t` and `-i`. The
   mask of a color icon is the second half of the `ICN#` or `ics#` with
   the same ID, wherever it is in the file. Without a usable one, the icon
   is opaque, with a warning. Compressed resources are skipped, with a
   warning.
3. **Convert** the indexes to the palettes' colors. Pixels outside the
   mask get alpha 0 and keep their color.
4. **Write** one PNG per icon, `<input>-<ID>-<TYPE>.png`, into the `-o`
   directory (by default the current one; made if missing). If any of them
   exist, rez2png lists them all and writes nothing, unless `--overwrite`
   is given.

`-l` lists the icons with their names instead. The exit status is 1 if the
file can't be read or has no matching icon.

png2rez turns the PNGs back into the same bytes, except for pixels outside
the mask, which it writes as white (ADR-0006).

---

## 3. Decisions

| Decision | Summary | ADR | Status |
|---|---|---|---|
| Record decisions | One MADR file per decision in `docs/adr/` | [0001](adr/0001-record-decisions-as-adrs.md) | accepted |
| License | GPL-3.0-or-later, like Retro68 | [0002](adr/0002-license-gpl-3.0-or-later.md) | accepted |
| Tool shape | Command line; one PNG into one resource's data per run | [0003](adr/0003-one-resource-per-run-cli.md) | accepted |
| Inputs | Any PNG of the right size for any type: one per size, or one per depth | [0004](adr/0004-any-png-for-any-type.md) | accepted |
| Decoding | stb_image v2.34 (PNG only), as a git submodule in `third_party/stb` | [0005](adr/0005-decode-with-stb-image.md) | accepted |
| Colors | Nearest palette color by redmean, no dithering; transparent is white | [0006](adr/0006-nearest-color-redmean.md) | accepted |
| Mask | From alpha, opaque at ≥ 50% | [0007](adr/0007-mask-from-alpha.md) | accepted |
| Output | `raw` (default) and `hex` | [0008](adr/0008-output-formats-raw-and-hex.md) | accepted |
| Rez | `data` with `$$read("name")`; the files in the directory where Rez runs | [0009](adr/0009-include-with-rez-read-function.md) | accepted |
| CMake | png2rez as a git submodule, built with `ExternalProject_Add`; module `cmake/png2rez.cmake` with `png2rez_convert` | [0010](adr/0010-cmake-helper.md) | accepted |
| Language | C++ with CMake and Boost (`program_options`), like Retro68's host tools | [0011](adr/0011-language-and-build.md) | accepted |
| Type names | `-t ICN` and `-t ics` for `ICN#` and `ics#`, no `#` on the command line | [0012](adr/0012-type-names-without-pound-sign.md) | accepted |
| Palette data | `palettes/*.hex`, compiled in by CMake | [0013](adr/0013-palettes-as-data-files.md) | proposed |
| Tests | Boost.Test unit tests and command-line tests, run by CTest | [0014](adr/0014-tests-with-boost-test-and-ctest.md) | proposed |
| PICT | Extended version 2, one pixel-image opcode; `-c bw\|mac16\|mac256\|png\|rgb`; `-t pltt` from an indexed PNG; a mask region from alpha | [0015](adr/0015-pict-pictures.md) | proposed |
| rez2png | The inverse tool: a file with a resource fork in, one PNG per icon out; Retro68's `ResourceFile`, copied; masks looked up by ID | [0016](adr/0016-rez2png-extract-icons.md) | accepted |

---

## 4. Future work

- **PICT:** convert PNGs of any size into `PICT` resources, for About
  boxes and other pictures.
- **rez2png:** compressed resources (System 7 `dcmp`), which need Apple's
  decompression formats.
- **Family validator:** when a family uses separate PNGs per depth, check
  that they agree:
  the same mask (alpha) at every depth of a size, since the family has only
  one mask per size.
- **`--strict`:** fail when a pixel's color is not exactly in the palette.
- **Retro68 Rez:** add the `read` statement and fix the crash on a missing
  `$$read` file, as contributions to Retro68.
- **An icon-family CMake function** on top of `png2rez_convert`, which
  could also add the `.r` file's dependencies (ADR-0010; to be discussed).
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
4. **The command-line tool** (December 2026, version 0.1.0 in
   development): all seven types, raw and hex output, the palettes from
   `palettes/` (ADR-0013), unit and command-line tests (ADR-0014). Its
   output was checked with Retro68's Rez: an icon family made with
   `$$read` gives resources identical to png2rez's files. Writing the
   tests met the `#` problem of ADR-0012 at once: an unquoted `ICN#` in
   CMake is a comment.
5. **Sample for manual testing** (December 2026): `samples/icon-family`
   builds a MacBinary resource file with an icon family, from two PNGs,
   with png2rez and Rez, to open with ResEdit on an emulated Mac. The
   author copied it into a QEMU disk image and opened it with ResEdit:
   all six resources look right. The sample uses only five colors (red,
   green, blue, yellow, black), so this doesn't check the whole palette
   yet.
6. **Integration into other projects** (December 2026): alternatives
   researched for piscsi-client-mac (ADR-0010). Chosen: png2rez as a git
   submodule built with `ExternalProject_Add`, the CMake module with
   `png2rez_convert`, and `$$read` by name (ADR-0009). Tested with
   `samples/retro68-app`, a Retro68 application with its icon, `FREF` and
   `BNDL` as in ssheven.
7. **PICT researched** (December 2026): the picture format, its
   pixel-image opcodes and how QuickDraw maps a picture's colors to the
   screen, and how a picture can carry a mask (a region), from Inside
   Macintosh and Apple's technical notes. Design
   proposed in ADR-0015.
8. **rez2png researched** (December 2026): a tool for the opposite
   direction, from icon resources to PNGs. A prototype on Retro68's
   resource fork parser converted the 2902 uncompressed icons of a System
   7.5.3 disk to PNG and back with no difference inside the masks. Design
   proposed in ADR-0016.
9. **rez2png written** (December 2026), on Retro68's `ResourceFile`
   (ADR-0016). Tried on Apple's Finder, SimpleText and Desktop Printer
   Extension from System 7.5.3. The 18 icons extracted from the author's
   PiSCSI application, converted back by png2rez, are identical to the
   data it was built with.
10. **Palettes verified** (December 2026) against the color tables in a
    Quadra 800's ROM (section 2.4). Four dark colors of the 8-bit palette
    were wrong in the source, and are corrected.

---

## 6. Tools

- [Retro68](https://github.com/autc04/Retro68): the cross-compiler for
  classic Mac OS that png2rez is meant to join.
- [stb_image](https://github.com/nothings/stb): the image decoder, a git
  submodule in `third_party/stb`.
- [Claude Code](https://claude.com/claude-code), an AI coding assistant,
  helped set up the repository and write the documents.
