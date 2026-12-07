#pragma once

#include "snowstorm/core/Tick.hpp"
#include "snowstorm/data/Files.hpp"
#include <cstdint>

namespace snowstorm::playerSprite
{
// RGB keys in generator order: coat, highlight, shadow, ice, scarf, fold, glint.
// The first two ramps are also the source atlas palettes for the two slots.
using Ramp=std::array<std::uint32_t,7>;
inline constexpr std::array<Ramp,playerColorIds.size()> palettes{{
    {{0x3984cf,0x68bce9,0x285899,0x9edaee,0xf5c04c,0xb36634,0xffe38b}},
    {{0xe26f37,0xffaa52,0xa84d30,0xffcb78,0x4ea09f,0x2a5a6d,0x9cddbf}},
    {{0x168675,0x62dab4,0x125447,0xb5f2d2,0xf5c04c,0x976131,0xffe38b}},
    {{0x9e4985,0xe29fd0,0x652855,0xf8cfe6,0x80c7dc,0x40648b,0xcdedf6}},
    {{0xd9a524,0xffde62,0x906724,0xffedb5,0x5764a6,0x31385c,0xb4beef}},
    {{0x536677,0xabb9c8,0x334151,0xe6eaf0,0xe38d4b,0x985230,0xffcf86}}
}};

constexpr std::uint32_t remapPixel(std::uint32_t rgba, std::size_t slot,
                                   std::size_t colorId, std::size_t hatId)
{
    const auto rgb=rgba>>8;
    const auto& source=palettes[slot];
    const auto& colors=palettes[colorId];
    auto result=rgb;
    if (rgb==0xfafeed || rgb==0xa8d3d7) // Cap pompom and cuff only.
        result=rgb==0xfafeed ? (hatId==2 ? colors[4] : 0xfbfeed)
                            : (hatId==2 ? colors[5] : 0xa9d3d7);
    else if (rgb==source[0]-0x010000 || rgb==source[1]-0x010000)
        result=rgb==source[0]-0x010000 ? colors[hatId==1 ? 4 : 0] : colors[hatId==1 ? 6 : 1];
    else
        for (std::size_t i=0;i<source.size();++i)
            if (rgb==source[i]) { result=colors[i]; break; }
    return (result<<8) | (rgba&255);
}

// Native pixels, shared by every standing/action pose in players.png.
inline constexpr int width = 28;
inline constexpr int height = 36;
inline constexpr int footX = 14;
inline constexpr int footY = 35;
inline constexpr int walkFrames = 8;
inline constexpr int idle = 8;
inline constexpr int breathe = 9;
inline constexpr int blink = 10;
inline constexpr int throwFirst = 11;
inline constexpr int crouchFirst = throwFirst + 3 * walkFrames;
inline constexpr int hurt = crouchFirst + 3;
inline constexpr int knockoutFirst = hurt + 1;
inline constexpr int victoryFirst = knockoutFirst + 4;
inline constexpr int frames = victoryFirst + 4;
inline constexpr int victoryPose(Tick elapsed, bool animated)
{
    return animated ? static_cast<int>((elapsed/6)%4) : 2;
}

inline constexpr int knockoutPose(Tick elapsed, bool animated)
{
    return !animated || elapsed >= 18 ? 3 : elapsed >= 10 ? 2 : elapsed >= 4 ? 1 : 0;
}
inline constexpr int slideSize = 48;
inline constexpr int slideFrames = 6;

// Entry and recovery belong to this slide, independent of the global clock.
inline constexpr int slidePose(Tick elapsed, Tick remaining, bool animated)
{
    if (!animated)
        return 2;
    if (remaining <= 3)
        return 5;
    if (remaining <= 6)
        return 4;
    if (elapsed < 3)
        return 0;
    if (elapsed < 6)
        return 1;
    return 2 + static_cast<int>(((elapsed - 6) / 4) % 2);
}
} // namespace snowstorm::playerSprite
