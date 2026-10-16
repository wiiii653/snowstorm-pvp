#pragma once

#include "snowstorm/simulation/World.hpp"
#include "CombatFeedback.hpp"
#include "snowstorm/data/Files.hpp"
#include <SFML/Graphics.hpp>
#include <filesystem>
#include <string>
#include <string_view>

namespace snowstorm
{
struct ControllerFrame;

class ResourceManager
{
public:
    explicit ResourceManager(const std::filesystem::path& root);
    sf::Texture players;
    sf::Texture slides;
    sf::Texture pine;
};

class SceneRenderer
{
public:
    static constexpr unsigned pixelWidth = 640;
    static constexpr unsigned pixelHeight = 360;
    explicit SceneRenderer(const ResourceManager& resources);
    void drawTitle(sf::RenderTarget& target, bool muted, Opponent opponent = Opponent::Human) const;
    void draw(sf::RenderTarget& target, const World& world, bool paused,
              const std::array<std::string, 2>& controllers = {},
              const std::array<PlayerFeedback,2>& feedback = {},
              const std::vector<SnowBurst>& bursts = {}, bool effects = true,
              bool muted = false, const std::vector<WallPuddle>& puddles = {}) const;

    void drawSettings(sf::RenderTarget& target, const Settings& settings, int selected,
                      std::string_view status) const;
    void drawControllerTest(sf::RenderTarget& target, const ControllerFrame& frame,
                            const std::array<std::string, 2>& labels,
                            const std::array<std::string, 2>& names) const;

private:
    void player(sf::RenderTarget& target, const Player& player, std::size_t index,
                Tick tick, const PlayerFeedback& feedback) const;
    const ResourceManager& resources_;
};
} // namespace snowstorm
