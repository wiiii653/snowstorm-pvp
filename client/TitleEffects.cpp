#include "TitleEffects.hpp"
#include "BitmapFont.hpp"
#include "Lighting.hpp"
#include "SnowDither.hpp"

#include <SFML/Graphics/Vertex.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
using C = sf::Color;

// One draw call per layer, with integral coordinates and no filtered textures.
class Pixels
{
public:
    explicit Pixels(std::size_t capacity)
    {
        vertices_.reserve(capacity * 6);
    }

    void rect(int x, int y, int width, int height, C color)
    {
        const float left = static_cast<float>(x), top = static_cast<float>(y);
        const float right = static_cast<float>(x + width), bottom = static_cast<float>(y + height);
        for (const auto p : std::array<sf::Vector2f, 6>{
                 {{left, top}, {right, top}, {left, bottom},
                  {left, bottom}, {right, top}, {right, bottom}}})
            vertices_.push_back({p, color, {}});
    }

    void draw(sf::RenderTarget& target) const
    {
        target.draw(vertices_.data(), vertices_.size(), sf::PrimitiveType::Triangles);
    }

private:
    std::vector<sf::Vertex> vertices_;
};

C chrome(int y, double seconds)
{
    constexpr std::array<C, 7> colors{{{83, 128, 173}, {144, 213, 226}, {245, 253, 244},
                                     {107, 187, 213}, {61, 110, 178}, {157, 188, 223},
                                     {83, 128, 173}}};
    const float band =
        std::fmod(static_cast<float>(y) + static_cast<float>(seconds * 2), 48.0F) / 8;
    const auto index = static_cast<std::size_t>(band);
    const float blend = band - static_cast<float>(index);
    const auto channel = [&](std::uint8_t a, std::uint8_t b) {
        return static_cast<std::uint8_t>(a + (static_cast<float>(b) - a) * blend);
    };
    const C a = colors[index], b = colors[index + 1];
    return {channel(a.r, b.r), channel(a.g, b.g), channel(a.b, b.b)};
}
} // namespace

