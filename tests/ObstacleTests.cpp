#include "snowstorm/simulation/World.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cmath>

namespace
{
using snowstorm::World;
using snowstorm::Vector2;
void idle(World& world, int ticks)
{
    for (int i=0; i<ticks; ++i) world.step({});
}
// Travel only through known clear lanes; fail if a fixture route becomes blocked.
void moveTo(World& world, Vector2 target)
{
    for (int i=0; i<300; ++i)
    {
        const auto position = world.players()[0].position;
        const Vector2 delta{target.x-position.x, target.y-position.y};
        if (std::hypot(delta.x, delta.y) < 0.001F) return;
        constexpr float step = World::playerSpeed/snowstorm::ticksPerSecond;
        world.step({{{delta.x/step,delta.y/step},{}}});
    }
    FAIL("Obstacle fixture route was blocked");
}
void faceDown(World& world, bool fire = false)
{
    world.step({}, {fire,false}, {}, {{{0,1},{}}}, {true,false});
}
}

TEST_CASE("Holiday props block movement projectiles and building", "[obstacles]")
{
    World world;
    SECTION("Plain tree")
    {
        moveTo(world, {17,4});
        moveTo(world, {17,6});
        for (int i=0; i<30; ++i) world.step({{{0,1},{}}});
        REQUIRE(world.players()[0].position.y <= 8-World::propRadius-World::playerRadius);
        REQUIRE(world.players()[0].stunnedUntil == 0);
        REQUIRE(world.players()[0].health == 3);
        faceDown(world, true);
        REQUIRE(world.snowballs().empty());
        REQUIRE_FALSE(world.impacts().empty());
        REQUIRE(world.buildPlacement(0).status == snowstorm::BuildStatus::Blocked);
        world.step({}, {}, {true,false});
        REQUIRE(world.walls().empty());
        REQUIRE(world.players()[0].buildReady == 0);
    }
    SECTION("Bulbed tree projectile contact")
    {
        moveTo(world, {12,4});
        faceDown(world, true);
        idle(world, 5);
        REQUIRE_FALSE(world.obstacles()[4].bulbsIntact);
        REQUIRE(world.snowballs().empty());
        REQUIRE(world.players()[0].stunnedUntil > world.tick());
        REQUIRE(world.players()[0].duckUntil == world.players()[0].stunnedUntil);
        REQUIRE(world.players()[0].health == 3);
        for (int i=0; i<60; ++i) world.step({{{0,1},{}}});
        REQUIRE(world.players()[0].position.y <= 6-World::propRadius-World::playerRadius);
        REQUIRE(world.players()[0].stunnedUntil <= world.tick());
    }
}

TEST_CASE("Either player's snowballs refresh each tree's latest hit", "[obstacles]")
{
    auto arena=snowstorm::defaultArena();
    arena.spawns={{0,{8,12}},{1,{16,12}}};
    arena.props={{10,{12,12},snowstorm::ObstacleKind::Tree},
                 {11,{12,18},snowstorm::ObstacleKind::Tree}};
    arena.props[0].kind=GENERATE(snowstorm::ObstacleKind::Tree, snowstorm::ObstacleKind::BulbedTree);
    const auto shooter=GENERATE(std::size_t{0},std::size_t{1});
    World world({},arena);
    const auto fire=[&](std::size_t player) {
        std::array<bool,2> throws{};
        throws[player]=true;
        world.step({},throws,{},{{{1,0},{-1,0}}},{true,true});
        idle(world,10);
    };
    REQUIRE(world.obstacles()[0].snowShedAt == 0);
    fire(shooter);
    const auto firstHit=world.obstacles()[0].snowShedAt;
    REQUIRE(firstHit > 0);
    REQUIRE(world.snowballs().empty());
    REQUIRE(world.obstacles()[1].snowShedAt == 0);
    idle(world,World::bulbRechargeDuration);
    fire(1-shooter);
    REQUIRE(world.obstacles()[0].snowShedAt > firstHit);
    REQUIRE(world.obstacles()[1].snowShedAt == 0);
    world=World({},arena);
    REQUIRE(world.obstacles()[0].snowShedAt == 0);
    fire(1-shooter);
    REQUIRE(world.obstacles()[0].snowShedAt > 0);
}

