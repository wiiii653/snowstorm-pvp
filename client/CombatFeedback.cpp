#include "CombatFeedback.hpp"

namespace snowstorm
{
void CombatFeedback::reset(const World& world)
{
    tracks_={};
    previous_=world.players();
    tick_=world.tick();
}
void CombatFeedback::observe(const World& world)
{
    if (world.tick()<tick_) { reset(world); return; }
    if (world.tick()==tick_) return; // Paused/results renders cannot advance effects.
    for (std::size_t i=0;i<2;++i)
    {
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
    previous_=world.players();
    tick_=world.tick();
}
std::array<PlayerFeedback,2> CombatFeedback::values() const
{
    std::array<PlayerFeedback,2> result;
    for (std::size_t i=0;i<2;++i)
        result[i]={tracks_[i].recoil.peek(),tracks_[i].flash.peek(),tracks_[i].score.peek()};
    return result;
}
}
