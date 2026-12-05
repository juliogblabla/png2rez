// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman

#include "image.h"

#include "stb_image.h"

#include <memory>
#include <stdexcept>

namespace png2rez
{

Image loadImage(const std::string& path)
{
    int width, height, channelsInFile;
    // Ask for 4 channels: stb_image converts gray, palette and RGB images
    // to RGBA, and 16-bit images to 8 bits.
    std::unique_ptr<stbi_uc, void (*)(void*)> pixels(
        stbi_load(path.c_str(), &width, &height, &channelsInFile, 4),
        stbi_image_free);
    if (!pixels)
        throw std::runtime_error("can't read " + path + ": " + stbi_failure_reason());

    Image image;
    image.width = width;
    image.height = height;
    image.rgba.assign(pixels.get(), pixels.get() + std::size_t(width) * height * 4);
    return image;
}

} // namespace png2rez
