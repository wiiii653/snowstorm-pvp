#include "snowstorm/simulation/World.hpp"

#include <catch2/catch_test_macros.hpp>

namespace
{
using snowstorm::World;
using snowstorm::BuildStatus;
void idle(World& world, int ticks)
{
    for(int i=0;i<ticks;++i) world.step({});
}
void faceRight(World& world)
{
    world.step({{{1,0},{}}});
}
void build(World& world)
{
    world.step({}, {}, {true,false});
}
}

TEST_CASE("Valid cover is grid snapped and invalid requests consume no cooldown", "[walls]")
{
    World world;
    build(world); // Initial diagonal placement overlaps its builder.
    REQUIRE(world.walls().empty());
    REQUIRE(world.players()[0].lastBuildStatus == BuildStatus::Blocked);
    REQUIRE(world.players()[0].buildReady == 0);
    faceRight(world);
    REQUIRE(world.buildPlacement(0).status == BuildStatus::Ready);
    build(world);
    REQUIRE(world.walls().size() == 1);
    const auto& wall = world.walls()[0];
    REQUIRE(wall.center.x == 5.5F);
    REQUIRE(wall.center.y == 4.5F);
    REQUIRE(wall.owner == 0);
    REQUIRE(wall.health == 3);
    REQUIRE(wall.expiresAt == world.tick()+World::wallLifetime);
    REQUIRE(world.players()[0].buildReady == world.tick()+World::buildCooldown);
}

TEST_CASE("Cover rejects arena boundaries static cover and spawn footprints", "[walls]")
{
    World world;
    SECTION("Outside the arena")
    {
        for(int i=0;i<30;++i) world.step({{{-1,0},{}}});
    }
    SECTION("Central cover")
    {
        auto arena = snowstorm::defaultArena();
        arena.obstacles = {{1,{10,10},{14,14}}};
        world = World({},arena);
        for(int i=0;i<41;++i) world.step({{{1,0},{}}});
        for(int i=0;i<46;++i) world.step({{{0,1},{}}});
        faceRight(world);
    }
    SECTION("Reserved spawn footprint")
    {
        for(int i=0;i<10;++i) world.step({{{0,1},{}}});
        world.step({{{0,-1},{}}});
    }
    REQUIRE(world.buildPlacement(0).status == BuildStatus::Blocked);
    build(world);
    REQUIRE(world.walls().empty());
    REQUIRE(world.players()[0].buildReady == 0);
}

TEST_CASE("Cover cannot overlap either player or existing cover", "[walls]")
{
    World world;
    SECTION("Opponent overlap")
    {
        for(int i=0;i<120;++i) world.step({{{},{0,-1}}});
        for(int i=0;i<105;++i) world.step({{{},{-1,0}}});
        faceRight(world);
        build(world);
        REQUIRE(world.walls().empty());
        REQUIRE(world.players()[0].lastBuildStatus == BuildStatus::Blocked);
    }
    SECTION("Existing cover after cooldown")
    {
        faceRight(world); build(world);
        const auto deadline=world.players()[0].buildReady;
        while(world.tick()<deadline) world.step({});
        REQUIRE(world.buildPlacement(0).status == BuildStatus::Blocked);
        build(world);
        REQUIRE(world.walls().size() == 1);
        REQUIRE(world.players()[0].buildReady == deadline);
    }
}

TEST_CASE("Build cooldown accepts at its boundary and active cover stays bounded", "[walls]")
{
    World world;
    faceRight(world); build(world);
    const auto deadline=world.players()[0].buildReady;
    for(int i=0;i<15;++i) world.step({{{0,1},{}}});
    faceRight(world);
    while(world.tick()+2<deadline) world.step({});
    build(world); // One tick early.
    REQUIRE(world.walls().size() == 1);
    REQUIRE(world.players()[0].lastBuildStatus == BuildStatus::Cooldown);
    build(world); // Deadline.
    REQUIRE(world.walls().size() == 2);
    REQUIRE(world.walls()[0].id < world.walls()[1].id);
    build(world);
    REQUIRE(world.walls().size() == 2);
    for(int i=0;i<600;++i)
    {
        world.step({}, {}, {true,true});
        for(std::size_t player=0;player<2;++player)
        {
            std::size_t count=0;
            for(const auto& wall:world.walls()) if(wall.owner==player) ++count;
            REQUIRE(count<=World::maxWallsPerPlayer);
        }
    }
}

