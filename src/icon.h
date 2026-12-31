// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman

#ifndef PNG2REZ_ICON_H
#define PNG2REZ_ICON_H

#include "image.h"

#include <cstdint>
#include <string>
#include <vector>

namespace png2rez
{

// A resource type png2rez can make.
struct IconType
{
    const char* name;    // on the command line: no '#' (ADR-0012)
    const char* resType; // the resource type, e.g. "ICN#"
    int size;            // width and height in pixels
    int depth;           // bits per pixel: 1, 4 or 8
    bool hasMask;        // the data is the bitmap followed by a 1-bit mask
};

// All types, in the order the help text lists them.
const std::vector<IconType>& iconTypes();

// The type with this command-line name (case-sensitive), or nullptr.
const IconType* findIconType(const std::string& name);

// One line per type, for the help text and error messages.
std::string typeList();

// Alpha at or above this is opaque: part of the mask (ADR-0007).
constexpr int alphaThreshold = 128;

// Converts an image into the data of a resource of the given type: checks
// the size, maps colors to the type's palette, and adds the mask for ICN#
// and ics#. Never resizes (ADR-0004). Transparent pixels are written as
// index 0, white (ADR-0006). Throws std::runtime_error if the size is
// wrong.
std::vector<std::uint8_t> convertIcon(const Image& image, const IconType& type);

} // namespace png2rez

#endif
