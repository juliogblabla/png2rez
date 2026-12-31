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

// Writes all the bytes to a file, or to the standard output if path is
// empty or "-". A failed write to the standard output is not
// reported. Throws std::runtime_error if a file can't be written: one that
// can't be opened for writing is left as it was; one that was opened but
// couldn't be written completely is removed.
void writeOutput(const std::string& path, const std::string& bytes);

} // namespace png2rez

#endif
