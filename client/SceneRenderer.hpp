#pragma once

#include "snowstorm/simulation/World.hpp"
#include <SFML/Graphics.hpp>
#include <filesystem>
#include <string>

namespace snowstorm
{
class ResourceManager
{
public:
    explicit ResourceManager(const std::filesystem::path& root);
    sf::Texture players;
    sf::Texture pine;
};

class SceneRenderer
{
public:
    static constexpr unsigned pixelWidth = 640;
    static constexpr unsigned pixelHeight = 360;
    explicit SceneRenderer(const ResourceManager& resources);
    void draw(sf::RenderTarget& target, const World& world, bool paused,
              const std::array<std::string, 2>& controllers = {}) const;

private:
    void player(sf::RenderTarget& target, const Player& player, std::size_t index,
                Tick tick) const;
    const ResourceManager& resources_;
};
} // namespace snowstorm
