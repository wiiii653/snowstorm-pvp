#include "Training.hpp"
#include "LocalPlay.hpp"
#include <catch2/catch_test_macros.hpp>

using namespace snowstorm;

TEST_CASE("Scripted drills and the Easy duel complete through World commands","[training]")
{
    for (int i=0;i<lessonCount;++i)
    {
        CAPTURE(i);
        Tutorial tutorial;
        const auto step=static_cast<Lesson>(i);
        auto world=tutorial.start(step);
        ComputerPlayer easy(ComputerDifficulty::Easy);
        bool done=false;
        REQUIRE_FALSE(tutorial.completed(world,false,true));
        for (int tick=0;tick<1800 && !done;++tick)
        {
            const auto bot=tutorial.opponent(world,easy);
            const bool walking=(step==Lesson::Aim && tick==0) || step==Lesson::Move || step==Lesson::Gift || (step==Lesson::Hill && tick<45);
            const bool held=step==Lesson::Hold;
            const bool throwing=(step==Lesson::Aim && tick==0) || (step==Lesson::Gift && tick==30) ||
                heldThrowRequested(held,world.tick()+1,world.players()[0].throwReady);
            world.step({Vector2{walking ? 1.F : 0.F,0},bot.movement},
                       {throwing,bot.throwPressed},{step==Lesson::Wall && tick==40,bot.buildPressed},
                       {Vector2{},bot.aim},{false,true},{step==Lesson::Slide && tick==45,bot.slidePressed});
            done=tutorial.completed(world,held,true);
            if (!done) REQUIRE_FALSE(tutorial.needsRetry(world));
        }
        REQUIRE(done);
        if (step==Lesson::Duel) REQUIRE(world.tick()==60*ticksPerSecond);
        if (step==Lesson::Gift) REQUIRE(world.stats().players[0].presents()==1);
        if (step==Lesson::Slide) REQUIRE(world.stats().players[0].dodges==1);
        if (step==Lesson::Hold) REQUIRE(world.tick()==31);
    }
}

TEST_CASE("A missed present repeats and a late pickup can still be used","[training]")
{
    Tutorial tutorial;
    auto world=tutorial.start(Lesson::Gift);
    for (Tick tick=0;tick<World::presentInterval;++tick) world.step({});
    REQUIRE(tutorial.needsRetry(world));
    world=tutorial.start(Lesson::Gift);
    for (Tick tick=0;tick<World::presentInterval;++tick)
        world.step({Vector2{tick>=World::presentInterval-23 ? 1.F : 0.F,0}});
    REQUIRE_FALSE(tutorial.needsRetry(world));
    REQUIRE_FALSE(tutorial.completed(world,false,true));
    world.step({},{true});
    REQUIRE(tutorial.completed(world,false,true));
}

TEST_CASE("Sliding away as the scripted shot passes also earns credit","[training]")
{
    Tutorial tutorial;
    auto world=tutorial.start(Lesson::Slide);
    ComputerPlayer easy;
    bool done=false;
    for (int tick=0;tick<80 && !done;++tick)
    {
        const auto bot=tutorial.opponent(world,easy);
        world.step({Vector2{0,tick==45 ? 1.F : 0.F}},{false,bot.throwPressed},{},
                   {Vector2{},bot.aim},{false,true},{tick==45});
        done=tutorial.completed(world,false,true);
    }
    REQUIRE(done);
    REQUIRE(world.stats().players[0].dodges==0);
}

TEST_CASE("Hold resets on release and respects disabled keyboard repeat","[training]")
{
    for (bool repeat:{true,false})
    {
        Tutorial tutorial;
        auto world=tutorial.start(Lesson::Hold);
        bool done=false;
        for (int tick=0;tick<31;++tick)
        {
            const bool pressed=tick%15==0;
            world.step({},{pressed});
            done=tutorial.completed(world,pressed,repeat);
        }
        REQUIRE(done==!repeat);
    }
}

TEST_CASE("Practice overrides the active roster without changing local setup","[training]")
{
    Settings local;
    local.slotTypes[0]=Opponent::Computer;
    changeMatchMode(local,MatchMode::KingOfTheHill);
    for (std::size_t bots=1;bots<=3;++bots)
    {
        const auto active=practiceRoster(local,bots,ComputerDifficulty::Hard);
        REQUIRE(active.keyboard(0));
        REQUIRE(active.map==local.map);
        for (std::size_t i=1;i<=bots;++i)
        {
            REQUIRE(active.type(i)==Opponent::Computer);
            REQUIRE(active.aiLevel(i)==ComputerDifficulty::Hard);
        }
        const World world(practiceRules(active));
        REQUIRE(world.players().size()==bots+1);
        REQUIRE(world.hill());
        REQUIRE(world.rules().scoreLimit>static_cast<int>(world.rules().duration));
    }
    REQUIRE(local.type(0)==Opponent::Computer);
    REQUIRE(local.opponent==Opponent::Human);
}

TEST_CASE("First run can be dismissed and training pause choices are explicit","[training]")
{
    REQUIRE(offerTutorial(false,false,false));
    REQUIRE_FALSE(offerTutorial(true,false,false));
    REQUIRE_FALSE(offerTutorial(false,true,false));
    REQUIRE_FALSE(offerTutorial(false,false,true));
    LocalMenu menu;
    menu.show(LocalScreen::Offer);
    REQUIRE(menu.input({0,0,false,true})==MenuAction::Cancel);
    REQUIRE(menu.input({0,0,true})==MenuAction::Tutorial);
    menu.show(LocalScreen::Paused);
    menu.tutorial=true;
    menu.selected=2;
    REQUIRE(menu.input({0,0,true})==MenuAction::SkipLesson);
    menu.selected=5;
    REQUIRE(menu.input({0,0,true})==MenuAction::PreviousLesson);
    menu.tutorial=false;
    menu.practice=true;
    menu.selected=2;
    REQUIRE(menu.input({0,0,true})==MenuAction::Practice);
    menu.show(LocalScreen::Results);
    REQUIRE(menu.input({0,1,true})==MenuAction::Replay);
    REQUIRE(menu.input({0,1,true})==MenuAction::Practice);
}

TEST_CASE("Practice rounds two requested CTF bots up to three","[training][ctf]")
{
    Settings local;
    changeMatchMode(local,MatchMode::CaptureTheFlag);
    for (std::size_t bots=1;bots<=3;++bots)
    {
        const auto roster=practiceRoster(local,bots,ComputerDifficulty::Normal);
        World round(practiceRules(roster));
        REQUIRE(round.captureTheFlag());
        REQUIRE(round.players().size()==(bots==1 ? 2 : 4));
        REQUIRE(roster.keyboard(0));
        for (std::size_t i=1;i<round.players().size();++i)
        {
            REQUIRE(roster.type(i)==Opponent::Computer);
            REQUIRE(flagTeam(i)==(i==2 ? 0 : 1));
        }
    }
}
