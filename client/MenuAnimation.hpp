#pragma once

#include "LocalPlay.hpp"
#include <algorithm>
#include <cmath>

namespace snowstorm
{
// Only the visible menu clock advances. Transitions never delay commands.
struct MenuAnimation
{
    LocalScreen screen{LocalScreen::Playing};
    double age{};
    static constexpr double duration=0.15;
    std::array<double,static_cast<std::size_t>(LocalScreen::Players)+1> clocks{};

    void update(LocalScreen next, double elapsed, bool focused, bool enabled)
    {
        if (screen!=next) age=0;
        screen=next;
        auto& clock=clocks[static_cast<std::size_t>(screen)];
        if (!enabled)
        {
            age=duration;
            clock=0;
        }
        else if (focused)
        {
            age=std::min(duration,age+elapsed);
            clock=std::fmod(clock+elapsed,120.0);
        }
    }

    int tick() const { return static_cast<int>(60*clocks[static_cast<std::size_t>(screen)]); }
    int offset() const
    {
        const double left=1-age/duration;
        return static_cast<int>(std::round(18*left*left));
    }
};
} // namespace snowstorm
