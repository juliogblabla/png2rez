---
status: proposed
date: 2026-12-04
---

# ADR-0014: Test with Boost.Test and CTest

## Context and problem

The conversion must give exactly the right bytes: a wrong bit order or
palette index produces an icon that looks wrong only on a Mac. The tests
must run on the development machine, in the build, with no Mac or
emulator.

## Considered options

- Boost.Test unit tests, like Retro68's Rez (`Rez/Test/UnitTests.cc`)
- Another framework (Catch2, GoogleTest): a new dependency
- Only "golden files": compare png2rez's output with stored output
- Command-line tests run by CTest

## Decision

Chosen: **Boost.Test unit tests plus command-line tests, both run by
CTest** (`ctest` in the build directory).

- **Unit tests** (`tests/unit_tests.cpp`) check the conversion code with
  small images built in memory. The expected bytes are worked out by hand
  from the resource layouts, not taken from png2rez's own output. Test
  PNGs are written with `stb_image_write.h`, from the stb submodule.
- **Command-line tests** (`tests/CMakeLists.txt`, run by
  `tests/run_cli_test.cmake`) run png2rez on small PNGs in `tests/data/`
  and check the exit status, the output size, the messages, and that
  nothing is written on errors.

Whether the colors *look* right is checked by hand on a Mac
([TESTING.md](../TESTING.md)).

## Consequences

- Good: no new dependency (Boost is already required, ADR-0011); same
  style as Retro68's own tests.
- Good: hand-worked expectations catch mistakes that golden files would
  only record.
- Bad: the test PNGs in `tests/data/` are binary files; they are tiny,
  and how they were made is described in `tests/data/README.md`.
