// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright 2026 Julio Gerchman

#include "resources.h"
#include "extract.h"

#include <ResourceFile.h> // Retro68's

#include <exception>
#include <filesystem>
#include <stdexcept>

namespace png2rez
{

namespace
{

// Bit 0 of a resource's attributes: compressed (System 7).
constexpr int compressedAttribute = 1;

const Resource* findResource(const Resources& resources, const char* type, int id)
{
    auto it = resources.resources.find(ResRef(ResType(type), id));
    return it == resources.resources.end() ? nullptr : &it->second;
}

// Sets the icon's mask, or the warning that says why it has none.
void findMask(FoundIcon& icon, const Resources& resources)
{
    if (icon.type->hasMask)
    {
        icon.mask = icon.data.substr(icon.data.size() / 2);
        return;
    }
    if (icon.type->depth == 1)
        return; // ICON has no mask

    const IconType& maskType = *findIconType(icon.type->size == 32 ? "ICN" : "ics");
    const Resource* resource = findResource(resources, maskType.resType, icon.id);
    std::string problem;
    if (!resource)
        problem = "there is no ";
    else if (resource->getAttr() & compressedAttribute)
        problem = "compressed ";
    else if (resource->getData().size() != iconDataSize(maskType))
        problem = "wrong size of ";
    else
    {
        icon.mask = resource->getData().substr(iconDataSize(maskType) / 2);
        return;
    }
    icon.warning = "no mask (" + problem + maskType.resType + " " + std::to_string(icon.id) + ")";
}

} // namespace

Resources readResources(const std::string& path)
{
    namespace fs = std::filesystem;
    std::error_code error;
    if (!fs::exists(path, error))
        throw std::runtime_error("can't read " + path + ": no such file");
    if (fs::is_directory(path, error))
        throw std::runtime_error("can't read " + path + ": it is a directory");

    ResourceFile file;
    bool ok;
    try
    {
        ok = file.read(path);
    }
    catch (const std::exception&) // for example, an impossible length
    {
        throw std::runtime_error("can't read " + path + ": its resource fork is damaged");
    }
    if (!ok && file.getFormat() == ResourceFile::Format::macbin)
        throw std::runtime_error(
            "can't read " + path + ": it is damaged, or not a MacBinary II or III file. "
            "MacBinary I files are not supported: convert them to MacBinary II or III first");
    if (!ok && file.getFormat() == ResourceFile::Format::diskimage)
        throw std::runtime_error("can't read " + path + ": disk images are not supported");
    if (!ok)
        throw std::runtime_error("can't read " + path);
    if (file.resources.resources.empty())
        throw std::runtime_error(
            path + " has no resources: it may be damaged, or its format was not recognized "
            "(MacBinary files must be named .bin)");
    return file.resources;
}

std::vector<FoundIcon> findIcons(const Resources& resources, const std::set<const IconType*>& types,
                                 const std::set<int>& ids)
{
    std::vector<FoundIcon> icons;
    for (const IconType& type : iconTypes())
    {
        if (!types.empty() && !types.count(&type))
            continue;
        ResType wanted(type.resType);
        for (const auto& entry : resources.resources)
        {
            const Resource& resource = entry.second;
            if (int(resource.getType()) != int(wanted) ||
                (!ids.empty() && !ids.count(resource.getID())))
                continue;

            FoundIcon icon;
            icon.type = &type;
            icon.id = resource.getID();
            icon.name = resource.getName();
            icon.data = resource.getData();
            if (resource.getAttr() & compressedAttribute)
                icon.skipped = "compressed";
            else if (icon.data.size() != iconDataSize(type))
                icon.skipped = "it has " + std::to_string(icon.data.size()) + " bytes, not " +
                               std::to_string(iconDataSize(type));
            else
                findMask(icon, resources);
            icons.push_back(icon);
        }
    }
    return icons;
}

std::string baseName(const std::string& path)
{
    std::filesystem::path file = std::filesystem::path(path).filename();
    // Only these extensions: in "SimpleText 1.4", ".4" belongs to the name.
    if (file.extension() == ".bin" || file.extension() == ".as")
        file = file.stem();
    std::string name = file.string();
    if (name.size() > 2 && name.compare(0, 2, "._") == 0)
        name.erase(0, 2);
    return name;
}

} // namespace png2rez
