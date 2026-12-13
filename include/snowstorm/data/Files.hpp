#pragma once

#include "snowstorm/simulation/World.hpp"
#include "snowstorm/core/Input.hpp"
#include "snowstorm/ai/Difficulty.hpp"
#include <array>
#include <filesystem>
#include <string>
#include <string_view>

namespace snowstorm
{
enum class Rumble { Off, Low, Normal };
inline constexpr std::array<std::string_view,3> rumbleIds{"off","low","normal"};
enum class DisplayStyle { Clean, Arcade, CRT };
inline constexpr std::array<std::string_view,3> displayStyleIds{"clean","arcade","crt"};
enum class Opponent { Human, Computer };
inline constexpr std::array<std::string_view,8> playerColorIds{"blue","orange","green","pink","red","purple","honey","ink"};
inline constexpr std::array<std::string_view,5> playerHatIds{"classic","stripe","contrast","sun","night"};
inline constexpr std::array<std::string_view,3> trailIds{"snow","star","mint"};
inline constexpr std::array<std::string_view,3> podiumIds{"plain","crown","halo"};
inline constexpr std::size_t playerNameLimit=10;
struct PlayerProfile
{
    std::string name;
    std::size_t colorId{};
    std::size_t hatId{}, trailId{}, podiumId{};
};
using PlayerProfiles=std::array<PlayerProfile,maxPlayers>;
inline const PlayerProfiles defaultPlayerProfiles{{{"P1",0,0},{"P2",1,0},{"P3",2,1},{"P4",3,2}}};
[[nodiscard]] char playerNameCharacter(char32_t c); // Zero for unsupported glyphs.
[[nodiscard]] std::string sanitizePlayerName(std::string_view name);
void cycleProfileColor(PlayerProfiles& profiles, std::size_t slot, int direction);
void normalizeProfiles(PlayerProfiles& profiles, Opponent opponent);

struct Settings
{
    std::size_t playerCount{2};
    // P2 retains the legacy opponent/difficulty fields.
    std::array<Opponent,maxPlayers> slotTypes{};
    std::array<ComputerDifficulty,maxPlayers> slotDifficulties{
        ComputerDifficulty::Normal,ComputerDifficulty::Normal,ComputerDifficulty::Normal,ComputerDifficulty::Normal};
    std::array<bool,maxPlayers> controllerOnly{false,false,true,true};
    [[nodiscard]] Opponent type(std::size_t slot) const { return slot==1 ? opponent : slotTypes.at(slot); }
    [[nodiscard]] ComputerDifficulty aiLevel(std::size_t slot) const { return slot==1 ? difficulty : slotDifficulties.at(slot); }
    [[nodiscard]] bool keyboard(std::size_t slot) const { return slot<2 && !controllerOnly[slot] && type(slot)==Opponent::Human; }
    Opponent opponent{Opponent::Human};
    PlayerProfiles players{defaultPlayerProfiles};
    ComputerDifficulty difficulty{ComputerDifficulty::Normal};
    bool customHillLimits{false}; // Preserve manual limits even when another slot count matches them.
    int scoreLimit{10};
    int durationSeconds{300};
    float movementDeadzone{0.18F};
    float aimDeadzone{0.22F};
    bool animations{true};
    bool screenShake{true};
    Rumble rumble{Rumble::Normal};
    bool autoReplay{true};
    int tutorialStars{}; // One bit per completed lesson.
    bool matchLog{false};
    bool keyboardAutoFire{true};
    SlideBalance slideBalance{SlideBalance::Classic};
    WeatherMode weather{WeatherMode::Dynamic};
    std::uint32_t weatherSeed{0};
    MatchMode mode{MatchMode::FreeForAll};
    std::optional<bool> presentDrops; // Absent uses the selected mode default.
    std::uint32_t objectiveSeed{0};
    int pixelScale{2};
    DisplayStyle displayStyle{DisplayStyle::Arcade};
    int uiScale{1};
    int musicVolume{25};
    int effectsVolume{35};
    KeyboardBindings keyboardBindings{defaultKeyboardBindings};
    PadBindings padBindings{defaultPadBindings};
    std::string map{"frosty-crossroads.json"};
    std::string level; // Optional LDtk level identifier.
    [[nodiscard]] MatchRules matchRules() const;
};
enum class MatchPreset { Quick, Standard, Custom };
[[nodiscard]] constexpr int presetScore(MatchMode mode, MatchPreset preset, std::size_t players) noexcept
{
    if (mode==MatchMode::CaptureTheFlag) return preset==MatchPreset::Quick ? 2 : 3;
    const int hillStandard=players==4 ? 30 : players==3 ? 40 : 60;
    const int standard=mode==MatchMode::KingOfTheHill ? hillStandard : 10;
    return preset==MatchPreset::Quick ? standard/2 : standard;
}
[[nodiscard]] constexpr int maxScoreLimit(MatchMode mode) noexcept
{
    return mode==MatchMode::KingOfTheHill ? 100 : 50;
}
[[nodiscard]] constexpr MatchPreset matchPreset(MatchMode mode, int score, int seconds, std::size_t players) noexcept
{
    const bool survival=mode==MatchMode::LastSnowmanStanding;
    if (seconds==180 && (survival || score==presetScore(mode,MatchPreset::Quick,players))) return MatchPreset::Quick;
    if (seconds==300 && (survival || score==presetScore(mode,MatchPreset::Standard,players))) return MatchPreset::Standard;
    return MatchPreset::Custom;
}
[[nodiscard]] inline MatchPreset matchPreset(const Settings& settings) noexcept
{
    if (settings.mode==MatchMode::KingOfTheHill && settings.customHillLimits) return MatchPreset::Custom;
    return matchPreset(settings.mode,settings.scoreLimit,settings.durationSeconds,settings.playerCount);
}
void cyclePlayerCount(Settings& settings, int direction);
void changePlayerCount(Settings& settings, std::size_t count);
void applyMatchPreset(Settings& settings, MatchPreset preset);
void changeMatchMode(Settings& settings, MatchMode mode);
void validateSettings(const Settings& settings);
[[nodiscard]] Arena parseArena(std::string_view source, std::string_view level = {});
[[nodiscard]] Arena loadArena(const std::filesystem::path& path, std::string_view level = {});
void saveArena(const std::filesystem::path& path, Arena arena);
[[nodiscard]] Settings parseSettings(std::string_view source);
[[nodiscard]] Settings loadSettings(const std::filesystem::path& path);
void saveSettings(const std::filesystem::path& path, const Settings& settings);
// Merge preferences without changing active map, rules, opponent or difficulty.
[[nodiscard]] Settings accessibilitySettings(Settings active, const Settings& edited);
[[nodiscard]] Settings profileSettings(Settings active, PlayerProfiles edited);
} // namespace snowstorm