namespace snowstorm
{
TitleEffects::TitleEffects()
{
    // Collision uses the same bitmap as the menu font, including each letter's gaps.
    for (int x = 0; x < logoWidth; ++x)
    {
        const int letter = x / (9 * logoScale), pixel = (x / logoScale) % 9;
        if (pixel == 8) continue;
        const auto& glyph = bitmap::plate[static_cast<std::size_t>(logo[letter] - 'A')];
        for (int y = 0; y < 8; ++y)
            if (glyph[static_cast<std::size_t>(y)] & (128U >> pixel))
            {
                columns_[static_cast<std::size_t>(x)].surface = logoTop + y * logoScale;
                break;
            }
    }
    for (std::size_t i = 0; i < flakes_.size(); ++i)
    {
        flakes_[i].layer = static_cast<unsigned>(i % 3);
        respawn(flakes_[i], true);
    }
}

std::uint32_t TitleEffects::random()
{
    seed_ = seed_ * 1664525U + 1013904223U;
    return seed_;
}

void TitleEffects::respawn(Flake& flake, bool initial)
{
    flake.x = static_cast<float>(random() % 6400) / 10;
    flake.y = initial ? static_cast<float>(random() % 3600) / 10
                      : -2 - static_cast<float>(random() % 32);
    flake.speed = 18 + static_cast<float>(flake.layer) * 15 + static_cast<float>(random() % 14);
    flake.phase = static_cast<float>(random() % 628) / 100;
}

void TitleEffects::update(double seconds)
{
    // Fixed cosmetic steps keep deposition independent of render rate. Ignore time
    // spent suspended; callers stop updates while hidden, unfocused or effects-off.
    if (!std::isfinite(seconds) || seconds <= 0) return;
    constexpr double stepSeconds = 1.0 / 60;
    accumulator_ += std::min(seconds, 0.1);
    while (accumulator_ >= stepSeconds)
    {
        step();
        accumulator_ -= stepSeconds;
    }
}

void TitleEffects::step()
{
    ++tick_;
    const float seconds = static_cast<float>(tick_ % 216000) / 60;
    for (auto& column : columns_)
        column.depth = std::max(0.0F, column.depth - 0.012F / 60);
    for (auto& flake : flakes_)
    {
        const float previousY = flake.y;
        flake.y += flake.speed / 60;
        flake.x += (3 + 7 * std::sin(seconds * 0.6F + flake.phase)) / 60;
        if (flake.x < 0) flake.x += 640;
        if (flake.x >= 640) flake.x -= 640;
        const int x = static_cast<int>(flake.x) - logoLeft;
        if (flake.layer != 0 && x >= 0 && x < logoWidth)
        {
            const auto& column = columns_[static_cast<std::size_t>(x)];
            const float top = static_cast<float>(column.surface) - std::floor(column.depth);
            if (column.surface >= 0 && previousY <= top && flake.y >= top)
            {
                // A small soft footprint makes irregular drifts. Caps stay shallow
                // enough that the letter shapes remain legible after a long idle.
                for (int offset = -3; offset <= 3; ++offset)
                {
                    const int neighbor = x + offset;
                    if (neighbor < 0 || neighbor >= logoWidth) continue;
                    auto& snow = columns_[static_cast<std::size_t>(neighbor)];
                    if (snow.surface != column.surface) continue;
                    const float amount = 1.25F - static_cast<float>(std::abs(offset)) * 0.3F;
                    const float limit = 6 + static_cast<float>((neighbor / 5 + neighbor / 17) % 4);
                    snow.depth = std::min(limit, snow.depth + amount);
                }
                respawn(flake, false);
            }
        }
        if (flake.y >= 360) respawn(flake, false);
    }
}

void TitleEffects::drawBackdrop(sf::RenderTarget& target, bool animated) const
{
    const float seconds = animated ? static_cast<float>(tick_ % 216000) / 60 : 0;
    Pixels pixels(2000);
    for (int y = 0; y < 360; y += 4)
        pixels.rect(0, y, 640, 4, C(15 + y / 90, 24 + y / 45, 44 + y / 60));
    // Low-contrast sine ribbons recall copper bars without flashing the menu.
    constexpr std::array<C, 3> ribbons{{{35, 66, 91}, {43, 87, 105}, {54, 103, 116}}};
    for (int band = 0; band < 3; ++band)
        for (int x = 0; x < 640; x += 2)
        {
            const float wave =
                std::sin(static_cast<float>(x) * 0.012F + seconds * 0.25F + band * 0.7F);
            const int y = 39 + band * 10 + static_cast<int>(wave * 14);
            pixels.rect(x, y, 2, 3, ribbons[static_cast<std::size_t>(band)]);
            pixels.rect(x, y + 3, 2, 5, C(25, 48, 70));
        }
    // Dithered aurora curtains and layered winter scenery use the title clock only.
    for (int x=0;x<640;x+=4)
    {
        const float phase=static_cast<float>(x)*0.014F;
        const int crest=92+static_cast<int>(std::sin(phase+seconds*0.16F)*18);
        const int length=22+static_cast<int>((1+std::sin(phase*2.1F-seconds*0.21F))*12);
        for(int y=0;y<length;y+=3)
        {
            const auto alpha=static_cast<std::uint8_t>(85*(1-static_cast<float>(y)/length));
            pixels.rect(x,crest+y,3,2,C(76,190,161,alpha));
            pixels.rect(x,crest+y-10,2,1,C(137,119,202,alpha/2));
        }
    }
    // A restrained halo shares the arena's ordered pixel coverage.
    for (int y=-26;y<=26;++y)
        for (int x=-26;x<=26;++x)
        {
            const int light=26*26-x*x-y*y;
            if (light<=0) continue;
            const int band=(light/10+snowDither(x,y))/16;
            if (band) pixels.rect(580+x,29+y,1,1,C(93,193,245,band*15));
        }
    // Pixel moon, with a shaded crescent edge, stays well clear of the logo.
    for(int row=-10;row<=10;++row)
    {
        const int half=static_cast<int>(std::sqrt(static_cast<float>(100-row*row)));
        pixels.rect(580-half,29+row,half*2+1,1,C(195,218,214));
        if(half>3) pixels.rect(580-half,29+row,3,1,C(123,159,177));
    }
    for(int layer=0;layer<3;++layer)
    {
        const float drift=std::sin(seconds*0.07F)*static_cast<float>(3+layer*5);
        const int baseline=195+layer*60;
        const C body=layer==0 ? C(40,66,88) : layer==1 ? C(55,85,108) : C(79,112,132);
        for(int x=0;x<640;x+=2)
        {
            const float sample=static_cast<float>(x)+drift;
            const int y=baseline+static_cast<int>(std::sin(sample*0.009F+layer)*15+
                                                 std::sin(sample*0.023F)*6);
            pixels.rect(x,y,2,360-y,body);
            pixels.rect(x,y,2,2,layer==2 ? C(164,193,198) : C(91,127,150));
        }
        for(int tree=0;tree<15;++tree)
        {
            const int x=tree*49-20+static_cast<int>(drift);
            const int foot=baseline+12+(tree*13)%19;
            const int height=24+layer*12+(tree*7)%17;
            pixels.rect(x-1,foot-height,3,height,C(23,47,61));
            for(int tier=0;tier<4;++tier)
            {
                const int tip=foot-height+tier*height/5;
                for(int row=0;row<height/3;++row)
                {
                    const int half=2+row/2+tier;
                    pixels.rect(x-half,tip+row,2*half+1,1,C(24+layer*4,57+layer*5,70+layer*7));
                    if(row<3) pixels.rect(x-half,tip+row,half+2,1,C(116,154,170));
                }
            }
        }
    }
    // Copper footrail frames the menu without moving its contents.
    for(int row=0;row<5;++row)
        pixels.rect(0,355+row,640,1,C(91+row*22,64+row*14,62+row*10));
    if (animated)
    {
        for (const auto& flake : flakes_)
            if (flake.layer == 0)
                pixels.rect(static_cast<int>(flake.x), static_cast<int>(flake.y), 1, 1,
                            C(82, 121, 145));
    }
    else
    {
        for (int i = 0; i < 75; ++i)
            pixels.rect((i * 83 + 13) % 640, (i * 43 + 7) % 360, 1, 1, C(82, 121, 145));
    }
    pixels.draw(target);
    if (!bank_) bank_.emplace(Lighting::titleBank());
    sf::Sprite bank(*bank_);
    bank.setPosition({0,307});
    target.draw(bank);
}

void TitleEffects::drawLogo(sf::RenderTarget& target, bool animated) const
{
    Pixels pixels(5000);
    const double seconds = animated ? static_cast<double>(tick_ % 216000) / 60 : 0;
    const int sweep=animated ? static_cast<int>(tick_%300)*3-75 : -100;
    for (std::size_t letter=0;letter<logo.size();++letter)
    {
        const auto& glyph=bitmap::plate[logo[letter]-'A'];
        const auto ink=[&](int x,int y) {
            return x>=0 && x<8 && y>=0 && y<8 && (glyph[y] & (128U>>x));
        };
        const int base=logoLeft+static_cast<int>(letter)*9*logoScale;
        for (int pass=0;pass<2;++pass)
            for (int y=0;y<8;++y)
                for (int x=0;x<8;++x)
                {
                    if (!ink(x,y)) continue;
                    const int left=base+x*logoScale, top=logoTop+y*logoScale;
                    if (!pass)
                    {
                        pixels.rect(left-2,top-2,9,14,C(7,14,48));
                        pixels.rect(left-1,top-1,7,10,C(40,77,145));
                        continue;
                    }
                    for (int n=0;n<logoScale;++n)
                    {
                        const int row=y*logoScale+n;
                        const int distance=std::abs(left-logoLeft+row/2-sweep);
                        const auto color=distance<6 ? C(247,255,255) :
                            distance<14 ? C(158,225,255) : chrome(row,seconds);
                        pixels.rect(left,top+n,logoScale,1,color);
                    }
                    if (!ink(x-1,y)) pixels.rect(left,top,1,5,C(196,252,255));
                    if (!ink(x+1,y)) pixels.rect(left+4,top,1,5,C(48,102,171));
                    if (!ink(x,y+1)) pixels.rect(left,top+4,5,1,C(66,130,206));
                    if (!ink(x,y-1))
                    {
                        pixels.rect(left,top-1,5,2,C(253,255,252));
                        if (y==0) pixels.rect(left+1,top-2,3,2,C(245,254,255));
                    }
                }
    }
    if (animated)
        for (int x = 0; x < logoWidth; ++x)
        {
            const auto& column = columns_[static_cast<std::size_t>(x)];
            const int depth = static_cast<int>(column.depth);
            if (column.surface < 0 || depth == 0) continue;
            const int top = column.surface - depth;
            pixels.rect(logoLeft + x, top + 2, 1, depth + 2, C(115, 169, 192));
            pixels.rect(logoLeft + x, top, 1, depth + 1, C(218, 239, 236));
            pixels.rect(logoLeft + x, top, 1, 1, C(245, 253, 244));
        }
    for (int i=0;i<4;++i)
    {
        const int phase=animated ? static_cast<int>((tick_+i*37)%140) : 0;
        if (phase>=24) continue;
        const int radius=1+(12-std::abs(phase-12))/2;
        const int x=logoLeft+9+i*124, y=logoTop+(i%2 ? 39 : -2);
        pixels.rect(x-radius,y,2*radius+1,1,C(255,195,55));
        pixels.rect(x,y-radius,1,2*radius+1,C(255,220,85));
        pixels.rect(x-1,y-1,3,3,C(255,255,220));
    }
    pixels.draw(target);
}

void TitleEffects::drawSnow(sf::RenderTarget& target) const
{
    Pixels pixels(flakes_.size() * 3);
    for (const auto& flake : flakes_)
    {
        if (flake.layer == 0) continue;
        const int x = static_cast<int>(flake.x), y = static_cast<int>(flake.y);
        // Keep the selection, instructions and device labels free of foreground snow.
        if (y >= 82 && x >= 55 && x <= 583) continue;
        const bool near = flake.layer == 2;
        pixels.rect(x, y, near ? 2 : 1, near ? 2 : 1,
                    near ? C(231, 246, 242) : C(142, 187, 208));
        if (near && flake.speed > 54)
            pixels.rect(x, y - 1, 1, 1, C(104, 153, 183));
    }
    pixels.draw(target);
}
} // namespace snowstorm
