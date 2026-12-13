#include "snowstorm/data/Files.hpp"
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <queue>

namespace
{
using namespace snowstorm;
bool open(const Arena& arena, Vector2 point, bool avoidCenter)
{
    constexpr float radius=World::playerRadius+.04F;
    if (point.x<radius || point.y<radius || point.x>24-radius || point.y>24-radius) return false;
    if (avoidCenter && point.x>8 && point.x<16 && point.y>8 && point.y<16) return false;
    for (const auto& box:arena.obstacles)
    {
        const float dx=point.x-std::clamp(point.x,box.minimum.x,box.maximum.x);
        const float dy=point.y-std::clamp(point.y,box.minimum.y,box.maximum.y);
        if (dx*dx+dy*dy<radius*radius) return false;
    }
    for (const auto& prop:arena.props)
        if (std::hypot(point.x-prop.center.x,point.y-prop.center.y)<radius+holidayPropRadius) return false;
    return true;
}
Vector2 center(int cell) { return {static_cast<float>(cell%48)*.5F+.25F,static_cast<float>(cell/48)*.5F+.25F}; }
std::array<bool,2304> reachable(const Arena& arena, bool avoidCenter)
{
    std::array<bool,2304> seen{};
    std::queue<int> queue;
    const auto start=arena.spawns.front().position;
    for (int cell=0;cell<2304;++cell)
        if (std::hypot(center(cell).x-start.x,center(cell).y-start.y)<.5F && open(arena,center(cell),avoidCenter))
        { seen[static_cast<std::size_t>(cell)]=true; queue.push(cell); }
    while (!queue.empty())
    {
        const int cell=queue.front(); queue.pop();
        for (const auto delta:std::array<std::array<int,2>,4>{{{{-1,0}},{{1,0}},{{0,-1}},{{0,1}}}})
        {
            const int x=cell%48+delta[0],y=cell/48+delta[1];
            if (x<0 || x>=48 || y<0 || y>=48) continue;
            const int next=y*48+x;
            if (seen[static_cast<std::size_t>(next)]) continue;
            const auto from=center(cell),to=center(next);
            // Clearance along every edge, rather than just at grid endpoints.
            bool clear=true;
            for (int sample=1;sample<=4;++sample)
                clear=clear && open(arena,{from.x+(to.x-from.x)*sample/4,from.y+(to.y-from.y)*sample/4},avoidCenter);
            if (!clear) continue;
            seen[static_cast<std::size_t>(next)]=true; queue.push(next);
        }
    }
    return seen;
}
}

TEST_CASE("Cover arenas retain connected spawns and both outer flanks", "[maps][routes]")
{
    for (const auto* name:{"snowfort-courtyard.json","split-ridge.json","polar-loop.json",
                            "candy-cane-village.json","frozen-harbor.json","workshop-yard.json"})
    {
        INFO(name);
        const auto arena=loadArena(std::filesystem::path(SNOWSTORM_TEST_DATA_DIR)/"maps"/name);
        REQUIRE(arena.obstacles.size()>=5);
        REQUIRE(arena.spawns.size()==4);
        for (const bool flankOnly:{false,true})
        {
            const auto seen=reachable(arena,flankOnly);
            for (const auto& spawn:arena.spawns)
            {
                bool found=false;
                for (int cell=0;cell<2304;++cell)
                    if (seen[static_cast<std::size_t>(cell)] && std::hypot(center(cell).x-spawn.position.x,center(cell).y-spawn.position.y)<.5F) found=true;
                REQUIRE(found);
            }
            REQUIRE(seen[2*48+24]);
            REQUIRE(seen[45*48+24]);
        }
        // Rotational symmetry avoids giving one initial player a unique cover advantage.
        for (const auto& cover:arena.obstacles)
            REQUIRE(std::any_of(arena.obstacles.begin(),arena.obstacles.end(),[&](const auto& other) {
                return other.minimum.x==24-cover.maximum.x && other.maximum.x==24-cover.minimum.x &&
                       other.minimum.y==24-cover.maximum.y && other.maximum.y==24-cover.minimum.y;
            }));
    }
}

TEST_CASE("New arena objectives share the four-spawn route network","[maps][routes]")
{
    for (const auto* name:{"candy-cane-village.json","frozen-harbor.json","workshop-yard.json"})
    {
        INFO(name);
        const auto arena=loadArena(std::filesystem::path(SNOWSTORM_TEST_DATA_DIR)/"maps"/name);
        const auto seen=reachable(arena,false);
        const auto connected=[&](Vector2 point) {
            for (int cell=0;cell<2304;++cell)
                if (seen[cell] && std::hypot(center(cell).x-point.x,center(cell).y-point.y)<.5F)
                    return true;
            return false;
        };
        REQUIRE_FALSE(arena.hillPoints.empty());
        for (auto hill:arena.hillPoints) REQUIRE(connected(hill));
        for (const auto& prop:arena.props)
            REQUIRE(std::any_of(arena.props.begin(),arena.props.end(),[&](const auto& other) {
                return other.kind==prop.kind && other.center.x==24-prop.center.x && other.center.y==24-prop.center.y;
            }));
        for (auto mode:{MatchMode::KingOfTheHill,MatchMode::CaptureTheFlag})
        {
            MatchRules rules;
            rules.mode=mode;
            rules.playerCount=4;
            rules.presentDrops=true;
            World world(rules,arena);
            if (mode==MatchMode::CaptureTheFlag)
                for (const auto& flag:world.flags()) REQUIRE(connected(flag.home));
            for (Tick tick=0; tick<=World::presentInterval; ++tick) world.step({});
            REQUIRE(world.present());
            REQUIRE(connected(world.present()->center));
        }
    }
}
