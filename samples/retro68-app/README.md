# retro68-app

A Retro68 application whose icon is made by png2rez during the build. It
shows how another project uses png2rez as a git submodule (ADR-0010):

- `CMakeLists.txt` includes png2rez's CMake module and calls
  `png2rez_convert` for `icons/app-32.png` and `icons/app-16.png`. The
  module builds png2rez for this computer first, as a separate project.
- `app.r` includes the converted files with `$$read` (ADR-0009), and has
  the resources the Finder needs to show an application's icon: the
  signature resource (`'P2RZ'`, the creator code given to
  `add_application`), `FREF` and `BNDL`, as in
  [ssheven](https://github.com/cy384/ssheven).
- `main.c` shows an alert and quits.

It is a separate CMake project, configured with Retro68's toolchain file.
png2rez's own build builds it (into `build/samples/retro68-app/`) when it
finds Retro68, see [../README.md](../README.md). To build it on its own:

```sh
cmake -S samples/retro68-app -B build-app \
  -DCMAKE_TOOLCHAIN_FILE=$HOME/Retro68-build/toolchain/m68k-apple-macos/cmake/retro68.toolchain.cmake
cmake --build build-app
```

Retro68 writes the application as `IconSample.bin` (MacBinary),
`IconSample.dsk` (an HFS disk image with the application) and
`IconSample.APPL`. Copy it to the Mac as in [../README.md](../README.md)
and look at its icon in the Finder.

## Screenshot

`IconSample` opened with ResEdit in QEMU, running System 7.5.3: the
`BNDL` resource (signature `P2RZ`, file type `APPL` with its Finder
icons), and the icon family made by png2rez in ResEdit's icon editor,
showing the `icl8` icon and the other members of the family.

![ResEdit showing IconSample's BNDL resource with signature P2RZ, and the icon family editor with the icl8 icon and its ICN#, ics#, icl4, ics4, ics8 and mask views](../../docs/images/screenshot-iconsample-resedit-bndl.png)

## In your own project

1. Add png2rez as a git submodule, with its own submodule:

   ```sh
   git submodule add https://github.com/juliogblabla/png2rez.git third_party/png2rez
   git submodule update --init --recursive
   ```

2. In `CMakeLists.txt`, before `add_application`, include the module and
   convert your PNGs; after it, add the converted files as dependencies
   of your `.r` file's Rez step:

   ```cmake
   include(third_party/png2rez/cmake/png2rez.cmake)
   png2rez_convert(INPUT icons/app-32.png NAME app TYPES ICN icl4 icl8 OUTPUTS icon_files)
   png2rez_convert(INPUT icons/app-16.png NAME app TYPES ics ics4 ics8 OUTPUTS icon_files)

   add_application(MyApp CREATOR "MYAP" main.c app.r)

   add_custom_command(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/app.r.rsrc.bin
                      DEPENDS ${icon_files} APPEND)
   ```

3. In `app.r`, include the files by name, and add signature, `FREF` and
   `BNDL` resources for your creator code (see this sample's `app.r`).

The module's options are described at the top of
[`cmake/png2rez.cmake`](../../cmake/png2rez.cmake).
