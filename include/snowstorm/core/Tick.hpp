#pragma once

#include <cstdint>

namespace snowstorm
{
using Tick = std::uint64_t;
inline constexpr std::uint32_t ticksPerSecond = 30;
inline constexpr double tickSeconds = 1.0 / ticksPerSecond;
} // namespace snowstorm
