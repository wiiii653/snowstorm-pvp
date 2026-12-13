#include "ArcadeEffects.hpp"
#include "SnowballArt.hpp"
#include "InputProjection.hpp"
#include "MatchPoint.hpp"
#include <SFML/Graphics/VertexArray.hpp>
#include <algorithm>
#include <cmath>

namespace
{
using V = sf::Vector2f;
using C = sf::Color;
constexpr C ice{126, 202, 237};
constexpr C cream{255, 249, 219};
constexpr C ink{33, 57, 82};
constexpr float tau = 6.2831853F;
V project(snowstorm::Vector2 p, float height = 0)
{
    return {snowstorm::camera::boardLeft + p.x * snowstorm::camera::xPixelsPerUnit,
            snowstorm::camera::groundTop + p.y * snowstorm::camera::yPixelsPerUnit - height};
}
C faded(C color, float opacity)
{
    color.a = static_cast<std::uint8_t>(255 * std::clamp(opacity, 0.0F, 1.0F));
    return color;
}
// Clip every cosmetic quad to the snowfield; edge impacts never spill into UI.
struct Pixels
{
    sf::VertexArray vertices{sf::PrimitiveType::Triangles};
    float top=snowstorm::camera::boardTop;
    float bottomLimit=top+snowstorm::camera::boardHeight;
    void box(V p, V size, C color)
    {
        const float x = std::max(snowstorm::camera::boardLeft, std::round(p.x));
        const float y = std::max(top, std::round(p.y));
        const float right = std::min(snowstorm::camera::boardLeft + snowstorm::camera::boardWidth,
                                     std::round(p.x) + size.x);
        const float bottom = std::min(bottomLimit,
                                      std::round(p.y) + size.y);
        if (right <= x || bottom <= y) return;
        for (const V point : {V{x,y}, V{right,y}, V{right,bottom}, V{x,y}, V{right,bottom}, V{x,bottom}})
            vertices.append(sf::Vertex{point, color, {}});
    }
    void crystal(V p, int radius, C color)
    {
        const float r = static_cast<float>(radius);
        box(p - V{r,0}, {2*r+1,1}, color);
        box(p - V{0,r}, {1,2*r+1}, color);
        box(p, {1,1}, cream);
    }
    // A hollow wave keeps the target and the centre of the hill visible.
    void wave(V p, float rx, float ry, C color, float life)
    {
        for (int n=0;n<96;++n)
        {
            const float a=tau*n/96;
            const V at=p+V{std::cos(a)*rx,std::sin(a)*ry};
            box(at+V{0,1},{3,2},faded(ink,life*.7F));
            box(at,{3,2},faded(n%8<2 ? cream : color,life));
        }
    }
    void ring(V p, float radius, C color)
    {
        for (int n=0; n<32; ++n)
        {
            const float angle = tau * static_cast<float>(n) / 32;
            box(p + V{std::cos(angle)*radius, std::sin(angle)*radius*0.38F}, {2,1}, color);
        }
    }
};
constexpr C gold{255,201,76};
constexpr C frost{66,177,245};
using Colors=std::array<C,snowstorm::maxPlayers>;

void drawParticle(Pixels& batch, const snowstorm::Particle& part, snowstorm::Tick tick,
                  const Colors& colors, const std::array<V,snowstorm::maxPlayers>& faces,
                  std::size_t count, std::size_t trail)
{
    using K=snowstorm::ParticleKind;
    const auto age=tick-part.born;
    const float t=static_cast<float>(age);
    const float life=1-t/part.lifetime;
    const auto offset=part.position(tick);
    const auto p=project(part.anchor)+V{offset.x,offset.y};
    const auto v=part.variant;
    const C accent=part.owner<colors.size() ? colors[part.owner] : frost;
    // Keep dense debris clear of faces even when several bursts coincide.
    if (part.kind==K::Ice || part.kind==K::Ribbon || part.kind==K::Puff || part.kind==K::Star)
        for (std::size_t i=0;i<count;++i)
            if (std::abs(p.x-faces[i].x)<13 && std::abs(p.y-faces[i].y)<10) return;
    switch (part.kind)
    {
    case K::Trail:
    case K::HeavyTrail:
    {
        if (trail==1)
        {
            batch.crystal(p,life>.5F ? 4 : 2,faded(C(255,176,35),life));
            break;
        }
        if (trail==2)
        {
            batch.box(p-V{2,2},{5,5},faded(C(18,96,124),life));
            batch.box(p-V{2,2},{5,3},faded(C(98,255,194),life));
            batch.box(p-V{1,2},{2,3},faded(cream,life));
            break;
        }
        const bool thick=part.kind==K::HeavyTrail;
        if (life<0.4F && v%2) break;
        const float width=thick ? 6 : 4;
        const V size{width,thick ? 5.F : 3.F};
        batch.box(p+V{-2,1},size,faded(ink,life*.55F));
        batch.box(p-V{2,0},size,faded(accent,life));
        if (v%2) batch.box(p-V{1,0},{width-2,thick ? 3.F : 1.F},faded(cream,life));
        if (thick && v==0) batch.crystal(p-V{0,4},2,faded(cream,life));
        break;
    }
    case K::Star:
    {
        const float angle=t*0.19F+v;
        for (int j=0;j<6;++j)
        {
            const V dir{std::cos(angle+j*tau/6),std::sin(angle+j*tau/6)};
            batch.box(p+dir*4.F,{3,3},faded(ink,life*.8F));
            batch.box(p+dir*4.F,{2,2},faded(accent,life));
            batch.box(p+dir*2.F,{2,2},faded(cream,life));
        }
        batch.box(p,{3,3},faded(gold,life));
        break;
    }
    case K::Ribbon:
    {
        constexpr C candy[]={gold,{232,48,86},{19,162,128},frost};
        const auto c=faded(candy[v%4],std::min(1.F,life*2));
        const V size=(age/3+v)%2 ? V{3,6} : V{6,3};
        batch.box(p+V{1,1},size,faded(ink,life));
        batch.box(p,size,c);
        batch.box(p+V{1,0},{1,1},faded(cream,life));
        break;
    }
    case K::Pickup:
        for (int n=0;n<12;++n)
        {
            const float angle=tau*n/12;
            const auto spark=p+V{std::cos(angle),std::sin(angle)}*(17+2.6F*t);
            batch.crystal(spark+V{1,1},5,faded(ink,life));
            batch.crystal(spark,4,faded(n%2 ? gold : cream,life));
        }
        break;
    case K::HillPulse:
        batch.wave(p,snowstorm::World::hillRadius*snowstorm::camera::xPixelsPerUnit+2*t,
                   snowstorm::World::hillRadius*snowstorm::camera::yPixelsPerUnit+t,accent,life);
        break;
    case K::Energy:
        batch.crystal(p,age<6 ? 3 : 1,faded(accent,life));
        break;
    case K::Ring:
        batch.ring(p,14+t*2,faded(frost,life));
        batch.ring(p,13+t*2,faded(cream,life));
        break;
    default:
    {
        const float w=part.kind==K::Ice ? 6+v%4 : part.kind==K::Puff ? 4+v%3 : 2+v%2;
        const float h=part.landing && age>=part.landing ? 1 : w-1;
        const float opacity=std::min(1.F,life*2);
        batch.box(p+V{0,1},{w,h},faded(part.kind==K::Ice ? ink : frost,opacity*0.75F));
        batch.box(p,{w-1,h},faded(v%3 ? C::White : ice,opacity));
        if (part.kind==K::Ice && h>1)
        {
            batch.box(p+V{w-3,1},{2,h-1},faded(frost,opacity));
            batch.box(p+V{1,-1},{w-4,2},faded(cream,opacity));
        }
        break;
    }
    }
}

void powerAura(Pixels& batch, V center, snowstorm::PowerUp kind, snowstorm::Tick tick)
{
    using Power=snowstorm::PowerUp;
    const float phase=tau*(tick%60)/60;
    if (kind==Power::TripleShot)
        for (int n=0;n<3;++n)
        {
            const float a=phase+n*tau/3;
            const auto spark=center+V{std::cos(a)*22,std::sin(a)*20};
            batch.box(spark-V{3,3},{7,7},C(75,38,127));
            batch.box(spark-V{2,2},{5,5},C(195,124,251));
            batch.crystal(spark,4,cream);
        }
    if (kind==Power::QuickBuild)
        for (int n=0;n<8;++n)
        {
            const float y=static_cast<float>((tick+n*5)%21);
            const auto spark=center+V{(n%2 ? -1.F : 1.F)*(15+n%4),14-y};
            batch.box(spark+V{0,1},{4,5},faded(C(17,104,75),1-y/26));
            batch.box(spark,{3,4},faded(gold,1-y/26));
            batch.box(spark,{1,1},cream);
        }
    if (kind==Power::FrostShield)
    {
        constexpr V corners[]={{0,-21},{18,-11},{18,11},{0,21},{-18,11},{-18,-11}};
        for (unsigned side=0;side<6;++side)
        {
            const auto start=corners[side], delta=corners[(side+1)%6]-start;
            for (unsigned step=0;step<22;++step)
            {
                const auto edge=center+start+delta*(step/22.F);
                batch.box(edge+V{0,1},{3,3},C(23,65,136,190));
                batch.box(edge,{3,2},(tick+step)%22<5 ? cream : C(81,205,255));
            }
        }
    }
    if (kind==Power::GiantSnowball)
        for (int n=0;n<72;++n)
        {
            const float a=n*tau/72;
            const float r=17+std::sin(phase)+2*(n%3);
            const auto edge=center+V{std::cos(a)*r,std::sin(a)*r};
            batch.box(edge+V{0,1},{3,3},C(37,71,143,190));
            batch.box(edge,{3,2},n%4 ? C(81,205,255) : cream);
        }
}
}

