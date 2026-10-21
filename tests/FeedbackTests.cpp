#include "CombatFeedback.hpp"
#include "PlayerSprite.hpp"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("Football slide poses follow their own entry and recovery across weather",
          "[feedback][animation][slide]")
{
    for (const auto mode : {snowstorm::WeatherMode::Clear, snowstorm::WeatherMode::Rain,
                            snowstorm::WeatherMode::Snow, snowstorm::WeatherMode::Blizzard})
    {
        auto arena = snowstorm::defaultArena();
        arena.obstacles.clear();
        arena.props.clear();
        snowstorm::MatchRules rules;
        rules.weather = mode;
        snowstorm::World world(rules, arena);
        snowstorm::CombatFeedback feedback;
        feedback.reset(world);
        // Start at a nonzero, unaligned global tick: entry must still be pose zero.
        for (int i = 0; i < 17; ++i)
        {
            world.step({});
            feedback.observe(world);
        }
        world.step({{{1, 0}, {}}}, {}, {}, {}, {}, {true, false});
        feedback.observe(world);
        const auto started = world.tick();
        std::array<bool, 6> seen{};
        while (world.tick() < world.players()[0].slideUntil)
        {
            const auto elapsed = feedback.values()[0].slideTicks;
            const auto remaining = world.players()[0].slideUntil - world.tick();
            REQUIRE(elapsed == world.tick() - started);
            const auto pose = snowstorm::playerSprite::slidePose(elapsed, remaining, true);
            if (elapsed == 0)
                REQUIRE(pose == 0);
            if (remaining == 1)
                REQUIRE(pose == 5);
            seen[static_cast<std::size_t>(pose)] = true;
            REQUIRE(snowstorm::playerSprite::slidePose(elapsed, remaining, false) == 2);
            feedback.observe(world);
            REQUIRE(feedback.values()[0].slideTicks == elapsed);
            // Rejected repeat presses must not restart the animation.
            world.step({}, {}, {}, {}, {}, {true, false});
            feedback.observe(world);
        }
        for (const auto pose : seen)
            REQUIRE(pose);
        REQUIRE(feedback.values()[0].slideTicks == 0);
        feedback.reset(snowstorm::World{});
        REQUIRE(feedback.values()[0].slideTicks == 0);
    }
}

TEST_CASE("Character stride follows travelled distance and settles when movement stops",
          "[feedback][animation]")
{
    auto arena = snowstorm::defaultArena();
    arena.obstacles.clear();
    arena.props.clear();
    arena.spawns = {{0, {8, 8}}, {1, {16, 16}}};
    snowstorm::World full({}, arena), half({}, arena);
    snowstorm::CombatFeedback fullFeedback, halfFeedback;
    fullFeedback.reset(full);
    halfFeedback.reset(half);
    for (int i = 0; i < 6; ++i)
    {
        full.step({{{1, 0}, {}}});
        fullFeedback.observe(full);
        half.step({{{0.5F, 0}, {}}});
        halfFeedback.observe(half);
    }
    REQUIRE(fullFeedback.values()[0].moving);
    REQUIRE(halfFeedback.values()[0].moving);
    REQUIRE(fullFeedback.values()[0].stride ==
            Catch::Approx(2 * halfFeedback.values()[0].stride).margin(0.00001));
    const auto moving = fullFeedback.values()[0];
    for (int i = 0; i < 20; ++i)
        fullFeedback.observe(full);
    REQUIRE(fullFeedback.values()[0].stride == moving.stride);
    REQUIRE(fullFeedback.values()[0].animationTick == moving.animationTick);
    full.step({});
    fullFeedback.observe(full);
    REQUIRE_FALSE(fullFeedback.values()[0].moving);
    REQUIRE(fullFeedback.values()[0].stride == 0);
    REQUIRE(fullFeedback.values()[0].idleTicks == 1);
    for (int i = 0; i < 40; ++i)
    {
        full.step({});
        fullFeedback.observe(full);
    }
    REQUIRE(fullFeedback.values()[0].idleTicks == 41);
    for (int i = 0; i < 20; ++i)
        fullFeedback.observe(full);
    REQUIRE(fullFeedback.values()[0].idleTicks == 41);
}