TEST_CASE("Walking into a tree leaves its branch snow intact", "[obstacles]")
{
    World world;
    moveTo(world,{12,4});
    for (int i=0; i<30; ++i) world.step({{{0,1},{}}});
    REQUIRE_FALSE(world.obstacles()[4].bulbsIntact);
    REQUIRE(world.obstacles()[4].snowShedAt == 0);
}

TEST_CASE("Bumping bulbs stuns only the offender until the exact recovery tick", "[obstacles]")
{
    World world;
    moveTo(world, {12,4});
    for (int i=0; i<30 && world.players()[0].stunnedUntil == 0; ++i)
        world.step({{{0,1},{}}});
    REQUIRE_FALSE(world.obstacles()[4].bulbsIntact);
    const auto deadline = world.players()[0].stunnedUntil;
    REQUIRE(deadline == world.tick()+World::bulbStunDuration);
    const auto position = world.players()[0].position;
    const auto facing = world.players()[0].facing;
    const auto other = world.players()[1].position;
    while (world.tick()+1 < deadline)
    {
        world.step({{{-1,0},{1,0}}}, {true,false}, {true,false}, {{{1,0},{}}});
        REQUIRE(world.players()[0].position.x == position.x);
        REQUIRE(world.players()[0].position.y == position.y);
        REQUIRE(world.players()[0].facing.x == facing.x);
        REQUIRE(world.buildPlacement(0).status == snowstorm::BuildStatus::Stunned);
        REQUIRE(world.players()[0].lastBuildStatus == snowstorm::BuildStatus::Stunned);
        REQUIRE(world.players()[0].throwReady == 0);
        REQUIRE(world.players()[0].buildReady == 0);
        REQUIRE(world.walls().empty());
        REQUIRE(world.snowballs().empty());
    }
    REQUIRE(world.players()[1].position.x > other.x);
    REQUIRE(world.players()[0].health == 3);
    world.step({{{-1,0},{}}}, {true,false});
    REQUIRE(world.tick() == deadline);
    REQUIRE(world.players()[0].position.x < position.x);
    REQUIRE(world.players()[0].throwReady == world.tick()+World::throwCooldown);
    // Continued bumps against the broken tree never refresh the penalty.
    for (int i=0; i<60; ++i) world.step({{{0,1},{}}});
    REQUIRE(world.players()[0].stunnedUntil == deadline);
    world = World{};
    REQUIRE(world.obstacles()[4].bulbsIntact);
    REQUIRE(world.players()[0].stunnedUntil == 0);
}

TEST_CASE("Snowmen wind up retaliate and respect the exact cooldown", "[obstacles]")
{
    World world;
    moveTo(world, {6,4});
    faceDown(world, true);
    for (int i=0; i<30 && world.obstacles()[0].reactionAt == 0; ++i) world.step({});
    REQUIRE(world.obstacles()[0].reactionAt != 0);
    const auto launch = world.obstacles()[0].reactionAt;
    const auto ready = world.obstacles()[0].reactionReady;
    REQUIRE(launch == world.tick()+World::snowmanWindup);
    REQUIRE(ready == world.tick()+World::snowmanCooldown);
    while (world.tick()+1 < launch) world.step({});
    REQUIRE(world.snowballs().empty());
    world.step({});
    REQUIRE(world.snowballs().size() == 1);
    REQUIRE(world.snowballs()[0].owner == World::environmentOwner);
    REQUIRE(world.players()[0].health == 3);
    idle(world, 15);
    REQUIRE(world.players()[0].health == 2);
    REQUIRE(world.players()[0].score == 0);
    REQUIRE(world.players()[1].score == 0);
    // Move into the snowman and keep bumping through the cooldown deadline.
    moveTo(world, {6,6});
    while (world.tick()+1 < ready) world.step({{{0,1},{}}});
    REQUIRE(world.obstacles()[0].reactionAt == 0);
    REQUIRE(world.obstacles()[0].reactionReady == ready);
    world.step({{{0,1},{}}});
    REQUIRE(world.obstacles()[0].reactionAt == ready+World::snowmanWindup);
    REQUIRE(world.obstacles()[0].reactionReady == ready+World::snowmanCooldown);
}

