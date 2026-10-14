#include "snowstorm/simulation/World.hpp"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <limits>

TEST_CASE("Radial deadzone removes drift and preserves proportional speed", "[analog]")
{
    using snowstorm::radialDeadzone;
    REQUIRE(radialDeadzone({0.1F,0.1F},0.18F).x == 0);
    REQUIRE(radialDeadzone({0.18F,0},0.18F).x == 0);
    const auto half=radialDeadzone({0.59F,0},0.18F);
    REQUIRE(half.x == Catch::Approx(0.5F));
    REQUIRE(half.y == 0);
    const auto diagonal=radialDeadzone({1,1},0.18F);
    REQUIRE(std::hypot(diagonal.x,diagonal.y) == Catch::Approx(1));
    REQUIRE(diagonal.x == diagonal.y);
    const auto angled=radialDeadzone({0.5F,-0.3F},0.18F);
    REQUIRE(angled.y/angled.x == Catch::Approx(-0.6F));
    REQUIRE(radialDeadzone({std::numeric_limits<float>::infinity(),0},0.18F).x == 0);
    REQUIRE(radialDeadzone({1,0},1).x == 0);
    REQUIRE(radialDeadzone({1,0},-1).x == 0);
}

TEST_CASE("Partial stick deflection produces proportional world movement", "[analog]")
{
    snowstorm::World world;
    for(int i=0;i<30;++i) world.step({{{0.25F,0},{0,0.75F}}});
    REQUIRE(world.players()[0].position.x == Catch::Approx(5));
    REQUIRE(world.players()[1].position.y == Catch::Approx(23));
}

TEST_CASE("Twin sticks allow movement opposite a continuously angled shot", "[analog][combat]")
{
    snowstorm::World world;
    world.step({{{-0.5F,0},{}}}, {true,false}, {}, {{{0.7F,0.31F},{}}}, {true,false});
    REQUIRE(world.players()[0].position.x < 4);
    REQUIRE(world.snowballs().size() == 1);
    const auto& ball=world.snowballs()[0];
    REQUIRE(ball.velocity.y/ball.velocity.x == Catch::Approx(0.31F/0.7F));
    REQUIRE(std::hypot(ball.velocity.x,ball.velocity.y) == Catch::Approx(snowstorm::World::snowballSpeed));
    const auto facing=world.players()[0].facing;
    world.step({{{0,-1},{}}}, {}, {}, {}, {true,false});
    REQUIRE(world.players()[0].facing.x == facing.x);
    REQUIRE(world.players()[0].facing.y == facing.y);
    // Reverting to keyboard movement restores movement-directed aiming.
    world.step({{{0,-1},{}}});
    REQUIRE(world.players()[0].facing.x == 0);
    REQUIRE(world.players()[0].facing.y == -1);
}

TEST_CASE("Independent aim controls cover placement while moving sideways", "[analog][walls]")
{
    snowstorm::World world;
    world.step({{{0,0.1F},{}}}, {}, {true,false}, {{{1,0},{}}}, {true,false});
    REQUIRE(world.walls().size() == 1);
    REQUIRE(world.walls()[0].center.x == 5.5F);
    REQUIRE(world.walls()[0].center.y == 4.5F);
}