TEST_CASE("Blocked and sliding characters do not walk in place", "[feedback][animation]")
{
    auto arena = snowstorm::defaultArena();
    arena.obstacles.clear();
    arena.props.clear();
    arena.spawns = {{0, {23.5F, 4}}, {1, {4, 20}}};
    snowstorm::World world({}, arena);
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    for (int i = 0; i < 8; ++i)
    {
        world.step({{{1, 0}, {}}});
        feedback.observe(world);
    }
    REQUIRE_FALSE(feedback.values()[0].moving);
    REQUIRE(feedback.values()[0].stride == 0);
    REQUIRE(feedback.values()[0].idleTicks > 0);
    world.step({{{-1, 0}, {}}}, {}, {}, {}, {}, {true, false});
    feedback.observe(world);
    REQUIRE(world.tick() < world.players()[0].slideUntil);
    REQUIRE_FALSE(feedback.values()[0].moving);
    REQUIRE(feedback.values()[0].stride == 0);
    REQUIRE(feedback.values()[0].idleTicks == 0);
    const auto position = world.players()[0].position.x;
    world.step({});
    feedback.observe(world);
    REQUIRE(world.players()[0].position.x < position);
    REQUIRE_FALSE(feedback.values()[0].moving);
}

TEST_CASE("Throw follow-through starts only on accepted shots without stopping stride",
          "[feedback][animation]")
{
    auto arena = snowstorm::defaultArena();
    arena.obstacles.clear();
    arena.props.clear();
    snowstorm::World world({}, arena);
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    world.step({{{1, 0}, {}}}, {true, false});
    feedback.observe(world);
    REQUIRE(feedback.values()[0].throwTicks == snowstorm::PlayerFeedback::throwDuration);
    const auto stride = feedback.values()[0].stride;
    for (int i = 0; i < 20; ++i)
        feedback.observe(world);
    REQUIRE(feedback.values()[0].throwTicks == snowstorm::PlayerFeedback::throwDuration);
    world.step({{{1, 0}, {}}}, {true, false});
    feedback.observe(world);
    REQUIRE(feedback.values()[0].throwTicks == snowstorm::PlayerFeedback::throwDuration - 1);
    REQUIRE(feedback.values()[0].stride > stride);
    for (snowstorm::Tick i = 1; i < snowstorm::PlayerFeedback::throwDuration; ++i)
    {
        world.step({}, {true, false});
        feedback.observe(world);
    }
    REQUIRE(feedback.values()[0].throwTicks == 0);
    // An accepted slide refills rapid shots; even consecutive presses retrigger the pose.
    for (int i = 0; i < 3; ++i)
    {
        world.step({}, {true, false}, {}, {}, {}, {i == 0, false});
        feedback.observe(world);
        REQUIRE(feedback.values()[0].throwTicks == snowstorm::PlayerFeedback::throwDuration);
    }
    feedback.reset(snowstorm::World{});
    REQUIRE(feedback.values()[0].throwTicks == 0);
    REQUIRE(feedback.values()[0].stride == 0);
    REQUIRE(feedback.values()[0].idleTicks == 0);
}

TEST_CASE("Character animation stays frozen in a finished match", "[feedback][animation]")
{
    snowstorm::MatchRules rules;
    rules.duration = 5;
    snowstorm::World world(rules);
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    world.step({}, {true, false});
    feedback.observe(world);
    while (world.result() == snowstorm::MatchResult::Playing)
    {
        world.step({});
        feedback.observe(world);
    }
    const auto pose = feedback.values()[0];
    REQUIRE(pose.throwTicks > 0);
    for (int i = 0; i < 20; ++i)
    {
        world.step({});
        feedback.observe(world);
    }
    REQUIRE(feedback.values()[0].animationTick == pose.animationTick);
    REQUIRE(feedback.values()[0].idleTicks == pose.idleTicks);
    REQUIRE(feedback.values()[0].throwTicks == pose.throwTicks);
}

