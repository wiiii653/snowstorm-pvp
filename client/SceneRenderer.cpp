#include "TagLayout.hpp"
#include "snowstorm/simulation/MatchAwards.hpp"
#include "SceneRenderer.hpp"
#include "TrophyRoom.hpp"
#include "ArenaPixels.hpp"
#include "ArenaArt.hpp"
#include "ArcadeEffects.hpp"
#include "BitmapFont.hpp"
#include "InputProjection.hpp"
#include "Controllers.hpp"
#include "TitleEffects.hpp"
#include "MatchHud.hpp"
#include "MenuStyle.hpp"
#include "WeatherRenderer.hpp"
#include "PlayerSprite.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <string_view>
#include <string>
#include <vector>
#include <sstream>

namespace
{
using V = sf::Vector2f;
using C = sf::Color;
using snowstorm::ArenaPixels;
constexpr C ink{28, 43, 65};
constexpr C snow{222, 240, 235};
constexpr C white{245, 253, 244};
constexpr C blue{104, 188, 233};
constexpr C orange{255, 170, 82};
V project(float x, float y, float height = 0)
{
    return {
        std::round(snowstorm::camera::boardLeft + x * snowstorm::camera::xPixelsPerUnit),
        std::round(snowstorm::camera::groundTop + y * snowstorm::camera::yPixelsPerUnit - height)};
}
inline void rect(ArenaPixels& batch,sf::Vector2f p,sf::Vector2f size,sf::Color color)
{
    batch.box(static_cast<int>(std::round(p.x)),static_cast<int>(std::round(p.y)),
              static_cast<int>(std::round(size.x)),static_cast<int>(std::round(size.y)),color);
}
void rect(sf::RenderTarget& target, V pos, V size, C color)
{
    sf::RectangleShape shape(size);
    shape.setPosition({std::round(pos.x), std::round(pos.y)});
    shape.setFillColor(color);
    target.draw(shape);
}

void text(ArenaPixels& target, std::string_view value, V position, C color, int scale = 1, int tracking = 0)
{
    using namespace snowstorm::bitmap;
    for (unsigned char c : value)
    {
        const auto index=c>=32 && c<=126 ? c-32 : c>=1 && c<=4 ? 94+c : '?'-32;
        for (int y=0;y<bodyHeight;++y)
            for (int x=0;x<bodyWidth;++x)
                if (body[index][y] & (16U>>x))
                    target.box(std::lround(position.x)+x*scale,std::lround(position.y)+y*scale,scale,scale,color);
        position.x+=bodyAdvance*scale+tracking;
    }
}
void text(sf::RenderTarget& target, std::string_view value, V position, C color,
          int scale = 1, int tracking = 0)
{
    ArenaPixels pixels;
    text(pixels,value,position,color,scale,tracking);
    pixels.flush(target);
}
void panel(sf::RenderTarget& target, V position, V size)
{
    snowstorm::drawMenuPanel(target,position,size);
}
void menuRow(sf::RenderTarget& target, std::string_view label, float y, bool selected, int scale, int tick)
{
    if (selected) snowstorm::drawMenuSelection(target,{190,y-(scale==1 ? 6.0F : 3.0F)},{260,19},tick);
    text(target,label,{320-static_cast<float>(label.size())*3*scale,y},selected ? C(255,228,138) : white,scale);
}
void shadow(sf::RenderTarget& target, V p, float width)
{
    rect(target, p + V{-width/2-2,-1}, {width+4,4}, C(113,151,178,45));
    rect(target, p + V{-width/2,0}, {width,3}, C(95,136,164,65));
    rect(target, p + V{-width/2+3,1}, {std::max(1.0F,width-6),2}, C(80,118,148,55));
}
void outlined(sf::RenderTarget& target,const sf::Sprite& sprite)
{
    auto edge=sprite;
    for (const V offset : {V{0,-1},V{-1,0},V{0,1},V{1,0}})
    {
        edge.setPosition(sprite.getPosition()+offset);
        edge.setColor(offset.y<0 ? C(176,238,255) : C(28,36,81));
        target.draw(edge);
    }
    target.draw(sprite);
}
float wallRemaining(const snowstorm::SnowWall& wall, snowstorm::Tick tick)
{
    return tick>=wall.expiresAt ? 0.0F : std::min(1.0F,
        static_cast<float>(wall.meltRemaining)/snowstorm::wallMeltCapacity);
}
void snowCap(ArenaPixels& target, V p, int width, float amount, unsigned seed,
             int maxDepth = 6)
{
    if (amount <= 0) return;
    for (int x=0;x<width;++x)
    {
        const unsigned pattern=(static_cast<unsigned>(x/3)*37+seed*13)%11;
        const float profile=.65F+static_cast<float>(pattern)*.035F;
        const float edge=std::min(1.0F,static_cast<float>(std::min(x+1,width-x))*.35F);
        const int depth=static_cast<int>(std::round(amount*maxDepth*profile*edge));
        if (depth==0) continue;
        rect(target,p+V{static_cast<float>(x),1},{1,2},C(128,179,198));
        rect(target,p+V{static_cast<float>(x),static_cast<float>(1-depth)},
             {1,static_cast<float>(depth+1)},C(219,239,236));
        rect(target,p+V{static_cast<float>(x),static_cast<float>(1-depth)},
             {1,1},white);
    }
}
void rainDrips(ArenaPixels& target, V p, int width, float snowAmount,
               const snowstorm::WeatherFeedback& weather, snowstorm::Tick tick, bool effects,
               unsigned seed)
{
    if (!effects || weather.precipitation(snowstorm::WeatherKind::Rain)<.25F || snowAmount<=0)
        return;
    for (unsigned i=0;i<3;++i)
    {
        const auto age=(tick+seed*7+i*19)%39;
        if (age>18) continue;
        const float x=static_cast<float>((seed*11+i*17)%static_cast<unsigned>(std::max(1,width)));
        rect(target,p+V{x,2+static_cast<float>(age*age)*.035F},{1,2},C(174,218,230));
    }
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
void wall(ArenaPixels& target, const snowstorm::SnowWall& w, snowstorm::Tick tick, bool effects,
          const snowstorm::WeatherFeedback& weather, C owner, float pop)
{
    const auto a = project(w.center.x-0.5F,w.center.y-0.5F);
    const auto b = project(w.center.x+0.5F,w.center.y+0.5F);
    const float width=b.x-a.x;
    const C ice{115,181,223}, shade{56,87,154}, seam{85,131,197};
    const float fraction=wallRemaining(w,tick);
    // Even the first course spans the complete footprint. Only the raised
    // profile grows, and the mass meter always shows actual remaining snow.
    const float height=(0.12F+0.88F*fraction)*pop;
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
    for (float x : {a.x+9,b.x-6})
    {
        snowRect({x,a.y-4},{4,1},white);
        snowRect({x,a.y-3},{2,2},C(170,236,255));
        snowRect({x,a.y-2},{1,2},white);
    }
    if (weather.precipitation(snowstorm::WeatherKind::Rain)>.25F)
    {
        snowRect({a.x+1,b.y-3},{width-3,2},C(59,130,191));
        snowRect({a.x+3,b.y-3},{6,1},C(135,226,250));
        snowRect({b.x-9,b.y-2},{4,1},white);
    }
    // Small owner pennant remains visible on all damage states.
    snowRect({a.x+3,a.y-3},{5,7},ink);
    snowRect({a.x+4,a.y-3},{3,5},owner);
    snowRect({a.x+4,a.y-3},{2,1},white);
    const float coating=weather.snow(snowstorm::SnowSurface::Wall,w.id);
    snowCap(target,{a.x,b.y+(a.y-10-b.y)*height},static_cast<int>(width),coating,
            static_cast<unsigned>(w.id),5);
    if (w.health<=2)
    {
        for (const auto offset:std::array<V,5>{{{15,-8},{14,-6},{15,-4},{16,-2},{15,0}}})
        {
            snowRect(a+offset,{2,3},ink);
            snowRect(a+offset+V{2,0},{1,2},white);
        }
        snowRect({a.x+17,a.y-6},{3,1},white);
    }
    if (w.health==1)
    {
        snowRect({b.x-8,a.y-10},{6,4},ink);
        snowRect({b.x-7,a.y-6},{5,2},shade);
        snowRect({a.x+11,a.y+2},{5,2},ink);
        snowRect({a.x+10,a.y+4},{2,3},ink);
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
    rect(target,{a.x-1,b.y+3},{13,4},ink);
    for (int hp=0;hp<3;++hp)
        rect(target,{a.x+static_cast<float>(hp*4),b.y+4},{3,2},hp<w.health ? owner : shade);
    rect(target,{a.x-1,b.y+6},{width+2,3},ink);
    rect(target,{a.x,b.y+7},{std::floor(width*fraction),1},owner);
}
void reticle(sf::RenderTarget& surface,V aim,C color,std::size_t index)
{
    ArenaPixels mesh;
    // Outline the complete symbol first so shallow diagonals stay connected.
    for (int border : {1,0})
    {
        const float pad=static_cast<float>(border);
        const auto mark=[&](int x,int y) {
            rect(mesh,aim+V{x-pad,y-pad},{1+2*pad,1+2*pad},border ? ink : color);
        };
        for (int y=-3;y<=3;++y)
        {
            if (index==0)
            {
                mark(0,y);
                mark(y,0);
                continue;
            }
            const int dx=index==1 ? 3-std::abs(y) : index==2 ? 3 : (y+3)/2;
            mark(-dx,y);
            mark(dx,y);
            if ((index==2 && y==-3) || (index>=2 && y==3))
                for (int x=-dx;x<=dx;++x) mark(x,y);
        }
    }
    rect(mesh,aim,{1,1},index==0 ? white : ink);
    mesh.flush(surface);
}

void objectiveRing(ArenaPixels& target, snowstorm::Vector2 center, C accent, bool preview,
                   float radius=snowstorm::World::hillRadius)
{
    constexpr int segments=144;
    for (int n=0;n<segments;++n)
    {
        if (preview && n%8>=4) continue;
        const float angle=n*6.2831853F/segments;
        const auto point=project(center.x+std::cos(angle)*radius,
                                 center.y+std::sin(angle)*radius);
        rect(target,point-V{2,1},{5,3},ink);
    }
    for (int n=0;n<segments;++n)
    {
        if (preview && n%8>=4) continue;
        const float angle=n*6.2831853F/segments;
        const auto point=project(center.x+std::cos(angle)*radius,
                                 center.y+std::sin(angle)*radius);
        rect(target,point-V{1,0},{3,1},n%12<3 ? white : n%12<6 ? C(238,69,87) : accent);
    }
    if (!preview)
    {
        for (const V axis : {V{1,0},V{-1,0},V{0,1},V{0,-1}})
        {
            const V p=project(center.x+axis.x*radius,center.y+axis.y*radius);
            for (int y=-3;y<=3;++y)
            {
                const float half=3-std::abs(y);
                const float dy=static_cast<float>(y);
                rect(target,p+V{-half,dy},{2*half+1,1},ink);
                if (half>0) rect(target,p+V{1-half,dy},{2*half-1,1},C(255,191,67));
            }
            rect(target,p-V{1,0},{3,1},accent);
            rect(target,p-V{0,1},{1,1},white);
        }
    }
}

constexpr std::array<C,2> flagColors{C(101,221,255),C(255,209,94)};

void drawFlag(ArenaPixels& target, const snowstorm::Flag& flag, std::size_t team)
{
    const auto base=project(flag.home.x,flag.home.y);
    // Keep an empty base labelled even when its flag is away.
    const V badge{base.x,std::min(base.y+3,324.F)};
    rect(target,badge-V{6,0},{13,11},ink);
    text(target,team==0 ? "A" : "B",badge+V{-2,2},flagColors[team]);
    const auto feet=project(flag.position.x,flag.position.y);
    const float height=flag.carrier ? 35 : flag.returnAt ? 16 : 27;
    const V pole{std::clamp(feet.x+(feet.x<590 ? 13 : -32),2.F,618.F),feet.y-height};
    rect(target,pole-V{1,1},{4,height+2},ink);
    rect(target,pole,{2,height},white);
    rect(target,pole+V{2,0},{17,14},ink);
    rect(target,pole+V{3,1},{15,12},flagColors[team]);
    rect(target,pole+V{3,1},{15,2},white);
    rect(target,pole+V{15,4},{3,6},ink);
    text(target,team==0 ? "A" : "B",pole+V{7,4},ink);
}

void gift(ArenaPixels& target, const snowstorm::Present& present, snowstorm::Tick tick,
          bool effects)
{
    const auto feet=project(present.center.x,present.center.y);
    const auto p=feet-V{0,3};
    using snowstorm::PowerUp;
    const auto paint=present.kind==PowerUp::TripleShot ? C(152,78,208) :
                     present.kind==PowerUp::FrostShield ? C(41,143,225) :
                     present.kind==PowerUp::QuickBuild ? C(18,161,117) : C(222,47,85);
    const C silk{255,192,60}, fold{182,87,46}, gleam{255,245,156};
    rect(target,p-V{9,13},{19,16},ink);
    rect(target,p-V{8,8},{16,10},paint);
    rect(target,p+V{5,-8},{3,10},C(37,23,80,120));
    rect(target,p-V{8,5},{16,2},silk);
    rect(target,p-V{8,12},{17,4},paint);
    rect(target,p-V{8,12},{13,1},C(255,224,233));
    rect(target,p-V{8,9},{17,2},C(37,23,80,100));
    rect(target,p-V{3,12},{5,14},fold);
    rect(target,p-V{3,12},{4,14},silk);
    rect(target,p-V{3,12},{1,12},gleam);
    for (float side : {-1.f,1.f})
    {
        const V at=p+V{side*4,-14};
        rect(target,at-V{3,2},{6,4},ink);
        rect(target,at-V{2,2},{4,3},silk);
        rect(target,at-V{1,1},{2,1},fold);
        rect(target,at-V{2,2},{3,1},gleam);
    }
    rect(target,p-V{2,15},{4,4},fold);
    rect(target,p-V{2,15},{3,3},gleam);
    rect(target,p-V{7,11},{2,2},white);
    const auto age=tick-present.spawnedAt;
    if (age<30)
    {
        rect(target,p-V{10,26},{21,9},ink);
        text(target,"NEW",p-V{8,25},C(255,235,167));
    }
    if (effects && age<30)
        for (const float side:{-1.0F,1.0F})
        {
            const V glint=p+V{side*(13+age*.3F),-12-age*.2F};
            rect(target,glint-V{2,0},{5,1},white);
            rect(target,glint-V{0,2},{1,5},white);
        }
}

void snowMass(ArenaPixels& target, V center, int radiusX, int radiusY)
{
    for (int row=-radiusY;row<=radiusY;++row)
    {
        const float normalized=static_cast<float>(row)/static_cast<float>(radiusY);
        const int half=static_cast<int>(std::round(radiusX*std::sqrt(std::max(0.0F,1-normalized*normalized))));
        const float left=center.x-static_cast<float>(half);
        const float y=center.y+static_cast<float>(row);
        rect(target,{left,y},{static_cast<float>(half*2+1),1},C(52,78,128));
        if (half>1)
        {
            rect(target,{left+1,y},{static_cast<float>(half*2-1),1},C(130,181,223));
            rect(target,{left,y},{1,1},C(143,227,247));
            if (row<radiusY-2)
                rect(target,{left+1,y},{static_cast<float>(std::max(1,half*2-4-std::max(0,row/2))),1},C(205,235,255));
            if (row<0 && row>-radiusY+1 && half>3)
                rect(target,{left+2,y},{static_cast<float>(half),1},C(248,251,241));
        }
    }
    rect(target,center+V{-3,2},{2,1},C(198,221,229));
    rect(target,center+V{2,4},{1,1},C(155,192,209));
}

void evergreen(ArenaPixels& target, V p, float snowAmount, unsigned variant, float sway)
{
    const auto pixel=[&](float x,float y,float width,float height,C color) {
        rect(target,p+V{x,y},{width,height},color);
    };
    pixel(-3,-13,6,15,C(62,57,54));
    pixel(-2,-12,2,13,C(129,103,75));
    pixel(1,-8,1,9,C(88,75,63));
    // Overlapping, asymmetric whorls with drooping needle tips and open branch gaps.
    for (int tier=4;tier>=0;--tier)
    {
        if (tier==2) p.x+=sway;
        const float y=-40+static_cast<float>(tier)*6;
        const int cut=static_cast<int>(variant%3);
        const int span=3+tier*3-(tier==0 ? 0 : cut==1 ? tier%2*2 : cut==2 ? 2 : 0);
        for (int row=0;row<10;++row)
        {
            const int width=std::min(span,1+row*(tier+2)/3);
            const float offset=static_cast<float>((variant+static_cast<unsigned>(tier))%3)-1;
            pixel(-static_cast<float>(width)+offset,y+row,static_cast<float>(width*2+1),1,C(16,39,62));
            if (row<7 && width>2) pixel(-width+offset,y+row,1,1,C(135,224,237));
            if (row<8 && width>1)
            {
                pixel(-static_cast<float>(width)+1+offset,y+row,static_cast<float>(width*2-1),1,C(17,85,87));
                pixel(-static_cast<float>(width)+1+offset,y+row,static_cast<float>(width),1,C(29,125,109));
            }
        }
        for (int side=-1;side<=1;side+=2)
        {
            const float reach=static_cast<float>(span-1);
            pixel(side*reach-1,y+8,3,3,C(16,39,62));
            pixel(side*(reach-3)-1,y+6,3,2,C(66,165,127));
            pixel(side*(reach-5),y+9,2,2,C(31,65,65));
            // Bent sprays separate the tiers even after the snow falls off.
            const float length=side*(reach-1);
            const C tips=side<0 ? C(86,186,144) : C(25,119,110);
            pixel(length-1,y+7,3,2,tips);
            pixel(length+side-1,y+9,2,1,tips);
            pixel(length-side*2-1,y+5,3,2,tips);
            if (tier>1)
            {
                pixel(length-side*4-1,y+8,3,3,C(16,39,62));
                pixel(length-side*4,y+7,1,3,tips);
            }
            if (snowAmount>0)
            {
                // Broken snow pillows follow the branches instead of horizontal stripes.
                const float x=side*(reach*.55F)-3+side;
                snowCap(target,p+V{x-1,y+5},8,snowAmount,
                        variant+static_cast<unsigned>(tier*3+side+1),7);
                if (tier>1 && snowAmount>.4F)
                {
                    const float tip=side*(reach-1);
                    pixel(tip-1,y+6,3,2,C(143,197,225));
                    pixel(tip-1,y+5,3,2,white);
                    pixel(tip-side,y+4,2,2,white);
                }
            }
        }
        pixel(-1,y+2,2,4,C(68,164,129));
    }
    pixel(0,-43,1,5,C(40,78,72));
    snowCap(target,p+V{-2,-40},5,snowAmount,variant,5);
}

void arenaProp(ArenaPixels& target, const snowstorm::ArenaObstacle& obstacle,
               snowstorm::Tick tick, bool effects, const snowstorm::WeatherFeedback& weather)
{
    const auto p = project(obstacle.center.x, obstacle.center.y);
    const float coating=weather.snow(snowstorm::SnowSurface::Prop,obstacle.id);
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
        // A holly-trimmed felt hat, striped scarf and small coal features.
        rect(target,p+V{-10,-35},{18,2},C(30,42,51));
        rect(target,p+V{-7,-43},{11,8},C(37,40,78));
        rect(target,p+V{-6,-42},{3,5},C(73,86,138));
        rect(target,p+V{2,-42},{2,7},C(25,36,46));
        rect(target,p+V{-7,-37},{11,2},C(211,43,78));
        rect(target,p+V{-2,-39},{4,2},C(27,128,84));
        rect(target,p+V{1,-41},{2,4},C(75,178,107));
        rect(target,p+V{0,-38},{2,2},C(255,87,71));
        snowCap(target,p+V{-7,-43},11,coating,static_cast<unsigned>(obstacle.id),7);
        snowCap(target,p+V{-10,-35},18,coating*.6F,static_cast<unsigned>(obstacle.id+3),4);
        rainDrips(target,p+V{-10,-35},18,coating,weather,tick,effects,
                  static_cast<unsigned>(obstacle.id));
        rect(target,p+V{-9,-34},{8,1},C(171,201,215));
        for (float x : {-6.f,1.f})
        {
            rect(target,p+V{x,-31},{2,3},ink);
            rect(target,p+V{x,-31},{1,1},white);
            if (winding) rect(target,p+V{x+(x<0 ? 1.f : -1.f),-31},{2,1},ink);
        }
        rect(target,p+V{-7,-28},{2,1},C(243,133,126));
        rect(target,p+V{-5,-26},{1,1},ink);
        rect(target,p+V{2,-26},{1,1},ink);
        rect(target,p+V{-1,-28},{5,2},C(218,74,25));
        rect(target,p+V{3,-28},{3,1},C(255,151,35));
        rect(target,p+V{-3,-25},{1,1},C(92,119,133));
        rect(target,p+V{0,-25},{1,1},C(92,119,133));
        rect(target,p+V{-8,-23},{14,3},C(161,33,66));
        rect(target,p+V{-7,-23},{10,1},C(247,67,81));
        rect(target,p+V{3,-21},{4,10},C(161,33,66));
        rect(target,p+V{3,-20},{1,8},C(240,75,78));
        rect(target,p+V{3,-17},{4,1},C(255,201,87));
        rect(target,p+V{3,-13},{4,1},C(255,201,87));
        rect(target,p+V{3,-11},{1,2},C(161,33,66));
        rect(target,p+V{6,-11},{1,3},C(161,33,66));
        for (int button=0;button<3;++button)
        {
            const V at=p+V{-2+static_cast<float>(button%2),-17+static_cast<float>(button)*6};
            rect(target,at,{3,3},ink);
            rect(target,at,{1,1},C(107,133,143));
        }
        if (winding)
        {
            snowMass(target,p+V{-18,-31},3,3);
            rect(target,p+V{19,-31},{50,9},ink);
            text(target, "LOOK OUT", p+V{20,-30}, orange);
            const auto aim = project(obstacle.reactionTarget.x, obstacle.reactionTarget.y);
            rect(target, aim-V{5,0}, {11,1}, orange);
            rect(target, aim-V{0,4}, {1,9}, orange);
        }

        return;
    }
    float fallen=weather.fallenSnow(obstacle.id);
    if (!effects)
        for (const auto& shower:weather.treeFalls())
            if (shower.id==obstacle.id) fallen+=shower.amount;
    fallen=std::min(1.0F,fallen);
    if (fallen>0)
    {
        snowCap(target,p+V{-18,2},16,fallen,1,6);
        snowCap(target,p+V{2,3},14,fallen,2,7);
        snowCap(target,p+V{-8,5},12,fallen,3,6);
    }
    const float sway=effects ? std::round(std::sin(tick*.065+obstacle.id)*.88) : 0;
    evergreen(target,p,coating,obstacle.id,sway);
    rainDrips(target,p+V{-13,-11},26,coating,weather,tick,effects,
              static_cast<unsigned>(obstacle.id));
    if (effects)
        for (const auto& shower:weather.treeFalls())
        {
            if (shower.id!=obstacle.id || tick<shower.born ||
                tick-shower.born>=snowstorm::TreeSnowFall::lifetime) continue;
            const float fall=static_cast<float>(tick-shower.born)/snowstorm::TreeSnowFall::lifetime;
            const int count=std::clamp(static_cast<int>(std::ceil(7*std::sqrt(shower.amount))),1,7);
            const V size=shower.amount>.2F ? V{3,2} : V{1,1};
            for (int tier=0;tier<5;++tier)
                for (int flake=0;flake<count;++flake)
                {
                    const float side=count==1 ? 0 : static_cast<float>(flake)*6/(count-1)-3;
                    const float startX=side*static_cast<float>(tier+1);
                    const float startY=-36+static_cast<float>(tier*6+flake%3);
                    const float endX=side*5;
                    const float endY=1+static_cast<float>((flake+tier)%4);
                    const V at=p+V{startX+(endX-startX)*fall,
                                    startY+(endY-startY)*fall*fall};
                    rect(target,at+V{0,1},size,C(113,162,185));
                    rect(target,at,size,white);
                }
        }
    if (obstacle.kind == snowstorm::ObstacleKind::BulbedTree)
    {
        rect(target,p+V{sway,-45},{1,5},C(233,197,123));
        rect(target,p+V{sway-2,-43},{5,1},C(233,197,123));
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
                rect(target,p+bulbs[i]-V{1,0},{4,2},color);
                rect(target,p+bulbs[i]-V{0,1},{2,4},color);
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
// Built-in art directions are client-only; custom maps keep the classic palette.
int winterStyle(std::string_view id)
{
    if (id=="snowfort-courtyard") return 1;
    if (id=="split-ridge") return 2;
    if (id=="polar-loop") return 3;
    if (id=="frosty-clearing") return 4;
    if (id=="frosty-crossroads") return 5;
    if (id=="candy-cane-village") return 6;
    if (id=="frozen-harbor") return 7;
    if (id=="workshop-yard") return 8;
    return 0;
}
C winterAccent(int style)
{
    if (style==6) return C(255,144,120);
    if (style==7) return C(75,215,252);
    if (style==8) return C(255,188,61);
    return style==2 ? C(242,199,113) : style==3 ? C(124,224,204) :
           style==4 ? C(222,182,160) : style==5 ? C(182,175,229) : C(255,200,113);
}

// Courtyard decorations share the cover footprint and never imply new collision.
void courtyardGround(ArenaPixels& target, const snowstorm::World& world, int style)
{
    const C accent=winterAccent(style);
    for (const auto& prop : world.obstacles())
    {
        const auto base=project(prop.center.x,prop.center.y);
        // Small wind-packed snow pillows stay beside existing solid props.
        rect(target,base+V{-19,1},{40,3},C(69,105,149,40));
        rect(target,base+V{-17,-1},{34,2},C(248,245,229,160));
        for(int i=0;i<3;++i)
        {
            const V p=base+V{-16+static_cast<float>(i*13),3};
            rect(target,p,{6,1},C(accent.r,accent.g,accent.b,110));
        }
    }
    for (const auto& cover : world.arena().obstacles)
    {
        const auto a = project(cover.minimum.x, cover.minimum.y);
        const auto b = project(cover.maximum.x, cover.maximum.y);
        // Stepped blue cast shadow, then a pale wind-packed drift at the footing.
        rect(target, a+V{5,3}, b-a+V{8,5}, C(74,111,162,26));
        rect(target, a+V{3,2}, b-a+V{5,3}, C(71,107,154,24));
        rect(target, {a.x-3,b.y+1}, {b.x-a.x+7,2}, C(255,249,229,165));
        for (int n=0; n<static_cast<int>(b.x-a.x); n+=18)
        {
            const float x = a.x+static_cast<float>(n);
            rect(target, {x,b.y+5}, {10,1}, C(119,155,187,65));
            rect(target, {x+2,b.y+4}, {7,1}, C(248,249,233,160));
        }
        // Light reflected from the garland onto the drift.
        for (float x=a.x+9; x<b.x-3; x+=18)
        {
            rect(target, {x-7,b.y+1}, {15,4}, C(accent.r,accent.g,accent.b,22));
            rect(target, {x-4,b.y+1}, {9,2}, C(accent.r,accent.g,accent.b,34));
        }
    }
}

void courtyardTrim(ArenaPixels& target, V a, V b, snowstorm::Tick tick, bool effects, int style)
{
    const float width = b.x-a.x;
    // Dark evergreen cable scallops across the front face, below its snowy roof.
    for (int x=2; x<static_cast<int>(width)-2; ++x)
    {
        const int segment = (x-2)%18;
        const float sag = segment<4 || segment>13 ? 0.0F : segment<7 || segment>10 ? 1.0F : 2.0F;
        const V p{a.x+static_cast<float>(x),b.y-10+sag};
        rect(target,p,{1,2},C(16,57,69));
        if (x%3==0) rect(target,p-V{0,1},{2,1},C(27,135,94));
    }
    int bulb=0;
    for (float x=a.x+9; x<b.x-3; x+=18,++bulb)
    {
        const V p{x,b.y-6};
        const bool glint = effects && ((tick/12+static_cast<snowstorm::Tick>(bulb))%8==0);
        const C light = bulb%3==0 ? winterAccent(style) : bulb%3==1 ? C(245,128,125) : C(134,223,211);
        rect(target,p-V{2,2},{5,6},C(34,61,79));
        rect(target,p-V{1,1},{3,4},light);
        rect(target,p,{1,1},C(255,249,219));
        rect(target,p+V{-2,3},{5,1},C(24,43,82));
        rect(target,p+V{-1,-2},{3,1},C(234,172,80));
        rect(target,p+V{-1,-1},{1,3},C(255,251,198));
        if (glint)
        {
            rect(target,p-V{2,0},{5,1},C(255,244,183,165));
            rect(target,p-V{0,2},{1,5},white);
        }
    }
    // A ribbon on each end reads as decoration attached to existing solid ice.
    for (const float x : {a.x+2,b.x-5})
    {
        rect(target,{x,b.y-12},{3,12},style==3 ? C(34,105,109) : style==2 ? C(106,86,61) : C(132,57,78));
        rect(target,{x,b.y-12},{1,12},C(247,69,84));
        rect(target,{x-2,b.y-11},{7,3},C(164,29,60));
        rect(target,{x-2,b.y-12},{2,3},C(248,67,83));
        rect(target,{x+3,b.y-12},{2,3},C(248,67,83));
        rect(target,{x,b.y-11},{3,2},C(255,213,101));
    }
}

void iceFort(ArenaPixels& target, const snowstorm::Obstacle& obstacle, snowstorm::Tick tick, bool effects, int style)
{

    const bool courtyard=style!=0;
    const auto topLeft=project(obstacle.minimum.x,obstacle.minimum.y);
    const auto bottomRight=project(obstacle.maximum.x,obstacle.maximum.y);
    rect(target, topLeft-V{1,13}, bottomRight-topLeft+V{2,14}, ink);
    rect(target, topLeft-V{0,12}, bottomRight-topLeft, C(180,218,224));
    for (float y=obstacle.minimum.y;y<obstacle.maximum.y;y+=1)
        for (float x=obstacle.minimum.x;x<obstacle.maximum.x;x+=1)
        {
            const auto p=project(x,y,12);
            const auto end=project(std::min(x+1,obstacle.maximum.x),std::min(y+1,obstacle.maximum.y),12);
            rect(target,p,end-p,courtyard ? C(116,187,223) : C(185,221,228));
            if (courtyard)
            {
                // Broken diagonal highlights make the roof read as cut blue ice.
                for (int stripe=0; stripe<4; ++stripe)
                {
                    const float inset=static_cast<float>(stripe)*2;
                    if (end.x-p.x>13+inset && end.y-p.y>3+static_cast<float>(stripe))
                        rect(target,p+V{4+inset,2+static_cast<float>(stripe)},
                             {5,1},C(186,232,253));
                }
            }
            rect(target,p,{end.x-p.x,1},white);
            rect(target,p,{1,end.y-p.y},C(228,246,241));
            if (end.x-p.x>8 && end.y-p.y>5)
            {
                rect(target,p+V{3,2},{end.x-p.x-6,2},C(218,240,241));
                rect(target,p+V{5,5},{3,1},C(157,204,219));
            }
        }
    const auto bottom=project(obstacle.minimum.x,obstacle.maximum.y);
    rect(target,bottom-V{0,12},{bottomRight.x-topLeft.x,12},courtyard ? C(56,101,161) : C(107,163,185));
    if (courtyard)
        rect(target,bottom-V{0,2},{bottomRight.x-topLeft.x,2},C(46,84,125));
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
    if (courtyard) courtyardTrim(target,topLeft,bottomRight,tick,effects,style);
}

void fort(sf::RenderTarget& frame,ArenaPixels& target,const sf::Texture& sheet,
          const snowstorm::Obstacle& obstacle,const snowstorm::WeatherFeedback& weather,
          snowstorm::Tick tick,bool effects,int style)
{
    const auto topLeft=project(obstacle.minimum.x,obstacle.minimum.y);
    const auto bottomRight=project(obstacle.maximum.x,obstacle.maximum.y);
    const auto bottom=project(obstacle.minimum.x,obstacle.maximum.y);
    if (!snowstorm::drawThemedCover(frame,target,sheet,style,topLeft,bottomRight))
        iceFort(target,obstacle,tick,effects,style);
    const float coating=weather.snow(snowstorm::SnowSurface::Cover,obstacle.id);
    // Loose powder spreads over the exposed roof, with a thicker lip at its front.
    const int width=static_cast<int>(bottomRight.x-topLeft.x);
    const int depth=static_cast<int>(bottomRight.y-topLeft.y);
    for (int y=0;y<depth;y+=3)
        for (int x=1;x<width-1;x+=5)
        {
            const unsigned pattern=(static_cast<unsigned>(x*17+y*31)+obstacle.id*13)%17;
            if (coating*20<static_cast<float>(pattern+1)) continue;
            rect(target,topLeft+V{static_cast<float>(x),static_cast<float>(y-12)},
                 {static_cast<float>(std::min(5,width-x-1)),2+std::floor(coating)},C(231,245,239));
        }
    snowCap(target,topLeft-V{0,12},width,coating,obstacle.id,5);
    snowCap(target,bottom-V{0,12},width,coating,obstacle.id+7,6);
    rainDrips(target,bottom-V{0,11},width,coating,weather,tick,effects,obstacle.id);
}

} // namespace

namespace snowstorm
{
ResourceManager::ResourceManager(const std::filesystem::path& root)
    : snowfield(root / "terrain/snowfield.png"), arenaCover(root / "sprites/arena_cover.png"),
      standing_{sf::Image(root / "sprites/players.png")},
      sliding_{sf::Image(root / "sprites/players_slide.png")}
{
}

const sf::Texture& ResourceManager::playerTexture(std::size_t slot, const PlayerProfile& profile, bool sliding, bool flash) const
{
    const auto& atlas=sliding ? sliding_ : standing_;
    const auto key=(slot*playerColorIds.size()+profile.colorId)*playerHatIds.size()+profile.hatId;
    auto& texture=flash ? atlas.masks.at(slot) : atlas.variants.at(key);
    if (!texture)
    {
        const auto size=atlas.source.getSize();
        sf::Image image({size.x,size.y/2});
        const auto top=static_cast<unsigned>(slot%2)*image.getSize().y;
        for (unsigned y=0;y<image.getSize().y;++y)
            for (unsigned x=0;x<size.x;++x)
            {
                const auto pixel=atlas.source.getPixel({x,top+y}).toInteger();
                const auto mapped=playerSprite::remapPixel(pixel,slot,profile.colorId,profile.hatId);
                image.setPixel({x,y},sf::Color(flash ? (mapped|0xffffff00U) : mapped));
            }
        texture.emplace(image);
    }
    return *texture;
}

SceneRenderer::SceneRenderer(const ResourceManager& resources) : resources_(resources)
{
}
void SceneRenderer::player(sf::RenderTarget &target, const Player &p, std::size_t index, Tick tick,
                           const PlayerFeedback &feedback, const PlayerProfile& profile) const
{
    // The damage tween peaks for exactly one simulation tick (two frames at 60 Hz).
    const bool whiteFlash=feedback.flash>=1.F;
    const auto base = project(p.position.x, p.position.y);
    const V facing{p.facing.x * camera::xPixelsPerUnit, p.facing.y * camera::yPixelsPerUnit};
    const float length = std::hypot(facing.x, facing.y);
    const auto offset = length > 0 ? facing / length * (2 * feedback.recoil) : V{};
    const V ground{std::round(base.x - offset.x), std::round(base.y - offset.y)};
    if (p.health == 0)
    {
        const Tick elapsed = tick-p.knockedOutAt;
        const int pose = playerSprite::knockoutPose(elapsed*2/3,feedback.animationTick>0);
        const int direction = p.facing.x < 0 ? 3 : 0;
        sf::Sprite fallen(resources_.playerTexture(index,profile,false,whiteFlash),
            sf::IntRect({direction*playerSprite::width,
                         (playerSprite::knockoutFirst+pose)*playerSprite::height},
                        {playerSprite::width,playerSprite::height}));
        fallen.setOrigin({playerSprite::footX,playerSprite::footY});
        fallen.setPosition(base);
        constexpr float punch[]={1.12F,1.25F,1.18F,1.10F,1.05F};
        if (feedback.animationTick && elapsed<std::size(punch))
            fallen.setScale({punch[elapsed],punch[elapsed]});
        outlined(target,fallen);
        return;
    }
    const bool sliding = tick < p.slideUntil;
    if (tick < p.protectedUntil)
    {
        // Corner brackets stay clear of the larger hat and shoulders.
        const float halfWidth = sliding ? 25.0F : 15.0F;
        const float top = sliding ? 40.0F : 37.0F;
        for (const float side : {-1.0F, 1.0F})
        {
            const float x = side * halfWidth;
            rect(target, ground + V{x, -top}, {1, 5}, blue);
            rect(target, ground + V{x + (side < 0 ? 0.0F : -4.0F), -top}, {5, 1}, blue);
            rect(target, ground + V{x, -2}, {1, 5}, blue);
            rect(target, ground + V{x + (side < 0 ? 0.0F : -4.0F), 2}, {5, 1}, blue);
        }
    }
    const int direction =
        std::abs(facing.x) > std::abs(facing.y) ? (facing.x > 0 ? 2 : 3) : (facing.y > 0 ? 0 : 1);
    const int walkFrame = std::clamp(static_cast<int>(feedback.stride * playerSprite::walkFrames),
                                     0, playerSprite::walkFrames - 1);
    int frame = feedback.moving ? walkFrame : playerSprite::idle;
    if (!feedback.moving)
    {
        if (feedback.idleTicks % 72 >= 36)
            frame = playerSprite::breathe;
        if ((feedback.idleTicks + index * 43) % 137 >= 133)
            frame = playerSprite::blink;
    }
    if (feedback.throwTicks > 0)
    {
        const auto remaining = std::min(PlayerFeedback::throwDuration, feedback.throwTicks);
        const int pose = static_cast<int>((PlayerFeedback::throwDuration - remaining) / 3);
        frame = playerSprite::throwFirst + pose * playerSprite::walkFrames +
                (feedback.moving ? walkFrame : 0);
    }
    if (tick < p.stunnedUntil)
        frame = playerSprite::hurt;
    if (tick < p.duckUntil)
    {
        const auto elapsed = World::bulbStunDuration - (p.duckUntil - tick);
        const auto depth = std::min<Tick>(2, std::min(elapsed, p.duckUntil - tick - 1) / 2);
        frame = playerSprite::crouchFirst + static_cast<int>(depth);
    }
    sf::Sprite sprite(resources_.playerTexture(index,profile,false,whiteFlash),
                      sf::IntRect({direction * playerSprite::width,
                                   frame *
                                       playerSprite::height},
                                  {playerSprite::width, playerSprite::height}));
    sprite.setPosition(ground - V{playerSprite::footX, playerSprite::footY});
    if (feedback.moving)
    {
        // A short contact puff follows the planted foot, never a stationary input.
        const float step = static_cast<float>(feedback.animationTick % 5);
        const float side = walkFrame < 4 ? -1.0F : 1.0F;
        rect(target, ground + V{side * (8 + step), 1 + step / 3}, {3, 1}, snow);
        rect(target, ground + V{side * (9 + step), step / 3}, {2, 1}, white);
    }
    if (sliding)
    {
        const V travel{p.slideDirection.x * camera::xPixelsPerUnit,
                       p.slideDirection.y * camera::yPixelsPerUnit};
        constexpr float octantSlope = 0.41421356F;
        const bool sideView = std::abs(travel.y) < std::abs(travel.x) * octantSlope;
        const bool vertical = std::abs(travel.x) < std::abs(travel.y) * octantSlope;
        const int slideDirection = sideView        ? (travel.x > 0 ? 2 : 3)
                                   : vertical     ? (travel.y > 0 ? 0 : 1)
                                   : travel.y > 0 ? (travel.x > 0 ? 4 : 5)
                                                  : (travel.x < 0 ? 6 : 7);
        const int slideFrame = playerSprite::slidePose(feedback.slideTicks,p.slideUntil-tick,
                                                       feedback.animationTick>0);
        sprite.setTexture(resources_.playerTexture(index,profile,true,whiteFlash));
        sprite.setTextureRect(
            sf::IntRect({slideDirection * playerSprite::slideSize,
                         slideFrame *
                             playerSprite::slideSize},
                        {playerSprite::slideSize, playerSprite::slideSize}));
        sprite.setPosition(ground - (sideView ? V{24, 39} : V{24, 24}));
        if (feedback.animationTick > 0)
        {
            const V trail = -travel * 0.15F;
            for (int i = 1; i <= 3; ++i)
            {
                const float drift =
                    static_cast<float>((feedback.animationTick + static_cast<Tick>(i)) % 4);
                rect(target, ground + trail * static_cast<float>(i) + V{-2, drift - 1}, {5, 1},
                     snow);
                rect(target, ground + trail * static_cast<float>(i) + V{1, 1 - drift}, {2, 1},
                     white);
            }
        }
        const float travelLength = std::hypot(travel.x, travel.y);
        if (travelLength > 0)
        {
            const V glint{-travel.y / travelLength * 12, travel.x / travelLength * 12};
            rect(target, ground + glint - V{1, 1}, {3, 1}, blue);
            rect(target, ground - glint - V{1, 1}, {3, 1}, blue);
        }
    }
    if (!whiteFlash)
    {
        const auto tint=static_cast<std::uint8_t>(255-150*feedback.flash);
        sprite.setColor(C(255,tint,tint));
    }
    outlined(target,sprite);
    if (tick < p.stunnedUntil)
    {
        text(target, tick < p.duckUntil ? "OOPS" : "OUCH", ground - V{11, 55}, orange);
        rect(target, ground - V{9, 47}, {18, 2}, ink);
        rect(target, ground - V{9, 47},
             {18 * static_cast<float>(p.stunnedUntil - tick) / World::bulbStunDuration, 2}, orange);
    }
    if (feedback.scorePop > 0)
    {
        auto color = playerAccent(profile);
        color.a = static_cast<std::uint8_t>(255 * std::clamp(feedback.scorePop, 0.0F, 1.0F));
        text(target, "+1", base - V{6, 52 + (1 - feedback.scorePop) * 15}, color, 2);
    }
}

namespace
{
std::string playerLabel(std::size_t slot, const PlayerProfile& profile)
{
    const std::string role="P"+std::to_string(slot+1);
    return profile.name==role ? role : role+" "+profile.name;
}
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
                 int selected, int scale, std::string_view status, std::string_view footer, bool preserveBackground, int tick)
{
    snowstorm::prepareMenuBackground(target,preserveBackground);
    panel(target,{28,18},{584,324});
    snowstorm::drawMenuHeading(target,title,{54,34});
    const int visible=scale==2 ? 7 : 10;
    const int first=std::clamp(selected-visible/2,0,std::max(0,static_cast<int>(rows.size())-visible));
    const int last=std::min(static_cast<int>(rows.size()),first+visible);
    const float spacing=scale==2 ? 25.0F : 19.0F;
    for (int i=first;i<last;++i)
    {
        const float y=70+static_cast<float>(i-first)*spacing;
        if (i==selected) snowstorm::drawMenuSelection(target,{35,y-4},{558,scale==2 ? 21.0F : 16.0F},tick);
        auto value=rows[static_cast<std::size_t>(i)];
        for (auto& c:value) if (c>='a' && c<='z') c=static_cast<char>(c-'a'+'A');
        text(target,value.substr(0,static_cast<std::size_t>(86/scale)),{54,y},i==selected ? C(255,229,138) : white,scale);
    }
    const auto range=std::to_string(first+1)+"-"+std::to_string(last)+"/"+std::to_string(rows.size());
    text(target,range,{592-static_cast<float>(range.size())*6*scale,36},blue,scale);
    centered(target,scale==2 ? "ARROWS / D-PAD SELECT AND CHANGE" : "ARROWS / D-PAD / LEFT STICK SELECT AND CHANGE",264,white,scale);
    centered(target,footer,286,blue,scale);
    centered(target,status.substr(0,static_cast<std::size_t>(88/scale)),318,orange,scale);
}
std::vector<std::string> helpLines(const Settings& settings)
{
    std::vector<std::string> paragraphs;
    for (std::size_t slot=0;slot<settings.playerCount;++slot)
    {
        const auto player="P"+std::to_string(slot+1)+" ";
        if (settings.keyboard(slot))
        {
            const auto& keys=settings.keyboardBindings[slot];
            const auto name=[&](std::size_t action) { return std::string(keyName(keys[action])); };
            paragraphs.push_back(player+"MOVE "+name(0)+"/"+name(1)+"/"+name(2)+"/"+name(3));
            paragraphs.push_back(player+"THROW "+name(4)+" / BUILD "+name(5)+" / SLIDE "+name(6));
            paragraphs.push_back(player+"HOLD "+name(7)+" TO LOCK AIM WHILE MOVING");
        }
        if (settings.type(slot)==Opponent::Human)
        {
            const auto& actions=settings.padBindings[slot];
            paragraphs.push_back(player+"PAD THROW "+padNames(actions[0])+" / BUILD "+padNames(actions[1])+
                                 " / SLIDE "+padNames(actions[2]));
        }
    }
    paragraphs.push_back(settings.keyboardAutoFire ? "HOLD THROW TO FIRE EVERY HALF SECOND" : "KEYBOARD THROW IS PRESS ONLY");
    paragraphs.push_back("FRESH PRESSES CAN SPEND RAPID SLIDE SHOTS");
    paragraphs.push_back("PAD LEFT STICK WALKS / RIGHT STICK AIMS AND AUTO FIRES");
    paragraphs.push_back("PAD A/B/X/Y MEANS CROSS/CIRCLE/SQUARE/TRIANGLE ON PLAYSTATION");
    paragraphs.push_back("ENTER OR A SELECTS / ESC OR B GOES BACK / START PAUSES");
    paragraphs.push_back("F4 ACCESSIBILITY REBINDS CONTROLS AND SETS VOLUME AND UI SIZE");
    paragraphs.push_back("F5 PLAYERS GIVES EACH PLAYER A DIFFERENT OUTFIT COLOUR");
    paragraphs.push_back("RELEASE CONTROLS AFTER START OR RESUME / SHARED KEYBOARDS MAY MISS HELD KEYS");
    paragraphs.push_back("CAPTURE THE FLAG / TEAM A P1 P3 / TEAM B P2 P4 / NO FRIENDLY FIRE");
    paragraphs.push_back("TOUCH THEIR FLAG AND BRING IT TO YOUR BASE WITH YOUR FLAG HOME");
    paragraphs.push_back("KO DROPS THE FLAG / TOUCH YOURS TO RETURN IT OR WAIT TEN SECONDS");
    paragraphs.push_back("THE HUD SHOWS EACH TEAM SCORE AND ITS FLAG AT HOME / CARRIER / RETURN TIME");
    paragraphs.push_back("FREE FOR ALL SCORES ONE POINT PER OPPONENT ELIMINATION");
    paragraphs.push_back("KING OF THE HILL / EARN ONE POINT PER SECOND ALONE IN THE SOLID RING");
    paragraphs.push_back("CONTESTING PAUSES CAPTURE / YOU KEEP PARTIAL PROGRESS / KNOCKOUTS DO NOT SCORE");
    paragraphs.push_back("ON MOVING HILLS THE DASHED RING SHOWS THE NEXT SITE TWO SECONDS BEFORE THE MOVE");
    paragraphs.push_back("PRESENTS DROP EVERY EIGHT SECONDS / WALK OVER ONE TO REPLACE YOUR POWER");
    paragraphs.push_back("GIANT SNOWBALL / TWO WIDER THROWS DEAL TWO DAMAGE");
    paragraphs.push_back("TRIPLE SHOT / YOUR NEXT THROW SPREADS THREE SNOWBALLS");
    paragraphs.push_back("FROST SHIELD / ABSORBS ONE DAMAGING HIT");
    paragraphs.push_back("QUICK BUILD / WALLS RECHARGE IN TWO AND A HALF SECONDS");
    paragraphs.push_back("POWERS EXPIRE AFTER TWELVE SECONDS OR ON KNOCKOUT");
    paragraphs.push_back("WALLS BLOCK BOTH PLAYERS AND SHOTS / THREE HITS DESTROY THEM / CLEAR WEATHER MELTS WALLS IN TWENTY SECONDS");
    paragraphs.push_back("DYNAMIC WEATHER CHANGES EVERY TWENTY SECONDS / F2 ALSO SELECTS FIXED WEATHER");
    paragraphs.push_back("RAIN MELTS WALLS TWICE AS FAST AND LENGTHENS NEW SLIDES TO 1.8 SECONDS");
    paragraphs.push_back("SNOW HALVES WALL MELTING AND SHORTENS NEW SLIDES TO 0.9 SECONDS");
    paragraphs.push_back("BLIZZARD WIND BENDS ALL SNOWBALLS / WATCH THE WIND ARROW / WIND CHANGES EVERY FIVE SECONDS");
    paragraphs.push_back("HUD SKATE OR SLIDE / BRICKS SHOW ACTIVE WALLS OUT OF THREE");
    paragraphs.push_back("OK READY / S SECONDS TO RECHARGE / FILLED SNOWBALLS ARE RAPID SLIDE SHOTS LEFT");
    paragraphs.push_back("SLIDE LOCKS TRAVEL / AIM AND SHOOT WHILE SLIDING");
    paragraphs.push_back("SLIDE ABSORBS OPPONENT SHOTS / SNOWMEN STILL HURT");
    paragraphs.push_back(settings.slideBalance==SlideBalance::Classic ? "CLASSIC THREE RAPID SHOTS / THREE SECOND COOLDOWN" : "TACTICAL ONE RAPID SHOT / FIVE SECOND COOLDOWN");
    paragraphs.push_back("LIT TREE BUMP STUNS YOU AND LEAVES YOU VULNERABLE");
    paragraphs.push_back("SHOOT LIT BULBS TO DUCK / OPPONENT SHOTS PASS OVER YOU");
    paragraphs.push_back("PROVOKED SNOWMEN AIM AT YOUR OLD POSITION / MOVE AWAY");
    if (settings.mode==MatchMode::LastSnowmanStanding)
        paragraphs.push_back("THREE LIVES / LAST SURVIVOR WINS / AT TIME COUNT LIVES THEN KOS");
    else
        paragraphs.push_back("RESPAWN SHIELD LASTS ONE SECOND / THROW OR BUILD ENDS IT");
    paragraphs.push_back("F2 MATCH SETUP: CHOOSE TWO TO FOUR PLAYERS AND EACH SLOT INPUT OR AI LEVEL");
    paragraphs.push_back("P3 AND P4 HUMANS USE PADS / START OR OPTIONS ON AN IDLE PAD JOINS AN OPEN SLOT");
    paragraphs.push_back("F5 OPENS PLAYERS / SAVE NAMES OUTFITS AND CAPS");
    paragraphs.push_back("RETICLES: P1 CROSS / P2 DIAMOND / P3 SQUARE / P4 TRIANGLE");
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
void SceneRenderer::beginMenuFrame(LocalScreen screen, double elapsed, bool focused, bool enabled)
{
    if (screen!=motion_.screen)
    {
        outgoing_=motion_.screen!=LocalScreen::Playing;
        front_=1-front_;
    }
    motion_.update(screen,elapsed,focused,enabled);
    if (screen==LocalScreen::Playing) return; // Never obscure resumed play with an outgoing menu.
    auto& buffer=panels_[front_];
    if (!buffer) buffer.emplace(sf::Vector2u{pixelWidth,pixelHeight});
    buffer->clear(sf::Color::Transparent);
}

sf::RenderTarget& SceneRenderer::menuTarget(sf::RenderTarget& fallback) const
{
    return motion_.screen==LocalScreen::Playing ? fallback : *panels_[front_];
}

void SceneRenderer::finishMenuFrame(sf::RenderTarget& target) const
{
    if (motion_.screen==LocalScreen::Playing) return;
    panels_[front_]->display();
    const int offset=motion_.offset();
    const auto layer=[&](std::size_t index,int dy,int opacity) {
        sf::Sprite sprite(panels_[index]->getTexture());
        sprite.setPosition({0,static_cast<float>(dy)});
        const auto alpha=static_cast<std::uint8_t>(opacity);
        sprite.setColor({alpha,alpha,alpha,alpha});
        // Drawing translucent primitives to transparent black premultiplies RGB.
        target.draw(sprite,sf::BlendMode(sf::BlendMode::Factor::One,sf::BlendMode::Factor::OneMinusSrcAlpha));
    };
    if (outgoing_ && offset) layer(1-front_,offset-18,offset*12);
    layer(front_,offset,255-offset*9);
}

void SceneRenderer::drawTitle(sf::RenderTarget& target, const TitleEffects& effects, bool muted,
                              const Settings& settings, int selected,
                              const std::array<std::string,maxPlayers>& controllers) const
{
    const int scale=settings.uiScale;
    const bool animated=settings.animations;
    target.clear(C(18,27,49));
    effects.drawBackdrop(target,animated);

    // The title's 60 Hz clock drives a catch-and-return volley over the lettering.
    constexpr int halfCycle=120;
    const int time=animated ? static_cast<int>(effects.tick()%(2*halfCycle)) : 0;
    const int phase=time%halfCycle;
    const int thrower=time/halfCycle;
    for (int slot=0;slot<2;++slot)
    {
        const auto& profile=settings.players[static_cast<std::size_t>(slot)];
        const float x=slot==0 ? 80.0F : 560.0F;
        rect(target,{x-34,87},{68,5},C(64,112,159));
        rect(target,{x-28,91},{56,3},C(35,68,106));
        rect(target,{x-32,86},{64,3},snow);
        rect(target,{x-21,89},{42,2},playerAccent(profile));
        int pose=animated && phase%72>=36 ? playerSprite::breathe : playerSprite::idle;
        if (animated && slot==thrower && phase<18)
            pose=playerSprite::throwFirst+(phase/6)*playerSprite::walkFrames;
        if (animated && slot!=thrower && phase>=83 && phase<92)
            pose=playerSprite::blink;
        sf::Sprite sprite(resources_.playerTexture(static_cast<std::size_t>(slot),profile),
            sf::IntRect({(slot==0 ? 2 : 3)*playerSprite::width,
                         pose*playerSprite::height},
                        {playerSprite::width,playerSprite::height}));
        sprite.setScale({2,2});
        sprite.setPosition({x-2*playerSprite::footX,17});
        target.draw(sprite);
    }
    if (animated && phase>=9 && phase<=87)
    {
        const float u=static_cast<float>(phase-9)/78;
        const V p{std::round(100+440*(thrower==0 ? u : 1-u)),std::round(57-196*u*(1-u))};
        rect(target,p-V{5,3},{10,6},blue);
        rect(target,p-V{3,5},{6,10},blue);
        rect(target,p-V{4,3},{8,5},white);
        rect(target,p-V{2,4},{4,7},white);
    }
    effects.drawLogo(target,animated);
    auto& face=menuTarget(target);
    panel(face,{36,104},{568,234});
    rect(face,{176,83},{288,18},C(12,21,49));
    centered(face,settings.mode==MatchMode::CaptureTheFlag ? "CAPTURE THE FLAG" :
             settings.mode==MatchMode::KingOfTheHill ? "KING OF THE HILL" :
             settings.mode==MatchMode::LastSnowmanStanding ? "LAST SNOWMAN STANDING" : "LOCAL SNOWBALL SHOWDOWN",85,C(224,251,255),2);

    if (settings.playerCount==2)
    {
        const std::string choice=settings.opponent==Opponent::Computer ?
            "COMPUTER / "+std::string(difficultyName(settings.difficulty)) : "HUMAN OPPONENT";
        centered(face,choice,112,orange,scale);
        centered(face,"\1 \3 CHANGES OPPONENT",131,snow,scale);
    }
    else
    {
        centered(face,std::to_string(settings.playerCount)+" LOCAL PLAYERS",112,orange,scale);
        centered(face,"F2 CHANGES PLAYER SLOTS",131,snow,scale);
    }
    if (settings.mode==MatchMode::LastSnowmanStanding)
        centered(face,"LAST SNOWMAN STANDING",75,orange);
    for (const int side:{120,520})
    {
        const float left=static_cast<float>(side-51);
        rect(face,{left,182},{102,51},C(133,79,63));
        rect(face,{left+1,183},{100,49},C(17,37,77));
        rect(face,{left+5,182},{92,1},C(255,209,111));
        rect(face,{left+5,231},{92,1},C(220,154,83));
        const auto top=side==120 ? "PRESS" : "F6";
        const auto bottom=side==120 ? "START" : "DEMO";
        const C tint=side==120 ? C(255,221,119) : blue;
        if (side==120 && animated && effects.tick()%90>=65)
        {
            text(face,"\3 A \1",{left+21,200},tint,2);
            continue;
        }
        text(face,top,{left+(side==120 ? 21 : 39),191},tint,2);
        text(face,bottom,{left+(side==120 ? 21 : 27),211},white,2);
    }
    constexpr std::array rows{"PLAY LOCAL","MATCH SETUP","ACCESSIBILITY","HOW TO PLAY","PLAYERS","TUTORIAL","PRACTICE","TROPHY ROOM","QUIT"};
    for (int i=0;i<LocalMenu::titleRows;++i) menuRow(face,rows[static_cast<std::size_t>(i)],148+static_cast<float>(i)*17,i==selected,scale,motion_.tick());
    for (std::size_t slot=0;slot<settings.playerCount;++slot)
    {
        const auto input=settings.type(slot)==Opponent::Computer ? "CPU" :
            !controllers[slot].empty() ? controllers[slot] : settings.keyboard(slot) ? "KEYBOARD" : "NO PAD";
        const auto label="P"+std::to_string(slot+1)+" "+input;
        const float spacing=552.0F/static_cast<float>(settings.playerCount);
        const float x=44+(static_cast<float>(slot)+.5F)*spacing-label.size()*3*scale;
        text(face,label,{x,300},playerAccent(settings.players[slot]),scale);
    }
    centered(face,scale==2 ? "UP DOWN SELECT / ENTER A CONFIRM" :
             "UP DOWN SELECT / ENTER A CONFIRM / F1 HELP / F2 SETUP / F4 OPTIONS / F5 PLAYERS",318,snow,scale);
    rect(face,{146,340},{348,18},C(12,21,49));
    centered(face,muted ? "M SOUND OFF / F6 WATCH DEMO" : "M SOUND ON / F6 WATCH DEMO",scale==2 ? 342 : 346,white,scale);
    if (animated) effects.drawSnow(target);
}
int SceneRenderer::controlsPages(const Settings& settings)
{
    const int perPage=settings.uiScale==2 ? 10 : 12;
    return std::max(1,(static_cast<int>(helpLines(settings).size())+perPage-1)/perPage);
}
void SceneRenderer::drawControls(sf::RenderTarget& target, const Settings& settings, int page,
                                  bool preserveBackground) const
{
    prepareMenuBackground(target,preserveBackground);
    panel(target,{28,18},{584,324});
    drawMenuHeading(target,"HOW TO PLAY",{54,36});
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
void SceneRenderer::drawPlayers(sf::RenderTarget& target, const Settings& draft, std::size_t slot,
                                int selected, const std::optional<std::string>& entry, Tick previewTick,
                                std::string_view status, const Career& career) const
{
    const int scale=draft.uiScale;
    panel(target,{28,18},{584,324});
    drawMenuHeading(target,"PLAYERS",{54,34});
    drawSetupIcons(target,draft);
    text(target,std::to_string(slot+1)+"/4",{540,35},blue,scale);
    const auto& profile=draft.players[slot];
    const auto accent=playerAccent(profile);
    const std::string role="P"+std::to_string(slot+1)+(draft.type(slot)==Opponent::Computer ? " CPU" : "");
    const auto upper=[](std::string_view id) { return sanitizePlayerName(id); };
    const std::array<std::string,8> rows{
        "PLAYER  "+role, "NAME  "+(entry ? *entry : profile.name),
        "COLOR  "+upper(playerColorIds[profile.colorId]), "HAT  "+upper(playerHatIds[profile.hatId]),
        "SAVE PLAYERS","TRAIL  "+upper(trailIds[profile.trailId]),"PODIUM  "+upper(podiumIds[profile.podiumId]),"TROPHY ROOM"};
    for (std::size_t i=0;i<rows.size();++i)
    {
        const float y=70+static_cast<float>(i)*25;
        if (static_cast<int>(i)==selected) drawMenuSelection(target,{41,y-6},{301,25},motion_.tick());
        text(target,rows[i],{60,y},static_cast<int>(i)==selected ? accent : white,scale);
        if (i==1 && entry)
            rect(target,{60+rows[i].size()*6.0F*scale,y+6.0F*scale},{4.0F*scale,2},accent);
        if (i==2)
            for (std::size_t n=0;n<playerColorIds.size();++n)
            {
                const float x=223+static_cast<float>(n)*15;
                if (n==profile.colorId) rect(target,{x-2,y-2},{14,14},white);
                const C swatch((playerSprite::palettes[n][0]<<8)|255);
                const bool locked=n>=6 && !trophies(career)[rewards[n-4].trophy].earned();
                rect(target,{x,y},{10,10},locked ? ink : swatch);
                if (std::any_of(draft.players.begin(),draft.players.end(),[&](const auto& other) {
                    return &other!=&profile && n==other.colorId;
                })) rect(target,{x+1,y+4},{8,2},ink);
            }
    }

    // One slot per page keeps full-length names and native pixels legible at both sizes.
    rect(target,{363,69},{219,110},ink);
    text(target,role,{382,79},accent,scale);
    const bool walk=draft.animations && previewTick%120>=60;
    const int pose=walk ? static_cast<int>((previewTick/4)%playerSprite::walkFrames)
                        : draft.animations && previewTick%60>=36 ? playerSprite::breathe : playerSprite::idle;
    sf::Sprite preview(resources_.playerTexture(slot,profile),
                       sf::IntRect({0,pose*playerSprite::height},{playerSprite::width,playerSprite::height}));
    preview.setScale({2,2});
    preview.setPosition({445,78});
    shadow(target,{473,148},43);
    target.draw(preview);
    text(target,profile.name,{473-profile.name.size()*3.0F*scale,158},accent,scale);
    drawRewardHint(target,career,selected,scale);
    centered(target,entry ? "TYPE NAME / BACKSPACE ERASES" :
             selected==1 ? "LEFT RIGHT PRESETS / ENTER A TYPE" : "UP DOWN SELECT / LEFT RIGHT CHANGE",277,white,scale);
    centered(target,entry ? "ENTER A DONE / ESC B CANCEL" : "START SAVES / ESC B BACK",297,blue,scale);
    centered(target,status,315,orange,scale);
}
void SceneRenderer::drawAccessibility(sf::RenderTarget& target, const Settings& settings, int selected,
                                      std::string_view status, bool preserveBackground, std::size_t resetSlot) const
{
    const std::vector<std::string> rows{
        "MUSIC VOLUME  "+std::to_string(settings.musicVolume)+" PCT",
        "EFFECTS VOLUME  "+std::to_string(settings.effectsVolume)+" PCT",
        std::string("UI SIZE  ")+(settings.uiScale==2 ? "LARGE / 200 PCT" : "STANDARD / 100 PCT"),
        std::string("KEYBOARD FIRE  ")+(settings.keyboardAutoFire ? "HOLD OR PRESS" : "PRESS ONLY"),
        "KEYBOARD BINDINGS / ENTER TO EDIT","CONTROLLER BINDINGS / ENTER TO EDIT",
        std::string("LOCAL MATCH LOG  ")+(settings.matchLog ? "ON" : "OFF"),
        std::string("DISPLAY STYLE  ")+(settings.displayStyle==DisplayStyle::Clean ? "CLEAN" :
            settings.displayStyle==DisplayStyle::CRT ? "CRT" : "ARCADE"),
        std::string("SCREEN SHAKE  ")+(settings.screenShake ? "ON" : "OFF")+
            (settings.animations ? "" : " / ANIMATIONS OFF"),
        std::string("RUMBLE  ")+(settings.rumble==Rumble::Normal ? "NORMAL" : settings.rumble==Rumble::Low ? "LOW" : "OFF"),
        std::string("AUTO REPLAY  ")+(settings.autoReplay ? "ON" : "OFF")+
            (settings.animations ? "" : " / ANIMATIONS OFF"),
        "RESET PROGRESS   < P"+std::to_string(resetSlot+1)+" "+settings.players[resetSlot].name+" >"};
    const bool reset=selected==LocalMenu::accessibilityRows-1;
    if (reset && status=="CHANGES APPLY WHEN SAVED") status="RESET TAKES EFFECT ON CONFIRMATION";
    optionsList(target,"ACCESSIBILITY",rows,selected,settings.uiScale,status,
                reset ? "ENTER A REVIEW RESET / ESC B BACK" : "ENTER A START SAVE / ESC B CANCEL",
                preserveBackground,motion_.tick());
}
void SceneRenderer::drawBindings(sf::RenderTarget& target, const Settings& settings, bool pad, int selected,
                                 bool capturing, std::string_view status, bool preserveBackground) const
{
    std::vector<std::string> rows;
    for (std::size_t p=0;p<(pad ? maxPlayers : 2);++p)
        for (std::size_t a=0;a<(pad ? 3U : 8U);++a)
            rows.push_back("P"+std::to_string(p+1)+" "+std::string(actionLabels[pad ? a+4 : a])+"  "+
                (pad ? padNames(settings.padBindings[p][a]) : std::string(keyName(settings.keyboardBindings[p][a]))));
    rows.push_back("RESTORE DEFAULT BINDINGS");
    optionsList(target,pad ? "PAD BINDINGS" : "KEYBOARD BINDINGS",rows,selected,settings.uiScale,status,
                capturing ? "PRESS CONTROL / ESC CANCEL" : "ENTER A REBIND / ESC B BACK",preserveBackground,motion_.tick());
}

void SceneRenderer::draw(sf::RenderTarget& target, const World& world, bool paused,
                         const std::array<std::string, maxPlayers>& controllers,
                         const std::array<PlayerFeedback,maxPlayers>& feedback,
                         const std::vector<SnowBurst>& bursts, bool effects, bool muted,
                         const std::vector<WallPuddle>& puddles, const PlayOverlay& overlay,
                         const WeatherFeedback& weather) const
{
    const auto view=target.getView();
    if (effects && overlay.screenShake && overlay.particles)
    {
        const auto displacement=overlay.particles->shake(world.tick());
        auto cameraView=view;
        cameraView.move({displacement.x,displacement.y});
        target.setView(cameraView);
    }
    const int style=winterStyle(world.arena().id);
    const auto condition=world.weather().kind;
    target.clear(condition==WeatherKind::Rain ? C(18,30,45) : condition==WeatherKind::Snow ? C(30,46,62) :
                 condition==WeatherKind::Blizzard ? C(19,35,61) : C(18,27,49));
    lighting_.draw(target,resources_.snowfield,world,weather,style,effects);
    drawWeatherGround(target,world,weather,effects);
    ArenaPixels scenery;
    if (style) courtyardGround(scenery,world,style);
    scenery.flush(target);
    std::array<C,maxPlayers> accents{};
    for (std::size_t slot=0;slot<world.players().size();++slot)
        accents[slot]=playerAccent(overlay.players[slot]);
    if (effects) drawImpactLayer(target,world,overlay.particles,bursts,accents);
    if (world.captureTheFlag())
        for (std::size_t team=0;team<2;++team)
        {
            const auto& flag=world.flags()[team];
            objectiveRing(scenery,flag.home,flagColors[team],!flag.atHome(),World::flagRadius);
            if (flag.returnAt) objectiveRing(scenery,flag.position,flagColors[team],false,World::flagRadius);
        }
    if (const auto& hill=world.hill())
    {
        if (world.hillMoveImminent())
            objectiveRing(scenery,hill->next,winterAccent(style),true);
        const auto capturer=hill->capturer();
        const auto color=hill->contested() ? C(239,93,112) :
            capturer ? playerAccent(overlay.players[*capturer]) : winterAccent(style);
        objectiveRing(scenery,hill->center,color,false);
    }
    scenery.flush(target);
    drawPrecipitation(target,world,weather,false,effects);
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
        const bool ready=placement.status==BuildStatus::Ready;
        const C color=ready ? playerAccent(overlay.players[i]) : C(189,100,104);
        const float dash=ready ? 1000.0F : 3.0F;
        for (float x=0;x<b.x-a.x;x+=dash*2)
        {
            const auto length=std::min(dash,b.x-a.x-x);
            rect(target,{a.x+x,a.y},{length,1},color);
            rect(target,{a.x+x,b.y-1},{length,1},color);
        }
        for (float y=0;y<b.y-a.y;y+=dash*2)
        {
            const auto length=std::min(dash,b.y-a.y-y);
            rect(target,{a.x,a.y+y},{1,length},color);
            rect(target,{b.x-1,a.y+y},{1,length},color);
        }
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
    {
        const auto& player=world.players()[i];
        const auto feet=project(player.position.x,player.position.y);
        float depth=feet.y;
        // A fallen sprite must not hide a survivor standing in the same footprint.
        if (player.health)
            for (const auto& other:world.players())
                if (!other.health)
                {
                    const auto delta=project(other.position.x,other.position.y)-feet;
                    if (std::abs(delta.x)<24 && delta.y>=0 && delta.y<24)
                        depth=std::max(depth,feet.y+delta.y+.5F);
                }
        items.push_back({depth,2,i,{}});
    }
    std::stable_sort(items.begin(), items.end(), [](const auto& x, const auto& y) { return x.y < y.y; });
    for (const auto& item : items)
    {
        if (item.kind == 0) fort(target,scenery,resources_.arenaCover,world.arena().obstacles[item.index],weather,world.tick(),effects,style);
        else if (item.kind == 3)
        {
            const auto& w=world.walls()[item.index];
            const float pop=effects && overlay.particles ? overlay.particles->wallScale(w.id,world.tick()) : 1;
            wall(scenery,w,world.tick(),effects,weather,accents[w.owner],pop);
        }
        else if (item.kind == 4) arenaProp(scenery, world.obstacles()[item.index], world.tick(), effects,weather);
        else
        {
            scenery.flush(target);
            player(target, world.players()[item.index], item.index, world.tick(),feedback[item.index],overlay.players[item.index]);
        }
    }
    scenery.flush(target);
    // Keep the brief face-covering reaction readable when a tall tree occludes it.
    for (std::size_t i=0; i<world.players().size(); ++i)
        if (world.players()[i].health > 0 && world.tick() < world.players()[i].stunnedUntil)
            player(target, world.players()[i], i, world.tick(),feedback[i],overlay.players[i]);
    if (world.present()) gift(scenery,*world.present(),world.tick(),effects);
    scenery.flush(target);
    if (effects) drawCombatParticles(target,world,overlay.particles,accents,overlay.players);
    drawArcadeEffects(target, world, bursts, effects, accents);
    if (!effects) for (const auto& impact : world.impacts())
    {
        const auto p = project(impact.position.x, impact.position.y, 8);
        const float spread = 6.F;
        for (const auto offset : std::array<V, 4>{{{-spread,0}, {spread,0}, {0,-spread}, {0,spread}}})
            rect(target, p+offset, {2,2}, white);
    }
    drawPrecipitation(target,world,weather,true,effects);
    if (world.captureTheFlag())
        for (std::size_t team=0;team<2;++team) drawFlag(scenery,world.flags()[team],team);
    scenery.flush(target);
    TagLayout layout;
    if (const auto& hill=world.hill())
    {
        const auto ring=project(hill->center.x,hill->center.y);
        layout.avoid({static_cast<int>(ring.x)-47,static_cast<int>(ring.y)-21,94,42});
    }
    // Reserve room for the notice rail, including score and hill notices.
    layout.avoid({0,76,640,overlay.uiScale==2 ? 22 : 6});
    // Large NEXT HILL ends at y=96. Allow space for the 16-pixel score badges
    // and the two-pixel arena shake before placing any name or respawn tag.
    const bool largeWarning=world.hillMoveImminent() && overlay.uiScale==2;
    const int duelPopupTop=largeWarning ? 98 : 80;
    if (largeWarning) layout.reserveHeader(235,405,98);
    if (world.captureTheFlag()) layout.reserveHeader(230,410,80);
    if (world.players().size()==2)
    {
        if (feedback[0].scorePop>0 || feedback[1].scorePop>0)
            layout.reserveHeader(235,405,duelPopupTop+(feedback[1].scorePop>0 ? 35 : 18));
    }
    else if (std::any_of(feedback.begin(),feedback.end(),[](const auto& cue){ return cue.scorePop>0; }))
        layout.reserveHeader(0,640,96);
    // Place sights and identity labels over weather and airborne powder.
    for (std::size_t i=0;i<world.players().size();++i)
    {
        const auto& p=world.players()[i];
        const V facing{p.facing.x*camera::xPixelsPerUnit,p.facing.y*camera::yPixelsPerUnit};
        const auto length=std::hypot(facing.x,facing.y);
        const auto feet=project(p.position.x,p.position.y);
        const int x=static_cast<int>(feet.x), y=static_cast<int>(feet.y);
        const int half=world.tick()<p.slideUntil ? 25 : 19;
        layout.avoid({x-half,y-36,half*2,40});
        if (world.tick()<p.stunnedUntil || feedback[i].scorePop>0) layout.avoid({x-14,y-67,30,30});
        if (!p.health || world.tick()<p.stunnedUntil || !length) continue;
        const auto aim=project(p.position.x,p.position.y,8)+facing/length*47.F;
        reticle(target,aim,accents[i],i);
        layout.avoid({static_cast<int>(aim.x)-6,static_cast<int>(aim.y)-6,13,13});
    }
    // Give living names first choice. One shared plate binds KO to its
    // respawn timer so they cannot collide or drift to opposite sides.
    const auto drawTag=[&](std::size_t i)
    {
        const auto& p=world.players()[i];

        const auto feet=project(p.position.x,p.position.y);
        const int x=static_cast<int>(feet.x), y=static_cast<int>(feet.y);
        if (!p.health)
        {
            const bool out=world.rules().mode==MatchMode::LastSnowmanStanding && !p.lives;
            const bool ko=effects && world.tick()>=p.knockedOutAt && world.tick()-p.knockedOutAt<24;
            if (out && !ko) return;
            const auto seconds=p.respawnAt>world.tick() ? (p.respawnAt-world.tick()+ticksPerSecond-1)/ticksPerSecond : 0;
            const auto caption="P"+std::to_string(i+1)+(out ? " OUT" : " BACK "+std::to_string(seconds)+"S");
            const int width=static_cast<int>(caption.size())*6+4+(ko ? 17 : 0);
            const auto box=layout.place(x,y,width,11,true);
            const V at{static_cast<float>(box.x),static_cast<float>(box.y)};
            rect(target,at,{static_cast<float>(width),11},ink);
            if (ko)
            {
                rect(target,at,{16,11},C(255,215,119));
                text(target,"KO",at+V{2,2},ink);
            }
            text(target,caption,at+V{ko ? 19.F : 2.F,2},accents[i]);
            return;
        }
        const auto& profile=overlay.players[i];
        const auto label=(world.captureTheFlag() ? flagTeam(i)==0 ? "A " : "B " : "")+playerLabel(i,profile);
        const float half=label.size()*3.0F+2;
        const auto box=layout.place(x,y,std::max(30,static_cast<int>(half*2)),18,false);
        const V base{static_cast<float>(box.x+box.width/2),static_cast<float>(box.y+55)};
        const auto color=playerAccent(profile);
        ArenaPixels badge;
        rect(badge,base-V{half,50},{half*2,9},ink);
        text(badge,label,base-V{half-2,49},color);
        rect(badge, base - V{8, 41}, {17, 4}, ink);
        for (int hp = 0; hp < p.health; ++hp)
            rect(badge, base + V{-7 + static_cast<float>(hp * 5), -40}, {4, 2}, color);
        // Distinct marker counts are readable independently of hue.
        for (std::size_t pip=0;pip<=i;++pip)
        {
            const float width=i==0 ? 13.f : 5.f;
            const V at=base+V{static_cast<float>(pip)*8-static_cast<float>(i)*4-std::floor(width/2),-55};
            rect(badge,at,{width,3},ink);
            rect(badge,at+V{1,1},{width-2,1},color);
            rect(badge,at+V{1,1},{1,1},white);
        }
        if (p.power.kind!=PowerUp::None)
        {
            const auto marker=feet+V{10,-20};
            rect(badge,marker,{9,9},ink);
            text(badge,powerUpName(p.power.kind).substr(0,1),marker+V{2,1},C(255,225,137));
        }
        // Feet markers locate a player even when a tall prop hides the sprite.
        rect(badge,feet-V{15,2},{4,3},ink);
        rect(badge,feet+V{12,-2},{4,3},ink);
        rect(badge, feet - V{15, 1}, {3, 1}, color);
        rect(badge, feet + V{13, -1}, {3, 1}, color);
        badge.flush(target);
    };
    for (bool fallen:{false,true})
        for (std::size_t i=0;i<world.players().size();++i)
            if ((world.players()[i].health==0)==fallen) drawTag(i);
    const bool showNotices=!paused && (!overlay.backgroundOnly || overlay.exhibition) &&
        world.result()==MatchResult::Playing;
    target.setView(view);
    if (overlay.replay) return; // ReplayView supplies the letterbox and compact scores.
    drawMatchHud(target,world,controllers,overlay,effects,muted,showNotices,resources_,feedback);
    if (effects && showNotices) drawScoreSparks(target,world,feedback);
    if (!overlay.backgroundOnly && !paused && world.result()==MatchResult::Playing &&
        overlay.introCount==0 && !overlay.waitingForRelease)
        for (std::size_t slot=0;slot<world.players().size();++slot)
            if (feedback[slot].scorePop>0)
            {
                constexpr std::array<float,maxPlayers> compactCenters{61,178,462,579};
                const bool duel=world.players().size()==2;
                const float center=duel ? 320.0F : compactCenters[slot];
                const float y=duel ? duelPopupTop+static_cast<float>(slot)*17 : 78.0F;
                const auto label=duel ? overlay.players[slot].name+" SCORES" :
                    "P"+std::to_string(slot+1);
                const float width=static_cast<float>(label.size()*6+34);
                rect(target,{center-width/2,y},{width,16},ink);
                text(target,label,{center-width/2+4,y+4},accents[slot]);
                text(target,"+1",{center+width/2-26,y+1},C(255,218,108),2);
            }
    if (!overlay.backgroundOnly && !paused && !overlay.waitingForRelease && overlay.introCount>0)
    {
        const bool duel=world.players().size()==2;
        const bool wide=!duel && overlay.uiScale==2;
        panel(target,wide ? V{12,105} : V{52,105},wide ? V{616,164} : V{536,150});
        const std::string_view heading=world.captureTheFlag() ? "CAPTURE THE FLAG" :
            world.hill() ? "KING OF THE HILL" :
            world.rules().mode==MatchMode::LastSnowmanStanding ? "LAST SNOWMAN STANDING" : "SNOWBALL SHOWDOWN";
        drawMenuHeading(target,heading,{320-9.0F*heading.size(),116},2);
        for (std::size_t slot=0;slot<world.players().size();++slot)
        {
            const auto& profile=overlay.players[slot];
            sf::Sprite portrait(resources_.playerTexture(slot,profile),sf::IntRect({0,
                playerSprite::idle*playerSprite::height},
                {playerSprite::width,playerSprite::height}));
            portrait.setScale({2,2});
            constexpr std::array<float,maxPlayers> centers{110,201,439,530};
            constexpr std::array<float,maxPlayers> wideCenters{81,196,444,559};
            const float x=duel ? (slot==0 ? 176.0F : 464.0F) : wide ? wideCenters[slot] : centers[slot];
            const int scale=duel ? 2 : overlay.uiScale;
            if (world.captureTheFlag())
                text(target,flagTeam(slot)==0 ? "TEAM A" : "TEAM B",{x-18,137},flagColors[flagTeam(slot)]);
            portrait.setPosition({x-28,146});
            target.draw(portrait);
            const auto label=wide ? "P"+std::to_string(slot+1) : playerLabel(slot,profile);
            text(target,label,{x-label.size()*3*scale,224},playerAccent(profile),scale);
            if (wide && label!=profile.name)
                text(target,profile.name,{x-profile.name.size()*5.5F,242},white,2,-1);
        }
        const bool go=overlay.introRemaining>0 && overlay.introRemaining<=0.3;
        const auto stamp=go ? "GO" : std::to_string(overlay.introCount);
        const double age=(go ? 0.3 : overlay.introCount)-overlay.introRemaining;
        const int bounce=!effects ? 0 : age<0.08 ? -6 : age<0.16 ? 3 : age<0.23 ? -1 : 0;
        drawMenuHeading(target,stamp,{320-36.0F*stamp.size(),148.0F+bounce},8);
        centered(target,go ? "PLAY" : "GET READY",224,snow,2);
    }
    auto& face=menuTarget(target);
    if (!overlay.backgroundOnly && world.result()!=MatchResult::Playing)
    {
        drawMenuScrim(face);
        const int scale=overlay.uiScale;
        panel(face,{22,10},{596,340});
        if (overlay.toast.empty()) drawMenuHeading(face,"MATCH COMPLETE",{194,28},2);
        else
        {
            rect(face,{100,23},{440,24},C(111,47,63));
            rect(face,{100,23},{440,2},C(255,212,105));
            centered(face,overlay.toast,28,C(255,236,154),2);
        }
        const auto result=world.result();
        const bool survival=world.rules().mode==MatchMode::LastSnowmanStanding;
        const auto reason=[&]() -> std::string_view {
            switch (world.endReason())
            {
            case MatchEnd::LastSurvivor: return "LAST SURVIVOR";
            case MatchEnd::NoSurvivors: return "NO SURVIVORS";
            case MatchEnd::ScoreLimit: return "SCORE LIMIT REACHED";
            default: return "TIME LIMIT REACHED";
            }
        };
        if (hasTeamWinner(result))
        {
            const auto team=result==MatchResult::TeamA ? 0U : 1U;
            for (std::size_t i=team;i<world.players().size();i+=2)
                drawPodium(face,overlay.players[i].podiumId,{i<2 ? 103.F : 537.F,72});
            centered(face,team==0 ? "TEAM A WINS" : "TEAM B WINS",54,flagColors[team],2);
        }
        else if (hasWinner(result))
        {
            const auto winner=winnerSlot(result);
            const auto& profile=overlay.players[winner];
            sf::Sprite champion(resources_.playerTexture(winner,profile),sf::IntRect({0,
                (playerSprite::victoryFirst+
                 playerSprite::victoryPose(overlay.victoryTick,effects))*playerSprite::height},
                {playerSprite::width,playerSprite::height}));
            rect(face,{83,88},{40,5},C(232,175,72));
            champion.setPosition({89,53});
            face.draw(champion);
            drawPodium(face,profile.podiumId,{103,47});
            centered(face,playerLabel(winner,profile)+" WINS",54,accents[winner],2);
        }
        else centered(face,"MATCH DRAW",54,white,2);
        if (overlay.tutorial)
        {
            int stars=0;
            for (int mask=overlay.tutorialStars;mask;mask>>=1) stars+=mask&1;
            centered(face,"TUTORIAL / "+std::to_string(stars)+" OF 8 STARS",76,blue,scale);
        }
        else centered(face,reason(),76,blue,scale);
        centered(face,world.captureTheFlag() ? "CAPTURE THE FLAG / A "+std::to_string(world.teamScore(0))+
                 "   B "+std::to_string(world.teamScore(1)) :
                 survival ? "LAST SNOWMAN STANDING" :
                 world.hill() && overlay.practice ? "KING OF THE HILL / PRACTICE" :
                 world.hill() ? "KING OF THE HILL / FIRST TO "+std::to_string(world.rules().scoreLimit) : "FREE FOR ALL",94,snow,scale);

        rect(face,{34,111},{572,112},C(10,21,45));
        using RecapRow=std::array<std::string,9>;
        std::array<RecapRow,maxPlayers+1> table;
        table[0]={"PLAYER",survival ? "LIFE" : world.captureTheFlag() ? "CAP" : "PTS","HITS","ACC","KO","WALL","DODGE","GIFT",
                  survival ? "TIME" : world.hill() ? "HILL" : world.captureTheFlag() ? "TEAM" : ""};
        for (std::size_t slot=0;slot<world.players().size();++slot)
        {
            const auto& player=world.players()[slot];
            const auto& stat=world.stats().players[slot];
            const auto timeTicks=survival ? stat.survivalTicks : stat.captureTicks;
            const auto seconds=std::to_string(timeTicks/ticksPerSecond)+"."+
                std::to_string((timeTicks%ticksPerSecond)*10/ticksPerSecond);
            table[slot+1]={
                playerLabel(slot,overlay.players[slot]),
                std::to_string(survival ? player.lives : player.score),
                std::to_string(stat.hits)+"/"+std::to_string(stat.throws),
                std::to_string(static_cast<unsigned>(stat.accuracy()*100+.5))+"%",
                std::to_string(stat.knockouts)+"/"+std::to_string(stat.knockedOut),
                std::to_string(stat.walls),std::to_string(stat.dodges),std::to_string(stat.presents()),
                survival || world.hill() ? seconds : world.captureTheFlag() ? flagTeam(slot)==0 ? "A" : "B" : ""};
        }
        // Measure once for the whole table. Large glyphs are ten pixels wide,
        // so an eleven-pixel advance still leaves a clear pixel between them.
        std::array<std::size_t,9> widths{};
        for (const auto& row:table)
            for (std::size_t col=0;col<widths.size();++col)
                widths[col]=std::max(widths[col],row[col].size());
        constexpr int available=550;
        const int chars=std::accumulate(widths.begin(),widths.end(),0);
        const int gaps=static_cast<int>(widths.size())-1;
        const int size=scale==2 && chars*11+gaps*2<=available ? 2 : 1;
        const int advance=size==2 ? 11 : 6;
        const float gap=static_cast<float>(available-chars*advance)/gaps;
        for (std::size_t row=0;row<=world.players().size();++row)
        {
            const bool duel=world.players().size()==2;
            const float top=113+21.0F*row+(duel && row ? 8+18*(row-1) : 0);
            if (row)
            {
                const auto color=accents[row-1];
                rect(face,{36,top},{568,19},C(30,51,87));
                rect(face,{36,top},{4,19},color);
                rect(face,{40,top},{564,1},C(61,94,136));
                rect(face,{600,top+1},{4,17},color);
                for (std::size_t mark=0;mark<row;++mark)
                    rect(face,{42,top+2+4.0F*mark},{3,2},color);
            }
            float left=48;
            for (std::size_t col=0;col<widths.size();++col)
            {
                const auto& value=table[row][col];
                const float x=left+(col==0 ? 0 : (widths[col]-value.size())*advance*0.5F);
                const auto color=row==0 ? blue : col==0 ? accents[row-1] : white;
                text(face,value,{x,top+(size==2 ? 3 : 6)},color,size,advance-6*size);
                left+=widths[col]*advance+gap;
            }
        }
        centered(face,survival ? "HITS/THROWS   KO/KO TAKEN   SURVIVAL SECONDS" :
                 world.hill() ? "HITS/THROWS   KO/KO TAKEN   HILL SECONDS" :
                 "HITS/THROWS   KO/KO TAKEN",220,blue,scale);
        const std::array rows{"REMATCH","REPLAY",overlay.practice ? "PRACTICE SETUP" : "MATCH SETUP","ACCESSIBILITY","HOW TO PLAY","TITLE SCREEN"};
        for (std::size_t i=0;i<rows.size();++i)
        {
            const float y=239+17.0F*i;
            const bool focus=static_cast<int>(i)==overlay.selected;
            if (focus) drawMenuSelection(face,{36,y-3},{222,17},motion_.tick());
            text(face,rows[i],{54,y},focus ? blue : white,scale);
        }
        const auto awards=matchAwards(world);
        if (!awards.empty())
        {
            text(face,"MATCH AWARDS",{310,239},C(255,222,139),scale);
            for (std::size_t i=0;i<awards.size();++i)
            {
                const auto& award=awards[i];
                const auto label=std::string(award.title)+" / P"+std::to_string(award.slot+1);
                const float y=256+20.0F*i;
                rect(face,{284,y},{295,18},C(123,36,67));
                rect(face,{280,y+4},{303,10},C(168,55,72));
                rect(face,{289,y},{285,18},C(93,30,61));
                rect(face,{289,y},{285,1},C(249,183,91));
                rect(face,{295,y+4},{10,10},C(255,178,53));
                rect(face,{297,y+5},{6,5},C(255,246,170));
                text(face,label,{310,y+(scale==2 ? 2 : 5)},white,scale);
            }
        }
        text(face,"ENTER A SELECT / ESC B TITLE",{264,320},blue,scale);

    }
    if (!overlay.backgroundOnly && paused && world.result()==MatchResult::Playing)
    {
        drawMenuScrim(face);
        panel(face,{overlay.uiScale==2 ? 80.0F : 174.0F,58},{overlay.uiScale==2 ? 480.0F : 292.0F,280});
        drawMenuHeading(face,"SNOW BREAK",{230,78});
        centered(face,world.players().size()==2 ? "BOTH PLAYERS PAUSED" : "ALL PLAYERS PAUSED",101,blue,overlay.uiScale);
        std::array rows{"RESUME","RESTART MATCH","MATCH SETUP","ACCESSIBILITY","HOW TO PLAY","SWAP CONTROLLERS","TITLE SCREEN"};
        if (overlay.practice) rows[2]="PRACTICE SETUP";
        if (overlay.tutorial)
        {
            rows[1]="RETRY LESSON";
            rows[2]="SKIP LESSON";
            rows[5]="PREVIOUS LESSON";
        }
        for (int i=0;i<7;++i) menuRow(face,rows[static_cast<std::size_t>(i)],127+static_cast<float>(i)*23,i==overlay.selected,overlay.uiScale,motion_.tick());
        centered(face,overlay.uiScale==2 ? "A ENTER SELECT / B RESUME" : "UP DOWN / D-PAD SELECT / A ENTER CONFIRM",292,white,overlay.uiScale);
        centered(face,"START RESUME / Q TITLE",311,blue,overlay.uiScale);
    }
    if (!overlay.backgroundOnly && !paused && world.result()==MatchResult::Playing && overlay.waitingForRelease)
    {
        panel(target,{40,140},{560,70});
        drawMenuHeading(target,"RELEASE CONTROLS TO CONTINUE",
                        {68,151},2);
        centered(target,"RELEASE KEYS AND CENTER STICKS",181,blue,overlay.uiScale);
    }
}

void SceneRenderer::drawControllerTest(sf::RenderTarget& target, const ControllerFrame& frame,
                                      const std::array<std::string, maxPlayers>& labels,
                                      const std::array<std::string, maxPlayers>& names, bool preserveBackground,
                                      std::size_t firstSlot) const
{
    prepareMenuBackground(target,preserveBackground);
    panel(target, {8,5}, {624,32});
    drawMenuHeading(target,"CONTROLLER CHECK",{18,13});
    text(target, "MATCH IS PAUSED", {524,18}, blue);
    const auto percent = [](float value) { return std::to_string(static_cast<int>(std::round(value*100))); };
    for (std::size_t i=firstSlot;i<firstSlot+2;++i)
    {
        const float x = i == firstSlot ? 10.0F : 328.0F;
        const auto color = i == firstSlot ? blue : orange;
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
    text(target, "LEFT RIGHT PAGE / TAB SWAP / F3 OR ESC BACK", {18,341}, blue);
}
void SceneRenderer::drawTrainingMenu(sf::RenderTarget& target, bool offer, const Settings& draft,
                                     int selected, std::string_view status) const
{
    const int scale=draft.uiScale;
    if (offer)
    {
        panel(target,{55,80},{530,200});
        drawMenuHeading(target,"SNOW SCHOOL",{221,100});
        centered(target,"FIRST TIME ON THE SNOW?",139,white,scale);
        centered(target,"7 DRILLS AND A 60 SECOND DUEL",162,blue,scale);
        menuRow(target,"TUTORIAL",198,selected==0,scale,motion_.tick());
        menuRow(target,"MAYBE LATER",224,selected==1,scale,motion_.tick());
        centered(target,"ENTER A SELECT / ESC B SKIP",251,blue,scale);
        return;
    }
    const std::string mode=draft.mode==MatchMode::FreeForAll ? "FREE FOR ALL" :
        draft.mode==MatchMode::KingOfTheHill ? "KING OF THE HILL" :
        draft.mode==MatchMode::CaptureTheFlag ? "CAPTURE THE FLAG" : "LAST SNOWMAN STANDING";
    if (draft.mode==MatchMode::CaptureTheFlag && status=="NO SCORE LIMIT / STARTS A NEW ROUND")
        status=draft.playerCount==2 ? "A P1 / B P2 / NO SCORE LIMIT" :
            draft.playerCount==3 ? "A P1 P3 / B P2 / NO SCORE LIMIT" : "A P1 P3 / B P2 P4 / NO SCORE LIMIT";
    optionsList(target,"PRACTICE",{"BOTS  "+std::to_string(draft.playerCount-1),
        "DIFFICULTY  "+std::string(difficultyName(draft.difficulty)),
        "ARENA  "+draft.map,"MODE  "+mode},selected,scale,status,
        "ENTER A START ROUND / ESC B BACK",true,motion_.tick());
}

void SceneRenderer::drawSettings(sf::RenderTarget& target, const Settings& settings,
                                 int selected, std::string_view status, bool preserveBackground,
                                 const std::array<std::string,maxPlayers>& controllers, const ArenaList& previews) const
{
    const bool flags=settings.mode==MatchMode::CaptureTheFlag;
    const auto slotLabel=[&](std::size_t slot) {
        const auto prefix="P"+std::to_string(slot+1)+(flags ? flagTeam(slot)==0 ? " TEAM A  " : " TEAM B  " : "  ");
        if (slot>=settings.playerCount) return prefix+"INACTIVE";
        if (settings.type(slot)==Opponent::Computer) return prefix+"CPU "+std::string(difficultyName(settings.aiLevel(slot)));
        if (settings.keyboard(slot)) return prefix+"HUMAN / KEYBOARD";
        if (controllers[slot].empty()) return prefix+"NO PAD / PRESS START TO JOIN";
        return prefix+"HUMAN / "+controllers[slot];
    };
    const bool survival=settings.mode==MatchMode::LastSnowmanStanding;
    const auto selectedPreset=matchPreset(settings);
    std::string preset="CUSTOM";
    if (selectedPreset!=MatchPreset::Custom)
    {
        preset=selectedPreset==MatchPreset::Quick ? "QUICK / " : "STANDARD / ";
        if (!survival) preset+=std::to_string(settings.scoreLimit)+(flags ? " FLAGS / " : " PTS / ");
        preset+=std::to_string(settings.durationSeconds/60)+" MIN";
    }
    std::vector<std::string> rows{
        std::string("MODE  ")+(flags ? "CAPTURE THE FLAG" : survival ? "LAST SNOWMAN STANDING" : settings.mode==MatchMode::KingOfTheHill ? "KING OF THE HILL" : "FREE FOR ALL"),
        "MATCH PRESET  "+preset,
        "ARENA  "+std::filesystem::path(settings.map).filename().string(),
        (flags ? "CAPTURE LIMIT  " : "SCORE LIMIT  ")+std::to_string(settings.scoreLimit),
        "MATCH SECONDS  "+std::to_string(settings.durationSeconds),
        "PLAYER COUNT  "+std::to_string(settings.playerCount),
        slotLabel(0),slotLabel(1),slotLabel(2),slotLabel(3),
        std::string("PRESENT DROPS  ")+(settings.presentDrops.value_or(settings.mode==MatchMode::KingOfTheHill) ? "ON" : "OFF"),
        "WEATHER  "+std::string(weatherModeName(settings.weather)),
        std::string("SLIDE BALANCE  ")+(settings.slideBalance==SlideBalance::Tactical ? "TACTICAL / 1 SHOT / 5 SEC" : "CLASSIC / 3 SHOTS / 3 SEC"),
        std::string("KEYBOARD FIRE  ")+(settings.keyboardAutoFire ? "HOLD OR PRESS" : "PRESS ONLY"),
        "MOVE DEADZONE  "+std::to_string(static_cast<int>(std::round(settings.movementDeadzone*100)))+" PCT",
        "AIM DEADZONE  "+std::to_string(static_cast<int>(std::round(settings.aimDeadzone*100)))+" PCT",
        std::string("ANIMATIONS  ")+(settings.animations ? "ON" : "OFF"),
        "WINDOW SCALE  "+std::to_string(settings.pixelScale),
        "PLAYERS / EDIT PROFILES"};
    if (survival) rows.erase(rows.begin()+static_cast<int>(SetupRow::Score));
    const auto row=setupRow(selected,settings.mode);
    if (row==SetupRow::Mode && status=="CHANGES START A NEW MATCH")
    {
        if (settings.mode==MatchMode::KingOfTheHill) status="HOLD THE RING ALONE / 1 POINT PER SECOND";
        else if (flags) status="STEAL THEIR FLAG / SCORE WITH YOURS HOME";
        else if (survival) status="THREE LIVES / LIVES THEN KOS AT TIME";
        else status="KNOCK OUT OPPONENTS TO SCORE";
    }
    if (flags && row==SetupRow::PlayerCount && status=="CHANGES START A NEW MATCH")
        status=settings.playerCount==3 ? "2 VS 1 / P1 AND P3 AGAINST P2" :
            settings.playerCount==4 ? "2 VS 2 / P1 AND P3 AGAINST P2 AND P4" : "1 VS 1 / P1 AGAINST P2";
    if (row==SetupRow::Arena)
    {
        prepareMenuBackground(target,preserveBackground);
        drawArenaList(target,previews,settings,status,motion_.tick());
        return;
    }
    const bool playersRow=row==SetupRow::Players;
    optionsList(target,"MATCH SETUP",rows,selected,settings.uiScale,
                playersRow && status!="PLAYERS SAVED" ? "PROFILE SAVES KEEP MATCH PROGRESS" : status,
                playersRow ? "ENTER A EDIT / START PLAY / ESC B BACK" : "ENTER A START PLAY / ESC B CANCEL",preserveBackground,motion_.tick());
    drawSetupIcons(target,settings);
}

} // namespace snowstorm
