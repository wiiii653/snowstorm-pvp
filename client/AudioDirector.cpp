#include "AudioDirector.hpp"
#include "MatchPoint.hpp"
#include <cmath>

namespace snowstorm
{
std::optional<std::size_t> chooseVoice(const Voices& voices, Cue cue)
{
    std::optional<std::size_t> idle, weakest;
    unsigned active=0;
    for (std::size_t i=0;i<voices.size();++i)
    {
        const auto v=voices[i];
        if (!v.serial) { idle=i; continue; }
        if (v.cue==cue && ++active>=spec(cue).limit) return {};
        if (!weakest || spec(v.cue).priority<spec(voices[*weakest].cue).priority ||
            (spec(v.cue).priority==spec(voices[*weakest].cue).priority && v.serial<voices[*weakest].serial))
            weakest=i;
    }
    if (idle) return idle;
    if (weakest && spec(voices[*weakest].cue).priority<=spec(cue).priority) return weakest;
    return {};
}

float mixGain(const Voices& voices, Cue cue)
{
    // Reserve room for the music and loops. Attenuate incidental sounds first.
    float important=0, incidental=0;
    for (auto v:voices)
        if (v.serial)
            (spec(v.cue).priority>=4 ? important : incidental)+=spec(v.cue).gain;
    const float foreground=std::min(1.F,1.8F/std::max(1.F,important));
    const float background=std::min(1.F,(2.6F-important*foreground)/std::max(1.F,incidental));
    return spec(cue).gain*(spec(cue).priority>=4 ? foreground : background);
}

float stereoPan(float x, float width)
{
    return width>0 ? .72F*std::clamp((2*x-width)/width,-1.F,1.F) : 0;
}

float pitchVariation(Tick tick, unsigned salt)
{
    auto hash=static_cast<std::uint32_t>(tick)*2654435761U+salt*2246822519U;
    hash^=hash>>16;
    return .966F+.068F*static_cast<float>(hash&1023U)/1023;
}

Cue throwCue(PowerUp power, Tick tick, std::size_t slot)
{
    if (power==PowerUp::GiantSnowball) return Cue::Giant;
    if (power==PowerUp::TripleShot) return Cue::Triple;
    return (tick+slot)%2 ? Cue::Throw : Cue::Toss;
}

Cue ambience(WeatherKind kind)
{
    if (kind==WeatherKind::Rain) return Cue::Rain;
    return kind==WeatherKind::Blizzard ? Cue::Blizzard : Cue::Wind;
}

AudioFrame::AudioFrame(const World& w)
    : tick(w.tick()), players(w.players()), walls(w.walls()), stats(w.stats()), flags(w.flags()),
      contested(w.hill() && w.hill()->contested()), matchPoint(matchPointMask(w)) {}

namespace
{
// World publishes impact positions for eight ticks. Player damage and wall
// durability have their own signals, so avoid layering a generic thud on them.
std::optional<Cue> surface(const AudioFrame& old, const World& w, Vector2 p)
{
    const auto near=[&](Vector2 center, float radius) {
        const float distance=std::hypot(p.x-center.x,p.y-center.y);
        return std::abs(distance-radius-World::snowballRadius)<.002F ||
               std::abs(distance-radius-World::giantRadius)<.002F;
    };
    for (const auto& hit:w.playerHits())
        if (near(w.players()[hit.player].position,World::playerRadius)) return {};
    for (const auto& prop:w.obstacles())
        if (near(prop.center,World::propRadius))
            return prop.kind==ObstacleKind::Snowman ? Cue::Snowman : Cue::Tree;
    for (const auto& wall:old.walls)
    {
        const auto dx=std::max(0.F,std::abs(p.x-wall.center.x)-.5F);
        const auto dy=std::max(0.F,std::abs(p.y-wall.center.y)-.5F);
        if (std::hypot(dx,dy)<=World::giantRadius+.002F) return {};
    }
    return Cue::Wall;
}
}

std::vector<SoundEvent> matchSounds(const AudioFrame& old, const World& w,bool unlocked)
{
    std::vector<SoundEvent> out;
    const auto tick=w.tick();
    if (tick!=old.tick+1 || old.players.size()!=w.players().size()) return out;
    const auto emit=[&](Cue cue, Vector2 pos, float pitch=0.F) {
        const unsigned salt=static_cast<unsigned>(cue)*31U+static_cast<unsigned>(out.size());
        out.push_back({cue,stereoPan(pos.x,w.arena().width),pitch ? pitch : pitchVariation(tick,salt)});
    };
    bool captured=false;
    if (w.captureTheFlag())
    {
        for (std::size_t team=0;team<w.flags().size();++team)
        {
            const auto& before=old.flags[team];
            const auto& flag=w.flags()[team];
            // A knockout may be followed by a recovery or handoff in the same tick.
            if (before.carrier && !w.players()[*before.carrier].health)
                emit(Cue::FlagDrop,w.players()[*before.carrier].position);
            if (flag.carrier && flag.carrier!=before.carrier)
            {
                emit(Cue::FlagPickup,flag.position,1);
                // Shared speakers: pan the defending team's alarm to its base.
                if (before.atHome()) emit(Cue::FlagAlarm,flag.home,team ? 1.12F : 1.F);
            }
            if (!before.atHome() && flag.atHome())
            {
                int previousScore=0;
                for (std::size_t slot=1-team;slot<old.players.size();slot+=2)
                    previousScore+=old.players[slot].score;
                if (w.teamScore(1-team)>previousScore)
                {
                    emit(Cue::FlagCapture,w.flags()[1-team].home,1);
                    captured=true;
                }
                else emit(Cue::FlagReturn,flag.home,1);
            }
        }
    }
    if (w.result()!=MatchResult::Playing)
    {
        if (unlocked) out.push_back({Cue::Trophy});
        if (!captured) out.push_back({w.result()==MatchResult::Draw ? Cue::Draw : Cue::Victory});
        return out;
    }
    for (std::size_t i=0;i<w.players().size();++i)
    {
        const auto& p=w.players()[i];
        const auto& before=old.players[i];
        const auto& stats=w.stats().players[i];
        const auto& last=old.stats.players[i];
        // A pickup can be spent in the very tick it was collected.
        auto power=before.power.expiresAt>tick ? before.power.kind : PowerUp::None;
        constexpr std::array pickups{Cue::PowerGiant,Cue::PowerTriple,Cue::PowerShield,Cue::PowerBuild};
        for (std::size_t k=0;k<pickups.size();++k)
            if (stats.powers[k]>last.powers[k])
            {
                power=static_cast<PowerUp>(k+1);
                emit(pickups[k],p.position,1);
            }
        if (before.power.kind!=PowerUp::None && before.power.expiresAt==tick)
            emit(Cue::Expire,p.position,1);
        if (stats.throws>last.throws) emit(throwCue(power,tick,i),p.position);
        if (stats.walls>last.walls) emit(Cue::Build,p.position);
        if (p.slideReady>before.slideReady) emit(Cue::Slide,p.position);
        if (p.slideUntil>tick+2 && (p.slideUntil-tick)%7==3) emit(Cue::Glide,p.position);
        if (before.slideUntil>old.tick && p.slideUntil<=tick) emit(Cue::Stop,p.position);
        if (!p.health && before.health) emit(Cue::Knockout,p.position,1);
        if (p.health && !before.health) emit(Cue::Respawn,p.position,1);
        if (!w.captureTheFlag() && p.score>before.score) emit(Cue::Point,p.position,1);
    }
    for (const auto& hit:w.playerHits())
    {
        const auto pos=w.players()[hit.player].position;
        if (hit.outcome==HitOutcome::Damage) emit(Cue::Hit,pos);
        else if (hit.outcome==HitOutcome::ShieldBlock) emit(Cue::Absorb,pos,1);
        else emit(Cue::Glide,pos,1.35F);
    }
    for (const auto& impact:w.impacts())
        if (impact.expiresAt==tick+8)
            if (const auto cue=surface(old,w,impact.position)) emit(*cue,impact.position);
    for (const auto& wall:old.walls)
    {
        const auto now=std::find_if(w.walls().begin(),w.walls().end(),
            [&](const auto& v){ return v.id==wall.id; });
        if (now!=w.walls().end())
        {
            if (now->health<wall.health) emit(Cue::Crack,wall.center);
        }
        else if (std::none_of(w.meltedWalls().begin(),w.meltedWalls().end(),
                 [&](Vector2 p){ return p.x==wall.center.x && p.y==wall.center.y; }))
            emit(Cue::Shatter,wall.center);
    }
    if (w.present() && w.present()->spawnedAt==tick) emit(Cue::Gift,w.present()->center,1);
    if (const auto& hill=w.hill())
    {
        if (hill->movesAt==tick+World::hillWarningTicks) emit(Cue::Warning,hill->next,1);
        if (hill->contested() && !old.contested) emit(Cue::Contested,hill->center);
        if (const auto slot=hill->capturer())
        {
            const auto progress=hill->progress[*slot];
            if (progress%10==1) emit(Cue::Capture,hill->center,.85F+.018F*progress);
        }
    }
    if (matchPointMask(w) & ~old.matchPoint) out.push_back({Cue::Match});
    if (w.remainingTicks()<=10*ticksPerSecond && w.remainingTicks()%ticksPerSecond==0)
        out.push_back({Cue::Last,0,w.remainingTicks()<=3*ticksPerSecond ? 1.25F : 1.F});
    return out;
}
}
