#pragma once

#include "Training.hpp"
#include <SFML/Graphics/RenderTarget.hpp>

namespace snowstorm
{
void drawLesson(sf::RenderTarget& target, const Tutorial& tutorial, const World& world,
                const Settings& settings, std::string_view pad);
}
