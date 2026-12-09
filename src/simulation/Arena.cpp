#include "snowstorm/simulation/Arena.hpp"
#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>

namespace snowstorm
{
Arena defaultArena()
{
    return {"frosty-clearing", "FROSTY CLEARING", 24, 24,
        {}, {{0,{4,4}}, {1,{20,20}}, {2,{20,4}}, {3,{4,20}}},
        {{3,{6,8},ObstacleKind::Snowman}, {4,{18,16},ObstacleKind::Snowman},
         {5,{17,8},ObstacleKind::Tree}, {6,{7,16},ObstacleKind::Tree},
         {7,{12,6},ObstacleKind::BulbedTree}, {8,{12,18},ObstacleKind::BulbedTree}}};
}
void validateArena(Arena& a)
{
    const auto fail=[](const char* message) { throw std::invalid_argument(std::string("Invalid arena: ")+message); };
    if (a.id.empty() || a.id.size()>64 || !std::all_of(a.id.begin(),a.id.end(),[](unsigned char c) {
        return (c>='a'&&c<='z') || (c>='0'&&c<='9') || c=='-' || c=='_'; })) fail("id must use lowercase letters, digits, - or _");
    if (a.name.empty() || a.name.size()>40 || !std::all_of(a.name.begin(),a.name.end(),[](unsigned char c) {
        return c>=32 && c<=126; })) fail("name must contain 1..40 printable ASCII characters");
    // Version 1 intentionally shares one camera/grid contract across maps.
    if (a.width!=24 || a.height!=24) fail("version 1 arenas must be 24 by 24 units");
    if (a.obstacles.size()>576 || a.spawns.size()<2 || a.spawns.size()>16) fail("expected <=576 obstacles and 2..16 spawns");
    std::set<std::uint32_t> ids;
    for (const auto& o:a.obstacles)
    {
        if (!ids.insert(o.id).second) fail("duplicate obstacle ID");
        if (!std::isfinite(o.minimum.x) || !std::isfinite(o.minimum.y) || !std::isfinite(o.maximum.x) || !std::isfinite(o.maximum.y) ||
            o.minimum.x<0 || o.minimum.y<0 || o.maximum.x>a.width || o.maximum.y>a.height ||
            o.maximum.x<=o.minimum.x || o.maximum.y<=o.minimum.y) fail("obstacle bounds must be finite, positive and inside the arena");
    }
    for (std::size_t i=0;i<a.obstacles.size();++i)
        for (std::size_t j=0;j<i;++j)
        {
            const auto& x=a.obstacles[i]; const auto& y=a.obstacles[j];
            if (x.minimum.x<y.maximum.x && x.maximum.x>y.minimum.x &&
                x.minimum.y<y.maximum.y && x.maximum.y>y.minimum.y) fail("static obstacles overlap");
        }
    ids.clear();
    for (std::size_t i=0;i<a.spawns.size();++i)
    {
        const auto& s=a.spawns[i];
        if (!ids.insert(s.id).second) fail("duplicate spawn ID");
        if (!std::isfinite(s.position.x) || !std::isfinite(s.position.y) || s.position.x<0.35F || s.position.y<0.35F ||
            s.position.x>a.width-0.35F || s.position.y>a.height-0.35F) fail("spawn footprint outside arena");
        for (const auto& o:a.obstacles)
        {
            const float dx=s.position.x-std::clamp(s.position.x,o.minimum.x,o.maximum.x);
            const float dy=s.position.y-std::clamp(s.position.y,o.minimum.y,o.maximum.y);
            if (dx*dx+dy*dy<0.35F*0.35F) fail("spawn overlaps static cover");
        }
        for (std::size_t j=0;j<i;++j)
            if (std::hypot(s.position.x-a.spawns[j].position.x,s.position.y-a.spawns[j].position.y)<0.7F)
                fail("spawn footprints overlap");
    }
    if (a.props.size()>64) fail("expected <=64 holiday props");
    ids.clear();
    for (std::size_t i=0; i<a.props.size(); ++i)
    {
        const auto& p=a.props[i];
        if (p.id<3 || !ids.insert(p.id).second) fail("prop IDs must be unique and at least 3");
        if (p.kind!=ObstacleKind::Tree && p.kind!=ObstacleKind::BulbedTree && p.kind!=ObstacleKind::Snowman)
            fail("unknown holiday prop kind");
        if (!std::isfinite(p.center.x) || !std::isfinite(p.center.y) ||
            p.center.x<holidayPropRadius || p.center.y<holidayPropRadius ||
            p.center.x>a.width-holidayPropRadius || p.center.y>a.height-holidayPropRadius)
            fail("prop footprint outside arena");
        for (const auto& o:a.obstacles)
        {
            const float dx=p.center.x-std::clamp(p.center.x,o.minimum.x,o.maximum.x);
            const float dy=p.center.y-std::clamp(p.center.y,o.minimum.y,o.maximum.y);
            if (dx*dx+dy*dy<holidayPropRadius*holidayPropRadius) fail("prop overlaps static cover");
        }
        for (const auto& spawn:a.spawns)
            if (std::hypot(p.center.x-spawn.position.x,p.center.y-spawn.position.y)<holidayPropRadius+0.35F)
                fail("spawn overlaps holiday prop");
        for (std::size_t j=0; j<i; ++j)
            if (std::hypot(p.center.x-a.props[j].center.x,p.center.y-a.props[j].center.y)<2*holidayPropRadius)
                fail("holiday props overlap");
    }
    if (a.hillPoints.size()>576) fail("expected <=576 hill points");
    for (const auto point:a.hillPoints)
        if (!std::isfinite(point.x) || !std::isfinite(point.y) ||
            point.x<0 || point.x>a.width || point.y<0 || point.y>a.height)
            fail("hill point must be finite and inside the arena");
    std::sort(a.props.begin(),a.props.end(),[](const auto& x,const auto& y) { return x.id<y.id; });
    std::sort(a.obstacles.begin(),a.obstacles.end(),[](const auto& x,const auto& y) { return x.id<y.id; });
    std::sort(a.spawns.begin(),a.spawns.end(),[](const auto& x,const auto& y) { return x.id<y.id; });
}
}
