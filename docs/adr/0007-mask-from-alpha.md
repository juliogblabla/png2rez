---
status: proposed
date: 2026-12-04
---

# ADR-0007: Make the mask from the alpha channel, opaque at 50%

## Context and problem

`ICN#` and `ics#` hold a 1-bit icon followed by a 1-bit mask of the same
size. The mask says which pixels belong to the icon; it is shared by the
whole family of the same size (`icl4` and `icl8` have no mask of their
own). PNG has a full alpha channel, from 0 (transparent) to 255 (opaque).

## Considered options

- **Threshold the alpha channel**: opaque when alpha ≥ 128 (50%)
- Opaque only when alpha = 255
- A separate mask PNG
- Compute the mask like the Finder does (fill from the outline)

## Decision

Chosen: **alpha ≥ 128 is opaque** (mask bit 1), anything less is
transparent (mask bit 0). The alpha channel is what modern editors use
for transparency, and a 50% cut-off treats anti-aliased edges evenly.

For `ICN#` and `ics#` the output is the bitmap followed by the mask. For
the other types alpha only decides which pixels are written as white
([ADR-0006](0006-nearest-color-redmean.md)). `ICON` has no mask, and its
input's alpha is handled the same way.

## Consequences

- Good: draw with transparency in any editor; no extra files.
- Good: with one PNG per size ([ADR-0004](0004-any-png-for-any-type.md)),
  every depth gets the same mask automatically.
- Bad: with separate PNGs per depth, only the `ICN#`/`ics#` inputs decide
  the family's mask; alpha in the 4- and 8-bit inputs can disagree with
  it unnoticed. A family validator that compares them is future work.
- The cut-off could become an option later if someone needs it.
