#include "snowstorm/simulation/World.hpp"
#include "CombatFeedback.hpp"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <array>
#include <cmath>

namespace
{
using namespace snowstorm;
Arena emptyArena()
{
    auto arena=defaultArena();
    arena.props.clear();
    return arena;
}
MatchRules weatherRules(WeatherMode mode, std::uint32_t seed=0)
{
    MatchRules rules;
    rules.weather=mode;
    rules.weatherSeed=seed;
    return rules;
}
void until(World& world, Tick tick)
{
    while (world.tick()<tick) world.step({});
}
}

TEST_CASE("Seeded weather visits every condition at exact fixed tick boundaries", "[weather]")
{
    for (std::uint32_t seed=0;seed<12;++seed)
    {
        std::array<bool,4> seen{};
        for (Tick phase=0;phase<4;++phase)
        {
            const Tick start=phase*weatherPhaseDuration;
            const auto first=weatherAt(WeatherMode::Dynamic,seed,start);
            const auto last=weatherAt(WeatherMode::Dynamic,seed,start+weatherPhaseDuration-1);
            REQUIRE(first.kind==last.kind);
            REQUIRE(first.changesAt==start+weatherPhaseDuration);
            REQUIRE(first.next==weatherAt(WeatherMode::Dynamic,seed,first.changesAt).kind);
            seen[static_cast<std::size_t>(first.kind)]=true;
        }
        for (const auto visited:seen) REQUIRE(visited);
        REQUIRE(weatherAt(WeatherMode::Dynamic,seed,4*weatherPhaseDuration).kind==WeatherKind::Clear);
    }
    REQUIRE(weatherAt(WeatherMode::Dynamic,0,weatherPhaseDuration).kind!=
            weatherAt(WeatherMode::Dynamic,1,weatherPhaseDuration).kind);
    for (const auto mode:{WeatherMode::Clear,WeatherMode::Rain,WeatherMode::Snow,WeatherMode::Blizzard})
    {
        const auto first=weatherAt(mode,0,0);
        const auto later=weatherAt(mode,0,10000);
        REQUIRE(first.kind==later.kind);
        REQUIRE(first.changesAt==0);
    }
    REQUIRE_THROWS(World(weatherRules(static_cast<WeatherMode>(99))));
}

TEST_CASE("Weather changes both players slide range without changing speed or cooldown", "[weather][slide]")
{
    WeatherMode mode=WeatherMode::Clear;
    Tick duration=36;
    SECTION("Clear") {}
    SECTION("Rain") { mode=WeatherMode::Rain; duration=54; }
    SECTION("Snow") { mode=WeatherMode::Snow; duration=27; }
    SECTION("Blizzard") { mode=WeatherMode::Blizzard; }
    for (const auto balance:{SlideBalance::Classic,SlideBalance::Tactical})
    {
        auto rules=weatherRules(mode);
        rules.slideBalance=balance;
        World world(rules,emptyArena());
        world.step({{{1,0},{-1,0}}}, {}, {}, {}, {}, {true,true});
        for (const auto& p:world.players())
        {
            REQUIRE(p.slideUntil==1+duration);
            REQUIRE(p.slideReady==1+rules.slideCooldownTicks());
            REQUIRE(p.slideShotsRemaining==rules.slideRapidShots());
        }
        until(world,duration);
        REQUIRE(world.players()[0].position.x==Catch::Approx(4+World::slideSpeed*duration/ticksPerSecond));
        REQUIRE(world.players()[1].position.x==Catch::Approx(20-World::slideSpeed*duration/ticksPerSecond));
        world.step({});
        REQUIRE(world.tick()==world.players()[0].slideUntil);
        REQUIRE(world.players()[0].slideShotsRemaining==0);
    }
}

TEST_CASE("A weather transition preserves ongoing slides and changes new slides", "[weather][slide]")
{
    World world(weatherRules(WeatherMode::Dynamic),emptyArena());
    until(world,weatherPhaseDuration-2);
    world.step({{{1,0},{}}}, {}, {}, {}, {}, {true,false});
    const auto deadline=world.players()[0].slideUntil;
    REQUIRE(deadline==world.tick()+36);
    world.step({{{},{-1,0}}}, {}, {}, {}, {}, {false,true});
    REQUIRE(world.weather().kind==WeatherKind::Rain);
    REQUIRE(world.players()[0].slideUntil==deadline);
    REQUIRE(world.players()[1].slideUntil==world.tick()+54);
}

