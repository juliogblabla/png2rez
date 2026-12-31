// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman
//
// Builds small Macintosh files for the rez2png tests, byte by byte from
// the formats in Inside Macintosh ("Resource File Format") and the
// MacBinary II and III specifications, not with Retro68's code.

#ifndef PNG2REZ_TESTS_MAC_FILE_H
#define PNG2REZ_TESTS_MAC_FILE_H

#include <cstdint>
#include <string>
#include <vector>

namespace macfile
{

struct Res
{
    std::string type;
    int id;
    std::string data;
    std::string name;
    int attributes;
};

inline std::string be(std::uint32_t value, int bytes)
{
    std::string s;
    while (bytes-- > 0)
        s += char((value >> (8 * bytes)) & 0xff);
    return s;
}

// A resource fork: a 256-byte header area, the data (each with its
// length), then the map. Every resource gets a type entry of its own,
// which the format allows and keeps this simple.
inline std::string fork(const std::vector<Res>& resources)
{
    std::string data, types, refs, names;
    std::uint32_t refStart = std::uint32_t(2 + 8 * resources.size());
    for (const Res& r : resources)
    {
        types += r.type + be(0, 2) + be(std::uint32_t(refStart + refs.size()), 2);
        refs += be(std::uint32_t(r.id), 2);
        refs += r.name.empty() ? be(0xffff, 2) : be(std::uint32_t(names.size()), 2);
        refs += be(std::uint32_t(r.attributes), 1) + be(std::uint32_t(data.size()), 3) + be(0, 4);
        if (!r.name.empty())
            names += be(std::uint32_t(r.name.size()), 1) + r.name;
        data += be(std::uint32_t(r.data.size()), 4) + r.data;
    }
    std::string lists = be(std::uint32_t(resources.size() - 1), 2) + types + refs;
    // The map: 24 bytes of copies and attributes, the offsets of the type
    // list (28) and the name list, then the lists.
    std::string map = std::string(24, '\0') + be(28, 2) +
                      be(std::uint32_t(28 + lists.size()), 2) + lists + names;
    std::string header = be(256, 4) + be(std::uint32_t(256 + data.size()), 4) +
                         be(std::uint32_t(data.size()), 4) + be(std::uint32_t(map.size()), 4);
    header.resize(256, '\0');
    return header + data + map;
}

// CRC-16 with polynomial 1021 (XMODEM), as MacBinary II uses.
inline std::uint32_t crc(const std::string& bytes)
{
    std::uint32_t c = 0;
    for (unsigned char b : bytes)
    {
        c ^= std::uint32_t(b) << 8;
        for (int i = 0; i < 8; ++i)
            c = (c & 0x8000) ? ((c << 1) ^ 0x1021) & 0xffff : (c << 1) & 0xffff;
    }
    return c;
}

// A MacBinary file with a 5-byte data fork; MacBinary I has no CRC.
inline std::string macBinary(const std::string& resourceFork, bool version1 = false)
{
    std::string dataFork = "hello";
    std::string h = be(0, 1) + be(4, 1) + "Test";
    h.resize(65, '\0');
    h += "rsrcRSED";
    h.resize(83, '\0');
    h += be(std::uint32_t(dataFork.size()), 4) + be(std::uint32_t(resourceFork.size()), 4);
    h.resize(124, '\0');
    h += be(version1 ? 0 : crc(h), 2) + be(0, 2);
    dataFork.resize(128, '\0');
    std::string file = h + dataFork + resourceFork;
    file.resize((file.size() + 127) / 128 * 128, '\0');
    return file;
}

// The icons of the test file. Every pixel pattern is simple enough to
// work out by hand:
// - the 16x16 mask is the left half (FF00 on each row), the 32x32 one the
//   left quarter (FF000000);
// - ICN# and ics# are black inside the mask;
// - icl4/ics4 are index 3 (red) and icl8/ics8 index 35 (pure red) inside
//   the mask, white outside, so png2rez makes the same bytes again.
inline std::string rows(int count, const std::string& row)
{
    std::string s;
    while (count-- > 0)
        s += row;
    return s;
}

inline std::string maskLarge() { return rows(32, std::string("\xff\0\0\0", 4)); }
inline std::string maskSmall() { return rows(16, std::string("\xff\0", 2)); }
inline std::string icl4() { return rows(32, std::string(4, '\x33') + std::string(12, '\0')); }
inline std::string icl8() { return rows(32, std::string(8, '\x23') + std::string(24, '\0')); }
inline std::string ics4() { return rows(16, std::string(4, '\x33') + std::string(4, '\0')); }
inline std::string ics8() { return rows(16, std::string(8, '\x23') + std::string(8, '\0')); }

inline std::vector<Res> family(int id)
{
    return {{"icl8", id, icl8(), "", 0}, // before its mask, on purpose
            {"icl4", id, icl4(), "", 0},
            {"ICN#", id, maskLarge() + maskLarge(), "A \"name\"\xa5", 0},
            {"ics8", id, ics8(), "", 0},
            {"ics4", id, ics4(), "", 0},
            {"ics#", id, maskSmall() + maskSmall(), "", 0},
            {"ICON", id, maskLarge(), "", 0}};
}

// Icons that don't convert cleanly, and a resource that isn't an icon.
inline std::vector<Res> untidy()
{
    return {{"icl8", 1, icl8(), "", 0},                       // no ICN#
            {"icl8", 2, icl8(), "", 0},                       // compressed ICN#
            {"ICN#", 2, std::string("\xa8\x9f\x65\x72", 4), "", 1},
            {"ics8", 3, ics8(), "", 0},                       // short ics#
            {"ics#", 3, maskSmall(), "", 0},
            {"STR ", 4, std::string("\2hi"), "", 0}};
}

} // namespace macfile

#endif
