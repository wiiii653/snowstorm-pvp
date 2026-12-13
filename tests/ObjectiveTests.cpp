#include "MatchPoint.hpp"
#include "snowstorm/ai/ComputerPlayer.hpp"
#include "snowstorm/data/Files.hpp"
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <nlohmann/json.hpp>

namespace
{
using namespace snowstorm;
constexpr std::array maps{"frosty-crossroads.json","frosty-clearing.json","snowfort-courtyard.json",
                          "split-ridge.json","polar-loop.json","frosty-crossroads.ldtk"};

Arena openArena()
{
    auto arena=defaultArena();
    arena.props.clear();
    arena.spawns={{0,{11,12}},{1,{15,12}}};
    return arena;
}

MatchRules hillRules()
{
    return {10,180*ticksPerSecond,SlideBalance::Classic,WeatherMode::Clear,0,
            MatchMode::KingOfTheHill,false,19};
}

Vector2 toward(Vector2 from, Vector2 to)
{
    const Vector2 delta{to.x-from.x,to.y-from.y};
    const float distance=std::hypot(delta.x,delta.y);
    return distance>0 ? Vector2{delta.x/distance,delta.y/distance} : Vector2{};
}

void wait(World& world, Tick deadline)
{
    while (world.tick()<deadline && world.result()==MatchResult::Playing) world.step({});
    REQUIRE(world.tick()==deadline);
}

void checkFootprint(const Arena& arena, Vector2 point, float radius)
{
    REQUIRE(point.x>=radius);
    REQUIRE(point.y>=radius);
    REQUIRE(point.x<=arena.width-radius);
    REQUIRE(point.y<=arena.height-radius);
    for (const auto& o:arena.obstacles)
        REQUIRE(std::hypot(point.x-std::clamp(point.x,o.minimum.x,o.maximum.x),
                           point.y-std::clamp(point.y,o.minimum.y,o.maximum.y))>=radius);
    for (const auto& prop:arena.props)
        REQUIRE(std::hypot(point.x-prop.center.x,point.y-prop.center.y)>=radius+World::propRadius);
}

World collect(PowerUp kind)
{
    for (std::uint32_t seed=0;seed<100;++seed)
    {
        auto rules=hillRules();
        rules.mode=MatchMode::FreeForAll;
        rules.presentDrops=true;
        rules.objectiveSeed=seed;
        World world(rules,openArena());
        wait(world,World::presentInterval);
        REQUIRE(world.present());
        const auto position=world.present()->center;
        if (world.present()->kind!=kind ||
            std::hypot(position.x-11,position.y-12)>20) continue;
        while (world.present() && world.tick()<2*World::presentInterval)
            world.step({toward(world.players()[0].position,position),{}});
        REQUIRE(world.players()[0].power.kind==kind);
        REQUIRE_FALSE(world.present());
        return world;
    }
    throw std::runtime_error("No seed found for requested power");
}

void aimAtOpponent(World& world, std::size_t attacker)
{
    std::array<bool,2> throws{};
    throws[attacker]=true;
    std::array<Vector2,2> aim{};
    aim[attacker]=toward(world.players()[attacker].position,world.players()[1-attacker].position);
    world.step({},throws,{},aim);
}

void untilHit(World& world, std::size_t victim)
{
    for (int n=0;n<60;++n)
    {
        if (std::any_of(world.playerHits().begin(),world.playerHits().end(),
            [victim](const auto& hit) { return hit.player==victim; })) return;
        world.step({});
    }
    FAIL("Expected projectile to hit");
}
}

TEST_CASE("Hill progress survives contests and excludes knocked-out players", "[objectives]")
{
    auto arena=openArena();
    arena.hillPoints={{12,12}};
    World world(hillRules(),arena);
    wait(world,ticksPerSecond-1);
    REQUIRE(world.hill()->occupants==1);
    REQUIRE(world.hill()->progress[0]==ticksPerSecond-1);
    REQUIRE(world.players()[0].score==0);
    world.step({});
    REQUIRE(world.players()[0].score==1);
    REQUIRE(world.hill()->progress[0]==0);
    for (int n=0;n<15;++n) world.step({Vector2{},Vector2{-1,0}});
    REQUIRE(world.hill()->occupants==3);
    const auto progress=world.hill()->progress[0];
    wait(world,world.tick()+30);
    REQUIRE(world.hill()->progress[0]==progress);
    REQUIRE(world.hill()->progress[1]==0);
    for (int n=0;n<3;++n)
    {
        aimAtOpponent(world,1);
        untilHit(world,0);
        if (n<2) wait(world,world.players()[1].throwReady);
    }
    REQUIRE(world.players()[0].health==0);
    REQUIRE(world.hill()->occupants==2);
    REQUIRE(world.players()[1].score==0);
    wait(world,world.tick()+World::hillPointTicks-1);
    REQUIRE(world.players()[1].score==1);
}

