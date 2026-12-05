// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman

#ifndef PNG2REZ_IMAGE_H
#define PNG2REZ_IMAGE_H

#include <cstdint>
#include <string>
#include <vector>

namespace png2rez
{

// An image as 8-bit RGBA pixels, row by row from the top left:
// pixel (x, y) is at rgba[4 * (y * width + x)] (red, green, blue, alpha).
struct Image
{
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> rgba;
};

// Reads a PNG file. Throws std::runtime_error with a readable message if
// the file can't be read or isn't a PNG.
Image loadImage(const std::string& path);

} // namespace png2rez

#endif
