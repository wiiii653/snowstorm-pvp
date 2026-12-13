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
    HudPixels()
    {
        vertices_.reserve(36000);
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
    void text(std::string_view value, int x, int y, C color, int scale = 1, bool chrome = false)
    {
        if (chrome)
            text(value, x + 1, y + 1, shadow, scale);
        constexpr std::array<C, 7> metal{{{155, 190, 205},
                                          {224, 244, 240},
                                          {250, 252, 231},
                                          {152, 196, 213},
                                          {116, 158, 186},
                                          {216, 239, 238},
                                          {163, 199, 213}}};
        for (const char c : value)
        {
            const int index = c >= 'A' && c <= 'Z'   ? c - 'A'
                              : c >= '0' && c <= '9' ? 26 + c - '0'
                                                     : -1;
            for (int row = 0; row < 7; ++row)
            {
                unsigned bits = 0;
                if (index >= 0)
                    bits = snowstorm::bitmap::glyphs[static_cast<std::size_t>(index)]
                                                    [static_cast<std::size_t>(row)];
                else if (c == ':' && (row == 2 || row == 5))
                    bits = 4;
                else if (c == '/' && row >= 1 && row <= 5)
                    bits = 1U << (row - 1);
                else if (c=='+' && row>=1 && row<=5)
                    bits=row==3 ? 31U : 4U;
                else if (c == '-' && row == 3)
                    bits = 31;
                else if (c == '.' && row == 6)
                    bits = 4;
                for (int col = 0; col < 5; ++col)
                    if (bits & (16U >> col))
                        rect(x + col * scale, y + row * scale, scale, scale,
                             chrome ? metal[static_cast<std::size_t>(row)] : color);
            }
            x += 6 * scale;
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

void festiveFrame(HudPixels &pixels, int x, int y, int width, int height, C accent,
                  snowstorm::Tick tick)
{
    pixels.rect(x + 3, y + 2, width - 2, height, shadow);
    pixels.rect(x + 2, y, width - 4, height, C(88, 117, 137));
    pixels.rect(x, y + 3, width, height - 6, C(88, 117, 137));
    pixels.rect(x + 2, y + 2, width - 4, height - 4, midnight);
    for (int row = 4; row < height - 3; row += 3)
        pixels.rect(x + 4, y + row, width - 8, 1, C(19, 30, 48));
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
}

void ornament(HudPixels &pixels, int x, int y, C color, bool filled)
{
    pixels.rect(x + 4, y, 3, 2, gold);
    constexpr std::array<unsigned, 10> mask{{48, 120, 252, 510, 1023, 1023, 510, 252, 120, 48}};
    for (int row = 0; row < 10; ++row)
        for (int col = 0; col < 10; ++col)
            if (mask[static_cast<std::size_t>(row)] & (512U >> col))
                pixels.rect(x + col, y + 2 + row, 1, 1, C(98, 129, 149));
    if (filled)
    {
        pixels.rect(x + 3, y + 4, 4, 7, color);
        pixels.rect(x + 2, y + 5, 6, 5, color);
        pixels.rect(x + 1, y + 6, 8, 3, color);
        pixels.rect(x + 3, y + 4, 2, 2, ice);
        pixels.rect(x + 5, y + 10, 2, 1, C(76, 107, 132));
    }
    else
        pixels.rect(x + 4, y + 6, 2, 2, C(40, 58, 78));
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
        return "BULBS HIT / DUCKING";
    case N::TreeBump:
        return "TREE BUMP / STUNNED";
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
    pixels.rect(x, 47, width, 2, shadow);
    const int fill = static_cast<int>(std::round(width * std::clamp(ready, 0.0F, 1.0F)));
    for (int n = 0; n < fill; n += 4)
        pixels.rect(x + n, 47, std::min(3, fill - n), 1, color);
    if (fill > 0)
        pixels.rect(x, 48, fill, 1, C(62, 103, 123));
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
    pixels.rect(icon - 2, y, 12, 11, C(38, 65, 83));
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
    pixels.rect(x + 2, y + 2, width - 4, height - 4, C(16, 28, 47, 204));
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

void drawMenuSelection(sf::RenderTarget &target, sf::Vector2f position, sf::Vector2f size)
{
    HudPixels pixels;
    const int x = static_cast<int>(std::round(position.x));
    const int y = static_cast<int>(std::round(position.y));
    const int width = static_cast<int>(std::round(size.x));
    const int height = static_cast<int>(std::round(size.y));
    pixels.rect(x + 2, y, width - 4, height, C(47, 83, 104, 200));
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
    pixels.text(label, static_cast<int>(std::round(position.x)),
                static_cast<int>(std::round(position.y)), ice, scale, true);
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
void drawCompactPlayers(HudPixels& pixels, const World& world,
                        const std::array<std::string,maxPlayers>& controllers,
                        const PlayOverlay& overlay, Tick decorationTick,
                        unsigned matchPoint, bool showNotices)
{
    const bool survival=world.rules().mode==MatchMode::LastSnowmanStanding;
    constexpr std::array<int,maxPlayers> positions{5,122,406,523};
    for (std::size_t slot=0;slot<world.players().size();++slot)
    {
        const int x=positions[slot];
        const auto& player=world.players()[slot];
        const auto& profile=overlay.players[slot];
        const auto color=playerAccent(profile);
        const auto role="P"+std::to_string(slot+1);
        const auto seconds=[&](Tick deadline) {
            return deadline>world.tick() ? (deadline-world.tick()+ticksPerSecond-1)/ticksPerSecond : 0;
        };
        festiveFrame(pixels,x,4,112,47,color,decorationTick);
        for (int hp=0;hp<3;++hp)
            ornament(pixels,x+58+hp*14,10,color,hp<(survival ? player.lives : player.health));
        pixels.text(role,x+7,9,color,2);
        pixels.rect(x+32,8,25,17,shadow);
        if (matchPoint & (1U<<slot)) pixels.rect(x+32,24,25,1,gold);
        const auto value=std::to_string(survival ? player.lives : player.score);
        pixels.centered(value,x+44,9,ice,value.size()>2 ? 1 : 2,true);
        const auto name=profile.name==role ? (controllers[slot].empty() ? "KEYBOARD" : controllers[slot]) : profile.name;
        pixels.text(name,x+7,26,color);
        const auto walls=std::count_if(world.walls().begin(),world.walls().end(),[slot](const auto& wall) {
            return wall.owner==slot;
        });
        const auto slide=seconds(player.slideReady);
        if (player.health==0)
            pixels.text(survival && player.lives==0 ? "ELIMINATED" : "BACK "+std::to_string(seconds(player.respawnAt))+"S",x+7,36,color);
        else if (world.tick()<player.stunnedUntil)
            pixels.text("STUNNED",x+7,36,color);
        else if (world.tick()<player.slideUntil)
            pixels.text("SLIDING",x+7,36,color);
        else
        {
            pixels.text(slide ? "SLIDE "+std::to_string(slide)+"S" : "SLIDE OK",x+7,36,color);
            pixels.text("WALL "+std::to_string(walls)+"/3",x+60,36,color);
        }
        if (const auto& hill=world.hill())
        {
            const int progress=static_cast<int>(98*hill->progress[slot]/World::hillPointTicks);
            pixels.rect(x+7,44,98,2,shadow);
            pixels.rect(x+7,44,progress,2,color);
        }
        else
        {
            const auto bar=[&](int left, Tick start, Tick ready, C tint) {
                const auto total=ready-start;
                const auto remaining=ready>world.tick() ? ready-world.tick() : 0;
                const int width=remaining && total ? 45-static_cast<int>(45*remaining/total) : 45;
                pixels.rect(left,44,45,2,shadow);
                pixels.rect(left,44,width,2,tint);
            };
            bar(x+7,player.slideReady ? player.slideReady-world.rules().slideCooldownTicks() : 0,player.slideReady,color);
            bar(x+58,player.buildStartedAt,player.buildReady,gold);
        }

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
            pixels.text(caption.substr(0,17),x+5,captionY+1,color);
        }
    }
}
} // namespace

void drawMatchHud(sf::RenderTarget &target, const World &world,
                  const std::array<std::string, maxPlayers> &controllers, const PlayOverlay &overlay,
                  bool effects, bool muted, bool showNotices)
{
    HudPixels pixels;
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
        pixels.centered("KING OF THE HILL",320,8,gold);
    else if (survival)
        pixels.centered("LAST SNOWMAN STANDING",320,8,gold);
    else if (scale == 1)
        pixels.centered(world.players().size()==2 ? "SNOWBALL DUEL" : "FREE FOR ALL", 320, 9, gold);
    const bool compactTimer=(world.hill() || survival) && scale==2;
    const int timerY=compactTimer ? 19 : (world.hill() || survival) ? 17 : scale==2 ? 11 : 19;
    pixels.centered(timer,320,timerY,hurry ? orange : ice,compactTimer ? 2 : 3,!hurry);
    holly(pixels, 255, scale == 2 ? 16 : 24, false);
    holly(pixels, 374, scale == 2 ? 16 : 24, true);
    std::string goal=survival ? "LIVES" :
        std::string(world.hill() || !large ? "FIRST TO " : "TO ") + std::to_string(world.rules().scoreLimit);
    if (matchPoint)
        goal=world.players().size()==2 ? std::string(matchPointLabel(matchPoint,controllers[1]=="CPU",large)) :
            large ? "MATCH PT" : "MATCH POINT";
    pixels.centered(goal,320,large ? 35 : 42,gold,textWidth(goal,scale)>144 ? 1 : scale);
    if (hurry)
    {
        const int height = large ? 16 : 18;
        pixels.rect(247, 18, 2, height, orange);
        pixels.rect(391, 18, 2, height, orange);
    }

    if (const auto& hill=world.hill(); hill && showNotices)
    {
        const auto capturer=hill->capturer();
        const std::string state=hill->contested() ? "CONTESTED" :
            capturer ? "P"+std::to_string(*capturer+1)+" CAPTURING" : "HILL OPEN";
        const int half=textWidth(state,scale)/2+5;
        pixels.rect(320-half,56,half*2,8*scale+4,shadow);
        pixels.centered(state,320,58,hill->contested() ? orange : gold,scale);
        if (hill->movesAt>world.tick() && hill->movesAt-world.tick()<=World::hillWarningTicks)
        {
            const auto next="NEXT HILL "+std::to_string((hill->movesAt-world.tick()+ticksPerSecond-1)/ticksPerSecond)+"S";
            const int nextHalf=textWidth(next,scale)/2+5;
            const int y=60+8*scale;
            pixels.rect(320-nextHalf,y,2*nextHalf,8*scale+4,shadow);
            pixels.centered(next,320,y+2,gold,scale);
        }
    }
    if (world.players().size()>2)
        drawCompactPlayers(pixels,world,controllers,overlay,decorationTick,matchPoint,showNotices);
    else for (std::size_t i = 0; i < world.players().size(); ++i)
    {
        const auto &p = world.players()[i];
        const int left = i == 0 ? 8 : 412;
        const C color=playerAccent(overlay.players[i]);
        festiveFrame(pixels, left, 5, 220, 45, color, decorationTick);
        const auto& name=overlay.players[i].name;
        pixels.text(name,left+11,13,color,2);
        pixels.rect(left+131,11,34,19,shadow);
        pixels.rect(left+132,12,32,1,color);
        if (matchPoint & (1U<<i)) pixels.rect(left+132,29,32,1,gold);
        const std::string score=survival ? std::to_string(p.lives) :
            (p.score<10 ? "0" : "")+std::to_string(p.score);
        pixels.centered(score,left+148,15,ice,score.size()>2 ? 1 : 2,true);
        for (int hp=0;hp<3;++hp)
            ornament(pixels,left+169+hp*14,11,color,hp<(survival ? p.lives : p.health));
        pixels.centered(i==0 ? (muted ? "P1 MUTE" : "P1") : controllers[i]=="CPU" ? "P2 CPU" : "P2",left+188,24,color);
        const auto cooldown = [&](Tick until)
        {
            return until > world.tick()
                       ? (until - world.tick() + ticksPerSecond - 1) / ticksPerSecond
                       : 0;
        };
        const auto slide = cooldown(p.slideReady), build = cooldown(p.buildReady);
        const auto walls = std::count_if(world.walls().begin(), world.walls().end(),
                                         [i](const auto &wall) { return wall.owner == i; });
        std::string status = "SLIDE " + (slide ? std::to_string(slide) + "S" : "OK") + " W" +
                             std::to_string(walls) + "/3" +
                             (build ? " " + std::to_string(build) + "S" : "");
        if (p.health == 0)
            status = survival && p.lives==0 ? "ELIMINATED" : "RESPAWN " + std::to_string(cooldown(p.respawnAt)) + "S";
        else if (world.tick() < p.stunnedUntil)
            status = "STUNNED";
        else if (world.tick() < p.slideUntil)
            status = "SLIDING " + std::to_string(p.slideShotsRemaining) + " SHOTS";
        pixels.text(status, left + 11, 33, color, scale);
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
    pixels.draw(target);
}
} // namespace snowstorm