TEST_CASE("Combat effects follow ticks and leave paused frames unchanged", "[feedback]")
{
    snowstorm::World world;
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    world.step({}, {true,false}); feedback.observe(world);
    REQUIRE(feedback.values()[0].recoil==1);
    REQUIRE(feedback.values()[1].recoil==0);
    for (int i=0;i<20;++i) feedback.observe(world);
    REQUIRE(feedback.values()[0].recoil==1);
    world.step({}); feedback.observe(world);
    REQUIRE(feedback.values()[0].recoil<1);
    REQUIRE(feedback.values()[0].recoil>0);
    for (int i=0;i<5;++i) { world.step({}); feedback.observe(world); }
    REQUIRE(feedback.values()[0].recoil==0);
    world.step({}, {true,false}); // Still on cooldown: no animation.
    feedback.observe(world);
    REQUIRE(feedback.values()[0].recoil==0);
    feedback.reset(snowstorm::World{});
    REQUIRE(feedback.values()[0].recoil==0);
}
TEST_CASE("Damage and elimination trigger feedback without altering gameplay", "[feedback]")
{
    auto arena=snowstorm::defaultArena();
    arena.obstacles.clear();
    arena.spawns={{0,{4,4}},{1,{6,4}}};
    snowstorm::World world({},arena), reference({},arena);
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    const auto tick=[&](bool fire) {
        const std::array<snowstorm::Vector2,2> aim{{{1,0},{}}};
        world.step({}, {fire,false}, {}, aim,{true,false});
        reference.step({}, {fire,false}, {}, aim,{true,false});
        feedback.observe(world);
        REQUIRE(world.players()[1].health==reference.players()[1].health);
        REQUIRE(world.players()[0].score==reference.players()[0].score);
        REQUIRE(world.tick()==reference.tick());
        REQUIRE(world.snowballs().size()==reference.snowballs().size());
    };
    bool sawFlash=false, sawScore=false;
    for (int i=0;i<60;++i)
    {
        tick(i%20==0);
        sawFlash=sawFlash || feedback.values()[1].flash>0;
        sawScore=sawScore || feedback.values()[0].scorePop>0;
    }
    REQUIRE(sawFlash);
    REQUIRE(sawScore);
    REQUIRE(world.players()[0].score==1);
    for (int i=0;i<100;++i) tick(false);
    REQUIRE(feedback.values()[0].recoil==0);
    REQUIRE(feedback.values()[1].flash==0);
    REQUIRE(feedback.values()[0].scorePop==0);
    feedback.observe(snowstorm::World{}); // Tick rewind/rematch resets tracks.
    REQUIRE(feedback.values()[0].scorePop==0);
}

TEST_CASE("Sliding shots trigger recoil while absorbed hits produce no damage flash", "[feedback][slide]")
{
    auto arena=snowstorm::defaultArena();
    arena.obstacles.clear();
    arena.props.clear();
    arena.spawns={{0,{4,4}},{1,{6,4}}};
    snowstorm::World world({},arena);
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    world.step({{{1,0},{}}}, {true,true}, {}, {{{1,0},{-1,0}}}, {true,true}, {true,false});
    feedback.observe(world);
    REQUIRE(feedback.values()[0].recoil==1);
    for (int i=0;i<5;++i) { world.step({}); feedback.observe(world); }
    REQUIRE(world.players()[0].health==3);
    REQUIRE(world.players()[1].health==2);
    REQUIRE(feedback.values()[0].flash==0);
    REQUIRE(feedback.values()[1].flash>0);
}

