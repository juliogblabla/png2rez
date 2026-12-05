---
status: accepted
date: 2026-12-04
---

# ADR-0006: Map colors to the system palettes by nearest color (redmean)

## Context and problem

Classic Mac icons store palette indexes, not colors: 1 bit per pixel
(black or white), 4 bits (the system's default 16-color table, `clut` 4)
or 8 bits (the default 256-color table, `clut` 8). Every PNG pixel must
become an index into the palette of the requested type.

## Considered options

- Distance: plain RGB Euclidean distance; **redmean** (a weighted RGB
  distance that approximates human perception); CIE Lab ΔE
- Dithering (Floyd–Steinberg and similar) or none

## Decision

Chosen: **nearest color by redmean distance, without dithering.**

- Redmean is a few lines of integer arithmetic and does much better than
  plain RGB distance; Lab would add color-space conversion for little gain
  at these sizes.
- Icons are pixel art: dithering 16×16 and 32×32 images adds noise and
  changes the drawing. Artists who want dithering draw it.
- A color that is exactly in the palette maps to itself (distance 0), so
  icons drawn with the system palette convert without change.
- For 1-bit types the palette is white (0) and black (1).
- Pixels outside the mask (transparent, see
  [ADR-0007](0007-mask-from-alpha.md)) are written as index 0 (white),
  whatever their color.

The palettes are committed to the repository as data, with their source:
Lospec's [Macintosh Default 16 Color](https://lospec.com/palette-list/macintosh-default-16-color)
and [Macintosh 8-bit System Palette](https://lospec.com/palette-list/macintosh-8-bit-system-palette)
(see section 2.4 of [DESIGN.md](../DESIGN.md#24-palettes)).

## Consequences

- Good: predictable, simple to test, exact for palette colors.
- Bad: smooth gradients become bands. A future `--strict` option could
  fail on colors that are not in the palette, so artists notice.
- Open: Lospec's 8-bit palette is in reverse order (black first); the
  copy in `palettes/` is in the system's order. Four of its values (the
  darkest step of each ramp, `0b` instead of `11`) may differ from the
  real `clut` 8. They are verified later, first by looking at converted
  icons on a real Mac (see section 2.4 of [DESIGN.md](../DESIGN.md#24-palettes)).
