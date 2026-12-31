// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman

#ifndef PNG2REZ_EXTRACT_H
#define PNG2REZ_EXTRACT_H

#include "icon.h"
#include "image.h"

#include <cstddef>
#include <string>

namespace png2rez
{

// The size in bytes of a resource of this type, mask included.
std::size_t iconDataSize(const IconType& type);

// The inverse of convertIcon (ADR-0016): turns the data of an icon
// resource into an image, with the colors of the type's palette. `mask` is
// a 1-bit mask of the icon's size (the second half of an ICN# or ics#);
// pixels outside it get alpha 0 and keep their color. With an empty mask
// the image is opaque. Throws std::runtime_error if a size is wrong.
Image extractIcon(const std::string& data, const IconType& type, const std::string& mask);

// The image as a PNG file, 8-bit RGBA. Throws std::runtime_error.
std::string encodePng(const Image& image);

} // namespace png2rez

#endif
