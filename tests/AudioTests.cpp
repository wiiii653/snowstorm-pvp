#include "AudioDirector.hpp"
#include <catch2/catch_test_macros.hpp>
#include <set>
#include <string>

namespace
{
using namespace snowstorm;
bool contains(const std::vector<SoundEvent>& events, Cue cue)
{
    return std::any_of(events.begin(),events.end(),[&](SoundEvent e){ return e.cue==cue; });
}
}

TEST_CASE("Bank entries have unique paths, bounded levels and practical limits", "[audio]")
{
    std::set<std::string> paths;
    REQUIRE(soundBank.size()==static_cast<std::size_t>(Cue::Size));
    for (const auto& s:soundBank)
    {
        CHECK(paths.emplace(s.file).second);
        CHECK(s.gain>0);
        CHECK(s.gain<=1);
        CHECK(s.limit>0);
        CHECK(s.limit<=Voices{}.size());
    }
}

TEST_CASE("A busy pool preserves important cues and steals the oldest weakest channel", "[audio]")
{
    Voices v{};
    v[2]={Cue::Throw,1};
    REQUIRE(chooseVoice(v,Cue::Throw));
    v[3]={Cue::Throw,2};
    CHECK_FALSE(chooseVoice(v,Cue::Throw));
    for (unsigned i=0;i<v.size();++i) v[i]={Cue::Hit,i+5};
    v[8]={Cue::Wall,1};
    v[5]={Cue::Wall,3};
    v[1]={Cue::Match,2};
    CHECK(chooseVoice(v,Cue::Victory)==8);
    CHECK_FALSE(chooseVoice(v,Cue::Glide));
    CHECK_FALSE(chooseVoice(v,Cue::Match));
    CHECK(mixGain(v,Cue::Match)==spec(Cue::Match).gain);
    float sum=0;
    for (auto voice:v) sum+=mixGain(v,voice.cue);
    CHECK(sum<=2.601F);
}

TEST_CASE("Stereo placement is symmetric and tick pitch scatter stays subtle", "[audio]")
{
    CHECK(stereoPan(12,24)==0);
    CHECK(stereoPan(2,20)==-stereoPan(18,20));
    CHECK(stereoPan(-1,20)==-.72F);
    CHECK(stereoPan(42,20)==.72F);
    CHECK(stereoPan(0,0)==0);
    CHECK(pitchVariation(12,2)!=pitchVariation(13,2));
    CHECK(pitchVariation(12,2)!=pitchVariation(12,3));
    for (Tick t=0;t<1000;++t)
    {
        auto pitch=pitchVariation(t,5);
        CHECK(pitch==pitchVariation(t,5));
        CHECK(pitch>=.965F);
        CHECK(pitch<=1.035F);
    }
}

TEST_CASE("Ordinary throws alternate and spent powers have distinctive throws", "[audio]")
{
    CHECK(throwCue(PowerUp::None,0,0)!=throwCue(PowerUp::None,15,0));
    CHECK(throwCue(PowerUp::GiantSnowball,1,1)==Cue::Giant);
    CHECK(throwCue(PowerUp::TripleShot,1,1)==Cue::Triple);
    CHECK(ambience(WeatherKind::Blizzard)==Cue::Blizzard);
    CHECK(ambience(WeatherKind::Rain)==Cue::Rain);
    CHECK(ambience(WeatherKind::Snow)==Cue::Wind);
    World world;
    AudioFrame before(world);
    CHECK(matchSounds(before,world).empty());
    world.step({},{true});
    CHECK(contains(matchSounds(before,world),Cue::Throw));
    before=AudioFrame(world);
    world.step({},{true});
    CHECK(matchSounds(before,world).empty());
}

TEST_CASE("Slide start leads to glide and exactly one stop", "[audio]")
{
    World world;
    unsigned start=0, glide=0, stop=0;
    for (unsigned i=0;i<60;++i)
    {
        AudioFrame before(world);
        world.step({},{},{},{},{},{true});
        auto events=matchSounds(before,world);
        start+=contains(events,Cue::Slide);
        glide+=contains(events,Cue::Glide);
        stop+=contains(events,Cue::Stop);
    }
    CHECK(start==1);
    CHECK(glide>1);
    CHECK(stop==1);
}

TEST_CASE("Temporary cover cracks then shatters without generic impact doubling", "[audio]")
{
    World world;
    world.step({{{1,0},{}}});
    AudioFrame initial(world);
    world.step({},{},{true});
    REQUIRE(contains(matchSounds(initial,world),Cue::Build));
    unsigned cracks=0, breaks=0;
    for (unsigned i=0;i<45;++i)
    {
        AudioFrame before(world);
        world.step({},{true});
        auto events=matchSounds(before,world);
        cracks+=contains(events,Cue::Crack);
        breaks+=contains(events,Cue::Shatter);
        CHECK_FALSE(contains(events,Cue::Wall));
    }
    CHECK(cracks==2);
    CHECK(breaks==1);
}

