#pragma once

#include "WeatherFeedback.hpp"
#include <SFML/Graphics/RenderTarget.hpp>

namespace snowstorm
{
void drawWeatherGround(sf::RenderTarget &target, const World &world, const WeatherFeedback &weather,
                       bool effects);
void drawPrecipitation(sf::RenderTarget &target, const World &world, const WeatherFeedback &weather,
                       bool foreground, bool effects);
} // namespace snowstorm
