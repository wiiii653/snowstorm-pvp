#include "snowstorm/core/Movement.hpp"

#include <cmath>
#include <algorithm>

namespace snowstorm
{
Vector2 clampMovement(Vector2 input) noexcept
{
    if (!std::isfinite(input.x) || !std::isfinite(input.y))
    {
        return {};
    }
    // Double intermediates also handle finite inputs near float's upper limit.
    const auto length = std::hypot(static_cast<double>(input.x), static_cast<double>(input.y));
    if (length > 1.0)
    {
        return {static_cast<float>(input.x / length), static_cast<float>(input.y / length)};
    }
    return input;
}
Vector2 radialDeadzone(Vector2 input, float deadzone) noexcept
{
    if (!std::isfinite(input.x) || !std::isfinite(input.y) ||
        !std::isfinite(deadzone) || deadzone < 0 || deadzone >= 1) return {};
    const double magnitude = std::hypot(static_cast<double>(input.x), static_cast<double>(input.y));
    if (magnitude <= deadzone || magnitude == 0) return {};
    const double speed = (std::min(magnitude, 1.0)-deadzone)/(1.0-deadzone);
    return {static_cast<float>(input.x/magnitude*speed), static_cast<float>(input.y/magnitude*speed)};
}
} // namespace snowstorm
