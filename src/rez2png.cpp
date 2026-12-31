// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman
//
// rez2png: extracts the icons of a classic Macintosh file's resource fork
// into PNG files, the inverse of png2rez. See docs/DESIGN.md and ADR-0016.

#include "extract.h"
#include "icon.h"
#include "output.h"
#include "resources.h"

#include <boost/program_options.hpp>

#include <filesystem>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
namespace po = boost::program_options;
using namespace png2rez;

namespace
{

void usage(std::ostream& out, const po::options_description& desc)
{
    out << "Usage: rez2png [options] input [-o directory] [-t TYPE ...] [-i ID ...]\n\n"
        << "Extracts the icons of a Macintosh file's resource fork into PNG files, named\n"
        << "<input>-<ID>-<TYPE>.png. The input can be MacBinary II or III (.bin),\n"
        << "AppleSingle (.as), AppleDouble or, on macOS, a file with a resource fork.\n\n"
        << desc << "\nTypes:\n"
        << typeList();
}

// "icl8 128", for messages.
std::string describe(const FoundIcon& icon)
{
    return std::string(icon.type->resType) + " " + std::to_string(icon.id);
}

// A resource name in quotes. It is Mac Roman: other characters than
// printable ASCII are written as \xNN.
std::string quoted(const std::string& name)
{
    static const char digits[] = "0123456789ABCDEF";
    std::string text = "\"";
    for (unsigned char c : name)
    {
        if (c >= 0x20 && c < 0x7f && c != '"' && c != '\\')
            text += char(c);
        else
            text += std::string("\\x") + digits[c >> 4] + digits[c & 0x0f];
    }
    return text + "\"";
}

void list(const std::vector<FoundIcon>& icons)
{
    for (const FoundIcon& icon : icons)
    {
        std::string line = describe(icon);
        if (!icon.name.empty())
            line += " " + quoted(icon.name);
        if (!icon.skipped.empty())
            line += " [skipped: " + icon.skipped + "]";
        if (!icon.warning.empty())
            line += " [" + icon.warning + "]";
        std::cout << line << "\n";
    }
}

void extract(const std::vector<FoundIcon>& icons, const fs::path& directory,
             const std::string& base, bool overwrite)
{
    auto pathOf = [&](const FoundIcon& icon) {
        return directory / (base + "-" + std::to_string(icon.id) + "-" + icon.type->name + ".png");
    };

    // Check every file before writing any, and name all that exist.
    if (!overwrite)
    {
        std::string existing;
        for (const FoundIcon& icon : icons)
            if (icon.skipped.empty() && fs::exists(pathOf(icon)))
                existing += "\n  " + pathOf(icon).string();
        if (!existing.empty())
            throw std::runtime_error("nothing was written, because these files already exist "
                                     "(use --overwrite to replace them):" + existing);
    }

    fs::create_directories(directory);
    int written = 0;
    for (const FoundIcon& icon : icons)
    {
        if (!icon.skipped.empty())
        {
            std::cerr << "rez2png: warning: " << describe(icon) << " skipped: " << icon.skipped
                      << "\n";
            continue;
        }
        if (!icon.warning.empty())
            std::cerr << "rez2png: warning: " << describe(icon) << " is written opaque: "
                      << icon.warning << "\n";
        writeOutput(pathOf(icon).string(),
                    encodePng(extractIcon(icon.data, *icon.type, icon.mask)));
        ++written;
    }
    std::cout << "Icons written: " << written << ", skipped: " << icons.size() - written << "\n";
}

} // namespace

int main(int argc, const char* argv[])
{
    po::options_description desc("Options");
    desc.add_options()
        ("help,h", "show this help message")
        ("version", "show the version")
        ("output,o", po::value<std::string>()->default_value("."),
         "directory for the PNG files, made if missing")
        ("type,t", po::value<std::vector<std::string>>(),
         "only this resource type (see Types); can be repeated")
        ("id,i", po::value<std::vector<int>>(), "only this resource ID; can be repeated")
        ("list,l", "list the icons and their names, write nothing")
        ("overwrite", "replace PNG files that already exist");
    po::options_description hidden;
    hidden.add_options()("input", po::value<std::string>(), "input file");
    po::options_description all;
    all.add(desc).add(hidden);

    po::variables_map options;
    try
    {
        po::store(po::command_line_parser(argc, argv)
                      .options(all)
                      .positional(po::positional_options_description().add("input", 1))
                      .run(),
                  options);
        po::notify(options);
    }
    catch (const po::error& e)
    {
        std::cerr << "rez2png: " << e.what() << "\n\n";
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
        std::cout << "rez2png " << PNG2REZ_VERSION << "\n";
        return 0;
    }

    // More than one input is already an error: only one is declared above.
    if (!options.count("input"))
    {
        std::cerr << "rez2png: give an input file\n\n";
        usage(std::cerr, desc);
        return 1;
    }
    std::string input = options["input"].as<std::string>();

    std::set<const IconType*> types;
    if (options.count("type"))
        for (const std::string& name : options["type"].as<std::vector<std::string>>())
        {
            const IconType* type = findIconType(name);
            if (!type)
            {
                std::cerr << "rez2png: unknown type '" << name << "'. The types are:\n"
                          << typeList();
                if (name == "ICN#" || name == "ics#")
                    std::cerr << "Write " << name.substr(0, 3) << " without '#'.\n";
                return 1;
            }
            types.insert(type);
        }
    std::set<int> ids;
    if (options.count("id"))
    {
        const auto& values = options["id"].as<std::vector<int>>();
        ids.insert(values.begin(), values.end());
    }

    try
    {
        std::vector<FoundIcon> icons = findIcons(readResources(input), types, ids);
        if (icons.empty())
            throw std::runtime_error(input + " has no matching icons");
        if (options.count("list"))
            list(icons);
        else
            extract(icons, options["output"].as<std::string>(), baseName(input),
                    options.count("overwrite") != 0);
    }
    catch (const std::exception& e)
    {
        std::cerr << "rez2png: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
