#include "snowstorm/data/MatchLog.hpp"
#include "snowstorm/simulation/MatchAwards.hpp"
#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>
#include <fstream>

namespace
{
using namespace snowstorm;
Arena recapArena()
{
    auto arena=defaultArena();
    arena.props.clear();
    arena.spawns={{1,{11,12}},{2,{15,12}},{3,{5,5}},{4,{19,19}}};
    arena.hillPoints={{12,12}};
    return arena;
}

void fire(World& world, bool dodge=false)
{
    world.step({}, {true,false}, {}, {{{1,0},{-1,0}}}, {true,true}, {false,dodge});
    for (Tick i=1;i<World::throwCooldown;++i) world.step({});
}
}

TEST_CASE("Recap records accepted combat and mode objectives for two to four slots", "[recap]")
{
    for (const auto mode:{MatchMode::FreeForAll,MatchMode::KingOfTheHill,MatchMode::LastSnowmanStanding,MatchMode::CaptureTheFlag})
    for (std::size_t count=2;count<=4;++count)
    {
        if (!validPlayerCount(mode,count)) continue;
        CAPTURE(static_cast<int>(mode),count);
        MatchRules rules;
        rules.mode=mode;
        rules.playerCount=count;
        rules.presentDrops=true;
        const auto arena=recapArena();
        World world(rules,arena);
        fire(world,true);
        const auto& stats=world.stats().players;
        CHECK(stats[0].throws==1);
        CHECK(stats[0].hits==0);
        CHECK(stats[1].dodges==1);
        for (int i=0;i<30;++i) world.step({});
        // P2 slid left in the lane, so another shot still meets them.
        for (int shot=0;shot<3;++shot) fire(world);
        CHECK(stats[0].throws==4);
        CHECK(stats[0].hits==3);
        CHECK(stats[0].accuracy()==.75);
        CHECK(stats[0].knockouts==1);
        CHECK(stats[1].knockedOut==1);
        CHECK((stats[0].captureTicks>0)==(mode==MatchMode::KingOfTheHill));
        CHECK((stats[1].survivalTicks>0)==(mode==MatchMode::LastSnowmanStanding));
        if (mode==MatchMode::LastSnowmanStanding)
        {
            CHECK(world.result()==MatchResult::Playing);
            CHECK(world.players()[1].lives==2);
            CHECK(world.players()[1].respawnAt>world.tick());
        }

        World gifts(rules,arena);
        while (gifts.tick()<World::presentInterval) gifts.step({});
        REQUIRE(gifts.present());
        const auto target=gifts.present()->center;
        const auto kind=gifts.present()->kind;
        while (gifts.present() && gifts.tick()<World::presentInterval*2)
        {
            const auto p=gifts.players()[0].position;
            gifts.step({Vector2{target.x-p.x,target.y-p.y},{}});
        }
        unsigned collected=0;
        for (const auto& player:gifts.stats().players)
            collected+=player.powers[static_cast<std::size_t>(kind)-1];
        CHECK(collected==1);
        gifts=World(rules,arena);
        for (const auto& player:gifts.stats().players) CHECK(player.presents()==0);

        // These are the same World replacements used by rematch and applied setup.
        world=World(rules,arena);
        CHECK(world.stats().players[0].throws==0);
        CHECK(world.stats().players[1].dodges==0);
        CHECK(world.stats().players[1].survivalTicks==0);
        rules.mode=MatchMode::FreeForAll;
        world=World(rules,arena);
        CHECK(world.stats().players[0].captureTicks==0);
        CHECK(world.stats().players[0].presents()==0);
    }
}