TEST_CASE("Final seconds beep once each and resolve to a single draw jingle", "[audio]")
{
    MatchRules rules;
    rules.duration=11*ticksPerSecond;
    World world(rules);
    unsigned last=0;
    while (world.result()==MatchResult::Playing)
    {
        AudioFrame before(world);
        world.step({});
        auto events=matchSounds(before,world);
        last+=contains(events,Cue::Last);
        if (world.result()==MatchResult::Draw)
        {
            REQUIRE(events.size()==1);
            CHECK(events.front().cue==Cue::Draw);
        }
    }
    CHECK(last==10);
}

TEST_CASE("Tree and snowman impacts are distinct and only sound once", "[audio]")
{
    for (auto kind:{ObstacleKind::Tree,ObstacleKind::Snowman})
    {
        auto arena=defaultArena();
        arena.props={{99,{7,4},kind}};
        World world({},arena);
        unsigned hits=0;
        for (int i=0;i<15;++i)
        {
            AudioFrame before(world);
            world.step({},{i==0},{},{{{1,0},{}}},{true});
            hits+=contains(matchSounds(before,world),kind==ObstacleKind::Tree ? Cue::Tree : Cue::Snowman);
        }
        CHECK(hits==1);
    }
}

TEST_CASE("Hill progress rises in pitch then yields a point, match point and victory", "[audio]")
{
    MatchRules rules;
    rules.mode=MatchMode::KingOfTheHill;
    rules.scoreLimit=2;
    auto arena=defaultArena();
    arena.props.clear();
    arena.hillPoints={{4,4}};
    World world(rules,arena);
    float pitch=0;
    unsigned taps=0;
    for (Tick t=1;t<=2*World::hillPointTicks;++t)
    {
        AudioFrame before(world);
        world.step({});
        auto events=matchSounds(before,world);
        if (t<World::hillPointTicks)
            for (auto e:events)
                if (e.cue==Cue::Capture)
                {
                    CHECK(e.pitch>pitch);
                    pitch=e.pitch;
                    ++taps;
                }
        if (t==World::hillPointTicks)
        {
            CHECK(contains(events,Cue::Point));
            CHECK(contains(events,Cue::Match));
        }
        else CHECK_FALSE(contains(events,Cue::Match));
        if (t==2*World::hillPointTicks) CHECK(contains(events,Cue::Victory));
    }
    CHECK(taps==3);
}

TEST_CASE("Flag cues follow steals, carrier knockouts, recovery and team wins","[audio][ctf]")
{
    MatchRules rules;
    rules.mode=MatchMode::CaptureTheFlag;
    rules.scoreLimit=1;
    auto arena=defaultArena();
    arena.props.clear();
    arena.spawns={{0,{11,12}},{1,{15,12}}};
    World world(rules,arena);
    const auto step=[&](float move, bool fire=false) {
        AudioFrame before(world);
        std::array<Vector2,maxPlayers> movement{},aim{};
        movement[0]={move,0};
        aim[1]={-1,0};
        world.step(movement,{false,fire},{},aim);
        return matchSounds(before,world);
    };
    for (int n=0;n<60 && !world.flags()[1].carrier;++n)
    {
        const auto cues=step(1);
        CHECK(contains(cues,Cue::FlagPickup)==world.flags()[1].carrier.has_value());
        CHECK(contains(cues,Cue::FlagAlarm)==world.flags()[1].carrier.has_value());
    }
    REQUIRE(world.flags()[1].carrier==0);
    SECTION("Capture replaces generic score and finish sounds")
    {
        for (int n=0;n<60 && world.result()==MatchResult::Playing;++n)
        {
            const auto cues=step(-1);
            CHECK(contains(cues,Cue::FlagCapture)==(world.teamScore(0)==1));
            CHECK_FALSE(contains(cues,Cue::FlagReturn));
            CHECK_FALSE(contains(cues,Cue::Draw));
            CHECK_FALSE(contains(cues,Cue::Point));
        }
        REQUIRE(world.result()==MatchResult::TeamA);
    }
    SECTION("A dropped flag returns once on its deadline")
    {
        while (world.players()[0].position.x>13) step(-1);
        for (int n=0;n<120 && world.players()[0].health;++n)
        {
            const auto cues=step(0,true);
            CHECK(contains(cues,Cue::FlagDrop)==!world.players()[0].health);
        }
        REQUIRE(world.flags()[1].returnAt>world.tick());
        const auto deadline=world.flags()[1].returnAt;
        while (world.tick()<=deadline)
        {
            const auto cues=step(0);
            CHECK(contains(cues,Cue::FlagReturn)==(world.tick()==deadline));
        }
    }
}
