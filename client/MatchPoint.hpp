#pragma once

#include <array>
#include <string_view>

namespace snowstorm
{
// Presentation only: each bit identifies a player one elimination from the target.
inline unsigned matchPointMask(const std::array<int, 2> &scores, int scoreLimit,
                               bool matchPlaying) noexcept
{
    if (!matchPlaying || scoreLimit <= 0)
        return 0;

    unsigned mask = 0;
    for (unsigned i = 0; i < scores.size(); ++i)
        if (scores[i] == scoreLimit - 1)
            mask |= 1U << i;
    return mask;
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
