#include "CombatFeedback.hpp"
#include <catch2/catch_test_macros.hpp>
#include <algorithm>

using namespace snowstorm;

namespace
{
bool has(const CombatFeedback& feedback, ParticleKind kind)
{
    const auto& pool=feedback.particles();
    return std::any_of(pool.begin(),pool.end(),[&](const Particle& p){return p.kind==kind;});
}
}

TEST_CASE("Particle pool settles, expires and skips overflow without replacing live effects", "[particles]")
{
    Particles pool;
    Particle p{ParticleKind::Ice,10,8,{},{0,-4},{2,-1},0.5F,4};
    CHECK(p.position(11).y==-4.5F);
    CHECK(p.position(14).y==0);
    CHECK(p.position(17).x==8);
    CHECK(p.position(17).y==0);
    for (std::size_t n=0;n<Particles::capacity;++n) REQUIRE(pool.spawn(p));
    p.kind=ParticleKind::Dust;
    CHECK_FALSE(pool.spawn(p));
    pool.advance(17);
    REQUIRE(pool.size()==Particles::capacity);
    CHECK(pool.begin()->kind==ParticleKind::Ice);
    pool.advance(18);
    CHECK(pool.size()==0);
    CHECK(pool.spawn(p));
    pool.advance(9);
    CHECK(pool.size()==0);
}

TEST_CASE("Wall damage rings, destruction shakes, natural melts stay quiet", "[particles]")
{
    for (bool shoot:{false,true})
    {
        World world;
        CombatFeedback feedback;
        feedback.reset(world);
        world.step({{{1,0},{}}}); feedback.observe(world);
        world.step({}, {}, {true,false}); feedback.observe(world);
        REQUIRE(world.walls().size()==1);
        CHECK(has(feedback,ParticleKind::Dust));
        const auto id=world.walls().front().id;
        CHECK(feedback.particles().wallScale(id,world.tick())<1);
        const auto& rise=feedback.particles();
        CHECK(rise.wallScale(id,world.tick()+4)>rise.wallScale(id,world.tick()));
        CHECK(rise.wallScale(id,world.tick()+4)<1);
        CHECK(rise.wallScale(id,world.tick()+8)==1);
        while (!world.walls().empty() && world.tick()<World::wallLifetime+5)
        {
            world.step({}, {shoot,false});
            feedback.observe(world);
        }
        REQUIRE(world.walls().empty());
        const auto& pool=feedback.particles();
        CHECK(has(feedback,ParticleKind::Ring)==shoot);
        CHECK(has(feedback,ParticleKind::Ice)==shoot);
        CHECK(pool.shake(world.tick()).x==(shoot ? -2 : 0));
        CHECK(pool.shake(world.tick()+4).x==0);
        const auto count=pool.size();
        feedback.observe(world);
        CHECK(pool.size()==count);
        feedback.reset(world);
        CHECK(pool.size()==0);
        CHECK(pool.shake(world.tick()).x==0);
    }
}

TEST_CASE("Blizzard trails are tick driven and rewind clears them", "[particles]")
{
    MatchRules rules;
    rules.weather=WeatherMode::Blizzard;
    World world(rules);
    CombatFeedback feedback;
    feedback.reset(world);
    world.step({}, {true,false});
    feedback.observe(world);
    REQUIRE(has(feedback,ParticleKind::Trail));
    CHECK(feedback.particles().begin()->lifetime==7);
    const auto& pool=feedback.particles();
    const auto before=*pool.begin();
    const auto wind=world.weather().wind;
    CHECK(before.velocity.x*wind.x+before.velocity.y*wind.y>0);
    feedback.observe(world);
    CHECK(pool.size()==3);
    feedback.observe(World(rules));
    CHECK(pool.size()==0);
}

TEST_CASE("Hill score particles freeze at results", "[particles]")
{
    auto arena=defaultArena();
    arena.props.clear();
    arena.spawns={{0,{11,12}},{1,{15,12}}};
    arena.hillPoints={{12,12}};
    MatchRules rules;
    rules.mode=MatchMode::KingOfTheHill;
    rules.scoreLimit=1;
    World world(rules,arena);
    CombatFeedback feedback;
    feedback.reset(world);
    for (Tick tick=0;tick<World::hillPointTicks;++tick)
    {
        world.step({});
        feedback.observe(world);
    }
    REQUIRE(world.result()!=MatchResult::Playing);
    REQUIRE(has(feedback,ParticleKind::Energy));
    REQUIRE(has(feedback,ParticleKind::HillPulse));
    const auto count=feedback.particles().size();
    world.step({});
    feedback.observe(world);
    CHECK(feedback.particles().size()==count);
    CHECK(feedback.particles().begin()->owner==0);
}

TEST_CASE("Only a collected present releases ribbons", "[particles]")
{
    MatchRules rules;
    rules.presentDrops=true;
    auto arena=defaultArena();
    arena.props.clear();
    arena.spawns={{0,{11,12}},{1,{15,12}}};
    World world(rules,arena);
    CombatFeedback feedback;
    feedback.reset(world);
    while (world.tick()<2*World::presentInterval)
    {
        world.step({});
        feedback.observe(world);
        REQUIRE_FALSE(has(feedback,ParticleKind::Ribbon));
    }
    REQUIRE(world.present());
    const auto center=world.present()->center;
    while (world.present() && world.tick()<3*World::presentInterval)
    {
        const auto pos=world.players()[0].position;
        world.step({Vector2{center.x-pos.x,center.y-pos.y},{}});
        feedback.observe(world);
    }
    REQUIRE(world.stats().players[0].presents()==1);
    REQUIRE(has(feedback,ParticleKind::Ribbon));
    REQUIRE(has(feedback,ParticleKind::Pickup));
}

TEST_CASE("A knockout shakes the arena and the sprite flash peaks once per hit", "[particles]")
{
    auto arena=defaultArena();
    arena.obstacles.clear();
    arena.props.clear();
    arena.spawns={{0,{4,4}},{1,{6,4}}};
    World world({},arena);
    CombatFeedback feedback;
    feedback.reset(world);
    int peaks=0;
    while (world.players()[1].health && world.tick()<70)
    {
        world.step({}, {true,false}, {}, {{{1,0},{}}}, {true,false});
        feedback.observe(world);
        if (feedback.values()[1].flash>=1) ++peaks;
    }
    REQUIRE(peaks==3);
    REQUIRE(has(feedback,ParticleKind::Puff));
    REQUIRE(has(feedback,ParticleKind::Star));
    CHECK(feedback.particles().shake(world.tick()).x==-2);
}