TEST_CASE("Weather controls exact wall melting and emits one natural melt event", "[weather][walls][feedback]")
{
    WeatherMode mode=WeatherMode::Clear;
    Tick lifetime=600;
    SECTION("Clear") {}
    SECTION("Rain") { mode=WeatherMode::Rain; lifetime=300; }
    SECTION("Snow") { mode=WeatherMode::Snow; lifetime=1200; }
    SECTION("Blizzard") { mode=WeatherMode::Blizzard; }
    World world(weatherRules(mode),emptyArena());
    CombatFeedback feedback;
    feedback.reset(world);
    world.step({{{1,0},{-1,0}}}, {}, {true,true});
    feedback.observe(world);
    REQUIRE(world.walls().size()==2);
    const auto deadline=world.tick()+lifetime;
    for (const auto& wall:world.walls())
    {
        REQUIRE(wall.meltRemaining==wallMeltCapacity);
        REQUIRE(wall.expiresAt==deadline);
    }
    while (world.tick()+1<deadline)
    {
        world.step({});
        feedback.observe(world);
        REQUIRE(world.meltedWalls().empty());
        REQUIRE(feedback.puddles().empty());
    }
    REQUIRE(world.walls().size()==2);
    world.step({});
    feedback.observe(world);
    REQUIRE(world.walls().empty());
    REQUIRE(world.meltedWalls().size()==2);
    REQUIRE(feedback.puddles().size()==2);
    REQUIRE(feedback.puddles()[0].born==deadline);
    REQUIRE(world.buildPlacement(0).status==BuildStatus::Ready);
    feedback.observe(world);
    REQUIRE(feedback.puddles().size()==2);
    world.step({});
    feedback.observe(world);
    REQUIRE(world.meltedWalls().empty());
    REQUIRE(feedback.puddles().size()==2);
}

TEST_CASE("Existing wall mass reacts immediately to rain and snow transitions", "[weather][walls]")
{
    Tick phase=0;
    unsigned before=2, after=4;
    SECTION("Clear to rain") {}
    SECTION("Rain to snow") { phase=1; before=4; after=1; }
    World world(weatherRules(WeatherMode::Dynamic),emptyArena());
    const auto boundary=(phase+1)*weatherPhaseDuration;
    until(world,boundary-11);
    world.step({{{1,0},{}}}, {}, {true,false});
    until(world,boundary-1);
    REQUIRE(world.walls().size()==1);
    const auto mass=wallMeltCapacity-9*before;
    REQUIRE(world.walls()[0].meltRemaining==mass);
    world.step({});
    REQUIRE(wallMeltRate(world.weather().kind)==after);
    REQUIRE(world.walls()[0].meltRemaining==mass-after);
    REQUIRE(world.walls()[0].expiresAt==world.tick()+(mass-after+after-1)/after);
}

TEST_CASE("Blizzard acceleration curves both players shots with exact tick integration", "[weather][combat]")
{
    World world(weatherRules(WeatherMode::Blizzard),emptyArena());
    world.step({}, {true,true}, {}, {{{0,1},{0,-1}}}, {true,true});
    until(world,10);
    REQUIRE(world.snowballs().size()==2);
    const float displacement=blizzardAcceleration/(ticksPerSecond*ticksPerSecond)*55;
    REQUIRE(world.snowballs()[0].position.x==Catch::Approx(4+displacement));
    REQUIRE(world.snowballs()[1].position.x==Catch::Approx(20+displacement));
    REQUIRE(world.snowballs()[0].velocity.x==Catch::Approx(1));
    REQUIRE(world.snowballs()[1].velocity.x==Catch::Approx(1));
    REQUIRE(world.snowballs()[0].velocity.y==World::snowballSpeed);
    REQUIRE(world.snowballs()[1].velocity.y==-World::snowballSpeed);
    REQUIRE(world.players()[0].throwReady==1+World::throwCooldown);
}

TEST_CASE("Wind turns every five seconds and also affects snowballs already in flight", "[weather][combat]")
{
    World world(weatherRules(WeatherMode::Blizzard),emptyArena());
    until(world,windPhaseDuration-6);
    world.step({}, {true,false}, {}, {{{0,1},{}}}, {true,false});
    until(world,windPhaseDuration-1);
    REQUIRE(world.snowballs().size()==1);
    const auto velocity=world.snowballs()[0].velocity;
    const auto oldWind=world.weather().wind;
    REQUIRE(world.weather().windChangesAt==windPhaseDuration);
    world.step({});
    const auto wind=world.weather().wind;
    REQUIRE(wind.y!=oldWind.y);
    REQUIRE(std::hypot(wind.x,wind.y)==Catch::Approx(blizzardAcceleration));
    REQUIRE(world.snowballs()[0].velocity.x==Catch::Approx(velocity.x+wind.x/ticksPerSecond));
    REQUIRE(world.snowballs()[0].velocity.y==Catch::Approx(velocity.y+wind.y/ticksPerSecond));
    REQUIRE(world.weather().windChangesAt==2*windPhaseDuration);
}

