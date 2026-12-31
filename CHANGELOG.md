# Changelog

All notable changes to this project are listed here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- Repository set up: README, GPL-3.0-or-later license, design document,
  architecture decision records.
- Design proposal: command line, conversion steps, resource formats,
  palettes and build integration (docs/DESIGN.md, ADR-0003 to ADR-0012).
- The `png2rez` command-line tool: converts a PNG into the data of an
  `ICON`, `ICN#`, `icl4`, `icl8`, `ics#`, `ics4` or `ics8` resource
  (`-t`, with `ICN` and `ics` for the `#` types), as raw bytes or Rez hex
  lines (`-f raw|hex`), to a file or the standard output (`-o`). Checks
  the size, makes the mask from alpha (opaque at 50%), maps colors to the
  system palettes by redmean distance.
- The `rez2png` command-line tool, the inverse of png2rez: extracts the
  icons of a Macintosh file's resource fork (MacBinary II or III,
  AppleSingle, AppleDouble, or a real one on macOS) into PNG files, with
  the family's mask as transparency (ADR-0016). Built when Retro68's
  `libhfs` and Boost.Filesystem are found.
- Unit and command-line tests (`ctest`).
- CMake module `cmake/png2rez.cmake` with `png2rez_convert`, for other
  projects: builds png2rez from a git submodule for the development
  machine, and adds a build step per PNG and resource type.
- Sample `samples/retro68-app`: a Retro68 application whose icon is made
  by png2rez during its build.
- Sample `samples/icon-family`: builds a MacBinary resource file with an
  icon family from two PNGs, with png2rez and Retro68's Rez.

### Fixed

- The darkest red, green, blue and gray of the 256-color palette, which
  were slightly too dark (`0b` instead of `11`). The palettes now match the
  color tables in a Mac's ROM.
