---
status: accepted
date: 2026-12-05
---

# ADR-0009: Include generated data with Rez's `$$read`, by name in Rez's directory

## Context and problem

The developer's `.r` file must pull the data png2rez generated
([ADR-0008](0008-output-formats-raw-and-hex.md)) into a resource, and it
must find the generated file. Apple's MPW Rez has a `read` statement for
this:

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

Tested on 2026-12-05, for finding the file:

- Retro68's `add_application` runs Rez with no `WORKING_DIRECTORY`, so in
  the build directory of the project's `CMakeLists.txt`
  (`CMAKE_CURRENT_BINARY_DIR`) with the Makefile generator. (Ninja not
  tested.)
- Projects can add directories to Rez's include path
  (`list(APPEND REZ_INCLUDE_PATH dir)` before `add_application`), but not
  other Rez flags such as `-D`.
- `data 'ics#' (128) {` + `#include "icon-ics.r"` + `};`, with png2rez's
  `-f hex` output found through the include path, works.
- `$$read(GEN "/icon-ics.bin")` with `-DGEN="..."` on Rez's command line
  works, but `add_application` can't pass `-D`.

## Considered options

- **`$$read("name")`, with png2rez's files written into the directory
  where Rez runs**
- `-f hex` output and `#include`, with the files' directory added to
  `REZ_INCLUDE_PATH`
- `$$read` with an absolute path from a `-D` define (needs a change to
  Retro68's `add_application`)
- Add the `read` statement to Retro68's Rez first

## Decision

Chosen: **`data ... { $$read("name") };`, with the generated files in
`CMAKE_CURRENT_BINARY_DIR`**, the directory where `add_application` runs
Rez. `png2rez_convert` ([ADR-0010](0010-cmake-helper.md)) writes there by
default, as `<name>-<TYPE>.bin`. It works with Retro68 as it is, keeps
png2rez's raw output as the build format, and the `.r` file names each
file plainly.

Adding `read` to Retro68's Rez (and fixing the crash) remains future work.

## Consequences

- Good: no change to Retro68 needed; plain file names in the `.r` file.
- Bad: it relies on the directory Rez runs in. If Retro68 or a CMake
  generator ran Rez elsewhere, the `.r` files would need another way (the
  `#include` option above is the tested fallback).
- Bad: until Rez is fixed, a missing file crashes Rez instead of giving a
  clear message; the build's dependencies make sure the files exist
  before Rez runs.
