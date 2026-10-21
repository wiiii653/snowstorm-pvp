#pragma once

#include "snowstorm/core/Movement.hpp"
#include <cmath>

namespace snowstorm::camera
{
// Full-width arena with room for a standing character above the northern edge.
inline constexpr float boardLeft = 0;
inline constexpr float boardTop = 56;
inline constexpr float boardWidth = 640;
inline constexpr float boardHeight = 280;
inline constexpr float actorHeadroom = 36;
inline constexpr float groundTop = boardTop + actorHeadroom;
inline constexpr float xPixelsPerUnit = boardWidth / 24;
inline constexpr float yPixelsPerUnit = (boardHeight - actorHeadroom) / 24;
// Map stick directions from the screen into the flattened ground plane while
// retaining stick magnitude as world-speed fraction. Aim is normalized by World.
inline Vector2 worldInput(Vector2 screen)
{
    screen = clampMovement(screen);
    const double magnitude =
        std::hypot(static_cast<double>(screen.x), static_cast<double>(screen.y));
    if (magnitude == 0)
        return {};
    const double x = screen.x / xPixelsPerUnit;
    const double y = screen.y / yPixelsPerUnit;
    const double length = std::hypot(x, y);
    return {static_cast<float>(x / length * magnitude), static_cast<float>(y / length * magnitude)};
}
} // namespace snowstorm::camera
