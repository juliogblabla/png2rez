/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 Julio Gerchman
 *
 * An icon family, ID 128, made by png2rez from icon-32.png and
 * icon-16.png. Rez runs in the build directory, where CMakeLists.txt
 * writes the converted files, so the names below are relative to it.
 *
 * Retro68's Rez has no `read` statement: `data` with `$$read` includes a
 * file's bytes as they are (ADR-0009).
 */

data 'ICN#' (128, "png2rez sample") { $$read("icon-ICN.bin") };
data 'icl4' (128, "png2rez sample") { $$read("icon-icl4.bin") };
data 'icl8' (128, "png2rez sample") { $$read("icon-icl8.bin") };
data 'ics#' (128, "png2rez sample") { $$read("icon-ics.bin") };
data 'ics4' (128, "png2rez sample") { $$read("icon-ics4.bin") };
data 'ics8' (128, "png2rez sample") { $$read("icon-ics8.bin") };
