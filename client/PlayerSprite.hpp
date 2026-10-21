#pragma once

#include "snowstorm/core/Tick.hpp"

namespace snowstorm::playerSprite
{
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
