#pragma once

#include "ArenaPixels.hpp"
#include <array>

namespace snowstorm
{
// tools/arena_sprite_art.py stores one projected cover per row. Snap to the
// actual projected bounds because the camera rounds fractional cell sizes.
inline bool drawThemedCover(sf::RenderTarget& target,ArenaPixels& batch,const sf::Texture& sheet,
                            int style,sf::Vector2f a,sf::Vector2f b)
{
    if (style<6) return false;
    struct Tile { int style, width, depth; };
    constexpr std::array<Tile,8> tiles{{
        {6,80,30},{6,53,30},{6,80,20}, // cottages
        {7,107,10},{7,27,41},          // docks (leave the ice islands unchanged)
        {8,53,20},{8,107,10},{8,27,41} // crates and belts
    }};
    for (int row=0; row<static_cast<int>(tiles.size()); ++row)
    {
        const auto tile=tiles[row];
        if (style!=tile.style || std::abs(b.x-a.x-tile.width)>1 || std::abs(b.y-a.y-tile.depth)>1) continue;
        batch.flush(target);
        sf::Sprite sprite(sheet,{{0,row*54},{tile.width,tile.depth+12}});
        sprite.setPosition({a.x,a.y-12});
        sprite.setScale({(b.x-a.x)/tile.width,(b.y-a.y+12)/(tile.depth+12)});
        target.draw(sprite);
        return true;
    }
    return false;
}
}
