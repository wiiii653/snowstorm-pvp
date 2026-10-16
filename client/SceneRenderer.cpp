#include "SceneRenderer.hpp"
#include "InputProjection.hpp"
#include "Controllers.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>
#include <string>
#include <vector>

namespace
{
using V = sf::Vector2f;
using C = sf::Color;
constexpr C ink{28, 43, 65};
constexpr C snow{222, 240, 235};
constexpr C white{245, 253, 244};
constexpr C blue{104, 188, 233};
constexpr C orange{255, 170, 82};

V project(float x, float y, float height = 0)
{
    return {std::round(24 + x * snowstorm::camera::xPixelsPerUnit), std::round(56 + y * snowstorm::camera::yPixelsPerUnit - height)};
}
void rect(sf::RenderTarget& target, V pos, V size, C color)
{
    sf::RectangleShape shape(size);
    shape.setPosition({std::round(pos.x), std::round(pos.y)});
    shape.setFillColor(color);
    target.draw(shape);
}
// Original pixel terrain. Tile variation depends only on board coordinates.
void snowTile(sf::RenderTarget& target, int x, int y)
{
    const auto a=project(static_cast<float>(x),static_cast<float>(y));
    const auto b=project(static_cast<float>(x+1),static_cast<float>(y+1));
    const auto size=b-a;
    auto seed=static_cast<std::uint32_t>(x+1)*73856093U ^
              static_cast<std::uint32_t>(y+1)*19349663U;
    seed^=seed>>13;
    constexpr std::array<C,4> packed{{C(216,234,235),C(222,239,238),
                                     C(212,231,234),C(218,236,236)}};
    const auto fill=packed[seed%packed.size()];
    rect(target,a,size,fill);
    // Broken bevels hint at individual snow tiles without a heavy grid.
    if (seed%3!=0)
        rect(target,a+V{2,0},{size.x-5,1},C(226,239,239));
    if (seed%4==0)
        rect(target,a+V{0,2},{1,size.y-4},C(228,241,240));
    rect(target,{a.x+3,b.y-1},{size.x-7,1},C(209,229,232));
    const float drift=static_cast<float>(3+(seed>>4)%8);
    if (seed%11<2)
    {
        // Exposed ice under a stepped snow lip, with pale reflected streaks.
        rect(target,a+V{drift,3},{11,4},C(200,225,232));
        rect(target,a+V{drift+2,2},{7,6},C(200,225,232));
        rect(target,a+V{drift+1,3},{8,1},C(222,241,243));
        rect(target,a+V{drift+5,5},{5,1},C(210,234,240));
        rect(target,a+V{drift-1,2},{5,1},white);
        rect(target,a+V{drift+2,1},{6,1},snow);
        if (seed%3==0)
        {
            rect(target,a+V{drift+3,5},{3,1},C(185,213,225));
            rect(target,a+V{drift+5,6},{2,1},C(185,213,225));
        }
    }
    else if (seed%3==0)
    {
        // Short wind-carved ridges and their cool shadow pixels.
        rect(target,a+V{drift,4},{7,1},C(237,248,244));
        rect(target,a+V{drift+4,3},{5,1},C(237,248,244));
        rect(target,a+V{drift+1,5},{4,1},C(201,224,229));
        if (seed%4==0)
        {
            rect(target,a+V{18,7},{3,1},C(198,222,228));
            rect(target,a+V{20,6},{1,1},C(232,245,242));
        }
    }
}
// Original 5x7 bitmap alphabet. Each row is a five-bit mask; no font smoothing.
constexpr std::array<std::array<unsigned, 7>, 36> glyphs{{
    {{14,17,17,31,17,17,17}}, {{30,17,17,30,17,17,30}}, {{14,17,16,16,16,17,14}},
    {{30,17,17,17,17,17,30}}, {{31,16,16,30,16,16,31}}, {{31,16,16,30,16,16,16}},
    {{14,17,16,23,17,17,15}}, {{17,17,17,31,17,17,17}}, {{14,4,4,4,4,4,14}},
    {{7,2,2,2,18,18,12}}, {{17,18,20,24,20,18,17}}, {{16,16,16,16,16,16,31}},
    {{17,27,21,21,17,17,17}}, {{17,25,21,19,17,17,17}}, {{14,17,17,17,17,17,14}},
    {{30,17,17,30,16,16,16}}, {{14,17,17,17,21,18,13}}, {{30,17,17,30,20,18,17}},
    {{15,16,16,14,1,1,30}}, {{31,4,4,4,4,4,4}}, {{17,17,17,17,17,17,14}},
    {{17,17,17,17,17,10,4}}, {{17,17,17,21,21,21,10}}, {{17,17,10,4,10,17,17}},
    {{17,17,10,4,4,4,4}}, {{31,1,2,4,8,16,31}},
    {{14,17,19,21,25,17,14}}, {{4,12,4,4,4,4,14}}, {{14,17,1,2,4,8,31}},
    {{30,1,1,14,1,1,30}}, {{2,6,10,18,31,2,2}}, {{31,16,16,30,1,1,30}},
    {{14,16,16,30,17,17,14}}, {{31,1,2,4,8,8,8}}, {{14,17,17,14,17,17,14}},
    {{14,17,17,15,1,1,14}}
}};
void text(sf::RenderTarget& target, std::string_view value, V position, C color, int scale = 1)
{
    for (const char c : value)
    {
        const int index = c >= 'A' && c <= 'Z' ? c - 'A' :
                          c >= '0' && c <= '9' ? 26 + c - '0' : -1;
        if (index >= 0)
        {
            for (int y = 0; y < 7; ++y)
                for (int x = 0; x < 5; ++x)
                    if (glyphs[static_cast<std::size_t>(index)][static_cast<std::size_t>(y)] & (16U >> x))
                        rect(target, position + V{static_cast<float>(x * scale), static_cast<float>(y * scale)},
                             {static_cast<float>(scale), static_cast<float>(scale)}, color);
        }
        else if (c == '.')
        {
            rect(target,position+V{2.0F*scale,6.0F*scale},
                 {static_cast<float>(scale),static_cast<float>(scale)},color);
        }
        else if (c == '+')
        {
            rect(target,position+V{0,3.0F*scale},{5.0F*scale,static_cast<float>(scale)},color);
            rect(target,position+V{2.0F*scale,1.0F*scale},{static_cast<float>(scale),5.0F*scale},color);
        }
        else if (c == '-' || c == '/')
        {
            if (c == '-') rect(target, position + V{0, 3.0F * scale}, {5.0F * scale, static_cast<float>(scale)}, color);
            else for (int i = 0; i < 5; ++i)
                rect(target, position + V{static_cast<float>((4-i)*scale), static_cast<float>((i+1)*scale)},
                     {static_cast<float>(scale), static_cast<float>(scale)}, color);
        }
        position.x += static_cast<float>(6 * scale);
    }
}
void panel(sf::RenderTarget& target, V position, V size)
{
    rect(target, position + V{2, 2}, size, C(13, 29, 44));
    rect(target, position, size, C(70, 99, 117));
    rect(target, position + V{1, 1}, size - V{2, 2}, C(33, 56, 76));
    rect(target, position + V{2, 2}, {size.x - 4, 1}, C(99, 140, 153));
}
void shadow(sf::RenderTarget& target, V p, float width)
{
    rect(target, p + V{-width / 2, -2}, {width, 4}, C(153, 183, 185));
    rect(target, p + V{-width / 2 + 2, 2}, {width - 4, 1}, C(153, 183, 185));
}
void crate(sf::RenderTarget& target, V p)
{
    rect(target, p - V{8, 13}, {16, 15}, ink);
    rect(target, p - V{7, 10}, {14, 11}, C(143, 99, 70));
    for (int i = 0; i < 3; ++i)
        rect(target, p + V{-5 + static_cast<float>(i * 5), -10}, {2, 10}, C(198, 147, 91));
    rect(target, p - V{7, 11}, {14, 3}, C(198, 147, 91));
    rect(target, p - V{8, 14}, {16, 3}, white);
    rect(target, p - V{5, 11}, {4, 2}, snow);
}
void lamp(sf::RenderTarget& target, V p)
{
    rect(target, p - V{2, 20}, {3, 21}, ink);
    rect(target, p - V{4, 1}, {7, 2}, C(72, 100, 114));
    rect(target, p - V{5, 28}, {9, 10}, ink);
    rect(target, p - V{4, 27}, {7, 7}, C(246, 185, 82));
    rect(target, p - V{2, 26}, {3, 5}, C(255, 235, 166));
    rect(target, p - V{6, 29}, {11, 2}, white);
}
float wallRemaining(const snowstorm::SnowWall& wall, snowstorm::Tick tick)
{
    return tick>=wall.expiresAt ? 0.0F : std::min(1.0F,
        static_cast<float>(wall.expiresAt-tick)/snowstorm::World::wallLifetime);
}
void meltwater(sf::RenderTarget& target, snowstorm::Vector2 center, float amount,
               snowstorm::Tick tick, bool effects)
{
    if (amount<=0) return;
    const auto p=project(center.x,center.y+0.25F);
    const float width=std::floor(32*amount);
    if (width<4) return;
    const float depth=std::max(2.0F,std::floor(10*amount));
    // Stepped edges and pale reflections keep the pool distinct from packed snow.
    rect(target,p+V{-width/2,-depth/2},{width,depth},C(126,181,202));
    rect(target,p+V{-width/2+3,-depth/2-1},{std::max(1.0F,width-6),depth+2},C(151,203,218));
    rect(target,p+V{-width/2+4,-depth/2},{std::max(1.0F,width-8),1},C(210,239,241));
    const float ripple=effects ? static_cast<float>((tick/8)%3) : 1.0F;
    rect(target,p+V{-width/4,-1+ripple},{std::max(1.0F,width/3),1},C(225,247,245));
    rect(target,p+V{width/4-2,depth/2},{3,1},C(109,164,190));
}
void wall(sf::RenderTarget& target, const snowstorm::SnowWall& w, snowstorm::Tick tick, bool effects)
{
    const auto a = project(w.center.x-0.5F,w.center.y-0.5F);
    const auto b = project(w.center.x+0.5F,w.center.y+0.5F);
    const float width=b.x-a.x;
    const auto owner=w.owner==0 ? blue : orange;
    const C ice{146,190,207}, shade{98,146,172}, seam{116,166,187};
    const float fraction=wallRemaining(w,tick);
    const float height=0.12F+0.88F*fraction;
    const auto snowRect=[&](V position,V size,C color) {
        position.y=b.y+(position.y-b.y)*height;
        size.y=std::max(1.0F,std::round(size.y*height));
        rect(target,position,size,color);
    };
    // Three staggered courses of packed snow, with a rounded snow cap.
    snowRect({a.x-2,b.y},{width+4,3},C(153,183,185));
    snowRect({a.x-1,a.y-9},{width+2,b.y-a.y+10},ink);
    snowRect({a.x,a.y-10},{width,2},ink);
    snowRect({a.x,a.y-8},{width,b.y-a.y+8},ice);
    snowRect({a.x+2,a.y-9},{width-4,4},white);
    snowRect({a.x,a.y-7},{width,3},snow);
    snowRect({a.x+1,a.y-4},{width-3,4},C(198,226,230));
    snowRect({a.x+1,a.y+1},{width-3,4},C(175,212,222));
    snowRect({a.x+1,a.y+6},{width-3,4},ice);
    snowRect({b.x-3,a.y-4},{3,b.y-a.y+4},shade);
    for (int row=0;row<2;++row)
    {
        const float y=a.y+static_cast<float>(row*5);
        snowRect({a.x+1,y},{width-4,1},seam);
        const float joint=a.x+(row==0 ? 8.0F : 16.0F);
        snowRect({joint,y-4},{1,4},seam);
        snowRect({joint+1,y-4},{1,3},white);
    }
    // Uneven cap and hanging snow lip vary slightly between placed walls.
    const float drift=a.x+3+static_cast<float>(w.id%3)*4;
    snowRect({drift,a.y-11},{7,2},white);
    snowRect({drift+1,a.y-5},{3,3},white);
    snowRect({a.x+1,b.y-2},{width-2,2},shade);
    // Small owner pennant remains visible on all damage states.
    snowRect({a.x+3,a.y-3},{5,7},ink);
    snowRect({a.x+4,a.y-3},{3,5},owner);
    snowRect({a.x+4,a.y-3},{2,1},white);
    if (w.health<=2)
    {
        for (const auto offset:std::array<V,5>{{{15,-8},{14,-6},{15,-4},{16,-2},{15,0}}})
            snowRect(a+offset,{2,3},shade);
        snowRect({a.x+17,a.y-6},{3,1},white);
    }
    if (w.health==1)
    {
        snowRect({b.x-8,a.y-10},{6,4},ink);
        snowRect({b.x-7,a.y-6},{5,2},shade);
        snowRect({a.x+11,a.y+2},{3,2},shade);
        snowRect({a.x+10,a.y+4},{2,3},shade);
        snowRect({b.x-2,b.y+1},{4,2},white);
        snowRect({a.x-3,b.y+2},{3,2},ice);
    }
    if (effects && fraction<0.9F)
        for (unsigned side=0;side<2;++side)
        {
            const float progress=static_cast<float>((tick+w.id+side*9)%18)/18.0F;
            const float top=b.y+(a.y-7-b.y)*height;
            rect(target,{side==0 ? a.x-2 : b.x+1,top+(b.y-top)*progress},
                 {1,2},C(194,231,239));
        }
    // Readable status sits below the snow silhouette rather than on its face.
    for (int hp=0;hp<3;++hp)
        rect(target,{a.x+static_cast<float>(hp*4),b.y+4},{3,2},hp<w.health ? owner : shade);
    rect(target,{a.x,b.y+7},{width,1},shade);
    rect(target,{a.x,b.y+7},{std::floor(width*fraction),1},owner);
}
const char* buildMessage(snowstorm::BuildStatus status)
{
    using B = snowstorm::BuildStatus;
    switch (status)
    {
    case B::Ready: return "BUILT";
    case B::Cooldown: return "COOLDOWN";
    case B::Limit: return "WALL LIMIT";
    case B::Blocked: return "BLOCKED";
    case B::Dead: return "RESPAWNING";
    case B::Stunned: return "STUNNED";
    case B::Finished: return "MATCH OVER";
    }
    return "";
}
void arenaProp(sf::RenderTarget& target, const snowstorm::ArenaObstacle& obstacle,
               snowstorm::Tick tick, bool effects)
{
    const auto p = project(obstacle.center.x, obstacle.center.y);
    // Snow footprint matches the circular collision radius in the flattened camera.
    shadow(target, p, 32);
    rect(target, p+V{-13,-4}, {26,8}, C(190,217,219));
    if (obstacle.kind == snowstorm::ObstacleKind::Snowman)
    {
        rect(target, p+V{-12,-15}, {24,15}, ink);
        rect(target, p+V{-10,-17}, {20,17}, white);
        rect(target, p+V{-7,-26}, {14,12}, ink);
        rect(target, p+V{-6,-26}, {12,10}, white);
        rect(target, p+V{-9,-29}, {18,3}, ink);
        rect(target, p+V{-6,-35}, {12,7}, ink);
        rect(target, p+V{-6,-30}, {12,2}, C(219,93,90));
        rect(target, p+V{-4,-23}, {2,2}, ink);
        rect(target, p+V{3,-23}, {2,2}, ink);
        rect(target, p+V{0,-21}, {7,2}, orange);
        rect(target, p+V{-8,-16}, {16,3}, C(219,93,90));
        rect(target, p+V{4,-14}, {3,7}, C(219,93,90));
        rect(target, p+V{-1,-10}, {2,2}, ink);
        rect(target, p+V{-1,-5}, {2,2}, ink);
        const bool winding = obstacle.reactionAt > tick;
        rect(target, p+V{-18,winding ? -23.0F : -14.0F}, {7,2}, C(119,83,64));
        rect(target, p+V{11,-14}, {7,2}, C(119,83,64));
        if (winding)
        {
            rect(target, p+V{-20,-27}, {5,5}, white);
            text(target, "LOOK OUT", p+V{20,-30}, orange);
            const auto aim = project(obstacle.reactionTarget.x, obstacle.reactionTarget.y);
            rect(target, aim-V{5,0}, {11,1}, orange);
            rect(target, aim-V{0,4}, {1,9}, orange);
        }
        return;
    }
    constexpr snowstorm::Tick snowFallDuration = 24;
    const bool shed = obstacle.snowShedAt != 0;
    const float fall = shed ? (effects ? std::min(1.0F,
        static_cast<float>(tick-obstacle.snowShedAt)/snowFallDuration) : 1.0F) : 0.0F;
    // The fallen caps stay around the trunk for the rest of the match.
    if (shed && fall >= 1)
    {
        rect(target, p+V{-17,-1}, {34,5}, white);
        rect(target, p+V{-12,4}, {25,2}, C(215,236,234));
    }
    rect(target, p+V{-3,-5}, {6,7}, C(119,83,64));
    for (int tier=0; tier<3; ++tier)
    {
        const float y = -34+static_cast<float>(tier*9);
        for (int row=0; row<10; ++row)
        {
            const float half = static_cast<float>(1+tier*3+row);
            rect(target, p+V{-half,y+static_cast<float>(row)}, {half*2+1,1}, ink);
            if (row < 9)
                rect(target, p+V{-half+1,y+static_cast<float>(row)}, {half*2-1,1},
                     row < 3 && !shed ? white : C(39,102,91));
        }
        rect(target, p+V{-4,y+6}, {5,1}, C(72,142,115));
    }
    if (shed && fall < 1)
        for (int tier=0; tier<3; ++tier)
            for (int flake=0; flake<7; ++flake)
            {
                const float side = static_cast<float>(flake-3);
                const float startX = side*static_cast<float>(tier+1);
                const float startY = -33+static_cast<float>(tier*9+flake%3);
                const float endX = side*5;
                const float endY = 1+static_cast<float>((flake+tier)%4);
                rect(target, p+V{startX+(endX-startX)*fall,
                    startY+(endY-startY)*fall*fall}, {3,2}, white);
            }
    if (obstacle.kind == snowstorm::ObstacleKind::BulbedTree)
    {
        rect(target, p+V{-2,-38}, {5,5}, C(255,218,105));
        if (!obstacle.bulbsIntact)
        {
            const auto remaining=obstacle.bulbsReady>tick ? obstacle.bulbsReady-tick : 0;
            const float ready=1-static_cast<float>(remaining)/snowstorm::World::bulbRechargeDuration;
            rect(target,p+V{-10,7},{20,3},ink);
            rect(target,p+V{-9,8},{std::floor(18*ready),1},C(255,218,105));
        }
        constexpr std::array<V,6> bulbs{{{-4,-26},{4,-22},{-7,-18},{7,-14},{-10,-10},{1,-8}}};
        for (std::size_t i=0; i<bulbs.size(); ++i)
        {
            const C color = i%2 == 0 ? C(248,101,107) : C(255,218,105);
            if (obstacle.bulbsIntact)
            {
                rect(target, p+bulbs[i]-V{1,1}, {4,4}, ink);
                rect(target, p+bulbs[i], {2,2}, color);
            }
            else
            {
                rect(target, p+bulbs[i], {2,1}, ink);
                const float spread = static_cast<float>(i)*5-13;
                rect(target, p+V{spread,4+static_cast<float>(i%2)*2}, {2,1}, color);
                if (tick < obstacle.shatteredUntil)
                    rect(target, p+V{spread,-12-static_cast<float>(i%3)*5}, {2,2}, color);
            }
        }
    }
}
void fort(sf::RenderTarget& target, const snowstorm::Obstacle& obstacle)
{
    const auto topLeft=project(obstacle.minimum.x,obstacle.minimum.y);
    const auto bottomRight=project(obstacle.maximum.x,obstacle.maximum.y);
    shadow(target, {topLeft.x+(bottomRight.x-topLeft.x)/2,bottomRight.y}, bottomRight.x-topLeft.x+4);
    rect(target, topLeft-V{1,13}, bottomRight-topLeft+V{2,14}, ink);
    rect(target, topLeft-V{0,12}, bottomRight-topLeft, C(180,218,224));
    for (float y=obstacle.minimum.y;y<obstacle.maximum.y;y+=1)
        for (float x=obstacle.minimum.x;x<obstacle.maximum.x;x+=1)
        {
            const auto p=project(x,y,12);
            const auto end=project(std::min(x+1,obstacle.maximum.x),std::min(y+1,obstacle.maximum.y),12);
            rect(target,p,end-p,C(185,221,228));
            rect(target,p,{end.x-p.x,1},white);
            rect(target,p,{1,end.y-p.y},C(228,246,241));
        }
    const auto bottom=project(obstacle.minimum.x,obstacle.maximum.y);
    rect(target,bottom-V{0,12},{bottomRight.x-topLeft.x,12},C(107,163,185));
    for (float x=obstacle.minimum.x;x<obstacle.maximum.x;x+=1)
    {
        const auto p=project(x,obstacle.maximum.y,11);
        const auto end=project(std::min(x+1,obstacle.maximum.x),obstacle.maximum.y,11);
        rect(target,p,{1,11},C(162,207,215));
        rect(target,p+V{2,1},{std::max(0.0F,end.x-p.x-4),2},C(144,195,209));
    }
}

} // namespace

