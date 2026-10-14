#pragma once

#include "snowstorm/core/Movement.hpp"
#include <cmath>

namespace snowstorm::camera
{
inline constexpr float xPixelsPerUnit = 592.0F/24;
inline constexpr float yPixelsPerUnit = 248.0F/24;
// Map stick directions from the screen into the flattened ground plane while
// retaining stick magnitude as world-speed fraction. Aim is normalized by World.
inline Vector2 worldInput(Vector2 screen)
{
    screen = clampMovement(screen);
    const double magnitude = std::hypot(static_cast<double>(screen.x), static_cast<double>(screen.y));
    if (magnitude == 0) return {};
    const double x = screen.x/xPixelsPerUnit;
    const double y = screen.y/yPixelsPerUnit;
    const double length = std::hypot(x,y);
    return {static_cast<float>(x/length*magnitude), static_cast<float>(y/length*magnitude)};
}
}
