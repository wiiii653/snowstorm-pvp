#include "snowstorm/ai/ComputerPlayer.hpp"
#include "MatchPoint.hpp"
#include "snowstorm/data/Files.hpp"

#include <catch2/catch_test_macros.hpp>
#include <cmath>

namespace
{
using namespace snowstorm;
constexpr std::array nativeMaps{"frosty-crossroads.json","frosty-clearing.json","snowfort-courtyard.json",
                                "split-ridge.json","polar-loop.json"};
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

TEST_CASE("Survival leaves eliminated players out and awards the last living slot", "[multiplayer][survival]")
{
    for (const std::size_t count:{3,4})
    {
        auto arena=openArena();
        arena.spawns={{0,{5,5}},{1,{19,19}},{2,{5,8}},{3,{19,16}}};
        MatchRules rules;
        rules.playerCount=count;
        rules.mode=MatchMode::LastSnowmanStanding;
        rules.presentDrops=true;
        World world(rules,arena);
        for (int shot=0;shot<3;++shot) fire(world,2,0);
        until(world,World::presentInterval);
        REQUIRE(world.present());
        REQUIRE(world.result()==MatchResult::Playing);
        REQUIRE(world.players()[0].health==0);
        REQUIRE(world.players()[0].respawnAt==0);
        REQUIRE(world.players()[0].knockedOutAt>0);
        REQUIRE(world.players()[2].score==0);

        if (count==4)
        {
            for (int shot=0;shot<3;++shot) fire(world,3,1);
            REQUIRE(world.result()==MatchResult::Playing);
            REQUIRE(world.players()[1].health==0);
        }
        const auto rival=count==4 ? 3U : 1U;
        for (int shot=0;shot<2;++shot) fire(world,2,rival);
        until(world,world.tick()+60);
        REQUIRE(matchPointMask(world)==(1U<<2));
        fire(world,2,rival);
        until(world,world.tick()+60);
        REQUIRE(world.result()==MatchResult::Player3);
        REQUIRE(matchPointMask(world)==0);
    }
}

TEST_CASE("Four-player survival compares all health at timeout and resolves simultaneous final hits", "[multiplayer][survival]")
{
    auto arena=openArena();
    arena.spawns={{0,{5,5}},{1,{10,5}},{2,{5,8}},{3,{10,8}}};
    MatchRules rules;
    rules.playerCount=4;
    rules.mode=MatchMode::LastSnowmanStanding;
    rules.duration=200;
    World world(rules,arena);
    until(world,rules.duration);
    REQUIRE(world.result()==MatchResult::Draw);

    world=World(rules,arena);
    fire(world,2,0);
    fire(world,2,1);
    fire(world,3,2);
    until(world,rules.duration);
    REQUIRE(world.result()==MatchResult::Player4);

    rules.duration=500;
    world=World(rules,arena);
    for (int shot=0;shot<3;++shot)
    {
        fire(world,2,0);
        fire(world,3,1);
    }
    const Slots<Vector2> aim{{{},{},{1,0},{-1,0}}};
    for (int shot=0;shot<3;++shot)
    {
        world.step({}, {false,false,true,true}, {}, aim);
        until(world,world.players()[2].throwReady);
    }
    REQUIRE(world.result()==MatchResult::Draw);
    for (const auto& player:world.players()) REQUIRE(player.health==0);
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
