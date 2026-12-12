#include "snowstorm/simulation/World.hpp"

#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace
{
using snowstorm::World;
void idle(World& world, int ticks)
{
    for (int i = 0; i < ticks; ++i) world.step({});
}
void align(World& world)
{
    // Put P2 near P1 without modifying simulation state through test-only hooks.
    for (int i = 0; i < 120; ++i) world.step({{{}, {0,-1}}});
    for (int i = 0; i < 105; ++i) world.step({{{}, {-1,0}}});
    world.step({{{1,0}, {}}});
}
void hit(World& world)
{
    world.step({}, {true,false});
    idle(world, 19);
}
void eliminate(World& world)
{
    hit(world); hit(world); hit(world);
}
}

TEST_CASE("Throw presses obey the exact cooldown boundary", "[combat]")
{
    World world;
    world.step({{{1,0},{}}});
    world.step({}, {true,false});
    REQUIRE(world.snowballs().size() == 1);
    REQUIRE(world.snowballs()[0].owner == 0);
    world.step({}, {true,false});
    REQUIRE(world.snowballs().size() == 1);
    idle(world, 13);
    world.step({}, {true,false});
    REQUIRE(world.snowballs().size() == 2);
    REQUIRE(world.snowballs()[0].id < world.snowballs()[1].id);
}

TEST_CASE("Three snowballs eliminate an opponent and credit one point", "[combat]")
{
    World world;
    align(world);
    hit(world);
    REQUIRE(world.players()[0].health == 3); // Owner immunity.
    REQUIRE(world.players()[1].health == 2);
    hit(world);
    REQUIRE(world.players()[1].health == 1);
    hit(world);
    REQUIRE(world.players()[1].health == 0);
    REQUIRE(world.players()[0].score == 1);
    REQUIRE(world.players()[1].score == 0);
    REQUIRE(world.snowballs().empty());
    const auto position = world.players()[1].position;
    world.step({{{},{1,0}}}, {false,true}, {false,true});
    REQUIRE(world.players()[1].position.x == position.x);
    REQUIRE(world.snowballs().empty());
    REQUIRE(world.walls().empty());
    REQUIRE(world.players()[1].lastBuildStatus == snowstorm::BuildStatus::Dead);
}

TEST_CASE("Respawn occurs on its deadline and throwing ends protection", "[combat]")
{
    World world;
    align(world);
    eliminate(world);
    const auto respawnAt = world.players()[1].respawnAt;
    while (world.tick()+1 < respawnAt) world.step({});
    REQUIRE(world.players()[1].health == 0);
    world.step({});
    REQUIRE(world.players()[1].health == 3);
    REQUIRE(world.players()[1].position.x == 20);
    REQUIRE(world.players()[1].position.y == 20);
    REQUIRE(world.players()[1].protectedUntil == world.tick()+World::protectionDuration);
    SECTION("Throwing cancels protection")
    {
        world.step({}, {false,true});
        REQUIRE(world.players()[1].protectedUntil == world.tick());
    }
    SECTION("Valid building cancels protection")
    {
        world.step({{{},{1,0}}}, {}, {false,true});
        REQUIRE(world.walls().size() == 1);
        REQUIRE(world.players()[1].protectedUntil == world.tick());
    }
    SECTION("Rejected placement preserves protection")
    {
        const auto protection = world.players()[1].protectedUntil;
        world.step({}, {}, {false,true});
        REQUIRE(world.walls().empty());
        REQUIRE(world.players()[1].protectedUntil == protection);
    }
    REQUIRE(world.players()[0].score == 1);
}

