#include "TrophyRoom.hpp"
#include "MenuStyle.hpp"
#include "TrophyIcons.hpp"
#include <SFML/Graphics/RectangleShape.hpp>
#include <algorithm>
#include <numeric>

namespace snowstorm
{
namespace
{
using C=sf::Color;
constexpr C gold{255,217,110}, ice{146,222,255}, white{248,252,239}, green{113,255,194};
constexpr C navy{13,25,54}, slate{38,62,99}, locked{9,14,39};
void box(sf::RenderTarget& t,float x,float y,float w,float h,C color)
{
    sf::RectangleShape shape({w,h});
    shape.setFillColor(color);
    shape.setPosition({x,y});
    t.draw(shape);
}
void label(sf::RenderTarget& t,std::string_view s,float x,float y,C color,int scale,int width=560)
{
    const int advance=std::min(6*scale,width/std::max(1,static_cast<int>(s.size())));
    drawBitmapText(t,s,{x,y},color,advance<5*scale ? 1 : scale,advance<5*scale ? 0 : advance-6*scale);
}
void icon(sf::RenderTarget& t,std::size_t id,float x,float y,C color,int size=2)
{
    for (unsigned row=0;row<9;++row)
        for (unsigned col=0;col<11;++col)
            if (trophyIcons[id][row]&(1U<<col)) box(t,x+col*size,y+row*size,size,size,color);
}
constexpr std::array<std::size_t,8> shapes{0,0,1,1,2,3,4,5};
constexpr std::array<C,8> shades{gold,C(154,151,216),gold,C(143,161,182),gold,green,gold,ice};
}
void drawPodium(sf::RenderTarget& t,std::size_t id,sf::Vector2f center)
{
    if (id) icon(t,id+3,center.x-11,center.y-14,id==1 ? gold : ice);
}
std::string slotLabel(const PlayerProfile& profile,std::size_t slot)
{
    const auto id="P"+std::to_string(slot+1);
    return profile.name.empty() || profile.name==id ? id : id+" "+profile.name;
}
void drawReset(sf::RenderTarget& t,const PlayerProfile& p,std::size_t slot,int selected)
{
    drawMenuPanel(t,{60,70},{520,220});
    drawMenuHeading(t,"RESET PROGRESS",{97,90});
    label(t,slotLabel(p,slot),98,129,gold,2);
    label(t,"CLEAR STATS AND LOCK REWARDS AGAIN?",98,155,white,2);
    drawMenuSelection(t,{94,191+32.F*selected},{440,25},0);
    label(t,"CANCEL",112,196,ice,2);
    label(t,"ERASE THIS CAREER",112,228,gold,2);
}
void drawRewardHint(sf::RenderTarget& t,const Career& c,int selected,int scale)
{
    const auto list=trophies(c);
    const int first=selected==2 ? 2 : selected==5 ? 4 : selected==6 ? 6 : 0;
    for (int j=0;j<2;++j)
    {
        const auto i=first+j;
        const auto& a=list[rewards[i].trophy];
        const float y=185+43.F*j;
        box(t,363,y,219,40,slate);
        icon(t,shapes[i],369,y+10,a.earned() ? shades[i] : locked);
        label(t,rewards[i].label,398,y+4,a.earned() ? gold : white,scale);
        label(t,a.earned() ? "UNLOCKED" : a.hint,398,y+22,ice,scale,181);
    }
}
void drawTrophyRoom(sf::RenderTarget& t,const Settings& s,const Career& c,std::size_t slot,int page)
{
    const int scale=s.uiScale;
    const auto list=trophies(c);
    const auto earned=std::count_if(list.begin(),list.end(),[](auto a){return a.earned();});
    drawMenuPanel(t,{17,12},{606,336});
    drawMenuHeading(t,"TROPHY ROOM",{45,30});
    icon(t,6,437,34,gold);
    label(t,std::to_string(earned)+" / 24",474,36,gold,2);
    box(t,36,64,568,28,navy);
    label(t,"< "+slotLabel(s.players[slot],slot)+" >",48,71,ice,2);
    const std::string section=page==0 ? "CAREER" : page==1 ? "FIELD STATS" : page==6 ? "GALLERY" : "ACHIEVEMENTS";
    label(t,section+"   "+std::to_string(page+1)+"/7",351,71,gold,2);
    if (page<2)
    {
        const auto number=[](Total n){return std::to_string(n);};
        const auto record=[&](Total games,Total wins){return number(games)+" / "+number(wins);};
        const auto seconds=c.ticks/ticksPerSecond;
        const auto time=number(seconds/3600)+"H "+number(seconds/60%60)+"M "+number(seconds%60)+"S";
        if (!page)
        {
            constexpr std::array modes{"FREE FOR ALL","KING OF THE HILL","LAST SNOWMAN","CAPTURE THE FLAG","ALL MODES","TIME PLAYED"};
            label(t,"MODE",55,108,ice,scale);
            label(t,"PLAYED / WON",359,108,ice,scale);
            for (std::size_t i=0;i<modes.size();++i)
            {
                const float y=131+i*28.F;
                box(t,37,y,565,25,i%2 ? navy : slate);
                label(t,modes[i],55,y+5,white,scale);
                label(t,i<4 ? record(c.played[i],c.won[i]) : i==5 ? time :
                    record(std::accumulate(c.played.begin(),c.played.end(),Total{}),
                           std::accumulate(c.won.begin(),c.won.end(),Total{})),359,y+5,gold,scale,236);
            }
        }
        else
        {
            constexpr std::array names{"THROWS","PROJECTILES","HITS","ACCURACY %","KNOCKOUTS","WALLS","DODGES",
                "GIFTS","HILL SEC","BEST HILL SEC","CAPTURES","RETURNS","HIT STREAK","WIN STREAK"};
            const Total values[]={c.throws,c.projectiles,c.hits,c.projectiles ? (100*c.hits+c.projectiles/2)/c.projectiles : 0,
                c.knockouts,c.walls,c.dodges,c.gifts,c.hillTicks/ticksPerSecond,c.bestHill/ticksPerSecond,
                c.captures,c.returns,c.bestHits,c.bestWins};
            for (std::size_t i=0;i<names.size();++i)
            {
                const float x=37+286.F*(i/7), y=103+28.F*(i%7);
                box(t,x,y,279,25,i%7%2 ? navy : slate);
                label(t,names[i],x+10,y+5,white,scale);
                label(t,number(values[i]),x+176,y+5,gold,scale,98);
            }
        }
    }
    else if (page==6)
    {
        for (std::size_t i=0;i<rewards.size();++i)
        {
            const float x=37+286.F*(i%2), y=101+50.F*(i/2);
            const auto& r=rewards[i];
            const auto& a=list[r.trophy];
            box(t,x,y,279,46,slate);
            icon(t,shapes[i],x+9,y+13,a.earned() ? shades[i] : locked);
            label(t,r.label,x+43,y+6,a.earned() ? gold : white,scale);
            label(t,!a.earned() ? a.hint : s.players[slot].*r.field==r.id ? "EQUIPPED" : "READY IN PLAYERS",
                  x+43,y+26,ice,scale,231);
        }
    }
    else for (int i=0;i<6;++i)
    {
        const auto& a=list[(page-2)*6+i];
        const float x=37+286.F*(i%2), y=102+67.F*(i/2);
        box(t,x,y,279,62,slate);
        label(t,a.name,x+10,y+7,a.earned() ? gold : white,scale);
        label(t,a.earned() ? "DONE" : std::to_string(a.value)+"/"+std::to_string(a.goal),x+188,y+7,green,scale,86);
        label(t,a.hint,x+10,y+29,ice,scale,260);
        box(t,x+10,y+50,259,5,navy);
        box(t,x+10,y+50,259.F*std::min(a.value,a.goal)/a.goal,5,a.earned() ? gold : green);
    }
    label(t,"LEFT RIGHT PLAYER / UP DOWN PAGE / ESC B BACK",49,313,white,scale);
}
}
