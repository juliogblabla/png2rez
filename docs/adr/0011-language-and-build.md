---
status: proposed
date: 2026-12-04
---

# ADR-0011: Write png2rez in C++ with Boost, and build it with CMake

## Context and problem

png2rez runs on the development machine (macOS, Linux, Windows) and is
meant to become one of Retro68's host tools. Retro68's host tools (Rez,
ResourceFiles, Elf2Mac, LaunchAPPL, ...) are written in C++ and built with
CMake. Boost is already a dependency of Retro68: Rez, ResInfo (in
ResourceFiles) and LaunchAPPL parse their command lines with
`boost::program_options`.

## Considered options

- C++ with CMake and Boost, like Retro68's host tools
- C++ with CMake, without Boost (hand-written option parsing)
- C with CMake (stb_image is C)
- A scripting language (Python), which Retro68 does not need today

## Decision

Chosen: **C++ with CMake, using Boost's `program_options`** for the
command line, the same way as Rez. Other Boost libraries can be used
where Retro68's tools already use them (for example `boost::filesystem`
in Rez and ResourceFiles), but prefer the C++ standard library where it
is enough. png2rez merges into Retro68's build as one more subdirectory,
and stb_image works from C++.

## Consequences

- Good: no new language or dependency for Retro68 users; Boost is already
  required to build Retro68.
- Good: the options behave like the other Retro68 tools' (`--help`, long
  and short options, error messages), with little code.
- Neutral: building png2rez needs Boost. That is acceptable: png2rez is
  for Retro68 users, and building Retro68 already requires Boost, so
  anyone who can build Retro68 can build png2rez. Before png2rez is part
  of Retro68, it is built on its own against the same Boost installation
  (for example from `brew install boost` or `apt install
  libboost-program-options-dev`).