namespace snowstorm
{
void drawScoreSparks(sf::RenderTarget& target, const World& world,
                     const std::array<PlayerFeedback,maxPlayers>& feedback)
{
    Pixels batch;
    batch.top=0;
    batch.bottomLimit=camera::boardTop;
    for (std::size_t i=0;i<world.players().size();++i)
    {
        const auto pop=feedback[i].scorePop;
        if (pop<=0) continue;
        constexpr float centers[]={61,178,462,579};
        const bool duel=world.players().size()==2;
        const float center=duel ? (i==0 ? 118 : 522) : centers[i];
        for (int j=0;j<12;++j)
        {
            const float x=center+(j-5.5F)*(duel ? 13 : 7)*(1.3F-pop);
            batch.crystal({x,j%2 ? 3.F : 51.F},pop>0.3F ? 2 : 1,gold);
        }
    }
    if (batch.vertices.getVertexCount()) target.draw(batch.vertices);
}

static void particleLayer(Pixels& batch,const World& world,const Particles* particles,
                          const Colors& colors,bool impacts,const PlayerProfiles* profiles=nullptr)
{
    if (!particles) return;
    std::array<V,maxPlayers> faces{};
    for (std::size_t i=0;i<world.players().size();++i)
    {
        const auto& player=world.players()[i];
        faces[i]=project(player.position,player.health && world.tick()>=player.slideUntil ? 20 : 13);
    }
    for (const auto& part:*particles)
    {
        const bool behind=part.kind==ParticleKind::Star || part.kind==ParticleKind::Puff;
        if (behind==impacts) drawParticle(batch,part,world.tick(),colors,faces,world.players().size(),
            profiles && part.owner<maxPlayers ? (*profiles)[part.owner].trailId : 0);
    }
}

void drawCombatParticles(sf::RenderTarget& target, const World& world, const Particles* particles,
                         const Colors& colors,const PlayerProfiles& profiles)
{
    Pixels batch;
    const auto tick=world.tick();
    particleLayer(batch,world,particles,colors,false,&profiles);
    if (const auto& gift=world.present())
        for (unsigned i=0;i<4;++i)
        {
            const auto t=(tick+i*9)%30;
            const V p=project(gift->center)+V{(i%2 ? 1.F : -1.F)*(13+i),2.F-t};
            if (t<24) batch.crystal(p,t<6 || t>18 ? 1 : 2,gold);
        }
    if (const auto& hill=world.hill(); hill && hill->occupants)
    {
        const auto owner=hill->capturer();
        for (unsigned n=0;n<12;++n)
        {
            const float a=tau*(n/12.F+(tick%120)/120.F);
            const auto pos=project(hill->center)+V{std::cos(a)*World::hillRadius*camera::xPixelsPerUnit,
                                                   std::sin(a)*World::hillRadius*camera::yPixelsPerUnit};
            if (owner)
            {
                const auto t=(tick+n*7)%16;
                batch.box(pos-V{0,static_cast<float>(t)},{2,3},faded(colors[*owner],1-t/18.F));
            }
            else
                for (int j=0;j<6;++j)
                {
                    const float y=static_cast<float>((tick/3+n+j*5)%4);
                    batch.box(pos+V{static_cast<float>(j),-y},{1,2},j%2 ? cream : C(222,50,94));
                }
        }
    }
    const auto matchPoint=matchPointMask(world);
    for (std::size_t i=0;i<world.players().size();++i)
    {
        const auto& player=world.players()[i];
        if (!player.health) continue;
        const auto p=project(player.position,15);
        powerAura(batch,p,player.power.kind,tick);
        if (matchPoint & (1U<<i))
            for (int n=0;n<4;++n)
            {
                const auto t=(tick+9*n)%36;
                batch.crystal(p+V{n%2 ? 16.F : -16.F,16.F-t},t%18<5 ? 2 : 1,gold);
            }
    }
    target.draw(batch.vertices);
}

static void burstLayer(Pixels& pixels,const World& world,const std::vector<SnowBurst>& bursts,
                       const Colors& colors,bool impacts)
{
    for (const auto& burst : bursts)
    {
        if (world.tick() < burst.born || world.tick()-burst.born >= 24) continue;
        const float age = static_cast<float>(world.tick()-burst.born);
        const float life = 1-age/24;
        const auto cue = burst.event.cue;
        const bool ko = cue == ArcadeCue::Knockout;
        if ((ko || cue==ArcadeCue::Hit)!=impacts) continue;
        const bool glass = cue == ArcadeCue::Shatter;
        const bool arrival = cue == ArcadeCue::Respawn;
        const bool building = cue == ArcadeCue::Build;
        const bool slide = cue == ArcadeCue::Slide;
        const C accent = burst.event.player<colors.size() ? colors[burst.event.player] : ice;
        const V ground = project(burst.event.position);
        const V center = ground - V{0,8};
        // A low, expanding snow-pressure ring grounds every accepted action.
        const float radius = arrival ? 34-age : 5+age*(ko ? 2.1F : 1.2F);
        if (ko) pixels.wave(ground,16+age*3,8+age*1.4F,accent,life);
        else pixels.ring(ground, radius, faded(arrival ? accent : ice, life*0.65F));
        if (ko || building) pixels.ring(ground, radius*0.72F, faded(cream,life*0.7F));
        const int count = ko ? 0 : glass ? 20 : slide ? 6 : building ? 0 : arrival ? 14 : 4;
        for (int n=0; n<count; ++n)
        {
            const float angle = tau*static_cast<float>(n)/static_cast<float>(count)+0.37F;
            const float speed = 0.7F+static_cast<float>(n%5)*0.23F;
            const float distance = (age+2)*speed;
            V offset{std::cos(angle)*distance,
                     std::sin(angle)*distance*0.45F-age*1.5F+age*age*0.055F};
            if (arrival) offset.y = -age*(0.6F+static_cast<float>(n%3)*0.3F);
            C color = n%3 == 0 ? accent : cream;
            if (glass) color = n%3 == 0 ? C(255,119,150) : n%3 == 1 ? C(255,218,115) : ice;
            const V p = center+offset;
            pixels.box(p+V{1,2}, {3,2}, faded(ink,life*0.35F));
            if ((arrival || glass) && n%3 == 0)
                pixels.crystal(p, age<12 ? 2 : 1, faded(color,life));
            else
            {
                pixels.box(p, {age<10 ? 3.0F : 2.0F,2}, faded(ice,life));
                pixels.box(p, {2,1}, faded(color,life));
            }
        }
        // Short radial ice splinters give hits an unmistakable initial silhouette.
        if ((ko || cue == ArcadeCue::Hit) && age<9)
            for (int ray=0; ray<(ko ? 12 : 8); ++ray)
            {
                const float angle = tau*static_cast<float>(ray)/(ko ? 12 : 8);
                for (int step=0; step<(ko ? 7 : 4); ++step)
                {
                    const float radius = (ko ? 15 : 6)+age*2.F+static_cast<float>(step)*2;
                    pixels.box(center+V{std::cos(angle)*radius,std::sin(angle)*radius},
                               {3,3}, faded(step<3 ? accent : cream,1-age/10));
                }
            }
    }
}

void drawImpactLayer(sf::RenderTarget& target,const World& world,const Particles* particles,
                     const std::vector<SnowBurst>& bursts,const Colors& colors)
{
    Pixels batch;
    particleLayer(batch,world,particles,colors,true);
    burstLayer(batch,world,bursts,colors,true);
    if (batch.vertices.getVertexCount()) target.draw(batch.vertices);
}

void drawArcadeEffects(sf::RenderTarget& target, const World& world,
                       const std::vector<SnowBurst>& bursts, bool animated, const std::array<sf::Color,maxPlayers>& colors)
{
    Pixels pixels;
    if (animated) burstLayer(pixels,world,bursts,colors,false);
    for (const auto& ball : world.snowballs())
    {
        const V p = project(ball.position,8);
        const C accent = ball.owner<colors.size() ? colors[ball.owner] : C(192,204,221);
        const V ground = project(ball.position);
        pixels.box(ground-V{3,0},{7,2},C(44,72,96,65));
        const auto first=pixels.vertices.getVertexCount();
        snowballCore(pixels,p,accent,ball.power==PowerUp::GiantSnowball);
        // Stretch the existing art along the throw axis for two ticks, leaving the shadow alone.
        if (animated && ball.expiresAt+2>world.tick()+World::snowballLifetime)
        {
            const bool horizontal=std::abs(ball.velocity.x*camera::xPixelsPerUnit)>
                                  std::abs(ball.velocity.y*camera::yPixelsPerUnit);
            const V scale=horizontal ? V{1.4F,0.8F} : V{0.8F,1.4F};
            const V pivot{std::round(p.x)+0.5F,std::round(p.y)+0.5F};
            for (auto k=first;k<pixels.vertices.getVertexCount();++k)
            {
                auto& v=pixels.vertices[k].position;
                v.x=std::round(pivot.x+(v.x-pivot.x)*scale.x);
                v.y=std::round(pivot.y+(v.y-pivot.y)*scale.y);
            }
        }
    }
    target.draw(pixels.vertices);
}
}
