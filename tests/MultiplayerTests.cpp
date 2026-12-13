#include "snowstorm/ai/ComputerPlayer.hpp"
#include "MatchPoint.hpp"
#include "snowstorm/data/Files.hpp"

#include <catch2/catch_test_macros.hpp>
#include <cmath>

namespace
{
using namespace snowstorm;
constexpr std::array nativeMaps{"frosty-crossroads.json","frosty-clearing.json","snowfort-courtyard.json",
                                "split-ridge.json","polar-loop.json",
                            "candy-cane-village.json","frozen-harbor.json","workshop-yard.json"};
template<class T> using Slots=std::array<T,maxPlayers>;

Arena openArena()
{
    auto arena=defaultArena();
    arena.props.clear();
    arena.spawns={{0,{4,4}},{1,{20,20}},{2,{20,4}},{3,{4,20}}};
    return arena;
}

void until(World& world, Tick deadline)
{
    while (world.tick()<deadline && world.result()==MatchResult::Playing) world.step({});
}

Vector2 toward(Vector2 from, Vector2 to)
{
    return clampMovement({to.x-from.x,to.y-from.y});
}

void approach(World& world, std::size_t slot, Vector2 goal)
{
    Slots<Vector2> move{};
    move[slot]=toward(world.players()[slot].position,goal);
    world.step(move);
}

void fire(World& world, std::size_t from, std::size_t to)
{
    Slots<Vector2> aim{};
    Slots<bool> throws{};
    throws[from]=true;
    aim[from]=toward(world.players()[from].position,world.players()[to].position);
    world.step({},throws,{},aim);
    until(world,world.players()[from].throwReady);
}

float distance(Vector2 a, Vector2 b)
{
    return std::hypot(a.x-b.x,a.y-b.y);
}
}

TEST_CASE("Three and four slot elimination points decide score and time limits", "[multiplayer]")
{
    for (const std::size_t count:{3,4})
    {
        auto arena=openArena();
        arena.spawns={{0,{5,5}},{1,{19,19}},{2,{5,8}},{3,{19,16}}};
        MatchRules rules;
        rules.playerCount=count;
        rules.scoreLimit=1;
        const auto attacker=count-1;
        const auto victim=count==3 ? 0U : 1U;
        World world(rules,arena);
        for (int shot=0;shot<3;++shot) fire(world,attacker,victim);
        REQUIRE(world.players()[victim].health==0);
        REQUIRE(world.players()[attacker].score==1);
        REQUIRE(world.result()==slotResult(attacker));

        rules.scoreLimit=3;
        rules.duration=60;
        world=World(rules,arena);
        for (int shot=0;shot<3;++shot) fire(world,attacker,victim);
        until(world,rules.duration);
        REQUIRE(world.tick()==rules.duration);
        REQUIRE(world.result()==slotResult(attacker));

        world=World(rules,arena);
        until(world,rules.duration);
        REQUIRE(world.result()==MatchResult::Draw);
    }
}

TEST_CASE("Equal nonzero top scores draw at the multiplayer FFA timeout", "[multiplayer]")
{
    auto arena=openArena();
    arena.spawns={{0,{5,5}},{1,{19,19}},{2,{5,8}},{3,{19,16}}};
    MatchRules rules;
    rules.playerCount=4;
    rules.duration=100;
    World world(rules,arena);
    for (int shot=0;shot<3;++shot)
    {
        const Slots<Vector2> aim{{{},{},{0,-1},{0,1}}};
        world.step({}, {false,false,true,true}, {}, aim);
        until(world,world.players()[2].throwReady);
    }
    until(world,rules.duration);
    REQUIRE(world.players()[2].score==1);
    REQUIRE(world.players()[3].score==1);
    REQUIRE(world.result()==MatchResult::Draw);

    rules.scoreLimit=1;
    world=World(rules,arena);
    for (int shot=0;shot<3;++shot)
    {
        const Slots<Vector2> aim{{{},{},{0,-1},{0,1}}};
        world.step({}, {false,false,true,true}, {}, aim);
        until(world,world.players()[2].throwReady);
    }
    REQUIRE(world.result()==MatchResult::Player3);
    REQUIRE(world.players()[3].score==0);
}