TEST_CASE("Environmental snowballs eliminate without awarding points", "[obstacles][combat]")
{
    snowstorm::MatchRules rules;
    SECTION("Points mode respawns the victim") {}
    SECTION("Last Snowman Standing charges one life without crediting a knockout")
    {
        rules.mode=snowstorm::MatchMode::LastSnowmanStanding;
    }
    World world(rules);
    moveTo(world, {6,4});
    for (int hit=0; hit<3; ++hit)
    {
        faceDown(world, true);
        for (int i=0; i<100 && world.players()[0].health == 3-hit; ++i) world.step({});
        REQUIRE(world.players()[0].health == 2-hit);
        REQUIRE(world.players()[0].score == 0);
        REQUIRE(world.players()[1].score == 0);
        if (hit < 2)
            while (world.tick() < world.obstacles()[0].reactionReady) world.step({});
    }
    if (rules.mode==snowstorm::MatchMode::LastSnowmanStanding)
    {
        REQUIRE(world.result()==snowstorm::MatchResult::Playing);
        REQUIRE(world.players()[0].lives==2);
        REQUIRE(world.stats().players[1].knockouts==0);
    }
    REQUIRE(world.players()[0].respawnAt == world.tick()+World::respawnDelay);
    const auto deadline = world.players()[0].respawnAt;
    while (world.tick() < deadline) world.step({});
    REQUIRE(world.players()[0].health == 3);
    REQUIRE(world.players()[0].protectedUntil == deadline+World::protectionDuration);
}

TEST_CASE("Two-player survival timeout breaks equal lives with knockout credit", "[obstacles][survival]")
{
    auto arena=snowstorm::defaultArena();
    arena.spawns={{0,{6,4}},{1,{10,4}}};
    arena.props.resize(1);
    snowstorm::MatchRules rules;
    rules.mode=snowstorm::MatchMode::LastSnowmanStanding;
    rules.duration=600;
    World world(rules,arena);
    for (int hit=0;hit<3;++hit)
    {
        faceDown(world,true);
        const auto limit=world.tick()+100;
        while (world.tick()<limit && world.players()[0].health==3-hit) world.step({});
        REQUIRE(world.players()[0].health==2-hit);
        if (hit<2)
            while (world.tick()<world.obstacles()[0].reactionReady) world.step({});
    }
    const auto respawnAt=world.players()[0].respawnAt;
    while (world.tick()<respawnAt) world.step({});
    REQUIRE(world.players()[0].health==3);
    for (int shot=0;shot<3;++shot)
    {
        world.step({}, {true,false}, {}, {{{1,0},{}}}, {true,false});
        idle(world,World::throwCooldown);
    }
    REQUIRE(world.players()[0].lives==2);
    REQUIRE(world.players()[1].lives==2);
    REQUIRE(world.stats().players[0].knockouts==1);
    REQUIRE(world.stats().players[1].knockouts==0);
    while (world.result()==snowstorm::MatchResult::Playing) world.step({});
    CHECK(world.endReason()==snowstorm::MatchEnd::TimeLimit);
    CHECK(world.result()==snowstorm::MatchResult::Player1);
}

TEST_CASE("Obstacle reactions replay identically and results freeze hazard timers", "[obstacles][match]")
{
    World first;
    World second;
    for (auto* world : {&first, &second})
    {
        moveTo(*world, {12,4});
        for (int i=0; i<40; ++i) world->step({{{0,1},{}}});
        moveTo(*world, {6,world->players()[0].position.y});
        faceDown(*world, true);
        idle(*world, 40);
    }
    REQUIRE(first.tick() == second.tick());
    REQUIRE(first.players()[0].position.x == second.players()[0].position.x);
    REQUIRE(first.players()[0].health == second.players()[0].health);
    REQUIRE(first.players()[0].stunnedUntil == second.players()[0].stunnedUntil);
    REQUIRE(first.obstacles()[0].reactionReady == second.obstacles()[0].reactionReady);
    REQUIRE(first.obstacles()[4].bulbsIntact == second.obstacles()[4].bulbsIntact);
    World ended({10,first.tick()});
    moveTo(ended, {6,4});
    faceDown(ended, true);
    while (ended.result() == snowstorm::MatchResult::Playing) ended.step({});
    const auto tick = ended.tick();
    const auto ready = ended.obstacles()[0].reactionReady;
    ended.step({{{0,1},{}}}, {true,false});
    REQUIRE(ended.tick() == tick);
    REQUIRE(ended.obstacles()[0].reactionReady == ready);
    ended = World{};
    REQUIRE(ended.obstacles()[0].reactionReady == 0);
    REQUIRE(ended.obstacles()[0].reactionAt == 0);
}

