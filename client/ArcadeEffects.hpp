#pragma once

#include "CombatFeedback.hpp"
#include <SFML/Graphics/RenderTarget.hpp>

namespace snowstorm
{
void drawScoreSparks(sf::RenderTarget& target, const World& world,
                     const std::array<PlayerFeedback,maxPlayers>& feedback);
void drawCombatParticles(sf::RenderTarget& target, const World& world, const Particles* particles,
                         const std::array<sf::Color,maxPlayers>& colors);
// Stateless native-pixel effects: only the observed simulation tick sets their age.
void drawArcadeEffects(sf::RenderTarget& target, const World& world,
                       const std::vector<SnowBurst>& bursts, bool animated, const std::array<sf::Color,maxPlayers>& colors);
}
