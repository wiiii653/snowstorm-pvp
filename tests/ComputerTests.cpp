#include "snowstorm/ai/ComputerPlayer.hpp"
#include "snowstorm/data/Files.hpp"

#include <catch2/catch_test_macros.hpp>
#include <cmath>

namespace
{
using namespace snowstorm;
Arena emptyArena()
{
    auto arena=defaultArena();
    arena.props.clear();
    arena.obstacles.clear();
    arena.spawns={{0,{4,12}},{1,{20,12}}};
    return arena;
}
void stepComputer(World& world, const ComputerCommand& command)
{
    world.step({{{},command.movement}},{false,command.throwPressed},
               {false,command.buildPressed},{{{},command.aim}},{false,true},
               {false,command.slidePressed});
}
bool idle(const ComputerCommand& command)
{
    return command.movement.x==0 && command.movement.y==0 && !command.throwPressed &&
           !command.buildPressed && !command.slidePressed;
}
}

TEST_CASE("Computer closes distance and wins using ordinary snowball combat", "[computer]")
{
    World world({1,3000},emptyArena());
    ComputerPlayer computer;
    unsigned shots=0;
    for (int tick=0; tick<1800 && world.result()==MatchResult::Playing; ++tick)
    {
        const auto command=computer.update(world,1);
        if (command.throwPressed) ++shots;
        REQUIRE(std::isfinite(command.aim.x));
        REQUIRE(std::hypot(command.movement.x,command.movement.y)<=1.001F);
        stepComputer(world,command);
    }
    REQUIRE(shots>=3);
    REQUIRE(world.players()[1].position.x<15);
    REQUIRE(world.players()[1].score==1);
    REQUIRE(world.result()==MatchResult::Player2);
    REQUIRE(idle(computer.update(world,1)));
}

TEST_CASE("Computer routes around a solid barrier instead of firing through it", "[computer]")
{
    auto arena=emptyArena();
    arena.obstacles={{1,{10,2},{14,22}}};
    World world({1,4000},arena);
    ComputerPlayer computer;
    REQUIRE_FALSE(computer.update(world,1).throwPressed);
    bool passedEnd=false;
    for (int tick=0; tick<3000 && world.result()==MatchResult::Playing; ++tick)
    {
        stepComputer(world,computer.update(world,1));
        const auto position=world.players()[1].position;
        passedEnd=passedEnd || position.y<2 || position.y>22;
    }
    REQUIRE(passedEnd);
    REQUIRE(world.result()==MatchResult::Player2);
}

TEST_CASE("Computer avoids provoking a tree while navigating to a firing position", "[computer]")
{
    auto arena=emptyArena();
    arena.spawns={{0,{4,12}},{1,{12,12}}};
    arena.props={{3,{8,12},ObstacleKind::BulbedTree}};
    World world({1,3000},arena);
    ComputerPlayer computer;
    REQUIRE_FALSE(computer.update(world,1).throwPressed);
    for (int tick=0; tick<1200 && world.result()==MatchResult::Playing; ++tick)
    {
        stepComputer(world,computer.update(world,1));
        REQUIRE(world.obstacles()[0].bulbsIntact);
        REQUIRE(world.players()[1].stunnedUntil==0);
    }
    REQUIRE(world.result()==MatchResult::Player2);
}

TEST_CASE("Computer reacts to incoming fire with a legal slide", "[computer]")
{
    auto arena=emptyArena();
    arena.spawns={{0,{4,12}},{1,{8,12}}};
    World world({},arena);
    world.step({}, {true,false}, {}, {{{1,0},{}}}, {true,false});
    ComputerPlayer computer;
    const auto command=computer.update(world,1);
    REQUIRE(command.slidePressed);
    REQUIRE(std::abs(command.movement.y)>.9F);
    stepComputer(world,command);
    REQUIRE(world.players()[1].slideUntil>world.tick());
    REQUIRE(world.players()[1].slideReady==world.tick()+World::slideCooldown);
}

