---
status: proposed
date: 2026-12-04
---

# ADR-0013: Keep the palettes as data files, compiled in by CMake

## Context and problem

png2rez needs the system's 16-color and 256-color tables
([ADR-0006](0006-nearest-color-redmean.md)). They come from Lospec as
`.hex` files, one `rrggbb` color per line, and were verified later
against real `clut` resources (section 2.4 of
[DESIGN.md](../DESIGN.md#24-palettes)). The data should be easy to review, to
compare with its source and to correct, and png2rez should not need any
file at run time.

## Considered options

- C++ arrays written by hand in a source file
- **The `.hex` files in the repository, turned into a C++ source file by
  CMake** when it configures
- The `.hex` files read by png2rez at run time

## Decision

Chosen: **`palettes/mac-16-colors.hex` and `palettes/mac-256-colors.hex`
in the repository, compiled in by CMake.** `CMakeLists.txt` reads them,
checks the number of colors and their format, and fills in
`src/palettes.cpp.in`; CMake configures again when a file changes.
`palettes/README.md` records the sources and the changes made (the 8-bit
file is in reverse order compared with Lospec's, with four colors
corrected).

## Consequences

- Good: the data is in the same format as its source, so it can be diffed
  against Lospec or a dump of a real `clut`; a correction is a one-line
  change.
- Good: png2rez is one self-contained executable.
- Good: a wrong number of colors or a bad line stops the build with a
  clear message.
- Bad: a little CMake code to maintain.
