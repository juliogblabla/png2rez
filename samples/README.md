# Samples

Examples of png2rez in a build with Retro68's Rez. They are built with
png2rez itself (`cmake --build build`) when CMake finds Rez: in the `PATH`
or in `~/Retro68-build/toolchain/bin`. Otherwise CMake says the samples
are skipped; point it to Rez with
`cmake -S . -B build -DREZ=/path/to/Retro68-build/toolchain/bin/Rez`.
To leave the samples out, use `-DPNG2REZ_BUILD_SAMPLES=OFF`.

## icon-family

A resource file with one icon family (ID 128, all six resources), for
looking at png2rez's output on a Mac.

| File | What it is |
|---|---|
| `icon-32.png`, `icon-16.png` | The icon, one PNG per size (ADR-0004). Replace them with your own drawings to try them. |
| `icon-family.r` | Includes the converted files with `data 'TYPE' (128) { $$read("...") };` (ADR-0009). |
| `CMakeLists.txt` | Runs png2rez six times (`ICN`, `icl4`, `icl8` from the 32×32 PNG; `ics`, `ics4`, `ics8` from the 16×16 one), then Rez. |

The result is `build/samples/icon-family/IconFamily.bin`: a MacBinary file
(type `rsrc`, creator `RSED`) whose resource fork holds the icons.
Changing a PNG or the `.r` file rebuilds it.

The included PNGs are the command-line tests' images: a transparent
border of 2 pixels, then red, green, blue and yellow quarters, with a
black band on the right of the yellow one.

### Looking at it on a Mac

1. Copy the file to the Mac's disk. With hfsutils (part of Retro68),
   into an HFS disk image while the emulator is **not running**; the
   number is the HFS partition in the image (1 for the first):

   ```sh
   ~/Retro68-build/toolchain/bin/hmount path/to/disk.img 1
   ~/Retro68-build/toolchain/bin/hcopy -m build/samples/icon-family/IconFamily.bin :
   ~/Retro68-build/toolchain/bin/humount
   ```

   `-m` decodes MacBinary, so the file arrives with its resource fork,
   type and creator. Any other way to bring a MacBinary file to the Mac
   works too (for example decoding it there with MacBinary or StuffIt).

2. Open `IconFamily` with ResEdit (its creator is ResEdit's, so a
   double-click opens it) and open the icon resources to see each depth.

See [docs/TESTING.md](../docs/TESTING.md) for what to check.

### Note

How a `.r` file finds png2rez's files in a project is not decided yet
(ADR-0009, ADR-0010). This sample runs Rez in the build directory, where
the converted files are, and lists the dependencies itself: the CMake
helper of ADR-0010 is meant to do that for projects.
