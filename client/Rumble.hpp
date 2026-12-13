#pragma once

#include "AudioDirector.hpp"
#include "MatchPoint.hpp"
#include "snowstorm/data/Files.hpp"
#include <algorithm>
#include <cmath>

namespace snowstorm
{
enum class Pulse { None, Throw, Shatter, Gift, Hill, Flag, Capture, MatchPoint, Hit, Knockout, Win, Lose };
struct RumblePattern
{
    std::uint16_t low{}, high{};
    unsigned milliseconds{};
};

inline RumblePattern pattern(Pulse pulse, Rumble setting)
{
    if (setting==Rumble::Off) return {};
    constexpr RumblePattern patterns[]{
        {}, {0,5000,32}, {22000,8000,90}, {4000,21000,100},
        {10000,16000,55}, {8000,27000,120}, {24000,42000,210},
        {32000,22000,165}, {36500,18000,125}, {58000,37000,260},
        {26000,48000,340}, {39000,4000,280}
    };
    auto p=patterns[static_cast<std::size_t>(pulse)];
    if (setting==Rumble::Low) { p.low/=2; p.high/=2; }
    return p;
}

inline Pulse resultPulse(MatchResult result, std::size_t slot)
{
    if (!hasWinner(result) && !hasTeamWinner(result)) return Pulse::None;
    const bool won=hasTeamWinner(result) ? flagTeam(slot)==(result==MatchResult::TeamA ? 0U : 1U) :
                                          slot==winnerSlot(result);
    return won ? Pulse::Win : Pulse::Lose;
}

// SDL replaces a running pulse. Pick one cue per slot, prioritizing damage
// over objectives, then nearby impacts and incidental throws.
inline Pulse tickPulse(const AudioFrame& old, const World& world, std::size_t slot)
{
    if (world.tick()!=old.tick+1 || slot>=world.players().size() || slot>=old.players.size()) return Pulse::None;
    const auto& player=world.players()[slot];
    const auto& before=old.players[slot];
    if (player.health<before.health) return player.health ? Pulse::Hit : Pulse::Knockout;
    if (world.captureTheFlag())
    {
        if (player.score>before.score) return Pulse::Capture;
        for (std::size_t team=0;team<world.flags().size();++team)
            if (world.flags()[team].carrier==slot && old.flags[team].carrier!=slot) return Pulse::Flag;
    }
    if (matchPointMask(world) & ~old.matchPoint & (1U<<slot)) return Pulse::MatchPoint;
    if (world.hill() && player.score>before.score) return Pulse::Hill;
    const auto& stats=world.stats().players[slot];
    const auto& last=old.stats.players[slot];
    if (stats.powers!=last.powers) return Pulse::Gift;
    if (!player.health) return Pulse::None;
    for (const auto& wall:old.walls)
    {
        const auto center=wall.center;
        if (std::hypot(player.position.x-center.x,player.position.y-center.y)>3.F) continue;
        if (std::none_of(world.walls().begin(),world.walls().end(),[&](const auto& w){ return w.id==wall.id; }) &&
            std::none_of(world.meltedWalls().begin(),world.meltedWalls().end(),
                         [&](Vector2 p){ return p.x==center.x && p.y==center.y; })) return Pulse::Shatter;
    }
    return stats.throws>last.throws ? Pulse::Throw : Pulse::None;
}
}
