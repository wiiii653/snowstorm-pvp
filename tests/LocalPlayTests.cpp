#include "Exhibition.hpp"
#include "LocalPlay.hpp"
#include "MatchPoint.hpp"
#include "PlayerStyle.hpp"
#include "snowstorm/simulation/World.hpp"
#include "snowstorm/core/Input.hpp"
#include <catch2/catch_test_macros.hpp>

using namespace snowstorm;

TEST_CASE("Match point identifies either contender and clears after the match", "[local-play][hud]")
{
    REQUIRE(matchPointMask({3, 2}, 5, true) == 0);
    REQUIRE(matchPointMask({4, 2}, 5, true) == 1);
    REQUIRE(matchPointMask({2, 4}, 5, true) == 2);
    REQUIRE(matchPointMask({4, 4}, 5, true) == 3);
    REQUIRE(matchPointMask({0, 0}, 1, true) == 3);
    REQUIRE(matchPointMask({4, 4}, 5, false) == 0);
    REQUIRE(matchPointMask({5, 4}, 5, false) == 0);
    REQUIRE(matchPointMask({0, 0}, 0, true) == 0);
    REQUIRE(matchPointLabel(1, false, false) == "P1 MATCH POINT");
    REQUIRE(matchPointLabel(1, false, true) == "P1 MATCH PT");
    REQUIRE(matchPointLabel(2, false, false) == "P2 MATCH POINT");
    REQUIRE(matchPointLabel(2, false, true) == "P2 MATCH PT");
    REQUIRE(matchPointLabel(2, true, false) == "CPU MATCH POINT");
    REQUIRE(matchPointLabel(2, true, true) == "CPU MATCH PT");
    REQUIRE(matchPointLabel(3, false, false) == "BOTH MATCH POINT");
    REQUIRE(matchPointLabel(3, true, true) == "BOTH MATCH PT");
    REQUIRE(matchPointLabel(0, false, false).empty());
}

TEST_CASE("Local menus expose couch play actions and wrap selection", "[local-play][menus]")
{
    LocalMenu menu;
    MenuCommand command;
    command.confirm=true;
    REQUIRE(menu.input(command)==MenuAction::Start);
    command={}; command.vertical=-1;
    REQUIRE(menu.input(command)==MenuAction::None);
    REQUIRE(menu.selected==LocalMenu::titleRows-1);
    command={}; command.confirm=true;
    REQUIRE(menu.input(command)==MenuAction::Quit);
    menu.show(LocalScreen::Paused);
    command={}; command.vertical=-1;
    (void)menu.input(command);
    REQUIRE(menu.selected==6);
    command={}; command.confirm=true;
    REQUIRE(menu.input(command)==MenuAction::Title);
    menu.selected=5;
    REQUIRE(menu.input(command)==MenuAction::SwapControllers);
    menu.selected=2;
    REQUIRE(menu.input(command)==MenuAction::Settings);
    menu.selected=4;
    REQUIRE(menu.input(command)==MenuAction::Controls);
    command={}; command.back=true;
    REQUIRE(menu.input(command)==MenuAction::Resume);
    menu.show(LocalScreen::Results);
    REQUIRE(menu.input(command)==MenuAction::Title);
    command={}; command.start=true;
    REQUIRE(menu.input(command)==MenuAction::Restart);
}

TEST_CASE("Accessibility and binding menus save without requesting a new match", "[local-play][accessibility]")
{
    LocalMenu menu;
    menu.selected=3;
    MenuCommand command; command.confirm=true;
    REQUIRE(menu.input(command)==MenuAction::Accessibility);
    menu.show(LocalScreen::Accessibility);
    command={}; command.horizontal=1;
    REQUIRE(menu.input(command)==MenuAction::NextValue);
    command={}; command.confirm=true;
    REQUIRE(menu.input(command)==MenuAction::Apply);
    menu.selected=4;
    REQUIRE(menu.input(command)==MenuAction::KeyboardBindings);
    menu.selected=5;
    REQUIRE(menu.input(command)==MenuAction::ControllerBindings);
    menu.show(LocalScreen::KeyBindings);
    REQUIRE(menu.input(command)==MenuAction::CaptureBinding);
    menu.selected=16;
    REQUIRE(menu.input(command)==MenuAction::ResetBindings);
    command={}; command.back=true;
    REQUIRE(menu.input(command)==MenuAction::Cancel);
    menu.show(LocalScreen::Controls);
    menu.controlsPages=5;
    command={}; command.horizontal=-1;
    (void)menu.input(command);
    REQUIRE(menu.controlsPage==4);
}

