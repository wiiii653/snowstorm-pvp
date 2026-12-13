#include "TagLayout.hpp"
#include "MenuAnimation.hpp"
#include "BitmapFont.hpp"
#include "DisplayFeedback.hpp"
#include "Exhibition.hpp"
#include "LocalPlay.hpp"
#include "MatchPoint.hpp"
#include "PlayerSprite.hpp"
#include "snowstorm/simulation/World.hpp"
#include "snowstorm/core/Input.hpp"
#include <catch2/catch_test_macros.hpp>

using namespace snowstorm;

TEST_CASE("Match point identifies either contender and clears after the match", "[local-play][hud]")
{
    REQUIRE(matchPointMask({3, 2}, 5, true, 2) == 0);
    REQUIRE(matchPointMask({4, 2}, 5, true, 2) == 1);
    REQUIRE(matchPointMask({2, 4}, 5, true, 2) == 2);
    REQUIRE(matchPointMask({4, 4}, 5, true, 2) == 3);
    REQUIRE(matchPointMask({0, 0}, 1, true, 2) == 3);
    REQUIRE(matchPointMask({4, 4}, 5, false, 2) == 0);
    REQUIRE(matchPointMask({5, 4}, 5, false, 2) == 0);
    REQUIRE(matchPointMask({0, 0}, 0, true, 2) == 0);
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
    menu.selected=2;
    MenuCommand command; command.confirm=true;
    REQUIRE(menu.input(command)==MenuAction::Accessibility);
    menu.show(LocalScreen::Accessibility);
    command={}; command.horizontal=1;
    REQUIRE(menu.input(command)==MenuAction::NextValue);
    command={}; command.confirm=true;
    REQUIRE(menu.input(command)==MenuAction::Apply);
    command={}; command.vertical=-1;
    REQUIRE(menu.input(command)==MenuAction::None);
    REQUIRE(menu.selected==11);
    REQUIRE(menu.input(command)==MenuAction::None);
    REQUIRE(menu.selected==10);
    REQUIRE(menu.input(command)==MenuAction::None);
    REQUIRE(menu.selected==9);
    command={}; command.horizontal=-1;
    REQUIRE(menu.input(command)==MenuAction::PreviousValue);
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
    REQUIRE(titleMusicContext(S::Players,S::Paused,S::Paused,S::Paused,S::Paused,S::Title));
    REQUIRE_FALSE(titleMusicContext(S::Players,S::Title,S::Title,S::Title,S::Title,S::Results));
}

TEST_CASE("Cycling profile colors skips every occupied palette", "[local-play][profiles]")
{
    auto profiles=defaultPlayerProfiles;
    cycleProfileColor(profiles,0,1);
    REQUIRE(profiles[0].colorId==4);
    cycleProfileColor(profiles,0,-1);
    REQUIRE(profiles[0].colorId==0);
    cycleProfileColor(profiles,0,-1);
    REQUIRE(profiles[0].colorId==5);
    for (std::size_t slot=0;slot<profiles.size();++slot)
        for (int step=0;step<12;++step)
        {
            cycleProfileColor(profiles,slot,step%3==0 ? -1 : 1);
            REQUIRE(profiles[slot].colorId<playerColorIds.size());
            for (std::size_t other=0;other<profiles.size();++other)
                if (slot!=other) REQUIRE(profiles[slot].colorId!=profiles[other].colorId);
        }
}

