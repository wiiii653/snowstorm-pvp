#include "CombatFeedback.hpp"
#include <algorithm>

namespace snowstorm
{
void CombatFeedback::reset(const World& world)
{
    tracks_={};
    events_.clear();
    bursts_.clear();
    puddles_.clear();
    notices_={};
    moving_={};
    walls_=world.walls();
    props_=world.obstacles();
    result_=world.result();
    previous_=world.players();
    tick_=world.tick();
}
void CombatFeedback::observe(const World& world)
{
    events_.clear();
    if (world.tick()<tick_) { reset(world); return; }
    if (world.tick()==tick_) return; // Paused/results renders cannot advance effects.
    for (auto& notice:notices_)
        if (world.tick()>=notice.until) notice={};
    for (const auto& hit:world.playerHits())
    {
        const auto kind=hit.outcome==HitOutcome::SlideBlock ? NoticeKind::SlideBlock :
            hit.outcome==HitOutcome::Protected ? NoticeKind::Protected :
            hit.owner==World::environmentOwner ? NoticeKind::SnowmanHit : NoticeKind::Hit;
        notices_[hit.player]={kind,world.tick()+45};
    }
    puddles_.erase(std::remove_if(puddles_.begin(),puddles_.end(),[&](const auto& puddle) {
        return world.tick()-puddle.born>=WallPuddle::lifetime;
    }),puddles_.end());
    for (const auto& wall:walls_)
    {
        // Only lifetime expiry leaves a fully melted pool.
        if (world.tick()<wall.expiresAt || world.tick()-wall.expiresAt>=WallPuddle::lifetime) continue;
        const auto existing=std::find_if(world.walls().begin(),world.walls().end(),
            [&](const auto& value) { return value.id==wall.id; });
        if (existing==world.walls().end())
        {
            if (puddles_.size()==64) puddles_.erase(puddles_.begin());
            puddles_.push_back({wall.center,wall.expiresAt});
        }
    }
    walls_=world.walls();
    bursts_.erase(std::remove_if(bursts_.begin(),bursts_.end(),[&](const auto& burst) {
        return world.tick()-burst.born>=24;
    }),bursts_.end());
    const auto emit=[&](ArcadeCue cue, Vector2 position, std::size_t player) {
        events_.push_back({cue,position,player});
        if (cue!=ArcadeCue::Throw && cue!=ArcadeCue::Finish)
        {
            if (bursts_.size()==64) bursts_.erase(bursts_.begin());
            bursts_.push_back({events_.back(),world.tick()});
        }
    };
    for (std::size_t i=0;i<2;++i)
    {
        const auto& now=world.players()[i];
        const auto& old=previous_[i];
        moving_[i]=old.health>0 && now.health>0 &&
            (now.position.x!=old.position.x || now.position.y!=old.position.y);
        if (now.stunnedUntil>old.stunnedUntil && world.tick()<now.stunnedUntil)
            notices_[i]={world.tick()<now.duckUntil ? NoticeKind::TreeShot : NoticeKind::TreeBump,
                         world.tick()+45};
        if (old.health==0 && now.health>0) notices_[i]={};
        if (now.throwReady>old.throwReady && now.throwReady>world.tick()) emit(ArcadeCue::Throw,now.position,i);
        if (now.slideReady>old.slideReady) emit(ArcadeCue::Slide,now.position,i);
        if (now.buildReady>old.buildReady) emit(ArcadeCue::Build,world.buildPlacement(i).center,i);
        if (now.health<old.health)
            emit(now.health==0 ? ArcadeCue::Knockout : ArcadeCue::Hit,now.position,i);
        if (old.health==0 && now.health>0) emit(ArcadeCue::Respawn,now.position,i);
        auto& t=tracks_[i];
        const auto& player=world.players()[i];
        t.recoil.step(1); t.flash.step(1); t.score.step(1);
        if (player.throwReady>previous_[i].throwReady && player.throwReady>world.tick())
            t.recoil=tweeny::from(1.0F).to(0.0F).via(tweeny::easing::quadraticOut).during(6U).build();
        if (player.health<previous_[i].health)
            t.flash=tweeny::from(1.0F).to(0.0F).via(tweeny::easing::quadraticOut).during(8U).build();
        if (player.score>previous_[i].score)
            t.score=tweeny::from(1.0F).to(0.0F).via(tweeny::easing::cubicOut).during(15U).build();
    }
    for (const auto& prop:world.obstacles())
    {
        const auto old=std::find_if(props_.begin(),props_.end(),[&](const auto& value) { return value.id==prop.id; });
        if (old!=props_.end() && old->bulbsIntact && !prop.bulbsIntact)
            emit(ArcadeCue::Shatter,prop.center,2);
    }
    if (result_==MatchResult::Playing && world.result()!=MatchResult::Playing)
        emit(ArcadeCue::Finish,{},2);
    props_=world.obstacles();
    result_=world.result();
    previous_=world.players();
    tick_=world.tick();
}
std::array<PlayerFeedback,2> CombatFeedback::values() const
{
    std::array<PlayerFeedback,2> result;
    for (std::size_t i=0;i<2;++i)
        result[i]={tracks_[i].recoil.peek(),tracks_[i].flash.peek(),tracks_[i].score.peek(),moving_[i]};
    return result;
}
}
