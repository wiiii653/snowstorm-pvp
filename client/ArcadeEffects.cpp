#include "ArcadeEffects.hpp"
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
    void ring(V p, float radius, C color)
    {
        for (int n=0; n<32; ++n)
        {
            const float angle = tau * static_cast<float>(n) / 32;
            box(p + V{std::cos(angle)*radius, std::sin(angle)*radius*0.38F}, {2,1}, color);
        }
    }
};
C faded(C color, float opacity)
{
    color.a = static_cast<std::uint8_t>(255 * std::clamp(opacity, 0.0F, 1.0F));
    return color;
}
constexpr C gold{255,201,76};
constexpr C frost{66,177,245};
using Colors=std::array<C,snowstorm::maxPlayers>;

void drawParticle(Pixels& batch, const snowstorm::Particle& part, snowstorm::Tick tick,
                  const Colors& colors)
{
    using K=snowstorm::ParticleKind;
    const auto age=tick-part.born;
    const float t=static_cast<float>(age);
    const float life=1-t/part.lifetime;
    const auto offset=part.position(tick);
    const auto p=project(part.anchor)+V{offset.x,offset.y};
    const auto v=part.variant;
    const C accent=part.owner<colors.size() ? colors[part.owner] : frost;
    switch (part.kind)
    {
    case K::Trail:
    case K::HeavyTrail:
    {
        const bool thick=part.kind==K::HeavyTrail;
        if (life<0.6F && v%2) break;
        const float width=thick ? 4 : 2;
        batch.box(p-V{1,0},{width,thick ? 3.F : 1.F},faded(accent,life*0.9F));
        if (v%2) batch.box(p-V{0,1},{width-1,1},cream);
        break;
    }
    case K::Star:
    {
        const float angle=t*0.19F+v;
        for (int j=0;j<6;++j)
        {
            const V dir{std::cos(angle+j*tau/6),std::sin(angle+j*tau/6)};
            batch.box(p+dir*3.F,{2,2},faded(accent,life));
            batch.box(p+dir*2.F,{1,1},faded(cream,life));
        }
        batch.box(p,{2,2},faded(gold,life));
        break;
    }
    case K::Ribbon:
    {
        constexpr C candy[]={gold,{232,48,86},{19,162,128},frost};
        const auto c=faded(candy[v%4],std::min(1.F,life*2));
        batch.box(p,(age/3+v)%2 ? V{2,4} : V{4,2},c);
        batch.box(p+V{1,0},{1,1},faded(cream,life));
        break;
    }
    case K::Energy:
        batch.crystal(p,age<5 ? 2 : 1,faded(accent,life));
        break;
    case K::Ring:
        batch.ring(p,14+t*2,faded(frost,life));
        batch.ring(p,13+t*2,faded(cream,life));
        break;
    default:
    {
        const float w=part.kind==K::Ice ? 4+v%3 : 2+v%2;
        const float h=part.landing && age>=part.landing ? 1 : w-1;
        const float opacity=std::min(1.F,life*2);
        batch.box(p+V{0,1},{w,h},faded(part.kind==K::Ice ? ink : frost,opacity*0.75F));
        batch.box(p,{w-1,h},faded(v%3 ? C::White : ice,opacity));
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
            batch.crystal(center+V{std::cos(a)*21,std::sin(a)*20},2,frost);
        }
    if (kind==Power::QuickBuild)
        for (int n=0;n<8;++n)
        {
            const float y=static_cast<float>((tick+n*5)%21);
            const auto spark=center+V{(n%2 ? -1.F : 1.F)*(15+n%4),14-y};
            batch.box(spark,{2,3},faded(gold,1-y/24));
            batch.box(spark,{1,1},cream);
        }
    if (kind==Power::FrostShield)
    {
        constexpr V corners[]={{0,-21},{18,-11},{18,11},{0,21},{-18,11},{-18,-11}};
        for (unsigned side=0;side<6;++side)
        {
            const auto start=corners[side], delta=corners[(side+1)%6]-start;
            for (unsigned step=0;step<22;++step)
                batch.box(center+start+delta*(step/22.F),{2,2},
                          (tick+step)%22<4 ? cream : C(58,168,242,184));
        }
    }
    if (kind==Power::GiantSnowball)
        for (int n=0;n<72;++n)
        {
            const float a=n*tau/72;
            const float r=17+std::sin(phase)+2*(n%3);
            batch.box(center+V{std::cos(a)*r,std::sin(a)*r},{2,2},
                      n%4 ? C(38,165,251,156) : cream);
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

void drawCombatParticles(sf::RenderTarget& target, const World& world, const Particles* particles,
                         const Colors& colors)
{
    Pixels batch;
    const auto tick=world.tick();
    if (particles)
        for (const auto& part:*particles) drawParticle(batch,part,tick,colors);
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

void drawArcadeEffects(sf::RenderTarget& target, const World& world,
                       const std::vector<SnowBurst>& bursts, bool animated, const std::array<sf::Color,maxPlayers>& colors)
{
    Pixels pixels;
    if (animated)
        for (const auto& burst : bursts)
        {
            if (world.tick() < burst.born || world.tick()-burst.born >= 24) continue;
            const float age = static_cast<float>(world.tick()-burst.born);
            const float life = 1-age/24;
            const auto cue = burst.event.cue;
            const bool ko = cue == ArcadeCue::Knockout;
            const bool glass = cue == ArcadeCue::Shatter;
            const bool arrival = cue == ArcadeCue::Respawn;
            const bool building = cue == ArcadeCue::Build;
            const bool slide = cue == ArcadeCue::Slide;
            const C accent = burst.event.player<colors.size() ? colors[burst.event.player] : ice;
            const V ground = project(burst.event.position);
            const V center = ground - V{0,8};
            // A low, expanding snow-pressure ring grounds every accepted action.
            const float radius = arrival ? 34-age : 5+age*(ko ? 2.1F : 1.2F);
            pixels.ring(ground, radius, faded(arrival ? accent : ice, life*0.65F));
            if (ko || building) pixels.ring(ground, radius*0.72F, faded(cream,life*0.7F));
            const int count = ko ? 12 : glass ? 20 : slide ? 6 : building ? 0 : arrival ? 14 : 4;
            for (int n=0; n<count; ++n)
            {
                const float angle = tau*static_cast<float>(n)/static_cast<float>(count)+0.37F;
                const float speed = (ko ? 1.6F : 0.7F)+static_cast<float>(n%5)*0.23F;
                const float distance = (age+2)*speed;
                V offset{std::cos(angle)*distance,
                         std::sin(angle)*distance*0.45F-age*1.5F+age*age*0.055F};
                if (arrival) offset.y = -age*(0.6F+static_cast<float>(n%3)*0.3F);
                C color = n%3 == 0 ? accent : cream;
                if (glass) color = n%3 == 0 ? C(255,119,150) : n%3 == 1 ? C(255,218,115) : ice;
                const V p = center+offset;
                pixels.box(p+V{1,2}, {3,2}, faded(ink,life*0.35F));
                if ((ko || arrival || glass) && n%3 == 0)
                    pixels.crystal(p, age<12 ? 2 : 1, faded(color,life));
                else
                {
                    pixels.box(p, {age<10 ? 3.0F : 2.0F,2}, faded(ice,life));
                    pixels.box(p, {2,1}, faded(color,life));
                }
            }
            // Short radial ice splinters give hits an unmistakable initial silhouette.
            if ((ko || cue == ArcadeCue::Hit) && age<9)
                for (int ray=0; ray<8; ++ray)
                {
                    const float angle = tau*static_cast<float>(ray)/8;
                    for (int step=0; step<4; ++step)
                    {
                        const float radius = 5+age*1.5F+static_cast<float>(step)*2;
                        pixels.box(center+V{std::cos(angle)*radius,std::sin(angle)*radius},
                                   {2,2}, faded(step<2 ? accent : cream,(1-age/9)*0.8F));
                    }
                }
        }
    for (const auto& ball : world.snowballs())
    {
        const V p = project(ball.position,8);
        const C accent = ball.owner<colors.size() ? colors[ball.owner] : C(192,204,221);
        const V ground = project(ball.position);
        pixels.box(ground-V{3,0},{7,2},C(44,72,96,65));
        const auto first=pixels.vertices.getVertexCount();
        if (ball.power==snowstorm::PowerUp::GiantSnowball)
        {
            pixels.box(p-V{5,7},{11,15},ink);
            pixels.box(p-V{7,5},{15,11},ink);
            pixels.box(p-V{5,5},{11,11},accent);
            pixels.box(p-V{4,5},{8,7},cream);
            pixels.box(p-V{3,4},{4,2},C::White);
        }
        else
        {
            pixels.box(p-V{2,3},{5,7},ink);
            pixels.box(p-V{3,2},{7,5},ink);
            pixels.box(p-V{2,2},{5,5},accent);
            pixels.box(p-V{2,2},{4,3},cream);
            pixels.box(p-V{1,2},{2,1},C::White);
        }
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