TEST_CASE("Arcade cues emit once for accepted actions and clear on rematch", "[feedback][arcade]")
{
    snowstorm::World world;
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    world.step({{{1,0},{}}},{true,false},{},{},{},{true,false});
    feedback.observe(world);
    REQUIRE(feedback.events().size()==2);
    REQUIRE(feedback.events()[0].cue==snowstorm::ArcadeCue::Throw);
    REQUIRE(feedback.events()[1].cue==snowstorm::ArcadeCue::Slide);
    REQUIRE(feedback.bursts().size()==1);
    feedback.observe(world); // A repeated render must never replay a sound.
    REQUIRE(feedback.events().empty());
    REQUIRE(feedback.bursts().size()==1);
    world.step({}, {}, {}, {}, {}, {true,false}); // Slide cooldown rejects reactivation.
    feedback.observe(world);
    REQUIRE(feedback.events().empty());
    for (int i=0;i<23;++i) { world.step({}); feedback.observe(world); }
    REQUIRE(feedback.bursts().empty());
    feedback.reset(snowstorm::World{});
    REQUIRE(feedback.events().empty());
    REQUIRE(feedback.bursts().empty());
}

TEST_CASE("Arcade damage knockout and respawn cues reflect actual health transitions", "[feedback][arcade]")
{
    auto arena=snowstorm::defaultArena();
    arena.obstacles.clear();
    arena.props.clear();
    arena.spawns={{0,{4,4}},{1,{6,4}}};
    snowstorm::World world({},arena);
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    std::array<int,8> counts{};
    for (int tick=0;tick<150;++tick)
    {
        world.step({}, {tick==0 || tick==20 || tick==40,false},{},{{{1,0},{}}},{true,false});
        feedback.observe(world);
        for (const auto& event:feedback.events()) ++counts[static_cast<std::size_t>(event.cue)];
    }
    REQUIRE(counts[static_cast<std::size_t>(snowstorm::ArcadeCue::Throw)]==3);
    REQUIRE(counts[static_cast<std::size_t>(snowstorm::ArcadeCue::Hit)]==2);
    REQUIRE(counts[static_cast<std::size_t>(snowstorm::ArcadeCue::Knockout)]==1);
    REQUIRE(counts[static_cast<std::size_t>(snowstorm::ArcadeCue::Respawn)]==1);
}

TEST_CASE("A finished match emits one fanfare even when the final world keeps rendering", "[feedback][arcade]")
{
    snowstorm::MatchRules rules;
    rules.duration=1;
    snowstorm::World world(rules);
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    world.step({});
    feedback.observe(world);
    REQUIRE(feedback.events().size()==1);
    REQUIRE(feedback.events()[0].cue==snowstorm::ArcadeCue::Finish);
    for (int i=0;i<10;++i) { world.step({}); feedback.observe(world); REQUIRE(feedback.events().empty()); }
}

TEST_CASE("Building and bulb shattering emit only when the world accepts the change", "[feedback][arcade]")
{
    snowstorm::CombatFeedback feedback;
    SECTION("Rejected build is silent")
    {
        snowstorm::World world;
        feedback.reset(world);
        world.step({}, {}, {true,false});
        feedback.observe(world);
        REQUIRE(feedback.events().empty());
        world.step({{{1,0},{}}});
        feedback.observe(world);
        world.step({}, {}, {true,false});
        feedback.observe(world);
        REQUIRE(feedback.events().size()==1);
        REQUIRE(feedback.events()[0].cue==snowstorm::ArcadeCue::Build);
    }
    SECTION("Bulbs break once")
    {
        auto arena=snowstorm::defaultArena();
        arena.spawns={{0,{12,4}},{1,{20,20}}};
        snowstorm::World world({},arena);
        feedback.reset(world);
        int shatters=0;
        for (int i=0;i<40;++i)
        {
            world.step({}, {i%20==0,false}, {}, {{{0,1},{}}}, {true,false});
            feedback.observe(world);
            for (const auto& event:feedback.events())
                if (event.cue==snowstorm::ArcadeCue::Shatter) ++shatters;
        }
        REQUIRE(shatters==1);
    }
}

