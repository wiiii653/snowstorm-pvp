#include "snowstorm/simulation/World.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

namespace
{
using snowstorm::World;
void slide(World& world, snowstorm::Vector2 movement = {})
{
    world.step({{movement,{}}}, {}, {}, {}, {}, {true,false});
}
void align(World& world)
{
    for (int i=0; i<120; ++i) world.step({{{},{0,-1}}});
    for (int i=0; i<105; ++i) world.step({{{},{-1,0}}});
    world.step({{{1,0},{}}});
}
}

TEST_CASE("Slides lock direction run at fixed speed and obey exact duration and cooldown", "[slide]")
{
    World world;
    slide(world, {0.1F,0});
    const auto until = world.players()[0].slideUntil;
    const auto ready = world.players()[0].slideReady;
    REQUIRE(until == world.tick()+World::slideDuration);
    REQUIRE(ready == world.tick()+World::slideCooldown);
    REQUIRE(world.players()[0].position.x == Catch::Approx(4+World::slideSpeed/snowstorm::ticksPerSecond));
    while (world.tick()+1 < until) slide(world, {-1,0});
    REQUIRE(world.players()[0].position.x == Catch::Approx(4+World::slideSpeed*World::slideDuration/snowstorm::ticksPerSecond));
    const float x = world.players()[0].position.x;
    slide(world, {-1,0});
    REQUIRE(world.tick() == until);
    REQUIRE(world.players()[0].position.x == Catch::Approx(x-World::playerSpeed/snowstorm::ticksPerSecond));
    REQUIRE(world.players()[0].slideReady == ready);
    while (world.tick()+1 < ready) slide(world);
    REQUIRE(world.players()[0].slideReady == ready);
    slide(world, {0,1});
    REQUIRE(world.tick() == ready);
    REQUIRE(world.players()[0].slideUntil == ready+World::slideDuration);
    REQUIRE(world.players()[0].slideReady == ready+World::slideCooldown);
}

TEST_CASE("Sliding players absorb opponent hits and can shoot back independently", "[slide][combat]")
{
    World world;
    align(world);
    // Both fire toward each other while P1 slides toward P2 in the same lane.
    world.step({{{1,0},{}}}, {true,true}, {}, {{{1,0},{-1,0}}}, {true,true}, {true,false});
    for (int i=0; i<5; ++i) world.step({});
    REQUIRE(world.tick() < world.players()[0].slideUntil);
    REQUIRE(world.players()[0].health == 3);
    REQUIRE(world.players()[1].health == 2);
    REQUIRE(world.snowballs().empty());
    REQUIRE(world.players()[0].throwReady > world.tick());
    // Aim changes do not turn the ongoing slide.
    const auto x = world.players()[0].position.x;
    world.step({}, {}, {}, {{{0,-1},{}}}, {true,false});
    REQUIRE(world.players()[0].position.x > x);
    REQUIRE(world.players()[0].facing.y == -1);
    REQUIRE(world.players()[0].slideDirection.x == 1);
}

TEST_CASE("Opponent immunity ends exactly at the slide deadline", "[slide][combat]")
{
    World world;
    // P1 slides into the right boundary, allowing precisely timed stationary hits.
    for (int i=0; i<147; ++i)
        world.step({{{1,0}, i<120 ? snowstorm::Vector2{0,-1} : snowstorm::Vector2{}}});
    REQUIRE(world.players()[0].position.x == Catch::Approx(23.6F));
    slide(world, {1,0});
    const auto until = world.players()[0].slideUntil;
    snowstorm::Tick fireAt = 0;
    int expectedHealth = 0;
    SECTION("Contact one tick before recovery is absorbed") { fireAt=until-8; expectedHealth=3; }
    SECTION("Contact on recovery tick damages") { fireAt=until-7; expectedHealth=2; }
    while (world.tick()+1 < fireAt) world.step({});
    world.step({}, {false,true}, {}, {{{},{1,0}}}, {false,true});
    while (world.tick() < until) world.step({});
    REQUIRE(world.snowballs().empty());
    REQUIRE_FALSE(world.impacts().empty());
    REQUIRE(world.players()[0].health == expectedHealth);
}

TEST_CASE("Stationary slides use facing and both local players can slide", "[slide]")
{
    World world;
    world.step({}, {}, {}, {{{0,1},{0,-1}}}, {true,true}, {true,true});
    REQUIRE(world.players()[0].position.x == 4);
    REQUIRE(world.players()[0].position.y > 4);
    REQUIRE(world.players()[1].position.x == 20);
    REQUIRE(world.players()[1].position.y < 20);
    REQUIRE(world.players()[0].slideDirection.y == 1);
    REQUIRE(world.players()[1].slideDirection.y == -1);
}

