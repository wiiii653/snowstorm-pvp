#include "ArcadeEffects.hpp"
#include "InputProjection.hpp"
#include <SFML/Graphics/VertexArray.hpp>
#include <algorithm>
#include <cmath>

namespace
{
using V = sf::Vector2f;
using C = sf::Color;
constexpr C ice{126, 202, 237};
constexpr C cream{255, 249, 219};
constexpr C ink{33, 57, 82};
constexpr float tau = 6.2831853F;
V project(snowstorm::Vector2 p, float height = 0)
{
    return {snowstorm::camera::boardLeft + p.x * snowstorm::camera::xPixelsPerUnit,
            snowstorm::camera::groundTop + p.y * snowstorm::camera::yPixelsPerUnit - height};
}
// Clip every cosmetic quad to the snowfield; edge impacts never spill into UI.
struct Pixels
{
    sf::VertexArray vertices{sf::PrimitiveType::Triangles};
    void box(V p, V size, C color)
    {
        const float x = std::max(snowstorm::camera::boardLeft, std::round(p.x));
        const float y = std::max(snowstorm::camera::boardTop, std::round(p.y));
        const float right = std::min(snowstorm::camera::boardLeft + snowstorm::camera::boardWidth,
                                     std::round(p.x) + size.x);
        const float bottom = std::min(snowstorm::camera::boardTop + snowstorm::camera::boardHeight,
                                      std::round(p.y) + size.y);
        if (right <= x || bottom <= y) return;
        for (const V point : {V{x,y}, V{right,y}, V{right,bottom}, V{x,y}, V{right,bottom}, V{x,bottom}})
            vertices.append(sf::Vertex{point, color, {}});
    }
    void crystal(V p, int radius, C color)
    {
        const float r = static_cast<float>(radius);
        box(p - V{r,0}, {2*r+1,1}, color);
        box(p - V{0,r}, {1,2*r+1}, color);
        box(p, {1,1}, cream);
    }
    void ring(V p, float radius, C color)
    {
        for (int n=0; n<32; ++n)
        {
            const float angle = tau * static_cast<float>(n) / 32;
            box(p + V{std::cos(angle)*radius, std::sin(angle)*radius*0.38F}, {2,1}, color);
        }
    }
};
C faded(C color, float opacity)
{
    color.a = static_cast<std::uint8_t>(255 * std::clamp(opacity, 0.0F, 1.0F));
    return color;
}
}

namespace snowstorm
{
void drawArcadeEffects(sf::RenderTarget& target, const World& world,
                       const std::vector<SnowBurst>& bursts, bool animated, const std::array<sf::Color,maxPlayers>& colors)
{
    Pixels pixels;
    if (animated)
        for (const auto& burst : bursts)
        {
            if (world.tick() < burst.born || world.tick()-burst.born >= 24) continue;
            const float age = static_cast<float>(world.tick()-burst.born);
            const float life = 1-age/24;
            const auto cue = burst.event.cue;
            const bool ko = cue == ArcadeCue::Knockout;
            const bool glass = cue == ArcadeCue::Shatter;
            const bool arrival = cue == ArcadeCue::Respawn;
            const bool building = cue == ArcadeCue::Build;
            const bool slide = cue == ArcadeCue::Slide;
            const C accent = burst.event.player<colors.size() ? colors[burst.event.player] : ice;
            const V ground = project(burst.event.position);
            const V center = ground - V{0,8};
            // A low, expanding snow-pressure ring grounds every accepted action.
            const float radius = arrival ? 34-age : 5+age*(ko ? 2.1F : 1.2F);
            pixels.ring(ground, radius, faded(arrival ? accent : ice, life*0.65F));
            if (ko || building) pixels.ring(ground, radius*0.72F, faded(cream,life*0.7F));
            const int count = ko ? 28 : glass ? 20 : slide ? 8 : 14;
            for (int n=0; n<count; ++n)
            {
                const float angle = tau*static_cast<float>(n)/static_cast<float>(count)+0.37F;
                const float speed = (ko ? 1.6F : 0.7F)+static_cast<float>(n%5)*0.23F;
                const float distance = (age+2)*speed;
                V offset{std::cos(angle)*distance,
                         std::sin(angle)*distance*0.45F-age*1.5F+age*age*0.055F};
                if (arrival) offset.y = -age*(0.6F+static_cast<float>(n%3)*0.3F);
                if (building) offset.x *= 0.65F;
                C color = n%3 == 0 ? accent : cream;
                if (glass) color = n%3 == 0 ? C(255,119,150) : n%3 == 1 ? C(255,218,115) : ice;
                const V p = center+offset;
                pixels.box(p+V{1,2}, {3,2}, faded(ink,life*0.35F));
                if ((ko || arrival || glass) && n%3 == 0)
                    pixels.crystal(p, age<12 ? 2 : 1, faded(color,life));
                else
                {
                    pixels.box(p, {age<10 ? 3.0F : 2.0F,2}, faded(ice,life));
                    pixels.box(p, {2,1}, faded(color,life));
                }
            }
            // Short radial ice splinters give hits an unmistakable initial silhouette.
            if ((ko || cue == ArcadeCue::Hit) && age<9)
                for (int ray=0; ray<8; ++ray)
                {
                    const float angle = tau*static_cast<float>(ray)/8;
                    for (int step=0; step<4; ++step)
                    {
                        const float radius = 5+age*1.5F+static_cast<float>(step)*2;
                        pixels.box(center+V{std::cos(angle)*radius,std::sin(angle)*radius},
                                   {2,2}, faded(step<2 ? accent : cream,(1-age/9)*0.8F));
                    }
                }
        }
    for (const auto& ball : world.snowballs())
    {
        const V p = project(ball.position,8);
        const C accent = ball.owner<colors.size() ? colors[ball.owner] : C(192,204,221);
        if (animated)
            for (int segment=6; segment>0; --segment)
            {
                const float lag = 0.018F*static_cast<float>(segment);
                const V tail = project({ball.position.x-ball.velocity.x*lag,
                                        ball.position.y-ball.velocity.y*lag},8);
                pixels.box(tail-V{1,1}, {3,2}, faded(accent,1-static_cast<float>(segment)/8));
                if (segment%2 == 0) pixels.box(tail+V{0,2}, {1,1}, faded(cream,0.45F));
            }
        const V ground = project(ball.position);
        pixels.box(ground-V{3,0},{7,2},C(44,72,96,65));
        if (ball.power==snowstorm::PowerUp::GiantSnowball)
        {
            pixels.box(p-V{5,7},{11,15},ink);
            pixels.box(p-V{7,5},{15,11},ink);
            pixels.box(p-V{5,5},{11,11},accent);
            pixels.box(p-V{4,5},{8,7},cream);
            pixels.box(p-V{3,4},{4,2},C::White);
            continue;
        }
        pixels.box(p-V{2,3},{5,7},ink);
        pixels.box(p-V{3,2},{7,5},ink);
        pixels.box(p-V{2,2},{5,5},accent);
        pixels.box(p-V{2,2},{4,3},cream);
        pixels.box(p-V{1,2},{2,1},C::White);
    }
    target.draw(pixels.vertices);
}
}
