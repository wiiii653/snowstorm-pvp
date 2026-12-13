#include "MatchHud.hpp"
#include "BitmapFont.hpp"
#include "MatchPoint.hpp"
#include "MenuStyle.hpp"
#include "SceneRenderer.hpp"
#include "TitleEffects.hpp"

#include <SFML/Graphics/Vertex.hpp>
#include <algorithm>
#include <cmath>
#include <string_view>
#include <vector>

namespace
{
using C = sf::Color;
constexpr C midnight{13, 22, 39};
constexpr C shadow{7, 13, 27};
constexpr C ice{233, 248, 242};
constexpr C gold{239, 199, 119};
constexpr C blue{122, 205, 241};
constexpr C orange{255, 182, 108};
constexpr C berry{177, 62, 83};
constexpr C pine{39, 89, 76};

int textWidth(std::string_view value, int scale)
{
    return value.empty() ? 0 : (static_cast<int>(value.size()) * 6 - 1) * scale;
}

class HudPixels
{
  public:
    explicit HudPixels(std::size_t capacity=4096)
    {
        vertices_.reserve(capacity);
    }
    void rect(int x, int y, int width, int height, C color)
    {
        const float left = static_cast<float>(x), top = static_cast<float>(y);
        const float right = static_cast<float>(x + width), bottom = static_cast<float>(y + height);
        for (const auto p : std::array<sf::Vector2f, 6>{{{left, top},
                                                         {right, top},
                                                         {left, bottom},
                                                         {left, bottom},
                                                         {right, top},
                                                         {right, bottom}}})
            vertices_.push_back({p, color, {}});
    }
    void text(std::string_view value, int x, int y, C color, int scale = 1, bool chrome = false,
              int tracking = 0)
    {
        using namespace snowstorm::bitmap;
        constexpr std::array<C,7> metal{{{255,255,255},{198,251,255},{131,211,255},
            {99,162,225},{221,255,255},{166,233,255},{128,184,235}}};
        for (const unsigned char c : value)
        {
            const int index=c>=32 && c<=126 ? c-32 : c>=1 && c<=4 ? 94+c : '?'-32;
            for (int row=0; row<bodyHeight; ++row)
            {
                const auto bits=body[index][row];
                for (int col=0; col<bodyWidth; ++col)
                    if (bits & (16U >> col))
                        rect(x+col*scale,y+row*scale,scale,scale,chrome ? metal[row] : color);
            }
            x+=bodyAdvance*scale+tracking;
        }
    }

    void registerValue(std::string_view value, int center, int y, int scale, bool warm)
    {
        using namespace snowstorm::bitmap;
        constexpr std::array<C,7> silver{{{248,255,255},{190,248,255},{121,205,255},
            {95,151,226},{245,255,255},{188,242,255},{123,199,251}}};
        constexpr std::array<C,7> amber{{{255,255,229},{255,232,133},{255,185,59},
            {244,130,45},{255,251,177},{255,211,84},{255,175,44}}};
        int x=center-(static_cast<int>(value.size())*dialAdvance-1)*scale/2;
        for (char c:value)
        {
            const auto& glyph=dial[c==':' ? 10 : c-'0'];
            for (int row=0; row<dialHeight; ++row)
                for (int col=0; col<dialWidth; ++col)
                    if (glyph[row] & (32U >> col))
                        rect(x+col*scale,y+row*scale,scale,scale,(warm ? amber : silver)[row]);
            x+=dialAdvance*scale;
        }
    }

    void heading(std::string_view label, int x, int y, int scale)
    {
        using namespace snowstorm::bitmap;
        constexpr std::array<C,8> shades{{{255,255,255},{219,255,255},{183,242,255},
            {130,211,254},{96,162,231},{216,248,255},{166,230,252},{112,186,238}}};
        for (char c:label)
        {
            if ((c>='0' && c<='9') || (c>='A' && c<='Z'))
            {
                const auto& glyph=plate[c>='0' && c<='9' ? 26+c-'0' : c-'A'];
                for (int row=0;row<plateHeight;++row)
                    for (int col=0;col<plateWidth;++col)
                        if (glyph[row] & (128U >> col))
                        {
                            const int left=x+col*scale, top=y+row*scale;
                            rect(left+1,top+scale,scale,scale,shadow);
                            rect(left,top,scale,scale,shades[row]);
                        }
            }
            x+=plateAdvance*scale;
        }
    }
    void centered(std::string_view value, int center, int y, C color, int scale = 1,
                  bool chrome = false)
    {
        text(value, center - textWidth(value, scale) / 2, y, color, scale, chrome);
    }
    void draw(sf::RenderTarget &target) const
    {
        target.draw(vertices_.data(), vertices_.size(), sf::PrimitiveType::Triangles);
    }

