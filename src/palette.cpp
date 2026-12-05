// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman

#include "palette.h"

namespace png2rez
{

// 1-bit icons: bit 0 is white, bit 1 is black.
const std::array<Rgb, 2> palette2 = {{{0xff, 0xff, 0xff}, {0x00, 0x00, 0x00}}};

int redmeanDistance(Rgb a, Rgb b)
{
    // The "redmean" approximation (Thiadmer Riemersma, compuphase.com):
    // weights the red and blue differences by the mean red level, in
    // integer arithmetic. Returns the squared distance.
    int rmean = (int(a.r) + int(b.r)) / 2;
    int dr = int(a.r) - int(b.r);
    int dg = int(a.g) - int(b.g);
    int db = int(a.b) - int(b.b);
    return (((512 + rmean) * dr * dr) >> 8) + 4 * dg * dg + (((767 - rmean) * db * db) >> 8);
}

int nearestColor(Rgb c, const Rgb* palette, std::size_t count)
{
    int best = 0;
    int bestDistance = redmeanDistance(c, palette[0]);
    for (std::size_t i = 1; i < count && bestDistance > 0; ++i)
    {
        int d = redmeanDistance(c, palette[i]);
        if (d < bestDistance)
        {
            best = int(i);
            bestDistance = d;
        }
    }
    return best;
}

} // namespace png2rez