TEST_CASE("Hill warning and scoring switch sites on the relocation tick", "[objectives]")
{
    auto arena=openArena();
    arena.hillPoints={{11,12},{15,12}};
    auto rules=hillRules();
    rules.scoreLimit=50;
    World world(rules,arena);
    wait(world,World::hillMoveTicks-World::hillWarningTicks-1);
    REQUIRE_FALSE(world.hillMoveImminent());
    world.step({});
    REQUIRE(world.hillMoveImminent());
    const auto first=world.hill()->capturer().value();
    const auto next=world.hill()->next;
    wait(world,World::hillMoveTicks-1);
    REQUIRE(world.hillMoveImminent());
    REQUIRE(world.hill()->progress[first]==World::hillPointTicks-1);
    world.step({});
    REQUIRE_FALSE(world.hillMoveImminent());
    REQUIRE(world.hill()->center.x==next.x);
    REQUIRE(world.hill()->capturer()==1-first);
    REQUIRE(world.hill()->progress[first]==World::hillPointTicks-1);
    REQUIRE(world.hill()->progress[1-first]==1);
    const int banked=world.players()[first].score;
    wait(world,2*World::hillMoveTicks);
    REQUIRE(world.hill()->progress[first]==0);
    REQUIRE(world.players()[first].score==banked+1);
}

TEST_CASE("Seeded objective placements replay on every bundled arena", "[objectives]")
{
    for (const auto* map:maps)
    {
        INFO(map);
        const auto arena=loadArena(std::filesystem::path(SNOWSTORM_TEST_DATA_DIR)/"maps"/map);
        auto rules=hillRules();
        rules.presentDrops=true;
        World world(rules,arena), replay(rules,arena);
        auto last=world.hill()->center;
        for (Tick tick=0;tick<=4*World::hillMoveTicks;++tick)
        {
            const auto hill=world.hill();
            REQUIRE(hill);
            for (const auto point:{hill->center,hill->next}) checkFootprint(arena,point,World::hillRadius);
            REQUIRE(hill->center.x==replay.hill()->center.x);
            REQUIRE(hill->center.y==replay.hill()->center.y);
            REQUIRE(hill->next.x==replay.hill()->next.x);
            REQUIRE(hill->next.y==replay.hill()->next.y);
            if (tick && tick%World::hillMoveTicks==0)
                REQUIRE((last.x!=hill->center.x || last.y!=hill->center.y));
            last=hill->center;
            REQUIRE(world.present().has_value()==replay.present().has_value());
            if (world.present())
            {
                checkFootprint(arena,world.present()->center,World::presentRadius);
                REQUIRE(world.present()->center.x==replay.present()->center.x);
                REQUIRE(world.present()->center.y==replay.present()->center.y);
                REQUIRE(world.present()->kind==replay.present()->kind);
            }
            world.step({});
            replay.step({});
        }
    }
}

TEST_CASE("A temporary wall can delay a drop until the arena reconnects", "[objectives]")
{
    auto arena=openArena();
    arena.spawns={{0,{4,4}},{1,{20,20}}};
    arena.obstacles={{0,{11,0},{13,11}},{1,{11,12},{13,24}}};
    MatchRules rules;
    rules.presentDrops=true;
    World world(rules,arena);
    const Vector2 destination{10.4F,11.5F};
    while (std::hypot(world.players()[0].position.x-destination.x,
                      world.players()[0].position.y-destination.y)>.15F)
    {
        REQUIRE(world.tick()<100);
        world.step({toward(world.players()[0].position,destination),{}});
    }
    world.step({}, {}, {true,false}, {Vector2{1,0},Vector2{}});
    REQUIRE(world.walls().size()==1);
    wait(world,World::presentInterval);
    REQUIRE_FALSE(world.present());
    wait(world,3*World::presentInterval);
    REQUIRE(world.walls().empty());
    REQUIRE(world.present());
}

