#include "WeatherFeedback.hpp"

#include <algorithm>
#include <cmath>

namespace snowstorm
{
void WeatherFeedback::reset(const World &world)
{
    tracks_.reset(world);
    coatings_.clear();
    treeFalls_.clear();
    treeFalls_.reserve(64);
    for (const auto &cover : world.arena().obstacles)
        coatings_.push_back({SnowSurface::Cover, cover.id, 90});
    for (const auto &prop : world.obstacles())
        coatings_.push_back(
            {SnowSurface::Prop, prop.id, prop.snowShedAt ? 0 : 300, 0, prop.snowShedAt});
    for (const auto &wall : world.walls())
        coatings_.push_back({SnowSurface::Wall, wall.id});
    groundSnow_ = wetness_ = 0;
    precipitation_ = {};
    const auto kind = world.weather().kind;
    if (kind != WeatherKind::Clear)
        precipitation_[static_cast<std::size_t>(kind) - 1] = 90;
    wind_ = world.weather().wind;
    windTravel_ = {};
    tick_ = world.tick();
}

void WeatherFeedback::observe(const World &world)
{
    if (world.tick() < tick_)
    {
        reset(world);
        return;
    }
    if (world.tick() == tick_)
        return;
    tracks_.observe(world);
    coatings_.erase(std::remove_if(coatings_.begin(), coatings_.end(),
                                   [&](const auto &coat)
                                   {
                                       return coat.surface == SnowSurface::Wall &&
                                              std::none_of(world.walls().begin(),
                                                           world.walls().end(),
                                                           [&](const auto &wall)
                                                           { return wall.id == coat.id; });
                                   }),
                    coatings_.end());
    for (const auto &wall : world.walls())
        if (std::none_of(coatings_.begin(), coatings_.end(), [&](const auto &coat)
                         { return coat.surface == SnowSurface::Wall && coat.id == wall.id; }))
            coatings_.push_back({SnowSurface::Wall, wall.id});

    for (Tick tick = tick_ + 1; tick <= world.tick(); ++tick)
    {
        // Each shower keeps its own launch tick and mass. Later hits cannot
        // restart it, erase landed snow, or launch an old pile back into the air.
        for (const auto &fall : treeFalls_)
            if (tick - fall.born >= TreeSnowFall::lifetime)
            {
                const auto coat = std::find_if(
                    coatings_.begin(), coatings_.end(), [&](const auto &value)
                    { return value.surface == SnowSurface::Prop && value.id == fall.id; });
                if (coat != coatings_.end())
                    coat->fallen = std::min(capacity, coat->fallen + static_cast<int>(std::round(
                                                                         fall.amount * capacity)));
            }
        treeFalls_.erase(std::remove_if(treeFalls_.begin(), treeFalls_.end(), [&](const auto &fall)
                                        { return tick - fall.born >= TreeSnowFall::lifetime; }),
                         treeFalls_.end());
        const auto weather = weatherAt(world.rules().weather, world.rules().weatherSeed, tick);
        const bool raining = weather.kind == WeatherKind::Rain;
        const int snowfall = weather.kind == WeatherKind::Snow       ? 2
                             : weather.kind == WeatherKind::Blizzard ? 3
                                                                     : 0;
        groundSnow_ = std::clamp(groundSnow_ + snowfall -
                                     (raining                          ? 4
                                      : snowfall == 0 && tick % 8 == 0 ? 1
                                                                       : 0),
                                 0, capacity);
        wetness_ = std::clamp(wetness_ + (raining ? 4 : -1), 0, capacity);
        for (std::size_t i = 0; i < precipitation_.size(); ++i)
        {
            const bool active = static_cast<std::size_t>(weather.kind) == i + 1;
            precipitation_[i] = std::clamp(precipitation_[i] + (active ? 6 : -6), 0, 90);
        }
        // Integrated wind keeps gust changes from teleporting the snow particle field.
        wind_.x += (weather.wind.x - wind_.x) * 0.12F;
        wind_.y += (weather.wind.y - wind_.y) * 0.12F;
        windTravel_.x += wind_.x / ticksPerSecond;
        windTravel_.y += wind_.y / ticksPerSecond;
        for (auto &coat : coatings_)
        {
            if (coat.surface == SnowSurface::Prop)
            {
                const auto prop =
                    std::find_if(world.obstacles().begin(), world.obstacles().end(),
                                 [&](const auto &value) { return value.id == coat.id; });
                if (prop != world.obstacles().end() && prop->snowShedAt > coat.shedAt &&
                    tick >= prop->snowShedAt)
                {
                    if (coat.snow > 0)
                    {
                        if (treeFalls_.size() < 64)
                            treeFalls_.push_back(
                                {coat.id, tick, static_cast<float>(coat.snow) / capacity});
                        else
                            coat.fallen = std::min(capacity, coat.fallen + coat.snow);
                    }
                    coat.snow = 0;
                    coat.shedAt = prop->snowShedAt;
                }
            }
            const int melt = raining ? 3 : snowfall == 0 && tick % 12 == coat.id % 12 ? 1 : 0;
            const int deposition = snowfall && tick % 4 == coat.id % 4 ? snowfall + 1 : snowfall;
            coat.snow = std::clamp(coat.snow + deposition - melt, 0, capacity);
            coat.fallen = std::max(0, coat.fallen - (raining ? 4 : tick % 12 == 0 ? 1 : 0));
        }
    }
    tick_ = world.tick();
}

float WeatherFeedback::snow(SnowSurface surface, std::uint64_t id) const
{
    const auto found = std::find_if(coatings_.begin(), coatings_.end(), [&](const auto &coat)
                                    { return coat.surface == surface && coat.id == id; });
    if (found == coatings_.end())
        return surface == SnowSurface::Prop ? 1.0F / 3 : 0;
    return static_cast<float>(found->snow) / capacity;
}

float WeatherFeedback::fallenSnow(std::uint64_t id) const
{
    const auto found = std::find_if(coatings_.begin(), coatings_.end(), [&](const auto &coat)
                                    { return coat.surface == SnowSurface::Prop && coat.id == id; });
    return found == coatings_.end() ? 0 : static_cast<float>(found->fallen) / capacity;
}

float WeatherFeedback::groundSnow() const
{
    return static_cast<float>(groundSnow_) / capacity;
}
float WeatherFeedback::wetness() const
{
    return static_cast<float>(wetness_) / capacity;
}
float WeatherFeedback::precipitation(WeatherKind kind) const
{
    return kind == WeatherKind::Clear
               ? 0
               : static_cast<float>(precipitation_[static_cast<std::size_t>(kind) - 1]) / 90;
}
} // namespace snowstorm