TEST_CASE("Wind curved shots still sweep against cover", "[weather][combat]")
{
    auto arena=emptyArena();
    arena.obstacles={{1,{4.15F,7.5F},{5.5F,8.5F}}};
    World clear(weatherRules(WeatherMode::Clear),arena);
    World windy(weatherRules(WeatherMode::Blizzard),arena);
    clear.step({}, {true,false}, {}, {{{0,1},{}}}, {true,false});
    windy.step({}, {true,false}, {}, {{{0,1},{}}}, {true,false});
    until(clear,15);
    until(windy,15);
    REQUIRE(clear.snowballs().size()==1);
    REQUIRE(windy.snowballs().empty());
    REQUIRE_FALSE(windy.impacts().empty());
}

TEST_CASE("Environmental snowballs use the same blizzard wind", "[weather][obstacles]")
{
    auto arena=emptyArena();
    arena.props={{3,{6,4},ObstacleKind::Snowman}};
    World world(weatherRules(WeatherMode::Blizzard),arena);
    for (int tick=0;tick<15 && world.obstacles()[0].reactionAt==0;++tick) world.step({{{1,0},{}}});
    REQUIRE(world.obstacles()[0].reactionAt>0);
    const auto launch=world.obstacles()[0].reactionAt;
    while (world.tick()<launch) world.step({{{-1,0},{}}});
    REQUIRE(world.snowballs().size()==1);
    REQUIRE(world.snowballs()[0].owner==World::environmentOwner);
    REQUIRE(world.snowballs()[0].velocity.x==Catch::Approx(-World::snowballSpeed+blizzardAcceleration/ticksPerSecond));
}

TEST_CASE("Dynamic weather replays with walls slides and curved shots and freezes at results", "[weather][replay]")
{
    auto rules=weatherRules(WeatherMode::Dynamic,5);
    rules.duration=2600;
    rules.scoreLimit=50;
    World first(rules,emptyArena()), second=first;
    for (Tick tick=0;tick<rules.duration;++tick)
    {
        const auto advance=[&](World& world) {
            world.step({}, {tick%31==0,tick%37==0}, {tick%155==0,tick%155==0},
                       {{{0,1},{0,-1}}}, {true,true}, {tick%95==0,tick%95==0});
        };
        advance(first); advance(second);
        REQUIRE(first.weather().kind==second.weather().kind);
        REQUIRE(first.weather().wind.x==second.weather().wind.x);
        REQUIRE(first.walls().size()==second.walls().size());
        REQUIRE(first.snowballs().size()==second.snowballs().size());
        for (std::size_t i=0;i<first.walls().size();++i)
        {
            REQUIRE(first.walls()[i].meltRemaining==second.walls()[i].meltRemaining);
            REQUIRE(first.walls()[i].expiresAt==second.walls()[i].expiresAt);
        }
        for (std::size_t i=0;i<first.snowballs().size();++i)
        {
            REQUIRE(first.snowballs()[i].position.x==second.snowballs()[i].position.x);
            REQUIRE(first.snowballs()[i].position.y==second.snowballs()[i].position.y);
        }
        for (std::size_t i=0;i<2;++i)
        {
            REQUIRE(first.players()[i].slideUntil==second.players()[i].slideUntil);
            REQUIRE(first.players()[i].position.y==second.players()[i].position.y);
        }
    }
    const auto tick=first.tick();
    const auto weather=first.weather();
    REQUIRE(first.result()!=MatchResult::Playing);
    first.step({}, {true,true}, {true,true}, {}, {}, {true,true});
    REQUIRE(first.tick()==tick);
    REQUIRE(first.weather().changesAt==weather.changesAt);
    first=World(rules,emptyArena());
    REQUIRE(first.tick()==0);
    REQUIRE(first.weather().kind==WeatherKind::Clear);
    REQUIRE(first.walls().empty());
    REQUIRE(first.meltedWalls().empty());
}
