// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman

#ifndef PNG2REZ_PALETTE_H
#define PNG2REZ_PALETTE_H

#include <array>
#include <cstddef>
#include <cstdint>

namespace png2rez
{

struct Rgb
{
    std::uint8_t r, g, b;
};

// The system's color tables, from palettes/*.hex (generated palettes.cpp).
// The index of a color is the value stored in an icon's pixels.
extern const std::array<Rgb, 2> palette2;     // 1 bit: white, black
extern const std::array<Rgb, 16> palette16;   // clut 4
extern const std::array<Rgb, 256> palette256; // clut 8

// Redmean distance: a weighted RGB distance that approximates how
// different two colors look (ADR-0006). 0 for equal colors.
int redmeanDistance(Rgb a, Rgb b);

// The index of the palette color nearest to c by redmean distance. On a
// tie, the lowest index wins.
int nearestColor(Rgb c, const Rgb* palette, std::size_t count);

} // namespace png2rez

#endif
