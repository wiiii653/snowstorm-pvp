#pragma once

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>
#include <string_view>

namespace snowstorm
{
// Shared with MatchHud's copper, holly, palette and bitmap drawing primitives.
void drawMenuPanel(sf::RenderTarget &target, sf::Vector2f position, sf::Vector2f size);
void drawMenuSelection(sf::RenderTarget &target, sf::Vector2f position, sf::Vector2f size);
void drawMenuHeading(sf::RenderTarget &target, std::string_view label, sf::Vector2f position,
                     int scale = 2);
void drawMenuScrim(sf::RenderTarget &target);
// A frozen winter backdrop for standalone menu renders; live callers supply an underlay.
void prepareMenuBackground(sf::RenderTarget &target, bool preserveBackground);
} // namespace snowstorm
