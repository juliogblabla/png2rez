---
status: accepted
date: 2026-12-04
---

# ADR-0003: A command-line tool that converts one resource per run

## Context and problem

PNG files committed to a repository must become icon resources during a
Retro68 build. Something has to turn pixels into resource data, and
something has to put that data into the application's resource fork with
the right type and ID. The resource ID, name and attributes are the
application developer's choices and already live in their `.r` files.

## Considered options

- A tool that converts **one PNG into the data of one resource** (`-t`
  type), and `.r` files, written by the developer, that include the result
- A tool that writes a complete `.r` file (type, ID, name and data)
- A tool that writes a compiled resource file (`.rsrc`) directly, merged
  into the application by the build

## Decision

Chosen: **one PNG into the data of one resource per run**, invoked as

```sh
png2rez myicon-16.png -t ics8 -f raw -o myicon-ics8.bin
```

because it does one thing, is easy to test, and leaves resource IDs,
names and attributes in the `.r` files, where Rez users expect them. Rez
stays the only tool that writes resource files, as in any Retro68 build.

## Consequences

- Good: works with any `.r` file and any resource ID scheme; no new file
  format for the build to merge.
- Good: each run is independent, so builds parallelize and CMake tracks
  each output separately.
- Bad: an icon family is six runs and six `data` statements; a CMake
  helper ([ADR-0010](0010-cmake-helper.md)) hides the runs.
