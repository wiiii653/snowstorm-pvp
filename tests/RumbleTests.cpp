#include "Rumble.hpp"
#include <catch2/catch_test_macros.hpp>
#include <set>
#include <tuple>

namespace
{
using namespace snowstorm;

TEST_CASE("Rumble pulses stay distinct and scale both motors independently of duration","[rumble]")
{
    std::set<std::tuple<unsigned,unsigned,unsigned>> seen;
    for (auto pulse:{Pulse::Throw,Pulse::Shatter,Pulse::Gift,Pulse::Hill,Pulse::Flag,Pulse::Capture,
                    Pulse::MatchPoint,Pulse::Hit,Pulse::Knockout,Pulse::Win,Pulse::Lose})
    {
        const auto full=pattern(pulse,Rumble::Normal), low=pattern(pulse,Rumble::Low);
        REQUIRE(seen.emplace(full.low,full.high,full.milliseconds).second);
        REQUIRE(full.milliseconds>0);
        REQUIRE(low.milliseconds==full.milliseconds);
        REQUIRE(low.low*2==full.low);
        REQUIRE(low.high*2==full.high);
        REQUIRE(pattern(pulse,Rumble::Off).milliseconds==0);
    }
    REQUIRE(pattern(Pulse::None,Rumble::Normal).milliseconds==0);
    REQUIRE(pattern(Pulse::Knockout,Rumble::Normal).low>pattern(Pulse::Hit,Rumble::Normal).low);
}

TEST_CASE("Shatter reaches only nearby players and overrides a throw","[rumble]")
{
    World world;
    world.step({{{1,0},{}}});
    world.step({},{},{true});
    unsigned breaks=0, throws=0;
    for (int i=0;i<45;++i)
    {
        AudioFrame old(world);
        world.step({},{true});
        breaks+=tickPulse(old,world,0)==Pulse::Shatter;
        throws+=tickPulse(old,world,0)==Pulse::Throw;
        REQUIRE(tickPulse(old,world,1)==Pulse::None);
    }
    REQUIRE(breaks==1);
    REQUIRE(throws>0);
}

TEST_CASE("Hill points and match point route to the scoring slot","[rumble]")
{
    MatchRules rules;
    rules.mode=MatchMode::KingOfTheHill;
    rules.scoreLimit=3;
    auto arena=defaultArena();
    arena.props.clear();
    arena.hillPoints={{4,4}};
    World world(rules,arena);
    for (Tick i=1;i<=2*World::hillPointTicks;++i)
    {
        AudioFrame old(world);
        world.step({});
        if (i==World::hillPointTicks) CHECK(tickPulse(old,world,0)==Pulse::Hill);
        else if (i==2*World::hillPointTicks) CHECK(tickPulse(old,world,0)==Pulse::MatchPoint);
        else CHECK(tickPulse(old,world,0)==Pulse::None);
        CHECK(tickPulse(old,world,1)==Pulse::None);
    }
}

TEST_CASE("Only the gift collector gets a pickup pulse","[rumble]")
{
    MatchRules rules;
    rules.presentDrops=true;
    auto arena=defaultArena();
    arena.props.clear();
    arena.spawns={{0,{11,12}},{1,{15,12}}};
    World world(rules,arena);
    while (world.tick()<World::presentInterval) world.step({});
    REQUIRE(world.present());
    unsigned pickups=0;
    while (world.present() && world.tick()<2*World::presentInterval)
    {
        AudioFrame old(world);
        const auto p=world.players()[0].position, target=world.present()->center;
        world.step({{{target.x-p.x,target.y-p.y}}});
        pickups+=tickPulse(old,world,0)==Pulse::Gift;
        CHECK(tickPulse(old,world,1)==Pulse::None);
    }
    REQUIRE(pickups==1);
}

TEST_CASE("Damage, knockout, flag steal and capture follow the affected player","[rumble]")
{
    MatchRules rules;
    rules.mode=MatchMode::CaptureTheFlag;
    rules.scoreLimit=1;
    auto arena=defaultArena();
    arena.props.clear();
    arena.spawns={{0,{11,12}},{1,{15,12}}};
    World world(rules,arena);
    SECTION("Hits")
    {
        unsigned hits=0,outs=0;
        for (int i=0;i<120 && world.players()[0].health;++i)
        {
            AudioFrame old(world);
            world.step({},{false,true},{},{{{},{-1,0}}});
            hits+=tickPulse(old,world,0)==Pulse::Hit;
            outs+=tickPulse(old,world,0)==Pulse::Knockout;
            CHECK(tickPulse(old,world,1)!=Pulse::Hit);
        }
        CHECK(hits==2);
        CHECK(outs==1);
    }
    SECTION("Flags")
    {
        unsigned steals=0,captures=0;
        for (int i=0;i<100 && world.result()==MatchResult::Playing;++i)
        {
            AudioFrame old(world);
            world.step({{{world.flags()[1].carrier ? -1.F : 1.F,0}}});
            steals+=tickPulse(old,world,0)==Pulse::Flag;
            captures+=tickPulse(old,world,0)==Pulse::Capture;
            CHECK(tickPulse(old,world,1)==Pulse::None);
        }
        CHECK(steals==1);
        CHECK(captures==1);
    }
    for (std::size_t slot=0;slot<4;++slot)
    {
        CHECK(resultPulse(MatchResult::TeamB,slot)==(slot%2 ? Pulse::Win : Pulse::Lose));
        CHECK(resultPulse(MatchResult::Player3,slot)==(slot==2 ? Pulse::Win : Pulse::Lose));
        CHECK(resultPulse(MatchResult::Draw,slot)==Pulse::None);
    }
}
}
