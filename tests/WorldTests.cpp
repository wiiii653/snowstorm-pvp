#include "snowstorm/simulation/World.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Two local players move independently at fixed speed", "[world]")
{
    snowstorm::World world;
    for (int i = 0; i < 30; ++i)
    {
        world.step({{{1.0F, 0.0F}, {0.0F, -1.0F}}});
    }
    REQUIRE(world.tick() == 30);
    REQUIRE(world.players()[0].position.x == Catch::Approx(8.0F));
    REQUIRE(world.players()[0].position.y == 4.0F);
    REQUIRE(world.players()[1].position.x == 20.0F);
    REQUIRE(world.players()[1].position.y == Catch::Approx(16.0F));
}

TEST_CASE("Arena bounds and the central obstacle block movement", "[world]")
{
    auto arena = snowstorm::defaultArena();
    arena.obstacles = {{1,{10,10},{14,14}}}; // Explicit custom-cover fixture.
    snowstorm::World world({},arena);
    for (int i = 0; i < 1000; ++i)
    {
        world.step({{{-1.0F, 0.0F}, {-1.0F, -1.0F}}});
    }
    REQUIRE(world.players()[0].position.x >= snowstorm::World::playerRadius);
    const auto p = world.players()[1].position;
    REQUIRE(p.x >= 14.0F);
    REQUIRE(p.y >= 14.0F);
}

TEST_CASE("Stationary players retain facing and identical inputs replay exactly", "[world]")
{
    snowstorm::World first;
    snowstorm::World second;
    const auto initial = first.players()[0].facing;
    first.step({});
    REQUIRE(first.players()[0].facing.x == initial.x);
    REQUIRE(first.players()[0].facing.y == initial.y);
    second.step({});
    for (int i = 0; i < 300; ++i)
    {
        const std::array<snowstorm::Vector2, 2> input{{{1.0F, -1.0F}, {-1.0F, 0.0F}}};
        first.step(input);
        second.step(input);
    }
    for (std::size_t i = 0; i < 2; ++i)
    {
        REQUIRE(first.players()[i].position.x == second.players()[i].position.x);
        REQUIRE(first.players()[i].position.y == second.players()[i].position.y);
    }
}

TEST_CASE("Default arena center allows movement shots and temporary building", "[world][maps]")
{
    snowstorm::World world;
    REQUIRE(world.arena().obstacles.empty());
    REQUIRE(world.obstacles().size() == 6);
    world.step({}, {true,false});
    for (int i=0; i<29; ++i) world.step({});
    REQUIRE(world.snowballs().size() == 1);
    REQUIRE(world.snowballs()[0].position.x > 10);
    REQUIRE(world.snowballs()[0].position.y > 10);
    REQUIRE(world.snowballs()[0].position.x < 14);
    REQUIRE(world.snowballs()[0].position.y < 14);
    for (int i=0; i<85; ++i) world.step({{{1,1},{}}});
    REQUIRE(world.players()[0].position.x > 10);
    REQUIRE(world.players()[0].position.y > 10);
    REQUIRE(world.players()[0].position.x < 14);
    REQUIRE(world.players()[0].position.y < 14);
    world.step({}, {}, {true,false}, {{{1,0},{}}}, {true,false});
    REQUIRE(world.walls().size() == 1);
    REQUIRE(world.walls()[0].center.x == 13.5F);
    REQUIRE(world.walls()[0].center.y == 12.5F);
}
