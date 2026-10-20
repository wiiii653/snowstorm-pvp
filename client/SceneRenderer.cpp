#include "SceneRenderer.hpp"
#include "InputProjection.hpp"
#include "Controllers.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>
#include <string>
#include <vector>
#include <sstream>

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
    return {std::round(snowstorm::camera::boardLeft + x * snowstorm::camera::xPixelsPerUnit), std::round(snowstorm::camera::boardTop + y * snowstorm::camera::yPixelsPerUnit - height)};
}
void rect(sf::RenderTarget& target, V pos, V size, C color)
{
    sf::RectangleShape shape(size);
    shape.setPosition({std::round(pos.x), std::round(pos.y)});
    shape.setFillColor(color);
    target.draw(shape);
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
        else if (c == ':')
        {
            rect(target,position+V{2.0F*scale,2.0F*scale},
                 {static_cast<float>(scale),static_cast<float>(scale)},color);
            rect(target,position+V{2.0F*scale,5.0F*scale},
                 {static_cast<float>(scale),static_cast<float>(scale)},color);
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
void menuRow(sf::RenderTarget& target, std::string_view label, float y, bool selected, int scale = 1)
{
    if (selected) rect(target,{190,y-5},{260,20},C(52,82,104));
    text(target,label,{320-static_cast<float>(label.size())*3*scale,y},selected ? blue : white,scale);
    if (selected) text(target,"+",{199,y},blue,scale);
}
std::string_view noticeText(snowstorm::NoticeKind kind)
{
    using N=snowstorm::NoticeKind;
    switch (kind)
    {
    case N::Hit: return "SNOWBALL HIT";
    case N::SnowmanHit: return "SNOWMAN HIT";
    case N::SlideBlock: return "SLIDE BLOCKED HIT";
    case N::Protected: return "SPAWN SHIELD";
    case N::TreeShot: return "BULBS HIT / DUCKING";
    case N::TreeBump: return "TREE BUMP / STUNNED";
    case N::None: return {};
    }
    return {};
}
void shadow(sf::RenderTarget& target, V p, float width)
{
    rect(target, p + V{-width/2-2,-1}, {width+4,4}, C(113,151,178,45));
    rect(target, p + V{-width/2,0}, {width,3}, C(95,136,164,65));
    rect(target, p + V{-width/2+3,1}, {std::max(1.0F,width-6),2}, C(80,118,148,55));
}
float wallRemaining(const snowstorm::SnowWall& wall, snowstorm::Tick tick)
{
    return tick>=wall.expiresAt ? 0.0F : std::min(1.0F,
        static_cast<float>(wall.meltRemaining)/snowstorm::wallMeltCapacity);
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
// Scanline silhouettes retain native pixels while avoiding box-shaped snow forms.
void snowMass(sf::RenderTarget& target, V center, int radiusX, int radiusY)
{
    for (int row=-radiusY;row<=radiusY;++row)
    {
        const float normalized=static_cast<float>(row)/static_cast<float>(radiusY);
        const int half=static_cast<int>(std::round(radiusX*std::sqrt(std::max(0.0F,1-normalized*normalized))));
        const float left=center.x-static_cast<float>(half);
        const float y=center.y+static_cast<float>(row);
        rect(target,{left,y},{static_cast<float>(half*2+1),1},C(105,147,171));
        if (half>1)
        {
            rect(target,{left+1,y},{static_cast<float>(half*2-1),1},C(180,211,224));
            if (row<radiusY-2)
                rect(target,{left+1,y},{static_cast<float>(std::max(1,half*2-4)),1},C(225,239,239));
            if (row<0 && row>-radiusY+1 && half>3)
                rect(target,{left+2,y},{static_cast<float>(half),1},C(248,251,241));
        }
    }
    rect(target,center+V{-3,2},{2,1},C(198,221,229));
    rect(target,center+V{2,4},{1,1},C(155,192,209));
}

void evergreen(sf::RenderTarget& target, V p, bool snowy, unsigned variant, float scale=1)
{
    const auto pixel=[&](float x,float y,float width,float height,C color) {
        rect(target,p+V{x*scale,y*scale},
             {std::max(1.0F,std::round(width*scale)),std::max(1.0F,std::round(height*scale))},color);
    };
    pixel(-3,-13,6,15,C(62,57,54));
    pixel(-2,-12,2,13,C(129,103,75));
    pixel(1,-8,1,9,C(88,75,63));
    // Overlapping, asymmetric whorls with drooping needle tips and open branch gaps.
    for (int tier=4;tier>=0;--tier)
    {
        const float y=-40+static_cast<float>(tier)*6;
        const int span=3+tier*3;
        for (int row=0;row<10;++row)
        {
            const int width=std::min(span,1+row*(tier+2)/3);
            const float offset=static_cast<float>((variant+static_cast<unsigned>(tier))%3)-1;
            pixel(-static_cast<float>(width)+offset,y+row,static_cast<float>(width*2+1),1,C(25,52,57));
            if (row<8 && width>1)
            {
                pixel(-static_cast<float>(width)+1+offset,y+row,static_cast<float>(width*2-1),1,C(38,79,75));
                pixel(-static_cast<float>(width)+1+offset,y+row,static_cast<float>(width),1,C(58,103,88));
            }
        }
        for (int side=-1;side<=1;side+=2)
        {
            const float reach=static_cast<float>(span-1);
            pixel(side*reach-1,y+8,3,3,C(25,52,57));
            pixel(side*(reach-3)-1,y+6,3,2,C(73,119,96));
            pixel(side*(reach-5),y+9,2,2,C(31,65,65));
            if (snowy)
            {
                // Broken snow pillows follow the branches instead of horizontal stripes.
                const float x=side*(reach*.55F)-3;
                pixel(x,y+4,6,1,C(180,207,219));
                pixel(x-1,y+5,8,2,C(219,235,235));
                pixel(x,y+4,4,1,C(247,250,241));
                pixel(x+3,y+7,2,2,C(169,201,216));
            }
        }
        pixel(-1,y+2,2,4,C(85,128,103));
    }
    pixel(0,-43,1,5,C(40,78,72));
    if (snowy) pixel(-1,-41,2,3,C(233,244,238));
}

void arenaProp(sf::RenderTarget& target, const snowstorm::ArenaObstacle& obstacle,
               snowstorm::Tick tick, bool effects)
{
    const auto p = project(obstacle.center.x, obstacle.center.y);
    // Snow footprint matches the circular collision radius in the flattened camera.
    shadow(target, p, 32);
    if (obstacle.kind == snowstorm::ObstacleKind::Snowman)
    {
        const bool winding = obstacle.reactionAt > tick;
        // Twig arms sit behind three irregular snowballs; the raised arm signals a throw.
        const C bark{87,70,61}, twigLight{147,117,84};
        for (int n=0;n<10;++n)
        {
            const float step=static_cast<float>(n);
            const float leftY=winding ? -19-step : -18-step*.35F;
            rect(target,p+V{-8-step,leftY},{2,2},bark);
            rect(target,p+V{8+step,-18-step*.45F},{2,2},bark);
        }
        rect(target,p+V{-18,winding ? -30.0F : -24.0F},{1,5},twigLight);
        rect(target,p+V{15,-25},{1,5},twigLight);
        rect(target,p+V{18,-25},{3,1},bark);
        snowMass(target,p+V{0,-7},12,9);
        snowMass(target,p+V{-1,-18},9,8);
        snowMass(target,p+V{-2,-29},7,6);
        // A weathered charcoal felt hat, muted woven scarf and small coal features.
        rect(target,p+V{-10,-35},{18,2},C(30,42,51));
        rect(target,p+V{-7,-43},{11,8},C(39,49,57));
        rect(target,p+V{-6,-42},{3,5},C(68,77,82));
        rect(target,p+V{2,-42},{2,7},C(25,36,46));
        rect(target,p+V{-7,-37},{11,2},C(106,64,59));
        rect(target,p+V{-8,-44},{10,1},C(216,232,231));
        rect(target,p+V{-9,-34},{8,1},C(171,201,215));
        rect(target,p+V{-5,-30},{1,2},C(36,48,58));
        rect(target,p+V{1,-30},{1,2},C(36,48,58));
        rect(target,p+V{-1,-28},{5,2},C(178,108,56));
        rect(target,p+V{3,-28},{3,1},C(220,157,82));
        rect(target,p+V{-3,-25},{1,1},C(92,119,133));
        rect(target,p+V{0,-25},{1,1},C(92,119,133));
        rect(target,p+V{-8,-23},{14,3},C(112,57,56));
        rect(target,p+V{-7,-23},{10,1},C(171,100,82));
        rect(target,p+V{3,-21},{4,10},C(112,57,56));
        rect(target,p+V{3,-20},{1,8},C(181,115,91));
        rect(target,p+V{3,-17},{4,1},C(68,63,64));
        rect(target,p+V{3,-13},{4,1},C(68,63,64));
        rect(target,p+V{3,-11},{1,2},C(112,57,56));
        rect(target,p+V{6,-11},{1,3},C(112,57,56));
        for (int button=0;button<3;++button)
        {
            const V at=p+V{-2+static_cast<float>(button%2),-17+static_cast<float>(button)*6};
            rect(target,at,{2,2},C(45,64,75));
            rect(target,at,{1,1},C(107,133,143));
        }
        if (winding)
        {
            snowMass(target,p+V{-18,-31},3,3);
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
        snowMass(target,p+V{-10,1},8,2);
        snowMass(target,p+V{9,2},7,3);
        snowMass(target,p+V{-2,4},6,2);
    }
    evergreen(target,p,!shed,obstacle.id);
    if (shed && fall < 1)
        for (int tier=0; tier<5; ++tier)
            for (int flake=0; flake<7; ++flake)
            {
                const float side = static_cast<float>(flake-3);
                const float startX = side*static_cast<float>(tier+1);
                const float startY = -36+static_cast<float>(tier*6+flake%3);
                const float endX = side*5;
                const float endY = 1+static_cast<float>((flake+tier)%4);
                rect(target, p+V{startX+(endX-startX)*fall,
                    startY+(endY-startY)*fall*fall}, {3,2}, white);
            }
    if (obstacle.kind == snowstorm::ObstacleKind::BulbedTree)
    {
        rect(target,p+V{0,-45},{1,5},C(233,197,123));
        rect(target,p+V{-2,-43},{5,1},C(233,197,123));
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
                rect(target,p+bulbs[i]-V{2,2},{6,6},C(color.r,color.g,color.b,35));
                rect(target, p+bulbs[i], {2,2}, color);
                if (!effects || (tick/15+i)%3!=0)
                    rect(target,p+bulbs[i],{1,1},white);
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
            if (end.x-p.x>8 && end.y-p.y>5)
            {
                rect(target,p+V{3,2},{end.x-p.x-6,2},C(218,240,241));
                rect(target,p+V{5,5},{3,1},C(157,204,219));
            }
        }
    const auto bottom=project(obstacle.minimum.x,obstacle.maximum.y);
    rect(target,bottom-V{0,12},{bottomRight.x-topLeft.x,12},C(107,163,185));
    for (float x=obstacle.minimum.x;x<obstacle.maximum.x;x+=1)
    {
        const auto p=project(x,obstacle.maximum.y,11);
        const auto end=project(std::min(x+1,obstacle.maximum.x),obstacle.maximum.y,11);
        rect(target,p,{1,11},C(162,207,215));
        rect(target,p+V{2,1},{std::max(0.0F,end.x-p.x-4),2},C(144,195,209));
        rect(target,p+V{2,6},{std::max(0.0F,end.x-p.x-4),1},C(87,140,169));
        if (end.x-p.x>10)
        {
            rect(target,p+V{6,3},{2,3},C(201,235,239));
            rect(target,p+V{8,2},{1,2},white);
        }
    }
}

} // namespace

namespace snowstorm
{
ResourceManager::ResourceManager(const std::filesystem::path& root)
    : players(root / "sprites/players.png"), slides(root / "sprites/players_slide.png"),
      snowfield(root / "terrain/snowfield.png")
{
    players.setSmooth(false);
    slides.setSmooth(false);
    snowfield.setSmooth(false);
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
    const int frame = feedback.moving ? static_cast<int>((tick / 3) % 4) : 0;
    sf::Sprite sprite(resources_.players, sf::IntRect({direction * 16,
        (static_cast<int>(index) * 4 + frame) * 24}, {16, 24}));
    const float bounce=feedback.moving ? static_cast<float>((tick/3)%2) : 0;
    sprite.setPosition(ground - V{8,22+bounce});
    if (feedback.moving && tick>=p.slideUntil && tick>=p.stunnedUntil)
    {
        // A tiny boot spray and trailing scarf follow the existing movement feedback.
        const float step=static_cast<float>(tick%6);
        rect(target,ground+V{-7-step,1},{3,1},white);
        rect(target,ground+V{5+step,2},{2,1},white);
        const auto scarf=index==0 ? C(248,206,99) : C(80,119,139);
        const float side=screenX>=0 ? -1.0F : 1.0F;
        rect(target,ground+V{side*7-2,-10-bounce},{5,2},ink);
        rect(target,ground+V{side*9-2,-11-bounce},{5,2},scarf);
    }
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
    if (feedback.scorePop>0)
    {
        auto color=index == 0 ? blue : orange;
        color.a=static_cast<std::uint8_t>(255*std::clamp(feedback.scorePop,0.0F,1.0F));
        text(target,"+1",base-V{6,40+(1-feedback.scorePop)*15},color,2);
    }
    // Aiming is shown at projectile height, separate from the ground-level build preview.
    if (tick>=p.stunnedUntil)
    {
        const auto aim = project(p.position.x+p.facing.x*1.6F,p.position.y+p.facing.y*1.6F,8);
        const auto color=index==0 ? blue : orange;
        rect(target,aim-V{4,0},{9,1},ink);
        rect(target,aim-V{0,3},{1,7},ink);
        rect(target,aim-V{3,0},{7,1},color);
        rect(target,aim-V{0,2},{1,5},color);
    }
}
namespace
{
std::string padNames(PadMask mask)
{
    std::string value;
    for (std::size_t i=0;i<padControlNames.size();++i)
        if (mask & padBit(static_cast<PadControl>(i)))
        {
            if (!value.empty()) value+="/";
            value+=padControlNames[i];
        }
    return value;
}
void centered(sf::RenderTarget& target, std::string_view label, float y, C color, int scale=1)
{
    text(target,label,{320-static_cast<float>(label.size())*3*scale,y},color,scale);
}
void optionsList(sf::RenderTarget& target, std::string_view title, const std::vector<std::string>& rows,
                 int selected, int scale, std::string_view status, std::string_view footer)
{
    target.clear(C(24,40,57));
    panel(target,{28,18},{584,324});
    text(target,title,{54,34},white,2);
    const int visible=scale==2 ? 7 : 10;
    const int first=std::clamp(selected-visible/2,0,std::max(0,static_cast<int>(rows.size())-visible));
    const int last=std::min(static_cast<int>(rows.size()),first+visible);
    const float spacing=scale==2 ? 25.0F : 19.0F;
    for (int i=first;i<last;++i)
    {
        const float y=70+static_cast<float>(i-first)*spacing;
        if (i==selected) rect(target,{47,y-4},{544,scale==2 ? 21.0F : 16.0F},C(52,82,104));
        auto value=rows[static_cast<std::size_t>(i)];
        for (auto& c:value) if (c>='a' && c<='z') c=static_cast<char>(c-'a'+'A');
        text(target,value.substr(0,static_cast<std::size_t>(86/scale)),{54,y},i==selected ? blue : white,scale);
    }
    const auto range=std::to_string(first+1)+"-"+std::to_string(last)+"/"+std::to_string(rows.size());
    text(target,range,{592-static_cast<float>(range.size())*6*scale,36},blue,scale);
    centered(target,scale==2 ? "ARROWS / D-PAD SELECT AND CHANGE" : "ARROWS / D-PAD / LEFT STICK SELECT AND CHANGE",264,white,scale);
    centered(target,footer,286,blue,scale);
    centered(target,status.substr(0,static_cast<std::size_t>(88/scale)),318,orange,scale);
}
void weatherGround(sf::RenderTarget& target, const World& world, bool effects)
{
    const auto kind=world.weather().kind;
    if (kind==WeatherKind::Rain)
    {
        // Wet blue ice, small reflective pools and ripples stay below entities.
        rect(target,{camera::boardLeft,camera::boardTop},{camera::boardWidth,camera::boardHeight},C(91,148,183,22));
        for (unsigned i=0;i<22;++i)
        {
            const V p{camera::boardLeft+8+static_cast<float>((i*137)%610),camera::boardTop+8+static_cast<float>((i*73)%258)};
            rect(target,p,{12,2},C(125,183,205,145));
            rect(target,p+V{3,-1},{6,1},C(220,242,245,180));
            if (effects)
            {
                const float ripple=static_cast<float>((world.tick()+i*11)%24)/6;
                rect(target,p+V{-ripple,2},{12+2*ripple,1},C(191,226,238,110));
            }
        }
    }
    if (kind==WeatherKind::Snow || kind==WeatherKind::Blizzard)
    {
        rect(target,{camera::boardLeft,camera::boardTop},{camera::boardWidth,camera::boardHeight},kind==WeatherKind::Snow ? C(245,253,244,24) : C(116,155,191,35));
        for (unsigned i=0;i<25;++i)
        {
            const float x=camera::boardLeft+2+static_cast<float>(i)*25;
            rect(target,{x,camera::boardTop+2},{17,2},white);
            rect(target,{x+4,camera::boardTop+4},{9,1},white);
        }
    }
}
void precipitation(sf::RenderTarget& target, const World& world, bool effects)
{
    if (!effects) return;
    const auto weather=world.weather();
    if (weather.kind==WeatherKind::Clear) return;
    const float tick=static_cast<float>(world.tick()%36000);
    const unsigned count=weather.kind==WeatherKind::Rain ? 88 : weather.kind==WeatherKind::Snow ? 62 : 145;
    const float width=camera::boardWidth-8;
    const float height=camera::boardHeight-10;
    const auto wrap=[](float value, float span) { return value-std::floor(value/span)*span; };
    sf::VertexArray streaks(sf::PrimitiveType::Lines);
    const auto line=[&](V start,V end,C color) { streaks.append({start,color}); streaks.append({end,color}); };
    for (unsigned i=0;i<count;++i)
    {
        const float seedX=wrap(static_cast<float>(i*137+31),width);
        const float seedY=wrap(static_cast<float>(i*73+7),height);
        if (weather.kind==WeatherKind::Rain)
        {
            const float age=wrap(seedY+tick*(5+i%3),height);
            const V p{camera::boardLeft+4+wrap(seedX-tick*.65F,width),camera::boardTop+2+age};
            line(p,p+V{-2,6+static_cast<float>(i%3)},C(119,182,218,160));
            if ((world.tick()+i*7)%20<3 && p.y<camera::boardTop+camera::boardHeight-12)
            {
                line(p+V{-3,3},p+V{-1,1},C(218,242,249,190));
                line(p+V{1,1},p+V{3,3},C(218,242,249,190));
            }
        }
        else if (weather.kind==WeatherKind::Snow)
        {
            const V p{camera::boardLeft+4+wrap(seedX+tick*.25F+std::sin(tick*.035F+i)*5,width),camera::boardTop+2+wrap(seedY+tick*(.45F+i%3*.2F),height)};
            rect(target,p,{i%3==0 ? 2.0F : 1.0F,2},C(245,253,244,195));
            if (i%7==0) rect(target,p+V{-1,1},{4,1},white);
        }
        else
        {
            // Project the authoritative wind with the same flattened camera as shots.
            const V drift{weather.wind.x*camera::xPixelsPerUnit*.065F,weather.wind.y*camera::yPixelsPerUnit*.065F+1};
            const V p{camera::boardLeft+4+wrap(seedX+tick*drift.x,width),camera::boardTop+2+wrap(seedY+tick*drift.y,height)};
            const V tail=p-V{drift.x*1.2F,drift.y*1.2F};
            line(p,tail,C(231,247,253,i%3==0 ? 210 : 150));
            rect(target,p,{2,1},C(245,253,244,190));
        }
    }
    if (weather.kind==WeatherKind::Blizzard)
    {
        // Long, broken ribbons distinguish gusting wind from gently falling snow.
        const V direction{weather.wind.x/blizzardAcceleration,weather.wind.y/blizzardAcceleration};
        for (unsigned i=0;i<6;++i)
        {
            const V p{camera::boardLeft+50+wrap(i*97+tick*direction.x*3,width-90),camera::boardTop+22+wrap(i*41+tick*direction.y*1.5F,height-40)};
            for (int part=0;part<4;++part)
            {
                const float distance=static_cast<float>(part*8);
                const V start=p-direction*distance+V{0,std::sin(tick*.04F+i+part*.4F)*2};
                line(start,start-direction*6.0F,C(236,248,253,85));
            }
        }
    }
    target.draw(streaks);
}
std::string windDirection(Vector2 wind)
{
    const std::string vertical=wind.y<-.1F ? "N" : wind.y>.1F ? "S" : "";
    return vertical+(wind.x<-.1F ? "W" : wind.x>.1F ? "E" : "");
}
void weatherHud(sf::RenderTarget& target, const World& world, int scale)
{
    const auto weather=world.weather();
    const auto color=weather.kind==WeatherKind::Rain ? blue :
        weather.kind==WeatherKind::Blizzard ? C(177,206,255) : white;
    std::string label=std::string(weatherName(weather.kind));
    if (weather.kind==WeatherKind::Blizzard) label+=" / WIND "+windDirection(weather.wind);
    else if (weather.kind==WeatherKind::Rain) label+=" / MELT X2 / SLIDE 1.8S";
    else if (weather.kind==WeatherKind::Snow) label+=" / MELT HALF / SLIDE 0.9S";
    if (weather.changesAt>world.tick() && weather.changesAt-world.tick()<=weatherWarningDuration)
        label+=" / NEXT "+std::string(weatherName(weather.next))+" "+
            std::to_string((weather.changesAt-world.tick()+ticksPerSecond-1)/ticksPerSecond)+"S";
    // One quiet footer, outside the board. Large text fits even the longest forecast.
    const float width=static_cast<float>(label.size()*6*scale);
    const float x=scale==2 ? 320-width/2 : 632-width;
    const float y=scale==2 ? 339.0F : 346.0F;
    rect(target,{x-4,y-3},{width+8,static_cast<float>(scale*7+6)},C(23,40,58));
    text(target,label,{x,y},color,scale);
}
std::vector<std::string> helpLines(const Settings& settings)
{
    std::vector<std::string> paragraphs;
    for (std::size_t p=0;p<2;++p)
    {
        const auto& keys=settings.keyboardBindings[p];
        const auto name=[&](std::size_t a) { return std::string(keyName(keys[a])); };
        const auto player=p==0 ? "P1 " : "P2 ";
        paragraphs.push_back(std::string(player)+"MOVE "+name(0)+"/"+name(1)+"/"+name(2)+"/"+name(3));
        paragraphs.push_back(std::string(player)+"THROW "+name(4)+" / BUILD "+name(5)+" / SLIDE "+name(6));
        paragraphs.push_back(std::string(player)+"HOLD "+name(7)+" TO LOCK AIM WHILE MOVING");
        paragraphs.push_back(std::string(player)+"PAD THROW "+padNames(settings.padBindings[p][0])+" / BUILD "+
                             padNames(settings.padBindings[p][1])+" / SLIDE "+padNames(settings.padBindings[p][2]));
    }
    paragraphs.push_back(settings.keyboardAutoFire ? "HOLD THROW TO FIRE EVERY HALF SECOND" : "KEYBOARD THROW IS PRESS ONLY");
    paragraphs.push_back("FRESH PRESSES CAN SPEND RAPID SLIDE SHOTS");
    paragraphs.push_back("PAD LEFT STICK WALKS / RIGHT STICK AIMS AND AUTO FIRES");
    paragraphs.push_back("PAD A/B/X/Y MEANS CROSS/CIRCLE/SQUARE/TRIANGLE ON PLAYSTATION");
    paragraphs.push_back("ENTER OR A SELECTS / ESC OR B GOES BACK / START PAUSES");
    paragraphs.push_back("F4 ACCESSIBILITY REBINDS CONTROLS AND SETS VOLUME AND UI SIZE");
    paragraphs.push_back("RELEASE CONTROLS AFTER START OR RESUME / SHARED KEYBOARDS MAY MISS HELD KEYS");
    paragraphs.push_back("THREE HITS ELIMINATE / EACH OPPONENT ELIMINATION SCORES");
    paragraphs.push_back("WALLS BLOCK BOTH PLAYERS AND SHOTS / THREE HITS DESTROY THEM / CLEAR WEATHER MELTS WALLS IN TWENTY SECONDS");
    paragraphs.push_back("DYNAMIC WEATHER CHANGES EVERY TWENTY SECONDS / F2 ALSO SELECTS FIXED WEATHER");
    paragraphs.push_back("RAIN MELTS WALLS TWICE AS FAST AND LENGTHENS NEW SLIDES TO 1.8 SECONDS");
    paragraphs.push_back("SNOW HALVES WALL MELTING AND SHORTENS NEW SLIDES TO 0.9 SECONDS");
    paragraphs.push_back("BLIZZARD WIND BENDS ALL SNOWBALLS / WATCH THE WIND ARROW / WIND CHANGES EVERY FIVE SECONDS");
    paragraphs.push_back("SLIDE LOCKS TRAVEL / AIM AND SHOOT WHILE SLIDING");
    paragraphs.push_back("SLIDE ABSORBS OPPONENT SHOTS / SNOWMEN STILL HURT");
    paragraphs.push_back(settings.slideBalance==SlideBalance::Classic ? "CLASSIC THREE RAPID SHOTS / THREE SECOND COOLDOWN" : "TACTICAL ONE RAPID SHOT / FIVE SECOND COOLDOWN");
    paragraphs.push_back("LIT TREE BUMP STUNS YOU AND LEAVES YOU VULNERABLE");
    paragraphs.push_back("SHOOT LIT BULBS TO DUCK / OPPONENT SHOTS PASS OVER YOU");
    paragraphs.push_back("PROVOKED SNOWMEN AIM AT YOUR OLD POSITION / MOVE AWAY");
    paragraphs.push_back("RESPAWN SHIELD LASTS ONE SECOND / THROW OR BUILD ENDS IT");
    paragraphs.push_back("F2 SELECTS MAPS AND EASY NORMAL OR HARD COMPUTER OPPONENTS");
    std::vector<std::string> lines;
    const std::size_t width=static_cast<std::size_t>(86/settings.uiScale);
    for (const auto& paragraph:paragraphs)
    {
        std::istringstream words(paragraph);
        std::string word,line;
        while (words>>word)
        {
            if (!line.empty() && line.size()+word.size()+1>width) { lines.push_back(line); line.clear(); }
            if (!line.empty()) line+=' ';
            line+=word;
        }
        if (!line.empty()) lines.push_back(line);
    }
    return lines;
}
}
void SceneRenderer::drawTitle(sf::RenderTarget& target, bool muted, Opponent opponent,
                              int selected, const std::array<std::string,2>& controllers,
                              int scale, ComputerDifficulty difficulty) const
{
    target.clear(C(18,27,49));
    for (int i=0;i<100;++i)
        rect(target,{static_cast<float>((i*83+13)%640),static_cast<float>((i*43+7)%360)},{2,2},C(91,133,151));
    panel(target,{60,18},{520,320});
    centered(target,"SNOWSTORM",36,white,4);
    centered(target,"LOCAL SNOWBALL SHOWDOWN",77,blue,2);
    const std::string choice=opponent==Opponent::Computer ? "COMPUTER / "+std::string(difficultyName(difficulty)) : "HUMAN OPPONENT";
    centered(target,choice,108,orange,scale);
    centered(target,"LEFT RIGHT CHANGES OPPONENT",129,snow,scale);
    constexpr std::array rows{"PLAY LOCAL","MATCH SETUP","ACCESSIBILITY","HOW TO PLAY","QUIT"};
    for (int i=0;i<5;++i) menuRow(target,rows[static_cast<std::size_t>(i)],156+static_cast<float>(i)*23,i==selected,scale);
    const std::string p1="P1 "+(controllers[0].empty() ? std::string("KEYBOARD") : controllers[0]);
    const std::string p2="P2 "+(opponent==Opponent::Computer ? std::string("CPU") : controllers[1].empty() ? std::string("KEYBOARD") : controllers[1]);
    text(target,p1,{105,270},blue,scale);
    text(target,p2,{365,270},orange,scale);
    centered(target,"UP DOWN SELECT / ENTER A CONFIRM",294,snow,scale);
    centered(target,"F1 HELP / F2 SETUP / F4 OPTIONS",318,snow,scale);
    centered(target,muted ? "M SOUND OFF" : "M SOUND ON",346,blue);
}
int SceneRenderer::controlsPages(const Settings& settings)
{
    const int perPage=settings.uiScale==2 ? 10 : 12;
    return std::max(1,(static_cast<int>(helpLines(settings).size())+perPage-1)/perPage);
}
void SceneRenderer::drawControls(sf::RenderTarget& target, const Settings& settings, int page) const
{
    target.clear(C(18,27,49));
    panel(target,{28,18},{584,324});
    text(target,"HOW TO PLAY",{54,36},white,2);
    const auto lines=helpLines(settings);
    const int perPage=settings.uiScale==2 ? 10 : 12;
    const int pages=controlsPages(settings);
    page=std::clamp(page,0,pages-1);
    for (int i=0;i<perPage && page*perPage+i<static_cast<int>(lines.size());++i)
        text(target,lines[static_cast<std::size_t>(page*perPage+i)],{54,72+static_cast<float>(i)*(settings.uiScale==2 ? 22 : 18)},white,settings.uiScale);
    text(target,"PAGE "+std::to_string(page+1)+"/"+std::to_string(pages),{54,320},blue,settings.uiScale);
    text(target,settings.uiScale==2 ? "ARROWS PAGE / B ESC BACK" : "ARROWS OR D-PAD PAGE / A ENTER OR B ESC BACK",
         {settings.uiScale==2 ? 270.0F : 198.0F,320},white,settings.uiScale);
}
void SceneRenderer::drawAccessibility(sf::RenderTarget& target, const Settings& settings, int selected,
                                      std::string_view status) const
{
    const std::vector<std::string> rows{
        "MUSIC VOLUME  "+std::to_string(settings.musicVolume)+" PCT",
        "EFFECTS VOLUME  "+std::to_string(settings.effectsVolume)+" PCT",
        std::string("UI SIZE  ")+(settings.uiScale==2 ? "LARGE / 200 PCT" : "STANDARD / 100 PCT"),
        std::string("KEYBOARD FIRE  ")+(settings.keyboardAutoFire ? "HOLD OR PRESS" : "PRESS ONLY"),
        "KEYBOARD BINDINGS / ENTER TO EDIT","CONTROLLER BINDINGS / ENTER TO EDIT"};
    optionsList(target,"ACCESSIBILITY",rows,selected,settings.uiScale,status,"ENTER A START SAVE / ESC B CANCEL");
}
void SceneRenderer::drawBindings(sf::RenderTarget& target, const Settings& settings, bool pad, int selected,
                                 bool capturing, std::string_view status) const
{
    std::vector<std::string> rows;
    for (std::size_t p=0;p<2;++p)
        for (std::size_t a=0;a<(pad ? 3U : 8U);++a)
            rows.push_back("P"+std::to_string(p+1)+" "+std::string(actionLabels[pad ? a+4 : a])+"  "+
                (pad ? padNames(settings.padBindings[p][a]) : std::string(keyName(settings.keyboardBindings[p][a]))));
    rows.push_back("RESTORE DEFAULT BINDINGS");
    optionsList(target,pad ? "PAD BINDINGS" : "KEYBOARD BINDINGS",rows,selected,settings.uiScale,status,
                capturing ? "PRESS CONTROL / ESC CANCEL" : "ENTER A REBIND / ESC B BACK");
}

void SceneRenderer::draw(sf::RenderTarget& target, const World& world, bool paused,
                         const std::array<std::string, 2>& controllers,
                         const std::array<PlayerFeedback,2>& feedback,
                         const std::vector<SnowBurst>& bursts, bool effects, bool muted,
                         const std::vector<WallPuddle>& puddles, const PlayOverlay& overlay) const
{
    const auto condition=world.weather().kind;
    target.clear(condition==WeatherKind::Rain ? C(18,30,45) : condition==WeatherKind::Snow ? C(30,46,62) :
                 condition==WeatherKind::Blizzard ? C(19,35,61) : C(18,27,49));
    const auto a = project(0, 0);
    const auto b = project(24, 24);
    sf::Sprite terrain(resources_.snowfield);
    const auto textureSize=resources_.snowfield.getSize();
    terrain.setPosition(a);
    terrain.setScale({(b.x-a.x)/static_cast<float>(textureSize.x),
                      (b.y-a.y)/static_cast<float>(textureSize.y)});
    target.draw(terrain);
    rect(target,a,b-a,C(239,248,246,105));
    weatherGround(target,world,effects);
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
        else if (item.kind == 3) wall(target, world.walls()[item.index], world.tick(), effects);
        else if (item.kind == 4) arenaProp(target, world.obstacles()[item.index], world.tick(), effects);
        else player(target, world.players()[item.index], item.index, world.tick(),feedback[item.index]);
    }
    // Keep the brief face-covering reaction readable when a tall tree occludes it.
    for (std::size_t i=0; i<world.players().size(); ++i)
        if (world.players()[i].health > 0 && world.tick() < world.players()[i].stunnedUntil)
            player(target, world.players()[i], i, world.tick(),feedback[i]);
    // Player identity and health remain visible over foreground cover.
    for (std::size_t i=0;i<world.players().size();++i)
    {
        const auto& p=world.players()[i];
        if (p.health==0) continue;
        const auto feet=project(p.position.x,p.position.y);
        const float side=world.tick()<p.stunnedUntil ? (feet.x<580 ? 22.0F : -22.0F) : 0.0F;
        const V base{std::clamp(feet.x+side,10.0F,630.0F),std::max(93.0F,feet.y)};
        const auto color=i==0 ? blue : orange;
        rect(target,base-V{8,35},{17,8},ink);
        text(target,i==0 ? "P1" : "P2",base-V{5,34},color);
        rect(target,base-V{8,26},{17,4},ink);
        for (int hp=0;hp<p.health;++hp)
            rect(target,base+V{-7+static_cast<float>(hp*5),-25},{4,2},color);
        // Feet markers locate a player even when a tall prop hides the sprite.
        rect(target,feet-V{10,1},{3,1},color);
        rect(target,feet+V{8,-1},{3,1},color);
    }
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
    precipitation(target,world,effects);
    // Three small scoreboard cards replace the full-width instructional panels.
    const int scale=overlay.uiScale;
    const float cardHeight=scale==2 ? 40.0F : 31.0F;
    const auto seconds=(world.remainingTicks()+ticksPerSecond-1)/ticksPerSecond;
    const auto timer=std::to_string(seconds/60)+":"+(seconds%60<10 ? "0" : "")+std::to_string(seconds%60);
    panel(target,{244,6},{152,cardHeight});
    centered(target,timer,10,seconds<=30 ? orange : white,2);
    centered(target,"FIRST "+std::to_string(world.rules().scoreLimit),29,C(148,190,199),scale);
    for (std::size_t i=0;i<2;++i)
    {
        const auto& p=world.players()[i];
        const float left=i==0 ? 8.0F : 414.0F;
        const auto color=i==0 ? blue : orange;
        panel(target,{left,6},{218,cardHeight});
        rect(target,{left,6},{2,cardHeight},color);
        const std::string name=controllers[i]=="CPU" ? "CPU" : i==0 ? "P1" : "P2";
        text(target,name+"  "+std::to_string(p.score),{left+8,10},color,2);
        // Health is grouped with its player instead of repeated in a bottom panel.
        for (int hp=0;hp<3;++hp)
        {
            const V position{left+164+static_cast<float>(hp)*15,12};
            rect(target,position,{11,9},ink);
            rect(target,position+V{1,1},{9,7},hp<p.health ? color : C(65,83,99));
            if (hp<p.health) rect(target,position+V{2,2},{6,1},white);
        }
        const auto cooldown=[&](Tick until) {
            return until>world.tick() ? (until-world.tick()+ticksPerSecond-1)/ticksPerSecond : 0;
        };
        const auto slide=cooldown(p.slideReady);
        const auto build=cooldown(p.buildReady);
        const auto count=std::count_if(world.walls().begin(),world.walls().end(),
            [i](const auto& wall) { return wall.owner==i; });
        std::string status="SLIDE "+(slide>0 ? std::to_string(slide)+"S" : "OK")+
            " W"+std::to_string(count)+"/3"+(build>0 ? " "+std::to_string(build)+"S" : "");
        if (p.health==0) status="RESPAWN "+std::to_string(cooldown(p.respawnAt))+"S";
        else if (world.tick()<p.stunnedUntil) status="STUNNED";
        else if (world.tick()<p.slideUntil) status="SLIDING / "+std::to_string(p.slideShotsRemaining)+" SHOTS";
        text(target,status,{left+8,29},color,scale);
        const auto& notice=overlay.notices[i];
        std::string caption;
        if (notice.until>world.tick()) caption=noticeText(notice.kind);
        else if (p.buildFeedbackUntil>world.tick()) caption=buildMessage(p.lastBuildStatus);
        else if (overlay.aimLocked[i]) caption="AIM LOCKED";
        if (!caption.empty())
        {
            const float width=static_cast<float>(caption.size()*6*scale);
            const float x=i==0 ? left+8 : left+210-width;
            rect(target,{x-2,cardHeight+10},{width+4,static_cast<float>(scale*7+4)},ink);
            text(target,caption,{x,cardHeight+12},color,scale);
        }
    }
    weatherHud(target,world,scale);
    // Detailed controls and rules remain available on the paused help screen.
    if (scale==1)
        text(target,muted ? "F1 HELP / ESC MENU / MUTED" : "F1 HELP / ESC MENU",
             {8,346},C(148,190,199));
    else if (muted)
        text(target,"MUTE",{144,15},C(148,190,199));
    if (world.result()!=MatchResult::Playing)
    {
        rect(target,{0,0},{640,360},C(13,29,44,180));
        const float left=overlay.uiScale==2 ? 80.0F : 174.0F;
        const float width=overlay.uiScale==2 ? 480.0F : 292.0F;
        panel(target,{left,78},{width,238});
        for (int stripe=0;stripe<5;++stripe)
            rect(target,{left+6,83+static_cast<float>(stripe*2)},{width-12,1},C(60+stripe*22,90+stripe*24,180));
        centered(target,"MATCH COMPLETE",102,blue,overlay.uiScale);
        const auto result=world.result();
        centered(target,result==MatchResult::Draw ? "MATCH DRAW" : result==MatchResult::Player1 ? "BLUE WINS" : "ORANGE WINS",123,white,2);
        centered(target,"BLUE "+std::to_string(world.players()[0].score)+" / ORANGE "+std::to_string(world.players()[1].score),148,blue,overlay.uiScale);
        centered(target,world.remainingTicks()==0 ? "TIME LIMIT REACHED" : "SCORE LIMIT REACHED",168,snow,overlay.uiScale);
        constexpr std::array rows{"REMATCH","MATCH SETUP","ACCESSIBILITY","HOW TO PLAY","TITLE SCREEN"};
        for (int i=0;i<5;++i) menuRow(target,rows[static_cast<std::size_t>(i)],192+static_cast<float>(i)*21,i==overlay.selected,overlay.uiScale);
        centered(target,"A ENTER SELECT / B ESC TITLE",298,blue,overlay.uiScale);
    }
    if (paused && world.result()==MatchResult::Playing)
    {
        rect(target,{0,0},{640,360},C(13,29,44,180));
        panel(target,{overlay.uiScale==2 ? 80.0F : 174.0F,64},{overlay.uiScale==2 ? 480.0F : 292.0F,266});
        centered(target,"SNOW BREAK",78,white,2);
        centered(target,"BOTH PLAYERS PAUSED",101,blue,overlay.uiScale);
        constexpr std::array rows{"RESUME","RESTART MATCH","MATCH SETUP","ACCESSIBILITY","HOW TO PLAY","SWAP CONTROLLERS","TITLE SCREEN"};
        for (int i=0;i<7;++i) menuRow(target,rows[static_cast<std::size_t>(i)],127+static_cast<float>(i)*23,i==overlay.selected,overlay.uiScale);
        centered(target,overlay.uiScale==2 ? "A ENTER SELECT / B RESUME" : "UP DOWN / D-PAD SELECT / A ENTER CONFIRM",292,white,overlay.uiScale);
        centered(target,"START RESUME / Q TITLE",314,blue,overlay.uiScale);
    }
    if (!paused && world.result()==MatchResult::Playing && overlay.waitingForRelease)
    {
        panel(target,{80,140},{480,70});
        centered(target,"RELEASE CONTROLS TO CONTINUE",151,white,overlay.uiScale);
        centered(target,"RELEASE KEYS AND CENTER STICKS",181,blue,overlay.uiScale);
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
        text(target, "SLIDE "+std::to_string(t.slidePresses), {x+10,290}, color);
    }
    panel(target, {8,307}, {624,45});
    text(target, "COLORED DOT RAW / WHITE DOT DEADZONE OUTPUT", {18,315}, white);
    text(target, "COUNTS ARE SINGLE PRESSES / C CLEARS COUNTS", {18,328}, C(148,190,199));
    text(target, "TAB SWAP PADS / F3 OR ESC BACK TO PAUSED MATCH", {18,341}, blue);
}
void SceneRenderer::drawSettings(sf::RenderTarget& target, const Settings& settings,
                                 int selected, std::string_view status) const
{
    const std::string preset=settings.scoreLimit==5 && settings.durationSeconds==180 ? "QUICK / 5 PTS / 3 MIN" :
        settings.scoreLimit==10 && settings.durationSeconds==300 ? "STANDARD / 10 PTS / 5 MIN" : "CUSTOM";
    const std::vector<std::string> rows{
        "MATCH PRESET  "+preset,
        "ARENA  "+std::filesystem::path(settings.map).filename().string(),
        "SCORE LIMIT  "+std::to_string(settings.scoreLimit),
        "MATCH SECONDS  "+std::to_string(settings.durationSeconds),
        "MOVE DEADZONE  "+std::to_string(static_cast<int>(std::round(settings.movementDeadzone*100)))+" PCT",
        "AIM DEADZONE  "+std::to_string(static_cast<int>(std::round(settings.aimDeadzone*100)))+" PCT",
        std::string("ANIMATIONS  ")+(settings.animations ? "ON" : "OFF"),
        "WINDOW SCALE  "+std::to_string(settings.pixelScale),
        std::string("P2 OPPONENT  ")+(settings.opponent==Opponent::Computer ? "COMPUTER" : "HUMAN"),
        std::string("KEYBOARD FIRE  ")+(settings.keyboardAutoFire ? "HOLD OR PRESS" : "PRESS ONLY"),
        std::string("SLIDE BALANCE  ")+(settings.slideBalance==SlideBalance::Tactical ? "TACTICAL / 1 SHOT / 5 SEC" : "CLASSIC / 3 SHOTS / 3 SEC"),
        "AI DIFFICULTY  "+std::string(difficultyName(settings.difficulty)),
        "WEATHER  "+std::string(weatherModeName(settings.weather))};
    if (selected==1 && status=="CHANGES START A NEW MATCH")
    {
        const auto map=std::filesystem::path(settings.map).filename();
        if (map=="snowfort-courtyard.json") status="BUNKERS / COURTYARD / OUTER FLANKS";
        if (map=="split-ridge.json") status="RIDGES / CENTER CROSSING / EDGE ROUTES";
        if (map=="polar-loop.json") status="CENTRAL COVER / SHORTCUT / OUTER LOOP";
    }
    optionsList(target,"MATCH SETUP",rows,selected,settings.uiScale,status,"ENTER A START PLAY / ESC B CANCEL");
}

} // namespace snowstorm