TEST_CASE("Protected respawn absorbs an incoming snowball without damage", "[combat]")
{
    World world;
    align(world);
    // Fire left from slightly right of x=12; the farthest respawn will be (4,20).
    for (int i = 0; i < 61; ++i) world.step({{{1,0},{}}});
    world.step({{{-1,0},{}}});
    eliminate(world);
    REQUIRE(world.players()[1].health == 0);
    const auto deadline = world.players()[1].respawnAt;
    // This lane passes to the left of the central cover. Launch before respawn,
    // so the projectile reaches the new avatar during its protection window.
    world.step({{{-0.5F,1},{}}});
    while (world.tick() < deadline-40) world.step({});
    world.step({}, {true,false});
    bool sawProtectedContact=false;
    for (int i=0;i<49;++i)
    {
        world.step({});
        for (const auto& hit:world.playerHits())
            if (hit.player==1 && hit.outcome==snowstorm::HitOutcome::Protected) sawProtectedContact=true;
    }
    REQUIRE(sawProtectedContact);
    REQUIRE(world.players()[1].position.x == 4);
    REQUIRE(world.players()[1].position.y == 20);
    REQUIRE(world.tick() < world.players()[1].protectedUntil);
    REQUIRE(world.snowballs().empty());
    REQUIRE_FALSE(world.impacts().empty());
    REQUIRE(world.players()[1].health == 3);
    REQUIRE(world.players()[0].score == 1);
}

TEST_CASE("Central cover intercepts throws and snowballs expire", "[combat]")
{
    auto arena = snowstorm::defaultArena();
    arena.obstacles = {{1,{10,10},{14,14}}}; // Explicit custom-cover fixture.
    World world({},arena);
    world.step({}, {true,false}); // Initial aim points toward the central cover.
    idle(world, 30);
    REQUIRE(world.snowballs().empty());
    REQUIRE(world.players()[1].health == 3);
    REQUIRE(world.players()[0].score == 0);
    // Shoot away from the obstacle and allow boundary/lifetime cleanup.
    world.step({{{-1,0},{}}}, {true,false});
    idle(world, 65);
    REQUIRE(world.snowballs().empty());
}

TEST_CASE("Score limit ends a match and results freeze simulation", "[match]")
{
    World world({1, 9000});
    align(world);
    eliminate(world);
    REQUIRE(world.result() == snowstorm::MatchResult::Player1);
    const auto tick = world.tick();
    world.step({{{1,0},{1,0}}}, {true,true});
    REQUIRE(world.tick() == tick);
    REQUIRE(world.players()[0].score == 1);
    world = World{};
    REQUIRE(world.result() == snowstorm::MatchResult::Playing);
    REQUIRE(world.tick() == 0);
    REQUIRE(world.players()[0].score == 0);
    REQUIRE(world.players()[1].health == 3);
    REQUIRE(world.snowballs().empty());
}

TEST_CASE("Time limit picks the leading player or a draw", "[match]")
{
    SECTION("Equal scores draw exactly at the time limit")
    {
        World world({10, 2});
        world.step({});
        REQUIRE(world.result() == snowstorm::MatchResult::Playing);
        world.step({});
        REQUIRE(world.result() == snowstorm::MatchResult::Draw);
        REQUIRE(world.remainingTicks() == 0);
    }
    SECTION("An unequal score wins on timeout")
    {
        World world({10, 400});
        align(world);
        eliminate(world);
        while (world.result() == snowstorm::MatchResult::Playing) world.step({});
        REQUIRE(world.result() == snowstorm::MatchResult::Player1);
        REQUIRE(world.tick() == 400);
    }
}

TEST_CASE("Match configuration rejects invalid limits", "[match]")
{
    snowstorm::MatchRules invalid;
    invalid.mode = static_cast<snowstorm::MatchMode>(99);
    REQUIRE_THROWS_AS(World{invalid}, std::invalid_argument);
    REQUIRE_THROWS_AS(World(snowstorm::MatchRules{0, 10}), std::invalid_argument);
    REQUIRE_THROWS_AS(World(snowstorm::MatchRules{10, 0}), std::invalid_argument);
}

