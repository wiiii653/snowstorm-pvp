#pragma once

#include "CombatFeedback.hpp"
#include "LocalPlay.hpp"
#include <algorithm>
#include <array>
#include <deque>
#include <optional>

namespace snowstorm
{
// Complete input at the World boundary, after AI, edge detection and auto-fire.
struct TickCommands
{
    std::array<Vector2,maxPlayers> movement{};
    std::array<bool,maxPlayers> throws{}, builds{};
    std::array<Vector2,maxPlayers> aim{};
    std::array<bool,maxPlayers> twinStick{}, slides{};

    void apply(World& world) const
    {
        world.step(movement,throws,builds,aim,twinStick,slides);
    }
};

inline bool autoHighlight(MatchEnd reason, bool enabled, bool animations)
{
    return enabled && animations && (reason==MatchEnd::ScoreLimit ||
        reason==MatchEnd::LastSurvivor || reason==MatchEnd::NoSurvivors);
}

class ReplayTape
{
public:
    static constexpr Tick interval=2*ticksPerSecond;
    static constexpr Tick capacity=6*interval;
    void recordAndStep(World& world, const TickCommands& commands);
    [[nodiscard]] Tick size() const;
    // Requires a nonempty tape. World owns its arena, entities and RNG streams.
    [[nodiscard]] const World& first() const { return blocks_.at(0).snapshot; }
    [[nodiscard]] const TickCommands& at(Tick offset) const;

private:
    struct Block
    {
        World snapshot;
        std::array<TickCommands,interval> inputs{};
        Tick count{};
    };
    std::deque<Block> blocks_;
};

// Playback borrows a frozen, nonempty tape until returning to results.
class InstantReplay
{
public:
    static constexpr Tick highlight=10*ticksPerSecond;
    static constexpr Tick automaticLength=4*ticksPerSecond;
    InstantReplay(const ReplayTape& tape, bool animations, bool automatic=false);
    [[nodiscard]] bool automatic() const { return automatic_; }
    void input(MenuCommand command);
    void pause() { paused_=true; }
    void resume() { paused_=false; }
    [[nodiscard]] bool paused() const { return paused_; }
    [[nodiscard]] bool finished() const { return finished_; }
    [[nodiscard]] bool slow() const;
    [[nodiscard]] Tick remaining() const { return tape_.size()-offset_; }
    [[nodiscard]] float progress() const;
    [[nodiscard]] const World& world() const { return world_; }
    [[nodiscard]] const CombatFeedback& feedback() const { return feedback_; }

    // Only newly presented ticks produce audio, even when frames repeat.
    template<class Play>
    void advance(double elapsed, Play play)
    {
        if (paused_ || finished_) return;
        elapsed_+=std::clamp(elapsed,0.0,5*tickSeconds);
        while (remaining())
        {
            const double period=slow() ? 2*tickSeconds : tickSeconds;
            if (elapsed_<period) return;
            elapsed_-=period;
            step();
            play(world_);
        }
        // Hold the final impact long enough to see the last simulation tick.
        finished_=elapsed_>=0.8;
    }

private:
    void restart();
    void step();
    const ReplayTape& tape_;
    World world_;
    CombatFeedback feedback_;
    Tick offset_{};
    [[nodiscard]] Tick length() const { return automatic_ ? automaticLength : highlight; }
    bool animations_;
    bool automatic_;
    bool paused_{}, finished_{};
    std::optional<bool> slowOverride_;
    double elapsed_{};
};
}
