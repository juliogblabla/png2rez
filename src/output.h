// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman

#ifndef PNG2REZ_OUTPUT_H
#define PNG2REZ_OUTPUT_H

#include <cstdint>
#include <string>
#include <vector>

namespace png2rez
{

// The data as Rez hexadecimal string literals, laid out like DeRez's
// output (ADR-0008): one $"..." per line, 16 bytes per line in groups of
// 2 bytes, upper case, indented by a tab.
std::string toHex(const std::vector<std::uint8_t>& data);

} // namespace png2rez

#endif
