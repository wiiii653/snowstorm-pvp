#include "Particles.hpp"
#include "InputProjection.hpp"
#include <algorithm>
#include <cmath>

namespace snowstorm
{
using Kind = ParticleKind;
constexpr float tau = 6.2831853F;

Vector2 Particle::position(Tick now) const
{
    const Tick elapsed=now>=born ? now-born : 0;
    const float t=static_cast<float>(landing ? std::min(elapsed,landing) : elapsed);
    return {offset.x+velocity.x*t,offset.y+velocity.y*t+gravity*t*t};
}

void Particles::reset(const World& world)
{
    count_=0;
    shakeAt_.reset();
    for (std::size_t i=0;i<maxPlayers;++i) pickups_[i]=world.stats().players[i].presents();
    walls_.clear();
    for (const auto& wall:world.walls()) walls_.push_back({wall,0});
}

void Particles::advance(Tick now)
{
    auto last=std::remove_if(pool_.begin(),pool_.begin()+count_,[now](const Particle& p) {
        return now<p.born || now-p.born>=p.lifetime;
    });
    count_=static_cast<std::size_t>(last-pool_.begin());
}

bool Particles::spawn(Particle particle)
{
    if (count_==capacity || !particle.lifetime) return false;
    pool_[count_++]=particle;
    return true;
}

Vector2 Particles::shake(Tick now) const
{
    constexpr Vector2 offsets[]={{-2,0},{1,1},{-1,0},{0,-1}};
    if (!shakeAt_ || now<*shakeAt_ || now-*shakeAt_>=std::size(offsets)) return {};
    return offsets[now-*shakeAt_];
}

float Particles::wallScale(std::uint64_t id, Tick now) const
{
    // Raise three courses, then settle the cap on the eighth tick.
    constexpr float scale[]={.38F,.42F,.55F,.66F,.71F,.86F,.97F,1.04F};
    for (const auto& track:walls_)
        if (track.wall.id==id && track.born && now>=track.born && now-track.born<std::size(scale))
            return scale[now-track.born];
    return 1;
}

void Particles::burst(Kind kind, Vector2 center, Tick now, unsigned count, std::size_t owner)
{
    for (unsigned i=0;i<count && count_<capacity;++i)
    {
        const float angle=tau*i/count+static_cast<float>(now%7)*0.13F;
        const float x=std::cos(angle), y=std::sin(angle);
        const unsigned variant=static_cast<unsigned>((now+i*7)%23);
        const bool large=kind==Kind::Ice || kind==Kind::Ribbon;
        const Tick land=(large ? 16 : 12)+variant%6;
        const float speed=(large ? 2.2F : 1.3F)+0.25F*(variant%5);
        // Choose initial lift to land exactly on the projected ground plane.
        constexpr float gravity=0.13F;
        Particle p{kind,now,land+8,center,{x*3,-8+y*3},
                   {x*speed,8.0F/land-gravity*land},gravity,land,owner,variant};
        // Open a clear centre around the collector before the ribbons fall.
        if (kind==Kind::Ribbon)
            p={kind,now,27,center,{x*15,-16+y*12},{x*speed,y*2.5F-1.6F},.09F,0,owner,variant};
        if (kind==Kind::Star)
            p={kind,now,26,center,{x*30,-12+y*18},{x*4,y*2.6F-1.6F},0.07F,0,owner,variant};
        if (kind==Kind::Dust)
            p={kind,now,13,center,{x*14,y*3},{x*0.7F,-1.2F-0.4F*(variant%4)},0,0,owner,variant};
        if (kind==Kind::Energy)
            p={kind,now,15,center,{x*World::hillRadius*camera::xPixelsPerUnit,
               y*World::hillRadius*camera::yPixelsPerUnit},{x*0.9F,y*0.5F-1.6F},0.07F,0,owner,variant};
        spawn(p);
    }
}

void Particles::observe(const World& world, const std::vector<Player>& previous)
{
    const Tick now=world.tick();
    advance(now);
    // Compare IDs before replacing the snapshot. Natural melts never shatter.
    for (const auto& track:walls_)
    {
        const auto& wall=track.wall;
        const auto current=std::find_if(world.walls().begin(),world.walls().end(),
            [&](const SnowWall& w){ return w.id==wall.id; });
        if (current!=world.walls().end() && current->health==wall.health) continue;
        if (current==world.walls().end())
        {
            if (std::any_of(world.meltedWalls().begin(),world.meltedWalls().end(),
                [&](Vector2 p){ return p.x==wall.center.x && p.y==wall.center.y; })) continue;
            burst(Kind::Ice,wall.center,now,34);
            shakeAt_=now;
        }
        spawn({Kind::Ring,now,9,wall.center,{0,-7},{}});
    }
    walls_.erase(std::remove_if(walls_.begin(),walls_.end(),[&](const WallTrack& track) {
        return std::none_of(world.walls().begin(),world.walls().end(),
            [&](const SnowWall& w){ return w.id==track.wall.id; });
    }),walls_.end());
    for (const auto& wall:world.walls())
    {
        auto it=std::find_if(walls_.begin(),walls_.end(),
            [&](const WallTrack& track){ return track.wall.id==wall.id; });
        if (it==walls_.end())
        {
            burst(Kind::Dust,wall.center,now,18);
            walls_.push_back({wall,now});
        }
        else it->wall=wall;
    }
    for (std::size_t slot=0;slot<world.players().size();++slot)
    {
        const auto& p=world.players()[slot];
        // Gifts can rotate unclaimed, or be consumed on the spawn tick.
        const auto collected=world.stats().players[slot].presents();
        if (collected>pickups_[slot])
        {
            spawn({Kind::Pickup,now,18,p.position,{0,-15},{},0,0,slot});
            burst(Kind::Ribbon,p.position,now,42);
        }
        pickups_[slot]=collected;
        if (!p.health && previous[slot].health)
        {
            burst(Kind::Star,p.position,now,12,slot);
            shakeAt_=now;
        }
        if (world.hill() && p.score>previous[slot].score)
        {
            spawn({Kind::HillPulse,now,16,world.hill()->center,{},{},0,0,slot});
            burst(Kind::Energy,world.hill()->center,now,32,slot);
        }
        if (p.health && now<p.slideUntil)
            for (float side:{-1.F,1.F})
            {
                const auto d=p.slideDirection;
                const float spread=side*(0.6F+0.25F*(now%4));
                spawn({Kind::Powder,now,15,p.position,{-d.x*13,-d.y*6},
                    {-d.x*1.1F-d.y*spread,-1.6F-d.y*0.5F+d.x*spread*0.4F},0.16F,10});
            }
    }
    for (const auto& hit:world.impacts())
        if (hit.expiresAt==now+8) burst(Kind::Puff,hit.position,now,18);

    const auto wind=world.weather().wind;
    for (const auto& ball:world.snowballs())
    {
        const bool heavy=ball.power==PowerUp::GiantSnowball;
        // Interleave samples along this tick's swept segment. Older powder
        // drifts farther in the wind, even after the projectile has landed.
        const unsigned samples=heavy ? 5 : 3;
        for (unsigned i=0;i<samples;++i)
        {
            const float lag=static_cast<float>(i)/(samples*ticksPerSecond);
            const unsigned v=static_cast<unsigned>((ball.id+now*samples+i)%8);
            spawn({heavy ? Kind::HeavyTrail : Kind::Trail,now,heavy ? 10U : 7U,ball.position,
                {-lag*ball.velocity.x*camera::xPixelsPerUnit,
                 -8-lag*ball.velocity.y*camera::yPixelsPerUnit+(v%2 ? 1.F : -1.F)},
                {wind.x*0.32F,wind.y*0.25F},0.04F,0,ball.owner,v});
        }
    }
}
}
