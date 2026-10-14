#pragma once

namespace snowstorm
{
struct Vector2
{
    float x{0.0F};
    float y{0.0F};
};

// Preserve analog input inside the unit circle; neutralize non-finite input.
[[nodiscard]] Vector2 clampMovement(Vector2 input) noexcept;
// Radial deadzone with continuous magnitude remapping from deadzone..1 to 0..1.
[[nodiscard]] Vector2 radialDeadzone(Vector2 input, float deadzone) noexcept;
} // namespace snowstorm