TEST_CASE("A three-way hill contest freezes every slot and the final slot can win", "[multiplayer]")
{
    for (const std::size_t count:{3,4})
    {
        auto arena=openArena();
        arena.spawns={{0,{10.8F,12}},{1,{13.2F,12}},{2,{12,11}},{3,{12,15}}};
        arena.hillPoints={{12,12}};
        MatchRules rules;
        rules.playerCount=count;
        rules.mode=MatchMode::KingOfTheHill;
        rules.scoreLimit=1;
        World world(rules,arena);
        until(world,90);
        REQUIRE(world.hill()->occupants==7);
        REQUIRE(world.hill()->contested());
        for (const auto progress:world.hill()->progress) REQUIRE(progress==0);

        const auto capturer=count-1;
        for (int tick=0;tick<25;++tick)
        {
            Slots<Vector2> moves{{{-1,0},{1,0},{0,-1},{0,-1}}};
            if (count==3) moves[2]={};
            world.step(moves);
        }
        REQUIRE(world.hill()->capturer()==capturer);
        until(world,180);
        REQUIRE(world.result()==slotResult(capturer));

        rules.scoreLimit=10;
        rules.duration=180;
        world=World(rules,arena);
        for (int tick=0;tick<25;++tick)
        {
            Slots<Vector2> moves{{{-1,0},{1,0},{0,-1},{0,-1}}};
            if (count==3) moves[2]={};
            world.step(moves);
        }
        until(world,rules.duration);
        REQUIRE(world.tick()==rules.duration);
        REQUIRE(world.result()==slotResult(capturer));

        rules.duration=60;
        world=World(rules,arena);
        until(world,60);
        REQUIRE(world.result()==MatchResult::Draw);
    }
}

TEST_CASE("Native and legacy maps spawn four players at reproducible clear positions", "[multiplayer]")
{
    const auto legacy=parseArena(R"({"version":1,"id":"legacy","name":"Legacy","size":[24,24],
        "obstacles":[{"id":0,"x":11,"y":10,"width":2,"height":4}],
        "spawns":[{"id":0,"x":4,"y":4},{"id":1,"x":20,"y":20}]})");
    const auto verify=[](const Arena& arena) {
        MatchRules rules;
        rules.playerCount=4;
        rules.mode=MatchMode::KingOfTheHill; // Its route check requires reachability from all spawns.
        const World world(rules,arena), repeat(rules,arena);
        REQUIRE(world.hill());
        auto checked=world.arena();
        REQUIRE_NOTHROW(validateArena(checked));
        REQUIRE(checked.spawns.size()==4);
        for (std::size_t slot=0;slot<maxPlayers;++slot)
        {
            const auto point=world.players()[slot].position;
            REQUIRE(distance(point,repeat.players()[slot].position)==0);
            for (std::size_t other=0;other<slot;++other)
                REQUIRE(distance(point,world.players()[other].position)>=2*World::playerRadius);
        }
        REQUIRE(distance(world.players()[0].position,arena.spawns[0].position)==0);
        REQUIRE(distance(world.players()[1].position,arena.spawns[1].position)==0);
    };
    for (const auto* map:nativeMaps) verify(loadArena(std::filesystem::path(SNOWSTORM_TEST_DATA_DIR)/"maps"/map));
    REQUIRE(World({},legacy).arena().spawns.size()==2);
    verify(legacy);
}

TEST_CASE("Multiplayer respawn maximizes distance to the nearest living opponent", "[multiplayer]")
{
    auto arena=openArena();
    arena.spawns={{0,{5,5}},{1,{19,19}},{2,{5,8}},{3,{19,16}}};
    MatchRules rules;
    rules.playerCount=4;
    World world(rules,arena);
    for (int shot=0;shot<3;++shot) fire(world,2,0);
    REQUIRE(world.players()[0].health==0);
    // Vacate P2's spawn, then stand near the P4 spawn.
    for (int tick=0;tick<35;++tick) approach(world,1,{19,15});
    const auto respawn=world.players()[0].respawnAt;
    until(world,respawn);
    REQUIRE(world.players()[0].health==3);
    REQUIRE(distance(world.players()[0].position,arena.spawns[0].position)==0);
    REQUIRE(world.players()[0].protectedUntil==respawn+World::protectionDuration);
}

