#pragma once

#include "snowstorm/simulation/World.hpp"

namespace snowstorm
{
struct MatchAward
{
    std::string_view title;
    std::size_t slot;
};

[[nodiscard]] inline std::vector<MatchAward> matchAwards(const World& world)
{
    std::vector<MatchAward> awards;
    const auto& stats=world.stats().players;
    const auto award=[&](std::string_view title, auto value, bool allowNonPositive=false)
    {
        if (awards.size()==3) return;
        std::size_t winner=0;
        bool tied=false;
        for (std::size_t slot=1;slot<world.players().size();++slot)
        {
            if (value(stats[slot])==value(stats[winner])) tied=true;
            if (value(stats[slot])>value(stats[winner]))
            {
                winner=slot;
                tied=false;
            }
        }
        if (!tied && (allowNonPositive || value(stats[winner])>0)) awards.push_back({title,winner});
    };
    if (world.hill()) award("HILL HOLDER",[](const auto& p) { return p.captureTicks; });
    award("SHARPSHOOTER",[](const auto& p) { return p.throws>=5 ? p.accuracy() : 0.0; });
    award("BUILDER",[](const auto& p) { return p.walls; });
    award("ESCAPE ARTIST",[](const auto& p) { return p.dodges; });
    if (awards.size()<2) award("MOST ELIMINATIONS",[](const auto& p) { return p.knockouts; });
    if (awards.size()<2) award("MOST THROWS",[](const auto& p) { return p.throws; });
    if (awards.size()<2 && world.rules().mode==MatchMode::LastSnowmanStanding)
        award("LONGEST SURVIVAL",[](const auto& p) { return p.survivalTicks; });
    if (awards.size()<2)
        award("FEWEST KOS TAKEN",[](const auto& p) { return -static_cast<long long>(p.knockedOut); },true);
    if (awards.size()<2)
        award("MOST DAMAGE HITS",[](const auto& p) { return p.hits; });
    return awards;
}
} // namespace snowstorm
