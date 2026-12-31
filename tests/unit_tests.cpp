// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman
//
// Unit tests of the conversion code. The expected bytes are worked out by
// hand from the resource layouts in docs/DESIGN.md (section 2.3).

#define BOOST_TEST_MODULE png2rez
#define BOOST_TEST_DYN_LINK
#include <boost/test/unit_test.hpp>

#include "extract.h"
#include "icon.h"
#include "image.h"
#include "output.h"
#include "palette.h"

#include "stb_image_write.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace png2rez;

namespace
{

struct Rgba
{
    std::uint8_t r, g, b, a;
};

const Rgba white{0xff, 0xff, 0xff, 0xff};
const Rgba black{0x00, 0x00, 0x00, 0xff};
const Rgba clear{0x00, 0x00, 0x00, 0x00};

Image filled(int size, Rgba color)
{
    Image image;
    image.width = image.height = size;
    for (int i = 0; i < size * size; ++i)
        image.rgba.insert(image.rgba.end(), {color.r, color.g, color.b, color.a});
    return image;
}

void set(Image& image, int x, int y, Rgba color)
{
    std::uint8_t* p = &image.rgba[4 * (std::size_t(y) * image.width + x)];
    p[0] = color.r;
    p[1] = color.g;
    p[2] = color.b;
    p[3] = color.a;
}

const IconType& type(const char* name)
{
    const IconType* t = findIconType(name);
    BOOST_REQUIRE(t != nullptr);
    return *t;
}

// A file name in the current directory (the build's tests directory).
std::string tempPath(const std::string& name)
{
    return "png2rez-test-" + name;
}

} // namespace

BOOST_AUTO_TEST_SUITE(Palettes)

BOOST_AUTO_TEST_CASE(redmean_is_zero_for_equal_colors)
{
    BOOST_CHECK_EQUAL(redmeanDistance({1, 2, 3}, {1, 2, 3}), 0);
    BOOST_CHECK_GT(redmeanDistance({0, 0, 0}, {0, 0, 1}), 0);
}

BOOST_AUTO_TEST_CASE(palette_colors_map_to_themselves)
{
    for (std::size_t i = 0; i < palette16.size(); ++i)
        BOOST_CHECK_EQUAL(nearestColor(palette16[i], palette16.data(), palette16.size()), int(i));
    for (std::size_t i = 0; i < palette256.size(); ++i)
        BOOST_CHECK_EQUAL(nearestColor(palette256[i], palette256.data(), palette256.size()), int(i));
}

BOOST_AUTO_TEST_CASE(system_palette_layout)
{
    // White first and black last in both tables.
    BOOST_CHECK_EQUAL(redmeanDistance(palette16[0], {0xff, 0xff, 0xff}), 0);
    BOOST_CHECK_EQUAL(redmeanDistance(palette16[15], {0, 0, 0}), 0);
    BOOST_CHECK_EQUAL(redmeanDistance(palette256[0], {0xff, 0xff, 0xff}), 0);
    BOOST_CHECK_EQUAL(redmeanDistance(palette256[255], {0, 0, 0}), 0);
    // clut 8 starts with a 6x6x6 color cube: pure red is index 35.
    BOOST_CHECK_EQUAL(redmeanDistance(palette256[35], {0xff, 0, 0}), 0);
}

BOOST_AUTO_TEST_CASE(clut_8_is_the_system_table)
{
    // The structure of clut 8, checked against the one in a Quadra 800's
    // ROM: a cube of six levels per component without its last color
    // (black), four ramps of ten, then black.
    std::vector<Rgb> expected;
    const std::uint8_t cube[] = {0xff, 0xcc, 0x99, 0x66, 0x33, 0x00};
    for (std::uint8_t r : cube)
        for (std::uint8_t g : cube)
            for (std::uint8_t b : cube)
                expected.push_back({r, g, b});
    expected.pop_back();
    const std::uint8_t ramp[] = {0xee, 0xdd, 0xbb, 0xaa, 0x88, 0x77, 0x55, 0x44, 0x22, 0x11};
    for (std::uint8_t v : ramp)
        expected.push_back({v, 0, 0});
    for (std::uint8_t v : ramp)
        expected.push_back({0, v, 0});
    for (std::uint8_t v : ramp)
        expected.push_back({0, 0, v});
    for (std::uint8_t v : ramp)
        expected.push_back({v, v, v});
    expected.push_back({0, 0, 0});

    BOOST_REQUIRE_EQUAL(expected.size(), palette256.size());
    for (std::size_t i = 0; i < expected.size(); ++i)
        BOOST_CHECK_MESSAGE(redmeanDistance(palette256[i], expected[i]) == 0,
                            "color " << i << " is wrong");
}

