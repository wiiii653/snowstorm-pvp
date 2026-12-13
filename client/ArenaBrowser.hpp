#pragma once

#include "ArenaPreview.hpp"
#include <SFML/Graphics/RenderTarget.hpp>

namespace snowstorm
{
void drawArenaList(sf::RenderTarget& target, const ArenaList& maps, const Settings& draft,
                   std::string_view status, int tick);
}