TEST_CASE("Every rapid slide shot produces its own recoil and audio cue", "[feedback][slide]")
{
    snowstorm::World world;
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    for (int i=0;i<3;++i)
    {
        world.step({}, {true,false}, {}, {}, {}, {i==0,false});
        feedback.observe(world);
        int shots=0;
        for (const auto& event:feedback.events())
            if (event.cue==snowstorm::ArcadeCue::Throw) ++shots;
        REQUIRE(shots==1);
        REQUIRE(feedback.values()[0].recoil==1);
    }
    world.step({}, {true,false});
    feedback.observe(world);
    REQUIRE(feedback.events().empty());
}

TEST_CASE("Contact notices identify slide blocks and expire only with simulation ticks", "[feedback][combat]")
{
    auto arena=snowstorm::defaultArena();
    arena.obstacles.clear(); arena.props.clear();
    arena.spawns={{0,{4,4}},{1,{6,4}}};
    snowstorm::World world({},arena);
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    world.step({{{1,0},{}}}, {false,true}, {}, {{{1,0},{-1,0}}}, {true,true}, {true,false});
    feedback.observe(world);
    bool blocked=false;
    for (int i=0;i<8;++i)
    {
        world.step({});
        for (const auto& hit:world.playerHits())
        {
            REQUIRE(hit.player==0);
            REQUIRE(hit.owner==1);
            REQUIRE(hit.outcome==snowstorm::HitOutcome::SlideBlock);
            blocked=true;
        }
        feedback.observe(world);
    }
    REQUIRE(blocked);
    REQUIRE(world.players()[0].health==3);
    REQUIRE(feedback.notices()[0].kind==snowstorm::NoticeKind::SlideBlock);
    REQUIRE(feedback.values()[0].flash==0);
    const auto until=feedback.notices()[0].until;
    for (int i=0;i<10;++i) feedback.observe(world);
    REQUIRE(feedback.notices()[0].until==until);
    while (world.tick()<until) { world.step({}); feedback.observe(world); }
    REQUIRE(feedback.notices()[0].kind==snowstorm::NoticeKind::None);
    REQUIRE(world.playerHits().empty());
    feedback.reset(snowstorm::World{});
    REQUIRE(feedback.notices()[0].until==0);
}

TEST_CASE("Tree notices explain the difference between shooting and contact stuns", "[feedback][obstacles]")
{
    auto arena=snowstorm::defaultArena();
    arena.obstacles.clear();
    arena.props={{3,{6,4},snowstorm::ObstacleKind::BulbedTree}};
    arena.spawns={{0,{4,4}},{1,{20,20}}};
    snowstorm::World world({},arena);
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    bool shot=false;
    SECTION("Shoot") { shot=true; }
    SECTION("Bump") {}
    for (int i=0;i<15 && feedback.notices()[0].kind==snowstorm::NoticeKind::None;++i)
    {
        world.step({{shot ? snowstorm::Vector2{} : snowstorm::Vector2{1,0},{}}},
                   {shot && i==0,false}, {}, {{{1,0},{}}}, {true,false});
        feedback.observe(world);
    }
    REQUIRE(feedback.notices()[0].kind==(shot ? snowstorm::NoticeKind::TreeShot : snowstorm::NoticeKind::TreeBump));
}

TEST_CASE("Melted walls leave temporary puddles that freeze and reset with the match", "[feedback][walls]")
{
    snowstorm::World world;
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    world.step({{{1,0},{}}}); feedback.observe(world);
    world.step({}, {}, {true,false}); feedback.observe(world);
    REQUIRE(world.walls().size()==1);
    const auto wall=world.walls().front();
    const auto advance=[&] { world.step({}); feedback.observe(world); };
    while (world.tick()+1<wall.expiresAt) advance();
    REQUIRE(feedback.puddles().empty());
    REQUIRE(world.walls().size()==1);
    advance();
    REQUIRE(world.walls().empty());
    REQUIRE(feedback.puddles().size()==1);
    REQUIRE(feedback.puddles()[0].born==wall.expiresAt);
    REQUIRE(feedback.puddles()[0].center.x==wall.center.x);
    REQUIRE(feedback.puddles()[0].center.y==wall.center.y);
    for (int i=0;i<30;++i) feedback.observe(world);
    REQUIRE(feedback.puddles().size()==1);
    REQUIRE(feedback.puddles()[0].born==wall.expiresAt);
    // The water does not occupy the old wall's footprint.
    REQUIRE(world.buildPlacement(0).status==snowstorm::BuildStatus::Ready);
    auto resetFeedback=feedback;
    resetFeedback.reset(snowstorm::World{});
    REQUIRE(resetFeedback.puddles().empty());
    while (world.tick()+1<wall.expiresAt+snowstorm::WallPuddle::lifetime) advance();
    REQUIRE(feedback.puddles().size()==1);
    advance();
    REQUIRE(feedback.puddles().empty());
}