TEST_CASE("Walls stop players until the exact expiry tick", "[walls]")
{
    World world;
    faceRight(world); build(world);
    const auto expiry=world.walls()[0].expiresAt;
    while(world.tick()+1<expiry) world.step({{{1,0},{}}});
    REQUIRE(world.walls().size() == 1);
    REQUIRE(world.players()[0].position.x+World::playerRadius<=5.0F);
    const float stopped=world.players()[0].position.x;
    world.step({{{1,0},{}}});
    REQUIRE(world.walls().empty());
    REQUIRE(world.players()[0].position.x>stopped);
}

TEST_CASE("Three hits destroy cover before later snowballs can damage its defender", "[walls][combat]")
{
    World world;
    for(int i=0;i<120;++i) world.step({{{},{0,-1}}});
    for(int i=0;i<90;++i) world.step({{{},{-1,0}}});
    faceRight(world); build(world);
    REQUIRE(world.walls().size() == 1);
    for(int shot=0;shot<3;++shot)
    {
        world.step({}, {true,false});
        idle(world,14);
        if(shot<2)
        {
            REQUIRE(world.walls().size() == 1);
            REQUIRE(world.walls()[0].health == 2-shot);
        }
        REQUIRE(world.players()[1].health == 3);
    }
    REQUIRE(world.walls().empty());
    REQUIRE(world.players()[0].score == 0);
    world.step({}, {true,false});
    idle(world,14);
    REQUIRE(world.players()[1].health == 2);
}

TEST_CASE("Rematch clears walls and match results reject building", "[walls][match]")
{
    World world({10,3});
    faceRight(world); build(world);
    REQUIRE(world.walls().size() == 1);
    world.step({});
    REQUIRE(world.result() == snowstorm::MatchResult::Draw);
    REQUIRE(world.buildPlacement(0).status == BuildStatus::Finished);
    const auto count=world.walls().size();
    build(world);
    REQUIRE(world.walls().size() == count);
    world=World{};
    REQUIRE(world.walls().empty());
    REQUIRE(world.players()[0].buildReady == 0);
}

TEST_CASE("Simultaneous placement conflicts resolve in player order", "[walls]")
{
    World world;
    for(int i=0;i<120;++i) world.step({{{},{0,-1}}});
    for(int i=0;i<99;++i) world.step({{{},{-1,0}}});
    faceRight(world);
    REQUIRE(world.buildPlacement(0).status == BuildStatus::Ready);
    REQUIRE(world.buildPlacement(1).status == BuildStatus::Ready);
    REQUIRE(world.buildPlacement(0).center.x == world.buildPlacement(1).center.x);
    world.step({}, {}, {true,true});
    REQUIRE(world.walls().size() == 1);
    REQUIRE(world.walls()[0].owner == 0);
    REQUIRE(world.players()[1].lastBuildStatus == BuildStatus::Blocked);
    REQUIRE(world.players()[1].buildReady == 0);
}

TEST_CASE("Both players can maintain three walls and a fourth is rejected", "[walls]")
{
    auto arena=snowstorm::defaultArena();
    arena.props.clear();
    World world({},arena);
    world.step({{{1,0},{1,0}}});
    for (int placed=0;placed<4;++placed)
    {
        if (placed>0)
        {
            for (int i=0;i<15;++i) world.step({{{0,1},{0,-1}}});
            while (world.tick()+1<world.players()[0].buildReady) world.step({});
        }
        world.step({}, {}, {true,true}, {{{1,0},{1,0}}}, {true,true});
        for (std::size_t owner=0;owner<2;++owner)
        {
            std::size_t count=0;
            for (const auto& wall:world.walls()) if(wall.owner==owner) ++count;
            REQUIRE(count==static_cast<std::size_t>(placed<3 ? placed+1 : 3));
            REQUIRE(world.players()[owner].lastBuildStatus==
                    (placed<3 ? BuildStatus::Ready : BuildStatus::Limit));
        }
    }
    const auto expiry=world.walls().front().expiresAt;
    while (world.tick()+1<expiry) world.step({});
    world.step({}, {}, {true,true}, {{{1,0},{1,0}}}, {true,true});
    REQUIRE(world.walls().size()==6); // Expiry immediately frees a slot for each player.
    REQUIRE(world.players()[0].lastBuildStatus==BuildStatus::Ready);
    REQUIRE(world.players()[1].lastBuildStatus==BuildStatus::Ready);
}