TEST_CASE("Nested accessibility and help preserve the originating music stream", "[local-play][accessibility]")
{
    using S=LocalScreen;
    REQUIRE(titleMusicContext(S::Accessibility,S::Title,S::Title,S::Title,S::Paused));
    REQUIRE(titleMusicContext(S::KeyBindings,S::Title,S::Title,S::Settings,S::Paused));
    REQUIRE(titleMusicContext(S::PadBindings,S::Title,S::Title,S::Settings,S::Paused));
    REQUIRE(titleMusicContext(S::ControllerTest,S::Title,S::Settings,S::Title,S::Controls));
    REQUIRE_FALSE(titleMusicContext(S::Accessibility,S::Paused,S::Paused,S::Paused,S::Paused));
    REQUIRE_FALSE(titleMusicContext(S::Controls,S::Paused,S::Results,S::Title,S::Paused));
    REQUIRE_FALSE(titleMusicContext(S::Settings,S::Settings,S::Controls,S::Accessibility,S::ControllerTest));
    REQUIRE(titleMusicContext(S::PlayerStyle,S::Paused,S::Paused,S::Paused,S::Paused,S::Title));
    REQUIRE_FALSE(titleMusicContext(S::PlayerStyle,S::Title,S::Title,S::Title,S::Title,S::Results));
}

TEST_CASE("Player style menu changes outfits and saves without a new match", "[local-play][style]")
{
    LocalMenu menu;
    menu.selected=2;
    MenuCommand command; command.confirm=true;
    REQUIRE(menu.input(command)==MenuAction::PlayerStyle);
    menu.show(LocalScreen::PlayerStyle);
    command={}; command.horizontal=-1;
    REQUIRE(menu.input(command)==MenuAction::PreviousValue);
    command={}; command.vertical=1;
    (void)menu.input(command);
    REQUIRE(menu.selected==1);
    (void)menu.input(command);
    REQUIRE(menu.selected==0);
    command={}; command.start=true;
    REQUIRE(menu.input(command)==MenuAction::Apply);
    command={}; command.back=true;
    REQUIRE(menu.input(command)==MenuAction::Cancel);
}

TEST_CASE("Outfit cycling never selects the other player's outfit", "[local-play][style]")
{
    REQUIRE(cycleOutfit(Outfit::Blue,Outfit::Orange,1)==Outfit::Green);
    REQUIRE(cycleOutfit(Outfit::Green,Outfit::Orange,-1)==Outfit::Blue);
    REQUIRE(cycleOutfit(Outfit::Blue,Outfit::Orange,-1)==Outfit::Pink);
    REQUIRE(cycleOutfit(Outfit::Pink,Outfit::Blue,1)==Outfit::Orange);
    for (int current=0;current<outfitCount;++current)
        for (int taken=0;taken<outfitCount;++taken)
        {
            if (current==taken) continue;
            Outfit outfit=static_cast<Outfit>(current);
            for (int step=0;step<outfitCount*2;++step)
            {
                outfit=cycleOutfit(outfit,static_cast<Outfit>(taken),step%3==0 ? -1 : 1);
                REQUIRE(validOutfit(outfit));
                REQUIRE(static_cast<int>(outfit)!=taken);
            }
        }
}

TEST_CASE("Outfit recolouring swaps only team colours within each player block", "[local-play][style]")
{
    using playerStyle::palette;
    // Two columns by two rows: one player block per row.
    const auto& blue=palette(Outfit::Blue).team;
    const auto& orange=palette(Outfit::Orange).team;
    std::array<std::uint8_t,16> pixels{
        blue[0][0],blue[0][1],blue[0][2],255, 28,43,65,255,
        orange[4][0],orange[4][1],orange[4][2],255, blue[1][0],blue[1][1],blue[1][2],0};
    playerStyle::recolor(pixels.data(),2,2,Outfit::Green);
    const auto& green=palette(Outfit::Green).team;
    REQUIRE(pixels[0]==green[0][0]); REQUIRE(pixels[1]==green[0][1]); REQUIRE(pixels[2]==green[0][2]);
    REQUIRE(pixels[3]==255);
    REQUIRE(pixels[4]==28); REQUIRE(pixels[5]==43); REQUIRE(pixels[6]==65);
    REQUIRE(pixels[8]==green[4][0]); REQUIRE(pixels[9]==green[4][1]); REQUIRE(pixels[10]==green[4][2]);
    // Transparent pixels and the other block's source colours are not repainted.
    REQUIRE(pixels[12]==blue[1][0]); REQUIRE(pixels[15]==0);
    auto unchanged=pixels;
    playerStyle::recolor(unchanged.data(),2,2,Outfit::Blue);
    REQUIRE(unchanged[0]==green[0][0]);
}

