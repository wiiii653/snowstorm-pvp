#pragma once

#include "CombatFeedback.hpp"
#include <SFML/Graphics/RenderTarget.hpp>

namespace snowstorm
{
// Stateless native-pixel effects: only the observed simulation tick sets their age.
void drawArcadeEffects(sf::RenderTarget& target, const World& world,
                       const std::vector<SnowBurst>& bursts, bool animated, const std::array<sf::Color,maxPlayers>& colors);
}