namespace snowstorm
{
ResourceManager::ResourceManager(const std::filesystem::path& root)
    : players(root / "sprites/players.png"), slides(root / "sprites/players_slide.png"),
      pine(root / "sprites/pine.png")
{
    players.setSmooth(false);
    slides.setSmooth(false);
    pine.setSmooth(false);
}
SceneRenderer::SceneRenderer(const ResourceManager& resources) : resources_(resources)
{
}
void SceneRenderer::player(sf::RenderTarget& target, const Player& p, std::size_t index, Tick tick, const PlayerFeedback& feedback) const
{
    const auto base=project(p.position.x,p.position.y);
    const V facing{p.facing.x*camera::xPixelsPerUnit,p.facing.y*camera::yPixelsPerUnit};
    const float length=std::hypot(facing.x,facing.y);
    const auto ground=base-(length>0 ? facing/length*(3*feedback.recoil) : V{});
    if (p.health == 0)
    {
        rect(target, ground - V{7, 2}, {14, 3}, white);
        rect(target, ground - V{4, 4}, {8, 2}, snow);
        const auto seconds = p.respawnAt > tick ? (p.respawnAt-tick+ticksPerSecond-1)/ticksPerSecond : 0;
        text(target, "BACK IN " + std::to_string(seconds), ground - V{24, 14}, index == 0 ? blue : orange);
        return;
    }
    if (tick < p.protectedUntil)
    {
        rect(target, ground - V{10, 24}, {20, 1}, blue);
        rect(target, ground - V{11, 23}, {1, 25}, blue);
        rect(target, ground + V{10, -23}, {1, 25}, blue);
        rect(target, ground + V{-10, 2}, {20, 1}, blue);
    }
    shadow(target, ground, 17);
    const float screenX = p.facing.x*camera::xPixelsPerUnit;
    const float screenY = p.facing.y*camera::yPixelsPerUnit;
    const int direction = std::abs(screenX) > std::abs(screenY) ?
                          (screenX > 0 ? 2 : 3) : (screenY > 0 ? 0 : 1);
    // Two-frame ambient pose; movement-specific animation can follow combat work.
    const int frame = static_cast<int>((tick / 15) % 2);
    sf::Sprite sprite(resources_.players, sf::IntRect({direction * 16,
        (static_cast<int>(index) * 2 + frame) * 24}, {16, 24}));
    sprite.setPosition(ground - V{8, 22});
    if (tick < p.slideUntil)
    {
        const V trail{-p.slideDirection.x*camera::xPixelsPerUnit*0.15F,
                      -p.slideDirection.y*camera::yPixelsPerUnit*0.15F};
        for (int i=1; i<=2; ++i)
            rect(target, ground+trail*static_cast<float>(i)-V{1,1}, {3,1}, white);
        const V travel{p.slideDirection.x*camera::xPixelsPerUnit,
                       p.slideDirection.y*camera::yPixelsPerUnit};
        // Octants use projected travel so the pose agrees with the visible path.
        constexpr float octantSlope = 0.41421356F; // tan(22.5 degrees)
        const bool profile = std::abs(travel.y) < std::abs(travel.x)*octantSlope;
        const bool vertical = std::abs(travel.x) < std::abs(travel.y)*octantSlope;
        const int slideDirection = profile ? (travel.x > 0 ? 2 : 3) :
            vertical ? (travel.y > 0 ? 0 : 1) :
            travel.y > 0 ? (travel.x > 0 ? 4 : 5) : (travel.x < 0 ? 6 : 7);
        sprite.setTexture(resources_.slides);
        sprite.setTextureRect(sf::IntRect({slideDirection*32,static_cast<int>(index)*32},{32,32}));
        sprite.setPosition(ground-(profile ? V{16,20} : V{16,16}));
        // Small glints retain the dodge cue without framing the pose in a box.
        const float travelLength = std::hypot(travel.x,travel.y);
        const V glint{-travel.y/travelLength*10,travel.x/travelLength*10};
        rect(target, ground+glint-V{1,1}, {3,1}, blue);
        rect(target, ground-glint-V{1,1}, {3,1}, blue);
    }
    const auto tint=static_cast<std::uint8_t>(std::clamp(255-150*feedback.flash,0.0F,255.0F));
    sprite.setColor(C(255,tint,tint));
    if (tick < p.duckUntil)
    {
        // Bend into a compact crouch, with the head bowed between both hands.
        const auto elapsed=World::bulbStunDuration-(p.duckUntil-tick);
        const float bend=static_cast<float>(std::min<Tick>(3,std::min(elapsed,p.duckUntil-tick)));
        const V pose=ground+V{0,bend};
        const auto coat=index==0 ? blue : orange;
        rect(target,ground+V{-8,-3},{6,4},ink);
        rect(target,ground+V{2,-3},{6,4},ink);
        rect(target,pose+V{-8,-14},{16,11},ink);
        rect(target,pose+V{-7,-13},{14,8},coat);
        rect(target,pose+V{-6,-19},{12,10},ink);
        rect(target,pose+V{-5,-18},{10,4},coat);
        rect(target,pose+V{-6,-15},{12,2},white);
        rect(target,pose+V{-5,-12},{4,5},C(255,218,173));
        rect(target,pose+V{1,-12},{4,5},C(255,218,173));
        rect(target,pose+V{-7,-9},{3,5},coat);
        rect(target,pose+V{4,-9},{3,5},coat);
    }
    else target.draw(sprite);
    if (tick < p.stunnedUntil)
    {
        // Both mittens cover the face, with raised sleeves and a recovery bar.
        const auto coat = index == 0 ? blue : orange;
        if (tick >= p.duckUntil)
        {
            rect(target, ground+V{-7,-15}, {4,6}, coat);
            rect(target, ground+V{3,-15}, {4,6}, coat);
            rect(target, ground+V{-5,-19}, {5,5}, C(255,218,173));
            rect(target, ground+V{0,-19}, {5,5}, C(255,218,173));
        }
        text(target, tick < p.duckUntil ? "OOPS" : "OUCH", ground-V{11,43}, orange);
        rect(target, ground-V{9,35}, {18,2}, ink);
        rect(target, ground-V{9,35},
             {18*static_cast<float>(p.stunnedUntil-tick)/World::bulbStunDuration,2}, orange);
    }
    text(target, index == 0 ? "P1" : "P2", ground - V{5, 32}, index == 0 ? blue : orange);
    if (feedback.scorePop>0)
    {
        auto color=index == 0 ? blue : orange;
        color.a=static_cast<std::uint8_t>(255*std::clamp(feedback.scorePop,0.0F,1.0F));
        text(target,"+1",base-V{6,40+(1-feedback.scorePop)*15},color,2);
    }
    const auto aim = project(p.position.x + p.facing.x * 0.8F, p.position.y + p.facing.y * 0.8F);
    rect(target, aim - V{1, 1}, {3, 2}, index == 0 ? blue : orange);
}
void SceneRenderer::drawTitle(sf::RenderTarget& target, bool muted, Opponent opponent) const
{
    target.clear(C(18,27,49));
    for (int i=0; i<100; ++i)
        rect(target,{static_cast<float>((i*83+13)%640),static_cast<float>((i*43+7)%360)},
             {2,2},C(91,133,151));
    panel(target,{104,73},{432,212});
    text(target,"SNOWSTORM",{212,96},white,4);
    text(target,"LOCAL SNOWBALL SHOWDOWN",{188,143},blue,2);
    const std::string choice=opponent==Opponent::Computer ? "OPPONENT  < COMPUTER >" : "OPPONENT  < HUMAN >";
    text(target,choice,{320-static_cast<float>(choice.size())*6,173},orange,2);
    text(target,"LEFT RIGHT / PAD STICK OR D-PAD",{230,194},snow);
    text(target,"ENTER / PAD START OR A TO PLAY",{146,214},white,2);
    text(target,"F2 MATCH SETUP    F3 CONTROLLER CHECK",{215,246},snow);
    text(target,"ESC QUIT    M MUSIC AND SOUND",{236,266},snow);
    text(target,muted ? "AUDIO MUTED" : "WINTER BELL LOOP",{278,303},blue);
}

void SceneRenderer::draw(sf::RenderTarget& target, const World& world, bool paused,
                         const std::array<std::string, 2>& controllers,
                         const std::array<PlayerFeedback,2>& feedback,
                         const std::vector<SnowBurst>& bursts, bool effects, bool muted,
                         const std::vector<WallPuddle>& puddles) const
{
    target.clear(C(18, 27, 49));
    const float phase=effects ? static_cast<float>(world.tick()%720)*6.2831853F/720 : 0;
    // Quantized copper-style aurora bands stay outside the playing surface.
    for (int x=0;x<640;x+=4)
        for (int band=0;band<3;++band)
        {
            const float y=29+std::sin(static_cast<float>(x)*0.014F+phase+band*0.6F)*7+band*5;
            rect(target,{static_cast<float>(x),y},{4,3},
                 band==0 ? C(44,71,100) : band==1 ? C(44,99,119) : C(69,140,145));
        }
    for (int i = 0; i < 80; ++i)
        rect(target, {static_cast<float>((i * 83 + 13) % 640), static_cast<float>((i * 43 + 7) % 360)},
             {1, 1}, C(61, 86, 103));
    const auto a = project(0, 0);
    const auto b = project(24, 24);
    rect(target,a-V{3,3},b-a+V{6,15},C(10,20,39));
    rect(target, a + V{0, 6}, b - a + V{0, 6}, ink);
    rect(target, a, b - a + V{0, 6}, C(87, 135, 157));
    rect(target, a, b - a, snow);
    // Ice strata give the board a cartridge-era floating-arena silhouette.
    for (int x=0;x<592;x+=16)
    {
        rect(target,{a.x+static_cast<float>(x),b.y+2},{12,3},C(132,188,203));
        rect(target,{a.x+static_cast<float>(x)+2,b.y+6},{7,2},C(58,96,131));
    }
    for (int y=0;y<24;++y)
        for (int x=0;x<24;++x)
            snowTile(target,x,y);
    rect(target, a, {b.x-a.x, 2}, white);
    rect(target, a, {2, b.y-a.y}, white);
    rect(target, {b.x-2, a.y}, {2, b.y-a.y}, white);
    rect(target, {a.x, b.y-2}, {b.x-a.x, 2}, white);
    // Water is a ground decal: draw it before every wall, prop, and player.
    for (const auto& puddle:puddles)
    {
        if (world.tick()<puddle.born || world.tick()-puddle.born>=WallPuddle::lifetime) continue;
        const float remaining=static_cast<float>(WallPuddle::lifetime-(world.tick()-puddle.born));
        meltwater(target,puddle.center,std::min(1.0F,remaining/45.0F),world.tick(),effects);
    }
    for (const auto& w:world.walls())
        meltwater(target,w.center,1-wallRemaining(w,world.tick()),world.tick(),effects);
    for (std::size_t i=0;i<world.players().size();++i)
    {
        if (world.players()[i].health == 0 || world.result() != MatchResult::Playing) continue;
        const auto placement = world.buildPlacement(i);
        const auto a = project(placement.center.x-0.5F,placement.center.y-0.5F);
        const auto b = project(placement.center.x+0.5F,placement.center.y+0.5F);
        const C color = placement.status == BuildStatus::Ready ? (i == 0 ? blue : orange) : C(189,100,104);
        rect(target, a, {b.x-a.x,1}, color);
        rect(target, a, {1,b.y-a.y}, color);
        rect(target, {a.x,b.y-1}, {b.x-a.x,1}, color);
        rect(target, {b.x-1,a.y}, {1,b.y-a.y}, color);
    }
    struct Item { float y; int kind; std::size_t index; V position; };
    std::vector<Item> items;
    for (std::size_t i=0;i<world.arena().obstacles.size();++i)
        items.push_back({project(0,world.arena().obstacles[i].maximum.y).y,0,i,{}});
    constexpr std::array<V, 10> trees{{{-0.55F,3}, {-0.55F,9}, {-0.55F,19},
        {4,-0.7F}, {10,-0.7F}, {19,-0.7F}, {24.55F,5}, {24.55F,19},
        {5,24.7F}, {20,24.7F}}};
    for (const auto tree : trees)
    {
        const auto p = project(tree.x, tree.y);
        items.push_back({p.y, 1, 0, p});
    }
    for (std::size_t i = 0; i < world.walls().size(); ++i)
        items.push_back({project(world.walls()[i].center.x, world.walls()[i].center.y+0.5F).y, 3, i, {}});
    for (std::size_t i = 0; i < world.obstacles().size(); ++i)
        items.push_back({project(world.obstacles()[i].center.x, world.obstacles()[i].center.y).y, 4, i, {}});
    for (std::size_t i = 0; i < world.players().size(); ++i)
        items.push_back({project(world.players()[i].position.x, world.players()[i].position.y).y, 2, i, {}});
    std::stable_sort(items.begin(), items.end(), [](const auto& x, const auto& y) { return x.y < y.y; });
    for (const auto& item : items)
    {
        if (item.kind == 0) fort(target,world.arena().obstacles[item.index]);
        else if (item.kind == 1)
        {
            sf::Sprite sprite(resources_.pine);
            sprite.setPosition(item.position - V{10, 30});
            target.draw(sprite);
        }
        else if (item.kind == 3) wall(target, world.walls()[item.index], world.tick(), effects);
        else if (item.kind == 4) arenaProp(target, world.obstacles()[item.index], world.tick(), effects);
        else player(target, world.players()[item.index], item.index, world.tick(),feedback[item.index]);
    }
    // Keep the brief face-covering reaction readable when a tall tree occludes it.
    for (std::size_t i=0; i<world.players().size(); ++i)
        if (world.players()[i].health > 0 && world.tick() < world.players()[i].stunnedUntil)
            player(target, world.players()[i], i, world.tick(),feedback[i]);
    if (effects)
        for (const auto& burst:bursts)
        {
            if (world.tick()<burst.born || world.tick()-burst.born>=24) continue;
            const float age=static_cast<float>(world.tick()-burst.born);
            const auto center=project(burst.event.position.x,burst.event.position.y,7);
            const bool knockout=burst.event.cue==ArcadeCue::Knockout;
            const bool shatter=burst.event.cue==ArcadeCue::Shatter;
            const auto accent=burst.event.player==0 ? blue : orange;
            const int count=knockout ? 18 : 10;
            for (int n=0;n<count;++n)
            {
                const float angle=static_cast<float>(n)*6.2831853F/static_cast<float>(count);
                const float speed=(knockout ? 2.0F : 1.1F)+static_cast<float>(n%3)*0.35F;
                const V offset{std::cos(angle)*age*speed,
                    std::sin(angle)*age*speed*0.55F-age*1.4F+age*age*0.07F};
                auto color=n%3==0 ? accent : white;
                if (shatter) color=n%3==0 ? C(244,112,151) : n%3==1 ? C(255,213,107) : blue;
                color.a=static_cast<std::uint8_t>(255*(1-age/24));
                rect(target,center+offset,{age<8 ? 3.0F : 2.0F,2},C(117,164,185,color.a));
                rect(target,center+offset,{2,1},color);
            }
            if (knockout)
            {
                const auto label=center+V{-17,-27-age*0.6F};
                text(target,"KO",label+V{1,1},ink,3);
                text(target,"KO",label,white,3);
            }
        }
    for (const auto& ball : world.snowballs())
    {
        const auto p = project(ball.position.x, ball.position.y, 8);
        const auto trail = project(ball.position.x-ball.velocity.x*0.025F,
                                   ball.position.y-ball.velocity.y*0.025F, 8);
        if (effects)
            for (int segment=3;segment>0;--segment)
            {
                const auto tail=project(ball.position.x-ball.velocity.x*0.025F*segment,
                                        ball.position.y-ball.velocity.y*0.025F*segment,8);
                rect(target,tail-V{1,1},{3,2},segment==1 ? C(111,160,181) : C(183,209,215));
            }
        rect(target, trail - V{1, 1}, {2, 2}, C(151, 192, 207));
        rect(target, p - V{2, 2}, {5, 5}, ink);
        rect(target, p - V{2, 1}, {4, 3}, white);
        rect(target, p + V{0, 1}, {2, 1}, blue);
    }
    for (const auto& impact : world.impacts())
    {
        const auto p = project(impact.position.x, impact.position.y, 8);
        const float spread = static_cast<float>(8-(impact.expiresAt-world.tick())) + 2;
        for (const auto offset : std::array<V, 4>{{{-spread,0}, {spread,0}, {0,-spread}, {0,spread}}})
            rect(target, p+offset, {2,2}, white);
    }
    // A few small flakes; no opaque overlay or camera shake obscures combat.
    if (effects)
        for (unsigned i=0;i<28;++i)
        {
            const auto tick=world.tick();
            const float x=static_cast<float>(28+(i*97+tick/(2+i%3))%582);
            const float y=static_cast<float>(59+(i*53+tick/(2+i%2))%238);
            rect(target,{x,y},{i%5==0 ? 2.0F : 1.0F,1},C(245,253,244,170));
        }
    lamp(target, project(-0.55F, 13));
    lamp(target, project(15, -0.6F));
    crate(target, project(24.55F, 12));
    crate(target, project(12, 24.7F));
    panel(target, {8, 5}, {624, 23});
    text(target, "SNOWSTORM", {17, 11}, C(18,27,49), 2);
    text(target, "SNOWSTORM", {16, 9}, C(159,222,233), 2);
    rect(target,{16,24},{106,1},C(104,188,233));
    auto mapName=world.arena().name;
    for (auto& c:mapName) if (c>='a'&&c<='z') c=static_cast<char>(c-'a'+'A');
    text(target, controllers[0].empty() && (controllers[1].empty() || controllers[1]=="CPU") ? mapName.substr(0,25) : "LS WALK RS SHOOT",
         {250, 14}, C(148, 190, 199));
    const auto seconds = (world.remainingTicks()+ticksPerSecond-1)/ticksPerSecond;
    const auto timer = std::to_string(seconds/60) + "-" + (seconds%60 < 10 ? "0" : "") + std::to_string(seconds%60);
    text(target, "TIME " + timer, {420, 14}, seconds<=30 ? orange : white);
    text(target, controllers[1]=="CPU" ? "LOCAL / CPU" : "LOCAL / 2P", {562, 14}, blue);
    panel(target,{250,31},{140,21});
    text(target,"P1",{258,38},blue);
    const auto score=std::to_string(world.players()[0].score)+" - "+std::to_string(world.players()[1].score);
    text(target,score,{320-static_cast<float>(score.size())*6,34},white,2);
    text(target,"P2",{370,38},orange);
    for (std::size_t i=0; i<2; ++i)
    {
        const auto& p = world.players()[i];
        const auto cooldown = p.slideReady > world.tick() ?
            (p.slideReady-world.tick()+ticksPerSecond-1)/ticksPerSecond : 0;
        const std::string key = controllers[i]=="CPU" ? "CPU" : controllers[i].empty() ? (i == 0 ? "LSHIFT" : "RSHIFT") :
            (controllers[i] == "PS4" || controllers[i] == "PS5" ? "CIRCLE" : "B");
        const std::string state = p.health == 0 ? "RESPAWNING" :
            world.tick() < p.stunnedUntil ? "STUNNED" :
            world.tick() < p.slideUntil ? "SLOWMO "+std::to_string(p.slideShotsRemaining) :
            cooldown > 0 ? "SLIDE IN "+std::to_string(cooldown) : "SLIDE READY";
        panel(target, {i == 0 ? 8.0F : 476.0F,32}, {156,19});
        text(target, key+" / "+state, {i == 0 ? 16.0F : 484.0F,36}, i == 0 ? blue : orange);
        const float remaining=p.slideReady>world.tick() ? static_cast<float>(p.slideReady-world.tick()) : 0;
        const float ready=std::clamp(1-remaining/static_cast<float>(World::slideCooldown),0.0F,1.0F);
        const float left=i==0 ? 16.0F : 484.0F;
        rect(target,{left,46},{140,2},ink);
        rect(target,{left,46},{std::floor(140*ready),2},i==0 ? blue : orange);
    }
    panel(target, {8, 324}, {624, 32});
    text(target, controllers[0].empty() ? "P1 BLUE" : "P1 " + controllers[0], {16, 330}, blue);
    const auto controls = [](const std::string& name, bool first) {
        if (name=="CPU") return "COMPUTER OPPONENT";
        if (name.empty()) return first ? "WASD F THROW G BUILD" : "ARROWS K THROW L BUILD";
        return name == "PS4" || name == "PS5" ? "RS SHOOT R2 BUILD" : "RS SHOOT RT BUILD";
    };
    text(target, controls(controllers[0], true), {16, 339}, white);
    text(target, controllers[1].empty() ? "P2 ORANGE" : "P2 " + controllers[1], {526, 330}, orange);
    text(target, controls(controllers[1], false), {496, 339}, white);
    for (std::size_t i = 0; i < 2; ++i)
    {
        const float x = i == 0 ? 68.0F : 590.0F;
        for (int hp = 0; hp < 3; ++hp)
            rect(target, {x + static_cast<float>(hp*7), 330}, {5, 6},
                hp < world.players()[i].health ? (i == 0 ? blue : orange) : ink);
        text(target, "PTS " + std::to_string(world.players()[i].score),
             {i == 0 ? 105.0F : 472.0F, 330}, white);
    }
    for (std::size_t i=0;i<2;++i)
    {
        const auto& p = world.players()[i];
        const auto count = std::count_if(world.walls().begin(),world.walls().end(),
            [i](const auto& w) { return w.owner == i; });
        const auto cooldown = p.buildReady > world.tick() ? (p.buildReady-world.tick()+ticksPerSecond-1)/ticksPerSecond : 0;
        const std::string state = p.health == 0 ? "RESPAWNING" :
            world.tick() < p.stunnedUntil ? "STUNNED" :
            p.buildFeedbackUntil > world.tick() ? buildMessage(p.lastBuildStatus) :
            cooldown > 0 ? "BUILD IN " + std::to_string(cooldown) : "BUILD READY";
        text(target, state+" / "+std::to_string(count)+"/3 WALLS", {i == 0 ? 16.0F : 496.0F,348},
             i == 0 ? blue : orange);
    }
    text(target, "FIRST TO "+std::to_string(world.rules().scoreLimit), {266, 330}, white);
    text(target, "F2 SETUP / R REMATCH", {260, 341}, C(148, 190, 199));
    text(target,muted ? "M SOUND OFF" : "M SOUND ON",{278,350},C(148,190,199));
    if (world.result() != MatchResult::Playing)
    {
        rect(target, {0,0}, {640,360}, C(13, 29, 44, 180));
        panel(target, {184, 118}, {272, 116});
        for (int stripe=0;stripe<5;++stripe)
            rect(target,{190,123+static_cast<float>(stripe*2)},{260,1},
                 C(static_cast<std::uint8_t>(60+stripe*22),static_cast<std::uint8_t>(90+stripe*24),180));
        text(target,"SNOWSTORM / MATCH COMPLETE",{245,136},C(148,190,199));
        const auto result = world.result();
        const auto title = result == MatchResult::Draw ? "MATCH DRAW" :
                           result == MatchResult::Player1 ? "BLUE WINS" : "ORANGE WINS";
        text(target, title, {320.0F-static_cast<float>(std::string_view(title).size()*6), 153}, white, 2);
        text(target, "BLUE " + std::to_string(world.players()[0].score) + " / ORANGE " +
                     std::to_string(world.players()[1].score), {266, 177}, blue);
        text(target, "R / A / CROSS TO REMATCH", {254, 205}, white);
        text(target, "Q TITLE SCREEN", {278, 221}, blue);
    }
    if (paused && world.result() == MatchResult::Playing)
    {
        rect(target, {0,0}, {640,360}, C(13, 29, 44, 180));
        panel(target, {202, 139}, {236, 98});
        text(target, "SNOW BREAK", {260, 151}, white, 2);
        text(target, "BOTH PLAYERS PAUSED", {266, 180}, blue);
        text(target, "ESC / START TO RESUME", {260, 198}, white);
        text(target, "TAB SWAPS PAD PLAYERS", {260, 211}, blue);
        text(target, "Q TITLE SCREEN", {278, 225}, white);
    }
}
void SceneRenderer::drawControllerTest(sf::RenderTarget& target, const ControllerFrame& frame,
                                      const std::array<std::string, 2>& labels,
                                      const std::array<std::string, 2>& names) const
{
    target.clear(C(24,40,57));
    panel(target, {8,5}, {624,32});
    text(target, "CONTROLLER CHECK", {18,13}, white, 2);
    text(target, "MATCH IS PAUSED", {524,18}, blue);
    const auto percent = [](float value) { return std::to_string(static_cast<int>(std::round(value*100))); };
    for (std::size_t i=0; i<2; ++i)
    {
        const float x = i == 0 ? 10.0F : 328.0F;
        const auto color = i == 0 ? blue : orange;
        const auto& pad = frame.players[i];
        const auto& t = pad.telemetry;
        panel(target, {x,48}, {302,250});
        text(target, "P"+std::to_string(i+1)+" / "+(labels[i].empty() ? "NO PAD" : labels[i]), {x+10,58}, color);
        if (!pad.connected)
        {
            text(target, "CONNECT A PS4 PS5 OR XBOX PAD", {x+10,95}, white);
            text(target, "USB OR OS BLUETOOTH PAIRING", {x+10,115}, C(148,190,199));
            text(target, "PAD NOT SHOWN", {x+10,162}, color);
            text(target, "RUN WITH --LIST-CONTROLLERS", {x+10,182}, white);
            text(target, "SEE CONTROLLER SUPPORT GUIDE", {x+10,202}, C(148,190,199));
            continue;
        }
        std::string name;
        for (const auto c : names[i])
        {
            if (name.size() == 46) break;
            name += c >= 'a' && c <= 'z' ? static_cast<char>(c-'a'+'A') :
                    ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-') ? c : ' ';
        }
        text(target, name, {x+10,73}, white);
        text(target, t.ready ? "READY" : "CENTER STICKS AND RELEASE BUTTONS", {x+10,88}, t.ready ? color : C(228,155,105));
        const std::array<Vector2,2> raw{t.rawMovement,t.rawAim};
        const std::array<Vector2,2> filtered{t.filteredMovement,t.filteredAim};
        for (std::size_t stick=0; stick<2; ++stick)
        {
            const float left = x+20+static_cast<float>(stick)*145;
            const V center{left+43,157};
            text(target, stick == 0 ? "LEFT / MOVE" : "RIGHT / AIM", {left,106}, white);
            rect(target, {left,119}, {88,76}, ink);
            rect(target, center-V{37,0}, {75,1}, C(67,93,113));
            rect(target, center-V{0,33}, {1,67}, C(67,93,113));
            // The deadzone ring and both dots use the same raw coordinate space.
            const float radius = (stick == 0 ? t.movementDeadzone : t.aimDeadzone)*32;
            for (int segment=0;segment<24;++segment)
            {
                const float angle = static_cast<float>(segment)*6.2831853F/24;
                rect(target, center+V{std::cos(angle)*radius,std::sin(angle)*radius}, {1,1}, C(105,136,149));
            }
            rect(target, center+V{raw[stick].x*32,raw[stick].y*32}-V{2,2}, {5,5}, color);
            rect(target, center+V{filtered[stick].x*32,filtered[stick].y*32}-V{1,1}, {3,3}, white);
            text(target, "X "+percent(raw[stick].x)+" Y "+percent(raw[stick].y), {left,201}, color);
            text(target, "OUT "+percent(std::hypot(filtered[stick].x,filtered[stick].y))+" PCT", {left,213}, white);
        }
        for (std::size_t trigger=0; trigger<2; ++trigger)
        {
            const float left=x+10+static_cast<float>(trigger)*145;
            const float value=trigger == 0 ? t.leftTrigger : t.rightTrigger;
            text(target, std::string(trigger == 0 ? "LT L2 " : "RT R2 ")+percent(value)+" PCT", {left,233}, white);
            rect(target, {left,245}, {124,7}, ink);
            rect(target, {left+1,246}, {std::round(value*122),5}, color);
            rect(target, {left+1+std::round(0.55F*122),244}, {1,9}, white);
        }
        std::string buttons = "BUTTONS";
        for (unsigned b=0;b<SDL_CONTROLLER_BUTTON_MAX;++b)
            if (t.buttons & (1U<<b)) buttons += " "+std::to_string(b);
        text(target, buttons.substr(0,46), {x+10,263}, color);
        text(target, "THROW "+std::to_string(t.throwPresses)+" BUILD "+std::to_string(t.buildPresses)+
                     " START "+std::to_string(t.pausePresses), {x+10,279}, white);
        text(target, "SLIDE "+std::to_string(t.slidePresses)+" / CIRCLE OR B", {x+10,290}, color);
    }
    panel(target, {8,307}, {624,45});
    text(target, "COLORED DOT RAW / WHITE DOT DEADZONE OUTPUT", {18,315}, white);
    text(target, "COUNTS ARE SINGLE PRESSES / C CLEARS COUNTS", {18,328}, C(148,190,199));
    text(target, "TAB SWAP PADS / F3 OR ESC BACK TO PAUSED MATCH", {18,341}, blue);
}
void SceneRenderer::drawSettings(sf::RenderTarget& target, const Settings& settings,
                                 int selected, std::string_view status) const
{
    target.clear(C(24,40,57));
    panel(target,{28,18},{584,321});
    text(target,"MATCH SETUP",{54,34},white,2);
    const std::array<std::string,8> rows{
        "ARENA  "+std::filesystem::path(settings.map).filename().string(),
        "SCORE LIMIT  "+std::to_string(settings.scoreLimit),
        "MATCH SECONDS  "+std::to_string(settings.durationSeconds),
        "MOVE DEADZONE  "+std::to_string(static_cast<int>(std::round(settings.movementDeadzone*100)))+" PCT",
        "AIM DEADZONE  "+std::to_string(static_cast<int>(std::round(settings.aimDeadzone*100)))+" PCT",
        std::string("ANIMATIONS  ")+(settings.animations ? "ON" : "OFF"),
        "WINDOW SCALE  "+std::to_string(settings.pixelScale),
        std::string("P2 OPPONENT  ")+(settings.opponent==Opponent::Computer ? "COMPUTER" : "HUMAN")};
    for (int i=0;i<8;++i)
    {
        const float y=74+static_cast<float>(i)*23;
        if (i==selected) rect(target,{47,y-5},{544,19},C(52,82,104));
        auto value=rows[static_cast<std::size_t>(i)];
        for (auto& c:value) if (c>='a'&&c<='z') c=static_cast<char>(c-'a'+'A');
        text(target,value.substr(0,82),{56,y},i==selected ? blue : white);
    }
    text(target,"UP DOWN SELECT / LEFT RIGHT CHANGE",{54,267},white);
    text(target,"ENTER SAVE AND START / ESC CANCEL",{54,282},blue);
    text(target,status.substr(0,86),{54,310},orange);
}
} // namespace snowstorm
