#pragma once

#include "CombatFeedback.hpp"
#include "snowstorm/ai/ComputerPlayer.hpp"
#include <algorithm>
#include <array>
#include <optional>

namespace snowstorm
{
// A title-screen performance owns its own match. Nothing here borrows live match state.
struct Exhibition
{
    explicit Exhibition(const Arena& arena, const MatchRules& rules)
        : world(rules,arena)
    {
        feedback.reset(world);
    }

    World world;
    CombatFeedback feedback;
    std::array<ComputerPlayer,maxPlayers> bots{ComputerPlayer{ComputerDifficulty::Hard},
        ComputerPlayer{ComputerDifficulty::Normal},ComputerPlayer{ComputerDifficulty::Hard},
        ComputerPlayer{ComputerDifficulty::Normal}};

    void step()
    {
        std::array<Vector2,maxPlayers> movement{},aim{};
        std::array<bool,maxPlayers> throws{},builds{},slides{},twinStick{};
        for (std::size_t slot=0;slot<world.players().size();++slot)
        {
            const auto command=bots[slot].update(world,slot);
            movement[slot]=command.movement;
            aim[slot]=command.aim;
            throws[slot]=command.throwPressed;
            builds[slot]=command.buildPressed;
            slides[slot]=command.slidePressed;
            twinStick[slot]=true;
        }
        world.step(movement,throws,builds,aim,twinStick,slides);
        feedback.observe(world);
    }

};

class AttractMode
{
public:
    [[nodiscard]] const Exhibition* current() const { return match_ ? &*match_ : nullptr; }

    void cancel()
    {
        match_.reset();
        elapsed_=0;
    }

    void start(const Arena& arena, MatchRules rules = {})
    {
        constexpr std::array weather{WeatherMode::Snow,WeatherMode::Blizzard,WeatherMode::Rain};
        rules.weather=weather[next_];
        rules.duration=30*ticksPerSecond;
        rules.scoreLimit=rules.mode==MatchMode::CaptureTheFlag ? 1 : 5;
        match_.emplace(arena,rules);
        next_=(next_+1)%weather.size();
        elapsed_=0;
    }

    void advance(double seconds, const Arena& arena, bool autoStart, MatchRules rules = {})
    {
        elapsed_+=std::clamp(seconds,0.0,0.25);
        if (!match_)
        {
            if (!autoStart) elapsed_=0;
            else if (elapsed_>=20) start(arena,rules);
            return;
        }
        if (match_->world.result()!=MatchResult::Playing)
        {
            if (elapsed_>=3) cancel();
            return;
        }
        while (elapsed_>=tickSeconds)
        {
            elapsed_-=tickSeconds;
            match_->step();
            if (match_->world.result()!=MatchResult::Playing)
            {
                elapsed_=0;
                break;
            }
        }
    }

private:
    std::optional<Exhibition> match_;
    std::size_t next_{0};
    double elapsed_{0};
};
} // namespace snowstorm