TEST_CASE("Computer can leave a valid spawn close to the arena boundary", "[computer]")
{
    auto arena=emptyArena();
    arena.spawns[1].position={23.64F,12};
    World world({1,3000},arena);
    ComputerPlayer computer;
    for (int tick=0; tick<1200 && world.result()==MatchResult::Playing; ++tick)
        stepComputer(world,computer.update(world,1));
    REQUIRE(world.result()==MatchResult::Player2);
}

TEST_CASE("Hurt computer builds defensively when its slide is recharging", "[computer]")
{
    auto arena=emptyArena();
    arena.spawns={{0,{4.5F,12.5F}},{1,{12.7F,12.5F}}};
    World world({},arena);
    world.step({}, {}, {}, {{{1,0},{-1,0}}}, {true,true}, {false,true});
    for (int i=0; i<39; ++i) world.step({});
    world.step({}, {true,false}, {}, {{{1,0},{-1,0}}}, {true,true});
    for (int i=0; i<15; ++i) world.step({});
    REQUIRE(world.players()[1].health==2);
    world.step({}, {true,false});
    REQUIRE(world.players()[1].slideReady>world.tick());
    REQUIRE(world.buildPlacement(1).status==BuildStatus::Ready);
    ComputerPlayer computer;
    const auto command=computer.update(world,1);
    REQUIRE(command.buildPressed);
    REQUIRE_FALSE(command.slidePressed);
    stepComputer(world,command);
    REQUIRE(world.walls().size()==1);
    REQUIRE(world.walls()[0].owner==1);
}

TEST_CASE("Computer decisions replay on the same build and reset for a rematch", "[computer]")
{
    World first, second;
    ComputerPlayer a,b;
    for (int tick=0; tick<900; ++tick)
    {
        stepComputer(first,a.update(first,1));
        stepComputer(second,b.update(second,1));
        for (std::size_t i=0; i<2; ++i)
        {
            REQUIRE(first.players()[i].position.x==second.players()[i].position.x);
            REQUIRE(first.players()[i].position.y==second.players()[i].position.y);
            REQUIRE(first.players()[i].health==second.players()[i].health);
            REQUIRE(first.players()[i].score==second.players()[i].score);
        }
    }
    a.reset();
    first=World{};
    ComputerPlayer fresh;
    const auto reset=a.update(first,1), initial=fresh.update(first,1);
    REQUIRE(reset.movement.x==initial.movement.x);
    REQUIRE(reset.movement.y==initial.movement.y);
    REQUIRE(reset.aim.x==initial.aim.x);
    REQUIRE(reset.throwPressed==initial.throwPressed);
    REQUIRE(idle(a.update(first,2)));
}

TEST_CASE("Computer issues no actions while eliminated", "[computer]")
{
    auto arena=emptyArena();
    arena.spawns={{0,{4,12}},{1,{8,12}}};
    World world({},arena);
    for (int tick=0; tick<45; ++tick)
        world.step({}, {tick%15==0,false}, {}, {{{1,0},{}}}, {true,false});
    REQUIRE(world.players()[1].health==0);
    ComputerPlayer computer;
    REQUIRE(idle(computer.update(world,1)));
}

TEST_CASE("Computer can complete a match on every bundled arena", "[computer][maps]")
{
    for (const auto* name : {"frosty-clearing.json","frosty-crossroads.json","frosty-crossroads.ldtk",
                            "snowfort-courtyard.json","split-ridge.json","polar-loop.json",
                            "candy-cane-village.json","frozen-harbor.json","workshop-yard.json"})
    {
      for (const auto difficulty:{ComputerDifficulty::Easy,ComputerDifficulty::Normal,ComputerDifficulty::Hard})
      {
        INFO(name);
        INFO(difficultyName(difficulty));
        const auto arena=loadArena(std::filesystem::path(SNOWSTORM_TEST_DATA_DIR)/"maps"/name);
        World world({1,3000},arena);
        ComputerPlayer computer(difficulty);
        for (int tick=0; tick<2000 && world.result()==MatchResult::Playing; ++tick)
            stepComputer(world,computer.update(world,1));
        REQUIRE(world.result()==MatchResult::Player2);
      }
    }
}

