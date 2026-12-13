#pragma once

#include "snowstorm/ai/ComputerPlayer.hpp"
#include "snowstorm/data/Files.hpp"
#include <cmath>
#include <limits>

namespace snowstorm
{
enum class Lesson { Move, Aim, Hold, Wall, Slide, Gift, Hill, Duel };
constexpr int lessonCount=8;
constexpr int lessonStar(Lesson lesson) { return 1<<static_cast<int>(lesson); }

inline bool offerTutorial(bool settingsExist, bool demo, bool diagnostics)
{
    return !settingsExist && !demo && !diagnostics;
}

// A fresh roster for the session. Never write these slot overrides to disk.
inline Settings practiceRoster(Settings value, std::size_t bots, ComputerDifficulty level)
{
    changePlayerCount(value,bots+1);
    value.slotTypes.fill(Opponent::Computer);
    value.slotTypes[0]=Opponent::Human;
    value.controllerOnly[0]=value.controllerOnly[1]=false;
    value.opponent=Opponent::Computer;
    value.slotDifficulties.fill(level);
    value.difficulty=level;
    normalizeProfiles(value.players,value.opponent);
    return value;
}

inline MatchRules practiceRules(const Settings& roster)
{
    auto rules=roster.matchRules();
    // World requires a positive target. Even one point every tick cannot reach this.
    rules.scoreLimit=std::numeric_limits<int>::max();
    return rules;
}

struct Tutorial
{
    Lesson lesson{};
    unsigned heldShots{};
    unsigned lastThrows{};
    bool incoming{};
    bool slidingPast{};
    Vector2 shotDirection{};

    World start(Lesson step)
    {
        *this=Tutorial{};
        lesson=step;
        Arena arena{"training","SNOW SCHOOL",24,24,{},{{1,{6,12}},{2,{18,12}}}};
        MatchRules rules;
        rules.scoreLimit=std::numeric_limits<int>::max();
        // Face slightly north so the player must actually aim at the dummy.
        if (lesson==Lesson::Aim)
            for (auto& spawn:arena.spawns) spawn.position.y=14;
        if (lesson==Lesson::Duel) rules.duration=60*ticksPerSecond;
        if (lesson==Lesson::Hill)
        {
            rules.mode=MatchMode::KingOfTheHill;
            arena.hillPoints={{12,12}};
        }
        if (lesson==Lesson::Gift)
        {
            rules.presentDrops=true;
            rules.objectiveSeed=182; // First drop is a giant snowball at (9.5,12.5).
        }
        World world(rules,arena);
        if (lesson==Lesson::Gift)
            while (world.tick()<World::presentInterval) world.step({});
        return world;
    }

    ComputerCommand opponent(const World& world, ComputerPlayer& easy)
    {
        if (lesson==Lesson::Duel) return easy.update(world,1);
        ComputerCommand command{};
        if (lesson!=Lesson::Wall && lesson!=Lesson::Slide) return command;
        const auto from=world.players()[1].position;
        const auto to=world.players()[0].position;
        command.aim={to.x-from.x,to.y-from.y};
        command.throwPressed=world.tick()%100==35 && world.players()[0].health>0;
        if (command.throwPressed)
        {
            shotDirection=command.aim;
            incoming=true;
            slidingPast=false;
        }
        return command;
    }

    bool needsRetry(const World& world) const
    {
        if (lesson==Lesson::Duel) return false;
        if (world.result()!=MatchResult::Playing) return true;
        // Repeat the same drop if it was missed. Allow late pickups their full duration.
        return lesson==Lesson::Gift && world.players()[0].power.kind==PowerUp::None &&
               (world.tick()>=2*World::presentInterval || world.stats().players[0].presents());
    }

    // Called after each ordinary World step. Only accepted actions count.
    bool completed(const World& world, bool held, bool autoFire)
    {
        const auto& player=world.players()[0];
        const auto& stats=world.stats().players[0];
        switch (lesson)
        {
        case Lesson::Move: return std::hypot(player.position.x-6,player.position.y-12)>=1.5F;
        case Lesson::Aim: return stats.hits>0;
        case Lesson::Hold:
            if (autoFire && !held) heldShots=0;
            else heldShots+=stats.throws-lastThrows;
            lastThrows=stats.throws;
            return heldShots>=3;
        case Lesson::Wall:
            for (const auto& wall:world.walls())
                if (wall.owner==0 && wall.health<3) return true;
            return false;
        case Lesson::Slide:
            if (stats.dodges) return true;
            // Also accept a lateral dodge when the ball passes the sliding player.
            if (incoming)
            {
                for (const auto& ball:world.snowballs())
                    if (ball.owner==1)
                    {
                        const auto dx=player.position.x-ball.position.x;
                        const auto dy=player.position.y-ball.position.y;
                        const auto ahead=dx*shotDirection.x+dy*shotDirection.y;
                        if (player.slideUntil>world.tick() && std::hypot(dx,dy)<3.5F)
                        {
                            if (ahead<0 && slidingPast) return true;
                            slidingPast=ahead>=0;
                        }
                        return false;
                    }
                incoming=false;
            }
            return false;
        case Lesson::Gift:
            return player.power.kind==PowerUp::GiantSnowball && player.power.throwsRemaining==1;
        case Lesson::Hill: return player.score>0;
        case Lesson::Duel: return world.result()!=MatchResult::Playing;
        }
        return false;
    }
};
} // namespace snowstorm
