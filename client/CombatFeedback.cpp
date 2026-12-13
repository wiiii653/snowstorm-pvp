#include "CombatFeedback.hpp"
#include <algorithm>
#include <cmath>

namespace snowstorm
{
void CombatFeedback::reset(const World &world)
{
    tracks_ = {};
    events_.clear();
    bursts_.clear();
    puddles_.clear();
    notices_ = {};
    moving_ = {};
    props_ = world.obstacles();
    result_ = world.result();
    previous_ = world.players();
    tick_ = world.tick();
    weather_.reset(world);
    particles_.reset(world);
}
void CombatFeedback::observe(const World &world)
{
    events_.clear();
    if (world.tick() < tick_)
    {
        reset(world);
        return;
    }
    if (world.tick() == tick_)
        return; // Paused/results renders cannot advance effects.
    weather_.observe(world);
    particles_.observe(world,previous_);
    for (auto &notice : notices_)
        if (world.tick() >= notice.until)
            notice = {};
    for (const auto &hit : world.playerHits())
    {
        const auto kind = hit.outcome == HitOutcome::SlideBlock  ? NoticeKind::SlideBlock
                          : hit.outcome == HitOutcome::Protected ? NoticeKind::Protected
                          : hit.outcome == HitOutcome::ShieldBlock ? NoticeKind::ShieldBlock
                          : hit.power == PowerUp::GiantSnowball ? NoticeKind::GiantHit
                          : hit.power == PowerUp::TripleShot ? NoticeKind::TripleHit
                          : hit.owner == World::environmentOwner ? NoticeKind::SnowmanHit
                                                                 : NoticeKind::Hit;
        notices_[hit.player] = {kind, world.tick() + 45};
    }
    puddles_.erase(std::remove_if(puddles_.begin(), puddles_.end(), [&](const auto &puddle)
                                  { return world.tick() - puddle.born >= WallPuddle::lifetime; }),
                   puddles_.end());
    for (const auto center : world.meltedWalls())
    {
        if (puddles_.size() == 64)
            puddles_.erase(puddles_.begin());
        puddles_.push_back({center, world.tick()});
    }
    bursts_.erase(std::remove_if(bursts_.begin(), bursts_.end(), [&](const auto &burst)
                                 { return world.tick() - burst.born >= 24; }),
                  bursts_.end());
    const auto emit = [&](ArcadeCue cue, Vector2 position, std::size_t player)
    {
        events_.push_back({cue, position, player});
        if (cue != ArcadeCue::Throw && cue != ArcadeCue::Finish)
        {
            if (bursts_.size() == 64)
                bursts_.erase(bursts_.begin());
            bursts_.push_back({events_.back(), world.tick()});
        }
    };
    for (std::size_t i = 0; i < world.players().size(); ++i)
    {
        const auto &now = world.players()[i];
        const auto &old = previous_[i];
        auto &t = tracks_[i];
        t.slideTicks =
            now.health > 0 && world.tick() < now.slideUntil && now.slideReady == old.slideReady
                ? t.slideTicks + world.tick() - tick_
                : 0;
        const bool upright = old.health > 0 && now.health > 0 && world.tick() >= now.slideUntil &&
                             world.tick() >= now.stunnedUntil;
        moving_[i] =
            upright && (now.position.x != old.position.x || now.position.y != old.position.y);
        if (moving_[i])
        {
            const float distance =
                std::hypot(now.position.x - old.position.x, now.position.y - old.position.y);
            t.stride = std::fmod(t.stride + distance / PlayerFeedback::strideLength, 1.0F);
            t.idleTicks = 0;
        }
        else
        {
            t.stride = 0;
            t.idleTicks = upright ? t.idleTicks + world.tick() - tick_ : 0;
        }
        if (now.health == 0 || old.health == 0)
            t.throwUntil = 0;
        if (now.stunnedUntil > old.stunnedUntil && world.tick() < now.stunnedUntil)
            notices_[i] = {world.tick() < now.duckUntil ? NoticeKind::TreeShot
                                                        : NoticeKind::TreeBump,
                           world.tick() + 45};
        if (old.health == 0 && now.health > 0)
            notices_[i] = {};
        if (now.throwReady > old.throwReady && now.throwReady > world.tick())
            emit(ArcadeCue::Throw, now.position, i);
        if (now.slideReady > old.slideReady)
            emit(ArcadeCue::Slide, now.position, i);
        if (now.buildReady > old.buildReady)
            emit(ArcadeCue::Build, world.buildPlacement(i).center, i);
        if (now.health < old.health)
            emit(now.health == 0 ? ArcadeCue::Knockout : ArcadeCue::Hit, now.position, i);
        if (old.health == 0 && now.health > 0)
            emit(ArcadeCue::Respawn, now.position, i);
        const auto &player = world.players()[i];
        t.recoil.step(1);
        t.flash.step(1);
        t.score.step(1);
        if (player.throwReady > previous_[i].throwReady && player.throwReady > world.tick())
        {
            t.throwUntil = world.tick() + PlayerFeedback::throwDuration;
            t.recoil =
                tweeny::from(1.0F).to(0.0F).via(tweeny::easing::quadraticOut).during(6U).build();
        }
        if (player.health < previous_[i].health)
            t.flash =
                tweeny::from(1.0F).to(0.0F).via(tweeny::easing::quadraticOut).during(8U).build();
        if (player.score > previous_[i].score)
            t.score = tweeny::from(1.0F).to(0.0F).via(tweeny::easing::cubicOut).during(15U).build();
    }
    for (const auto &prop : world.obstacles())
    {
        const auto old = std::find_if(props_.begin(), props_.end(),
                                      [&](const auto &value) { return value.id == prop.id; });
        if (old != props_.end() && old->bulbsIntact && !prop.bulbsIntact)
            emit(ArcadeCue::Shatter, prop.center, World::environmentOwner);
    }
    if (result_ == MatchResult::Playing && world.result() != MatchResult::Playing)
        emit(ArcadeCue::Finish, {}, World::environmentOwner);
    props_ = world.obstacles();
    result_ = world.result();
    previous_ = world.players();
    tick_ = world.tick();
}
std::array<PlayerFeedback, maxPlayers> CombatFeedback::values() const
{
    std::array<PlayerFeedback, maxPlayers> result{};
    for (std::size_t i = 0; i < previous_.size(); ++i)
    {
        const auto &track = tracks_[i];
        result[i] = {track.recoil.peek(),
                     track.flash.peek(),
                     track.score.peek(),
                     moving_[i],
                     track.stride,
                     track.idleTicks,
                     track.throwUntil > tick_ ? track.throwUntil - tick_ : 0,
                     tick_,
                     track.slideTicks};
    }
    return result;
}
} // namespace snowstorm
