---
status: accepted
date: 2026-12-31
---

# ADR-0016: rez2png: extract icons from a resource fork into PNG files

## Context and problem

png2rez turns PNGs into icon resources. The inverse tool, rez2png, reads a
Macintosh file with a resource fork (MacBinary first) and writes its icons
as PNGs, so that existing applications' icons can be moved into a source
repository. The author's starting idea: use Retro68's `ResourceFile` class
to read the file, stb's `stb_image_write.h` to write the PNGs, and find
each family's mask before converting its color icons. What has to be
decided: whether to use that code and how to get it, how masks are found,
what the command line looks like, and what to do with icons that don't
convert cleanly.

### What was checked (December 2026)

A throwaway prototype was run on Retro68's code (`b60aefc7c0`) and on the
351 resource forks of a System 7.5.3 disk and a small shared disk: 3065
icons of the seven types.

- **The conversion works.** Of the 2902 icons that are not compressed,
  2791 went to PNG and back through png2rez's own code to **identical
  bytes**. The other 111 differ only in pixels outside the mask, which
  png2rez always writes as white (ADR-0006).
- **The mask needs no first pass.** Retro68's `Resources` class loads the
  whole fork into a `std::map` keyed by type and ID. While converting
  `icl8` 128, the mask is one lookup: `ICN#` 128. The loop can be simple.
- **`ResourceFile` has problems for this use:**
  - It rejects **MacBinary I** files, which have no CRC. A ResEdit 2.1.3
    download is one; its fork reads correctly once the check is skipped.
  - It can read no disk image (`.dsk`), only write one. For that, it needs
    `libhfs`; it also needs `boost::filesystem`.
  - A truncated file reads "successfully" with no resources. A damaged
    length throws an exception or allocates gigabytes.
  - In return it already reads other formats: a native file on macOS and
    an AppleDouble pair were read correctly in a test.
  - The library is internal to Retro68's build: neither it nor its headers
    are installed in `toolchain/`.
- **The parser under it is separable.** `ResourceFork`, `ResType` and
  `BinaryIO` (373 lines, GPL-3.0-or-later) use only the standard library.
- **`stb_image_write.h`** is already in the stb submodule, and the tests
  already use it. It writes RGBA but not indexed PNGs. `stbi_write_png`
  doesn't report a failed write (a full disk, for example), but
  `stbi_write_png_to_func` lets us do the writing and check it.
- **Real files are untidy:**

  | Case | Icons |
  |---|---|
  | Compressed resource (attribute bit 0; System 7 `dcmp`) | 163 of 3065 (5%), for example in SimpleText |
  | Color icon with no usable mask resource | 22 of 2902, 18 or more of them in ResEdit |
  | Color or black pixels outside the mask | 111 of 2902 |
  | All-zero mask | 11 masks, every one a blank placeholder icon |
  | Wrong data size | none |

## Considered options

Reading the file:
- **R1. Retro68's `ResourceFile`**, copied or linked: all its formats, but the
  problems above, and `libhfs` and `boost::filesystem` for everyone who
  builds png2rez, including through `ExternalProject_Add` (ADR-0010)
- R2. Retro68's fork parser only (`ResourceFork`, `ResType`,
  `BinaryIO`), copied, with a small MacBinary reader of our own
- R3. Retro68 as a git submodule: about 690 MB of history for 373 lines
- R4. hfsutils' `librsrc`: installed by Retro68, but it reads a bare fork
  only, and needs a Retro68 build
- R5. A parser of our own: no copied code, but it repeats R2's work

Where it lives:
- **T1. A second program, `rez2png`, in this repository**, sharing
  `png2rez_core` (types, palettes)
- T2. A mode of png2rez (`png2rez --extract`): one program, but its options
  (`-t` required, one output) mean the opposite
- T3. A separate repository: would duplicate the palettes and types

What one run writes:
- **O1. One PNG per icon resource**
- O2. One PNG per size, from the deepest icon only: matches the usual
  workflow (ADR-0004), but loses hand-drawn 1- and 4-bit versions
- O3. One icon per run, chosen by type and ID, like ADR-0003: a shell loop
  is needed for the main use

## Decision

Chosen: **R1, T1 and O1** (accepted by the author, 2026-12-31).

### Reading

- `ResourceFile` reads the file, with its own detection of the format:
  `.bin` is MacBinary and `.as` AppleSingle; AppleDouble is recognized by
  its contents; on macOS anything else is read as a native file with a
  resource fork.
