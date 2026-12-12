#pragma once

#include "snowstorm/data/Files.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace snowstorm::playerStyle
{
using Rgb = std::array<std::uint8_t, 3>;

// Seven team slots per outfit, matching tools/player_sprite_art.py's H L D A Y E G
// letters: coat, coat light, coat dark, coat glint, trim, trim dark, trim light.
struct Palette
{
    std::string_view label;
    std::array<Rgb, 7> team;
    Rgb marker; // In-arena reticles, badges, feet markers and wall bands.
    Rgb hud;    // Slightly lighter scoreboard lettering.
};

inline constexpr std::array<Palette, outfitCount> palettes{{
    {"BLUE",
     {{{57, 132, 207}, {104, 188, 233}, {40, 88, 153}, {158, 218, 238},
       {245, 192, 76}, {179, 102, 52}, {255, 227, 139}}},
     {104, 188, 233}, {122, 205, 241}},
    {"ORANGE",
     {{{226, 111, 55}, {255, 170, 82}, {168, 77, 48}, {255, 203, 120},
       {78, 160, 159}, {42, 90, 109}, {156, 221, 191}}},
     {255, 170, 82}, {255, 182, 108}},
    {"GREEN",
     {{{52, 150, 84}, {112, 204, 120}, {30, 96, 60}, {176, 232, 170},
       {214, 66, 70}, {138, 34, 44}, {250, 156, 146}}},
     {122, 214, 128}, {146, 226, 150}},
    {"RED",
     {{{204, 48, 56}, {244, 102, 98}, {134, 28, 40}, {252, 170, 160},
       {186, 204, 222}, {96, 114, 140}, {230, 238, 246}}},
     {255, 112, 104}, {255, 138, 128}},
    {"PURPLE",
     {{{128, 84, 190}, {178, 138, 234}, {78, 48, 128}, {216, 192, 246},
       {98, 202, 172}, {40, 120, 104}, {172, 240, 214}}},
     {188, 152, 242}, {204, 176, 248}},
    {"PINK",
     {{{222, 98, 186}, {250, 156, 226}, {152, 52, 124}, {255, 206, 240},
       {92, 182, 222}, {40, 104, 150}, {176, 228, 246}}},
     {250, 156, 226}, {255, 180, 236}},
}};

[[nodiscard]] constexpr const Palette &palette(Outfit outfit) noexcept
{
    return palettes[static_cast<std::size_t>(validOutfit(outfit) ? outfit : Outfit::Blue)];
}

// The shipped atlases draw player block 0 in Blue and block 1 in Orange.
[[nodiscard]] constexpr Outfit atlasOutfit(std::size_t block) noexcept
{
    return block == 0 ? Outfit::Blue : Outfit::Orange;
}

// Recolour an RGBA atlas laid out as two vertically stacked player blocks. Only
// exact team-slot colours change; outline, skin, snow and alpha are untouched.
inline void recolor(std::uint8_t *rgba, std::size_t width, std::size_t height, Outfit outfit) noexcept
{
    const std::size_t blockRows = height / 2;
    const auto &target = palette(outfit).team;
    for (std::size_t y = 0; y < blockRows * 2; ++y)
    {
        const auto &source = palette(atlasOutfit(y / blockRows)).team;
        for (std::size_t x = 0; x < width; ++x)
        {
            std::uint8_t *pixel = rgba + (y * width + x) * 4;
            if (pixel[3] == 0)
                continue;
            for (std::size_t slot = 0; slot < source.size(); ++slot)
                if (pixel[0] == source[slot][0] && pixel[1] == source[slot][1] &&
                    pixel[2] == source[slot][2])
                {
                    pixel[0] = target[slot][0];
                    pixel[1] = target[slot][1];
                    pixel[2] = target[slot][2];
                    break;
                }
        }
    }
}
} // namespace snowstorm::playerStyle