TEST_CASE("Computer opponents remain playable in each weather condition", "[computer][weather]")
{
    for (const auto mode:{WeatherMode::Dynamic,WeatherMode::Rain,WeatherMode::Snow,WeatherMode::Blizzard})
        for (const auto difficulty:{ComputerDifficulty::Easy,ComputerDifficulty::Normal,ComputerDifficulty::Hard})
        {
            INFO(weatherModeName(mode));
            INFO(difficultyName(difficulty));
            MatchRules rules{1,3600};
            rules.weather=mode;
            rules.weatherSeed=7;
            World world(rules,emptyArena());
            ComputerPlayer computer(difficulty);
            for (int tick=0;tick<3000 && world.result()==MatchResult::Playing;++tick)
                stepComputer(world,computer.update(world,1));
            REQUIRE(world.result()==MatchResult::Player2);
        }
}

TEST_CASE("AI difficulty changes reaction and aim while retaining normal combat rules", "[computer][difficulty]")
{
    REQUIRE(computerTuning(ComputerDifficulty::Easy).reactionTicks==12);
    REQUIRE(computerTuning(ComputerDifficulty::Normal).reactionTicks==6);
    REQUIRE(computerTuning(ComputerDifficulty::Hard).reactionTicks==3);
    auto arena=emptyArena();
    arena.spawns={{0,{8,12}},{1,{14,12}}};
    for (const auto difficulty:{ComputerDifficulty::Easy,ComputerDifficulty::Normal,ComputerDifficulty::Hard})
    {
        ComputerPlayer first(difficulty), second(difficulty);
        World a({10,900},arena), b({10,900},arena);
        for (int tick=0;tick<120;++tick)
        {
            const auto one=first.update(a,1), two=second.update(b,1);
            REQUIRE(one.movement.x==two.movement.x);
            REQUIRE(one.aim.x==two.aim.x);
            REQUIRE(one.aim.y==two.aim.y);
            REQUIRE(one.throwPressed==two.throwPressed);
            REQUIRE(std::hypot(one.movement.x,one.movement.y)<=1.001F);
            if (one.throwPressed && a.tick()>=a.players()[1].slideUntil)
                REQUIRE(a.tick()+1>=a.players()[1].throwReady);
            stepComputer(a,one); stepComputer(b,two);
            REQUIRE(a.players()[1].health==b.players()[1].health);
        }
        first.reset();
        REQUIRE(first.difficulty()==difficulty);
        World fresh({},arena);
        ComputerPlayer reference(difficulty);
        REQUIRE(first.update(fresh,1).aim.x==reference.update(fresh,1).aim.x);
    }
    REQUIRE_THROWS(ComputerPlayer(static_cast<ComputerDifficulty>(99)));
}

TEST_CASE("Every difficulty closes out Quick matches against an idle rival", "[computer][maps][objectives]")
{
    for (const auto* name:{"candy-cane-village.json","frozen-harbor.json","workshop-yard.json"})
    {
        INFO(name);
        const auto arena=loadArena(std::filesystem::path(SNOWSTORM_TEST_DATA_DIR)/"maps"/name);
        for (auto mode:{MatchMode::FreeForAll,MatchMode::KingOfTheHill,
                        MatchMode::LastSnowmanStanding,MatchMode::CaptureTheFlag})
            for (auto difficulty:{ComputerDifficulty::Easy,ComputerDifficulty::Normal,ComputerDifficulty::Hard})
            {
                INFO(static_cast<int>(mode));
                INFO(difficultyName(difficulty));
                Settings settings;
                settings.mode=mode;
                settings.weather=WeatherMode::Clear;
                settings.objectiveSeed=19;
                applyMatchPreset(settings,MatchPreset::Quick);
                World world(settings.matchRules(),arena);
                ComputerPlayer computer(difficulty);
                while (world.result()==MatchResult::Playing)
                    stepComputer(world,computer.update(world,1));
                REQUIRE(world.endReason()!=MatchEnd::TimeLimit);
                REQUIRE(world.result()==(mode==MatchMode::CaptureTheFlag ? MatchResult::TeamB : MatchResult::Player2));
            }
    }
}
