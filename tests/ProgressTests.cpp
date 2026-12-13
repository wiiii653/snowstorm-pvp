#include <catch2/generators/catch_generators.hpp>
#include "AudioDirector.hpp"
#include "PlayerSprite.hpp"
#include "LocalProgress.hpp"
#include "LocalPlay.hpp"
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <fstream>
#include <nlohmann/json.hpp>

namespace
{
using namespace snowstorm;
struct Files
{
    std::filesystem::path dir=std::filesystem::temp_directory_path()/
        ("snowstorm-progress-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ~Files() { std::error_code ec; std::filesystem::remove_all(dir,ec); }
};
Arena course()
{
    auto arena=defaultArena();
    arena.props.clear();
    arena.spawns={{0,{11,12}},{1,{15,12}},{2,{13,12}},{3,{15,15}}};
    arena.hillPoints={{11,12}};
    return arena;
}
}

TEST_CASE("Only live human finishers get recap totals in each mode","[progress]")
{
    Careers careers{};
    Settings settings;
    settings.opponent=Opponent::Computer;
    for (const auto mode:{MatchMode::FreeForAll,MatchMode::LastSnowmanStanding,MatchMode::KingOfTheHill,MatchMode::CaptureTheFlag})
    {
        const auto m=static_cast<std::size_t>(mode);
        MatchRules rules;
        rules.mode=mode;
        rules.duration=100;
        World world(rules,course());
        CareerTracker tracker;
        REQUIRE(finishMatch(careers,world,settings,tracker,true).empty());
        while (world.result()==MatchResult::Playing)
        {
            world.step({},{world.tick()<45,false},{},{{{1,0},{-1,0}}},{true,true});
            tracker.observe(world);
        }
        REQUIRE(finishMatch(careers,world,settings,tracker,false).empty());
        REQUIRE(careers[0].played[m]==0);
        const auto changes=finishMatch(careers,world,settings,tracker,true);
        CHECK(careers[0].played[m]==1);
        CHECK(careers[1].played[m]==0);
        CHECK(careers[0].won[m]==(mode==MatchMode::CaptureTheFlag ? 0 : 1));
        CHECK(tracker.extras[0].bestHits==3);
        CHECK(tracker.extras[1].damaged);
        CHECK_FALSE(tracker.extras[0].damaged);
        CHECK(std::count_if(changes.begin(),changes.end(),[](Unlock u){return u.trophy==0;})==
              (mode==MatchMode::FreeForAll ? 1 : 0));
    }
    CHECK(careers[0].hits==12);
    CHECK(careers[0].throws==12);
    CHECK(careers[0].knockouts==4);
    CHECK(careers[0].hillTicks==100);
    CHECK(careers[0].ticks==400);
    CHECK(careers[0].bestWins==3);
    CHECK(careers[0].streak==0);
    CHECK(careers[0].flawless==1);
}

TEST_CASE("CTF awards team wins but only the carrier gets the capture","[progress]")
{
    MatchRules rules;
    rules.mode=MatchMode::CaptureTheFlag;
    rules.playerCount=4;
    rules.scoreLimit=1;
    World world(rules,course());
    CareerTracker tracker;
    for (int i=0;i<60 && world.result()==MatchResult::Playing;++i)
    {
        world.step({Vector2{},Vector2{},Vector2{i<15 ? 1.F : -1.F,0},Vector2{}});
        tracker.observe(world);
    }
    REQUIRE(world.result()==MatchResult::TeamA);
    Careers c{};
    Settings s;
    s.slotTypes[3]=Opponent::Computer;
    finishMatch(c,world,s,tracker,true);
    CHECK(c[0].won[3]==1);
    CHECK(c[2].won[3]==1);
    CHECK(c[1].won[3]==0);
    CHECK(c[3].played[3]==0);
    CHECK(c[0].captures==0);
    CHECK(c[2].captures==1);
    CHECK(c[1].returns==0);
}

TEST_CASE("Trophy thresholds use best single rounds and unique masks","[progress]")
{
    Career c;
    c.hillTicks=120*ticksPerSecond;
    c.bestHill=60*ticksPerSecond-1;
    c.maps=15;
    c.weather=7;
    c.bestHits=9;
    c.won={3,1,1,0};
    for (int i:{4,11,13,14,16}) CHECK_FALSE(trophies(c)[i].earned());
    ++c.bestHill;
    c.maps|=16;
    CHECK_FALSE(trophies(c)[14].earned());
    c.maps|=224;
    c.weather|=8;
    ++c.bestHits;
    ++c.won[3];
    for (int i:{4,11,13,14,16}) CHECK(trophies(c)[i].earned());
    CHECK_FALSE(trophies(c)[5].earned());
    CHECK_FALSE(trophies(c)[12].earned());
}

TEST_CASE("Career JSON is versioned, atomic and retains a valid backup","[progress]")
{
    Files files;
    const auto path=files.dir/"progress.json";
    auto c=loadProgress(path);
    REQUIRE(c[3].ticks==0);
    c[3].ticks=50;
    REQUIRE(saveProgress(path,c));
    c[3].ticks=60;
    REQUIRE(saveProgress(path,c));
    CHECK(loadProgress(path)[3].ticks==60);
    std::ofstream(path)<<"{";
    CHECK(loadProgress(path)[3].ticks==50);
    REQUIRE(saveProgress(path,c));
    std::ofstream(path)<<R"({"version":999})";
    CHECK(loadProgress(path)[3].ticks==50);
    std::ofstream(path.string()+".bak")<<"null";
    CHECK(loadProgress(path)[3].ticks==0);
    CHECK_FALSE(saveProgress(path/"blocked",c));
}

TEST_CASE("Legacy profiles skip locks and duplicate outfits, then equip, reload and reset one slot","[progress]")
{
    Files files;
    const auto path=files.dir/"settings.json";
    auto s=parseSettings(R"({"version":1,"players":[{"name":"FROST"}]})");
    LocalProgress p(path);
    cycleReward(s,p.careers[0],0,2,-1);
    REQUIRE(s.players[0].colorId==5);
    cycleReward(s,p.careers[0],0,5,1);
    CHECK(s.players[0].trailId==0);
    auto& c=p.careers[0];
    c.played[0]=c.won[0]=c.bestWins=3;
    c.hits=c.projectiles=5;
    p.careers[1].ticks=20;
    cycleReward(s,c,0,2,1);
    cycleReward(s,c,0,3,-1);
    cycleReward(s,c,0,5,1);
    cycleReward(s,c,0,6,1);
    REQUIRE(saveProgress(p.path,p.careers));
    saveSettings(path,s);
    auto loaded=loadSettings(path);
    LocalProgress again(path);
    enforceUnlocks(loaded,again.careers);
    const auto& player=loaded.players[0];
    CHECK(player.colorId==6);
    CHECK(player.hatId==3);
    CHECK(player.trailId==1);
    CHECK(player.podiumId==1);
    REQUIRE(again.erase());
    enforceUnlocks(loaded,again.careers);
    CHECK(player.colorId<6);
    CHECK(player.colorId!=loaded.players[1].colorId);
    CHECK(player.hatId+player.trailId+player.podiumId==0);
    CHECK(player.name=="FROST");
    CHECK(loadProgress(p.path)[1].ticks==20);
}

TEST_CASE("Trophy links and reset confirmation share keyboard and pad commands","[progress]")
{
    LocalMenu menu;
    MenuCommand confirm{0,0,true};
    menu.selected=7;
    CHECK(menu.input(confirm)==MenuAction::Trophy);
    menu.show(LocalScreen::Players);
    menu.selected=7;
    CHECK(menu.input(confirm)==MenuAction::Trophy);
    menu.show(LocalScreen::Trophy);
    CHECK(menu.input({0,-1})==MenuAction::None);
    CHECK(menu.selected==6);
    CHECK(menu.input({1})==MenuAction::NextValue);
    menu.show(LocalScreen::Accessibility);
    menu.selected=LocalMenu::accessibilityRows-1;
    CHECK(menu.input(confirm)==MenuAction::Reset);
    menu.show(LocalScreen::Reset);
    CHECK(menu.input(confirm)==MenuAction::Cancel);
    CHECK(menu.input({0,1})==MenuAction::None);
    CHECK(menu.input(confirm)==MenuAction::Erase);
}

TEST_CASE("A dropped flag credits a defender only on a manual return","[progress]")
{
    MatchRules rules;
    rules.mode=MatchMode::CaptureTheFlag;
    World world(rules,course());
    CareerTracker tracker;
    for (int i=0;i<45;++i)
    {
        world.step({Vector2{i<30 ? 1.F : -1.F,0},{}});
        tracker.observe(world);
    }
    REQUIRE(world.flags()[1].carrier==0);
    for (int i=0;i<45;++i)
    {
        world.step({},{false,true},{},{{{1,0},{-1,0}}},{true,true});
        tracker.observe(world);
    }
    REQUIRE(world.flags()[1].returnAt>world.tick());
    const bool manual=GENERATE(true,false);
    for (Tick i=0;i<World::flagReturnDelay && !world.flags()[1].atHome();++i)
    {
        world.step({Vector2{},Vector2{manual ? -1.F : 0.F,0}});
        tracker.observe(world);
    }
    REQUIRE(world.flags()[1].atHome());
    CHECK(tracker.extras[1].returns==(manual ? 1 : 0));
}

TEST_CASE("Trophy cue is opt-in only on the final tick","[progress]")
{
    MatchRules rules;
    rules.duration=2;
    World world(rules,course());
    const auto count=[](const auto& events) {
        return std::count_if(events.begin(),events.end(),[](auto e){return e.cue==Cue::Trophy;});
    };
    AudioFrame first(world);
    world.step({});
    CHECK(count(matchSounds(first,world,true))==0);
    AudioFrame last(world);
    world.step({});
    CHECK(count(matchSounds(last,world))==0);
    CHECK(count(matchSounds(last,world,true))==1);
}

TEST_CASE("Earned coat midtones bracket the base coats in greyscale","[progress]")
{
    const auto luma=[](unsigned rgb) {
        return (2126*(rgb>>16)+7152*((rgb>>8)&255)+722*(rgb&255))/10000;
    };
    using playerSprite::palettes;
    for (std::size_t i=0;i<6;++i)
    {
        CHECK(luma(palettes[6][0])>luma(palettes[i][0])+30);
        CHECK(luma(palettes[7][0])+30<luma(palettes[i][0]));
    }
}

TEST_CASE("Snow Tour records all eight distinct arenas and survives saves", "[progress]")
{
    Files files;
    const auto path=files.dir/"progress.json";
    Careers careers{};
    MatchRules rules;
    rules.duration=1;
    for (const auto* id:{"custom","frosty-crossroads","frosty-clearing","polar-loop","snowfort-courtyard",
                         "split-ridge","frozen-harbor","frozen-harbor","candy-cane-village","workshop-yard"})
    {
        auto arena=std::string_view(id)=="custom" ? course() :
            loadArena(std::filesystem::path(SNOWSTORM_TEST_DATA_DIR)/"maps"/(std::string(id)+".json"));
        if (std::string_view(id)=="custom") arena.id=id;
        World world(rules,arena);
        world.step({});
        const auto unlocks=finishMatch(careers,world,Settings{},CareerTracker{},true);
        const bool last=arena.id=="workshop-yard";
        CHECK(std::any_of(unlocks.begin(),unlocks.end(),[](Unlock u){ return u.slot==0 && u.trophy==14; })==last);
        REQUIRE(saveProgress(path,careers));
        careers=loadProgress(path);
        CHECK(trophies(careers[0])[14].earned()==last);
    }
    CHECK(careers[0].maps==255);
}

TEST_CASE("Legacy Snow Tour awards survive migration without adding visits", "[progress]")
{
    Files files;
    const auto path=files.dir/"progress.json";
    Careers careers{};
    careers[0].maps=31;
    careers[1].maps=30;
    REQUIRE(saveProgress(path,careers));
    auto json=nlohmann::json::parse(std::ifstream(path));
    json["version"]=1;
    for (auto& profile:json["profiles"]) profile.erase("legacyTour");
    std::ofstream(path)<<json;
    careers=loadProgress(path);
    REQUIRE(saveProgress(path,careers));
    careers=loadProgress(path);
    CHECK(careers[0].maps==31);
    CHECK(trophies(careers[0])[14].earned());
    CHECK_FALSE(trophies(careers[1])[14].earned());
}
