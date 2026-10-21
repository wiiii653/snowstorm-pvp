#pragma once

#include "snowstorm/simulation/World.hpp"

#include <array>
#include <vector>

namespace snowstorm
{
enum class SnowSurface
{
    Cover,
    Prop,
    Wall
};

// Presentation history only. Coatings never change collision, health or wall mass.
class WeatherFeedback
{
  public:
    void reset(const World &world);
    void observe(const World &world);
    [[nodiscard]] float snow(SnowSurface surface, std::uint64_t id) const;
    [[nodiscard]] float fallenSnow(std::uint64_t id) const;
    [[nodiscard]] float groundSnow() const;
    [[nodiscard]] float wetness() const;
    [[nodiscard]] float precipitation(WeatherKind kind) const;
    [[nodiscard]] Vector2 windTravel() const
    {
        return windTravel_;
    }

  private:
    struct Coating
    {
        SnowSurface surface;
        std::uint64_t id;
        int snow{};
        int fallen{};
        Tick shedAt{};
    };
    static constexpr int capacity = 900;
    std::vector<Coating> coatings_;
    std::array<int, 3> precipitation_{};
    int groundSnow_{};
    int wetness_{};
    Vector2 wind_{}, windTravel_{};
    Tick tick_{};
};
} // namespace snowstorm
