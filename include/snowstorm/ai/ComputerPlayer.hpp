#pragma once

#include "snowstorm/simulation/World.hpp"
#include "snowstorm/ai/Difficulty.hpp"
#include <vector>

namespace snowstorm
{
struct ComputerCommand
{
    Vector2 movement;
    Vector2 aim;
    bool throwPressed{false};
    bool buildPressed{false};
    bool slidePressed{false};
};

// One adapter per computer slot. Call once before each fixed World step.
// Reads public world state and emits ordinary input; never changes the world.
class ComputerPlayer
{
public:
    static constexpr Tick reactionTicks = 6;
    explicit ComputerPlayer(ComputerDifficulty difficulty = ComputerDifficulty::Normal);
    [[nodiscard]] ComputerDifficulty difficulty() const noexcept { return difficulty_; }
    [[nodiscard]] ComputerCommand update(const World& world, std::size_t slot);
    void reset();

private:
    ComputerDifficulty difficulty_;
    Tick nextDecision_{0};
    Tick observedTick_{0};
    Vector2 previousTarget_{};
    std::size_t targetSlot_{maxPlayers};
    bool trackingTarget_{false};
    ComputerCommand command_{};
    std::vector<Vector2> route_;
    std::size_t waypoint_{0};
};
} // namespace snowstorm
