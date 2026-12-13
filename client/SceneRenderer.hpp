#pragma once

#include "snowstorm/simulation/World.hpp"
#include "CombatFeedback.hpp"
#include "Lighting.hpp"
#include "ArenaBrowser.hpp"
#include "LocalPlay.hpp"
#include "MenuAnimation.hpp"
#include "PlayerSprite.hpp"
#include <optional>
#include "snowstorm/data/Files.hpp"
#include <SFML/Graphics.hpp>
#include <filesystem>
#include <string>
#include <string_view>

namespace snowstorm
{
struct Career;
struct ControllerFrame;
class TitleEffects;
inline sf::Color playerAccent(const PlayerProfile& profile)
{
    return sf::Color((playerSprite::palettes[profile.colorId][1]<<8)|255);
}
struct PlayOverlay
{
    PlayerProfiles players{defaultPlayerProfiles};
    const Particles* particles{};
    bool screenShake{true};
    int selected{0};
    int introCount{0};
    double introRemaining{};
    Tick victoryTick{0};
    std::string toast;
    bool waitingForRelease{false};
    bool keyboardAutoFire{true};
    bool tutorial{}, practice{};
    int tutorialStars{};
    bool exhibition{false};
    bool replay{false};
    bool backgroundOnly{false}; // Render the frozen arena beneath another menu window.
    std::array<bool,maxPlayers> aimLocked{};
    std::array<CombatNotice,maxPlayers> notices{};
    int uiScale{1};
    KeyboardBindings keyboardBindings{defaultKeyboardBindings};
    PadBindings padBindings{defaultPadBindings};
};

class ResourceManager
{
public:
    explicit ResourceManager(const std::filesystem::path& root);
    [[nodiscard]] const sf::Texture& playerTexture(std::size_t slot, const PlayerProfile& profile,
                                                   bool sliding=false, bool flash=false) const;
    sf::Image snowfield;
    sf::Texture arenaCover;
private:
    struct Atlas
    {
        sf::Image source;
        mutable std::array<std::optional<sf::Texture>,maxPlayers> masks{};
        // Only requested variants occupy GPU storage. Each slot has its own cap silhouette.
        mutable std::array<std::optional<sf::Texture>,maxPlayers*playerColorIds.size()*playerHatIds.size()> variants{};
    };
    Atlas standing_, sliding_;
};

class SceneRenderer
{
public:
    static constexpr unsigned pixelWidth = 640;
    static constexpr unsigned pixelHeight = 360;
    explicit SceneRenderer(const ResourceManager& resources);
    void beginMenuFrame(LocalScreen screen, double elapsed, bool focused, bool enabled);
    sf::RenderTarget& menuTarget(sf::RenderTarget& fallback) const;
    void finishMenuFrame(sf::RenderTarget& target) const;
    void drawTitle(sf::RenderTarget& target, const TitleEffects& effects, bool muted,
                   const Settings& settings, int selected,
                   const std::array<std::string,maxPlayers>& controllers) const;
    // preserveBackground requires the caller to draw a fresh backdrop first.
    void drawControls(sf::RenderTarget& target, const Settings& settings, int page,
                      bool preserveBackground = false) const;
    [[nodiscard]] static int controlsPages(const Settings& settings);
    void drawPlayers(sf::RenderTarget& target, const Settings& draft, std::size_t slot, int selected,
                     const std::optional<std::string>& nameEntry, Tick previewTick, std::string_view status, const Career& career) const;
    void drawAccessibility(sf::RenderTarget& target, const Settings& settings, int selected,
                           std::string_view status, bool preserveBackground, std::size_t resetSlot) const;
    void drawBindings(sf::RenderTarget& target, const Settings& settings, bool pad, int selected,
                      bool capturing, std::string_view status,
                      bool preserveBackground = false) const;
    void draw(sf::RenderTarget& target, const World& world, bool paused,
              const std::array<std::string, maxPlayers>& controllers = {},
              const std::array<PlayerFeedback,maxPlayers>& feedback = {},
              const std::vector<SnowBurst>& bursts = {}, bool effects = true,
              bool muted = false, const std::vector<WallPuddle>& puddles = {},
              const PlayOverlay& overlay = {}, const WeatherFeedback& weather = {}) const;

    void drawTrainingMenu(sf::RenderTarget& target, bool offer, const Settings& draft, int selected,
                          std::string_view status) const;
    void drawSettings(sf::RenderTarget& target, const Settings& settings, int selected,
                      std::string_view status, bool preserveBackground,
                      const std::array<std::string,maxPlayers>& controllers, const ArenaList& previews) const;
    void drawControllerTest(sf::RenderTarget& target, const ControllerFrame& frame,
                            const std::array<std::string, maxPlayers>& labels,
                            const std::array<std::string, maxPlayers>& names,
                            bool preserveBackground = false, std::size_t firstSlot = 0) const;

private:
    void player(sf::RenderTarget& target, const Player& player, std::size_t index,
                Tick tick, const PlayerFeedback& feedback, const PlayerProfile& profile) const;
    const ResourceManager& resources_;
    MenuAnimation motion_;
    mutable std::array<std::optional<sf::RenderTexture>,2> panels_;
    std::size_t front_{};
    bool outgoing_{};
    mutable Lighting lighting_;
};
} // namespace snowstorm
