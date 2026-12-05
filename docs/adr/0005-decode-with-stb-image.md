---
status: accepted
date: 2026-12-04
---

# ADR-0005: Decode PNGs with stb_image, from a git submodule

## Context and problem

png2rez needs to read PNG files, including palette-based PNGs, PNGs with
an alpha channel and 16-bit PNGs, into a simple in-memory form. The
decoder's license must be compatible with GPL-3.0-or-later
([ADR-0002](0002-license-gpl-3.0-or-later.md)), and the tool should be
easy to build inside Retro68 without new system dependencies.

Decoders considered:

- [stb_image](https://github.com/nothings/stb) (`stb_image.h`), a single
  header, public domain or MIT
- libpng (needs zlib; a system or bundled library)
- lodepng (two files, zlib license)

stb_image lives in [github.com/nothings/stb](https://github.com/nothings/stb),
together with about twenty other single-header libraries (about 480
files). The repository has **no tags or releases**: the version is only
written in each header (v2.34 on 2026-11-19). stb_image changes quickly at
times (v2.32 to v2.34 in one week, 2.34 fixing a bug 2.33 introduced), so
the exact version used must be pinned.

Ways to include it, researched on 2026-12-04:

- **Git submodule** of the whole repository, pinned to a commit
- Copy `stb_image.h` into the repository, with a note of its origin
  (Retro68 itself copies gcc, binutils, hfsutils and libelf this way)
- CMake `FetchContent` at configure time (needs network access; fails in
  sandboxed builds such as Retro68's Nix flake)
- A system package (Debian's `libstb-dev`, vcpkg's `stb`): not on every
  platform, version not controlled
- `git subtree` (brings the whole repository into ours)

## Decision

Chosen: **stb_image, as a git submodule** in `third_party/stb`, pinned to
commit `1da9ade` ("bump stb_image version number", 2026-11-19), which is
**stb_image v2.34**. This is the same practice as nanopb in the author's
piscsi-client-mac (its ADR-0016).

- Never edit files in `third_party/stb`. To upgrade, check out a newer
  commit there, read stb_image's revision history at the top of the
  header, build, run the tests, and commit the submodule; record the new
  version in this ADR's text or a superseding one.
- One source file of png2rez defines `STB_IMAGE_IMPLEMENTATION` and
  `STBI_ONLY_PNG` before including `stb_image.h`: only the PNG decoder is
  compiled. Other formats can be enabled later if someone needs them.
- Images are decoded into an 8-bit RGBA array (`req_comp = 4`), which is
  all the later steps need.

## Consequences

- Good: no build dependency to install; the exact upstream commit is
  recorded by git; upgrading is a checkout.
- Good: public domain / MIT, compatible with GPL-3.0-or-later.
- Good: with `STBI_ONLY_PNG`, less code is compiled and exposed to input.
- Neutral: it ignores PNG gamma (`gAMA`) and color profiles (`iCCP`); pixel
  values are taken as they are stored, which is what icon artists expect.
- Bad: clones need `git submodule update --init` (or `git clone
  --recursive`); the build must stop with a clear message if the
  submodule is missing.
- Bad: the submodule brings all of stb (about 14 MB with history) for one
  278 KB header.
- Bad: when png2rez moves into Retro68, the submodule must become a
  Retro68 submodule (or be replaced by a copied file, if the Retro68
  maintainer prefers; that would supersede this ADR).
- Note: stb does not accept contributions (code, pull requests or bug
  reports) made or reviewed with AI (its `CONTRIBUTING.md`). Anything this
  project reports upstream must be written by a person, without AI.
- Note: stb_image is not hardened against hostile files. Inputs are the
  developer's own files, so this is acceptable for a build tool.
