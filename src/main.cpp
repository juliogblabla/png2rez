// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman
//
// png2rez: converts a PNG image into the data of a classic Macintosh icon
// resource, to be included by Rez. See docs/DESIGN.md.

#include "icon.h"
#include "image.h"
#include "output.h"

#include <boost/program_options.hpp>

#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace po = boost::program_options;
using namespace png2rez;

namespace
{

std::string typeList()
{
    std::string text;
    for (const IconType& type : iconTypes())
    {
        std::string name = type.name;
        if (name != type.resType)
            name += " (" + std::string(type.resType) + ")";
        name.resize(14, ' ');
        text += "  " + name + std::to_string(type.size) + "x" + std::to_string(type.size) + ", " +
                std::to_string(type.depth) + " bit" + (type.depth > 1 ? "s" : "") +
                (type.hasMask ? ", with mask" : "") + "\n";
    }
    return text;
}

void usage(std::ostream& out, const po::options_description& desc)
{
    out << "Usage: png2rez [options] input.png -t TYPE [-f raw|hex] [-o output]\n\n"
        << "Converts a PNG image into the data of a classic Macintosh icon resource.\n"
        << "Colors are mapped to the system palette of the type; transparent pixels\n"
        << "(alpha below 50%) are left out of the mask. Images are never resized.\n\n"
        << desc << "\nTypes:\n"
        << typeList();
}

// Writes the whole text or data, or throws. A file that couldn't be
// written completely is removed.
void writeOutput(const std::string& path, const std::string& bytes)
{
    if (path.empty() || path == "-")
    {
        std::cout.write(bytes.data(), std::streamsize(bytes.size()));
        std::cout.flush();
        if (!std::cout)
            throw std::runtime_error("can't write to the standard output");
        return;
    }
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (out)
        out.write(bytes.data(), std::streamsize(bytes.size()));
    if (out)
        out.close();
    if (!out)
    {
        std::remove(path.c_str());
        throw std::runtime_error("can't write " + path);
    }
}

} // namespace

int main(int argc, const char* argv[])
{
    po::options_description desc("Options");
    desc.add_options()
        ("help,h", "show this help message")
        ("version", "show the version")
        ("type,t", po::value<std::string>(), "resource type to make (see Types); required")
        ("format,f", po::value<std::string>()->default_value("raw"),
         "raw: the resource data; hex: Rez $\"...\" lines to paste into a data statement")
        ("output,o", po::value<std::string>(), "output file; the standard output if omitted or -");
    po::options_description hidden;
    hidden.add_options()("input", po::value<std::vector<std::string>>(), "input file");
    po::options_description all;
    all.add(desc).add(hidden);

    po::variables_map options;
    try
    {
        po::store(po::command_line_parser(argc, argv)
                      .options(all)
                      .positional(po::positional_options_description().add("input", -1))
                      .run(),
                  options);
        po::notify(options);
    }
    catch (const po::error& e)
    {
        std::cerr << "png2rez: " << e.what() << "\n\n";
        usage(std::cerr, desc);
        return 1;
    }

    if (options.count("help"))
    {
        usage(std::cout, desc);
        return 0;
    }
    if (options.count("version"))
    {
        std::cout << "png2rez " << PNG2REZ_VERSION << "\n";
        return 0;
    }

    std::vector<std::string> inputs;
    if (options.count("input"))
        inputs = options["input"].as<std::vector<std::string>>();
    if (inputs.size() != 1)
    {
        std::cerr << "png2rez: give exactly one input file\n\n";
        usage(std::cerr, desc);
        return 1;
    }
    if (!options.count("type"))
    {
        std::cerr << "png2rez: the option -t (type) is required\n\n";
        usage(std::cerr, desc);
        return 1;
    }
    std::string typeName = options["type"].as<std::string>();
    const IconType* type = findIconType(typeName);
    if (!type)
    {
        std::cerr << "png2rez: unknown type '" << typeName << "'. The types are:\n" << typeList();
        if (typeName == "ICN#" || typeName == "ics#")
            std::cerr << "Write " << typeName.substr(0, 3) << " without '#'.\n";
        return 1;
    }
    std::string format = options["format"].as<std::string>();
    if (format != "raw" && format != "hex")
    {
        std::cerr << "png2rez: unknown format '" << format << "': use raw or hex\n";
        return 1;
    }
    std::string output = options.count("output") ? options["output"].as<std::string>() : "";

    try
    {
        Image image = loadImage(inputs[0]);
        std::vector<std::uint8_t> data;
        try
        {
            data = convertIcon(image, *type);
        }
        catch (const std::runtime_error& e)
        {
            throw std::runtime_error(inputs[0] + ": " + e.what());
        }
        if (format == "hex")
            writeOutput(output, toHex(data));
        else
            writeOutput(output, std::string(data.begin(), data.end()));
    }
    catch (const std::exception& e)
    {
        std::cerr << "png2rez: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