TEST_CASE("Slides respect cover and bulb stuns cancel them without refunding cooldown", "[slide][obstacles]")
{
    World world;
    SECTION("Built cover")
    {
        world.step({{{1,0},{}}}, {}, {true,false});
        REQUIRE(world.walls().size() == 1);
        slide(world, {1,0});
        for (int i=0; i<20; ++i) world.step({});
        REQUIRE(world.players()[0].position.x+World::playerRadius <= 5);
        REQUIRE(world.walls().size() == 1);
    }
    SECTION("Plain tree")
    {
        for (int i=0; i<97; ++i) world.step({{{1,0},{}}});
        for (int i=0; i<17; ++i) world.step({{{0,1},{}}});
        slide(world, {0,1});
        for (int i=0; i<20; ++i) world.step({});
        REQUIRE(world.players()[0].position.y+World::playerRadius <= 8-World::propRadius);
        REQUIRE(world.players()[0].stunnedUntil == 0);
    }
    SECTION("Bulbed tree")
    {
        for (int i=0; i<60; ++i) world.step({{{1,0},{}}});
        slide(world, {0,1});
        const auto ready = world.players()[0].slideReady;
        for (snowstorm::Tick i=0; i<World::slideDuration && world.players()[0].stunnedUntil == 0; ++i) world.step({});
        REQUIRE_FALSE(world.obstacles()[4].bulbsIntact);
        REQUIRE(world.players()[0].stunnedUntil > world.tick());
        REQUIRE(world.players()[0].slideUntil == world.tick());
        REQUIRE(world.players()[0].slideShotsRemaining == 0);
        slide(world);
        REQUIRE(world.players()[0].slideReady == ready);
    }
}

TEST_CASE("Snowman shots still damage sliding players", "[slide][obstacles]")
{
    World world;
    for (int i=0; i<15; ++i) world.step({{{1,0},{}}});
    world.step({}, {true,false}, {}, {{{0,1},{}}}, {true,false});
    for (int i=0; i<30 && world.obstacles()[0].reactionAt == 0; ++i) world.step({});
    REQUIRE(world.obstacles()[0].reactionAt > 0);
    const auto launch = world.obstacles()[0].reactionAt;
    while (world.tick()+1 < launch) world.step({});
    // Slide toward the returning environmental snowball rather than out of its lane.
    slide(world, {0,1});
    for (snowstorm::Tick i=0; i<World::slideDuration-1 && world.players()[0].health == 3; ++i) world.step({});
    REQUIRE(world.tick() < world.players()[0].slideUntil);
    REQUIRE(world.players()[0].health == 2);
}

TEST_CASE("Dead players and results reject slides and rematch resets slide state", "[slide][match]")
{
    World world;
    align(world);
    for (int shot=0; shot<3; ++shot)
    {
        world.step({}, {false,true});
        for (int i=0; i<19; ++i) world.step({});
    }
    REQUIRE(world.players()[0].health == 0);
    const auto position = world.players()[0].position;
    slide(world, {1,0});
    REQUIRE(world.players()[0].slideReady == 0);
    REQUIRE(world.players()[0].position.x == position.x);
    world = World({10,2});
    slide(world, {1,0});
    world.step({});
    const auto until = world.players()[0].slideUntil;
    const auto tick = world.tick();
    slide(world);
    REQUIRE(world.tick() == tick);
    REQUIRE(world.players()[0].slideUntil == until);
    world = World{};
    REQUIRE(world.players()[0].slideUntil == 0);
    REQUIRE(world.players()[0].slideReady == 0);
}

TEST_CASE("Slow-motion slides retain range while the opponent and shots run at normal speed", "[slide][combat]")
{
    auto arena=snowstorm::defaultArena();
    arena.props.clear();
    arena.obstacles.clear();
    World world({},arena);
    REQUIRE(World::slideSpeed < World::playerSpeed);
    REQUIRE(World::slideDuration == 36);
    snowstorm::Vector2 firstShotPosition{};
    for (snowstorm::Tick tick=0;tick<World::slideDuration;++tick)
    {
        world.step({{{1,0},{-1,0}}}, {tick%World::throwCooldown==0,false}, {},
                   {{{0,1},{}}}, {true,false}, {tick==0,false});
        REQUIRE(world.players()[0].slideUntil > world.tick());
        REQUIRE(world.tick()==tick+1);
        if (tick==0) firstShotPosition=world.snowballs().front().position;
        if (tick==1)
        {
            REQUIRE(world.snowballs().size()==1);
            // Projectile advances normally on each tick, even while its owner slides.
            const auto first=world.snowballs()[0].position;
            REQUIRE(world.snowballs()[0].velocity.y==World::snowballSpeed);
            REQUIRE(first.y-firstShotPosition.y==Catch::Approx(World::snowballSpeed/snowstorm::ticksPerSecond));
        }
    }
    REQUIRE(world.players()[0].position.x==Catch::Approx(7.2F));
    REQUIRE(world.players()[1].position.x==Catch::Approx(15.2F));
    REQUIRE(world.snowballs().size()==3); // Multiple normal-cooldown shots during the dodge.
    REQUIRE(world.players()[0].throwReady==31+World::throwCooldown);
    world.step({});
    REQUIRE(world.tick()==world.players()[0].slideUntil);
    REQUIRE(world.players()[0].position.x==Catch::Approx(7.2F));
}

