#pragma once

#include "snowstorm/simulation/World.hpp"
#include <array>

namespace snowstorm
{
enum class ParticleKind { Powder, Puff, Ice, Dust, Trail, HeavyTrail, Star, Ribbon, Energy, Ring, HillPulse, Pickup };

// World anchor plus native pixel offsets. Motion stops at landing, then fades in place.
struct Particle
{
    ParticleKind kind;
    Tick born, lifetime;
    Vector2 anchor, offset, velocity;
    float gravity{};
    Tick landing{};
    std::size_t owner{World::environmentOwner};
    unsigned variant{};

    [[nodiscard]] Vector2 position(Tick now) const;
};

class Particles
{
  public:
    static constexpr std::size_t capacity = 1500;
    void reset(const World& world);
    void advance(Tick now);
    bool spawn(Particle particle);
    void observe(const World& world, const std::vector<Player>& previous);

    [[nodiscard]] const Particle* begin() const { return pool_.data(); }
    [[nodiscard]] const Particle* end() const { return begin()+count_; }
    [[nodiscard]] std::size_t size() const { return count_; }
    [[nodiscard]] Vector2 shake(Tick now) const;
    [[nodiscard]] float wallScale(std::uint64_t id, Tick now) const;

  private:
    struct WallTrack { SnowWall wall; Tick born; };
    std::array<Particle,capacity> pool_{};
    std::size_t count_{};
    std::vector<WallTrack> walls_;
    std::array<unsigned,maxPlayers> pickups_{};
    std::optional<Tick> shakeAt_;
    void burst(ParticleKind kind, Vector2 center, Tick now, unsigned count,
               std::size_t owner=World::environmentOwner);
};
}
