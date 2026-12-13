#include "SnowDither.hpp"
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
    REQUIRE(feedback.weather().treeFalls().size() == 1);
    REQUIRE(feedback.weather().treeFalls()[0].amount >= before);
    REQUIRE(feedback.weather().fallenSnow(71) == 0);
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

TEST_CASE("Regrown snow on a normal tree falls again on a later hit",
          "[weather][feedback][regression]")
{
    auto world = snowyWorld();
    CombatFeedback feedback;
    feedback.reset(world);
    const auto fire = [&]
    {
        world.step({}, {true, false}, {}, {{{1, 0}, {}}}, {true, false});
        feedback.observe(world);
        until(world, feedback, world.tick() + 10);
    };
    until(world, feedback, 120);
    fire();
    const auto firstHit = world.obstacles()[0].snowShedAt;
    REQUIRE(firstHit > 0);
    until(world, feedback, world.tick() + 300);
    REQUIRE(feedback.weather().snow(SnowSurface::Prop, 71) > .6F);
    fire();
    REQUIRE(world.obstacles()[0].snowShedAt > firstHit);
    REQUIRE(feedback.weather().snow(SnowSurface::Prop, 71) < .05F);
    REQUIRE(world.players()[0].stunnedUntil == 0);
}

TEST_CASE("Bare tree hits do not restart airborne snow or erase landed piles",
          "[weather][feedback][regression]")
{
    auto world = snowyWorld(WeatherMode::Clear);
    CombatFeedback feedback;
    feedback.reset(world);
    const auto fire = [&]
    {
        const auto previous = world.obstacles()[0].snowShedAt;
        world.step({}, {true, false}, {}, {{{1, 0}, {}}}, {true, false});
        feedback.observe(world);
        for (int i = 0; i < 12 && world.obstacles()[0].snowShedAt == previous; ++i)
        {
            world.step({});
            feedback.observe(world);
        }
        REQUIRE(world.obstacles()[0].snowShedAt > previous);
    };
    fire();
    REQUIRE(feedback.weather().treeFalls().size() == 1);
    const auto born = feedback.weather().treeFalls()[0].born;
    const auto amount = feedback.weather().treeFalls()[0].amount;
    until(world, feedback, born + 15);
    fire();
    REQUIRE(world.tick() < born + TreeSnowFall::lifetime);
    REQUIRE(feedback.weather().treeFalls().size() == 1);
    REQUIRE(feedback.weather().treeFalls()[0].born == born);
    REQUIRE(feedback.weather().treeFalls()[0].amount == amount);
    REQUIRE(feedback.weather().fallenSnow(71) == 0);
    until(world, feedback, born + TreeSnowFall::lifetime);
    REQUIRE(feedback.weather().treeFalls().empty());
    const auto landed = feedback.weather().fallenSnow(71);
    REQUIRE(landed > 0);
    until(world, feedback, world.tick() + 15);
    fire();
    REQUIRE(feedback.weather().treeFalls().empty());
    REQUIRE(feedback.weather().fallenSnow(71) > landed - .01F);
}

TEST_CASE("Overlapping snow showers retain separate lifetimes and land cumulatively",
          "[weather][feedback][regression]")
{
    auto world = snowyWorld();
    CombatFeedback feedback;
    feedback.reset(world);
    const auto fire = [&]
    {
        const auto previous = world.obstacles()[0].snowShedAt;
        world.step({}, {true, false}, {}, {{{1, 0}, {}}}, {true, false});
        feedback.observe(world);
        for (int i = 0; i < 12 && world.obstacles()[0].snowShedAt == previous; ++i)
        {
            world.step({});
            feedback.observe(world);
        }
        REQUIRE(world.obstacles()[0].snowShedAt > previous);
    };
    fire();
    const auto first = feedback.weather().treeFalls()[0];
    until(world, feedback, 16);
    fire();
    REQUIRE(feedback.weather().treeFalls().size() == 2);
    REQUIRE(feedback.weather().treeFalls()[0].born == first.born);
    const auto second = feedback.weather().treeFalls()[1];
    REQUIRE(second.born > first.born);
    REQUIRE(second.amount > 0);
    until(world, feedback, first.born + TreeSnowFall::lifetime);
    REQUIRE(feedback.weather().treeFalls().size() == 1);
    const auto landed = feedback.weather().fallenSnow(71);
    REQUIRE(landed > 0);
    until(world, feedback, second.born + TreeSnowFall::lifetime);
    REQUIRE(feedback.weather().treeFalls().empty());
    REQUIRE(feedback.weather().fallenSnow(71) > landed);
}

