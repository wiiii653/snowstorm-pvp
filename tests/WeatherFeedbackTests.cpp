#include "CombatFeedback.hpp"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

namespace
{
using namespace snowstorm;
World snowyWorld(WeatherMode mode = WeatherMode::Snow)
{
    auto arena = defaultArena();
    arena.obstacles = {{71, {10, 3}, {12, 5}}};
    arena.props = {{71, {8, 12}, ObstacleKind::Tree}, {72, {16, 16}, ObstacleKind::Snowman}};
    arena.spawns = {{1, {5, 12}}, {2, {20, 20}}};
    MatchRules rules;
    rules.weather = mode;
    rules.weatherSeed = 2; // Dynamic: clear, blizzard, rain, snow.
    return World(rules, arena);
}
void until(World &world, CombatFeedback &feedback, Tick tick)
{
    while (world.tick() < tick)
    {
        world.step({});
        feedback.observe(world);
    }
}
} // namespace

TEST_CASE("Weather coatings accumulate gradually on separate object surfaces",
          "[weather][feedback]")
{
    auto world = snowyWorld();
    CombatFeedback feedback;
    feedback.reset(world);
    const auto &weather = feedback.weather();
    const float original = weather.snow(SnowSurface::Prop, 71);
    until(world, feedback, 30);
    REQUIRE(weather.snow(SnowSurface::Prop, 71) > original);
    REQUIRE(weather.snow(SnowSurface::Prop, 71) < 1);
    // Cover and prop IDs may overlap; their starting coatings remain independent.
    REQUIRE(weather.snow(SnowSurface::Cover, 71) < weather.snow(SnowSurface::Prop, 71));
    REQUIRE(weather.groundSnow() > 0);
    until(world, feedback, 900);
    REQUIRE(weather.snow(SnowSurface::Prop, 71) == 1);
    REQUIRE(weather.snow(SnowSurface::Cover, 71) == 1);
    REQUIRE(weather.groundSnow() == 1);
    REQUIRE(weather.wetness() == 0);
    REQUIRE(world.obstacles().size() == 2);
    REQUIRE(world.arena().obstacles.size() == 1);
}

TEST_CASE("Rain gradually washes accumulated snow away and leaves drying wetness",
          "[weather][feedback]")
{
    auto world = snowyWorld(WeatherMode::Dynamic);
    CombatFeedback feedback;
    feedback.reset(world);
    until(world, feedback, 1199);
    const auto &weather = feedback.weather();
    const float snowy = weather.snow(SnowSurface::Prop, 71);
    REQUIRE(snowy == 1);
    until(world, feedback, 1200);
    REQUIRE(world.weather().kind == WeatherKind::Rain);
    REQUIRE(weather.snow(SnowSurface::Prop, 71) < snowy);
    REQUIRE(weather.snow(SnowSurface::Prop, 71) > .9F);
    REQUIRE(weather.precipitation(WeatherKind::Rain) > 0);
    REQUIRE(weather.precipitation(WeatherKind::Rain) < 1);
    REQUIRE(weather.precipitation(WeatherKind::Blizzard) > 0);
    until(world, feedback, 1510);
    REQUIRE(weather.snow(SnowSurface::Prop, 71) == 0);
    REQUIRE(weather.snow(SnowSurface::Cover, 71) == 0);
    REQUIRE(weather.groundSnow() == 0);
    REQUIRE(weather.wetness() == 1);
    until(world, feedback, 1830);
    REQUIRE(world.weather().kind == WeatherKind::Snow);
    REQUIRE(weather.wetness() < 1);
    REQUIRE(weather.wetness() > 0);
    REQUIRE(weather.snow(SnowSurface::Prop, 71) > 0);
    REQUIRE(world.obstacles().size() == 2);
}

