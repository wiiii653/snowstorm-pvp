#pragma once

#include "snowstorm/simulation/World.hpp"
#include "snowstorm/core/Input.hpp"
#include "snowstorm/ai/Difficulty.hpp"
#include <filesystem>
#include <string>
#include <string_view>

namespace snowstorm
{
enum class Opponent { Human, Computer };
struct Settings
{
    Opponent opponent{Opponent::Human};
    ComputerDifficulty difficulty{ComputerDifficulty::Normal};
    int scoreLimit{10};
    int durationSeconds{300};
    float movementDeadzone{0.18F};
    float aimDeadzone{0.22F};
    bool animations{true};
    bool keyboardAutoFire{true};
    SlideBalance slideBalance{SlideBalance::Classic};
    WeatherMode weather{WeatherMode::Dynamic};
    std::uint32_t weatherSeed{0};
    int pixelScale{2};
    int uiScale{1};
    int musicVolume{25};
    int effectsVolume{35};
    KeyboardBindings keyboardBindings{defaultKeyboardBindings};
    PadBindings padBindings{defaultPadBindings};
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
// Merge preferences without changing active map, rules, opponent or difficulty.
[[nodiscard]] Settings accessibilitySettings(Settings active, const Settings& edited);
} // namespace snowstorm
