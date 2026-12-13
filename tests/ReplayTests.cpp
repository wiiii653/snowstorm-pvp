#include "InstantReplay.hpp"
#include "AudioDirector.hpp"
#include "snowstorm/ai/ComputerPlayer.hpp"
#include "snowstorm/data/Files.hpp"
#include <catch2/catch_test_macros.hpp>
#include <functional>

namespace
{
using namespace snowstorm;

// Same-process comparison of observable state. Hash scalar values, never object
// representations (padding and vector addresses need not survive a copy).
std::uint64_t stateHash(const World& world)
{
    std::uint64_t h=14695981039346656037ULL;
    const auto mix=[&](auto... fields) {
        ((h=(h^std::hash<decltype(fields)>{}(fields))*1099511628211ULL),...);
    };
    const auto w=world.weather();
    mix(world.tick(),world.result(),world.endReason(),w.kind,w.next,w.wind.x,w.wind.y,w.changesAt,w.windChangesAt);
    mix(world.rules().mode,world.players().size());
    if (world.captureTheFlag())
    {
        for (std::size_t slot=0;slot<world.players().size();++slot)
            mix(flagTeam(slot),world.players()[slot].score);
        for (std::size_t team=0;team<2;++team)
        {
            const auto& flag=world.flags()[team];
            mix(world.teamScore(team),flag.home.x,flag.home.y,flag.position.x,flag.position.y,
                flag.carrier.value_or(maxPlayers),flag.returnAt,flag.atHome());
        }
    }
    const auto& stats=world.stats();
    mix(stats.contestedTicks,stats.longestScoreGap,stats.lastScoreChange);
    for (const auto& s:stats.players)
    {
        mix(s.throws,s.projectiles,s.hits,s.knockouts,s.knockedOut,s.walls,s.dodges,s.captureTicks,s.survivalTicks);
        for (auto count:s.powers) mix(count);
    }
    for (const auto& p:world.players())
    {
        mix(p.position.x,p.position.y,p.facing.x,p.facing.y,p.health,p.lives,p.score,p.throwReady,p.buildReady,
            p.buildStartedAt,p.buildFeedbackUntil,p.lastBuildStatus,p.respawnAt,p.knockedOutAt,p.protectedUntil,
            p.stunnedUntil,p.duckUntil,p.slideUntil,p.slideReady,p.slideDirection.x,p.slideDirection.y,
            p.slideShotsRemaining,p.power.kind,p.power.expiresAt,p.power.throwsRemaining);
    }
    for (const auto& b:world.snowballs())
        mix(b.id,b.position.x,b.position.y,b.velocity.x,b.velocity.y,b.owner,b.expiresAt,b.radius,b.power);
    for (const auto& b:world.walls()) mix(b.id,b.center.x,b.center.y,b.owner,b.expiresAt,b.health,b.meltRemaining);
    for (const auto& b:world.meltedWalls()) mix(b.x,b.y);
    for (const auto& b:world.obstacles())
        mix(b.id,b.kind,b.center.x,b.center.y,b.bulbsIntact,b.reactionAt,b.reactionReady,b.reactionTarget.x,
            b.reactionTarget.y,b.shatteredUntil,b.bulbsReady,b.snowShedAt);
    for (const auto& b:world.impacts()) mix(b.position.x,b.position.y,b.expiresAt);
    for (const auto& b:world.playerHits()) mix(b.player,b.owner,b.outcome,b.power);
    if (const auto& p=world.present()) mix(p->center.x,p->center.y,p->kind,p->spawnedAt);
    if (const auto& hill=world.hill())
    {
        mix(hill->center.x,hill->center.y,hill->next.x,hill->next.y,hill->movesAt,hill->occupants);
        for (auto progress:hill->progress) mix(progress);
    }
    return h;
}

TEST_CASE("Recorded bot commands reproduce every retained tick after snapshot eviction", "[replay]")
{
    for (auto mode:{MatchMode::FreeForAll,MatchMode::KingOfTheHill,MatchMode::LastSnowmanStanding,MatchMode::CaptureTheFlag})
    for (auto weather:{WeatherMode::Dynamic,WeatherMode::Clear,WeatherMode::Rain,WeatherMode::Snow,WeatherMode::Blizzard})
    for (std::size_t count=2;count<=4;++count)
    {
        if (!validPlayerCount(mode,count)) continue;
        CAPTURE(mode,weather,count);
        MatchRules rules;
        rules.mode=mode;
        rules.weather=weather;
        rules.playerCount=count;
        rules.weatherSeed=456;
        rules.objectiveSeed=915;
        rules.presentDrops=true;
        rules.duration=747;
        rules.scoreLimit=50;
        World world(rules);
        ReplayTape tape;
        std::array<ComputerPlayer,maxPlayers> bots;
        std::vector<std::uint64_t> hashes{stateHash(world)};
        while (world.result()==MatchResult::Playing)
        {
            TickCommands input;
            for (std::size_t i=0;i<count;++i)
            {
                const auto cmd=bots[i].update(world,i);
                input.movement[i]=cmd.movement;
                input.aim[i]=cmd.aim;
                input.twinStick[i]=true;
                input.throws[i]=cmd.throwPressed;
                input.builds[i]=cmd.buildPressed;
                input.slides[i]=cmd.slidePressed;
            }
            tape.recordAndStep(world,input);
            hashes.push_back(stateHash(world));
            REQUIRE(tape.size()<=ReplayTape::capacity);
            REQUIRE(tape.size()>=std::min<Tick>(world.tick(),10*ticksPerSecond));
        }
        InstantReplay clip(tape,true);
        REQUIRE(clip.remaining()==std::min<Tick>(world.tick(),10*ticksPerSecond));
        REQUIRE(stateHash(clip.world())==hashes.at(world.tick()-clip.remaining()));
        World copy=tape.first();
        REQUIRE(copy.tick()+tape.size()==world.tick());
        REQUIRE(stateHash(copy)==hashes.at(copy.tick()));
        for (Tick i=0;i<tape.size();++i)
        {
            tape.at(i).apply(copy);
            REQUIRE(stateHash(copy)==hashes.at(copy.tick()));
        }
        REQUIRE(stateHash(world)==hashes.back());
    }
}

TEST_CASE("Results replay isolates input, warm-up, speed, pause, skip and finish audio", "[replay]")
{
    LocalMenu menu;
    menu.show(LocalScreen::Results);
    REQUIRE(menu.input({0,0,true})==MenuAction::Restart);
    REQUIRE(menu.input({0,1,true})==MenuAction::Replay);
    REQUIRE(menu.input({0,0,false,false,true})==MenuAction::Restart);
    ReplayTape tape;
    MatchRules rules;
    rules.duration=513;
    World live(rules);
    while (live.result()==MatchResult::Playing) tape.recordAndStep(live,{});
    const auto original=stateHash(live);
    InstantReplay replay(tape,true);
    REQUIRE(replay.remaining()==InstantReplay::highlight);
    REQUIRE_FALSE(replay.slow());
    int observations=0, finishes=0;
    AudioFrame previous(replay.world());
    const auto play=[&](const World& frame) {
        ++observations;
        for (auto event:matchSounds(previous,frame)) if (event.cue==Cue::Draw) ++finishes;
        previous=AudioFrame(frame);
    };
    replay.input({0,0,true});
    replay.advance(tickSeconds,play);
    REQUIRE(replay.paused());
    REQUIRE(observations==0);
    replay.input({0,0,true});
    replay.advance(tickSeconds,play);
    REQUIRE(observations==1);
    replay.input({-1});
    previous=AudioFrame(replay.world());
    REQUIRE(replay.progress()==0);
    for (int i=0;i<255;++i) replay.advance(tickSeconds,play);
    REQUIRE(replay.slow());
    replay.advance(tickSeconds,play);
    REQUIRE(replay.remaining()==45);
    replay.advance(tickSeconds,play);
    REQUIRE(replay.remaining()==44);
    replay.input({1});
    REQUIRE_FALSE(replay.slow());
    for (int i=0;i<90;++i) replay.advance(tickSeconds,play);
    REQUIRE(replay.finished());
    REQUIRE(stateHash(replay.world())==original);
    REQUIRE(finishes==1);
    REQUIRE(observations==301);
    InstantReplay plain(tape,false);
    plain.input({1});
    for (int i=0;i<299;++i) plain.advance(tickSeconds,play);
    REQUIRE_FALSE(plain.slow());
    REQUIRE(plain.remaining()==1);
    plain.input({0,0,false,true});
    plain.advance(tickSeconds,play);
    REQUIRE(plain.finished());
    REQUIRE(finishes==1);
    REQUIRE(stateHash(live)==original);
}

TEST_CASE("A teammate capture plays once in a CTF replay and leaves the result intact","[replay][ctf][audio]")
{
    MatchRules rules;
    rules.mode=MatchMode::CaptureTheFlag;
    rules.playerCount=4;
    rules.scoreLimit=1;
    auto arena=defaultArena();
    arena.props.clear();
    arena.spawns={{0,{11,12}},{1,{15,12}},{2,{13,12}},{3,{15,15}}};
    World live(rules,arena);
    ReplayTape tape;
    for (int n=0;n<100 && live.result()==MatchResult::Playing;++n)
    {
        TickCommands cmd;
        cmd.movement[2]={live.flags()[1].carrier ? -1.F : 1.F,0};
        tape.recordAndStep(live,cmd);
    }
    REQUIRE(live.result()==MatchResult::TeamA);
    REQUIRE(live.players()[0].score==0);
    const auto original=stateHash(live);
    InstantReplay replay(tape,true);
    AudioFrame previous(replay.world());
    int captures=0, alarms=0;
    for (int n=0;n<250 && !replay.finished();++n)
        replay.advance(tickSeconds,[&](const World& frame) {
            for (auto event:matchSounds(previous,frame))
            {
                if (event.cue==Cue::FlagCapture) ++captures;
                if (event.cue==Cue::FlagAlarm) ++alarms;
            }
            previous=AudioFrame(frame);
        });
    REQUIRE(replay.finished());
    CHECK(alarms==1);
    CHECK(captures==1);
    CHECK(replay.world().teamScore(0)==1);
    CHECK(stateHash(replay.world())==original);
    CHECK(stateHash(live)==original);
}

TEST_CASE("Short rematch replaces the previous tape and needs no replay settings", "[replay]")
{
    const auto settings=parseSettings(R"({"version":1,"animations":false,"score_limit":3})");
    ReplayTape tape;
    World first(settings.matchRules());
    for (int i=0;i<400;++i) tape.recordAndStep(first,{});
    auto rules=settings.matchRules();
    rules.duration=1;
    World next(rules);
    tape.recordAndStep(next,{});
    REQUIRE(tape.size()==1);
    REQUIRE(tape.first().tick()==0);
    InstantReplay replay(tape,settings.animations);
    REQUIRE_FALSE(replay.slow());
    replay.input({0,0,false,false,true});
    REQUIRE(replay.finished());
    REQUIRE_FALSE(settings.matchLog);
}
}

