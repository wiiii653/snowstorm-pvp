#pragma once
#include "snowstorm/data/Progress.hpp"
#include <SFML/Graphics/RenderTarget.hpp>

namespace snowstorm
{
std::string slotLabel(const PlayerProfile& profile,std::size_t slot);
void drawTrophyRoom(sf::RenderTarget& target,const Settings& settings,const Career& career,std::size_t slot,int page);
void drawRewardHint(sf::RenderTarget& target,const Career& career,int selected,int scale);
void drawPodium(sf::RenderTarget& target,std::size_t id,sf::Vector2f center);
void drawReset(sf::RenderTarget& target,const PlayerProfile& profile,std::size_t slot,int selected);
}
