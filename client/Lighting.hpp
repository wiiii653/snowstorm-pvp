#pragma once

#include "WeatherFeedback.hpp"
#include <SFML/Graphics.hpp>
#include <optional>
#include <vector>

namespace snowstorm
{
class Lighting
{
  public:
    Lighting();
    void draw(sf::RenderTarget& target, const sf::Image& snow, const World& world,
              const WeatherFeedback& weather, int style, bool effects);
    static sf::Texture titleBank();

  private:
    // Compare projected geometry, since setup can reload a map with the same ID.
    std::vector<sf::Vector2i> layout_;
    std::optional<sf::Texture> ground_;
    sf::Texture shadows_;
};
}