TEST_CASE("Four players have independent wall limits and powers", "[multiplayer]")
{
    MatchRules rules;
    rules.playerCount=4;
    auto arena=openArena();
    World world(rules,arena);
    const Slots<Vector2> aim{{{1,0},{1,0},{1,0},{1,0}}};
    const Slots<Vector2> move{{{0,1},{0,-1},{0,1},{0,-1}}};
    const Slots<bool> builds{true,true,true,true};
    for (int attempt=0;attempt<4;++attempt)
    {
        world.step({}, {}, builds, aim);
        for (const auto& player:world.players())
            REQUIRE(player.lastBuildStatus==(attempt<3 ? BuildStatus::Ready : BuildStatus::Limit));
        if (attempt==3) break;
        for (int tick=0;tick<15;++tick) world.step(move);
        until(world,world.tick()+World::buildCooldown-16);
    }
    for (std::size_t slot=0;slot<maxPlayers;++slot)
        REQUIRE(std::count_if(world.walls().begin(),world.walls().end(),[slot](const auto& wall) {
            return wall.owner==slot;
        })==World::maxWallsPerPlayer);

    rules.presentDrops=true;
    for (std::size_t slot=0;slot<maxPlayers;++slot)
    {
        world=World(rules,arena);
        until(world,World::presentInterval);
        REQUIRE(world.present());
        const auto gift=*world.present();
        while (world.present() && world.tick()<World::presentInterval*2) approach(world,slot,gift.center);
        REQUIRE_FALSE(world.present());
        for (std::size_t other=0;other<maxPlayers;++other)
            REQUIRE(world.players()[other].power.kind==(slot==other ? gift.kind : PowerUp::None));
        until(world,world.players()[slot].power.expiresAt);
        REQUIRE(world.players()[slot].power.kind==PowerUp::None);
    }
}

TEST_CASE("Four local profiles and slot settings round trip with legacy defaults", "[multiplayer][data]")
{
    auto settings=parseSettings(R"({"version":1,"opponent":"computer","ai_difficulty":"hard",
        "players":[{"name":"FROST","colorId":"blue"},{"name":"HOLLY","colorId":"orange"}]})");
    REQUIRE(settings.playerCount==2);
    REQUIRE(settings.type(1)==Opponent::Computer);
    REQUIRE(settings.aiLevel(1)==ComputerDifficulty::Hard);
    REQUIRE(settings.players[2].name=="P3");
    REQUIRE(settings.players[3].name=="P4");

    settings.playerCount=4;
    settings.slotTypes[2]=Opponent::Computer;
    settings.slotDifficulties[2]=ComputerDifficulty::Easy;
    settings.players[3]={"NOVA",5,2};
    settings.controllerOnly[0]=true;
    settings.padBindings[3][0]=padBit(PadControl::Y);
    const auto file=std::filesystem::temp_directory_path()/"snowstorm-multiplayer-roundtrip.json";
    saveSettings(file,settings);
    const auto loaded=loadSettings(file);
    std::filesystem::remove(file);
    REQUIRE(loaded.matchRules().playerCount==4);
    REQUIRE(loaded.type(2)==Opponent::Computer);
    REQUIRE(loaded.aiLevel(2)==ComputerDifficulty::Easy);
    REQUIRE(loaded.players[3].name=="NOVA");
    REQUIRE(loaded.players[3].colorId==5);
    REQUIRE(loaded.players[3].hatId==2);
    REQUIRE_FALSE(loaded.keyboard(0));
    REQUIRE(loaded.padBindings[3][0]==padBit(PadControl::Y));
}

namespace
{
Arena survivalArena()
{
    auto arena=openArena();
    arena.spawns={{0,{9,9}},{1,{15,9}},{2,{9,15}},{3,{15,15}}};
    return arena;
}

void knockOut(World& world, std::size_t attacker, std::size_t victim)
{
    REQUIRE(world.players()[victim].health==3);
    for (int shot=0;shot<3;++shot) fire(world,attacker,victim);
    until(world,world.tick()+10);
    REQUIRE(world.players()[victim].health==0);
}

void allowRespawn(World& world, std::size_t slot)
{
    const auto deadline=world.players()[slot].respawnAt;
    REQUIRE(deadline>world.tick());
    until(world,deadline-1);
    REQUIRE(world.players()[slot].health==0);
    world.step({});
    REQUIRE(world.players()[slot].health==3);
    REQUIRE(world.players()[slot].protectedUntil==deadline+World::protectionDuration);
    until(world,deadline+World::protectionDuration);
}
}

