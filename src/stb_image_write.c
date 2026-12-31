/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 Julio Gerchman
 *
 * The one place where stb_image_write's code is compiled: rez2png writes
 * PNGs with it (ADR-0016), and the tests make their images.
 * stb_image_write itself is public domain / MIT, in third_party/stb.
 */

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
