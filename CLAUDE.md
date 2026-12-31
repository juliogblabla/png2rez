# Notes for AI coding assistants

png2rez: a host build tool that converts PNG files into classic Macintosh
icon resources (`ICON`, `ICN#`, `icl4`, `icl8`, `ics#`, `ics4`, `ics8`),
meant to be integrated into [Retro68](https://github.com/autc04/Retro68).
Read [docs/DESIGN.md](docs/DESIGN.md) for the overview and
[docs/adr/](docs/adr/README.md) for the decisions behind it.

A local Retro68 checkout is at `~/Retro68` and its build at
`~/Retro68-build`: look there to match its conventions.

## Build and test

```sh
cmake -S . -B build              # needs Boost (program_options, unit_test_framework)
cmake --build build              # must finish with no warnings
(cd build && ctest --output-on-failure)
```

Clone with `git clone --recursive`, or run `git submodule update --init`:
stb_image is a git submodule in `third_party/stb` (ADR-0005). Retro68's
Rez is at `~/Retro68-build/toolchain/bin/Rez`; when CMake finds it, the
build also makes `samples/icon-family`, and `samples/retro68-app` (a
separate Retro68 project, built as an external project with Retro68's
toolchain file found next to Rez). The build must stay free of warnings
there too. You can't look at icons on a Mac: say what you couldn't check, and
add cases to [docs/TESTING.md](docs/TESTING.md).

## Rules for this code

- **License: GPL-3.0-or-later** (ADR-0002). Every source file starts with
  `SPDX-License-Identifier: GPL-3.0-or-later` and a copyright line. Only
  add third-party code under a GPL-3.0-compatible license, and say where
  it comes from.
- **stb is a git submodule** pinned to stb_image v2.34 (ADR-0005). Never
  edit files in `third_party/stb`; to upgrade, check out a newer commit
  there, build, test, and commit the submodule. Compile it in one file
  with `STB_IMAGE_IMPLEMENTATION` and `STBI_ONLY_PNG`. stb refuses
  contributions made or reviewed with AI: never draft issues or pull
  requests for it.
- **Tests:** expected bytes in unit tests are worked out by hand from the
  layouts in docs/DESIGN.md (section 2.3), never copied from png2rez's
  output (ADR-0014). Every new option or error gets a command-line test.
- **rez2png** (ADR-0016) is the inverse tool, built only when Retro68's
  `libhfs` is found. Never edit `third_party/retro68-resourcefiles`: it is
  an unmodified copy of Retro68's code.
- **Palettes** are data in `palettes/*.hex`, compiled in by CMake
  (ADR-0013). The line order is the color index: never reorder.
- **Quote `#`** in shell and CMake (`"ICN#"`): unquoted, it starts a
  comment (ADR-0012).
- **Fit Retro68:** prefer the languages, libraries and build system that
  Retro68's own host tools use, so the code can be merged there.
- Don't make design decisions silently: propose them, and record the
  agreed ones as ADRs. ADRs marked "proposed" are not final: ask before
  implementing them, and change their status to "accepted" once agreed.

## Keeping the documents current

- A new design decision, or a change to an old one, gets an ADR in
  `docs/adr/` (copy `template.md`; supersede rather than rewrite), listed
  in `docs/adr/README.md` and in section 3 of docs/DESIGN.md.
- User-visible changes go under "Unreleased" in CHANGELOG.md.
- Update docs/DESIGN.md when the architecture changes, and add a line to
  its development log for each significant step.
