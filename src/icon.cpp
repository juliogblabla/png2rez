// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman

#include "icon.h"
#include "palette.h"

#include <stdexcept>

namespace png2rez
{

const std::vector<IconType>& iconTypes()
{
    static const std::vector<IconType> types = {
        {"ICON", "ICON", 32, 1, false},
        {"ICN", "ICN#", 32, 1, true},
        {"icl4", "icl4", 32, 4, false},
        {"icl8", "icl8", 32, 8, false},
        {"ics", "ics#", 16, 1, true},
        {"ics4", "ics4", 16, 4, false},
        {"ics8", "ics8", 16, 8, false},
    };
    return types;
}

const IconType* findIconType(const std::string& name)
{
    for (const IconType& type : iconTypes())
        if (name == type.name)
            return &type;
    return nullptr;
}

std::string typeList()
{
    std::string text;
    for (const IconType& type : iconTypes())
    {
        std::string name = type.name;
        if (name != type.resType)
            name += " (" + std::string(type.resType) + ")";
        name.resize(14, ' ');
        text += "  " + name + std::to_string(type.size) + "x" + std::to_string(type.size) + ", " +
                std::to_string(type.depth) + " bit" + (type.depth > 1 ? "s" : "") +
                (type.hasMask ? ", with mask" : "") + "\n";
    }
    return text;
}

namespace
{

bool isOpaque(const Image& image, int x, int y)
{
    return image.rgba[4 * (std::size_t(y) * image.width + x) + 3] >= alphaThreshold;
}

// Appends the pixels packed at `depth` bits per pixel, each row starting
// on a byte, the leftmost pixel in the highest bits.
void appendPacked(std::vector<std::uint8_t>& out, const std::vector<int>& indexes,
                  int width, int height, int depth)
{
    int perByte = 8 / depth;
    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; x += perByte)
        {
            unsigned byte = 0;
            for (int i = 0; i < perByte; ++i)
                byte = (byte << depth) | unsigned(indexes[std::size_t(y) * width + x + i]);
            out.push_back(std::uint8_t(byte));
        }
    }
}

} // namespace

std::vector<std::uint8_t> convertIcon(const Image& image, const IconType& type)
{
    if (image.width != type.size || image.height != type.size)
        throw std::runtime_error(
            "the image is " + std::to_string(image.width) + "x" + std::to_string(image.height) +
            " pixels, but " + type.resType + " needs " + std::to_string(type.size) + "x" +
            std::to_string(type.size) + " (png2rez never resizes images)");

    const Rgb* palette;
    std::size_t count;
    switch (type.depth)
    {
    case 1: palette = palette2.data(); count = palette2.size(); break;
    case 4: palette = palette16.data(); count = palette16.size(); break;
    default: palette = palette256.data(); count = palette256.size(); break;
    }

    int n = type.size;
    std::vector<int> colors(std::size_t(n) * n);
    std::vector<int> mask(std::size_t(n) * n);
    for (int y = 0; y < n; ++y)
    {
        for (int x = 0; x < n; ++x)
        {
            std::size_t i = std::size_t(y) * n + x;
            const std::uint8_t* p = &image.rgba[4 * i];
            if (isOpaque(image, x, y))
            {
                mask[i] = 1;
                colors[i] = nearestColor({p[0], p[1], p[2]}, palette, count);
            }
            else
            {
                mask[i] = 0;
                colors[i] = 0; // white, whatever the color
            }
        }
    }

    std::vector<std::uint8_t> data;
    appendPacked(data, colors, n, n, type.depth);
    if (type.hasMask)
        appendPacked(data, mask, n, n, 1);
    return data;
}

} // namespace png2rez