TEST_CASE("Snow showers freeze at results and clear on reset while bare rain trees stay quiet",
          "[weather][feedback][regression]")
{
    auto fixture = snowyWorld();
    auto rules = fixture.rules();
    rules.duration = 10;
    World world(rules, fixture.arena());
    CombatFeedback feedback;
    feedback.reset(world);
    world.step({}, {true, false}, {}, {{{1, 0}, {}}}, {true, false});
    feedback.observe(world);
    until(world, feedback, 10);
    REQUIRE(world.result() != MatchResult::Playing);
    REQUIRE(feedback.weather().treeFalls().size() == 1);
    const auto shower = feedback.weather().treeFalls()[0];
    for (int i = 0; i < 100; ++i)
    {
        world.step({});
        feedback.observe(world);
    }
    REQUIRE(feedback.weather().treeFalls().size() == 1);
    REQUIRE(feedback.weather().treeFalls()[0].born == shower.born);
    REQUIRE(feedback.weather().treeFalls()[0].amount == shower.amount);
    feedback.reset(fixture);
    REQUIRE(feedback.weather().treeFalls().empty());
    REQUIRE(feedback.weather().fallenSnow(71) == 0);

    world = snowyWorld(WeatherMode::Rain);
    feedback.reset(world);
    until(world, feedback, 400);
    REQUIRE(feedback.weather().snow(SnowSurface::Prop, 71) == 0);
    world.step({}, {true, false}, {}, {{{1, 0}, {}}}, {true, false});
    feedback.observe(world);
    until(world, feedback, world.tick() + 10);
    REQUIRE(world.obstacles()[0].snowShedAt > 0);
    REQUIRE(feedback.weather().treeFalls().empty());
    REQUIRE(feedback.weather().fallenSnow(71) == 0);
}

TEST_CASE("Snow tracks alternate by distance, freeze, fill in and clear on reset", "[weather]")
{
    auto world = snowyWorld();
    WeatherFeedback weather;
    weather.reset(world);
    const auto& marks = weather.tracks().marks();
    for (int i=0; i<18; ++i)
    {
        world.step({{{0,1},{}}});
        weather.observe(world);
    }
    REQUIRE(marks.size() >= 2);
    REQUIRE(marks[0].side == 1);
    REQUIRE(marks[1].side == -1);
    const auto count = marks.size();
    weather.observe(world);
    REQUIRE(marks.size() == count);
    for (Tick i=0; i<SnowTracks::lifetime; ++i)
    {
        world.step({});
        weather.observe(world);
    }
    REQUIRE(marks.empty());
    world.step({{{0,1},{}}}, {}, {}, {}, {}, {true,false});
    weather.observe(world);
    REQUIRE_FALSE(marks.empty());
    REQUIRE(marks.back().side == 0);
    weather.reset(world);
    REQUIRE(marks.empty());
}

TEST_CASE("Snow lighting distributes each coverage step once per tile", "[weather]")
{
    for (int step=0; step<=16; ++step)
    {
        int lit=0;
        for (int y=0; y<4; ++y)
            for (int x=0; x<4; ++x)
            {
                REQUIRE(snowDither(x,y) == snowDither(x-4,y+4));
                if (snowDither(x,y)<step) ++lit;
            }
        REQUIRE(lit == step);
    }
}
