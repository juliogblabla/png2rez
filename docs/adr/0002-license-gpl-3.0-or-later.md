---
status: accepted
date: 2026-12-04
---

# ADR-0002: License under GPL-3.0-or-later, like Retro68

## Context and problem

The goal is for png2rez to become part of Retro68. Retro68's own code is
licensed under GPL-3.0-or-later ("GPL3+"), as are most of its parts; its
runtime library has the GCC runtime exception so that programs built with
Retro68 are not restricted. png2rez is a host build tool, like Retro68's
`Rez`, and may reuse Retro68 code such as its `ResourceFiles` library
(GPL3+). The license has to allow all of that from the first commit:
relicensing later needs every contributor's agreement.

## Considered options

- **GPL-3.0-or-later**, the same as Retro68
- A permissive license (BSD-3-Clause, as in piscsi-client-mac, or MIT),
  which is compatible with the GPL
- GPL-2.0-or-later

## Decision

Chosen: **GPL-3.0-or-later**, because:

- it is exactly Retro68's license, so the code can be merged into Retro68
  without any license review or mixed-license notices;
- png2rez can link to or copy Retro68's GPL3+ code (such as
  `ResourceFiles`) without changing its license; a permissive png2rez that
  did so would be GPL3+ as a whole anyway;
- "or later" keeps it compatible with future GPL versions, like Retro68.

The full text is in `LICENSE` (copied from Retro68's `COPYING`). Source
files start with an SPDX line: `SPDX-License-Identifier: GPL-3.0-or-later`.

## Consequences

- Good: no license obstacle to integration into Retro68.
- Good: the files png2rez generates (resource files) are the user's data,
  not covered by png2rez's license, just like Rez's output. Applications
  using them are not affected.
- Bad: other projects can only reuse png2rez's code under GPL-compatible
  terms. Third-party code included in png2rez (for example a PNG decoder)
  must have a GPL-3.0-compatible license (zlib, libpng, MIT, BSD, ...).