TEST_CASE("Timed present powers change normal commands and expire", "[objectives]")
{
    SECTION("Giant Snowball has two larger double-damage throws")
    {
        auto world=collect(PowerUp::GiantSnowball);
        REQUIRE(world.players()[0].power.throwsRemaining==2);
        aimAtOpponent(world,0);
        REQUIRE(world.players()[0].power.throwsRemaining==1);
        REQUIRE(world.snowballs().front().radius==World::giantRadius);
        untilHit(world,1);
        REQUIRE(world.players()[1].health==1);
        wait(world,std::max(world.tick(),world.players()[0].throwReady));
        aimAtOpponent(world,0);
        REQUIRE(world.players()[0].power.kind==PowerUp::None);
        untilHit(world,1);
        REQUIRE(world.players()[1].health==0);
        REQUIRE(world.players()[0].score==1);
    }
    SECTION("Triple Shot fans out three projectiles and spends one charge")
    {
        auto world=collect(PowerUp::TripleShot);
        aimAtOpponent(world,0);
        REQUIRE(world.snowballs().size()==3);
        REQUIRE(world.snowballs()[1].velocity.x!=world.snowballs()[2].velocity.x);
        REQUIRE(world.players()[0].power.kind==PowerUp::None);
    }
    SECTION("Frost Shield absorbs one damaging hit")
    {
        auto world=collect(PowerUp::FrostShield);
        aimAtOpponent(world,1);
        untilHit(world,0);
        REQUIRE(world.playerHits().front().outcome==HitOutcome::ShieldBlock);
        REQUIRE(world.players()[0].health==3);
        REQUIRE(world.players()[0].power.kind==PowerUp::None);
        wait(world,std::max(world.tick(),world.players()[1].throwReady));
        aimAtOpponent(world,1);
        untilHit(world,0);
        REQUIRE(world.players()[0].health==2);
    }
    SECTION("Quick Build shortens accepted builds")
    {
        auto world=collect(PowerUp::QuickBuild);
        world.step({}, {}, {true,false}, {Vector2{1,0},Vector2{}});
        REQUIRE(world.walls().size()==1);
        REQUIRE(world.players()[0].buildReady==world.tick()+World::quickBuildCooldown);
    }
    for (const auto power:{PowerUp::GiantSnowball,PowerUp::TripleShot,PowerUp::FrostShield,PowerUp::QuickBuild})
    {
        auto world=collect(power);
        const auto deadline=world.players()[0].power.expiresAt;
        // Move off the pickup site before the next spawn.
        for (int n=0;n<12;++n) world.step({Vector2{1,0},Vector2{}});
        wait(world,deadline-1);
        REQUIRE(world.players()[0].power.kind==power);
        wait(world,deadline);
        REQUIRE(world.players()[0].power.kind==PowerUp::None);
        world=World(world.rules(),world.arena());
        REQUIRE(world.tick()==0);
        REQUIRE_FALSE(world.present());
        REQUIRE(world.players()[0].power.kind==PowerUp::None);
    }
}

TEST_CASE("Version-one objective settings and map points round trip", "[objectives]")
{
    const auto legacy=parseSettings(R"({"version":1})");
    REQUIRE(legacy.mode==MatchMode::FreeForAll);
    REQUIRE_FALSE(legacy.matchRules().presentDrops);
    auto settings=parseSettings(R"({"version":1,"match_mode":"king-of-the-hill","objective_seed":42})");
    REQUIRE(settings.matchRules().presentDrops);
    settings.presentDrops=false;
    const auto path=std::filesystem::temp_directory_path()/"snowstorm-objective-settings-test.json";
    saveSettings(path,settings);
    const auto loaded=loadSettings(path);
    std::filesystem::remove(path);
    REQUIRE(loaded.mode==MatchMode::KingOfTheHill);
    REQUIRE_FALSE(loaded.matchRules().presentDrops);
    REQUIRE(loaded.objectiveSeed==42);

    auto arena=openArena();
    arena.hillPoints={{12,12},{15,15}};
    const auto mapPath=std::filesystem::temp_directory_path()/"snowstorm-objective-map-test.json";
    saveArena(mapPath,arena);
    const auto roundTrip=loadArena(mapPath);
    std::filesystem::remove(mapPath);
    REQUIRE(roundTrip.hillPoints.size()==2);
    auto world=World(hillRules(),roundTrip);
    const auto first=world.hill()->center;
    wait(world,World::hillMoveTicks);
    REQUIRE(world.hill()->center.x!=first.x);
    world=World(world.rules(),world.arena());
    REQUIRE(world.hill()->center.x==first.x);
    REQUIRE(world.hill()->progress[0]==0);
}

