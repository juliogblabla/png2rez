# png2rez

Convert PNG images into icon resources compiled into classic Macintosh
applications. Integrated with [Retro68](https://github.com/autc04/Retro68).

Edit your icons with modern tools, commit the PNG files into your
repository, and convert them seamlessly as part of your build into `ICON`,
`ICN#`, `ics#`, `icl4`, `icl8`, `ics4` and `ics8` resources. Colors are
remapped to the Mac's default 16-color and 256-color palettes.

Already have icons in a classic application?
[`rez2png`](#extracting-icons-rez2png) extracts them into PNG files.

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

In a Retro68 application, the whole flow looks like this:

**1. Draw the icons as PNG files**, one for each size and color depth, or
one for each size and let png2rez reduce the colors.

<img src="docs/images/screenshot-01-png-icons.png" width="720" alt="A Finder window with 18 PNG files: the app, prefs and strip icons, each at 16 and 32 pixels in 1, 4 and 8 bits">

**2. List them in `CMakeLists.txt`**, so that the build converts them.

<img src="docs/images/screenshot-02-cmakelists.png" width="720" alt="CMakeLists.txt including png2rez.cmake and calling png2rez_convert once for each PNG file and resource type">

**3. Include the converted files in a `.r` file**, which Rez compiles into
the application's resources.

<img src="docs/images/screenshot-03-rez.png" width="600" alt="bundle.r reading each converted .bin file into an ICN#, icl4, icl8, ics#, ics4 or ics8 resource, followed by the FREF and BNDL resources">

**4. The icons are in the application**, here opened in ResEdit on an
emulated Mac.

<img src="docs/images/screenshot-04-resedit-bndl.png" width="720" alt="ResEdit showing the application's BNDL resource, with the black and white, 16-color and 256-color icons in both sizes for the APPL, TEXT and sdev file types">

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

## Extracting icons: rez2png

`rez2png` does the opposite: it extracts the icons of an existing
application or resource file into PNG files, with their masks as
transparency.

```sh
rez2png MyApp.bin -l                      # list the icons
rez2png MyApp.bin -o icons                # icons/MyApp-128-icl8.png, ...
rez2png MyApp.bin -o icons -t icl8 -i 128 # only this one
```

It reads MacBinary II and III (`.bin`), AppleSingle (`.as`) and AppleDouble
files and, on macOS, files with a resource fork; not MacBinary I. It never
replaces a PNG unless you add `--overwrite`. Icons in compressed resources,
found in some of Apple's software, are skipped with a warning.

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

The tools are `build/png2rez` and `build/rez2png`. rez2png also needs
Boost.Filesystem and a Retro68 build, for its `libhfs`; without them CMake
says that it is skipped. If Retro68 is not in `~/Retro68-build`, set
`HFS_INCLUDE_DIR` and `HFS_LIBRARY`. If CMake finds Retro68's Rez, the build also
makes the [samples](samples/README.md), such as a resource file with an
icon family to open in ResEdit. See [docs/TESTING.md](docs/TESTING.md).

## Status

Early development: the command-line tools work (version 0.1.0, not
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