TEST_CASE("Simultaneous eliminations credit projectiles already in flight", "[combat][match]")
{
    World world({1, 9000});
    align(world);
    for (int shot = 0; shot < 3; ++shot)
    {
        world.step({}, {true,true});
        idle(world, 19);
    }
    REQUIRE(world.players()[0].health == 0);
    REQUIRE(world.players()[1].health == 0);
    REQUIRE(world.players()[0].score == 1);
    REQUIRE(world.players()[1].score == 1);
    REQUIRE(world.result() == snowstorm::MatchResult::Draw);
}

TEST_CASE("Snowball lifetime expires at the exact tick without an impact", "[combat]")
{
    World world;
    for (int i = 0; i < 30; ++i) world.step({{{-1,0},{}}});
    for (int i = 0; i < 8; ++i) world.step({{{0,1},{}}});
    // A shallow lane misses the central cover and holiday props for the full lifetime.
    world.step({}, {true,false}, {}, {{{1,0.25F},{}}}, {true,false});
    REQUIRE(world.snowballs().size() == 1);
    const auto expiry = world.snowballs()[0].expiresAt;
    while (world.tick()+1 < expiry) world.step({});
    REQUIRE(world.snowballs().size() == 1);
    world.step({});
    REQUIRE(world.snowballs().empty());
    REQUIRE(world.impacts().empty());
}

TEST_CASE("Arena boundary consumes a snowball on first contact", "[combat]")
{
    World world;
    for (int i = 0; i < 200; ++i) world.step({{{1,0},{}}});
    world.step({}, {true,false});
    REQUIRE(world.snowballs().empty());
    REQUIRE(world.impacts().size() == 1);
    REQUIRE(world.impacts()[0].position.x <= World::arenaSize);
}

TEST_CASE("Last Snowman Standing ends on knockout and freezes until rematch", "[match]")
{
    snowstorm::MatchRules rules;
    rules.mode = snowstorm::MatchMode::LastSnowmanStanding;
    World world(rules);
    align(world);
    hit(world);
    hit(world);
    REQUIRE(world.result() == snowstorm::MatchResult::Playing);
    hit(world);
    REQUIRE(world.result() == snowstorm::MatchResult::Player1);
    REQUIRE(world.players()[0].score == 0);
    REQUIRE(world.players()[1].respawnAt == 0);
    const auto end = world.tick();
    idle(world, World::respawnDelay+1);
    REQUIRE(world.tick() == end);
    REQUIRE(world.players()[1].health == 0);
    world = World(world.rules());
    REQUIRE(world.rules().mode == rules.mode);
    REQUIRE(world.result() == snowstorm::MatchResult::Playing);
    REQUIRE(world.players()[1].health == 3);
}

TEST_CASE("Last Snowman Standing compares health at timeout", "[match]")
{
    snowstorm::MatchRules rules{1, 300};
    rules.mode = snowstorm::MatchMode::LastSnowmanStanding;
    World world(rules);
    align(world);
    SECTION("Equal health draws")
    {
        idle(world, static_cast<int>(world.remainingTicks()));
        REQUIRE(world.result() == snowstorm::MatchResult::Draw);
    }
    SECTION("One hit is enough for the health lead")
    {
        hit(world);
        idle(world, static_cast<int>(world.remainingTicks())-1);
        REQUIRE(world.result() == snowstorm::MatchResult::Playing);
        world.step({});
        REQUIRE(world.result() == snowstorm::MatchResult::Player1);
    }
    REQUIRE(world.tick() == rules.duration);
}

TEST_CASE("Last Snowman Standing resolves all hits before declaring a winner", "[match]")
{
    snowstorm::MatchRules rules;
    rules.mode = snowstorm::MatchMode::LastSnowmanStanding;
    World world(rules);
    align(world);
    for (int shot=0; shot<3; ++shot)
    {
        world.step({}, {true,true});
        idle(world, 19);
    }
    REQUIRE(world.players()[0].health == 0);
    REQUIRE(world.players()[1].health == 0);
    REQUIRE(world.result() == snowstorm::MatchResult::Draw);
}
