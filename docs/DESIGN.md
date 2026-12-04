# png2rez: design, decisions and development log

This document describes how png2rez is built and why. It has four parts:

1. [Overview](#1-overview): what the tool does and where it runs.
2. [Architecture](#2-architecture): the parts of the tool and how they fit
   together.
3. [Decisions](#3-decisions): a summary of the choices made; the details
   are in [adr/](adr/README.md).
4. [Development log](#4-development-log): how the tool got to where it is,
   step by step.

The [tools](#5-tools) used, including the AI assistant, are listed at the
end.

Version described: none yet (December 2026: repository set up, no code).

---

## 1. Overview

png2rez is a build tool that runs on the development machine (macOS,
Linux, Windows) and converts PNG images into the icon resources of classic
Macintosh applications:

| Resource | What it is |
|---|---|
| `ICON` | 32×32, 1 bit (black and white), no mask |
| `ICN#` | 32×32, 1 bit, icon and mask |
| `icl4` | 32×32, 4 bits (16 colors) |
| `icl8` | 32×32, 8 bits (256 colors) |
| `ics#` | 16×16, 1 bit, icon and mask |
| `ics4` | 16×16, 4 bits |
| `ics8` | 16×16, 8 bits |

Colors are remapped to the Mac's standard 16-color and 256-color
palettes.

**Why:** icons are edited today in classic resource editors (ResEdit,
Resorcerer) on an emulated Mac, or written by hand as hexadecimal data in
Rez files. Neither fits a modern workflow. With png2rez, icons are drawn
with modern tools, committed as PNG files (readable, diffable, previewed by
GitHub), and converted during the build.

**Goal:** to be integrated into [Retro68](https://github.com/autc04/Retro68),
next to its `Rez` tool, so that a Retro68 CMake project can list PNG files
as sources of its resources. This goal shapes the choices: same license
([ADR-0002](adr/0002-license-gpl-3.0-or-later.md)), and tools, language and
build system that fit Retro68's.

---

## 2. Architecture

Not designed yet. The questions to answer (each will get an ADR):

- **Language and build:** Retro68's host tools are C++ with CMake.
- **PNG decoding:** which library, with a GPL-3.0-compatible license.
- **Output format:** a Rez source file (`.r`) for Retro68's Rez, a binary
  resource file, or both; reuse of Retro68's `ResourceFiles` library.
- **Command line:** one PNG per icon size and depth, or a naming
  convention that groups them into an icon family.
- **Colors:** how to map to the standard palettes (exact match, nearest
  color, dithering), and how to make the 1-bit icon and the mask from
  the alpha channel.
- **Integration:** a CMake function for Retro68 projects, and tests.

---

## 3. Decisions

| Decision | Summary | ADR |
|---|---|---|
| Record decisions | One MADR file per decision in `docs/adr/` | [0001](adr/0001-record-decisions-as-adrs.md) |
| License | GPL-3.0-or-later, like Retro68 | [0002](adr/0002-license-gpl-3.0-or-later.md) |

---

## 4. Development log

1. **Repository set up** (December 2026): README, license, changelog,
   this document, ADRs and notes for AI assistants, following the layout of
   the author's piscsi-client-mac project.

---

## 5. Tools

- [Retro68](https://github.com/autc04/Retro68): the cross-compiler for
  classic Mac OS that png2rez is meant to join.
- [Claude Code](https://claude.com/claude-code), an AI coding assistant,
  helped set up the repository and write the documents.