TEST_CASE("Each slide grants three pressed shots bypassing cooldown then resumes normal firing", "[slide][combat]")
{
    auto arena=snowstorm::defaultArena();
    arena.props.clear();
    arena.obstacles.clear();
    World world({},arena);
    // Establish a normal cooldown before starting the slide.
    world.step({}, {true,true}, {}, {{{0,1},{0,-1}}}, {true,true});
    for (unsigned shot=0;shot<3;++shot)
    {
        world.step({}, {true,true}, {}, {}, {true,true}, {shot==0,shot==0});
        for (const auto& player:world.players())
            REQUIRE(player.slideShotsRemaining==2-shot);
        REQUIRE(world.snowballs().size()==(shot+2)*2);
    }
    const auto ready=world.players()[0].throwReady;
    world.step({}, {true,true});
    REQUIRE(world.snowballs().size()==8); // Fourth rapid press is rejected.
    REQUIRE(world.players()[0].throwReady==ready);
    while (world.tick()+1<ready) world.step({});
    world.step({}, {true,true});
    REQUIRE(world.snowballs().size()==10);
    REQUIRE(world.players()[0].slideShotsRemaining==0);
    REQUIRE(world.players()[1].slideShotsRemaining==0);
}

TEST_CASE("Unused rapid shots expire and only a new accepted slide refills them", "[slide][combat]")
{
    World world;
    slide(world,{1,0});
    REQUIRE(world.players()[0].slideShotsRemaining==3);
    world.step({}, {true,false});
    REQUIRE(world.players()[0].slideShotsRemaining==2);
    slide(world); // Rejected reactivation must not refill.
    REQUIRE(world.players()[0].slideShotsRemaining==2);
    const auto until=world.players()[0].slideUntil;
    while (world.tick()+1<until) world.step({});
    world.step({}, {true,false});
    REQUIRE(world.players()[0].slideShotsRemaining==0);
    const auto ready=world.players()[0].throwReady;
    world.step({}, {true,false});
    REQUIRE(world.players()[0].throwReady==ready);
    while (world.tick()+1<world.players()[0].slideReady) world.step({});
    slide(world,{1,0});
    REQUIRE(world.players()[0].slideShotsRemaining==3);
    world=World{};
    REQUIRE(world.players()[0].slideShotsRemaining==0);
}

TEST_CASE("Tactical slides grant one rapid shot and recover exactly after five seconds", "[slide][tactical]")
{
    auto arena=snowstorm::defaultArena();
    arena.props.clear();
    arena.obstacles.clear();
    snowstorm::MatchRules rules;
    rules.slideBalance=snowstorm::SlideBalance::Tactical;
    World world(rules,arena);
    world.step({}, {true,true});
    world.step({}, {true,true}, {}, {}, {}, {true,true});
    const auto ready=world.players()[0].slideReady;
    REQUIRE(ready==world.tick()+150);
    for (const auto& p:world.players()) REQUIRE(p.slideShotsRemaining==0);
    const auto throwReady=world.players()[0].throwReady;
    world.step({}, {true,true});
    REQUIRE(world.players()[0].throwReady==throwReady);
    while (world.tick()+1<ready)
    {
        world.step({}, {}, {}, {}, {}, {true,true});
        REQUIRE(world.players()[0].slideReady==ready);
    }
    world.step({}, {}, {}, {}, {}, {true,true});
    REQUIRE(world.tick()==ready);
    for (const auto& p:world.players())
    {
        REQUIRE(p.slideReady==ready+150);
        REQUIRE(p.slideUntil==ready+World::slideDuration);
        REQUIRE(p.slideShotsRemaining==1);
    }
    REQUIRE_THROWS(World(snowstorm::MatchRules{10,9000,static_cast<snowstorm::SlideBalance>(99)}));
}
