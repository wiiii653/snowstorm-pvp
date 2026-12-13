#pragma once

#include "snowstorm/simulation/World.hpp"
#include <array>
#include <string_view>

namespace snowstorm
{
// Presentation only: each bit identifies a player one elimination from the target.
inline unsigned matchPointMask(const std::array<int,maxPlayers>& scores, int scoreLimit,
                               bool matchPlaying, std::size_t activeSlots) noexcept
{
    if (!matchPlaying || scoreLimit <= 0)
        return 0;

    unsigned mask = 0;
    for (std::size_t i=0;i<activeSlots;++i)
        if (scores[i] == scoreLimit - 1)
            mask |= 1U << i;
    return mask;
}

// A survival contender can finish with one ordinary hit against the last rival.
inline unsigned matchPointMask(const World& world) noexcept
{
    if (world.result()!=MatchResult::Playing) return 0;
    const auto& players=world.players();
    if (world.rules().mode==MatchMode::LastSnowmanStanding)
    {
        unsigned living=0, vulnerable=0, survivors=0;
        for (std::size_t slot=0;slot<players.size();++slot)
        {
            if (players[slot].lives>0)
            {
                living|=1U<<slot;
                ++survivors;
            }
            if (players[slot].lives==1 && players[slot].health==1 && players[slot].power.kind!=PowerUp::FrostShield)
                vulnerable|=1U<<slot;
        }
        if (survivors!=2 || !vulnerable) return 0;
        return vulnerable==living ? living : living & ~vulnerable;
    }
    std::array<int,maxPlayers> scores{};
    for (std::size_t slot=0;slot<players.size();++slot) scores[slot]=
        world.captureTheFlag() ? world.teamScore(flagTeam(slot)) : players[slot].score;
    return matchPointMask(scores,world.rules().scoreLimit,true,players.size());
}

inline std::string_view matchPointLabel(unsigned mask, bool computer, bool large) noexcept
{
    switch (mask)
    {
    case 1:
        return large ? "P1 MATCH PT" : "P1 MATCH POINT";
    case 2:
        return computer ? (large ? "CPU MATCH PT" : "CPU MATCH POINT")
                        : (large ? "P2 MATCH PT" : "P2 MATCH POINT");
    case 3:
        return large ? "BOTH MATCH PT" : "BOTH MATCH POINT";
    default:
        return {};
    }
}
} // namespace snowstorm
