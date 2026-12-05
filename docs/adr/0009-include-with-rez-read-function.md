---
status: proposed
date: 2026-12-04
---

# ADR-0009: Include generated data with Rez's `$$read` function

## Context and problem

The developer's `.r` file must pull the raw data png2rez generated
([ADR-0008](0008-output-formats-raw-and-hex.md)) into a resource. Apple's
MPW Rez has a `read` statement for this:

```
read 'icl8' (128) "myicon-icl8.bin";
```

Tested on 2026-12-04 with Retro68's Rez (`~/Retro68-build/build-host/Rez/Rez`):

- the `read` statement is a **syntax error**: the lexer knows the keyword,
  but the grammar has no rule for it;
- `data 'icl8' (128) { $$read("myicon-icl8.bin") };` works, and gives a
  resource byte-for-byte identical to the same bytes written as hex;
- `$$read` of a **missing file crashes Rez** (segmentation fault, exit
  139) instead of reporting an error;
- `$$read` opens the file name as given: a relative path is relative to
  the directory Rez runs in, not to the `.r` file.

## Considered options

- **`data` with `$$read`**, which works today
- Add the `read` statement to Retro68's Rez first, and use it
- Have png2rez write hex and the `.r` file `#include` it

## Decision

Chosen: **`data ... { $$read("...") };`**, because it works with
Retro68's Rez as it is. Adding `read` (and fixing the crash) is a good
upstream contribution to Retro68, to do alongside the integration of
png2rez; then the documentation can recommend `read`.

## Consequences

- Good: no change to Retro68 needed for the first version.
- Bad: until Rez is fixed, a missing file crashes the build instead of
  giving a clear message; the CMake helper must make sure the files exist
  before Rez runs (it does, through dependencies).
- Open: how the `.r` file names the generated file reliably (an absolute
  path passed by CMake as a Rez `-D` define, or a known working
  directory). Decided with [ADR-0010](0010-cmake-helper.md).
