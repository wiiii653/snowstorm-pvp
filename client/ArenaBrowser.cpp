#include "ArenaBrowser.hpp"
#include "ArenaPixels.hpp"
#include "MenuStyle.hpp"
#include <algorithm>
#include <cmath>

namespace snowstorm
{
namespace
{
using C=sf::Color;
constexpr C gold{255,226,125}, ice{191,230,255}, ink{27,42,76};
std::string_view description(const Arena& arena)
{
    const auto& id=arena.id;
    if (id=="candy-cane-village") return "NARROW COTTAGE LANES AND A PLAZA";
    if (id=="frozen-harbor") return "LONG SHOTS ACROSS THE FROZEN BAY";
    if (id=="workshop-yard") return "CONVEYORS RING A FIXED HILL";
    if (id=="snowfort-courtyard") return "BUNKERS WITH WIDE OUTER FLANKS";
    if (id=="split-ridge") return "CUT BETWEEN TWO LONG RIDGES";
    if (id=="polar-loop") return "CENTRAL SHORTCUT OR OUTER LOOP";
    if (id=="frosty-clearing") return "OPEN SNOW WITH SCATTERED TREES";
    if (id=="frosty_crossroads") return "OPEN FIELD FOR BUILDING WALLS";
    if (id=="frosty-crossroads") return "DODGE THROUGH THE CROSSING";
    return arena.obstacles.empty() ? "OPEN FIELD" : "CUSTOM COVER";
}

void thumbnail(ArenaPixels& pixels,const Arena& arena,int top)
{
    const auto x=[](float v){ return 54+static_cast<int>(std::round(v*3)); };
    const auto y=[top](float v){ return top+static_cast<int>(std::round(v*1.5F)); };
    pixels.box(53,top-1,74,38,ink);
    pixels.box(54,top,72,36,ice);
    for (const auto& box:arena.obstacles)
        pixels.box(x(box.minimum.x),y(box.minimum.y),std::max(1,x(box.maximum.x)-x(box.minimum.x)),
                   std::max(1,y(box.maximum.y)-y(box.minimum.y)),C(61,88,142));
    for (const auto& prop:arena.props)
        pixels.box(x(prop.center.x)-1,y(prop.center.y)-1,3,2,C(11,104,89));
    for (const auto& spawn:arena.spawns)
    {
        const int px=x(spawn.position.x),py=y(spawn.position.y);
        pixels.box(px-2,py-2,5,5,ink);
        pixels.box(px-1,py-1,3,3,spawn.id<2 ? gold : C::White);
    }
}
}

void drawArenaList(sf::RenderTarget& target,const ArenaList& maps,const Settings& draft,
                   std::string_view status,int tick)
{
    const auto found=std::find_if(maps.begin(),maps.end(),[&](const auto& map){return map.file==draft.map;});
    const int count=static_cast<int>(maps.size());
    const int selected=static_cast<int>(found-maps.begin());
    const int first=std::clamp(selected-2,0,std::max(0,count-5));
    const int scale=draft.uiScale;
    drawMenuPanel(target,{28,18},{584,324});
    drawMenuHeading(target,"SELECT ARENA",{54,32});
    const auto index=std::to_string(selected+1)+" / "+std::to_string(count);
    drawBitmapText(target,index,{586.f-index.size()*12,34},ice,2,0);
    for (int i=first;i<std::min(first+5,count);++i)
    {
        const auto& item=maps[i];
        const float y=58.f+44*(i-first);
        if (i==selected) drawMenuSelection(target,{38,y},{560,42},tick);
        auto name=item.arena ? item.arena->name : item.file;
        for (auto& c:name)
            if (c>='a' && c<='z') c=static_cast<char>(c-'a'+'A');
            else if (c=='_') c=' ';
        if (std::filesystem::path(item.file).extension()==".ldtk") name+=" / LDTK";
        const auto detail=item.arena ? description(*item.arena) : std::string_view("PREVIEW UNAVAILABLE");
        if (item.arena)
        {
            ArenaPixels pixels;
            thumbnail(pixels,*item.arena,static_cast<int>(y)+3);
            pixels.flush(target);
        }
        drawBitmapText(target,name.substr(0,37),{139,y+4},i==selected ? gold : C::White,2,0);
        drawBitmapText(target,detail,{139,y+(scale==2 ? 23.f : 26.f)},ice,scale,0);
    }
    const auto centered=[&](std::string_view line,float y,C color) {
        line=line.substr(0,88/scale);
        drawBitmapText(target,line,{320.f-line.size()*3*scale,y},color,scale,0);
    };
    centered("LEFT RIGHT CHANGE / UP DOWN SETTINGS",283,C::White);
    centered(status=="CHANGES START A NEW MATCH" ? "ENTER A START PLAY / ESC B CANCEL" : status,310,gold);
}
}