TEST_CASE("Outfit palettes keep defaults and distinct readable identities", "[local-play][style]")
{
    REQUIRE(playerStyle::palette(Outfit::Blue).marker==playerStyle::Rgb{104,188,233});
    REQUIRE(playerStyle::palette(Outfit::Orange).marker==playerStyle::Rgb{255,170,82});
    for (int a=0;a<outfitCount;++a)
    {
        const auto& first=playerStyle::palettes[static_cast<std::size_t>(a)];
        REQUIRE(first.label.size()<=6);
        // Markers stay light enough to read on the dark ink badge behind them.
        REQUIRE(first.marker[0]+first.marker[1]+first.marker[2]>=330);
        for (int b=a+1;b<outfitCount;++b)
        {
            const auto& second=playerStyle::palettes[static_cast<std::size_t>(b)];
            REQUIRE(first.label!=second.label);
            REQUIRE(first.team[0]!=second.team[0]);
            REQUIRE(first.marker!=second.marker);
        }
    }
}

TEST_CASE("Rebinding swaps keyboard conflicts and sampled commands use new keys", "[local-play][bindings]")
{
    auto bindings=defaultKeyboardBindings;
    REQUIRE(rebindKey(bindings,0,4,KeyboardKey::K));
    REQUIRE(bindings[0][4]==KeyboardKey::K);
    REQUIRE(bindings[1][4]==KeyboardKey::F);
    REQUIRE_NOTHROW(validateBindings(bindings));
    REQUIRE_FALSE(rebindKey(bindings,0,7,KeyboardKey::Space));
    const auto input=sampleKeyboard(bindings[0],[](KeyboardKey key) {
        return key==KeyboardKey::K || key==KeyboardKey::Space || key==KeyboardKey::A;
    });
    REQUIRE(input.movement.x==-1);
    REQUIRE(input.movement.y==0);
    REQUIRE(input.throwHeld);
    REQUIRE(input.aimLocked);
    REQUIRE(input.anyHeld);
    REQUIRE_FALSE(sampleKeyboard(bindings[0],[](KeyboardKey key) { return key==KeyboardKey::F; }).throwHeld);
    REQUIRE_THROWS(rebindKey(bindings,0,4,KeyboardKey::M));
    REQUIRE_THROWS(rebindKey(bindings,0,4,static_cast<KeyboardKey>(999)));
    bindings[1][0]=bindings[0][0];
    REQUIRE_THROWS(validateBindings(bindings));
}

TEST_CASE("Pad rebinding preserves distinct assigned actions including conflicts", "[local-play][bindings]")
{
    auto bindings=defaultPadBindings;
    REQUIRE(defaultPadActions[2]==padBit(PadControl::LT));
    REQUIRE((defaultPadActions[1] & padBit(PadControl::LT))==0);
    REQUIRE(rebindPad(bindings,0,0,PadControl::LT));
    REQUIRE(bindings[0][0]==padBit(PadControl::LT));
    REQUIRE(bindings[0][2]==defaultPadActions[0]);
    REQUIRE_NOTHROW(validateBindings(bindings));
    REQUIRE_FALSE(rebindPad(bindings,0,0,PadControl::RT));
    REQUIRE((bindings[0][1] & padBit(PadControl::RT))==0);
    REQUIRE_NOTHROW(validateBindings(bindings));
    REQUIRE(bindings[1]==defaultPadActions);
    bindings[0][2]=0;
    REQUIRE_THROWS(validateBindings(bindings));
}

TEST_CASE("Setup and help share navigation without leaking combat actions", "[local-play][menus]")
{
    LocalMenu menu;
    menu.show(LocalScreen::Settings);
    MenuCommand command;
    command.vertical=-1;
    (void)menu.input(command);
    REQUIRE(menu.selected==setupRowCount(MatchMode::Points)-1);
    command={}; command.horizontal=1;
    REQUIRE(menu.input(command)==MenuAction::NextValue);
    command={}; command.confirm=true;
    REQUIRE(menu.input(command)==MenuAction::Apply);
    command={}; command.back=true;
    REQUIRE(menu.input(command)==MenuAction::Cancel);
    menu.show(LocalScreen::Controls);
    command={}; command.horizontal=-1;
    (void)menu.input(command);
    REQUIRE(menu.controlsPage==1);
    (void)menu.input(command);
    REQUIRE(menu.controlsPage==0);
    command={}; command.confirm=true;
    REQUIRE(menu.input(command)==MenuAction::Cancel);
    menu.show(LocalScreen::Playing);
    REQUIRE(menu.input(command)==MenuAction::None);
    command={}; command.start=true;
    REQUIRE(menu.input(command)==MenuAction::Pause);
    menu.show(LocalScreen::ControllerTest);
    command.back=command.confirm=true;
    command.vertical=1;
    REQUIRE(menu.input(command)==MenuAction::None);
    REQUIRE(menu.selected==0);
}