TEST_CASE("Unified outfit ramps remap only the current bank and retain distinct markers", "[local-play][style]")
{
    using namespace playerSprite;
    REQUIRE(palettes[0][1]==0x68bce9);
    REQUIRE(palettes[1][1]==0xffaa52);
    REQUIRE(remapPixel(0x3984cfff,0,2,0)==0x349654ff);
    REQUIRE(remapPixel(0x4ea09fff,1,2,0)==0xd64246ff);
    REQUIRE(remapPixel(0x1c2b41ff,0,2,0)==0x1c2b41ff);
    REQUIRE(remapPixel(0x68bce900,1,2,0)==0x68bce900);
    for (std::size_t a=0;a<palettes.size();++a)
        for (std::size_t b=a+1;b<palettes.size();++b)
        {
            REQUIRE(palettes[a][0]!=palettes[b][0]);
            REQUIRE(palettes[a][1]!=palettes[b][1]);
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
    REQUIRE(menu.selected==LocalMenu::settingsRows-1);
    command={}; command.confirm=true;
    REQUIRE(menu.input(command)==MenuAction::Players);
    menu.selected=0;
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

TEST_CASE("Players pages and saves route to their originating menu", "[local-play][profiles]")
{
    LocalMenu menu;
    MenuCommand confirm;
    confirm.confirm=true;
    menu.selected=4;
    REQUIRE(menu.input(confirm)==MenuAction::Players);
    menu.show(LocalScreen::Players);
    REQUIRE(menu.input(confirm)==MenuAction::NextValue);
    menu.selected=1;
    REQUIRE(menu.input(confirm)==MenuAction::EditName);
    REQUIRE(menu.input({-1})==MenuAction::PreviousValue);
    menu.selected=4;
    REQUIRE(menu.input(confirm)==MenuAction::Apply);
    REQUIRE(menu.input({0,0,false,true})==MenuAction::Cancel);
    using S=LocalScreen;
    REQUIRE(titleMusicContext(S::Players,S::Title,S::Paused,S::Paused,S::Paused,S::Settings));
    REQUIRE_FALSE(titleMusicContext(S::Players,S::Paused,S::Title,S::Title,S::Title,S::Settings));
}
TEST_CASE("Last Snowman Standing setup skips the score row and wraps at Players", "[menus]")
{
    LocalMenu menu;
    menu.show(LocalScreen::Settings);
    constexpr auto mode=MatchMode::LastSnowmanStanding;
    REQUIRE(setupRow(menu.selected,mode)==SetupRow::Mode);
    MenuCommand command;
    command.vertical=-1;
    (void)menu.input(command,mode);
    REQUIRE(setupRow(menu.selected,mode)==SetupRow::Players);
    command.vertical=1;
    for (int i=0;i<4;++i) (void)menu.input(command,mode);
    REQUIRE(setupRow(menu.selected,mode)==SetupRow::Duration);
    REQUIRE(setupRow(menu.selected,MatchMode::FreeForAll)==SetupRow::Score);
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
    MatchRules rules;
    rules.playerCount=4;
    rules.mode=MatchMode::LastSnowmanStanding;
    mode.start(arena,rules);
    REQUIRE(mode.current()->world.players().size()==4);
    REQUIRE(mode.current()->world.rules().mode==rules.mode);
    REQUIRE(mode.current()->world.rules().weather==WeatherMode::Blizzard);
    for (int i=0;i<122 && mode.current()->world.result()==MatchResult::Playing;++i)
        mode.advance(.25,arena,false);
    REQUIRE(mode.current()->world.result()!=MatchResult::Playing);
    for (int i=0;i<12;++i) mode.advance(.25,arena,false);
    REQUIRE_FALSE(mode.current());
}

TEST_CASE("CTF exhibitions only launch with equal teams", "[menus][demo][ctf]")
{
    AttractMode mode;
    const auto arena=defaultArena();
    MatchRules rules;
    rules.mode=MatchMode::CaptureTheFlag;
    rules.playerCount=3;
    REQUIRE_THROWS_AS(mode.start(arena,rules),std::invalid_argument);
    REQUIRE_FALSE(mode.current());
    for (std::size_t count:{2,4})
    {
        rules.playerCount=count;
        mode.start(arena,rules);
        REQUIRE(mode.current()->world.players().size()==count);
        mode.cancel();
        for (int i=0;i<80;++i) mode.advance(.25,arena,true,rules);
        REQUIRE(mode.current());
        REQUIRE(mode.current()->world.players().size()==count);
        mode.cancel();
    }
}

TEST_CASE("Screen reveals freeze off screen and cut instantly without motion", "[local-play][display]")
{
    using S=LocalScreen;
    ScreenTransition transition;
    REQUIRE(transition.progress(S::Title)==0);
    transition.advance(0.5,true,S::Title,true);
    REQUIRE(transition.progress(S::Title)==1);
    for (auto screen:{S::Playing,S::Results})
    {
        transition.start(screen);
        transition.advance(0.1,true,screen,true);
        const auto first=transition.progress(screen);
        REQUIRE(first>0);
        REQUIRE(first<1);
        transition.advance(0.5,false,screen,true);
        transition.advance(0.5,true,S::Accessibility,true);
        REQUIRE(transition.progress(S::Accessibility)==1);
        REQUIRE(transition.progress(screen)==first);
        transition.advance(0,true,screen,false);
        REQUIRE(transition.progress(screen)==1);
    }
    REQUIRE(matchPointWarmth(0,false)==matchPointWarmth(22,false));
    REQUIRE(matchPointWarmth(22,true)>matchPointWarmth(67,true));
    REQUIRE(matchPointWarmth(0,true)==matchPointWarmth(3*ticksPerSecond,true));
}

TEST_CASE("Menu motion follows only the visible focused panel", "[local-play][hud]")
{
    MenuAnimation menu;
    menu.update(LocalScreen::Title,0,true,true);
    REQUIRE(menu.offset()==18);
    menu.update(LocalScreen::Title,0.05,true,true);
    REQUIRE(menu.offset()==8);
    REQUIRE(menu.tick()==3);
    menu.update(LocalScreen::Title,1,false,true);
    REQUIRE(menu.offset()==8);
    REQUIRE(menu.tick()==3);
    menu.update(LocalScreen::Players,1,true,true);
    REQUIRE(menu.offset()==0);
    REQUIRE(menu.tick()==60);
    menu.update(LocalScreen::Title,0,true,true);
    REQUIRE(menu.tick()==3);
    menu.update(LocalScreen::Title,0,true,false);
    REQUIRE(menu.offset()==0);
    REQUIRE(menu.tick()==0);
}

TEST_CASE("Cabinet font covers printable ASCII, arrows, caps and timer", "[local-play][hud]")
{
    const auto visible=[](const auto& glyph) {
        return std::any_of(glyph.begin(),glyph.end(),[](auto row){ return row!=0; });
    };
    REQUIRE(bitmap::body.size()==95+4);
    REQUIRE_FALSE(visible(bitmap::body.front()));
    REQUIRE(std::all_of(bitmap::body.begin()+1,bitmap::body.end(),visible));
    REQUIRE(std::all_of(bitmap::plate.begin(),bitmap::plate.end(),visible));
    REQUIRE(std::all_of(bitmap::dial.begin(),bitmap::dial.end(),visible));
}

TEST_CASE("Crowded names and KO captions stack inside the playable area", "[local-play][hud]")
{
    for (int x:{0,25,320,620,640})
        for (int y:{92,130,220,310,336})
        {
            TagLayout layout;
            layout.avoid({x-16,y-36,32,40});
            layout.avoid({x-46,y-20,92,40});
            std::vector<TagBox> boxes;
            for (int i=0;i<4;++i)
            {
                const auto box=layout.place(x,y,82,i%2 ? 11 : 18,i%2!=0);
                REQUIRE(box.width==82);
                CHECK(box.x>=4);
                CHECK(box.y>=79);
                CHECK(box.x+box.width<=636);
                CHECK(box.y+box.height<=333);
                for (auto other:boxes) CHECK_FALSE(box.overlaps(other));
                boxes.push_back(box);
            }
        }
}

TEST_CASE("Identity tags prefer the owner and move clear of sights", "[local-play][hud]")
{
    TagLayout layout;
    const auto normal=layout.place(200,220,40,18,false);
    CHECK(normal.x==180);
    CHECK(normal.y==165);
    const TagBox sight{295,169,10,10};
    layout.avoid(sight);
    const auto moved=layout.place(300,220,40,18,false);
    CHECK_FALSE(moved.overlaps(sight));
    CHECK_FALSE(moved.overlaps(normal));
}

TEST_CASE("Crowded tags clear the Large relocation and score notices", "[local-play][hud]")
{
    TagLayout layout;
    layout.reserveHeader(235,405,98);
    layout.reserveHeader(235,405,133);
    const TagBox notices{235,0,170,133};
    std::vector<TagBox> tags;
    for (int i=0;i<4;++i)
    {
        const auto box=layout.place(320,100,82,i<2 ? 18 : 11,i>=2);
        REQUIRE(box.width==82);
        CHECK_FALSE(box.overlaps(notices));
        for (const auto& previous:tags) CHECK_FALSE(box.overlaps(previous));
        tags.push_back(box);
    }
}