  private:
    std::vector<sf::Vertex> vertices_;
};

void copper(HudPixels &pixels, int x, int y, int width, snowstorm::Tick tick)
{
    constexpr std::array<C, 4> bands{
        {{76, 47, 73}, {173, 109, 100}, {239, 199, 139}, {78, 132, 148}}};
    for (int row = 0; row < 4; ++row)
        pixels.rect(x, y + row, width, 1, bands[static_cast<std::size_t>(row)]);
    // A restrained moving glint sits in the trim, clear of all essential text.
    const int glint = static_cast<int>((tick / 3) % static_cast<snowstorm::Tick>(width + 32)) - 32;
    const int start = std::max(0, glint), end = std::min(width, glint + 24);
    if (end > start)
        pixels.rect(x + start, y + 2, end - start, 1, C(247, 231, 187));
}

void stud(HudPixels& pixels,int x,int y)
{
    pixels.rect(x-2,y-1,5,3,C(98,49,61));
    pixels.rect(x-1,y-2,3,5,C(149,75,56));
    pixels.rect(x-1,y-1,3,3,C(242,158,73));
    pixels.rect(x-1,y-1,2,1,ice);
    pixels.rect(x,y+1,2,1,C(111,55,61));
}

void festiveFrame(HudPixels &pixels, int x, int y, int width, int height, C accent,
                  snowstorm::Tick tick)
{
    pixels.rect(x + 3, y + 2, width - 2, height, shadow);
    pixels.rect(x + 2, y, width - 4, height, C(157, 83, 61));
    pixels.rect(x, y + 3, width, height - 6, C(157, 83, 61));
    pixels.rect(x + 2, y + 2, width - 4, height - 4, midnight);
    for (int row = 4; row < height - 3; row += 3)
        pixels.rect(x + 4, y + row, width - 8, 1, C(19, 35, 65));
    copper(pixels, x + 5, y + 1, width - 10, tick);
    pixels.rect(x + 5, y + height - 2, width - 10, 1, C(68, 101, 121));
    for (int side : {x + 1, x + width - 3})
        for (int row = 6; row < height - 4; ++row)
            pixels.rect(side, y + row, 2, 1, (row / 3) % 2 ? ice : berry);
    pixels.rect(x + 7, y - 1, width - 14, 1, C(197, 225, 231));
    pixels.rect(x + 11, y - 2, width - 22, 1, ice);
    for (int n = 0; n < 3; ++n)
        pixels.rect(x + 18 + n * (width - 40) / 3, y - 3, 7 + n % 2 * 3, 1, ice);
    pixels.rect(x + 5, y + 6, 1, height - 11, accent);
    pixels.rect(x+6,y+height-2,width-12,1,C(201,115,67));
    for (int side:{x+3,x+width-4})
        for (int row:{y+3,y+height-4}) stud(pixels,side,row);
}

void ornament(HudPixels &pixels, int x, int y, C color, bool filled, float crack)
{
    pixels.rect(x + 4, y, 3, 2, gold);
    constexpr std::array<unsigned, 10> mask{{48, 120, 252, 510, 1023, 1023, 510, 252, 120, 48}};
    for (int row = 0; row < 10; ++row)
        for (int col = 0; col < 10; ++col)
            if (mask[static_cast<std::size_t>(row)] & (512U >> col))
                pixels.rect(x + col, y + 2 + row, 1, 1, C(98, 129, 149));
    if (filled || crack>0)
    {
        pixels.rect(x + 3, y + 4, 4, 7, color);
        pixels.rect(x + 2, y + 5, 6, 5, color);
        pixels.rect(x + 1, y + 6, 8, 3, color);
        pixels.rect(x + 3, y + 4, 2, 2, ice);
        pixels.rect(x+2,y+6,1,1,ice);
        if (crack>0)
            for (int r=0;r<static_cast<int>(10-7*crack);++r)
                pixels.rect(x+4+(r/2)%2,y+2+r,2,1,shadow);
        pixels.rect(x + 5, y + 10, 2, 1, C(76, 107, 132));
    }
    else
        pixels.rect(x + 2, y + 5, 6, 5, midnight);
}

void holly(HudPixels &pixels, int x, int y, bool mirrored)
{
    constexpr std::array<std::string_view, 9> leaves{{"..G........", ".GGG.......", "GGLLG...G..",
                                                      ".GLGG..GGG.", "..GGGRRGLGG", "....RRRGGG.",
                                                      "....RR..G..", "...GGG.....", "..G.G......"}};
    for (int row = 0; row < 9; ++row)
        for (int col = 0; col < 11; ++col)
        {
            const char cell = leaves[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
            if (cell == '.')
                continue;
            pixels.rect(x + (mirrored ? 10 - col : col), y + row, 1, 1,
                        cell == 'R'   ? C(225, 95, 111)
                        : cell == 'L' ? C(102, 145, 104)
                                      : pine);
        }
}

void garland(HudPixels &pixels, snowstorm::Tick tick)
{
    pixels.rect(0, 52, 640, 4, midnight);
    for (int x = 4; x < 640; x += 12)
    {
        const int y = 52 + ((x / 12) % 3 == 0 ? 1 : 0);
        pixels.rect(x, y, 11, 1, pine);
        pixels.rect(x + 1, y - 1, 3, 1, C(65, 115, 89));
        pixels.rect(x + 7, y + 1, 4, 1, C(29, 67, 65));
        if ((x / 12) % 2 == 0)
        {
            const C base = (x / 12) % 4 == 0 ? gold : C(215, 96, 113);
            const float glow = .78F + .22F * std::sin(static_cast<float>(tick) * .018F + x * .08F);
            const C light{static_cast<std::uint8_t>(base.r * glow),
                          static_cast<std::uint8_t>(base.g * glow),
                          static_cast<std::uint8_t>(base.b * glow)};
            pixels.rect(x + 4, y, 3, 3, light);
            pixels.rect(x + 4, y, 1, 1, ice);
        }
    }
}

std::string_view noticeText(snowstorm::NoticeKind kind)
{
    using N = snowstorm::NoticeKind;
    switch (kind)
    {
    case N::Hit:
        return "SNOWBALL HIT";
    case N::SnowmanHit:
        return "SNOWMAN HIT";
    case N::SlideBlock:
        return "SLIDE BLOCKED HIT";
    case N::Protected:
        return "SPAWN SHIELD";
    case N::TreeShot:
        return "BULBS / DUCKING";
    case N::TreeBump:
        return "TREE BUMP / STUN";
    case N::ShieldBlock:
        return "FROST SHIELD BLOCK";
    case N::GiantHit:
        return "GIANT SNOWBALL HIT";
    case N::TripleHit:
        return "TRIPLE SHOT HIT";
    case N::None:
        return {};
    }
    return {};
}
std::string_view buildMessage(snowstorm::BuildStatus status)
{
    using B = snowstorm::BuildStatus;
    switch (status)
    {
    case B::Ready:
        return "BUILT";
    case B::Cooldown:
        return "COOLDOWN";
    case B::Limit:
        return "WALL LIMIT";
    case B::Blocked:
        return "BLOCKED";
    case B::Dead:
        return "RESPAWNING";
    case B::Stunned:
        return "STUNNED";
    case B::Finished:
        return "MATCH OVER";
    }
    return {};
}

void meter(HudPixels &pixels, int x, int width, float ready, C color)
{
    const int fill=static_cast<int>(width*std::clamp(ready,0.0F,1.0F));
    for (int n=0;n<width;n+=6)
    {
        const int length=std::min(width-n,5);
        pixels.rect(x+n,48,length,2,C(47,64,92));
        if (n>=fill) continue;
        pixels.rect(x+n,48,std::min(length,fill-n),2,color);
        pixels.rect(x+n,48,1,1,ice);
    }
}

std::string windDirection(snowstorm::Vector2 wind)
{
    return std::string(wind.y < -.1F  ? "N"
                       : wind.y > .1F ? "S"
                                      : "") +
           (wind.x < -.1F  ? "W"
            : wind.x > .1F ? "E"
                           : "");
}

void demoFooter(HudPixels &pixels, const snowstorm::World &world, bool animated)
{
    pixels.rect(0, 336, 640, 24, midnight);
    const auto tick = animated ? world.tick() : 0;
    copper(pixels, 0, 336, 640, tick);
    const auto result = world.result();
    if (result != snowstorm::MatchResult::Playing)
    {
        const auto winner = result == snowstorm::MatchResult::Draw ? "DRAW" :
                            result==snowstorm::MatchResult::TeamA ? "TEAM A WINS" :
                            result==snowstorm::MatchResult::TeamB ? "TEAM B WINS" :
                            "P"+std::to_string(winnerSlot(result)+1)+" WINS";
        pixels.centered(std::string("DEMO / ") + winner + " / ENTER OR A TO PLAY", 320, 342, gold, 2);
        return;
    }
    // One glyph at a time lets the chrome baseline ripple across the copper rail.
    constexpr std::string_view message =
        "SNOWSTORM PVP    /    BOTS ON THIN ICE    /    BUILD A FORT    /    "
        "SLIDE PAST THE VOLLEY    /    NEVER TRUST A SNOWMAN    /    "
        "GREETINGS TO THE DEMOSCENE    /    KEEP THE PIXELS FLYING    /    ";
    if (!animated)
    {
        pixels.centered("DEMO / ENTER OR A TO PLAY", 320, 342, gold, 2);
        return;
    }
    const auto travel = tick * 3;
    for (int i = 0; i < 38; ++i)
    {
        const int x = 238 + i * 12 - static_cast<int>(travel % 12);
        const int dy = static_cast<int>(std::round(2 * std::sin(x * 0.035 + tick * 0.16)));
        const auto index = (travel / 12 + static_cast<unsigned>(i)) % message.size();
        pixels.text(message.substr(index, 1), x, 342 + dy, ice, 2, true);
    }
    pixels.rect(0, 340, 238, 20, midnight);
    pixels.rect(230, 341, 2, 16, orange);
    pixels.text("DEMO  ENTER/A PLAY", 8, 342, gold, 2);
}

void weatherFooter(HudPixels &pixels, const snowstorm::World &world, int scale, bool muted,
                   snowstorm::Tick tick)
{
    const auto weather = world.weather();
    for (int y = 336; y < 360; ++y)
        pixels.rect(0, y, 640, 1, C(16 + (y - 336) / 6, 25 + (y - 336) / 5, 43 + (y - 336) / 3));
    copper(pixels, 0, 336, 640, tick);
    pixels.rect(0, 359, 640, 1, C(66, 105, 123));
    std::string label = std::string(snowstorm::weatherName(weather.kind));
    if (weather.kind == snowstorm::WeatherKind::Blizzard)
        label += " / WIND " + windDirection(weather.wind);
    else if (weather.kind == snowstorm::WeatherKind::Rain)
        label += " / MELT X2 / SLIDE 1.8S";
    else if (weather.kind == snowstorm::WeatherKind::Snow)
        label += " / MELT HALF / SLIDE 0.9S";
    if (weather.changesAt > world.tick() &&
        weather.changesAt - world.tick() <= snowstorm::weatherWarningDuration)
        label += " / NEXT " + std::string(snowstorm::weatherName(weather.next)) + " " +
                 std::to_string((weather.changesAt - world.tick() + snowstorm::ticksPerSecond - 1) /
                                snowstorm::ticksPerSecond) +
                 "S";
    const int width = textWidth(label, scale);
    const int x = scale == 2 ? (640 - width) / 2 + 6 : 627 - width;
    const int y = scale == 2 ? 342 : 345;
    // A small weather badge gives the information rail a consistent leading icon.
    const int icon = x - 17;
    pixels.rect(icon-4,y-2,16,15,gold);
    pixels.rect(icon-3,y-1,14,13,C(31,59,103));
    if (weather.kind == snowstorm::WeatherKind::Clear)
    {
        pixels.rect(icon + 1, y + 3, 5, 5, gold);
        pixels.rect(icon + 3, y + 1, 1, 9, gold);
        pixels.rect(icon - 1, y + 5, 9, 1, gold);
    }
    else if (weather.kind == snowstorm::WeatherKind::Rain)
    {
        pixels.rect(icon, y + 2, 7, 3, C(164, 207, 223));
        for (int n = 0; n < 3; ++n)
            pixels.rect(icon + n * 3, y + 7, 1, 3, blue);
    }
    else
    {
        pixels.rect(icon + 3, y + 1, 1, 9, ice);
        pixels.rect(icon - 1, y + 5, 9, 1, ice);
        pixels.rect(icon, y + 2, 1, 1, ice);
        pixels.rect(icon + 6, y + 2, 1, 1, ice);
        pixels.rect(icon, y + 8, 1, 1, ice);
        pixels.rect(icon + 6, y + 8, 1, 1, ice);
    }
    pixels.text(label, x, y, weather.kind == snowstorm::WeatherKind::Rain ? blue : ice, scale);
    if (scale == 1)
        pixels.text(muted ? "F1 HELP / ESC MENU / MUTED" : "F1 HELP / ESC MENU", 9, 345,
                    C(164, 197, 200));
}
} // namespace

namespace snowstorm
{
void drawSetupIcons(sf::RenderTarget& target,const Settings& settings)
{
    // One 10x7 miniature per chip, ordered like the slots on the setup page.
    using Icon=std::array<unsigned,7>;
    constexpr Icon keyboard{0,1023,513,853,681,765,1023};
    constexpr Icon pad{0,390,1023,757,541,759,771};
    constexpr Icon cpu{84,510,342,510,390,510,84};
    constexpr Icon crown{48,561,819,1023,510,0,510};
    constexpr Icon life{396,990,1023,510,252,120,48};
    constexpr Icon duel{513,258,132,72,48,204,330};
    constexpr std::array<Icon,5> skies{{
        {120,260,514,775,130,68,56}, {48,258,120,891,120,258,48},
        {0,120,252,510,0,84,168}, {180,120,48,510,48,120,180},
        {6,9,510,0,1020,18,12}}};
    const auto map=std::filesystem::path(settings.map).filename();
    Icon arena{1023,513,513,561,513,513,1023};
    if (map=="snowfort-courtyard.json") arena={1023,717,645,513,645,717,1023};
    if (map=="split-ridge.json") arena={1023,513,975,513,975,513,1023};
    if (map=="polar-loop.json") arena={1023,529,633,771,633,545,1023};
    if (map=="frosty-crossroads.json") arena={1023,645,585,561,585,645,1023};
    HudPixels pixels;
    const auto chip=[&](int left,const Icon& icon,C tint) {
        pixels.rect(left,31,26,21,C(49,83,121));
        pixels.rect(left+1,32,24,18,midnight);
        pixels.rect(left+2,50,22,1,tint);
        for (int y=0;y<7;++y)
            for (int x=0;x<10;++x)
                if (icon[y] & (512U>>x)) pixels.rect(left+3+x*2,34+y*2,2,2,tint);
    };
    chip(270,settings.mode==MatchMode::KingOfTheHill ? crown :
        settings.mode==MatchMode::LastSnowmanStanding ? life : duel,gold);
    chip(300,arena,ice);
    chip(330,skies[static_cast<std::size_t>(settings.weather)],blue);
    for (std::size_t slot=0;slot<settings.playerCount;++slot)
    {
        const int x=371+static_cast<int>(slot)*31;
        chip(x,settings.type(slot)==Opponent::Computer ? cpu : settings.keyboard(slot) ? keyboard : pad,
             playerAccent(settings.players[slot]));
        pixels.centered("P"+std::to_string(slot+1),x+13,53,ice);
    }
    pixels.draw(target);
}

void drawBitmapText(sf::RenderTarget& target, std::string_view value, sf::Vector2f position,
                    sf::Color color, int scale, int tracking)
{
    HudPixels pixels;
    pixels.text(value,static_cast<int>(std::round(position.x)),static_cast<int>(std::round(position.y)),
                color,scale,false,tracking);
    pixels.draw(target);
}

void drawMenuPanel(sf::RenderTarget &target, sf::Vector2f position, sf::Vector2f size)
{
    HudPixels pixels;
    const int x = static_cast<int>(std::round(position.x));
    const int y = static_cast<int>(std::round(position.y));
    const int width = static_cast<int>(std::round(size.x));
    const int height = static_cast<int>(std::round(size.y));
    // The shadow and opaque frame are edge strips only. An opaque rectangle under
    // this fill would silently prevent the scene from showing through the glass.
    pixels.rect(x + width, y + 5, 4, height - 1, C(5, 12, 24, 100));
    pixels.rect(x + 5, y + height, width - 1, 4, C(5, 12, 24, 100));
    pixels.rect(x + 2, y + 2, width - 4, height - 4, C(10, 21, 51, 230));
    for (int row = 7; row < height - 4; row += 4)
        pixels.rect(x + 4, y + row, width - 8, 1, C(90, 132, 150, 9));
    pixels.rect(x + 3, y, width - 6, 1, C(131, 175, 189));
    pixels.rect(x + 3, y + height - 1, width - 6, 1, C(104, 145, 162));
    pixels.rect(x, y + 3, 2, height - 6, C(71, 110, 134));
    pixels.rect(x + width - 2, y + 3, 2, height - 6, C(71, 110, 134));
    pixels.rect(x + 2, y + 2, width - 4, 1, C(79, 116, 137));
    pixels.rect(x + 2, y + height - 3, width - 4, 1, C(36, 65, 88));
    copper(pixels, x + 5, y + 1, width - 10, 0);
    for (int side : {x + 1, x + width - 2})
        for (int row = 7; row < height - 5; ++row)
            pixels.rect(side, y + row, 1, 1, (row / 4) % 2 ? ice : berry);
    pixels.rect(x + 7, y - 1, width - 14, 1, C(187, 218, 226));
    pixels.rect(x + 13, y - 2, width - 26, 1, ice);
    for (int n = 0; n < 4; ++n)
        pixels.rect(x + 19 + n * (width - 44) / 4, y - 3, 8 + n % 2 * 3, 1, ice);
    if (height >= 60)
    {
        for (int side:{x+4,x+width-5})
        {
            pixels.rect(side,y+6,1,height-12,C(163,94,64));
            stud(pixels,side,y+4);
            stud(pixels,side,y+height-5);
        }
        holly(pixels, x + 10, y + 9, false);
        holly(pixels, x + width - 22, y + 9, true);
        // Frosted corner cuts give the window shape without covering its contents.
        pixels.rect(x + 5, y + height - 9, 10, 1, C(101, 153, 168));
        pixels.rect(x + 5, y + height - 12, 1, 4, C(153, 196, 201));
        pixels.rect(x + width - 15, y + height - 9, 10, 1, C(101, 153, 168));
        pixels.rect(x + width - 6, y + height - 12, 1, 4, C(153, 196, 201));
    }
    pixels.draw(target);
}

void drawMenuSelection(sf::RenderTarget &target, sf::Vector2f position, sf::Vector2f size, int tick)
{
    HudPixels pixels;
    const int x = static_cast<int>(std::round(position.x));
    const int y = static_cast<int>(std::round(position.y));
    const int width = static_cast<int>(std::round(size.x));
    const int height = static_cast<int>(std::round(size.y));
    pixels.rect(x+2,y,width-4,height,C(22,51,96));
    const int sweep=(tick*5)%(width+180)-80;
    for (int row=1;row<height-1;++row)
    {
        const int start=sweep-row;
        const int left=std::max(3,start), right=std::min(width-3,start+55);
        if (right>left) pixels.rect(x+left,y+row,right-left,1,C(30,65,112));
    }
    const int cx=x+10+(tick/18)%2, cy=y+height/2;
    for (int d=-4;d<=4;++d)
    {
        pixels.rect(cx+d,cy,1,1,gold);
        pixels.rect(cx,cy+d,1,1,gold);
        if (std::abs(d)<4)
        {
            pixels.rect(cx+d,cy+d,1,1,ice);
            pixels.rect(cx+d,cy-d,1,1,ice);
        }
    }
    pixels.rect(cx-1,cy-1,3,3,C(255,230,99));
    pixels.rect(x + 3, y, width - 6, 1, C(105, 153, 169));
    pixels.rect(x + 3, y + height - 1, width - 6, 1, C(29, 55, 77));
    for (int side : {x, x + width - 2})
    {
        pixels.rect(side, y + 2, 2, height - 4, gold);
        pixels.rect(side - 1, y + 2, 4, 1, ice);
        pixels.rect(side - 1, y + height - 3, 4, 1, C(190, 145, 91));
    }
    pixels.draw(target);
}

void drawMenuHeading(sf::RenderTarget &target, std::string_view label, sf::Vector2f position,
                     int scale)
{
    HudPixels pixels;
    const int x=static_cast<int>(position.x), y=static_cast<int>(position.y);
    const int width=static_cast<int>(label.size())*bitmap::plateAdvance*scale;
    const int height=bitmap::plateHeight*scale;
    pixels.rect(x-7,y-3,width+13,height+7,C(42,78,130));
    pixels.rect(x-9,y-1,width+17,height+3,midnight);
    pixels.rect(x-5,y-3,width+9,1,gold);
    pixels.rect(x-5,y+height+3,width+9,1,C(194,106,65));
    pixels.heading(label,x,y,scale);
    pixels.draw(target);
}

void drawMenuScrim(sf::RenderTarget &target)
{
    HudPixels pixels;
    pixels.rect(0, 0, 640, 360, C(5, 13, 27, 64));
    pixels.draw(target);
}

void prepareMenuBackground(sf::RenderTarget &target, bool preserveBackground)
{
    if (!preserveBackground)
    {
        const TitleEffects winter;
        winter.drawBackdrop(target, false);
    }
    drawMenuScrim(target);
}

namespace
{
constexpr std::array<int,maxPlayers> compactLeft{5,122,406,523};

// Keep each timer over its own meter. The compact panel has 46 pixels per ability.
void abilityLine(HudPixels& pixels,const World& world,std::size_t slot,int x,int scale,bool compact,C color)
{
    const auto& player=world.players()[slot];
    const auto now=world.tick();
    const int y=scale==2 ? (compact ? 33 : 32) : 36;
    const auto timer=[&](Tick deadline) {
        return deadline<=now ? std::string("OK") :
            std::to_string((deadline-now+ticksPerSecond-1)/ticksPerSecond)+"S";
    };
    if (!player.health || now<player.stunnedUntil)
    {
        const bool out=world.rules().mode==MatchMode::LastSnowmanStanding && !player.lives;
        const std::string status=player.health ? "STUNNED" : out ? (compact ? "OUT" : "ELIMINATED") :
            (compact ? "BACK " : "RESPAWN ")+timer(player.respawnAt);
        pixels.text(status,x,y,color,scale);
        return;
    }
    if (now<player.slideUntil)
    {
        pixels.text("SLIDING",x,y,color,scale,false,compact && scale==2 ? -1 : 0);
        const int pitch=compact && scale==2 ? 7 : 10;
        const int size=pitch-2;
        const int top=y+(7*scale-size)/2;
        const int start=x+(compact && scale==2 ? 78 : 44*scale);
        for (unsigned i=0;i<world.rules().slideRapidShots();++i)
        {
            const int left=start+static_cast<int>(i)*pitch;
            const bool full=i<player.slideShotsRemaining;
            const auto edge=full ? blue : C(106,128,160);
            const int cut=size>5 ? 2 : 1;
            pixels.rect(left+cut,top,size-cut*2,size,edge);
            pixels.rect(left,top+cut,size,size-cut*2,edge);
            pixels.rect(left+1,top+1,size-2,size-2,edge);
            const auto core=full ? ice : shadow;
            pixels.rect(left+cut,top+1,size-cut*2,size-2,core);
            pixels.rect(left+1,top+cut,size-2,size-cut*2,core);
        }
        return;
    }

    const int wallX=x+(compact ? 51 : 108);
    const int middle=y+3*scale;
    const auto count=std::count_if(world.walls().begin(),world.walls().end(),
        [slot](const auto& wall) { return wall.owner==slot; });
    const auto walls=std::to_string(count)+"/"+std::to_string(World::maxWallsPerPlayer);
    const bool tight=compact && scale==2;
    if (tight)
    {
        // A skate with a bright blade and two speed lines replaces SLIDE.
        pixels.rect(x+6,y+1,7,9,color);
        pixels.rect(x+6,y+6,11,4,color);
        pixels.rect(x+6,y+1,7,2,ice);
        pixels.rect(x+8,y+10,1,2,blue);
        pixels.rect(x+14,y+10,1,2,blue);
        pixels.rect(x+4,y+12,14,1,ice);
        pixels.rect(x+17,y+11,2,1,ice);
        pixels.rect(x,y+5,4,1,ice);
        pixels.rect(x+2,y+8,3,1,blue);
        pixels.text(timer(player.slideReady),x+22,y,color,scale);
    }
    else pixels.text("SLIDE "+timer(player.slideReady),x,y,color,scale);

    const int top=tight ? y : middle-3;
    const int left=wallX+(tight ? 2 : 0);
    const int brick=tight ? 2 : 3;
    pixels.rect(left,top,5,brick,gold);
    pixels.rect(left+6,top,5,brick,gold);
    pixels.rect(left,top+brick+1,3,brick,gold);
    pixels.rect(left+4,top+brick+1,7,brick,gold);
    pixels.text(walls,tight ? wallX : wallX+13,tight ? y+7 : y,gold,tight ? 1 : scale);
    pixels.text(timer(player.buildReady),wallX+(tight ? 22 : compact ? 35 : 17+22*scale),y,ice,scale);
}

void drawCompactPlayers(HudPixels& pixels, const World& world,
                        const std::array<std::string,maxPlayers>& controllers,
                        const PlayOverlay& overlay, Tick decorationTick,
                        unsigned matchPoint, bool showNotices, const std::array<PlayerFeedback,maxPlayers>& cues)
{
    const bool survival=world.rules().mode==MatchMode::LastSnowmanStanding;
    for (std::size_t slot=0;slot<world.players().size();++slot)
    {
        const int x=compactLeft[slot];
        const auto& player=world.players()[slot];
        const auto& profile=overlay.players[slot];
        const auto color=playerAccent(profile);
        const auto role="P"+std::to_string(slot+1);
        const auto seconds=[&](Tick deadline) {
            return deadline>world.tick() ? (deadline-world.tick()+ticksPerSecond-1)/ticksPerSecond : 0;
        };
        festiveFrame(pixels,x,4,112,47,color,decorationTick);
        const auto health=survival ? player.lives : player.health;
        for (int hp=0;hp<3;++hp)
            ornament(pixels,x+75+hp*11,10,color,hp<health,hp==health ? cues[slot].flash : 0);
        pixels.text(role,x+30,13,ice);
        pixels.rect(x+43,9,27,16,shadow);
        if (matchPoint & (1U<<slot)) pixels.rect(x+43,23,27,2,gold);
        const auto value=world.captureTheFlag() ? std::string(flagTeam(slot)==0 ? "A" : "B") :
            std::to_string(survival ? player.lives : player.score);
        if (world.captureTheFlag()) pixels.centered(value,x+56,10,ice,2);
        else pixels.registerValue(value,x+56,value.size()>2 ? 13 : 9,value.size()>2 ? 1 : 2,cues[slot].scorePop>0);
        auto name=profile.name==role ? (controllers[slot].empty() ? "KEYBOARD" : controllers[slot]) : profile.name;
        if (name!="CPU" && controllers[slot]=="CPU") name+=" CPU";
        pixels.text(name,x+30,25,color,1,false,name.size()>12 ? -1 : 0);
        abilityLine(pixels,world,slot,x+7,overlay.uiScale,true,color);
        if (const auto& hill=world.hill())
        {
            const int progress=static_cast<int>(98*hill->progress[slot]/World::hillPointTicks);
            pixels.rect(x+7,51,98,2,shadow);
            pixels.rect(x+7,51,progress,2,color);
        }
        const auto bar=[&](int left,Tick duration,Tick ready,C tint) {
            const auto remaining=ready>world.tick() ? ready-world.tick() : 0;
            const float charge=remaining && duration ? 1-static_cast<float>(remaining)/duration : 1;
            meter(pixels,left,46,player.health && player.stunnedUntil<=world.tick() ? charge : 0,tint);
        };
        bar(x+7,world.rules().slideCooldownTicks(),player.slideReady,color);
        bar(x+58,player.buildReady-player.buildStartedAt,player.buildReady,gold);

        if (!showNotices) continue;
        int captionY=56;
        if (player.power.kind!=PowerUp::None)
        {
            constexpr std::array<std::string_view,5> labels{"","GIANT","TRIPLE","SHIELD","QUICK BUILD"};
            auto label=std::string(labels[static_cast<std::size_t>(player.power.kind)])+" "+
                std::to_string(seconds(player.power.expiresAt))+"S";
            if (player.power.throwsRemaining) label+=" "+std::to_string(player.power.throwsRemaining)+"X";
            pixels.rect(x,captionY,112,10,shadow);
            pixels.text(label,x+5,captionY+1,gold);
            captionY+=10;
        }
        const auto& notice=overlay.notices[slot];
        auto caption=notice.until>world.tick() ? noticeText(notice.kind) :
            player.buildFeedbackUntil>world.tick() ? buildMessage(player.lastBuildStatus) :
            overlay.aimLocked[slot] ? "AIM LOCKED" : "";
        if (showNotices && !caption.empty())
        {
            pixels.rect(x,captionY,112,10,shadow);
            pixels.rect(x,captionY,2,10,color);
            pixels.text(caption,x+4,captionY+1,ice,1,false,caption.size()>18 ? -1 : 0);
        }
    }
}
} // namespace

void drawMatchHud(sf::RenderTarget &target, const World &world,
                  const std::array<std::string, maxPlayers> &controllers, const PlayOverlay &overlay,
                  bool effects, bool muted, bool showNotices, const ResourceManager& resources,
                  const std::array<PlayerFeedback,maxPlayers>& cues)
{
    HudPixels pixels(48000);
    const Tick decorationTick = effects ? world.tick() : 0;
    const int scale = overlay.uiScale;
    const bool large = scale == 2;
    pixels.rect(0, 0, 640, 56, midnight);
    for (int y = 0; y < 52; y += 3)
        pixels.rect(0, y, 640, 1, C(20, 32, 51));
    festiveFrame(pixels, 240, 4, 160, 47, gold, decorationTick);
    const auto seconds = (world.remainingTicks() + ticksPerSecond - 1) / ticksPerSecond;
    const std::string timer = std::to_string(seconds / 60) + ":" + (seconds % 60 < 10 ? "0" : "") +
                              std::to_string(seconds % 60);
    const bool hurry = seconds <= 30;
    const bool survival=world.rules().mode==MatchMode::LastSnowmanStanding;
    const unsigned matchPoint=showNotices ? matchPointMask(world) : 0;
    if (world.hill())
        pixels.centered("KING OF THE HILL",320,9,gold);
    else if (world.captureTheFlag())
        pixels.centered("CAPTURE THE FLAG",320,9,gold);
    else if (survival)
        pixels.centered("LAST SNOWMAN STANDING",320,9,gold);
    else if (scale == 1)
        pixels.centered(world.players().size()==2 ? "SNOWBALL DUEL" : "FREE FOR ALL", 320, 9, gold);
    const bool objective=world.hill() || survival || world.captureTheFlag();
    const bool compactTimer=objective && scale==2;
    const int timerY=compactTimer ? 19 : objective ? 17 : scale==2 ? 11 : 19;
    pixels.registerValue(timer,320,timerY,compactTimer || timer.size()>4 ? 2 : 3,hurry);
    if (matchPoint)
    {
        for (int x:{254,373})
        {
            pixels.rect(x,21,12,6,gold);
            for (int n:{0,5,10}) pixels.rect(x+n,18,2,4,ice);
            pixels.rect(x,28,12,1,orange);
        }
    }
    else
    {
        holly(pixels, 255, scale == 2 ? 16 : 24, false);
        holly(pixels, 374, scale == 2 ? 16 : 24, true);
    }
    std::string goal=survival ? "LIVES" :
        std::string(world.hill() || !large ? "FIRST TO " : "TO ") + std::to_string(world.rules().scoreLimit);
    if (overlay.practice) goal="PRACTICE";
    if (overlay.tutorial) goal="TUTORIAL";
    if (world.captureTheFlag() && (!overlay.practice || matchPoint))
        goal=matchPoint ? ((matchPoint&3)==3 ? "BOTH MATCH PT" : matchPoint&1 ? "A MATCH PT" : "B MATCH PT") :
            "FIRST TO "+std::to_string(world.rules().scoreLimit);
    else if (matchPoint)
        goal=world.players().size()==2 ? std::string(matchPointLabel(matchPoint,controllers[1]=="CPU",large)) :
            large ? "MATCH PT" : "MATCH POINT";
    pixels.centered(goal,320,large ? 35 : 42,gold,textWidth(goal,scale)>144 ? 1 : scale);
    if (hurry)
    {
        const int height = large ? 16 : 18;
        pixels.rect(247, 18, 2, height, orange);
        pixels.rect(391, 18, 2, height, orange);
    }

    if (world.captureTheFlag())
    {
        for (std::size_t team=0;team<2;++team)
        {
            const auto& flag=world.flags()[team];
            const std::string state=flag.carrier ? "P"+std::to_string(*flag.carrier+1) :
                flag.returnAt ? std::to_string((flag.returnAt-world.tick()+ticksPerSecond-1)/ticksPerSecond)+"S" : "HOME";
            // Stay between the inner players' notices, even with Large text.
            const auto score=std::to_string(world.teamScore(team));
            const int width=42*scale;
            const int left=team==0 ? 318-width : 322;
            const auto color=team==0 ? C(101,221,255) : gold;
            pixels.rect(left,56,width,8*scale+4,shadow);
            pixels.centered(team==0 ? "A" : "B",left+3*scale,58,color,scale);
            const int digits=score.size()>2 ? 1 : scale;
            pixels.centered(score,left+12*scale,58+3*(scale-digits),ice,digits);
            const int tracking=state.size()==4 ? -1 : 0;
            const int span=textWidth(state,scale)+tracking*(static_cast<int>(state.size())-1);
            pixels.text(state,left+30*scale-span/2,58,color,scale,false,tracking);
        }
    }
    if (const auto& hill=world.hill(); hill && showNotices)
    {
        const auto capturer=hill->capturer();
        const std::string state=hill->contested() ? "CONTESTED" :
            capturer ? "P"+std::to_string(*capturer+1)+" CAPTURING" : "HILL OPEN";
        const int half=textWidth(state,scale)/2+5;
        pixels.rect(320-half,56,half*2,8*scale+4,shadow);
        pixels.centered(state,320,58,hill->contested() ? orange : gold,scale);
        if (world.hillMoveImminent())
        {
            const auto next="NEXT HILL "+std::to_string((hill->movesAt-world.tick()+ticksPerSecond-1)/ticksPerSecond)+"S";
            const int nextHalf=textWidth(next,scale)/2+5;
            const int y=60+8*scale;
            pixels.rect(320-nextHalf,y,2*nextHalf,8*scale+4,shadow);
            pixels.centered(next,320,y+2,gold,scale);
        }
    }
    if (world.players().size()>2)
        drawCompactPlayers(pixels,world,controllers,overlay,decorationTick,matchPoint,showNotices,cues);
    else for (std::size_t i = 0; i < world.players().size(); ++i)
    {
        const auto &p = world.players()[i];
        const int left = i == 0 ? 8 : 412;
        const C color=playerAccent(overlay.players[i]);
        festiveFrame(pixels, left, 5, 220, 45, color, decorationTick);
        const auto& name=overlay.players[i].name;
        pixels.text(name,left+32,14,color,2,false,name.size()==10 ? -1 : 0);
        pixels.rect(left+142,11,28,19,shadow);
        pixels.rect(left+142,12,28,1,color);
        if (matchPoint & (1U<<i)) pixels.rect(left+142,29,28,1,gold);
        const std::string score=survival ? std::to_string(p.lives) :
            (p.score<10 ? "0" : "")+std::to_string(p.score);
        pixels.registerValue(score,left+156,score.size()>2 ? 17 : 14,score.size()>2 ? 1 : 2,cues[i].scorePop>0);
        for (int hp=0;hp<3;++hp)
            ornament(pixels,left+177+hp*12,10,color,hp<(survival ? p.lives : p.health),
                     hp==(survival ? p.lives : p.health) ? cues[i].flash : 0);
        const bool showCpu=controllers[i]=="CPU" && name!="CPU";
        pixels.centered(i==0 ? (showCpu ? "P1 CPU" : muted ? "P1 MUTE" : "P1") :
                        showCpu ? "P2 CPU" : "P2",left+191,24,color);
        const auto cooldown = [&](Tick until)
        {
            return until > world.tick()
                       ? (until - world.tick() + ticksPerSecond - 1) / ticksPerSecond
                       : 0;
        };
        abilityLine(pixels,world,i,left+10,scale,false,color);
        const auto progress = [&](Tick until, Tick duration)
        {
            return until <= world.tick() ? 1.0F
                                         : 1.0F - static_cast<float>(until - world.tick()) /
                                                      static_cast<float>(duration);
        };
        const bool disabled = p.health == 0 || world.tick() < p.stunnedUntil;
        meter(pixels, left + 10, 94,
              disabled ? 0 : progress(p.slideReady, world.rules().slideCooldownTicks()), color);
        meter(pixels, left + 118, 92, disabled ? 0 : progress(p.buildReady,p.buildReady-p.buildStartedAt),
              gold);

        int captionY=58;
        if (showNotices && p.power.kind!=PowerUp::None)
        {
            const auto title=powerUpName(p.power.kind);
            const auto compact=p.power.kind==PowerUp::GiantSnowball ? "GIANT" : title;
            const auto label=std::string(scale==2 ? compact : title)+" "+
                std::to_string(cooldown(p.power.expiresAt))+"S"+
                (p.power.throwsRemaining ? " "+std::to_string(p.power.throwsRemaining)+"X" : "");
            const int width=textWidth(label,scale);
            const int x=i==0 ? left+5 : left+215-width-13;
            pixels.rect(x-3,58,width+19,7*scale+4,shadow);
            pixels.rect(x,60,10,7*scale,C(145,65,57));
            pixels.text(title.substr(0,1),x+2,61,gold);
            pixels.text(label,x+13,60,gold,scale);
            captionY+=7*scale+5;
        }
        if (const auto& hill=world.hill())
        {
            const float capture=static_cast<float>(hill->progress[i])/World::hillPointTicks;
            const int leftEdge=i==0 ? 231 : 403;
            pixels.rect(leftEdge,9,6,40,shadow);
            const int filled=static_cast<int>(capture*38);
            pixels.rect(leftEdge+1,48-filled,4,filled,color);
        }
        const auto &notice = overlay.notices[i];
        std::string_view caption;
        if (notice.until > world.tick())
            caption = noticeText(notice.kind);
        else if (p.buildFeedbackUntil > world.tick())
            caption = buildMessage(p.lastBuildStatus);
        else if (overlay.aimLocked[i])
            caption = "AIM LOCKED";
        if (showNotices && !caption.empty())
        {
            const bool hit=notice.until>world.tick();
            const int width=std::max(textWidth(caption,scale),hit ? textWidth(name,scale) : 0);
            const int extra=hit ? 8*scale : 0;
            const int x = i == 0 ? left + 6 : left + 214 - width;
            pixels.rect(x - 3, captionY, width + 6, 7 * scale + 4 + extra, shadow);
            pixels.rect(x - 3, captionY, 2, 7 * scale + 4 + extra, color);
            if (hit) pixels.text(name,x,captionY+2,color,scale);
            pixels.text(caption,x,captionY+2+extra,color,scale);
        }
    }
    garland(pixels, decorationTick);
    if (overlay.exhibition)
        demoFooter(pixels, world, effects);
    else if (world.result()==MatchResult::Playing)
        weatherFooter(pixels, world, scale, muted, decorationTick);
    const bool duel=world.players().size()==2;
    for (std::size_t slot=0;slot<world.players().size();++slot)
    {
        const int left=duel ? (slot==0 ? 8 : 412) : compactLeft[slot];
        pixels.rect(left+7,9,22,23,playerAccent(overlay.players[slot]));
        pixels.rect(left+8,10,20,21,C(34,58,92));
    }
    pixels.draw(target);
    for (std::size_t slot=0;slot<world.players().size();++slot)
    {
        const int left=duel ? (slot==0 ? 8 : 412) : compactLeft[slot];
        sf::Sprite portrait(resources.playerTexture(slot,overlay.players[slot]),
            sf::IntRect({playerSprite::footX-10,playerSprite::idle*playerSprite::height+2},{20,21}));
        portrait.setPosition({static_cast<float>(left+8),10});
        target.draw(portrait);
    }
}
} // namespace snowstorm
