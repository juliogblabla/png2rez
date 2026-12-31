// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman
//
// Unit tests of rez2png: reading files, finding icons and their masks.
// The files are built by hand in mac_file.h.

#define BOOST_TEST_MODULE rez2png
#define BOOST_TEST_DYN_LINK
#include <boost/test/unit_test.hpp>

#include "mac_file.h"
#include "resources.h"

#include <cstdio>
#include <fstream>
#include <stdexcept>

using namespace png2rez;

namespace
{

// Writes a file, reads its resources, and removes it.
Resources readBytes(const std::string& name, const std::string& bytes)
{
    struct Temp
    {
        std::string path;
        ~Temp() { std::remove(path.c_str()); }
    } temp{"rez2png-test-" + name};
    std::ofstream(temp.path, std::ios::binary).write(bytes.data(), std::streamsize(bytes.size()));
    return readResources(temp.path);
}

const FoundIcon& find(const std::vector<FoundIcon>& icons, const std::string& type, int id)
{
    for (const FoundIcon& icon : icons)
        if (icon.type->resType == type && icon.id == id)
            return icon;
    throw std::runtime_error("no " + type + " " + std::to_string(id));
}

} // namespace

BOOST_AUTO_TEST_CASE(crc_check_value)
{
    // The published check value of CRC-16/XMODEM.
    BOOST_CHECK_EQUAL(macfile::crc("123456789"), 0x31c3u);
}

BOOST_AUTO_TEST_CASE(family_members_share_the_mask_of_their_size)
{
    auto icons = findIcons(readBytes("family.bin", macfile::macBinary(macfile::fork(macfile::family(-5)))), {}, {});
    BOOST_REQUIRE_EQUAL(icons.size(), 7u);
    for (const FoundIcon& icon : icons)
    {
        BOOST_CHECK_EQUAL(icon.id, -5);
        BOOST_CHECK(icon.skipped.empty());
        BOOST_CHECK(icon.warning.empty());
        std::string mask = icon.type->size == 32 ? macfile::maskLarge() : macfile::maskSmall();
        if (std::string(icon.type->resType) == "ICON")
            mask.clear();
        BOOST_CHECK(icon.mask == mask);
    }
    BOOST_CHECK(find(icons, "icl8", -5).data == macfile::icl8());
    BOOST_CHECK_EQUAL(find(icons, "ICN#", -5).name, "A \"name\"\xa5");
}

BOOST_AUTO_TEST_CASE(filters_by_type_and_id)
{
    auto resources = macfile::family(1);
    for (const macfile::Res& r : macfile::family(2))
        resources.push_back(r);
    Resources read = readBytes("two.bin", macfile::macBinary(macfile::fork(resources)));
    BOOST_CHECK_EQUAL(findIcons(read, {}, {}).size(), 14u);
    BOOST_CHECK_EQUAL(findIcons(read, {}, {2}).size(), 7u);
    BOOST_CHECK_EQUAL(findIcons(read, {}, {3}).size(), 0u);
    // The mask is found although ICN# itself is filtered out.
    auto icons = findIcons(read, {findIconType("icl8")}, {2});
    BOOST_REQUIRE_EQUAL(icons.size(), 1u);
    BOOST_CHECK(icons[0].mask == macfile::maskLarge());
}

BOOST_AUTO_TEST_CASE(untidy_icons)
{
    auto icons = findIcons(readBytes("untidy.bin", macfile::macBinary(macfile::fork(macfile::untidy()))), {}, {});
    BOOST_CHECK_EQUAL(icons.size(), 5u); // not the STR
    BOOST_CHECK_EQUAL(find(icons, "icl8", 1).warning, "no mask (there is no ICN# 1)");
    BOOST_CHECK_EQUAL(find(icons, "icl8", 2).warning, "no mask (compressed ICN# 2)");
    BOOST_CHECK_EQUAL(find(icons, "ics8", 3).warning, "no mask (wrong size of ics# 3)");
    for (int id : {1, 2})
    {
        BOOST_CHECK(find(icons, "icl8", id).mask.empty());
        BOOST_CHECK(find(icons, "icl8", id).skipped.empty());
    }
    BOOST_CHECK_EQUAL(find(icons, "ICN#", 2).skipped, "compressed");
    BOOST_CHECK_EQUAL(find(icons, "ics#", 3).skipped, "it has 32 bytes, not 64");
}

BOOST_AUTO_TEST_CASE(damaged_or_unsupported_files_are_errors)
{
    std::string good = macfile::macBinary(macfile::fork(macfile::family(1)));
    std::string badCrc = good;
    badCrc[70] ^= 1;
    BOOST_CHECK_THROW(readBytes("crc.bin", badCrc), std::runtime_error);
    BOOST_CHECK_THROW(readBytes("cut.bin", good.substr(0, 1024)), std::runtime_error);
    BOOST_CHECK_THROW(readBytes("empty.bin", ""), std::runtime_error);
    BOOST_CHECK_THROW(readBytes("v1.bin", macfile::macBinary(macfile::fork(macfile::family(1)), true)),
                      std::runtime_error);
    BOOST_CHECK_THROW(readResources("rez2png-test-missing.bin"), std::runtime_error);
    BOOST_CHECK_THROW(readResources("."), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(base_names)
{
    BOOST_CHECK_EQUAL(baseName("dir/SimpleText.bin"), "SimpleText");
    BOOST_CHECK_EQUAL(baseName("SimpleText 1.4"), "SimpleText 1.4");
    BOOST_CHECK_EQUAL(baseName("dir/._Icons"), "Icons");
    BOOST_CHECK_EQUAL(baseName("Icons.as"), "Icons");
}