TEST_CASE("Automatic highlights require a decisive event and enabled motion", "[replay]")
{
    for (auto reason:{MatchEnd::ScoreLimit,MatchEnd::LastSurvivor,MatchEnd::NoSurvivors})
    {
        CHECK(autoHighlight(reason,true,true));
        CHECK_FALSE(autoHighlight(reason,false,true));
        CHECK_FALSE(autoHighlight(reason,true,false));
    }
    CHECK_FALSE(autoHighlight(MatchEnd::TimeLimit,true,true));
    CHECK_FALSE(autoHighlight(MatchEnd::Playing,true,true));
}

TEST_CASE("Automatic highlights run once at half speed and any confirm, start or back skips", "[replay]")
{
    ReplayTape tape;
    World live;
    for (int i=0;i<500;++i) tape.recordAndStep(live,{});
    InstantReplay replay(tape,true,true);
    REQUIRE(replay.remaining()==4*ticksPerSecond);
    const auto silent=[](const World&) {};
    replay.advance(tickSeconds,silent);
    REQUIRE(replay.remaining()==120);
    replay.advance(tickSeconds,silent);
    replay.input({-1});
    replay.input({1});
    REQUIRE(replay.slow());
    REQUIRE(replay.remaining()==119);
    for (int i=0;i<300;++i) replay.advance(tickSeconds,silent);
    REQUIRE(replay.finished());
    REQUIRE(stateHash(replay.world())==stateHash(live));
    for (auto command:{MenuCommand{0,0,true},MenuCommand{0,0,false,true},MenuCommand{0,0,false,false,true}})
    {
        InstantReplay clip(tape,true,true);
        clip.input(command);
        clip.advance(tickSeconds,silent);
        CHECK(clip.finished());
        CHECK(clip.remaining()==120);
    }
}
