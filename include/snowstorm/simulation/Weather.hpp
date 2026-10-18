#pragma once

#include "snowstorm/core/Movement.hpp"
#include "snowstorm/core/Tick.hpp"
#include <string_view>

namespace snowstorm
{
enum class WeatherKind { Clear, Rain, Snow, Blizzard };
enum class WeatherMode { Dynamic, Clear, Rain, Snow, Blizzard };
inline constexpr Tick weatherPhaseDuration=20*ticksPerSecond;
inline constexpr Tick windPhaseDuration=5*ticksPerSecond;
inline constexpr Tick weatherWarningDuration=3*ticksPerSecond;
inline constexpr Tick clearWallLifetime=20*ticksPerSecond;
inline constexpr unsigned wallMeltCapacity=2*clearWallLifetime;
inline constexpr float blizzardAcceleration=3.0F; // World units per second squared.
struct WeatherState
{
    WeatherKind kind{WeatherKind::Clear};
    Vector2 wind{}; // Acceleration, applied equally to every projectile.
    WeatherKind next{WeatherKind::Clear};
    Tick changesAt{0}; // Zero for fixed weather.
    Tick windChangesAt{0};
};
[[nodiscard]] bool validWeatherMode(WeatherMode mode) noexcept;
[[nodiscard]] std::string_view weatherModeName(WeatherMode mode) noexcept;
[[nodiscard]] std::string_view weatherName(WeatherKind kind) noexcept;
// Pure tick/seed sampling: pause and replay need no weather clock or global RNG.
[[nodiscard]] WeatherState weatherAt(WeatherMode mode, std::uint32_t seed, Tick tick) noexcept;
[[nodiscard]] constexpr unsigned wallMeltRate(WeatherKind kind) noexcept
{
    return kind==WeatherKind::Rain ? 4 : kind==WeatherKind::Snow ? 1 : 2;
}
[[nodiscard]] constexpr Tick weatherSlideDuration(WeatherKind kind) noexcept
{
    return kind==WeatherKind::Rain ? 54 : kind==WeatherKind::Snow ? 27 : 36;
}
} // namespace snowstorm