TEST_CASE("Survival respawns twice then the last slot with lives wins", "[multiplayer][survival]")
{
    for (std::size_t count=2;count<=4;++count)
    {
        CAPTURE(count);
        MatchRules rules;
        rules.playerCount=count;
        rules.mode=MatchMode::LastSnowmanStanding;
        World world(rules,survivalArena());
        for (std::size_t victim=1;victim<count;++victim)
        {
            CHECK(world.players()[victim].lives==3);
            for (int remaining=2;remaining>=0;--remaining)
            {
                knockOut(world,0,victim);
                CHECK(world.players()[victim].lives==remaining);
                if (remaining>0)
                {
                    CHECK(world.result()==MatchResult::Playing);
                    CHECK(world.players()[victim].respawnAt==world.players()[victim].knockedOutAt+World::respawnDelay);
                    allowRespawn(world,victim);
                    CHECK(world.players()[victim].lives==remaining);
                }
            }
            CHECK(world.players()[victim].respawnAt==0);
        }
        CHECK(world.result()==MatchResult::Player1);
        CHECK(world.endReason()==MatchEnd::LastSurvivor);
        CHECK(world.stats().players[0].knockouts==3*(count-1));
        CHECK(world.players()[0].score==0);
        const auto end=world.tick();
        world.step({});
        CHECK(world.tick()==end);
    }
}

TEST_CASE("Survival timeout compares lives then knockouts and preserves exact ties", "[multiplayer][survival]")
{
    for (std::size_t count=2;count<=4;++count)
    {
        CAPTURE(count);
        MatchRules rules;
        rules.playerCount=count;
        rules.mode=MatchMode::LastSnowmanStanding;
        rules.duration=600;
        World world(rules,survivalArena());
        until(world,rules.duration);
        CHECK(world.result()==MatchResult::Draw);
        CHECK(world.endReason()==MatchEnd::TimeLimit);

        world=World(rules,survivalArena());
        knockOut(world,0,1);
        until(world,rules.duration);
        CHECK(world.result()==MatchResult::Player1);
        CHECK(world.players()[1].lives==2);
        CHECK(world.endReason()==MatchEnd::TimeLimit);
        if (count>=3)
        {
            world=World(rules,survivalArena());
            knockOut(world,2,0);
            until(world,rules.duration);
            CHECK(world.players()[1].lives==world.players()[2].lives);
            CHECK(world.stats().players[1].knockouts==0);
            CHECK(world.stats().players[2].knockouts==1);
            CHECK(world.result()==MatchResult::Player3);

            world=World(rules,survivalArena());
            for (int life=0;life<2;++life)
            {
                knockOut(world,0,1);
                allowRespawn(world,1);
            }
            knockOut(world,1,0);
            until(world,rules.duration);
            CHECK(world.stats().players[0].knockouts==2);
            CHECK(world.players()[2].lives>world.players()[0].lives);
            CHECK(world.result()==(count==3 ? MatchResult::Player3 : MatchResult::Draw));
        }
    }
}

TEST_CASE("Simultaneous final survival hits use knockout totals or draw", "[multiplayer][survival]")
{
    for (std::size_t count=2;count<=4;++count)
    {
        CAPTURE(count);
        MatchRules rules;
        rules.playerCount=count;
        rules.mode=MatchMode::LastSnowmanStanding;
        World world(rules,survivalArena());
        for (std::size_t victim=2;victim<count;++victim)
            for (int life=0;life<3;++life)
            {
                knockOut(world,0,victim);
                if (life<2) allowRespawn(world,victim);
            }
        for (int life=0;life<2;++life)
        {
            knockOut(world,0,1);
            allowRespawn(world,1);
            knockOut(world,1,0);
            allowRespawn(world,0);
        }
        for (int shot=0;shot<3;++shot)
        {
            const auto aim=toward(world.players()[0].position,world.players()[1].position);
            world.step({}, {true,true}, {}, {aim,Vector2{-aim.x,-aim.y}}, {true,true});
            until(world,world.tick()+World::throwCooldown+10);
        }
        CHECK(world.players()[0].lives==0);
        CHECK(world.players()[1].lives==0);
        CHECK(world.endReason()==MatchEnd::NoSurvivors);
        CHECK(world.result()==(count==2 ? MatchResult::Draw : MatchResult::Player1));
    }
}

