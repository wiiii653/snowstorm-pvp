#pragma once

#include <SFML/Graphics/RenderTarget.hpp>

namespace snowstorm
{
class InstantReplay;
class SceneRenderer;
class World;
struct Settings;

void drawReplay(sf::RenderTarget& target, const SceneRenderer& renderer, const InstantReplay& replay,
                const World& result, const Settings& settings);
}