TEST_CASE("Awards skip positive ties and preserve category order", "[recap]")
{
    World world({},recapArena());
    world.step({}, {}, {true,true}, {{{1,0},{1,0}}}, {true,true});
    REQUIRE(world.stats().players[0].walls==1);
    REQUIRE(world.stats().players[1].walls==1);
    CHECK(matchAwards(world).empty());
    while (world.tick()<world.players()[0].buildReady) world.step({});
    world.step({}, {}, {true,false}, {{{0,1},{}}}, {true,false});
    const auto awards=matchAwards(world);
    REQUIRE(world.stats().players[0].walls==2);
    REQUIRE(awards.size()==1);
    CHECK(awards[0].title=="BUILDER");
    CHECK(awards[0].slot==0);
}

TEST_CASE("Match logging is opt-in and writes one readable JSON line per append", "[recap]")
{
    const auto path=std::filesystem::current_path()/"recap-test-matches.jsonl";
    const auto settingsPath=std::filesystem::current_path()/"recap-test-settings.json";
    struct Cleanup
    {
        std::filesystem::path log,settings;
        ~Cleanup()
        {
            std::error_code error;
            std::filesystem::remove(log,error);
            std::filesystem::remove(settings,error);
        }
    } cleanup{path,settingsPath};
    std::filesystem::remove(path);
    auto settings=parseSettings(R"({"version":1,"score_limit":5})");
    CHECK_FALSE(settings.matchLog);
    auto rules=settings.matchRules();
    rules.duration=1;
    World world(rules,recapArena());
    const MatchInputKinds inputs{"keyboard","controller"};
    CHECK(appendMatchLog(path,world,settings,inputs,"test",true));
    CHECK_FALSE(std::filesystem::exists(path));
    world.step({}, {true,false});
    CHECK(appendMatchLog(path,world,settings,inputs,"test",settings.matchLog));
    CHECK_FALSE(std::filesystem::exists(path));
    settings.matchLog=true;
    saveSettings(settingsPath,settings);
    CHECK(loadSettings(settingsPath).matchLog);
    CHECK(accessibilitySettings(Settings{},settings).matchLog);
    for (int n=0;n<2;++n) REQUIRE(appendMatchLog(path,world,settings,inputs,"test",true));
    CHECK_FALSE(appendMatchLog(path/"matches.jsonl",world,settings,inputs,"test",true));
    std::ifstream file(path);
    std::string line;
    for (int n=0;n<2;++n)
    {
        REQUIRE(std::getline(file,line));
        const auto json=nlohmann::json::parse(line);
        CHECK(json.at("end_reason")=="time_limit");
        CHECK(json.at("duration_ticks")==1);
        CHECK(json.at("winner_slot").is_null());
        CHECK(json.at("build_version")=="test");
        CHECK(json.at("players").at(0).at("input")=="keyboard");
        CHECK(json.at("players").at(0).at("throws")==1);
        CHECK_FALSE(json.at("players").at(0).contains("name"));
    }
    CHECK_FALSE(std::getline(file,line));
    file.close();

    changeMatchMode(settings,MatchMode::CaptureTheFlag);
    applyMatchPreset(settings,MatchPreset::Quick);
    saveSettings(settingsPath,settings);
    const auto saved=loadSettings(settingsPath);
    REQUIRE(saved.mode==MatchMode::CaptureTheFlag);
    CHECK(matchPreset(saved)==MatchPreset::Quick);
    rules=saved.matchRules();
    rules.scoreLimit=1;
    World flags(rules,recapArena());
    for (int i=0;i<30;++i) flags.step({Vector2{1,0},{}});
    for (int i=0;i<30;++i) flags.step({Vector2{-1,0},{}});
    std::filesystem::remove(path);
    REQUIRE(appendMatchLog(path,flags,saved,inputs,"test",true));
    std::ifstream log(path);
    const auto record=nlohmann::json::parse(log);
    CHECK(record.at("mode")=="capture_the_flag");
    CHECK(record.at("winner_slot").is_null());
    CHECK(record.at("winner_team")=="A");
    CHECK(record.at("team_scores").at("A")==1);
    CHECK(record.at("players").at(1).at("team")=="B");
}