TEST_CASE("Mode changes carry presets and preserve explicit legacy hill targets", "[multiplayer][settings]")
{
    Settings settings;
    CHECK(matchPreset(settings)==MatchPreset::Standard);
    applyMatchPreset(settings,MatchPreset::Quick);
    CHECK(settings.scoreLimit==5);
    CHECK(settings.durationSeconds==180);
    changeMatchMode(settings,MatchMode::KingOfTheHill);
    CHECK(settings.scoreLimit==30);
    CHECK(settings.durationSeconds==180);
    applyMatchPreset(settings,MatchPreset::Standard);
    CHECK(settings.scoreLimit==60);
    CHECK(settings.durationSeconds==300);
    validateSettings(settings);
    changeMatchMode(settings,MatchMode::LastSnowmanStanding);
    CHECK(settings.durationSeconds==300);
    changeMatchMode(settings,MatchMode::FreeForAll);
    CHECK(settings.scoreLimit==10);
    CHECK(settings.durationSeconds==300);
    const auto path=std::filesystem::temp_directory_path()/"snowstorm-hill-preset-roundtrip.json";
    for (const int legacy:{5,10,17,60})
    {
        const auto text=std::string(R"({"version":1,"match_mode":"king-of-the-hill","duration_seconds":300,"score_limit":)")+
            std::to_string(legacy)+"}";
        settings=parseSettings(text);
        CHECK(settings.scoreLimit==legacy);
        saveSettings(path,settings);
        const auto loaded=loadSettings(path);
        CHECK(loaded.matchRules().scoreLimit==legacy);
        CHECK(loaded.durationSeconds==300);
    }
    std::filesystem::remove(path);
}

TEST_CASE("F2 carries each preset through slot counts and modes", "[multiplayer][settings]")
{
    for (const auto preset:{MatchPreset::Quick,MatchPreset::Standard})
    {
        Settings settings;
        applyMatchPreset(settings,preset);
        const bool quick=preset==MatchPreset::Quick;
        const std::array targets=quick ? std::array{30,20,15} : std::array{60,40,30};
        changeMatchMode(settings,MatchMode::KingOfTheHill);
        for (const std::size_t count:{3,4,2})
        {
            changePlayerCount(settings,count);
            const auto target=targets[count-2];
            REQUIRE(matchPreset(settings)==preset);
            REQUIRE(settings.scoreLimit==target);
            REQUIRE(settings.durationSeconds==(quick ? 180 : 300));
            auto arena=openArena();
            arena.hillPoints={{4,4}};
            World world(settings.matchRules(),arena);
            until(world,(target-1)*ticksPerSecond);
            REQUIRE(matchPointMask(world)==1);
            until(world,target*ticksPerSecond);
            CHECK(world.result()==MatchResult::Player1);
            CHECK(world.endReason()==MatchEnd::ScoreLimit);

            changeMatchMode(settings,MatchMode::FreeForAll);
            CHECK(settings.scoreLimit==(quick ? 5 : 10));
            CHECK(settings.durationSeconds==(quick ? 180 : 300));
            changeMatchMode(settings,MatchMode::LastSnowmanStanding);
            CHECK(settings.scoreLimit==(quick ? 5 : 10));
            CHECK(settings.durationSeconds==(quick ? 180 : 300));
            changeMatchMode(settings,MatchMode::KingOfTheHill);
            CHECK(settings.scoreLimit==target);
        }
    }
}