TEST_CASE("Held fire uses exact normal cooldowns even during a rapid slide", "[local-play][combat]")
{
    auto arena=defaultArena();
    arena.props.clear();
    arena.obstacles.clear();
    World world({},arena);
    // A shot immediately before the slide must keep its normal deadline.
    world.step({}, {true,false});
    const auto deadline=world.players()[0].throwReady;
    for (int tick=0;tick<14;++tick)
    {
        const bool request=heldThrowRequested(true,world.tick()+1,world.players()[0].throwReady);
        REQUIRE_FALSE(request);
        world.step({}, {request,false}, {}, {}, {}, {tick==0,false});
        REQUIRE(world.players()[0].throwReady==deadline);
        REQUIRE(world.players()[0].slideShotsRemaining==3);
    }
    REQUIRE(heldThrowRequested(true,world.tick()+1,world.players()[0].throwReady));
    world.step({}, {true,false});
    REQUIRE(world.players()[0].slideShotsRemaining==2);
    REQUIRE_FALSE(heldThrowRequested(false,world.tick()+1,world.players()[0].throwReady));
    // A fresh manual press can still bypass cooldown, one press per fixed tick.
    world.step({}, {true,false});
    REQUIRE(world.players()[0].slideShotsRemaining==1);
    REQUIRE_FALSE(heldThrowRequested(true,world.tick()+1,world.players()[0].throwReady));
}

TEST_CASE("Match introduction pauses safely and resets for a rematch", "[local-play][intro]")
{
    MatchIntro intro;
    REQUIRE_FALSE(intro.active());
    intro.reset();
    REQUIRE(intro.count()==3);
    REQUIRE_FALSE(intro.advance(10,false));
    REQUIRE(intro.remaining==3);
    REQUIRE_FALSE(intro.advance(-1,true));
    // A stalled frame cannot skip the presentation.
    REQUIRE_FALSE(intro.advance(10,true));
    REQUIRE(intro.remaining==2.75);
    for(int i=0;i<3;++i) REQUIRE_FALSE(intro.advance(0.25,true));
    REQUIRE(intro.count()==2);
    REQUIRE_FALSE(intro.advance(1,false));
    REQUIRE(intro.count()==2);
    for(int i=0;i<4;++i) REQUIRE_FALSE(intro.advance(0.25,true));
    REQUIRE(intro.count()==1);
    for(int i=0;i<3;++i) REQUIRE_FALSE(intro.advance(0.25,true));
    REQUIRE(intro.advance(0.25,true));
    REQUIRE_FALSE(intro.active());
    REQUIRE(intro.count()==0);
    REQUIRE_FALSE(intro.advance(1,true));
    intro.reset();
    REQUIRE(intro.count()==3);
    LocalMenu menu; menu.show(LocalScreen::Results);
    REQUIRE(menu.input({0,0,true,false,false})==MenuAction::Restart);
}

TEST_CASE("Last Snowman Standing setup skips the score row and wraps at weather", "[menus]")
{
    LocalMenu menu;
    menu.show(LocalScreen::Settings);
    constexpr auto mode=MatchMode::LastSnowmanStanding;
    REQUIRE(setupRow(menu.selected,mode)==SetupRow::Mode);
    MenuCommand command;
    command.vertical=-1;
    (void)menu.input(command,mode);
    REQUIRE(setupRow(menu.selected,mode)==SetupRow::Weather);
    command.vertical=1;
    for (int i=0;i<4;++i) (void)menu.input(command,mode);
    REQUIRE(setupRow(menu.selected,mode)==SetupRow::Duration);
    REQUIRE(setupRow(menu.selected,MatchMode::Points)==SetupRow::Score);
}

TEST_CASE("Title exhibition respects idle time and runs an isolated fixed step match", "[menus][demo]")
{
    AttractMode mode;
    const auto arena=defaultArena();
    for (int i=0;i<100;++i) mode.advance(.25,arena,false);
    REQUIRE_FALSE(mode.current());
    for (int i=0;i<79;++i) mode.advance(.25,arena,true);
    REQUIRE_FALSE(mode.current());
    mode.advance(.25,arena,true);
    REQUIRE(mode.current());
    REQUIRE(mode.current()->world.tick()==0);
    mode.advance(.2,arena,true);
    REQUIRE(mode.current()->world.tick()==6);
    REQUIRE(mode.current()->world.rules().weather==WeatherMode::Snow);
    mode.cancel();
    REQUIRE_FALSE(mode.current());
    mode.start(arena);
    REQUIRE(mode.current()->world.rules().weather==WeatherMode::Blizzard);
    for (int i=0;i<122 && mode.current()->world.result()==MatchResult::Playing;++i)
        mode.advance(.25,arena,false);
    REQUIRE(mode.current()->world.result()!=MatchResult::Playing);
    for (int i=0;i<12;++i) mode.advance(.25,arena,false);
    REQUIRE_FALSE(mode.current());
}
