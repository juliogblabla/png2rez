# png2rez

Convert PNG images into icon resources compiled into classic Macintosh
applications. Integrated with [Retro68](https://github.com/autc04/Retro68).

Edit your icons with modern tools, commit the PNG files into your
repository, and convert them seamlessly as part of your build into `ICON`,
`ICN#`, `ics#`, `icl4`, `icl8`, `ics4` and `ics8` resources. Colors are
remapped to the Mac's default 16-color and 256-color palettes.

## Why

Modern tools make PNG files easy to draw, commit, preview and compare,
but the classic Macintosh toolchain only takes icons as resources in very
specific formats and palettes. Until now, that meant drawing them in
ResEdit on an emulated Mac, or keeping them as hexadecimal data in `.r`
files that nobody can review as images. png2rez keeps the PNGs as the
source and makes the resources during the build.

## How it works

```sh
png2rez myicon-16.png -t ics8 -o myicon-ics8.bin
```

checks that the image is 16×16, maps its colors to the system's 256-color
palette, and writes the data of an `ics8` resource. A `.r` file then
includes it:

```
data 'ics8' (128) { $$read("myicon-ics8.bin") };
```

The types are `ICON`, `ICN` (for `ICN#`), `icl4`, `icl8`, `ics` (for
`ics#`), `ics4` and `ics8`. With `-f hex`, png2rez writes Rez `$"..."`
lines to paste into a `data` statement instead. `png2rez --help` lists
the options. Images are never resized: draw a 32×32 and a 16×16 PNG.

## Using png2rez in your Retro68 application

1. Add png2rez as a git submodule:

   ```sh
   git submodule add https://github.com/juliogblabla/png2rez.git third_party/png2rez
   git submodule update --init --recursive
   ```

2. In `CMakeLists.txt`, convert your PNGs (png2rez itself is built
   automatically for your computer) and make Rez depend on the results:

   ```cmake
   include(third_party/png2rez/cmake/png2rez.cmake)
   png2rez_convert(INPUT icons/app-32.png NAME app TYPES ICN icl4 icl8 OUTPUTS icon_files)
   png2rez_convert(INPUT icons/app-16.png NAME app TYPES ics ics4 ics8 OUTPUTS icon_files)

   add_application(MyApp CREATOR "MYAP" main.c app.r)
   add_custom_command(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/app.r.rsrc.bin
                      DEPENDS ${icon_files} APPEND)
   ```

3. In `app.r`, include the converted files:

   ```
   data 'ICN#' (128) { $$read("app-ICN.bin") };
   data 'icl8' (128) { $$read("app-icl8.bin") };   /* ...and icl4, ics#, ics4, ics8 */
   ```

   For the Finder to show it as the application's icon, also add a
   signature resource, `FREF` and `BNDL` for your creator code.

[samples/retro68-app](samples/retro68-app/README.md) is a complete
application doing all of this; [docs/DESIGN.md](docs/DESIGN.md) has the
full design.

## Building

You need CMake, a C++17 compiler and Boost (as for Retro68). Clone with
the stb submodule:

```sh
git clone --recursive https://github.com/juliogblabla/png2rez.git
cd png2rez
cmake -S . -B build
cmake --build build
(cd build && ctest)
```

The tool is `build/png2rez`. If CMake finds Retro68's Rez, the build also
makes the [samples](samples/README.md), such as a resource file with an
icon family to open in ResEdit. See [docs/TESTING.md](docs/TESTING.md).

## Status

Early development: the command-line tool works (version 0.1.0, not
released), and so does the CMake module for Retro68 projects.
See [CHANGELOG.md](CHANGELOG.md).

## Documentation

- [docs/DESIGN.md](docs/DESIGN.md): overview, architecture and development
  log.
- [docs/adr/](docs/adr/README.md): architecture decision records, the
  reasons behind each design choice.

## License

png2rez is free software, licensed under the
[GNU General Public License, version 3 or later](LICENSE), the same license
as Retro68 (see [ADR-0002](docs/adr/0002-license-gpl-3.0-or-later.md)).

The resource files that png2rez generates from your images are yours: the
license does not apply to them or to the applications that use them.

Copyright © 2026 Julio Gerchman.
