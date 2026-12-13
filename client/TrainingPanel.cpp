#include "TrainingPanel.hpp"
#include "MenuStyle.hpp"
#include <SFML/Graphics/RectangleShape.hpp>

namespace snowstorm
{
namespace
{
std::string padButton(PadMask mask, bool playstation)
{
    constexpr std::array<std::string_view,10> sony{
        "CROSS","CIRCLE","SQUARE","TRIANGLE","L1","R1","L2","R2","L3","R3"};
    // Prefer a trigger if several controls are bound.
    for (int i:{7,6,0,1,2,3,4,5,8,9})
        if (mask & (1U<<i)) return std::string((playstation ? sony : padControlNames)[i]);
    return {};
}
}

void drawLesson(sf::RenderTarget& target, const Tutorial& tutorial, const World& world,
                const Settings& settings, std::string_view pad)
{
    const bool gamepad=!pad.empty();
    const bool sony=pad=="PS4" || pad=="PS5";
    const auto key=[&](int index) { return std::string(keyName(settings.keyboardBindings[0][index])); };
    const auto action=[&](int index) {
        return gamepad ? padButton(settings.padBindings[0][index],sony) : key(4+index);
    };
    const auto step=tutorial.lesson;
    const auto& player=world.players()[0];
    std::string cap=gamepad ? "L STICK" : key(3);
    std::string hint;
    switch (step)
    {
    case Lesson::Move: hint="WALK RIGHT TO GET MOVING"; break;
    case Lesson::Aim:
        if (gamepad) { cap="R STICK"; hint="AIM RIGHT TO HIT P2"; }
        else if (player.facing.x<.99F) hint="TAP RIGHT TO AIM AT P2";
        else { cap=action(0); hint="THROW AT P2"; }
        break;
    case Lesson::Hold:
        cap=gamepad ? "R STICK" : action(0);
        hint=gamepad || settings.keyboardAutoFire ? "HOLD FOR THREE SHOTS" : "AUTO OFF / TAP THREE TIMES";
        break;
    case Lesson::Wall:
        cap=action(1);
        hint="BUILD TO BLOCK A SHOT";
        break;
    case Lesson::Slide:
        cap=action(2);
        hint=world.snowballs().empty() ? "WAIT FOR A SHOT THEN SLIDE" : "SLIDE INTO THE SHOT NOW";
        break;
    case Lesson::Gift:
        if (player.power.kind!=PowerUp::None)
        {
            cap=action(0);
            hint="THROW A GIANT SNOWBALL";
        }
        else hint="WALK ONTO THE PRESENT";
        break;
    case Lesson::Hill: hint="HOLD THE RING ALONE FOR 1S"; break;
    case Lesson::Duel:
        if (world.tick()>5*ticksPerSecond) return; // Give the duel the full arena.
        cap=action(0);
        hint="60S VS EASY / MOST KOS WIN";
        break;
    }

    const int scale=settings.uiScale;
    const int y=player.position.y>14 ? 78 : 255;
    const auto box=[&](int x,int top,int width,int height,sf::Color color) {
        sf::RectangleShape shape({float(width),float(height)});
        shape.setPosition({float(x),float(y+top)});
        shape.setFillColor(color);
        target.draw(shape);
    };
    const auto text=[&](std::string_view s,int x,int top,sf::Color color) {
        drawBitmapText(target,s,{float(x),float(y+top)},color,scale,0);
    };
    const sf::Color gold(255,221,117),ice(161,226,255),ink(15,35,70);
    const int left=scale==2 ? 40 : 135;
    drawMenuPanel(target,{float(left),float(y)},{float(640-left*2),78});
    const int x=left+18;
    text("LESSON "+std::to_string(static_cast<int>(step)+1)+"/8",x,13,gold);
    for (int i=0;i<lessonCount;++i)
    {
        const int cx=622-left-(lessonCount-i)*16;
        const auto color=(settings.tutorialStars&(1<<i)) ? gold : sf::Color(77,111,155);
        constexpr int star[]{8,8,28,127,62,28,54,34};
        for (int row=0;row<8;++row)
            for (int col=0;col<7;++col)
                if (star[row]&(64>>col)) box(cx+col*2,11+row*2,2,2,color);
        if (i==static_cast<int>(step)) box(cx,28,14,1,ice);
    }
    if (step==Lesson::Hold)
        for (int i=0;i<3;++i)
            box(622-left-47+i*16,37,12,8,unsigned(i)<tutorial.heldShots ? gold : sf::Color(77,111,155));
    const int width=10+static_cast<int>(cap.size())*6*scale;
    box(x,33,width,7*scale+7,sf::Color(78,141,199));
    box(x,32,width,7*scale+5,ice);
    text(cap,x+5,35,ink);
    text(hint,x+width+10,35,sf::Color::White);
    text(sony ? "OPTIONS / RETRY  SKIP  BACK  TITLE" :
         gamepad ? "START / RETRY  SKIP  BACK  TITLE" : "ESC / RETRY  SKIP  BACK  TITLE",x,55,ice);
}
}
