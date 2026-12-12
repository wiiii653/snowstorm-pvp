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
    explicit Exhibition(const Arena& arena, WeatherMode weather)
        : world({5, 30*ticksPerSecond, SlideBalance::Classic, weather},arena)
    {
        feedback.reset(world);
    }

    World world;
    CombatFeedback feedback;
    ComputerPlayer left{ComputerDifficulty::Hard};
    ComputerPlayer right{ComputerDifficulty::Normal};

    void step()
    {
        const auto a=left.update(world,0);
        const auto b=right.update(world,1);
        world.step({a.movement,b.movement},{a.throwPressed,b.throwPressed},
                   {a.buildPressed,b.buildPressed},{a.aim,b.aim},{true,true},
                   {a.slidePressed,b.slidePressed});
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

    void start(const Arena& arena)
    {
        constexpr std::array weather{WeatherMode::Snow,WeatherMode::Blizzard,WeatherMode::Rain};
        match_.emplace(arena,weather[next_]);
        next_=(next_+1)%weather.size();
        elapsed_=0;
    }

    void advance(double seconds, const Arena& arena, bool autoStart)
    {
        elapsed_+=std::clamp(seconds,0.0,0.25);
        if (!match_)
        {
            if (!autoStart) elapsed_=0;
            else if (elapsed_>=20) start(arena);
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
