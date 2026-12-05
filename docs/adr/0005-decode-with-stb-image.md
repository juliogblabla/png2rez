---
status: proposed
date: 2026-12-04
---

# ADR-0005: Decode images with stb_image

## Context and problem

png2rez needs to read PNG files, including palette-based PNGs, PNGs with
an alpha channel and 16-bit PNGs, into a simple in-memory form. The
decoder's license must be compatible with GPL-3.0-or-later
([ADR-0002](0002-license-gpl-3.0-or-later.md)), and the tool should be
easy to build inside Retro68 without new system dependencies.

## Considered options

- [stb_image](https://github.com/nothings/stb) (`stb_image.h`), a single
  header, public domain or MIT
- libpng (needs zlib; a system or bundled library)
- lodepng (two files, zlib license)

## Decision

Chosen: **stb_image**, copied into the repository (for example
`third_party/stb/stb_image.h`, with its version and source noted). It
decodes every PNG variant into an 8-bit RGBA array (`req_comp = 4`),
which is all the later steps need, and it reads other formats (BMP, GIF,
TGA, ...) at no extra cost.

## Consequences

- Good: no build dependency; one file to review and to upgrade.
- Good: public domain / MIT, compatible with GPL-3.0-or-later.
- Neutral: it ignores PNG gamma (`gAMA`) and color profiles (`iCCP`); pixel
  values are taken as they are stored, which is what icon artists expect.
- Bad: stb_image is not hardened against hostile files. Inputs are the
  developer's own files, so this is acceptable for a build tool.