TEST_CASE("Weather history freezes on repeated observations and resets on rematch",
          "[weather][feedback]")
{
    auto world = snowyWorld();
    CombatFeedback feedback;
    feedback.reset(world);
    until(world, feedback, 100);
    const float snow = feedback.weather().snow(SnowSurface::Prop, 71);
    const auto travel = feedback.weather().windTravel();
    for (int i = 0; i < 100; ++i)
        feedback.observe(world);
    REQUIRE(feedback.weather().snow(SnowSurface::Prop, 71) == snow);
    REQUIRE(feedback.weather().windTravel().x == travel.x);
    world = snowyWorld();
    feedback.reset(world);
    REQUIRE(feedback.weather().snow(SnowSurface::Prop, 71) == Catch::Approx(1.0F / 3));
    REQUIRE(feedback.weather().groundSnow() == 0);
    REQUIRE(feedback.weather().wetness() == 0);
    REQUIRE(feedback.weather().windTravel().x == 0);

    auto rules = world.rules();
    rules.duration = 2;
    world = World(rules, world.arena());
    feedback.reset(world);
    until(world, feedback, 2);
    const float frozen = feedback.weather().groundSnow();
    for (int i = 0; i < 30; ++i)
    {
        world.step({});
        feedback.observe(world);
    }
    REQUIRE(feedback.weather().groundSnow() == frozen);
}

TEST_CASE("Tree hits shed current powder and snowfall recoats the branches", "[weather][feedback]")
{
    auto world = snowyWorld();
    CombatFeedback feedback;
    feedback.reset(world);
    until(world, feedback, 120);
    const float before = feedback.weather().snow(SnowSurface::Prop, 71);
    const std::array<Vector2, 2> aim{{{1, 0}, {}}};
    world.step({}, {true, false}, {}, aim, {true, false});
    feedback.observe(world);
    while (world.obstacles()[0].snowShedAt == 0 && world.tick() < 150)
    {
        world.step({});
        feedback.observe(world);
    }
    REQUIRE(world.obstacles()[0].snowShedAt > 0);
    REQUIRE(feedback.weather().fallenSnow(71) >= before);
    REQUIRE(feedback.weather().snow(SnowSurface::Prop, 71) < .01F);
    until(world, feedback, world.tick() + 300);
    REQUIRE(feedback.weather().snow(SnowSurface::Prop, 71) > .6F);
}

TEST_CASE("Coatings are removed with old walls and fresh walls start without old powder",
          "[weather][feedback]")
{
    auto world = snowyWorld();
    CombatFeedback feedback;
    feedback.reset(world);
    world.step({}, {}, {true, false});
    feedback.observe(world);
    REQUIRE(world.walls().size() == 1);
    const auto oldId = world.walls()[0].id;
    until(world, feedback, 300);
    REQUIRE(feedback.weather().snow(SnowSurface::Wall, oldId) > .5F);
    until(world, feedback, 1201);
    REQUIRE(world.walls().empty());
    REQUIRE(feedback.weather().snow(SnowSurface::Wall, oldId) == 0);
    world.step({}, {}, {true, false});
    feedback.observe(world);
    REQUIRE(world.walls().size() == 1);
    REQUIRE(world.walls()[0].id != oldId);
    REQUIRE(feedback.weather().snow(SnowSurface::Wall, world.walls()[0].id) < .01F);
}

TEST_CASE("Weather history can catch up untouched objects without render-rate dependence",
          "[weather][feedback]")
{
    auto world = snowyWorld(WeatherMode::Dynamic);
    CombatFeedback regular, skipped;
    regular.reset(world);
    skipped.reset(world);
    until(world, regular, 1530);
    skipped.observe(world);
    REQUIRE(skipped.weather().snow(SnowSurface::Prop, 71) ==
            regular.weather().snow(SnowSurface::Prop, 71));
    REQUIRE(skipped.weather().wetness() == regular.weather().wetness());
    REQUIRE(skipped.weather().groundSnow() == regular.weather().groundSnow());
    REQUIRE(skipped.weather().windTravel().x == regular.weather().windTravel().x);
}
