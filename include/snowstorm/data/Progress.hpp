#pragma once
#include "snowstorm/data/Files.hpp"
#include <vector>

namespace snowstorm
{
using Total=std::uint64_t;
struct Career
{
    std::array<Total,4> played{}, won{};
    Total throws{}, projectiles{}, hits{}, knockouts{}, walls{}, dodges{}, gifts{};
    Total hillTicks{}, captures{}, returns{}, ticks{}, bestHill{}, bestHits{}, streak{}, bestWins{};
    Total maps{}, weather{}, flawless{}, lastLife{};
    bool legacyTour{};
};
using Careers=std::array<Career,maxPlayers>;
struct MatchExtras
{
    bool damaged{};
    Total chain{}, bestHits{}, returns{};
};
struct CareerTracker
{
    std::array<MatchExtras,maxPlayers> extras{};
    std::array<Flag,2> flags{};
    void observe(const World& world);
};
struct Trophy
{
    const char* name;
    const char* hint;
    Total value, goal;
    bool earned() const { return value>=goal; }
};
using Trophies=std::array<Trophy,24>;
Trophies trophies(const Career& career);
struct Unlock { std::size_t slot, trophy; };
std::vector<Unlock> finishMatch(Careers& careers,const World& world,const Settings& roster,
                                const CareerTracker& tracker,bool liveLocal);
struct Reward
{
    const char* label;
    std::size_t PlayerProfile::*field;
    std::size_t id, trophy;
};
inline constexpr std::array<Reward,8> rewards{{
    {"SUN CAP",&PlayerProfile::hatId,3,0},{"NIGHT CAP",&PlayerProfile::hatId,4,8},
    {"HONEY COAT",&PlayerProfile::colorId,6,1},{"INK COAT",&PlayerProfile::colorId,7,17},
    {"STAR TRAIL",&PlayerProfile::trailId,1,3},{"MINT TRAIL",&PlayerProfile::trailId,2,7},
    {"CROWN",&PlayerProfile::podiumId,1,2},{"HALO",&PlayerProfile::podiumId,2,16}
}};
void enforceUnlocks(Settings& settings,const Careers& careers);
Careers loadProgress(const std::filesystem::path& path) noexcept;
[[nodiscard]] bool saveProgress(const std::filesystem::path& path,const Careers& careers) noexcept;
}
