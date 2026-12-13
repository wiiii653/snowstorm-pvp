#include "Lighting.hpp"
#include "ArenaPixels.hpp"
#include "InputProjection.hpp"
#include "SnowDither.hpp"
#include <algorithm>
#include <utility>
#include <cmath>

namespace snowstorm
{
namespace
{
using C = sf::Color;
using Point = sf::Vector2i;
constexpr int head = static_cast<int>(camera::actorHeadroom);
constexpr int top = static_cast<int>(camera::boardTop);
constexpr int width = static_cast<int>(camera::boardWidth);
constexpr int height = static_cast<int>(camera::boardHeight);

struct Mood
{
    C tint, shade, sky;
};
// Indexed by winterStyle. Keep the original map tints over the new snow.
constexpr Mood moods[] = {
    {{239,248,246,105},{39,61,103,30},{123,161,190}}, // custom daylight
    {{183,210,237,65},{38,55,142,52},{89,123,195}},   // courtyard blue hour
    {{160,184,226,80},{56,39,120,56},{156,121,188}},  // ridge twilight
    {{163,218,220,75},{22,36,111,85},{43,76,138}},    // polar night
    {{244,224,208,70},{78,100,169,25},{240,164,162}}, // clearing dawn
    {{205,200,233,75},{116,68,124,39},{255,177,104}}, // crossroads sunset
    {{255,198,200,94},{101,44,114,64},{238,105,127}}, // village evening
    {{134,226,255,124},{31,80,159,46},{112,203,240}}, // harbor dawn
    {{255,223,142,107},{150,76,45,33},{255,188,80}}   // workshop lamps
};

Point project(Vector2 p)
{
    return {static_cast<int>(std::round(p.x*camera::xPixelsPerUnit)),
            head+static_cast<int>(std::round(p.y*camera::yPixelsPerUnit))};
}

C mix(C a, C b, int amount)
{
    const auto channel = [amount](int x,int y) { return (x*(255-amount)+y*amount)/255; };
    return C(channel(a.r,b.r),channel(a.g,b.g),channel(a.b,b.b));
}

void paint(sf::Image& image, int x, int y, C color, int alpha=255)
{
    const sf::Vector2u p{static_cast<unsigned>(x),static_cast<unsigned>(y)};
    if (p.x>=image.getSize().x || p.y>=image.getSize().y) return;
    if (alpha<255)
    {
        const auto under=image.getPixel(p);
        if (under.a==0) color.a=static_cast<std::uint8_t>(alpha);
        else color=mix(under,color,alpha);
    }
    image.setPixel(p,color);
}

void glow(sf::Image& image, int x, int y, int rx, int ry, int strength)
{
    for (int j=-ry; j<=ry; ++j)
        for (int i=-rx; i<=rx; ++i)
        {
            const float light=1.f-float(i*i)/(rx*rx)-float(j*j)/(ry*ry);
            if (light<=0) continue;
            const int band=static_cast<int>(light*light*5+snowDither(x+i,y+j)/16.f);
            if (band) paint(image,x+i,y+j,C(255,195,86),strength*band/5);
        }
}

// Northern headroom only. The bank is also used in front of the title forest.
void bank(sf::Image& image, C sky, bool title=false)
{
    const auto box=[&](int x,int y,int w,int h,C c) {
        for (int j=y; j<y+h; ++j)
            for (int i=x; i<x+w; ++i) paint(image,i,j,c);
    };
    for (int x=0;x<width;++x)
        for (int y=title ? 19 : 0;y<head;++y)
            paint(image,x,y,mix(C(36,47,105),sky,std::min(255,(y*8+snowDither(x,y))/32*32)));
    for (int layer=0;layer<2;++layer)
        for (int n=0;n<65;++n)
        {
            const int x=n*10+(n*17)%9-4;
            const int h=9+(n*31+layer*7)%16;
            const int tip=25+layer*3-h;
            const C pine=layer ? C(26,56,86) : mix(sky,C(31,49,100),155);
            for (int row=0;row<h;++row)
            {
                const int r=row/5+(row%6)/2;
                box(x-r,tip+row,2*r+1,1,pine);
                if (layer && row%6==2) box(x-r,tip+row,r+1,1,C(111,164,201));
            }
        }
    for (int y:{20,26})
    {
        box(0,y,width,4,C(39,44,74));
        box(0,y+1,width,1,C(146,82,69));
        box(0,y,width,1,C(180,219,247));
    }
    for (int x=16;x<width;x+=32)
    {
        box(x-3,16,7,16,C(34,40,67));
        box(x-2,17,4,14,C(127,69,67));
        box(x-2,18,1,11,C(206,118,75));
        box(x-4,15,9,3,C(168,207,238));
        box(x-3,14,7,2,C(241,252,255));
    }
    for (int x=0;x<width;++x)
    {
        const int lip=29+static_cast<int>(std::sin(x*.09)*2+std::sin(x*.25));
        box(x,lip,1,head-lip,C(173,209,244));
        box(x,lip,1,2,C(239,254,255));
        box(x,head-1,1,1,C(106,146,201));
    }
    for (int x=16;x<width;x+=96)
    {
        glow(image,x,13,23,17,131);
        glow(image,x,34,32,14,103);
        box(x-3,7,7,10,C(40,38,64));
        box(x-4,6,9,2,C(206,238,255));
        box(x-2,9,5,6,C(255,147,50));
        box(x-1,9,3,5,C(255,246,159));
        box(x,10,1,3,C::White);
    }
}

void path(std::vector<int>& packed, Point a, Point b)
{
    const int steps=std::max(std::abs(a.x-b.x),std::abs(a.y-b.y));
    for (int i=0;i<steps;i+=3)
    {
        const float t=float(i)/steps;
        const int x=a.x+static_cast<int>((b.x-a.x)*t);
        const int y=a.y+static_cast<int>((b.y-a.y)*t+std::sin(t*6.28f)*6);
        for (int j=-10;j<=10;++j)
            for (int k=-20;k<=20;++k)
            {
                if (x+k<0 || x+k>=width || y+j<head || y+j>=height) continue;
                auto& value=packed[(y+j)*width+x+k];
                value=std::max(value,400-4*j*j-k*k);
            }
    }
}

sf::Image landscape(const sf::Image& snow,const Arena& arena,int style)
{
    const Mood mood=moods[style];
    sf::Image image({width,height});
    const auto size=snow.getSize();
    std::vector<int> packed(width*height);
    const Point center=project({12,12});
    for (const auto& spawn:arena.spawns) path(packed,project(spawn.position),center);
    for (const auto& cover:arena.obstacles)
    {
        const auto a=project(cover.minimum), b=project(cover.maximum);
        path(packed,center,{(a.x+b.x)/2,b.y});
    }
    for (int y=head;y<height;++y)
        for (int x=0;x<width;++x)
        {
            const int d=snowDither(x,y);
            C c=snow.getPixel({x*size.x/width,y*size.y/height});
            c=mix(mix(c,mood.tint,mood.tint.a),mood.shade,mood.shade.a);
            const int track=packed[y*width+x];
            if (track>0) c=mix(c,C(82,137,192),(track/5+d*2)/32*32);
            const int edge=std::min({x,width-1-x,2*(y-head),2*(height-1-y)});
            if (edge<52) c=mix(c,C(25,35,98),((52-edge)*2+d)/16*16);
            if (style==3)
            {
                const float wave=std::sin(x*.035+y*.057)+std::sin(x*.017-y*.03);
                c=mix(c,wave>0 ? C(85,255,219) : C(161,99,246),
                      (static_cast<int>(std::abs(wave)*25)+d)/16*16);
            }
            if (style==5) c=mix(c,C(255,193,80),((width-x)/10+d)/16*16);
            paint(image,x,y,c);
        }
    bank(image,mood.sky);
    // Static contact shadows are part of the cached landscape.
    const auto shadow=[&](Point base,int radius) {
        snowShadow(radius,[&](int x,int y,int alpha) {
            paint(image,base.x+x,base.y+y,C(23,39,100),alpha);
        });
    };
    for (const auto& prop:arena.props) shadow(project(prop.center),20);
    for (const auto& cover:arena.obstacles)
    {
        const auto a=project(cover.minimum), b=project(cover.maximum);
        shadow({(a.x+b.x)/2,b.y},(b.x-a.x)/2+6);
    }
    if (style)
        for (const auto& cover:arena.obstacles)
        {
            const auto a=project(cover.minimum), b=project(cover.maximum);
            for (int x=a.x+9;x<b.x-3;x+=18) glow(image,x,b.y+2,23,13,142);
        }
    return image;
}

void ice(ArenaPixels& pixels, Tick tick, bool rain)
{
    constexpr Point patches[]={{56,151},{153,289},{294,131},{483,310},{592,193},{375,264}};
    int phase=0;
    for (const Point p:patches)
    {
        phase+=37;
        const int beam=static_cast<int>((tick+phase)%156)-58;
        for (int j=-6;j<=6;++j)
        {
            const int r=31-j*j*2/3-(phase+j)%5;
            const int x=p.x+j;
            pixels.box(x-r,p.y+j,r*2,1,C(66,160,209,71));
            if (j==-6 || j==6) pixels.box(x-r,p.y+j,r*2,1,C(221,252,255,158));
            for (int offset:{0,6})
            {
                const int start=std::max(-r,beam-j*2+offset);
                const int end=std::min(r,beam-j*2+offset+(offset ? 1 : 4));
                if (end>start) pixels.box(x+start,p.y+j,end-start,1,C(235,255,255,rain ? 163 : 91));
            }
        }
        pixels.box(p.x-22,p.y-3,13,1,C(236,255,255,157));
        pixels.box(p.x+8,p.y+4,17,1,C(236,255,255,138));
    }
}

void tracks(ArenaPixels& pixels, const SnowTracks& history, Tick tick)
{
    for (const auto& mark:history.marks())
    {
        const int alpha=115-static_cast<int>((tick-mark.born)*115/SnowTracks::lifetime);
        const C shade(36,69,144,alpha), lip(242,255,255,alpha);
        const auto a=project(mark.from), b=project(mark.to);
        const bool horizontal=std::abs(a.x-b.x)>std::abs(a.y-b.y);
        if (mark.side)
        {
            const int x=b.x+(horizontal ? 0 : mark.side*3);
            const int y=b.y+(horizontal ? mark.side*2 : 0);
            pixels.box(x-2,y,4,2,shade);
            pixels.box(x-1,y+2,3,1,lip);
            continue;
        }
        const int steps=std::max(std::abs(a.x-b.x),std::abs(a.y-b.y));
        for (int i=0;i<steps;++i)
            for (int side:{-3,3})
            {
                const int x=a.x+(b.x-a.x)*i/steps+(horizontal ? 0 : side);
                const int y=a.y+(b.y-a.y)*i/steps+(horizontal ? side : 0);
                pixels.box(x,y,horizontal ? 1 : 2,horizontal ? 2 : 1,shade);
                pixels.box(x+(horizontal ? 0 : 2),y+(horizontal ? 2 : 0),1,1,lip);
            }
    }
}

// Native-size stamps for actors, gifts, slides and walls. Keep the two-pixel
// cast offset in the common anchor, and clip to the weather rail at draw time.
constexpr int stampWidth=39, stampHeight=9;
enum class Stamp { Player, Gift, Slide, Wall };
sf::Image shadowAtlas()
{
    const int radii[]={14,15,17,19};
    sf::Image image({stampWidth,stampHeight*4},C::Transparent);
    for (int i=0;i<4;++i)
        snowShadow(radii[i],[&](int x,int y,int alpha) {
            paint(image,17+x,i*stampHeight+2+y,C(23,39,100,alpha));
        });
    return image;
}
}

Lighting::Lighting() : shadows_(shadowAtlas())
{
}

sf::Texture Lighting::titleBank()
{
    sf::Image image({width,48},C::Transparent);
    bank(image,moods[3].sky,true);
    for (int y=head;y<48;++y)
        for (int x=0;x<width;++x)
            paint(image,x,y,mix(C(89,144,199),C(17,30,58),std::min(255,(y-head)*72+snowDither(x,y))));
    return sf::Texture(image);
}

void Lighting::draw(sf::RenderTarget& target, const sf::Image& snow, const World& world,
                    const WeatherFeedback& weather, int style, bool effects)
{
    const auto& arena=world.arena();
    std::vector<Point> layout{{style,static_cast<int>(arena.spawns.size())}};
    for (const auto& spawn:arena.spawns) layout.push_back(project(spawn.position));
    for (const auto& cover:arena.obstacles)
    {
        layout.push_back(project(cover.minimum));
        layout.push_back(project(cover.maximum));
    }
    layout.emplace_back(-1,-1);
    for (const auto& prop:arena.props) layout.push_back(project(prop.center));
    if (layout!=layout_)
    {
        ground_.emplace(landscape(snow,arena,style));
        layout_=std::move(layout);
    }
    sf::Sprite field(*ground_);
    field.setPosition({0,top});
    target.draw(field);
    ArenaPixels pixels;
    const auto tick=effects ? world.tick() : 0;
    const bool rain=world.weather().kind==WeatherKind::Rain;
    if (const float storm=weather.precipitation(WeatherKind::Blizzard); storm>0)
        pixels.box(0,top,width,height,C(64,75,97,static_cast<std::uint8_t>(storm*85)));
    ice(pixels,tick,rain);
    if (effects) tracks(pixels,weather.tracks(),tick);
    for (int x=16;x<width;x+=96)
        if ((tick/12+x/32)%5==0) pixels.box(x-2,top+9,5,1,C(255,255,230));
    pixels.flush(target);

    // Dynamic shadows stay below objectives, reticles and all depth-sorted actors.
    sf::Sprite stamp(shadows_);
    const auto shadow=[&](Point base,Stamp kind) {
        const int rows=std::min(stampHeight,height-base.y+2);
        if (rows<=0) return;
        stamp.setTextureRect({{0,static_cast<int>(kind)*stampHeight},{stampWidth,rows}});
        stamp.setPosition({static_cast<float>(base.x-17),static_cast<float>(top+base.y-2)});
        target.draw(stamp);
    };
    for (const auto& player:world.players())
        shadow(project(player.position),world.tick()<player.slideUntil ? Stamp::Slide : Stamp::Player);
    for (const auto& wall:world.walls())
        shadow(project({wall.center.x,wall.center.y+.5F}),Stamp::Wall);
    if (world.present()) shadow(project(world.present()->center),Stamp::Gift);
}
}
