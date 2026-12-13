#pragma once

#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Texture.hpp>

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

namespace snowstorm
{
// Cosmetic title time and randomness belong to the client, independently of World.
class TitleEffects
{
public:
    TitleEffects();
    void update(double seconds);
    [[nodiscard]] std::uint64_t tick() const noexcept { return tick_; }
    void drawBackdrop(sf::RenderTarget& target, bool animated) const;
    void drawLogo(sf::RenderTarget& target, bool animated) const;
    void drawSnow(sf::RenderTarget& target) const;

private:
    static constexpr std::string_view logo = "SNOWSTORM";
    static constexpr int logoScale = 5;
    static constexpr int logoWidth = static_cast<int>(logo.size()) * 9 * logoScale - logoScale;
    static constexpr int logoLeft = (640 - logoWidth) / 2;
    static constexpr int logoTop = 29;

    struct Flake
    {
        float x{}, y{}, speed{}, phase{};
        unsigned layer{};
    };
    struct Column
    {
        int surface{-1};
        float depth{};
    };

    std::uint32_t random();
    void respawn(Flake& flake, bool initial);
    void step();

    std::array<Flake, 224> flakes_{};
    std::array<Column, logoWidth> columns_{};
    std::uint32_t seed_{0x534E4F57U};
    std::uint64_t tick_{};
    double accumulator_{};
    mutable std::optional<sf::Texture> bank_;
};
} // namespace snowstorm
