#pragma once

#include "LocalPlay.hpp"
#include <cmath>

namespace snowstorm
{
// Only the destination screen advances its reveal. Menus never inherit a wipe.
struct ScreenTransition
{
    LocalScreen destination{LocalScreen::Title};
    double age{};
    static constexpr double duration=0.36;

    void start(LocalScreen next)
    {
        destination=next;
        age=0;
    }

    void advance(double elapsed, bool focused, LocalScreen screen, bool animated)
    {
        if (!animated) age=duration;
        else if (focused && screen==destination)
            age=std::min(duration,age+std::max(0.0,elapsed));
    }

    [[nodiscard]] float progress(LocalScreen screen) const
    {
        return screen==destination ? static_cast<float>(age/duration) : 1.0F;
    }
};

inline float matchPointWarmth(Tick tick, bool animated)
{
    // One slow breath every three seconds, centred on the static value.
    constexpr Tick period=3*ticksPerSecond;
    return animated ? 0.65F+0.35F*std::sin(6.2831853F*(tick%period)/period) : 0.65F;
}
} // namespace snowstorm
