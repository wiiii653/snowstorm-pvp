#pragma once

#include "snowstorm/simulation/World.hpp"
#include <filesystem>
#include <string_view>

namespace snowstorm
{
enum class Opponent { Human, Computer };
struct Settings
{
    Opponent opponent{Opponent::Human};
    int scoreLimit{10};
    int durationSeconds{300};
    float movementDeadzone{0.18F};
    float aimDeadzone{0.22F};
    bool animations{true};
    int pixelScale{2};
    std::string map{"frosty-crossroads.json"};
    std::string level; // Optional LDtk level identifier.
    [[nodiscard]] MatchRules matchRules() const;
};
void validateSettings(const Settings& settings);
[[nodiscard]] Arena parseArena(std::string_view source, std::string_view level = {});
[[nodiscard]] Arena loadArena(const std::filesystem::path& path, std::string_view level = {});
void saveArena(const std::filesystem::path& path, Arena arena);
[[nodiscard]] Settings parseSettings(std::string_view source);
[[nodiscard]] Settings loadSettings(const std::filesystem::path& path);
void saveSettings(const std::filesystem::path& path, const Settings& settings);
} // namespace snowstorm