TEST_CASE("LDtk hill entities use cell centers and reject unreachable points in play", "[objectives]")
{
    const auto path=std::filesystem::path(SNOWSTORM_TEST_DATA_DIR)/"maps"/"frosty-crossroads.ldtk";
    std::ifstream stream(path);
    auto project=nlohmann::json::parse(stream);
    for (auto& layer:project["levels"][0]["layerInstances"])
        if (layer["__identifier"]=="Spawns")
            layer["entityInstances"].push_back({{"__identifier","HillPoint"},{"__grid",{10,11}}});
    const auto arena=parseArena(project.dump());
    const World world(hillRules(),arena);
    REQUIRE(world.hill()->center.x==10.5F);
    REQUIRE(world.hill()->center.y==11.5F);
    REQUIRE(world.hill()->movesAt==0);

    auto isolated=openArena();
    isolated.spawns={{0,{4,4}},{1,{20,20}}};
    isolated.obstacles={{0,{11,0},{13,24}}};
    isolated.hillPoints={{7,7}};
    REQUIRE_THROWS_AS(World(hillRules(),isolated),std::invalid_argument);
    REQUIRE_NOTHROW(World(MatchRules{},isolated));
}

TEST_CASE("Every AI difficulty wins a hill match on every bundled arena", "[objectives][ai]")
{
    for (const auto* map:maps)
    {
        const auto arena=loadArena(std::filesystem::path(SNOWSTORM_TEST_DATA_DIR)/"maps"/map);
        for (const auto difficulty:{ComputerDifficulty::Easy,ComputerDifficulty::Normal,ComputerDifficulty::Hard})
        {
            auto rules=hillRules();
            rules.scoreLimit=10;
            rules.presentDrops=true;
            World world(rules,arena);
            ComputerPlayer ai(difficulty);
            while (world.result()==MatchResult::Playing)
            {
                const auto cmd=ai.update(world,1);
                world.step({Vector2{},cmd.movement},{false,cmd.throwPressed},{false,cmd.buildPressed},
                           {Vector2{},cmd.aim},{false,true},{false,cmd.slidePressed});
            }
            INFO(map);
            INFO(static_cast<int>(difficulty));
            REQUIRE(world.result()==MatchResult::Player2);
            REQUIRE(world.players()[1].score==rules.scoreLimit);
        }
    }
}

namespace
{
MatchRules flagRules()
{
    return {2,180*ticksPerSecond,SlideBalance::Classic,WeatherMode::Clear,0,
            MatchMode::CaptureTheFlag,false,19};
}

void runTo(World& world, std::size_t slot, Vector2 goal)
{
    for (int step=0;step<90 && world.result()==MatchResult::Playing;++step)
    {
        const auto pos=world.players()[slot].position;
        if (std::hypot(pos.x-goal.x,pos.y-goal.y)<.1F) return;
        std::array<Vector2,maxPlayers> move{};
        move[slot]=toward(pos,goal);
        world.step(move);
    }
    REQUIRE(world.result()!=MatchResult::Playing);
}
}

TEST_CASE("Flag presets persist across player counts and reject inaccessible bases","[ctf]")
{
    auto settings=parseSettings(R"({"version":1,"match_mode":"capture-the-flag"})");
    REQUIRE(settings.mode==MatchMode::CaptureTheFlag);
    REQUIRE_FALSE(settings.matchRules().presentDrops);
    CHECK(settings.scoreLimit==3);
    CHECK(matchPreset(settings)==MatchPreset::Standard);
    applyMatchPreset(settings,MatchPreset::Quick);
    changePlayerCount(settings,4);
    CHECK(settings.scoreLimit==2);
    CHECK(settings.durationSeconds==180);
    changeMatchMode(settings,MatchMode::KingOfTheHill);
    CHECK(settings.scoreLimit==15);
    changeMatchMode(settings,MatchMode::CaptureTheFlag);
    CHECK(settings.scoreLimit==2);
    auto arena=openArena();
    arena.obstacles={{0,{12,0},{13,24}}};
    REQUIRE_THROWS_AS(World(flagRules(),arena),std::invalid_argument);
    arena=openArena();
    arena.spawns[1].position={12,12};
    REQUIRE_THROWS_AS(World(flagRules(),arena),std::invalid_argument);
}

TEST_CASE("Both stolen flags block scoring until a return","[ctf]")
{
    auto rules=flagRules();
    rules.duration=150;
    World world(rules,openArena());
    for (int i=0;i<30;++i) world.step({Vector2{1,0},Vector2{-1,0}});
    REQUIRE(world.flags()[0].carrier==1);
    REQUIRE(world.flags()[1].carrier==0);
    for (int i=0;i<30;++i) world.step({Vector2{-1,0},Vector2{1,0}});
    CHECK(world.teamScore(0)==0);
    CHECK(world.teamScore(1)==0);
    wait(world,rules.duration);
    CHECK(world.result()==MatchResult::Draw);
    CHECK(world.endReason()==MatchEnd::TimeLimit);
}

