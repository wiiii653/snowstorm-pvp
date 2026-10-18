#include "snowstorm/simulation/Weather.hpp"
#include <array>

namespace snowstorm
{
bool validWeatherMode(WeatherMode mode) noexcept
{
    return mode>=WeatherMode::Dynamic && mode<=WeatherMode::Blizzard;
}
std::string_view weatherModeName(WeatherMode mode) noexcept
{
    switch (mode)
    {
    case WeatherMode::Dynamic: return "DYNAMIC";
    case WeatherMode::Clear: return "CLEAR";
    case WeatherMode::Rain: return "RAIN";
    case WeatherMode::Snow: return "SNOW";
    case WeatherMode::Blizzard: return "BLIZZARD";
    }
    return "UNKNOWN";
}
std::string_view weatherName(WeatherKind kind) noexcept
{
    switch (kind)
    {
    case WeatherKind::Clear: return "CLEAR";
    case WeatherKind::Rain: return "RAIN";
    case WeatherKind::Snow: return "SNOW";
    case WeatherKind::Blizzard: return "BLIZZARD";
    }
    return "UNKNOWN";
}
WeatherState weatherAt(WeatherMode mode, std::uint32_t seed, Tick tick) noexcept
{
    const auto kindAt=[seed](Tick phase) {
        if (phase%4==0) return WeatherKind::Clear;
        // A seeded permutation visits each precipitation type once per cycle.
        const auto first=seed%3;
        const auto stride=1+(seed/3)%2;
        return static_cast<WeatherKind>(1+(first+(phase%4-1)*stride)%3);
    };
    WeatherState state;
    if (mode==WeatherMode::Dynamic)
    {
        const auto phase=tick/weatherPhaseDuration;
        state.kind=kindAt(phase);
        state.next=kindAt(phase+1);
        state.changesAt=(phase+1)*weatherPhaseDuration;
    }
    else
    {
        state.kind=mode==WeatherMode::Rain ? WeatherKind::Rain : mode==WeatherMode::Snow ? WeatherKind::Snow :
                   mode==WeatherMode::Blizzard ? WeatherKind::Blizzard : WeatherKind::Clear;
        state.next=state.kind;
    }
    if (state.kind==WeatherKind::Blizzard)
    {
        constexpr float d=0.70710678F;
        constexpr std::array<Vector2,8> directions{{{1,0},{d,d},{0,1},{-d,d},{-1,0},{-d,-d},{0,-1},{d,-d}}};
        const auto phase=tick/windPhaseDuration;
        const auto direction=directions[(seed+phase*(1+2*((seed/8)%4)))%directions.size()];
        state.wind={direction.x*blizzardAcceleration,direction.y*blizzardAcceleration};
        state.windChangesAt=(phase+1)*windPhaseDuration;
    }
    return state;
}
} // namespace snowstorm
