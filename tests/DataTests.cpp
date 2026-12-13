#include "snowstorm/data/Files.hpp"
#include "ArenaPreview.hpp"
#include "PlayerSprite.hpp"
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <limits>

namespace
{
using namespace snowstorm;
using J=nlohmann::json;
const std::filesystem::path maps=std::filesystem::path(SNOWSTORM_TEST_DATA_DIR)/"maps";
J project()
{
    std::ifstream file(maps/"frosty-crossroads.ldtk");
    return J::parse(file);
}
struct TemporaryDirectory
{
    std::filesystem::path path=std::filesystem::temp_directory_path()/
        ("snowstorm-data-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    TemporaryDirectory() { std::filesystem::create_directories(path); }
    ~TemporaryDirectory() { std::error_code ignored; std::filesystem::remove_all(path,ignored); }
};
}
TEST_CASE("Tutorial stars migrate, round trip and reject out of range masks","[training]")
{
    TemporaryDirectory dir;
    auto settings=parseSettings(R"({"version":1})");
    REQUIRE(settings.tutorialStars==0);
    settings.tutorialStars=165;
    saveSettings(dir.path/"stars.json",settings);
    REQUIRE(loadSettings(dir.path/"stars.json").tutorialStars==165);
    REQUIRE_THROWS(parseSettings(R"({"version":1,"tutorial_stars":256})"));
    REQUIRE_THROWS(parseSettings(R"({"version":1,"tutorial_stars":-1})"));
}

TEST_CASE("Arena validation rejects unsafe geometry and sorts stable IDs", "[maps]")
{
    auto arena=defaultArena();
    arena.obstacles={{1,{10,10},{14,14}}}; // Explicit geometry validation fixture.
    SECTION("Stable spawn ordering")
    {
        std::reverse(arena.spawns.begin(),arena.spawns.end());
        World world({},arena);
        REQUIRE(world.players()[0].position.x==4);
        REQUIRE(world.players()[1].position.x==20);
        return;
    }
    SECTION("Overlapping cover") { arena.obstacles.push_back({2,{11,11},{15,15}}); }
    SECTION("Duplicate IDs") { arena.spawns[1].id=0; }
    SECTION("Spawn inside cover") { arena.spawns[0].position={12,12}; }
    SECTION("Spawn footprint outside") { arena.spawns[0].position={0,4}; }
    SECTION("Overlapping spawns") { arena.spawns[1].position={4.1F,4}; }
    SECTION("Nonfinite bounds") { arena.obstacles[0].maximum.x=std::numeric_limits<float>::infinity(); }
    SECTION("Wrong size") { arena.width=25; }
    REQUIRE_THROWS(validateArena(arena));
}
TEST_CASE("Native and editable LDtk crossroads maps load the same cover", "[maps][ldtk]")
{
    const auto native=loadArena(maps/"frosty-crossroads.json");
    const auto editable=loadArena(maps/"frosty-crossroads.ldtk");
    REQUIRE(native.obstacles.empty());
    REQUIRE(editable.obstacles.size()==native.obstacles.size());
    for (const auto& a:native.obstacles)
        REQUIRE(std::any_of(editable.obstacles.begin(),editable.obstacles.end(),[&](const auto& b) {
            return a.minimum.x==b.minimum.x && a.minimum.y==b.minimum.y &&
                a.maximum.x==b.maximum.x && a.maximum.y==b.maximum.y;
        }));
    REQUIRE(editable.spawns.size()==4);
    REQUIRE(editable.spawns[0].position.x==4.5F); // LDtk markers occupy cell centers.
    World world({},editable);
    REQUIRE(world.players()[0].position.x==4.5F);
}
TEST_CASE("LDtk importer rejects unsupported or ambiguous maps", "[maps][ldtk]")
{
    auto root=project();
    SECTION("External levels") { root["externalLevels"]=true; }
    SECTION("Ambiguous level") { root["levels"].push_back(root["levels"][0]); }
    SECTION("Missing layer") { root["levels"][0]["layerInstances"].erase(0); }
    SECTION("Unknown collision value") { root["levels"][0]["layerInstances"][1]["intGridCsv"][0]=2; }
    SECTION("Offset layer") { root["levels"][0]["layerInstances"][0]["__pxTotalOffsetX"]=16; }
    SECTION("Bad spawn ID") { root["levels"][0]["layerInstances"][0]["entityInstances"][0]["fieldInstances"][0]["__value"]="zero"; }
    REQUIRE_THROWS(parseArena(root.dump()));
}
TEST_CASE("LDtk level selection and native export round trip", "[maps][ldtk]")
{
    auto root=project();
    auto second=root["levels"][0]; second["identifier"]="Other";
    root["levels"].push_back(second);
    auto arena=parseArena(root.dump(),"Other");
    REQUIRE(arena.id=="other");
    REQUIRE_THROWS(parseArena(root.dump(),"Missing"));
    TemporaryDirectory temporary;
    const auto path=temporary.path/"export.json";
    saveArena(path,arena);
    auto restored=loadArena(path);
    REQUIRE(restored.id==arena.id);
    REQUIRE(restored.spawns[1].position.y==arena.spawns[1].position.y);
    REQUIRE(restored.obstacles.size()==arena.obstacles.size());
}
TEST_CASE("Settings defaults overrides and invalid values are explicit", "[settings]")
{
    const auto defaults=parseSettings(R"({"version":1})");
    REQUIRE(defaults.matchRules().scoreLimit==10);
    REQUIRE(defaults.matchRules().duration==9000);
    REQUIRE(defaults.opponent==Opponent::Human);
    REQUIRE(defaults.keyboardAutoFire);
    REQUIRE(defaults.slideBalance==SlideBalance::Classic);
    REQUIRE(defaults.matchRules().slideCooldownTicks()==90);
    const auto tactical=parseSettings(R"({"version":1,"slide_balance":"tactical","keyboard_auto_fire":false})");
    REQUIRE(tactical.matchRules().slideCooldownTicks()==150);
    REQUIRE(tactical.matchRules().slideRapidShots()==1);
    REQUIRE_FALSE(tactical.keyboardAutoFire);
    REQUIRE_THROWS(parseSettings(R"({"version":1,"slide_balance":"unknown"})"));
    REQUIRE_THROWS(parseSettings(R"({"version":1,"slide_balance":true})"));
    REQUIRE_THROWS(parseSettings(R"({"version":1,"keyboard_auto_fire":1})"));
    REQUIRE(parseSettings(R"({"version":1,"opponent":"computer"})").opponent==Opponent::Computer);
    REQUIRE_THROWS(parseSettings(R"({"version":1,"opponent":"unknown"})"));
    REQUIRE_THROWS(parseSettings(R"({"version":1,"opponent":true})"));
    const auto custom=parseSettings(R"({"version":1,"score_limit":3,"duration_seconds":60,"movement_deadzone":0.3,"animations":false})");
    REQUIRE(custom.matchRules().scoreLimit==3);
    REQUIRE(custom.matchRules().duration==1800);
    REQUIRE_FALSE(custom.animations);
    REQUIRE(custom.screenShake);
    REQUIRE_THROWS(parseSettings(R"({"version":1,"screen_shake":1})"));
    for (const auto* invalid:{R"({"version":2})",R"({"version":1,"score_limit":0})",
        R"({"version":1,"aim_deadzone":0.7})",R"({"version":1,"pixel_scale":1.5})",
        R"({"version":1,"duration_seconds":-30})",R"({"version":1,"animations":1})",
        R"({"version":1,"map":""})",R"({"version":1,"score_limit":99999999999999999999})"})
        REQUIRE_THROWS(parseSettings(invalid));
}
TEST_CASE("Settings replacement round trips and invalid saves preserve the file", "[settings]")
{
    TemporaryDirectory temporary;
    const auto path=temporary.path/"config"/"settings.json";
    Settings settings;
    saveSettings(path,settings);
    settings.scoreLimit=7; settings.movementDeadzone=.35F; settings.animations=false; settings.level="Other";
    settings.screenShake=false;
    settings.opponent=Opponent::Computer;
    settings.slideBalance=SlideBalance::Tactical;
    settings.keyboardAutoFire=false;
    settings.weather=WeatherMode::Blizzard;
    settings.weatherSeed=1234;
    saveSettings(path,settings);
    REQUIRE(loadSettings(path).scoreLimit==7);
    REQUIRE(loadSettings(path).opponent==Opponent::Computer);
    REQUIRE(loadSettings(path).slideBalance==SlideBalance::Tactical);
    REQUIRE_FALSE(loadSettings(path).keyboardAutoFire);
    REQUIRE(loadSettings(path).weather==WeatherMode::Blizzard);
    REQUIRE(loadSettings(path).weatherSeed==1234);
    REQUIRE(loadSettings(path).matchRules().weather==WeatherMode::Blizzard);
    REQUIRE(loadSettings(path).matchRules().weatherSeed==1234);
    REQUIRE(loadSettings(path).level=="Other");
    REQUIRE(loadSettings(path).movementDeadzone==Catch::Approx(.35F));
    REQUIRE_FALSE(loadSettings(path).animations);
    REQUIRE_FALSE(loadSettings(path).screenShake);
    settings.pixelScale=0;
    REQUIRE_THROWS(saveSettings(path,settings));
    REQUIRE(loadSettings(path).pixelScale==2);
    REQUIRE(std::distance(std::filesystem::directory_iterator(path.parent_path()),std::filesystem::directory_iterator{})==1);
}

TEST_CASE("Legacy playback preferences survive a settings round trip", "[settings][replay]")
{
    TemporaryDirectory temporary;
    const auto path=temporary.path/"settings.json";
    std::ofstream(path)<<R"({"version":1,"animations":false,"ui_scale":2})";
    const auto legacy=loadSettings(path);
    saveSettings(path,legacy);
    const auto restored=loadSettings(path);
    REQUIRE_FALSE(restored.animations);
    REQUIRE(restored.uiScale==2);
    REQUIRE_FALSE(restored.matchLog);
    REQUIRE(restored.playerCount==2);
}

TEST_CASE("Weather settings default to dynamic and strictly validate modes and seeds", "[settings][weather]")
{
    REQUIRE(parseSettings(R"({"version":1})").weather==WeatherMode::Dynamic);
    REQUIRE(Settings{}.matchRules().weather==WeatherMode::Dynamic);
    for (const auto* mode:{"dynamic","clear","rain","snow","blizzard"})
    {
        const auto settings=parseSettings(J{{"version",1},{"weather",mode},{"weather_seed",2147483647}}.dump());
        REQUIRE(validWeatherMode(settings.weather));
        REQUIRE(settings.weatherSeed==2147483647);
    }
    for (const auto* invalid:{R"({"version":1,"weather":"storm"})",R"({"version":1,"weather":1})",
                            R"({"version":1,"weather_seed":-1})",R"({"version":1,"weather_seed":1.5})",
                            R"({"version":1,"weather_seed":true})",R"({"version":1,"weather_seed":2147483648})"})
        REQUIRE_THROWS(parseSettings(invalid));
    auto invalid=Settings{};
    invalid.weather=static_cast<WeatherMode>(99);
    REQUIRE_THROWS(validateSettings(invalid));
    invalid=Settings{};
    invalid.weatherSeed=std::numeric_limits<std::uint32_t>::max();
    REQUIRE_THROWS(validateSettings(invalid));
}

TEST_CASE("Difficulty accessibility and bindings have strict backwards compatible settings", "[settings][accessibility]")
{
    const auto defaults=parseSettings(R"({"version":1})");
    REQUIRE(defaults.difficulty==ComputerDifficulty::Normal);
    REQUIRE(defaults.uiScale==1);
    REQUIRE(defaults.musicVolume==25);
    REQUIRE(defaults.effectsVolume==35);
    REQUIRE(defaults.keyboardBindings==defaultKeyboardBindings);
    REQUIRE(defaults.padBindings==defaultPadBindings);
    const auto custom=parseSettings(R"({"version":1,"ai_difficulty":"easy","ui_scale":2,"music_volume":0,"effects_volume":100,"keyboard_bindings":{"p1":{"throw":"SPACE"}},"controller_bindings":{"p2":{"throw":["Y"]}}})");
    REQUIRE(custom.difficulty==ComputerDifficulty::Easy);
    REQUIRE(custom.keyboardBindings[0][4]==KeyboardKey::Space);
    REQUIRE(custom.padBindings[1][0]==padBit(PadControl::Y));
    REQUIRE(custom.musicVolume==0);
    for (const auto* invalid:{
        R"({"version":1,"ai_difficulty":"expert"})",R"({"version":1,"ai_difficulty":1})",
        R"({"version":1,"ui_scale":3})",R"({"version":1,"music_volume":101})",
        R"({"version":1,"effects_volume":0.5})",R"({"version":1,"ui_scale":true})",
        R"({"version":1,"keyboard_bindings":{"p1":{"throw":"K"}}})",
        R"({"version":1,"keyboard_bindings":{"p1":{"throw":"M"}}})",
        R"({"version":1,"keyboard_bindings":{"p1":{"thow":"H"}}})",
        R"({"version":1,"keyboard_bindings":{"p3":{}}})",
        R"({"version":1,"controller_bindings":{"p1":{"throw":["RT"]}}})",
        R"({"version":1,"controller_bindings":{"p1":{"throw":[]}}})",
        R"({"version":1,"controller_bindings":{"p1":{"throw":["Y","Y"]}}})",
        R"({"version":1,"controller_bindings":{"p1":{"throw":["START"]}}})",
        R"({"version":1,"controller_bindings":{"p1":{"throw":"Y"}}})"})
        REQUIRE_THROWS(parseSettings(invalid));
    TemporaryDirectory temporary;
    const auto path=temporary.path/"access.json";
    auto saved=custom;
    saved.difficulty=ComputerDifficulty::Hard;
    saveSettings(path,saved);
    const auto restored=loadSettings(path);
    REQUIRE(restored.difficulty==ComputerDifficulty::Hard);
    REQUIRE(restored.uiScale==2);
    REQUIRE(restored.musicVolume==0);
    REQUIRE(restored.effectsVolume==100);
    REQUIRE(restored.keyboardBindings==saved.keyboardBindings);
    REQUIRE(restored.padBindings==saved.padBindings);
    saved.effectsVolume=-1;
    REQUIRE_THROWS(saveSettings(path,saved));
    REQUIRE(loadSettings(path).effectsVolume==100);
}

TEST_CASE("Display styles are optional, validated and saved through accessibility", "[settings][accessibility]")
{
    REQUIRE(parseSettings(R"({"version":1})").displayStyle==DisplayStyle::Arcade);
    REQUIRE(parseSettings(R"({"version":1})").screenShake);
    REQUIRE_THROWS(parseSettings(R"({"version":1,"display_style":"lcd"})"));
    REQUIRE_THROWS(parseSettings(R"({"version":1,"display_style":2})"));
    TemporaryDirectory temporary;
    const auto path=temporary.path/"display.json";
    Settings edited;
    for (auto style:{DisplayStyle::Clean,DisplayStyle::Arcade,DisplayStyle::CRT})
    {
        edited.displayStyle=style;
        edited.screenShake=false;
        saveSettings(path,accessibilitySettings(Settings{},edited));
        REQUIRE(loadSettings(path).displayStyle==style);
        REQUIRE_FALSE(loadSettings(path).screenShake);
    }
    edited.displayStyle=static_cast<DisplayStyle>(-1);
    REQUIRE_THROWS(validateSettings(edited));
}

TEST_CASE("Accessibility saves preserve match setup choices", "[settings][accessibility]")
{
    Settings active;
    active.map="polar-loop.json";
    active.scoreLimit=7;
    active.durationSeconds=120;
    active.opponent=Opponent::Computer;
    active.difficulty=ComputerDifficulty::Hard;
    active.slideBalance=SlideBalance::Tactical;
    active.weather=WeatherMode::Rain;
    active.weatherSeed=19;
    Settings edited;
    edited.uiScale=2;
    edited.musicVolume=0;
    edited.effectsVolume=80;
    edited.screenShake=false;
    (void)rebindKey(edited.keyboardBindings,0,4,KeyboardKey::Space);
    (void)rebindPad(edited.padBindings,1,0,PadControl::Y);
    const auto merged=accessibilitySettings(active,edited);
    REQUIRE(merged.map==active.map);
    REQUIRE(merged.scoreLimit==7);
    REQUIRE(merged.durationSeconds==120);
    REQUIRE(merged.difficulty==ComputerDifficulty::Hard);
    REQUIRE(merged.opponent==Opponent::Computer);
    REQUIRE(merged.slideBalance==SlideBalance::Tactical);
    REQUIRE(merged.weather==WeatherMode::Rain);
    REQUIRE(merged.weatherSeed==19);
    REQUIRE(merged.uiScale==2);
    REQUIRE(merged.musicVolume==0);
    REQUIRE(merged.effectsVolume==80);
    REQUIRE_FALSE(merged.screenShake);
    REQUIRE(merged.keyboardBindings==edited.keyboardBindings);
    REQUIRE(merged.padBindings==edited.padBindings);
    edited.uiScale=3;
    REQUIRE_THROWS(accessibilitySettings(active,edited));
    REQUIRE(active.uiScale==1);
}
TEST_CASE("Legacy outfit colors migrate and save as profiles", "[settings][style]")
{
    const auto defaults=parseSettings(R"({"version":1})");
    REQUIRE(defaults.players[0].colorId==0);
    REQUIRE(defaults.players[1].colorId==1);
    const auto custom=parseSettings(R"({"version":1,"outfits":{"p1":"green","p2":"pink"}})");
    REQUIRE(playerColorIds[custom.players[0].colorId]=="green");
    REQUIRE(playerColorIds[custom.players[1].colorId]=="pink");
    for (const auto* first:{"green","red","purple","pink"})
    {
        const auto migrated=parseSettings(J{{"version",1},{"outfits",{{"p1",first},{"p2","blue"}}}}.dump());
        REQUIRE(playerColorIds[migrated.players[0].colorId]==first);
        REQUIRE(playerColorIds[migrated.players[1].colorId]=="blue");
    }
    const auto both=parseSettings(R"({"version":1,"players":[{"colorId":"blue"}],"outfits":{"p1":"red"}})");
    REQUIRE(both.players[0].colorId==0);
    for (const auto* invalid:{
        R"({"version":1,"outfits":{"p1":"orange"}})",
        R"({"version":1,"outfits":{"p1":"red","p2":"red"}})",
        R"({"version":1,"outfits":{"p1":"teal"}})",
        R"({"version":1,"outfits":{"p3":"red"}})",
        R"({"version":1,"outfits":{"p1":2}})",
        R"({"version":1,"outfits":"red"})"})
        REQUIRE_THROWS(parseSettings(invalid));
    TemporaryDirectory temporary;
    const auto path=temporary.path/"style.json";
    saveSettings(path,custom);
    const auto stored=J::parse(std::ifstream(path));
    REQUIRE_FALSE(stored.contains("outfits"));
    REQUIRE(stored.at("players").at(0).at("colorId")=="green");
    REQUIRE(stored.at("players").at(1).at("colorId")=="pink");
    REQUIRE(loadSettings(path).players[1].colorId==custom.players[1].colorId);
}

TEST_CASE("Profile outfit saves preserve match and accessibility choices", "[settings][style]")
{
    Settings active;
    active.map="split-ridge.json";
    active.scoreLimit=4;
    active.opponent=Opponent::Computer;
    active.uiScale=2;
    active.musicVolume=10;
    auto edited=defaultPlayerProfiles;
    edited[0]={"HAT",5,2};
    const auto merged=profileSettings(active,edited);
    REQUIRE(merged.players[0].name=="HAT");
    REQUIRE(merged.players[0].colorId==5);
    REQUIRE(merged.players[0].hatId==2);
    REQUIRE(merged.map==active.map);
    REQUIRE(merged.scoreLimit==4);
    REQUIRE(merged.opponent==Opponent::Computer);
    REQUIRE(merged.uiScale==2);
    REQUIRE(merged.musicVolume==10);
    REQUIRE(accessibilitySettings(merged,Settings{}).players[0].colorId==5);
}

TEST_CASE("Malformed oversized and missing maps fail without entering simulation", "[maps]")
{
    REQUIRE_THROWS(parseArena("{"));
    REQUIRE_THROWS(parseArena("[]"));
    TemporaryDirectory temporary;
    REQUIRE_THROWS(loadArena(temporary.path/"absent.json"));
    const auto path=temporary.path/"huge.json";
    { std::ofstream out(path); out << std::string(2*1024*1024+1,' '); }
    REQUIRE_THROWS(loadArena(path));
}
TEST_CASE("Custom arena geometry controls movement and projectile collisions", "[maps][combat]")
{
    auto arena=defaultArena();
    arena.obstacles={{8,{6,3},{7,5}}};
    arena.spawns={{0,{4,4}},{1,{8,4}}};
    World world({},arena);
    for (int i=0;i<30;++i) world.step({{{1,0},{}}});
    REQUIRE(world.players()[0].position.x<=6-World::playerRadius);
    REQUIRE(world.players()[0].position.x>5.4F);
    world.step({}, {true,false});
    for (int i=0;i<20;++i) world.step({});
    REQUIRE(world.snowballs().empty());
    REQUIRE(world.players()[1].health==3);
}

TEST_CASE("Holiday props follow selected maps and survive native export", "[maps][obstacles]")
{
    TemporaryDirectory temporary;
    for (const auto* name : {"frosty-clearing.json", "frosty-crossroads.json"})
    {
        auto arena=loadArena(maps/name);
        REQUIRE(arena.props.size()==6);
        World world({},arena);
        REQUIRE(world.obstacles().size()==arena.props.size());
        for (std::size_t i=0; i<arena.props.size(); ++i)
        {
            REQUIRE(world.obstacles()[i].id==arena.props[i].id);
            REQUIRE(world.obstacles()[i].center.x==arena.props[i].center.x);
            REQUIRE(world.obstacles()[i].center.y==arena.props[i].center.y);
            REQUIRE(world.obstacles()[i].kind==arena.props[i].kind);
        }
        const auto path=temporary.path/name;
        saveArena(path,arena);
        const auto restored=loadArena(path);
        REQUIRE(restored.props.size()==arena.props.size());
        REQUIRE(restored.props[0].center.y==arena.props[0].center.y);
        REQUIRE(restored.props.back().kind==arena.props.back().kind);
    }
    auto arena=defaultArena();
    arena.props.clear();
    World custom({},arena);
    REQUIRE(custom.obstacles().empty());
    saveArena(temporary.path/"empty.json",arena);
    REQUIRE(loadArena(temporary.path/"empty.json").props.empty());
}

TEST_CASE("Holiday prop map validation rejects unsafe placements and malformed kinds", "[maps][obstacles]")
{
    auto arena=defaultArena();
    SECTION("Spawn overlap") { arena.props[0].center={4,4}; }
    SECTION("Cover overlap")
    {
        arena.obstacles={{1,{10,10},{14,14}}};
        arena.props[0].center={12,12};
    }
    SECTION("Prop overlap") { arena.props[0].center=arena.props[1].center; }
    SECTION("Outside footprint") { arena.props[0].center={0.5F,8}; }
    SECTION("Duplicate ID") { arena.props[0].id=arena.props[1].id; }
    SECTION("Reserved ID") { arena.props[0].id=1; }
    SECTION("Nonfinite position") { arena.props[0].center.x=std::numeric_limits<float>::infinity(); }
    SECTION("Invalid enum") { arena.props[0].kind=static_cast<ObstacleKind>(100); }
    SECTION("Unknown JSON kind")
    {
        std::ifstream file(maps/"frosty-clearing.json");
        auto root=J::parse(file);
        root["props"][0]["kind"]="unknown";
        REQUIRE_THROWS(parseArena(root.dump()));
        return;
    }
    REQUIRE_THROWS(validateArena(arena));
}

TEST_CASE("Map prop IDs do not collide with new snowball IDs", "[maps][obstacles]")
{
    auto arena=defaultArena();
    arena.props[0].id=1000;
    World world({},arena);
    world.step({}, {true,false});
    REQUIRE(world.snowballs().size()==1);
    REQUIRE(world.snowballs()[0].id>1000);
}

TEST_CASE("Player profiles recover per field and keep palette assignments distinct", "[settings][profiles]")
{
    auto root=J{{"version",1},{"opponent","computer"},{"score_limit",7}};
    const auto legacy=parseSettings(root.dump());
    REQUIRE(legacy.players[0].name=="P1");
    REQUIRE(legacy.players[1].name=="CPU");
    REQUIRE(legacy.players[0].colorId==0);
    REQUIRE(legacy.players[1].colorId==1);
    REQUIRE(legacy.players[1].hatId==0);
    REQUIRE(parseSettings(R"({"version":1,"players":42})").players[1].name=="P2");

    root["players"]={{{"name","a!b_12 Snowstorm"},{"colorId","slate"},{"hatId","stripe"}},
                     {{"name"," !! "},{"colorId","slate"},{"hatId",false}}};
    const auto value=parseSettings(root.dump());
    REQUIRE(value.players[0].name=="AB12 SNOWS");
    REQUIRE(value.players[0].colorId==5);
    REQUIRE(value.players[0].hatId==1);
    REQUIRE(value.players[1].name=="CPU");
    REQUIRE(value.players[1].colorId==0);
    REQUIRE(value.players[1].hatId==0);

    root["players"]={nullptr,{{"name",45},{"colorId","missing"},{"hatId","contrast"}}};
    const auto bad=parseSettings(root.dump());
    REQUIRE(bad.players[0].name=="P1");
    REQUIRE(bad.players[1].name=="CPU");
    REQUIRE(bad.players[1].colorId==1);
    REQUIRE(bad.players[1].hatId==2);
    REQUIRE(bad.scoreLimit==7);
    REQUIRE(sanitizePlayerName("a").size()==1);
    REQUIRE(sanitizePlayerName("  ski-2. +  ")=="SKI-2. +");
    REQUIRE(sanitizePlayerName("  :/  ")==":/");
    REQUIRE(sanitizePlayerName("é⛄").empty());
}

TEST_CASE("Both named profiles survive save load and opponent changes", "[settings][profiles]")
{
    TemporaryDirectory temporary;
    const auto path=temporary.path/"settings.json";
    Settings settings;
    settings.players={{{"PIXEL",3,1},{"NORTHSTAR9",2,2}}};
    settings.opponent=Opponent::Computer;
    saveSettings(path,settings);
    const auto stored=J::parse(std::ifstream(path));
    REQUIRE(stored.at("players").at(0).at("colorId")=="pink");
    REQUIRE(stored.at("players").at(1).at("hatId")=="contrast");
    auto loaded=loadSettings(path);
    normalizeProfiles(loaded.players,Opponent::Human);
    for (std::size_t i=0;i<2;++i)
    {
        REQUIRE(loaded.players[i].name==settings.players[i].name);
        REQUIRE(loaded.players[i].colorId==settings.players[i].colorId);
        REQUIRE(loaded.players[i].hatId==settings.players[i].hatId);
    }
    loaded.players[1].name="P2";
    normalizeProfiles(loaded.players,Opponent::Computer);
    REQUIRE(loaded.players[1].name=="CPU");
    normalizeProfiles(loaded.players,Opponent::Human);
    REQUIRE(loaded.players[1].name=="P2");
}

TEST_CASE("Sprite remapping preserves alpha and confines hat trims to source keys", "[profiles][sprites]")
{
    using namespace playerSprite;
    REQUIRE(remapPixel(0x3984cfff,0,1,0)==0xe26f37ff);
    REQUIRE(remapPixel(0xe26f37aa,1,0,0)==0x3984cfaa);
    REQUIRE(remapPixel(0x1c2b41ff,0,3,2)==0x1c2b41ff);
    REQUIRE(remapPixel(0xfbfeedff,1,4,2)==0xfbfeedff); // Ordinary white mitten.
    REQUIRE(remapPixel(0xfafeedff,1,4,0)==0xfbfeedff); // Classic pompom.
    REQUIRE(remapPixel(0xfafeedff,1,4,2)==0xbaccdeff); // Contrast pompom.
    REQUIRE(remapPixel(0x3884cfff,0,0,0)==0x3984cfff);
    REQUIRE(remapPixel(0x3884cfff,0,0,1)==0xf5c04cff);
}

TEST_CASE("Match mode defaults to points and persists independently of score limit", "[settings]")
{
    REQUIRE(parseSettings(R"({"version":1})").matchRules().mode==MatchMode::FreeForAll);
    REQUIRE(parseSettings(R"({"version":1,"match_mode":"points"})").mode==MatchMode::FreeForAll);
    REQUIRE_THROWS(parseSettings(R"({"version":1,"match_mode":"unknown"})"));
    REQUIRE_THROWS(parseSettings(R"({"version":1,"match_mode":1})"));
    TemporaryDirectory temporary;
    const auto path=temporary.path/"settings.json";
    auto settings=parseSettings(R"({"version":1,"match_mode":"last_snowman_standing","score_limit":9})");
    REQUIRE_FALSE(settings.matchRules().presentDrops);
    saveSettings(path,settings);
    REQUIRE(loadSettings(path).matchRules().mode==MatchMode::LastSnowmanStanding);
    settings.presentDrops=true;
    REQUIRE(settings.matchRules().presentDrops);
    REQUIRE(loadSettings(path).scoreLimit==9);
    REQUIRE(accessibilitySettings(settings,Settings{}).mode==settings.mode);
    REQUIRE(profileSettings(settings,defaultPlayerProfiles).mode==settings.mode);
    settings.mode=static_cast<MatchMode>(99);
    REQUIRE_THROWS(validateSettings(settings));
}

TEST_CASE("All player banks retain recolour keys and distinct tassels")
{
    using namespace snowstorm::playerSprite;
    for (std::size_t slot=0;slot<snowstorm::maxPlayers;++slot)
        for (std::size_t color=0;color<palettes.size();++color)
            for (std::size_t hat=0;hat<snowstorm::playerHatIds.size();++hat)
            {
                const auto paint=[&](std::uint32_t rgb) {
                    return remapPixel((rgb<<8)|255,slot,color,hat);
                };
                const auto& source=palettes[slot%2];
                for (std::size_t i=0;i<source.size();++i)
                    REQUIRE(paint(source[i])==((palettes[color][i]<<8)|255));
                REQUIRE(paint(0x141736)==0x141736ff);
                REQUIRE(paint(0x141737)==(slot<2 ? 0u : 0x141736ffu));
                REQUIRE(paint(0xfafeec)==(slot<2 ? 0u : paint(0xfafeed)));
                REQUIRE(paint(0xa8d3d6)==(slot<2 ? 0u : paint(0xa8d3d7)));
                if (hat>=3)
                {
                    REQUIRE(paint(source[0]-0x010000)==((palettes[hat+3][0]<<8)|255));
                    REQUIRE(paint(source[1]-0x010000)==((palettes[hat+3][1]<<8)|255));
                }
                else REQUIRE(paint(source[1]-0x010000)==paint(source[hat==1 ? 6 : 1]));
            }
}

TEST_CASE("F4 rumble and auto replay defaults, validation and draft save", "[settings][accessibility]")
{
    const auto legacy=parseSettings(R"({"version":1,"animations":false})");
    REQUIRE(legacy.rumble==Rumble::Normal);
    REQUIRE(legacy.autoReplay);
    REQUIRE_THROWS(parseSettings(R"({"version":1,"rumble":"max"})"));
    REQUIRE_THROWS(parseSettings(R"({"version":1,"auto_replay":1})"));
    TemporaryDirectory temporary;
    const auto path=temporary.path/"feedback.json";
    Settings edited;
    for (auto value:{Rumble::Off,Rumble::Low,Rumble::Normal})
    {
        edited.rumble=value;
        edited.autoReplay=value==Rumble::Off;
        saveSettings(path,accessibilitySettings(legacy,edited));
        const auto saved=loadSettings(path);
        REQUIRE(saved.rumble==value);
        REQUIRE(saved.autoReplay==edited.autoReplay);
        REQUIRE_FALSE(saved.animations);
    }
    edited.rumble=static_cast<Rumble>(-1);
    REQUIRE_THROWS(validateSettings(edited));
}

TEST_CASE("Legacy match settings can select and persist the new native maps","[settings][maps]")
{
    TemporaryDirectory dir;
    auto settings=parseSettings(R"({"version":1,"opponent":"computer"})");
    REQUIRE(settings.map=="frosty-crossroads.json");
    for (const auto* file:{"candy-cane-village.json","frozen-harbor.json","workshop-yard.json"})
    {
        settings.map=file;
        saveSettings(dir.path/"settings.json",settings);
        const auto restored=loadSettings(dir.path/"settings.json");
        REQUIRE(restored.map==file);
        REQUIRE(restored.opponent==Opponent::Computer);
        REQUIRE(loadArena(maps/restored.map).id==std::filesystem::path(file).stem().string());
    }
}

TEST_CASE("Setup previews preserve ordering and isolate invalid custom maps","[settings][maps]")
{
    const auto list=previewArenas(maps,{"frozen-harbor.json","missing.json","frosty-crossroads.ldtk"},Settings{});
    REQUIRE(list.size()==3);
    REQUIRE(list[0].arena);
    REQUIRE(list[0].arena->obstacles.size()==8);
    REQUIRE(list[1].file=="missing.json");
    REQUIRE_FALSE(list[1].arena);
    REQUIRE(list[2].arena);
    REQUIRE(list[2].arena->spawns.size()==4);
}
