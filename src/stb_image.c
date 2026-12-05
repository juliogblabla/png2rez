/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 Julio Gerchman
 *
 * The one place where stb_image's code is compiled (ADR-0005).
 * Only the PNG decoder is built: STBI_ONLY_PNG.
 * stb_image itself is public domain / MIT, in third_party/stb.
 */

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "stb_image.h"
