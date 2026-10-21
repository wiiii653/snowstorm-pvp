#include "WeatherRenderer.hpp"
#include "InputProjection.hpp"

#include <SFML/Graphics/Vertex.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
using C = sf::Color;
using V = sf::Vector2f;

// Clip every particle to the arena and batch native-pixel geometry per depth layer.
class WeatherPixels
{
  public:
    WeatherPixels()
    {
        vertices_.reserve(18000);
    }
    void rect(float x, float y, float width, float height, C color)
    {
        const float left = std::max(0.0F, std::round(x));
        const float top = std::max(snowstorm::camera::boardTop, std::round(y));
        const float right = std::min(640.0F, std::round(x + width));
        const float bottom = std::min(snowstorm::camera::boardTop + snowstorm::camera::boardHeight,
                                      std::round(y + height));
        if (left >= right || top >= bottom)
            return;
        for (const auto p : std::array<V, 6>{{{left, top},
                                              {right, top},
                                              {left, bottom},
                                              {left, bottom},
                                              {right, top},
                                              {right, bottom}}})
            vertices_.push_back({p, color, {}});
    }
    void line(V a, V b, C color)
    {
        const float steps = std::max(std::abs(b.x - a.x), std::abs(b.y - a.y));
        for (int n = 0; n <= static_cast<int>(std::ceil(steps)); ++n)
        {
            const float t = steps > 0 ? std::min(1.0F, static_cast<float>(n) / steps) : 0;
            rect(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, 1, 1, color);
        }
    }
    void ellipse(float x, float y, float width, float height, C color)
    {
        const int rows = std::max(2, static_cast<int>(std::round(height)));
        for (int row = 0; row < rows; ++row)
        {
            const float t = (static_cast<float>(row) + .5F) / rows * 2 - 1;
            const float span = std::round(width * .5F * std::sqrt(1 - t * t));
            rect(x + width * .5F - span, y + row, span * 2, 1, color);
        }
    }
    void draw(sf::RenderTarget &target) const
    {
        target.draw(vertices_.data(), vertices_.size(), sf::PrimitiveType::Triangles);
    }

  private:
    std::vector<sf::Vertex> vertices_;
};

float wrap(float value, float span)
{
    return value - std::floor(value / span) * span;
}
std::uint32_t hash(std::uint32_t value)
{
    value ^= value >> 16;
    value *= 0x7FEB352DU;
    value ^= value >> 15;
    value *= 0x846CA68BU;
    return value ^ (value >> 16);
}

// Drops finish on solid roofs/canopies instead of streaking through them to the floor.
float landingHeight(const snowstorm::World &world, V ground)
{
    const float x = ground.x / snowstorm::camera::xPixelsPerUnit;
    const float y = (ground.y - snowstorm::camera::groundTop) / snowstorm::camera::yPixelsPerUnit;
    float height = 0;
    for (const auto &cover : world.arena().obstacles)
        if (x >= cover.minimum.x && x <= cover.maximum.x && y >= cover.minimum.y &&
            y <= cover.maximum.y)
            height = std::max(height, 12.0F);
    for (const auto &prop : world.obstacles())
    {
        const float dx = x - prop.center.x, dy = y - prop.center.y;
        if (dx * dx + dy * dy > snowstorm::holidayPropRadius * snowstorm::holidayPropRadius)
            continue;
        const float side = std::abs(dx * snowstorm::camera::xPixelsPerUnit);
        const float roof = prop.kind == snowstorm::ObstacleKind::Snowman
                               ? (side < 6 ? 43 : 34 - side * .6F)
                               : 41 - side * 1.3F;
        height = std::max(height, roof);
    }
    for (const auto &wall : world.walls())
        if (std::abs(x - wall.center.x) <= .5F && std::abs(y - wall.center.y) <= .5F)
            height = std::max(height, 12.0F * wall.meltRemaining / snowstorm::wallMeltCapacity);
    return height;
}
} // namespace

