#include "CombatFeedback.hpp"
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Combat effects follow ticks and leave paused frames unchanged", "[feedback]")
{
    snowstorm::World world;
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    world.step({}, {true,false}); feedback.observe(world);
    REQUIRE(feedback.values()[0].recoil==1);
    REQUIRE(feedback.values()[1].recoil==0);
    for (int i=0;i<20;++i) feedback.observe(world);
    REQUIRE(feedback.values()[0].recoil==1);
    world.step({}); feedback.observe(world);
    REQUIRE(feedback.values()[0].recoil<1);
    REQUIRE(feedback.values()[0].recoil>0);
    for (int i=0;i<5;++i) { world.step({}); feedback.observe(world); }
    REQUIRE(feedback.values()[0].recoil==0);
    world.step({}, {true,false}); // Still on cooldown: no animation.
    feedback.observe(world);
    REQUIRE(feedback.values()[0].recoil==0);
    feedback.reset(snowstorm::World{});
    REQUIRE(feedback.values()[0].recoil==0);
}
TEST_CASE("Damage and elimination trigger feedback without altering gameplay", "[feedback]")
{
    auto arena=snowstorm::defaultArena();
    arena.obstacles.clear();
    arena.spawns={{0,{4,4}},{1,{6,4}}};
    snowstorm::World world({},arena), reference({},arena);
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    const auto tick=[&](bool fire) {
        const std::array<snowstorm::Vector2,2> aim{{{1,0},{}}};
        world.step({}, {fire,false}, {}, aim,{true,false});
        reference.step({}, {fire,false}, {}, aim,{true,false});
        feedback.observe(world);
        REQUIRE(world.players()[1].health==reference.players()[1].health);
        REQUIRE(world.players()[0].score==reference.players()[0].score);
        REQUIRE(world.tick()==reference.tick());
        REQUIRE(world.snowballs().size()==reference.snowballs().size());
    };
    bool sawFlash=false, sawScore=false;
    for (int i=0;i<60;++i)
    {
        tick(i%20==0);
        sawFlash=sawFlash || feedback.values()[1].flash>0;
        sawScore=sawScore || feedback.values()[0].scorePop>0;
    }
    REQUIRE(sawFlash);
    REQUIRE(sawScore);
    REQUIRE(world.players()[0].score==1);
    for (int i=0;i<100;++i) tick(false);
    REQUIRE(feedback.values()[0].recoil==0);
    REQUIRE(feedback.values()[1].flash==0);
    REQUIRE(feedback.values()[0].scorePop==0);
    feedback.observe(snowstorm::World{}); // Tick rewind/rematch resets tracks.
    REQUIRE(feedback.values()[0].scorePop==0);
}

TEST_CASE("Sliding shots trigger recoil while absorbed hits produce no damage flash", "[feedback][slide]")
{
    auto arena=snowstorm::defaultArena();
    arena.obstacles.clear();
    arena.props.clear();
    arena.spawns={{0,{4,4}},{1,{6,4}}};
    snowstorm::World world({},arena);
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    world.step({{{1,0},{}}}, {true,true}, {}, {{{1,0},{-1,0}}}, {true,true}, {true,false});
    feedback.observe(world);
    REQUIRE(feedback.values()[0].recoil==1);
    for (int i=0;i<5;++i) { world.step({}); feedback.observe(world); }
    REQUIRE(world.players()[0].health==3);
    REQUIRE(world.players()[1].health==2);
    REQUIRE(feedback.values()[0].flash==0);
    REQUIRE(feedback.values()[1].flash>0);
}