TEST_CASE("Shot bulb penalty ducks opponent shots while bump penalty stays vulnerable", "[obstacles][combat]")
{
    auto arena=snowstorm::defaultArena();
    arena.spawns={{0,{12,4}},{1,{9,4}}};
    World world({},arena);
    bool bump=false;
    SECTION("Shooting ducks incoming snowballs") { bump=false; }
    SECTION("Bumping leaves the player vulnerable") { bump=true; }
    if (bump)
    {
        while (world.players()[0].stunnedUntil==0) world.step({{{0,1},{0,1}}});
    }
    else
    {
        faceDown(world,true);
        while (world.players()[0].stunnedUntil==0) world.step({});
    }
    const auto deadline=world.players()[0].stunnedUntil;
    REQUIRE(deadline==world.tick()+World::bulbStunDuration);
    REQUIRE(world.players()[0].duckUntil==(bump ? 0 : deadline));
    const auto position=world.players()[0].position;
    const auto throwReady=world.players()[0].throwReady;
    const auto delta=Vector2{position.x-world.players()[1].position.x,position.y-world.players()[1].position.y};
    world.step({}, {false,true}, {}, {{{},delta}}, {false,true});
    for (int i=0;i<9;++i)
        world.step({{{-1,0},{}}},{true,false},{true,false},{},{},{true,false});
    REQUIRE(world.players()[0].position.x==position.x);
    REQUIRE(world.players()[0].throwReady==throwReady);
    REQUIRE(world.players()[0].slideShotsRemaining==0);
    REQUIRE(world.players()[0].health==(bump ? 2 : 3));
    if (!bump)
    {
        REQUIRE(world.snowballs().size()==1);
        REQUIRE(world.snowballs()[0].position.x>position.x); // It misses, not absorbs.
    }
    while (world.tick()+1<deadline) world.step({});
    world.step({{{-1,0},{}}},{true,false});
    REQUIRE(world.players()[0].position.x<position.x);
    REQUIRE(world.players()[0].throwReady==world.tick()+World::throwCooldown);
}

TEST_CASE("Shot crouch immunity ends exactly at recovery", "[obstacles][combat]")
{
    auto arena=snowstorm::defaultArena();
    arena.spawns={{0,{12,4}},{1,{9,4}}};
    World world({},arena);
    faceDown(world,true);
    while (world.players()[0].duckUntil==0) world.step({});
    const auto deadline=world.players()[0].duckUntil;
    snowstorm::Tick fireAt=deadline-6;
    int health=2;
    SECTION("Contact before recovery misses") { fireAt=deadline-7; health=3; }
    SECTION("Contact on recovery hits") {}
    while (world.tick()+1<fireAt) world.step({});
    world.step({}, {false,true}, {}, {{{},{1,0}}}, {false,true});
    while (world.tick()<fireAt+6) world.step({});
    REQUIRE(world.players()[0].health==health);
}

TEST_CASE("Bulbs recharge on their deadline and can penalize a player again", "[obstacles]")
{
    auto arena=snowstorm::defaultArena();
    arena.spawns={{0,{12,4}},{1,{20,20}}};
    World world({},arena);
    faceDown(world,true);
    while(world.obstacles()[4].bulbsIntact) world.step({});
    const auto ready=world.obstacles()[4].bulbsReady;
    REQUIRE(ready==world.tick()+World::bulbRechargeDuration);
    idle(world,30);
    faceDown(world,true); // A broken tree does not extend its recharge timer.
    idle(world,6);
    REQUIRE(world.obstacles()[4].bulbsReady==ready);
    while(world.tick()+1<ready) world.step({});
    REQUIRE_FALSE(world.obstacles()[4].bulbsIntact);
    world.step({});
    REQUIRE(world.obstacles()[4].bulbsIntact);
    faceDown(world,true);
    while(world.obstacles()[4].bulbsIntact) world.step({});
    REQUIRE(world.players()[0].duckUntil==world.tick()+World::bulbStunDuration);
    REQUIRE(world.obstacles()[4].bulbsReady==world.tick()+World::bulbRechargeDuration);
    world=World({},arena);
    REQUIRE(world.obstacles()[4].bulbsIntact);
    REQUIRE(world.obstacles()[4].bulbsReady==0);
}