TEST_CASE("Knockout drops a flag for manual return or timed recovery","[ctf]")
{
    auto rules=flagRules();
    rules.playerCount=3;
    auto arena=openArena();
    arena.spawns.push_back({2,{13,14}});
    World world(rules,arena);
    runTo(world,0,{15,12});
    REQUIRE(world.flags()[1].carrier==0);
    runTo(world,0,{13,12});
    for (int i=0;i<3;++i)
    {
        aimAtOpponent(world,1);
        untilHit(world,0);
        if (i<2) wait(world,world.players()[1].throwReady);
    }
    REQUIRE(world.players()[0].health==0);
    const auto deadline=world.tick()+World::flagReturnDelay;
    REQUIRE(world.flags()[1].returnAt==deadline);
    CHECK_FALSE(world.flags()[1].carrier);
    CHECK(world.players()[1].score==0);
    SECTION("A teammate can complete the run")
    {
        runTo(world,2,{13,12});
        REQUIRE(world.flags()[1].carrier==2);
        REQUIRE(world.flags()[1].returnAt==0);
        runTo(world,2,{11,12});
        REQUIRE(world.teamScore(0)==1);
        CHECK(world.players()[2].score==1);
        CHECK(world.flags()[1].atHome());
    }
    SECTION("Returning the flag by touch")
    {
        runTo(world,1,{13,12});
        REQUIRE(world.flags()[1].atHome());
    }
    SECTION("Nobody touches the flag")
    {
        wait(world,world.players()[0].respawnAt);
        CHECK(world.players()[0].position.x==11);
        wait(world,deadline-1);
        CHECK_FALSE(world.flags()[1].atHome());
        world.step({});
        CHECK(world.flags()[1].atHome());
        CHECK(world.flags()[1].position.x==15);
    }
}

TEST_CASE("Team captures combine across slots and friendly shots pass through allies","[ctf]")
{
    for (std::size_t count:{3,4})
    {
        auto rules=flagRules();
        rules.playerCount=count;
        auto arena=openArena();
        arena.spawns.push_back({2,{13,12}});
        arena.spawns.push_back({3,{15,15}});
        World world(rules,arena);
        aimAtOpponent(world,0);
        untilHit(world,1);
        CHECK(world.players()[2].health==3);
        CHECK(world.players()[1].health==2);
        runTo(world,2,{15,12});
        runTo(world,2,{11,12});
        REQUIRE(world.teamScore(0)==1);
        REQUIRE(world.flags()[1].atHome());
        CHECK(world.players()[0].score==0);
        CHECK(world.players()[2].score==1);
        CHECK(matchPointMask(world)==5);
        auto timeout=world;
        wait(timeout,rules.duration);
        CHECK(timeout.result()==MatchResult::TeamA);
        CHECK(timeout.endReason()==MatchEnd::TimeLimit);
        runTo(world,0,{15,12});
        runTo(world,0,{11,12});
        REQUIRE(world.result()==MatchResult::TeamA);
        CHECK(world.endReason()==MatchEnd::ScoreLimit);
        CHECK(world.teamScore(0)==2);
        CHECK(world.players()[0].score==1);
        CHECK(world.stats().lastScoreChange==world.tick());
        CHECK(matchPointMask(world)==0);
    }
}

TEST_CASE("Every AI difficulty steals and scores on every bundled arena","[ctf][ai]")
{
    for (const auto* map:maps)
    {
        const auto arena=loadArena(std::filesystem::path(SNOWSTORM_TEST_DATA_DIR)/"maps"/map);
        for (const auto difficulty:{ComputerDifficulty::Easy,ComputerDifficulty::Normal,ComputerDifficulty::Hard})
        {
            INFO(map);
            INFO(difficultyName(difficulty));
            World world(flagRules(),arena);
            ComputerPlayer ai(difficulty);
            while (world.result()==MatchResult::Playing)
            {
                const auto cmd=ai.update(world,1);
                world.step({Vector2{},cmd.movement},{false,cmd.throwPressed},{false,cmd.buildPressed},
                           {Vector2{},cmd.aim},{false,true},{false,cmd.slidePressed});
            }
            REQUIRE(world.result()==MatchResult::TeamB);
            REQUIRE(world.teamScore(1)==2);
        }
    }
}
