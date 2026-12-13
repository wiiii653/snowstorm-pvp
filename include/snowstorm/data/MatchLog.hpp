#pragma once

#include "snowstorm/data/Files.hpp"

namespace snowstorm
{
using MatchInputKinds=std::array<std::string_view,maxPlayers>;

// Returns false on write failure. Disabled and unfinished matches leave the path untouched.
bool appendMatchLog(const std::filesystem::path& path, const World& world, const Settings& settings,
                    const MatchInputKinds& inputs, std::string_view buildVersion, bool enabled) noexcept;
} // namespace snowstorm
