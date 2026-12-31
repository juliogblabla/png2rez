// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman

#include "extract.h"
#include "palette.h"

#include "stb_image_write.h"

#include <stdexcept>

namespace png2rez
{

namespace
{

// Pixel i of packed data: rows have no padding, and the leftmost pixel is
// in the highest bits.
unsigned pixelAt(const std::string& data, int depth, std::size_t i)
{
    std::size_t bit = i * depth;
    unsigned byte = static_cast<unsigned char>(data[bit / 8]);
    return (byte >> (8 - depth - bit % 8)) & ((1u << depth) - 1);
}

void appendBytes(void* context, void* data, int size)
{
    static_cast<std::string*>(context)->append(static_cast<const char*>(data), std::size_t(size));
}

} // namespace

std::size_t iconDataSize(const IconType& type)
{
    std::size_t size = std::size_t(type.size) * type.size * type.depth / 8;
    return type.hasMask ? 2 * size : size;
}

Image extractIcon(const std::string& data, const IconType& type, const std::string& mask)
{
    std::size_t pixels = std::size_t(type.size) * type.size;
    if (data.size() != iconDataSize(type))
        throw std::runtime_error("the data has " + std::to_string(data.size()) + " bytes, but " +
                                 type.resType + " needs " + std::to_string(iconDataSize(type)));
    if (!mask.empty() && mask.size() != pixels / 8)
        throw std::runtime_error("the mask has the wrong size");

    const Rgb* palette;
    switch (type.depth)
    {
    case 1: palette = palette2.data(); break;
    case 4: palette = palette16.data(); break;
    default: palette = palette256.data(); break;
    }

    Image image;
    image.width = image.height = type.size;
    image.rgba.reserve(4 * pixels);
    for (std::size_t i = 0; i < pixels; ++i)
    {
        Rgb color = palette[pixelAt(data, type.depth, i)];
        bool opaque = mask.empty() || pixelAt(mask, 1, i);
        image.rgba.insert(image.rgba.end(),
                          {color.r, color.g, color.b, std::uint8_t(opaque ? 255 : 0)});
    }
    return image;
}

std::string encodePng(const Image& image)
{
    // Not stbi_write_png: it doesn't report a failed write.
    std::string png;
    if (!stbi_write_png_to_func(appendBytes, &png, image.width, image.height, 4,
                                image.rgba.data(), image.width * 4))
        throw std::runtime_error("can't encode the PNG");
    return png;
}

} // namespace png2rez