BOOST_AUTO_TEST_CASE(near_colors)
{
    // 1 bit: dark is black (1), light is white (0).
    BOOST_CHECK_EQUAL(nearestColor({0x40, 0x40, 0x40}, palette2.data(), 2), 1);
    BOOST_CHECK_EQUAL(nearestColor({0xc0, 0xc0, 0xc0}, palette2.data(), 2), 0);
    // An almost-red maps to clut 8's red.
    BOOST_CHECK_EQUAL(nearestColor({0xfa, 0x05, 0x02}, palette256.data(), 256), 35);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(Icons)

BOOST_AUTO_TEST_CASE(type_names)
{
    BOOST_CHECK_EQUAL(type("ICN").resType, std::string("ICN#"));
    BOOST_CHECK_EQUAL(type("ics").resType, std::string("ics#"));
    BOOST_CHECK(findIconType("ICN#") == nullptr);
    BOOST_CHECK(findIconType("icn") == nullptr); // case-sensitive
}

BOOST_AUTO_TEST_CASE(data_sizes)
{
    BOOST_CHECK_EQUAL(convertIcon(filled(32, white), type("ICON")).size(), 128u);
    BOOST_CHECK_EQUAL(convertIcon(filled(32, white), type("ICN")).size(), 256u);
    BOOST_CHECK_EQUAL(convertIcon(filled(32, white), type("icl4")).size(), 512u);
    BOOST_CHECK_EQUAL(convertIcon(filled(32, white), type("icl8")).size(), 1024u);
    BOOST_CHECK_EQUAL(convertIcon(filled(16, white), type("ics")).size(), 64u);
    BOOST_CHECK_EQUAL(convertIcon(filled(16, white), type("ics4")).size(), 128u);
    BOOST_CHECK_EQUAL(convertIcon(filled(16, white), type("ics8")).size(), 256u);
}

BOOST_AUTO_TEST_CASE(wrong_size_is_an_error)
{
    BOOST_CHECK_THROW(convertIcon(filled(16, white), type("icl8")), std::runtime_error);
    BOOST_CHECK_THROW(convertIcon(filled(32, white), type("ics")), std::runtime_error);
    Image wide = filled(32, white);
    wide.width = 16; // 16x64: the same number of pixels, still wrong
    wide.height = 64;
    BOOST_CHECK_THROW(convertIcon(wide, type("ics")), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(icn_bitmap_then_mask)
{
    Image image = filled(32, white);
    set(image, 0, 0, black);   // top left: black, opaque
    set(image, 31, 31, clear); // bottom right: transparent
    std::vector<std::uint8_t> data = convertIcon(image, type("ICN"));
    BOOST_REQUIRE_EQUAL(data.size(), 256u);
    BOOST_CHECK_EQUAL(data[0], 0x80);   // leftmost pixel in the highest bit
    BOOST_CHECK_EQUAL(data[1], 0x00);
    BOOST_CHECK_EQUAL(data[127], 0x00); // transparent pixel: white
    BOOST_CHECK_EQUAL(data[128], 0xff); // mask: opaque
    BOOST_CHECK_EQUAL(data[255], 0xfe); // mask: last pixel transparent
}

BOOST_AUTO_TEST_CASE(ics_rows_are_two_bytes)
{
    Image image = filled(16, clear);
    set(image, 15, 1, black); // last pixel of the second row
    std::vector<std::uint8_t> data = convertIcon(image, type("ics"));
    BOOST_REQUIRE_EQUAL(data.size(), 64u);
    BOOST_CHECK_EQUAL(data[3], 0x01);      // bitmap
    BOOST_CHECK_EQUAL(data[32 + 3], 0x01); // mask
    BOOST_CHECK_EQUAL(data[32 + 2], 0x00);
}

BOOST_AUTO_TEST_CASE(icon_has_no_mask)
{
    Image image = filled(32, black);
    set(image, 1, 0, clear);
    std::vector<std::uint8_t> data = convertIcon(image, type("ICON"));
    BOOST_REQUIRE_EQUAL(data.size(), 128u);
    BOOST_CHECK_EQUAL(data[0], 0xbf); // the transparent pixel is white
    BOOST_CHECK_EQUAL(data[127], 0xff);
}

BOOST_AUTO_TEST_CASE(four_bits_high_nibble_first)
{
    Image image = filled(16, white);
    set(image, 0, 0, black); // index 15
    std::vector<std::uint8_t> data = convertIcon(image, type("ics4"));
    BOOST_CHECK_EQUAL(data[0], 0xf0);
    BOOST_CHECK_EQUAL(data[1], 0x00);
}

BOOST_AUTO_TEST_CASE(eight_bits_one_byte_per_pixel)
{
    Image image = filled(32, {0xff, 0x00, 0x00, 0xff}); // red: index 35
    set(image, 1, 0, black);
    set(image, 2, 0, clear);
    std::vector<std::uint8_t> data = convertIcon(image, type("icl8"));
    BOOST_CHECK_EQUAL(data[0], 35);
    BOOST_CHECK_EQUAL(data[1], 255);
    BOOST_CHECK_EQUAL(data[2], 0);
}

BOOST_AUTO_TEST_CASE(alpha_threshold_is_half)
{
    Image image = filled(16, black);
    set(image, 0, 0, {0, 0, 0, 127}); // transparent
    set(image, 1, 0, {0, 0, 0, 128}); // opaque
    std::vector<std::uint8_t> data = convertIcon(image, type("ics"));
    BOOST_CHECK_EQUAL(data[0], 0x7f);      // bitmap: pixel 0 white
    BOOST_CHECK_EQUAL(data[32 + 0], 0x7f); // mask: pixel 0 out
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(Output)

BOOST_AUTO_TEST_CASE(hex_like_derez)
{
    std::vector<std::uint8_t> data;
    for (int i = 0; i < 32; ++i)
        data.push_back(std::uint8_t(i * 8));
    BOOST_CHECK_EQUAL(toHex(data),
                      "\t$\"0008 1018 2028 3038 4048 5058 6068 7078\"\n"
                      "\t$\"8088 9098 A0A8 B0B8 C0C8 D0D8 E0E8 F0F8\"\n");
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(Images)

BOOST_AUTO_TEST_CASE(reads_png_as_rgba)
{
    std::string path = tempPath("rgba.png");
    const std::uint8_t pixels[] = {255, 0, 0, 255, 0, 255, 0, 128, 0, 0, 255, 0, 9, 9, 9, 255};
    BOOST_REQUIRE(stbi_write_png(path.c_str(), 2, 2, 4, pixels, 2 * 4));
    Image image = loadImage(path);
    std::remove(path.c_str());
    BOOST_CHECK_EQUAL(image.width, 2);
    BOOST_CHECK_EQUAL(image.height, 2);
    BOOST_CHECK_EQUAL_COLLECTIONS(image.rgba.begin(), image.rgba.end(), pixels, pixels + 16);
}

BOOST_AUTO_TEST_CASE(reads_rgb_png_as_opaque)
{
    std::string path = tempPath("rgb.png");
    const std::uint8_t pixels[] = {1, 2, 3};
    BOOST_REQUIRE(stbi_write_png(path.c_str(), 1, 1, 3, pixels, 3));
    Image image = loadImage(path);
    std::remove(path.c_str());
    BOOST_REQUIRE_EQUAL(image.rgba.size(), 4u);
    BOOST_CHECK_EQUAL(image.rgba[3], 255);
}

BOOST_AUTO_TEST_CASE(missing_or_other_files_are_errors)
{
    BOOST_CHECK_THROW(loadImage(tempPath("does-not-exist.png")), std::runtime_error);
    // Only the PNG decoder is built (STBI_ONLY_PNG): a BMP is refused.
    std::string path = tempPath("image.bmp");
    const std::uint8_t pixel[] = {1, 2, 3};
    BOOST_REQUIRE(stbi_write_bmp(path.c_str(), 1, 1, 3, pixel));
    BOOST_CHECK_THROW(loadImage(path), std::runtime_error);
    std::remove(path.c_str());
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(Extract)

BOOST_AUTO_TEST_CASE(one_bit_with_mask)
{
    // ics#: the first pixel black, the last one of row 0 white; the mask
    // has only those two pixels.
    std::string bitmap(32, '\0'), mask(32, '\0');
    bitmap[0] = '\x80';
    mask[0] = '\x80';
    mask[1] = '\x01';
    Image image = extractIcon(bitmap + mask, type("ics"), mask);
    BOOST_REQUIRE_EQUAL(image.rgba.size(), 16u * 16 * 4);
    const std::uint8_t first[] = {0, 0, 0, 255}, second[] = {255, 255, 255, 0},
                       last[] = {255, 255, 255, 255};
    const std::uint8_t* p = image.rgba.data();
    BOOST_CHECK_EQUAL_COLLECTIONS(p, p + 4, first, first + 4);
    BOOST_CHECK_EQUAL_COLLECTIONS(p + 4, p + 8, second, second + 4);
    BOOST_CHECK_EQUAL_COLLECTIONS(p + 60, p + 64, last, last + 4);
}

BOOST_AUTO_TEST_CASE(four_bits_high_nibble_is_left)
{
    std::string data(128, '\0');
    data[0] = '\x3f'; // red (dd0806), then black
    Image image = extractIcon(data, type("ics4"), "");
    const std::uint8_t expected[] = {0xdd, 0x08, 0x06, 255, 0, 0, 0, 255, 255, 255, 255, 255};
    BOOST_CHECK_EQUAL_COLLECTIONS(image.rgba.begin(), image.rgba.begin() + 12, expected,
                                  expected + 12);
}

BOOST_AUTO_TEST_CASE(pixels_outside_the_mask_keep_their_color)
{
    std::string data(1024, '\0');
    data[33] = 35; // pure red, at (1, 1)
    std::string mask(128, '\0');
    Image image = extractIcon(data, type("icl8"), mask);
    const std::uint8_t expected[] = {255, 0, 0, 0};
    BOOST_CHECK_EQUAL_COLLECTIONS(image.rgba.begin() + 132, image.rgba.begin() + 136, expected,
                                  expected + 4);
}

BOOST_AUTO_TEST_CASE(wrong_sizes_are_errors)
{
    BOOST_CHECK_THROW(extractIcon(std::string(255, '\0'), type("ics8"), ""), std::runtime_error);
    BOOST_CHECK_THROW(extractIcon(std::string(256, '\0'), type("ics8"), "x"), std::runtime_error);
}

BOOST_AUTO_TEST_CASE(png_is_lossless)
{
    // Every palette index, half of the pixels transparent.
    std::string data;
    for (int i = 0; i < 256; ++i)
        data += char(i);
    Image image = extractIcon(data, type("ics8"), std::string(32, '\x55'));
    std::string path = tempPath("extract.png");
    writeOutput(path, encodePng(image));
    Image read = loadImage(path);
    std::remove(path.c_str());
    BOOST_CHECK_EQUAL(read.width, 16);
    BOOST_CHECK(read.rgba == image.rgba);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(Output)

BOOST_AUTO_TEST_CASE(replaces_an_existing_file)
{
    std::string path = tempPath("replace.bin");
    writeOutput(path, "a longer text");
    writeOutput(path, "new");
    std::ifstream in(path);
    std::string text;
    std::getline(in, text);
    in.close();
    std::remove(path.c_str());
    BOOST_CHECK_EQUAL(text, "new");
}

BOOST_AUTO_TEST_CASE(what_cannot_be_opened_is_left_alone)
{
    namespace fs = std::filesystem;
    // An empty directory in the way: std::remove would delete it.
    std::string directory = tempPath("directory");
    fs::create_directory(directory);
    BOOST_CHECK_THROW(writeOutput(directory, "new"), std::runtime_error);
    BOOST_CHECK(fs::exists(directory));
    fs::remove(directory);

    // A read-only file (root can write to it anyway: then nothing to check).
    std::string path = tempPath("read-only.bin");
    writeOutput(path, "edited");
    fs::permissions(path, fs::perms::owner_read);
    if (!std::ofstream(path, std::ios::app))
    {
        BOOST_CHECK_THROW(writeOutput(path, "new"), std::runtime_error);
        BOOST_REQUIRE(fs::exists(path));
        BOOST_CHECK_EQUAL(fs::file_size(path), 6u);
    }
    fs::permissions(path, fs::perms::owner_all);
    fs::remove(path);
}

BOOST_AUTO_TEST_SUITE_END()
