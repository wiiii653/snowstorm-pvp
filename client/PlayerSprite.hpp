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
    {{0x349654,0x70cc78,0x1e603c,0xb0e8aa,0xd64246,0x8a222c,0xfa9c92}},
    {{0xde62ba,0xfa9ce2,0x98347c,0xffcef0,0x5cb6de,0x286896,0xb0e4f6}},
    {{0xcc3038,0xf46662,0x861c28,0xfcaaa0,0xbaccde,0x60728c,0xe6eef6}},
    {{0x8054be,0xb28aea,0x4e3080,0xd8c0f6,0x62caac,0x287868,0xacf0d6}},
#include "RewardRamps.inc"
}};

constexpr std::uint32_t remapPixel(std::uint32_t rgba, std::size_t slot,
                                   std::size_t colorId, std::size_t hatId)
{
    const auto rgb=rgba>>8;
    const auto& source=palettes[slot%2];
    const auto& colors=palettes[colorId];
    auto result=rgb;
    // The second tassel is baked into otherwise transparent pixels only.
    if (rgb==0x141737 || rgb==0xfafeec || rgb==0xa8d3d6)
    {
        if (slot<2) return 0;
        result=rgb==0x141737 ? 0x141736 :
               rgb==0xfafeec ? (hatId==2 ? colors[4] : 0xfbfeed)
                             : (hatId==2 ? colors[5] : 0xa9d3d7);
    }
    else if (rgb==0xfafeed || rgb==0xa8d3d7) // Cap pompom and cuff only.
        result=rgb==0xfafeed ? (hatId==2 ? colors[4] : 0xfbfeed)
                            : (hatId==2 ? colors[5] : 0xa9d3d7);
    else if (rgb==source[0]-0x010000 || rgb==source[1]-0x010000)
        result=hatId>=3 ? palettes[hatId+3][rgb==source[0]-0x010000 ? 0 : 1] :
               rgb==source[0]-0x010000 ? colors[hatId==1 ? 4 : 0] : colors[hatId==1 ? 6 : 1];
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