TEST_CASE("Shot-down walls do not leave a melted puddle", "[feedback][walls]")
{
    snowstorm::World world;
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    world.step({{{1,0},{}}}); feedback.observe(world);
    world.step({}, {}, {true,false}); feedback.observe(world);
    REQUIRE(world.walls().size()==1);
    for (int shot=0;shot<3;++shot)
    {
        world.step({}, {true,false}); feedback.observe(world);
        for (int i=0;i<14;++i) { world.step({}); feedback.observe(world); }
    }
    REQUIRE(world.walls().empty());
    REQUIRE(feedback.puddles().empty());
    for (int i=0;i<600;++i) { world.step({}); feedback.observe(world); }
    REQUIRE(feedback.puddles().empty());
}

TEST_CASE("Knockout poses cover collapse and settling before authoritative respawn",
          "[feedback][animation][knockout]")
{
    using namespace snowstorm;
    World world;
    for (int i=0; i<120; ++i) world.step({{{},{0,-1}}});
    for (int i=0; i<105; ++i) world.step({{{},{-1,0}}});
    world.step({{{1,0},{}}});
    for (int i=0; i<200 && world.players()[1].health>0; ++i)
        world.step({}, {world.tick()>=world.players()[0].throwReady,false});
    REQUIRE(world.players()[1].health == 0);
    const auto born = world.tick();
    const auto deadline = world.players()[1].respawnAt;
    REQUIRE(deadline-born == World::respawnDelay);
    std::array<bool,4> seen{};
    while (world.tick()<deadline)
    {
        REQUIRE(world.players()[1].health == 0);
        const auto elapsed = world.tick()-born;
        const int pose = playerSprite::knockoutPose(elapsed,true);
        REQUIRE(pose>=0);
        REQUIRE(pose<4);
        seen[static_cast<std::size_t>(pose)] = true;
        REQUIRE(playerSprite::knockoutPose(elapsed,false) == 3);
        if (elapsed>=18) REQUIRE(pose == 3);
        const auto frozenTick=world.tick();
        REQUIRE(playerSprite::knockoutPose(world.tick()-born,true) == pose);
        REQUIRE(world.tick()==frozenTick);
        world.step({});
    }
    for (bool pose : seen) REQUIRE(pose);
    REQUIRE(world.players()[1].health == 3);
}

TEST_CASE("Victory animation uses presentation ticks and a static accessibility pose", "[feedback][animation]")
{
    for (snowstorm::Tick tick=0;tick<96;++tick)
    {
        const int pose=snowstorm::playerSprite::victoryPose(tick,true);
        REQUIRE(pose>=0);
        REQUIRE(pose<4);
        REQUIRE(pose==snowstorm::playerSprite::victoryPose(tick+24,true));
        REQUIRE(snowstorm::playerSprite::victoryPose(tick,false)==2);
    }
    REQUIRE(snowstorm::playerSprite::victoryPose(0,true)==0);
    REQUIRE(snowstorm::playerSprite::victoryPose(6,true)==1);
    REQUIRE(snowstorm::playerSprite::victoryPose(12,true)==2);
    REQUIRE(snowstorm::playerSprite::victoryPose(18,true)==3);
}
