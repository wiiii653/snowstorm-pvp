#pragma once

#include "snowstorm/simulation/World.hpp"
#include "SnowTracks.hpp"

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

struct TreeSnowFall
{
    std::uint64_t id;
    Tick born;
    float amount; // Captured coating fraction, independent of later hits or regrowth.
    static constexpr Tick lifetime = 24;
};

// Presentation history only. Coatings never change collision, health or wall mass.
class WeatherFeedback
{
  public:
    void reset(const World &world);
    void observe(const World &world);
    [[nodiscard]] const SnowTracks& tracks() const { return tracks_; }
    [[nodiscard]] float snow(SnowSurface surface, std::uint64_t id) const;
    [[nodiscard]] float fallenSnow(std::uint64_t id) const;
    [[nodiscard]] const std::vector<TreeSnowFall> &treeFalls() const
    {
        return treeFalls_;
    }
    [[nodiscard]] float groundSnow() const;
    [[nodiscard]] float wetness() const;
    [[nodiscard]] float precipitation(WeatherKind kind) const;
    [[nodiscard]] Vector2 windTravel() const
    {
        return windTravel_;
    }

  private:
    SnowTracks tracks_;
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
    std::vector<TreeSnowFall> treeFalls_;
    std::array<int, 3> precipitation_{};
    int groundSnow_{};
    int wetness_{};
    Vector2 wind_{}, windTravel_{};
    Tick tick_{};
};
} // namespace snowstorm
