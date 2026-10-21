#pragma once

#include "snowstorm/simulation/World.hpp"
#include "CombatFeedback.hpp"
#include "LocalPlay.hpp"
#include "snowstorm/data/Files.hpp"
#include <SFML/Graphics.hpp>
#include <filesystem>
#include <string>
#include <string_view>

namespace snowstorm
{
struct ControllerFrame;
class TitleEffects;
struct PlayOverlay
{
    int selected{0};
    int introCount{0};
    Tick victoryTick{0};
    bool waitingForRelease{false};
    bool keyboardAutoFire{true};
    bool backgroundOnly{false}; // Render the frozen arena beneath another menu window.
    std::array<bool,2> aimLocked{};
    std::array<CombatNotice,2> notices{};
    int uiScale{1};
    KeyboardBindings keyboardBindings{defaultKeyboardBindings};
    PadBindings padBindings{defaultPadBindings};
};

class ResourceManager
{
public:
    explicit ResourceManager(const std::filesystem::path& root);
    sf::Texture players;
    sf::Texture slides;
    sf::Texture snowfield;
};

class SceneRenderer
{
public:
    static constexpr unsigned pixelWidth = 640;
    static constexpr unsigned pixelHeight = 360;
    explicit SceneRenderer(const ResourceManager& resources);
    void drawTitle(sf::RenderTarget& target, const TitleEffects& effects, bool muted,
                   Opponent opponent = Opponent::Human, int selected = 0,
                   const std::array<std::string,2>& controllers = {},
                   int uiScale = 1, ComputerDifficulty difficulty = ComputerDifficulty::Normal,
                   bool animated = true) const;
    // preserveBackground requires the caller to draw a fresh backdrop first.
    void drawControls(sf::RenderTarget& target, const Settings& settings, int page,
                      bool preserveBackground = false) const;
    [[nodiscard]] static int controlsPages(const Settings& settings);
    void drawAccessibility(sf::RenderTarget& target, const Settings& settings, int selected,
                           std::string_view status, bool preserveBackground = false) const;
    void drawBindings(sf::RenderTarget& target, const Settings& settings, bool pad, int selected,
                      bool capturing, std::string_view status,
                      bool preserveBackground = false) const;
    void draw(sf::RenderTarget& target, const World& world, bool paused,
              const std::array<std::string, 2>& controllers = {},
              const std::array<PlayerFeedback,2>& feedback = {},
              const std::vector<SnowBurst>& bursts = {}, bool effects = true,
              bool muted = false, const std::vector<WallPuddle>& puddles = {},
              const PlayOverlay& overlay = {}, const WeatherFeedback& weather = {}) const;

    void drawSettings(sf::RenderTarget& target, const Settings& settings, int selected,
                      std::string_view status, bool preserveBackground = false) const;
    void drawControllerTest(sf::RenderTarget& target, const ControllerFrame& frame,
                            const std::array<std::string, 2>& labels,
                            const std::array<std::string, 2>& names,
                            bool preserveBackground = false) const;

private:
    void player(sf::RenderTarget& target, const Player& player, std::size_t index,
                Tick tick, const PlayerFeedback& feedback) const;
    const ResourceManager& resources_;
};
} // namespace snowstorm
