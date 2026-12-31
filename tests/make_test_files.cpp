// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman
//
// Writes the files for rez2png's command-line tests into a directory.

#include "mac_file.h"

#include <fstream>
#include <iostream>

int main(int argc, char* argv[])
{
    if (argc != 2)
        return 1;
    using namespace macfile;
    bool ok = true;
    auto write = [&](const std::string& name, const std::string& bytes) {
        std::ofstream out(std::string(argv[1]) + "/" + name, std::ios::binary);
        out.write(bytes.data(), std::streamsize(bytes.size()));
        out.close();
        ok = ok && out;
    };
    std::string good = macBinary(fork(family(-5)));
    write("family.bin", good);
    write("untidy.bin", macBinary(fork(untidy())));
    write("noicons.bin", macBinary(fork({{"STR ", 4, std::string("\2hi"), "", 0}})));
    write("macbinary1.bin", macBinary(fork(family(-5)), true));
    // Cut in the middle of the resource data: the map is missing.
    write("truncated.bin", good.substr(0, 1024));
    std::string badLength = good;
    badLength.replace(128 + 128 + 256, 4, "\xff\xff\xff\xf0", 4);
    write("badlength.bin", badLength);
    // The resources' data, to compare with after a round trip.
    write("ICN.data", maskLarge() + maskLarge());
    write("icl4.data", icl4());
    write("icl8.data", icl8());
    write("ics.data", maskSmall() + maskSmall());
    write("ics4.data", ics4());
    write("ics8.data", ics8());
    write("ICON.data", maskLarge());
    if (!ok)
        std::cerr << "can't write the test files\n";
    return ok ? 0 : 1;
}
