// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman

#include "output.h"

namespace png2rez
{

std::string toHex(const std::vector<std::uint8_t>& data)
{
    static const char digits[] = "0123456789ABCDEF";
    std::string text;
    for (std::size_t line = 0; line < data.size(); line += 16)
    {
        text += "\t$\"";
        for (std::size_t i = line; i < data.size() && i < line + 16; ++i)
        {
            if (i > line && (i - line) % 2 == 0)
                text += ' ';
            text += digits[data[i] >> 4];
            text += digits[data[i] & 0x0f];
        }
        text += "\"\n";
    }
    return text;
}

} // namespace png2rez