TEST_CASE("Hill settings migrate legacy pairs and preserve custom limits", "[multiplayer][settings]")
{
    const std::string prefix=R"({"version":1,"match_mode":"king-of-the-hill","player_count":4,)";
    CHECK(parseSettings(prefix+R"("score_limit":30,"duration_seconds":180})").scoreLimit==15);
    CHECK(parseSettings(prefix+R"("score_limit":60,"duration_seconds":300})").scoreLimit==30);
    CHECK(parseSettings(prefix+R"("match_preset":"quick"})").scoreLimit==15);
    CHECK(parseSettings(prefix+R"("match_preset":"standard"})").scoreLimit==30);
    CHECK(parseSettings(prefix+R"("score_limit":60})").scoreLimit==60);
    CHECK(parseSettings(prefix+R"("score_limit":30,"duration_seconds":210})").scoreLimit==30);
    CHECK(parseSettings(R"({"version":1,"match_mode":"king-of-the-hill","player_count":3})").scoreLimit==40);
    REQUIRE_THROWS(parseSettings(prefix+R"("match_preset":"unknown"})"));

    auto legacyCustom=parseSettings(prefix+R"("score_limit":15,"duration_seconds":180})");
    changePlayerCount(legacyCustom,3);
    CHECK(legacyCustom.scoreLimit==15);
    CHECK(matchPreset(legacyCustom)==MatchPreset::Custom);
    auto custom=parseSettings(prefix+R"("match_preset":"custom","score_limit":30,"duration_seconds":180})");
    const auto path=std::filesystem::temp_directory_path()/"snowstorm-custom-hill.json";
    changePlayerCount(custom,2);
    CHECK(matchPreset(custom)==MatchPreset::Custom);
    saveSettings(path,custom);
    auto loaded=loadSettings(path);
    changePlayerCount(loaded,3);
    CHECK(loaded.scoreLimit==30);
    CHECK(loaded.durationSeconds==180);
    CHECK(matchPreset(loaded)==MatchPreset::Custom);
    applyMatchPreset(loaded,MatchPreset::Quick);
    saveSettings(path,loaded);
    loaded=loadSettings(path);
    CHECK(loaded.scoreLimit==20);
    changePlayerCount(loaded,4);
    CHECK(loaded.matchRules().scoreLimit==15);
    std::filesystem::remove(path);
}

TEST_CASE("The score-mode match point marks all eligible slots", "[multiplayer][hud]")
{
    for (const auto mode:{MatchMode::FreeForAll,MatchMode::KingOfTheHill})
    {
        MatchRules rules;
        rules.playerCount=4;
        rules.mode=mode;
        rules.scoreLimit=1;
        REQUIRE(matchPointMask(World(rules,openArena()))==15);
        rules.scoreLimit=2;
        REQUIRE(matchPointMask(World(rules,openArena()))==0);
    }
}

TEST_CASE("Four computers finish all three modes on every native map", "[multiplayer][ai]")
{
    for (const auto* map:nativeMaps)
    {
        const auto arena=loadArena(std::filesystem::path(SNOWSTORM_TEST_DATA_DIR)/"maps"/map);
        for (const auto difficulty:{ComputerDifficulty::Easy,ComputerDifficulty::Normal,ComputerDifficulty::Hard})
            for (const auto mode:{MatchMode::FreeForAll,MatchMode::KingOfTheHill,MatchMode::LastSnowmanStanding})
            {
                INFO(map);
                INFO(difficultyName(difficulty));
                INFO(static_cast<int>(mode));
                MatchRules rules;
                rules.playerCount=4;
                rules.mode=mode;
                rules.presentDrops=true;
                rules.scoreLimit=3;
                rules.duration=120*ticksPerSecond;
                World world(rules,arena);
                Slots<ComputerPlayer> bots{ComputerPlayer(difficulty),ComputerPlayer(difficulty),
                                           ComputerPlayer(difficulty),ComputerPlayer(difficulty)};
                std::array<Slots<unsigned>,maxPlayers> overlapTicks{};
                while (world.result()==MatchResult::Playing)
                {
                    Slots<Vector2> move{},aim{};
                    Slots<bool> throws{},builds{},slides{};
                    for (std::size_t slot=0;slot<maxPlayers;++slot)
                    {
                        const auto command=bots[slot].update(world,slot);
                        move[slot]=command.movement; aim[slot]=command.aim;
                        throws[slot]=command.throwPressed; builds[slot]=command.buildPressed; slides[slot]=command.slidePressed;
                    }
                    world.step(move,throws,builds,aim,{true,true,true,true},slides);
                    for (std::size_t slot=0;slot<maxPlayers;++slot)
                        for (std::size_t other=0;other<slot;++other)
                        {
                            const auto& a=world.players()[slot];
                            const auto& b=world.players()[other];
                            auto& consecutive=overlapTicks[slot][other];
                            if (a.health && b.health && distance(a.position,b.position)<.1F)
                                REQUIRE(++consecutive<ticksPerSecond);
                            else consecutive=0;
                        }
                }
                REQUIRE(world.tick()<=rules.duration);
                REQUIRE(std::any_of(world.players().begin(),world.players().end(),[mode](const auto& player) {
                    return mode==MatchMode::LastSnowmanStanding ? player.health<3 : player.score>0;
                }));
            }
    }
}

