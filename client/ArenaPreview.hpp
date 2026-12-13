#pragma once

#include "snowstorm/data/Files.hpp"
#include <optional>
#include <vector>

namespace snowstorm
{
struct ArenaPreview
{
    std::string file;
    std::optional<Arena> arena;
};
using ArenaList=std::vector<ArenaPreview>;

inline ArenaList previewArenas(const std::filesystem::path& directory,
                       const std::vector<std::string>& files, const Settings& active)
{
    ArenaList result;
    for (const auto& file:files)
    {
        // Keep invalid custom files selectable so Apply can show the loader error.
        result.push_back({file,std::nullopt});
        try { result.back().arena=loadArena(directory/file,file==active.map ? active.level : ""); }
        catch (const std::runtime_error&) {}
    }
    return result;
}
}
