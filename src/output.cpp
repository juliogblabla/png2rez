// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman

#include "output.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>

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

void writeOutput(const std::string& path, const std::string& bytes)
{
    if (path.empty() || path == "-")
    {
        std::cout.write(bytes.data(), std::streamsize(bytes.size()));
        std::cout.flush();
        return;
    }
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) // not opened: whatever is there is not ours to remove
        throw std::runtime_error("can't write " + path);
    out.write(bytes.data(), std::streamsize(bytes.size()));
    if (out)
        out.close();
    if (!out)
    {
        std::remove(path.c_str());
        throw std::runtime_error("can't write " + path);
    }
}

} // namespace png2rez
