---
status: proposed
date: 2026-12-04
---

# ADR-0010: A CMake helper to convert PNGs in Retro68 builds

## Context and problem

Retro68 projects are built with CMake and its `add_application` function,
which compiles each `.r` file with Rez. Two problems:

- `add_application` makes each `.r` file's Rez command depend only on that
  `.r` file (`DEPENDS ${abspath}` in `cmake/add_application.cmake`). A
  changed PNG would not rebuild the resources. (piscsi-client-mac met the
  same problem with an included `constants.r`.)
- The generated files live in the build directory, and the `.r` file must
  find them ([ADR-0009](0009-include-with-rez-read-function.md)).

## Considered options

- A CMake function (working name `png2rez_add`) that adds one
  `add_custom_command` per PNG and resource type, and makes the Rez step
  depend on its outputs
- Leave it to each project to write its own custom commands
- Change `add_application` in Retro68 to accept PNG files directly

## Decision

Chosen: **a CMake helper function**, shipped with png2rez (and later with
Retro68). It runs png2rez for each PNG and type, writes the outputs into
the build directory, and adds them as dependencies of the Rez step, for
example with the `OBJECT_DEPENDS` source property or an extra
`DEPENDS` in Retro68's rule. Its exact interface is decided when it is
written; this ADR will then be updated or superseded.

## Consequences

- Good: projects list their PNGs once; edits to a PNG rebuild the app.
- Bad: needs a small change to how Retro68 tracks Rez dependencies, or a
  workaround until then.
- Open: how the helper tells the `.r` file where the files are (see
  ADR-0009).