namespace snowstorm
{
void drawWeatherGround(sf::RenderTarget &target, const World &world, const WeatherFeedback &weather,
                       bool effects)
{
    WeatherPixels pixels;
    const float wet = weather.wetness(), snow = weather.groundSnow();
    const float tick = static_cast<float>(world.tick() % 36000);
    pixels.rect(0, camera::boardTop, 640, camera::boardHeight,
                C(78, 129, 159, static_cast<std::uint8_t>(wet * 42)));
    pixels.rect(0, camera::boardTop, 640, camera::boardHeight,
                C(245, 253, 244, static_cast<std::uint8_t>(snow * 32)));
    // Persistent shallow wet patches dry gradually after the rain has stopped.
    for (unsigned i = 0; i < 36; ++i)
    {
        const float x = 8 + static_cast<float>(hash(i * 7 + 4) % 610);
        const float y = camera::boardTop + 8 + static_cast<float>(hash(i * 7 + 5) % 256);
        const float width = 6 + wet * static_cast<float>(8 + i % 13);
        if (wet > .08F)
        {
            pixels.ellipse(x, y, width, 2 + wet * 3,
                           C(120, 176, 197, static_cast<std::uint8_t>(wet * 100)));
            pixels.rect(x + 3, y, width - 6, 1,
                        C(217, 239, 238, static_cast<std::uint8_t>(wet * 140)));
            if (effects && weather.precipitation(WeatherKind::Rain) > .1F)
            {
                const float ripple = wrap(tick + i * 11, 33) / 33;
                const auto alpha = static_cast<std::uint8_t>((1 - ripple) * wet * 130);
                pixels.rect(x + width / 2 - ripple * 9, y - ripple * 2, 18 * ripple + 1, 1,
                            C(224, 245, 245, alpha));
                pixels.rect(x + width / 2 - ripple * 9, y + 2 + ripple * 2, 18 * ripple + 1, 1,
                            C(196, 225, 235, alpha));
            }
        }
        if (snow > .05F)
        {
            const float bank = std::round(snow * (2 + i % 3));
            pixels.ellipse(x - 2, y, 12 + snow * 16, bank + 1, C(204, 226, 232));
            pixels.ellipse(x, y - 1, 9 + snow * 15, bank + 1, C(237, 248, 241));
        }
    }
    pixels.draw(target);
}

void drawPrecipitation(sf::RenderTarget &target, const World &world, const WeatherFeedback &weather,
                       bool foreground, bool effects)
{
    if (!effects)
        return;
    WeatherPixels pixels;
    const auto tick = world.tick();
    const auto wind = weather.windTravel();
    const float blizzard = weather.precipitation(WeatherKind::Blizzard);
    if (!foreground && blizzard > 0)
        pixels.rect(0, camera::boardTop, 640, camera::boardHeight,
                    C(55, 92, 132, static_cast<std::uint8_t>(blizzard * 34)));
    for (const auto kind : {WeatherKind::Rain, WeatherKind::Snow, WeatherKind::Blizzard})
    {
        const float intensity = weather.precipitation(kind);
        if (intensity <= 0)
            continue;
        const bool rain = kind == WeatherKind::Rain, storm = kind == WeatherKind::Blizzard;
        const unsigned count = rain ? 180 : storm ? 240 : 150;
        for (unsigned i = 0; i < count; ++i)
        {
            const unsigned layer = i % 3;
            if ((layer == 2) != foreground)
                continue;
            const Tick period = rain ? 18 + i % 13 : storm ? 70 + i % 51 : 130 + i % 91;
            const Tick age = tick + hash(i + 17) % period;
            const auto seed = hash(i * 31 + static_cast<unsigned>(age / period) * 2377 +
                                   world.rules().weatherSeed * 13);
            const float phase = static_cast<float>(age % period) / static_cast<float>(period);
            const float fall = std::min(1.0F, phase / .84F);
            V ground{static_cast<float>(seed % 640),
                     camera::boardTop + static_cast<float>(hash(seed) % 280)};
            if (storm)
            {
                ground.x = wrap(ground.x + wind.x * camera::xPixelsPerUnit * .8F, 640);
                ground.y =
                    camera::boardTop +
                    wrap(ground.y - camera::boardTop + wind.y * camera::yPixelsPerUnit * .8F, 280);
            }
            const float roof = landingHeight(world, ground);
            const V landing{ground.x, ground.y - roof};
            const float height = 50 + static_cast<float>(i % 43);
            V p{landing.x, landing.y - height * (1 - fall)};
            const auto alpha = static_cast<std::uint8_t>(intensity * (layer == 0   ? 95
                                                                      : layer == 1 ? 160
                                                                                   : 225));
            if (rain && phase <= .84F)
            {
                p.x += 8 * (1 - fall);
                const float length = 4 + static_cast<float>(layer) * 3;
                pixels.line(p, p + V{length * .1F, -length}, C(118, 177, 211, alpha));
                if (layer == 2)
                    pixels.rect(p.x, p.y, 1, 2, C(210, 236, 241, alpha));
            }
            else if (!rain && phase <= .84F)
            {
                p.x += std::sin(fall * 4 + static_cast<float>(i)) * 5 * (1 - fall);
                if (storm)
                {
                    const auto push = world.weather().wind;
                    const V tail{push.x * 1.7F, push.y * .8F + 2};
                    pixels.line(p + V{0, 1}, p - tail + V{0, 1}, C(99, 149, 180, alpha));
                    pixels.line(p, p - tail, C(221, 238, 242, alpha));
                }
                const float size = layer == 2 && i % 4 == 0 ? 3.0F : layer == 0 ? 1.0F : 2.0F;
                pixels.rect(p.x, p.y + 1, size + 1, size > 1 ? 2 : 1, C(102, 151, 182, alpha));
                pixels.rect(p.x, p.y, size, size > 1 ? 2 : 1, C(240, 250, 244, alpha));
                if (!storm && layer == 2 && i % 11 == 0)
                    pixels.rect(p.x - 1, p.y + 1, 4, 1, C(245, 253, 244, alpha));
            }
            // Contact sparks are tied to each particle's landing phase, including roofs.
            if (phase > .84F)
            {
                const float splash = (phase - .84F) / .16F;
                const auto fade = static_cast<std::uint8_t>((1 - splash) * alpha);
                if (rain)
                {
                    pixels.line(landing + V{-1 - splash * 3, -splash * 2},
                                landing + V{-splash * 5, 0}, C(213, 238, 242, fade));
                    pixels.line(landing + V{1 + splash * 3, -splash * 2},
                                landing + V{splash * 5, 0}, C(213, 238, 242, fade));
                }
                else
                    pixels.rect(landing.x - 2, landing.y, 4, 1, C(245, 253, 244, fade));
            }
        }
    }
    if (foreground && blizzard > 0)
    {
        const auto push = world.weather().wind;
        const V direction{push.x / blizzardAcceleration, push.y / blizzardAcceleration};
        const float time = static_cast<float>(tick % 36000);
        for (unsigned i = 0; i < 6; ++i)
        {
            const V start{wrap(i * 107 + wind.x * 19, 640),
                          camera::boardTop + wrap(i * 47 + wind.y * 9, 280)};
            for (int part = 0; part < 6; ++part)
            {
                const float distance = static_cast<float>(part * 9);
                const V wave{0, std::sin(time * .035F + i + part * .4F) * 2};
                const V a = start - direction * distance + wave;
                const V b = a - direction * 6.0F;
                pixels.line(a + V{0, 1}, b + V{0, 1},
                            C(113, 160, 187, static_cast<std::uint8_t>(blizzard * 105)));
                pixels.line(a, b, C(230, 244, 244, static_cast<std::uint8_t>(blizzard * 150)));
            }
        }
    }
    pixels.draw(target);
}
} // namespace snowstorm