TEST_CASE("Settings and World accept the same player counts for each mode","[multiplayer][ctf]")
{
    for (auto mode:{MatchMode::FreeForAll,MatchMode::KingOfTheHill,MatchMode::LastSnowmanStanding,MatchMode::CaptureTheFlag})
    for (std::size_t count=0;count<=5;++count)
    {
        CAPTURE(mode,count);
        const bool allowed=count==2 || count==4 || (count==3 && mode!=MatchMode::CaptureTheFlag);
        CHECK(validPlayerCount(mode,count)==allowed);
        Settings settings;
        settings.mode=mode;
        settings.playerCount=count;
        MatchRules rules;
        rules.mode=mode;
        rules.playerCount=count;
        if (allowed)
        {
            CHECK_NOTHROW(validateSettings(settings));
            CHECK_NOTHROW(World(rules,openArena()));
        }
        else
        {
            CHECK_THROWS_AS(validateSettings(settings),std::invalid_argument);
            CHECK_THROWS_AS(World(rules,openArena()),std::invalid_argument);
        }
    }
}

TEST_CASE("Setup balances CTF once and skips three in both directions","[multiplayer][ctf]")
{
    Settings draft;
    draft.difficulty=ComputerDifficulty::Hard;
    draft.controllerOnly[0]=true;
    draft.slotTypes[2]=Opponent::Computer;
    draft.slotDifficulties[2]=ComputerDifficulty::Easy;
    cyclePlayerCount(draft,1);
    REQUIRE(draft.playerCount==3);
    changeMatchMode(draft,MatchMode::CaptureTheFlag);
    REQUIRE(draft.playerCount==4);
    CHECK(draft.controllerOnly[0]);
    CHECK(draft.type(1)==Opponent::Human);
    CHECK(draft.type(2)==Opponent::Computer);
    CHECK(draft.aiLevel(2)==ComputerDifficulty::Easy);
    CHECK(draft.type(3)==Opponent::Computer);
    CHECK(draft.aiLevel(3)==ComputerDifficulty::Hard);
    draft.slotTypes[3]=Opponent::Human;
    for (int direction:{-1,1})
    {
        cyclePlayerCount(draft,direction);
        CHECK(draft.playerCount==2);
        cyclePlayerCount(draft,direction);
        CHECK(draft.playerCount==4);
        CHECK(draft.type(3)==Opponent::Human);
    }
    changeMatchMode(draft,MatchMode::KingOfTheHill);
    CHECK(draft.playerCount==4);
    CHECK(draft.scoreLimit==30);
    cyclePlayerCount(draft,-1);
    CHECK(draft.playerCount==3);
}

TEST_CASE("Legacy three-player CTF saves gain a fourth CPU after slot overrides","[multiplayer][ctf]")
{
    const auto settings=parseSettings(R"({"version":1,"match_mode":"capture-the-flag","player_count":3,
        "match_preset":"quick","slots":[{"type":"human","difficulty":"normal","controller_only":true},
        {"type":"computer","difficulty":"hard"},{"type":"computer","difficulty":"easy"},
        {"type":"human","difficulty":"easy"}]})");
    const auto path=std::filesystem::temp_directory_path()/"snowstorm-ctf-roundtrip.json";
    saveSettings(path,settings);
    const auto loaded=loadSettings(path);
    std::filesystem::remove(path);
    for (const auto* value:{&settings,&loaded})
    {
        CHECK(value->mode==MatchMode::CaptureTheFlag);
        CHECK(matchPreset(*value)==MatchPreset::Quick);
        CHECK(value->playerCount==4);
        CHECK(value->controllerOnly[0]);
        CHECK(value->type(1)==Opponent::Computer);
        CHECK(value->aiLevel(2)==ComputerDifficulty::Easy);
        CHECK(value->type(3)==Opponent::Computer);
        CHECK(value->aiLevel(3)==ComputerDifficulty::Hard);
    }
    CHECK_THROWS((void)parseSettings(R"({"version":1,"match_mode":"capture-the-flag","player_count":5})"));
}
