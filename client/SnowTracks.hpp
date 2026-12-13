#pragma once

#include "snowstorm/simulation/World.hpp"
#include <array>
#include <cmath>
#include <deque>

namespace snowstorm
{
struct SnowMark
{
    Vector2 from, to;
    Tick born;
    int side; // Alternating boots; zero joins a slide segment to the previous one.
};

class SnowTracks
{
  public:
    static constexpr Tick lifetime = 8 * ticksPerSecond;
    static constexpr std::size_t capacity = 384;

    void reset(const World& world)
    {
        marks_.clear();
        for (std::size_t i=0; i<world.players().size(); ++i)
            walkers_[i] = {world.players()[i].position, 0, 1, world.players()[i].health > 0};
    }

    void observe(const World& world)
    {
        const auto now = world.tick();
        while (!marks_.empty() && now - marks_.front().born >= lifetime)
            marks_.pop_front();
        for (std::size_t i=0; i<world.players().size(); ++i)
        {
            const auto& player = world.players()[i];
            auto& walker = walkers_[i];
            const auto p = player.position;
            const auto previous = walker.previous;
            walker.previous = p;
            const float distance = std::hypot(p.x-previous.x, p.y-previous.y);
            if (!walker.alive || player.health == 0 || distance > 1)
            {
                walker = {p, 0, 1, player.health > 0};
                continue;
            }
            if (distance == 0) continue;
            const bool sliding = now < player.slideUntil;
            walker.travel += distance;
            if (!sliding && walker.travel < .6F) continue;
            walker.travel = sliding ? 0 : walker.travel - .6F;
            if (marks_.size() == capacity) marks_.pop_front();
            marks_.push_back({previous, p, now, sliding ? 0 : walker.side});
            if (!sliding) walker.side *= -1;
        }
    }

    [[nodiscard]] const std::deque<SnowMark>& marks() const { return marks_; }

  private:
    struct Walker
    {
        Vector2 previous;
        float travel;
        int side;
        bool alive;
    };
    std::array<Walker,maxPlayers> walkers_{};
    std::deque<SnowMark> marks_;
};
}
