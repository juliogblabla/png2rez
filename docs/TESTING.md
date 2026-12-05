# Testing

## Automated

```sh
cmake -S . -B build
cmake --build build
(cd build && ctest --output-on-failure)
```

[ADR-0014](adr/0014-tests-with-boost-test-and-ctest.md) explains the two
kinds of tests:

- **Unit tests** (`tests/unit_tests.cpp`): size checks, bit and nibble
  order, the mask and its 50% alpha threshold, color mapping (every
  palette color maps to itself; pure red is index 35 of `clut` 8), the hex
  layout, and reading PNGs.
- **Command-line tests**: every type on the images in `tests/data/`, raw
  and hex output, and errors (wrong size, unknown type or format, missing
  type, missing or non-PNG input), checking that no file is written.

## With Rez

When CMake finds Retro68's Rez, the build also makes the sample
[`samples/icon-family`](../samples/README.md): png2rez converts two PNGs
into the six resources of an icon family, and Rez includes them with
`$$read` into `build/samples/icon-family/IconFamily.bin`. A build that
finishes shows that Rez accepts png2rez's output.

## Manual: on a Mac

Whether the colors look right can only be judged on a Mac (a real one, or
an emulator). This is also the first check of the palettes
([DESIGN.md](DESIGN.md#24-palettes)).

- [ ] Copy `IconFamily.bin` from the sample to the Mac (see
      [samples/README.md](../samples/README.md)) and open it with ResEdit:
      six resources with ID 128, `ICN#`, `icl4`, `icl8`, `ics#`, `ics4`,
      `ics8`.
- [ ] Each one looks like the PNG it was made from, in its colors: red,
      green and blue are black in `ICN#`/`ics#`, yellow is white.
- [ ] Colors drawn with the system palette look exactly the same.
- [ ] The mask: the icon's outline and selected (dark) state are right.
- [ ] Compare with the same icon drawn in ResEdit, if available.
