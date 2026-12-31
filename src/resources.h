// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman

#ifndef PNG2REZ_RESOURCES_H
#define PNG2REZ_RESOURCES_H

#include "icon.h"

#include <ResourceFork.h> // Retro68's

#include <set>
#include <string>
#include <vector>

namespace png2rez
{

// An icon resource found in a file.
struct FoundIcon
{
    const IconType* type;
    int id;
    std::string name;    // as in the file (Mac Roman), often empty
    std::string data;
    std::string mask;    // 1-bit mask, or empty: the icon is opaque
    std::string skipped; // why it can't be converted, or empty
    std::string warning; // why it has no mask although it should, or empty
};

// Reads the resources of a file with Retro68's ResourceFile, which detects
// its format (ADR-0016). Throws std::runtime_error if the file can't be
// read or has no resources.
Resources readResources(const std::string& path);

// Finds the icons, by type (as iconTypes lists them), then ID. Empty sets
// mean every type or ID. The mask of icl4 and icl8 is in the ICN# with the
// same ID, and that of ics4 and ics8 in the ics#.
std::vector<FoundIcon> findIcons(const Resources& resources, const std::set<const IconType*>& types,
                                 const std::set<int>& ids);

// The input's file name, for naming the PNGs: without its directory, a
// .bin or .as extension, or AppleDouble's "._" prefix.
std::string baseName(const std::string& path);

} // namespace png2rez

#endif
