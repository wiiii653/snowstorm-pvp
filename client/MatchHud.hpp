#pragma once

#include "snowstorm/core/PlayerSlot.hpp"

#include <SFML/Graphics/RenderTarget.hpp>
#include <array>
#include <string>

namespace snowstorm
{
class World;
class ResourceManager;
struct PlayerFeedback;
struct PlayOverlay;

// Reads match state only; ornaments and copper highlights use simulation ticks.
void drawMatchHud(sf::RenderTarget &target, const World &world,
                  const std::array<std::string, maxPlayers> &controllers, const PlayOverlay &overlay,
                  bool effects, bool muted, bool showNotices, const ResourceManager& resources,
                  const std::array<PlayerFeedback,maxPlayers>& cues);
} // namespace snowstorm
