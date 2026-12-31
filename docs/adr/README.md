# Architecture Decision Records

Each file records one decision: its context, the options considered, what
was chosen and why, and the consequences. The format is a trimmed-down
[MADR](https://adr.github.io/madr) (see
[ADR-0001](0001-record-decisions-as-adrs.md)).

To add one, copy [template.md](template.md) to the next number. Don't
rewrite an accepted decision: write a new ADR that supersedes it, and
change the old one's status to "superseded by ADR-NNNN". Add it to the
table below. A "proposed" ADR is not final until the
author accepts it.

| ADR | Decision | Status |
|---|---|---|
| [0001](0001-record-decisions-as-adrs.md) | Record decisions as ADRs | accepted |
| [0002](0002-license-gpl-3.0-or-later.md) | License under GPL-3.0-or-later, like Retro68 | accepted |
| [0003](0003-one-resource-per-run-cli.md) | A command-line tool that converts one resource per run | accepted |
| [0004](0004-any-png-for-any-type.md) | Any PNG for any resource type: one per size, or one per depth | accepted |
| [0005](0005-decode-with-stb-image.md) | Decode PNGs with stb_image, from a git submodule | accepted |
| [0006](0006-nearest-color-redmean.md) | Map colors to the system palettes by nearest color (redmean) | accepted |
| [0007](0007-mask-from-alpha.md) | Make the mask from the alpha channel, opaque at 50% | accepted |
| [0008](0008-output-formats-raw-and-hex.md) | Output formats: raw (default) and hex | accepted |
| [0009](0009-include-with-rez-read-function.md) | Include generated data with Rez's `$$read`, by name in Rez's directory | accepted |
| [0010](0010-cmake-helper.md) | A CMake module; png2rez built from a git submodule | accepted |
| [0011](0011-language-and-build.md) | Write png2rez in C++ with Boost, and build it with CMake | accepted |
| [0012](0012-type-names-without-pound-sign.md) | Write `ICN#` and `ics#` as `ICN` and `ics` on the command line | accepted |
| [0013](0013-palettes-as-data-files.md) | Keep the palettes as data files, compiled in by CMake | proposed |
| [0014](0014-tests-with-boost-test-and-ctest.md) | Test with Boost.Test and CTest | proposed |
| [0015](0015-pict-pictures.md) | PICT pictures: one pixel-image opcode, system palettes, chosen depth, mask region | proposed |
| [0016](0016-rez2png-extract-icons.md) | rez2png: extract icons from a resource fork into PNG files | accepted |
