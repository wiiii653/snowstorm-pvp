#pragma once

#include "CombatFeedback.hpp"
#include "snowstorm/data/Files.hpp"
#include <SFML/Graphics/RenderTarget.hpp>

namespace snowstorm
{
void drawScoreSparks(sf::RenderTarget& target, const World& world,
                     const std::array<PlayerFeedback,maxPlayers>& feedback);
// Ground bursts sit behind the hill boundary, cover and standing players.
void drawImpactLayer(sf::RenderTarget& target, const World& world, const Particles* particles,
                     const std::vector<SnowBurst>& bursts, const std::array<sf::Color,maxPlayers>& colors);
void drawCombatParticles(sf::RenderTarget& target, const World& world, const Particles* particles,
                         const std::array<sf::Color,maxPlayers>& colors, const PlayerProfiles& profiles);
// Stateless native-pixel effects: only the observed simulation tick sets their age.
void drawArcadeEffects(sf::RenderTarget& target, const World& world,
                       const std::vector<SnowBurst>& bursts, bool animated, const std::array<sf::Color,maxPlayers>& colors);
}