- Retro68's `ResourceFiles` library (eight source files, about 1030 lines)
  is **copied** into `third_party/retro68-resourcefiles`, unmodified, with
  its origin and commit in a README. Linking a Retro68 checkout instead
  would tie the build to its source and build directories, because the
  library isn't installed. When rez2png moves into Retro68, it links the
  original and the copy goes away.
- **rez2png is built only when its libraries are found:**
  `boost::filesystem`, and `libhfs` with `hfs.h`, which Retro68 installs in
  `toolchain/`. CMake looks next to Rez, as for the samples, and otherwise
  says that rez2png is skipped. png2rez's own requirements don't change.
- The CMake module (ADR-0010) turns rez2png off, with an option
  `PNG2REZ_BUILD_REZ2PNG`, when it builds png2rez for another project.
- Exceptions from the parser become an error message. A file with no
  resources at all gets its own message, saying that it may be damaged or
  in a format that wasn't recognized, since `ResourceFile` can't tell.
- **MacBinary I files are refused** (chosen by the author, 2026-12-31).
  `ResourceFile` rejects them because they have no CRC, and Retro68 stays
  unchanged. When it can't read a `.bin` file, rez2png says that the file
  is damaged or not MacBinary II or III, and that a MacBinary I file must
  be converted first.

### Command line

```sh
rez2png INPUT [-o DIRECTORY] [-t TYPE ...] [-i ID ...] [-l] [--overwrite]
```

- Without `-t` and `-i`, every icon of the seven types is written. Type
  names are png2rez's (ADR-0012): `-t icl8 -t ics8`.
- Files are named `<input name>-<ID>-<TYPE>.png`, for example
  `SimpleText-128-icl8.png`. Resource names are not used: they can be
  missing, repeated, or hold characters a file system refuses. `-l`
  (`--list`) shows them, and writes nothing.
- An existing PNG is an error unless `--overwrite` is given: it may have been
  edited since. This is checked before writing anything.
- The exit status is 1 if the file can't be read or has no matching icon.
  Skipped icons are warnings, with status 0.

### Conversion

- Palette indexes become the system palettes' colors, as 8-bit RGBA.
- The alpha is 255 inside the mask and 0 outside: `ICN#` for `icl4` and
  `icl8`, `ics#` for `ics4` and `ics8`, with the same ID. `ICON` has no
  mask and is opaque.
- **No usable mask** (missing, compressed, or the wrong size): the icon is
  written opaque, with a warning. The other size's mask is not scaled, and
  no mask is guessed from the drawing.
- **Pixels outside the mask keep their color**, with alpha 0. Nothing the
  file had is lost, although png2rez will write them as white.
- **Compressed icons are skipped**, with a warning naming each one. The
  decompressors are a project of their own.
- `SICN`, `icm#`/`icm4`/`icm8`, `cicn` and `icns` are not converted:
  png2rez can't make them either.

### Tests

Unit tests build a small MacBinary file and its fork by hand (ADR-0014):
each type, a family with a mask, a missing mask, a compressed icon,
a bad CRC, a truncated file, and MacBinary I (refused, with its message).
A round-trip test runs rez2png and then png2rez on the result and compares
the bytes.

## Consequences

- Good: little code of our own: Retro68's code reads the file, and it
  handles more formats than MacBinary.
- Good: no new dependency for png2rez or the projects that build it.
- Bad: rez2png needs `libhfs` and `boost::filesystem`, although it never
  writes a disk image, so in practice it needs a Retro68 build.
- Bad: a MacBinary file without the `.bin` extension is not recognized,
  and a truncated file can't be told from one without resources.
- Bad: MacBinary I files, still found among old downloads, must be
  converted first.
- Good: the palettes and types exist once, so the tools can't disagree.
- Good: together they test each other, on real icons.
- Bad: copied code, which must be compared with Retro68's when it changes.
  It gives warnings under our flags, so it is compiled without them,
  like stb.
- Bad: icons in compressed resources, common in Apple's own software, need
  to be decompressed on a Mac first (for example with ResEdit).
- Bad: a family gives up to six PNGs, often more than a project keeps.
- Bad: "rez" suggests Rez source (`.r`), but the input is a compiled
  resource file. The name is kept because it mirrors png2rez.
- Open: the palettes' four unverified entries (DESIGN.md section 2.4).
  png2rez only compares with them, but rez2png **writes them into files**,
  so they matter more. The disk's files have no `clut` 4 or 8 to compare
  with; they are probably in the ROM.
