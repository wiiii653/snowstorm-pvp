#pragma once

#include "snowstorm/simulation/World.hpp"
#include <tweeny/tweeny.h>
#include <array>

namespace snowstorm
{
struct PlayerFeedback
{
    float recoil{0};
    float flash{0};
    float scorePop{0};
};
class CombatFeedback
{
public:
    void reset(const World& world);
    // Called once after every simulation tick, never from rendering.
    void observe(const World& world);
    [[nodiscard]] std::array<PlayerFeedback,2> values() const;
private:
    struct Track
    {
        tweeny::tween<float> recoil=tweeny::from(0.0F).to(0.0F).during(1U).build();
        tweeny::tween<float> flash=tweeny::from(0.0F).to(0.0F).during(1U).build();
        tweeny::tween<float> score=tweeny::from(0.0F).to(0.0F).during(1U).build();
    };
    std::array<Track,2> tracks_;
    std::array<Player,2> previous_{};
    Tick tick_{0};
};
}
