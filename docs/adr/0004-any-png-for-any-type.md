---
status: proposed
date: 2026-12-04
---

# ADR-0004: Any PNG for any resource type: one per size, or one per depth

## Context and problem

An icon family has up to six members: `ICN#`, `icl4`, `icl8` (32×32) and
`ics#`, `ics4`, `ics8` (16×16). Because png2rez maps every pixel to the
nearest color of the requested type's palette
([ADR-0006](0006-nearest-color-redmean.md)), any PNG of the right size can
become any of the three depths. Some designers want to draw only one image
per size and let the tool reduce it; others draw the 1-bit and 4-bit
versions by hand, because fewer colors need different shading and
outlines to look good.

## Considered options

- One PNG per size, reduced automatically to 1, 4 and 8 bits
- One large PNG, resized automatically to 32×32 and 16×16 and reduced to
  every depth
- One PNG per resource, each depth drawn by hand
- **Let the developer choose**: png2rez accepts any PNG of the right size
  for any type, and the project decides how many PNGs to draw
- One large image (a sprite sheet) with every member of the family

## Decision

Chosen: **let the developer choose.** png2rez converts one PNG into one
resource per run ([ADR-0003](0003-one-resource-per-run-cli.md)) and
checks only the size, so the same PNG can be passed for several types.

**png2rez never resizes or resamples an image.** It only remaps colors
(and makes the mask). The input must already have the exact size of the
requested type, 32×32 or 16×16; any other size is an error, and nothing
is written. A 16×16 icon is a separate drawing, not a scaled-down 32×32
one: at these sizes, scaling blurs edges and adds colors that the palette
mapping then turns into noise, and good small icons are redrawn pixel by
pixel. Developers who want a scaled version can make it in their image
editor, check it, and commit it.

- **One PNG per size** (the simplest): draw a 32×32 and a 16×16 image,
  usually in full color, and pass each one three times (`ICN#`, `icl4`,
  `icl8`; `ics#`, `ics4`, `ics8`). png2rez's color mapping brings it down
  to 8, 4 and 1 bits. Two PNGs per icon family.
- **One PNG per resource:** draw some or all depths by hand, where the
  automatic reduction doesn't look good enough. Up to six PNGs.
- Mixed: for example one image for 8 and 4 bits, and a hand-drawn 1-bit
  version.

The documentation and the CMake helper ([ADR-0010](0010-cmake-helper.md))
make one PNG per size the easy default.

## Consequences

- Good: what is in the PNG is, pixel for pixel, what is in the resource
  (apart from the colors); the tool never moves or blends pixels.
- Good: a developer can start with two PNGs per icon and only draw more
  when a depth needs it.
- Good: with one PNG per size, the mask is the same at every depth by
  construction (it comes from the same alpha channel,
  [ADR-0007](0007-mask-from-alpha.md)).
- Bad: at least two PNGs per icon family (32×32 and 16×16), even when the
  small icon is just a scaled copy of the large one.
- Bad: automatic color reduction has limits. 8 to 4 bits usually works; 1 bit
  is a crude black-or-white choice per pixel: mid-tones go to whichever is
  nearer, so shading disappears and a colored area can become a solid
  black or white shape. Classic 1-bit icons were usually drawn by hand,
  and developers may want to do the same.
- Bad: with separate PNGs per depth, their alpha channels can disagree
  with the single mask of the family; a family validator is future work.
