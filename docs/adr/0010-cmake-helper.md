---
status: accepted
date: 2026-12-05
---

# ADR-0010: A CMake module; png2rez built from a git submodule

## Context and problem

Retro68 projects (such as the author's piscsi-client-mac) are built with
CMake, configured with Retro68's toolchain file, and their `add_application`
compiles `.r` files with Rez. To use png2rez there:

- **png2rez must be built for the development machine.** Everything a
  Retro68 project builds is compiled for the 68K, so png2rez can't simply
  be added to it (`add_subdirectory`).
- **Rez must run again when a PNG changes.** `add_application` makes each
  `.r` file's Rez step depend only on that file. A project can add
  dependencies after `add_application` with
  `add_custom_command(OUTPUT .../app.r.rsrc.bin DEPENDS ... APPEND)`, as
  piscsi-client-mac already does for `constants.r`.
- The `.r` file must find the generated files
  ([ADR-0009](0009-include-with-rez-read-function.md)).

## Considered options

How a project gets png2rez:

- A1: installed beforehand (for example next to Rez in Retro68's
  `toolchain/bin`) and found by name
- **A2: a git submodule, built with CMake's `ExternalProject_Add`** as a
  separate project with the machine's own compiler
- A3: like A2, but downloaded by `ExternalProject_Add` from its git URL
  (needs network access when building)
- A4: part of Retro68, installed with Rez (the long-term goal)
- A5: no build integration: run png2rez by hand and commit its output

What png2rez offers:

- **A low-level function, one PNG to one file per type**
- A higher-level function for a whole icon family, which could also add
  the include path or dependencies for the `.r` file

## Decision

Chosen: **A2, with a CMake module, `cmake/png2rez.cmake`, offering
`png2rez_convert`**:

```cmake
include(third_party/png2rez/cmake/png2rez.cmake)
png2rez_convert(INPUT icons/app-32.png NAME app TYPES ICN icl4 icl8 OUTPUTS icon_files)
png2rez_convert(INPUT icons/app-16.png NAME app TYPES ics ics4 ics8 OUTPUTS icon_files)
add_application(MyApp CREATOR "MYAP" main.c app.r)
add_custom_command(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/app.r.rsrc.bin
                   DEPENDS ${icon_files} APPEND)
```

- `png2rez_convert` adds one build step per type, writing
  `<NAME>-<TYPE>.bin` (or `.r` with `FORMAT hex`) into
  `CMAKE_CURRENT_BINARY_DIR` (or `OUTPUT_DIRECTORY`), and appends the files
  to the `OUTPUTS` variable. A step runs again when its PNG or png2rez
  changes.
- **Where png2rez comes from**, in order: the `png2rez` target (inside
  png2rez's own build); `PNG2REZ_EXECUTABLE` if set; the png2rez source
  tree the module is in, built once per build directory with
  `ExternalProject_Add` (`BUILD_ALWAYS`, so a submodule update rebuilds
  it; no toolchain file, so it is built for the machine); otherwise an
  installed png2rez. So A1 and A4 work with the same module, and a project
  using A2 needs no change when png2rez joins Retro68.
- The module is installed (`share/png2rez/cmake`) with png2rez.
- A **higher-level icon-family function is deferred**: its syntax and
  behavior need more discussion.

Tested on 2026-12-05 with `samples/retro68-app`, a Retro68 application
built this way: png2rez is built for the machine (arm64 macOS), then the
icons, then the application; touching a PNG rebuilds only what depends on
it.

## Consequences

- Good: one-command build of the application; png2rez's version is pinned
  by the submodule, like nanopb and PiSCSI in piscsi-client-mac.
- Good: no change to Retro68 needed.
- Bad: the project needs `git clone --recursive` (png2rez has its own
  stb submodule) and Boost installed, which Retro68 already needs.
- Bad: each project writes the `add_custom_command(... APPEND)` line
  itself, after `add_application`; a later helper may do it.
- Bad: the first build of each build directory also compiles png2rez
  (a few seconds).
