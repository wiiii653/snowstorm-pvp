#pragma once

#include "snowstorm/simulation/World.hpp"
#include <algorithm>
#include <array>

namespace snowstorm
{
enum class LocalScreen { Title, Playing, Paused, Results, Settings, Controls, ControllerTest,
                         Accessibility, KeyBindings, PadBindings, Offer, Practice, Trophy, Reset, Players };
enum class MenuAction
{
    None, Start, Pause, Resume, Restart, Replay, Settings, Controls, Title, Quit,
    Apply, Cancel, SwapControllers, Opponent, PreviousValue, NextValue,
    Accessibility, KeyboardBindings, ControllerBindings, CaptureBinding, ResetBindings, Players, EditName,
    Tutorial, Practice, PreviousLesson, SkipLesson, Trophy, Reset, Erase
};
struct MenuCommand
{
    int horizontal{0};
    int vertical{0};
    bool confirm{false};
    bool back{false};
    bool start{false};
};

enum class SetupRow
{
    Mode, Preset, Arena, Score, Duration, PlayerCount, P1, P2, P3, P4,
    Drops, Weather, Slides, Fire, MoveDeadzone, AimDeadzone, Animations, Scale, Players, Count
};
constexpr int setupRowCount(MatchMode mode)
{
    return static_cast<int>(SetupRow::Count) - (mode==MatchMode::LastSnowmanStanding ? 1 : 0);
}
constexpr SetupRow setupRow(int selected, MatchMode mode)
{
    if (mode==MatchMode::LastSnowmanStanding && selected>=static_cast<int>(SetupRow::Score)) ++selected;
    return static_cast<SetupRow>(selected);
}

// Menus use the same actions for keyboard and controller input, without device dependencies.
struct LocalMenu
{
    LocalScreen screen{LocalScreen::Title};
    int selected{0};
    int controlsPage{0};
    static constexpr int settingsRows=setupRowCount(MatchMode::FreeForAll);
    static constexpr int accessibilityRows=12;
    static constexpr int titleRows=9;
    bool tutorial{}, practice{};
    int controlsPages{2};

    void show(LocalScreen next)
    {
        screen=next;
        selected=0;
        controlsPage=0;
    }
    [[nodiscard]] MenuAction input(MenuCommand command, MatchMode mode=MatchMode::FreeForAll)
    {
        if (screen==LocalScreen::ControllerTest) return MenuAction::None;
        if (screen==LocalScreen::Playing)
            return command.back || command.start ? MenuAction::Pause : MenuAction::None;
        if (command.back)
        {
            if (screen==LocalScreen::Title) return MenuAction::Quit;
            if (screen==LocalScreen::Paused) return MenuAction::Resume;
            if (screen==LocalScreen::Results) return MenuAction::Title;
            return MenuAction::Cancel;
        }
        if (screen==LocalScreen::Controls)
        {
            const int direction=command.horizontal ? command.horizontal : command.vertical;
            if (direction) controlsPage=(controlsPage+(direction<0 ? -1 : 1)+controlsPages)%controlsPages;
            return command.confirm || command.start ? MenuAction::Cancel : MenuAction::None;
        }
        if (screen==LocalScreen::Reset)
        {
            if (command.vertical) selected=1-selected;
            return command.confirm ? (selected ? MenuAction::Erase : MenuAction::Cancel) : MenuAction::None;
        }
        if (screen==LocalScreen::Trophy)
        {
            selected=(selected+7+(command.confirm ? 1 : command.vertical))%7;
            if (command.horizontal) return command.horizontal<0 ? MenuAction::PreviousValue : MenuAction::NextValue;
            return MenuAction::None;
        }
        const int count=screen==LocalScreen::Players ? 8 : screen==LocalScreen::Settings ? setupRowCount(mode) :
                        screen==LocalScreen::Accessibility ? accessibilityRows :
                        screen==LocalScreen::KeyBindings ? 17 : screen==LocalScreen::PadBindings ? 13 :
                        screen==LocalScreen::Offer ? 2 : screen==LocalScreen::Practice ? 4 :
                        screen==LocalScreen::Title ? titleRows : screen==LocalScreen::Paused ? 7 : 6;
        selected=(selected+std::clamp(command.vertical,-1,1)+count)%count;
        if (screen==LocalScreen::Offer)
            return command.confirm || command.start ? (selected ? MenuAction::Cancel : MenuAction::Tutorial) : MenuAction::None;
        if (screen==LocalScreen::Practice)
        {
            if (command.confirm || command.start) return MenuAction::Apply;
            if (command.horizontal) return command.horizontal<0 ? MenuAction::PreviousValue : MenuAction::NextValue;
            return MenuAction::None;
        }
        if (screen==LocalScreen::Settings)
        {
            if (setupRow(selected,mode)==SetupRow::Players && command.confirm) return MenuAction::Players;
            if (command.confirm || command.start) return MenuAction::Apply;
            if (command.horizontal) return command.horizontal<0 ? MenuAction::PreviousValue : MenuAction::NextValue;
            return MenuAction::None;
        }
        if (screen==LocalScreen::Players)
        {
            if (command.start || (command.confirm && selected==4)) return MenuAction::Apply;
            if (command.confirm && selected==1) return MenuAction::EditName;
            if (command.confirm && selected==7) return MenuAction::Trophy;
            if ((command.confirm || command.horizontal) && selected<7 && selected!=4)
                return command.horizontal<0 ? MenuAction::PreviousValue : MenuAction::NextValue;
            return MenuAction::None;
        }
        if (screen==LocalScreen::Accessibility)
        {
            if (command.confirm && selected==accessibilityRows-1) return MenuAction::Reset;
            if (command.confirm && selected==4) return MenuAction::KeyboardBindings;
            if (command.confirm && selected==5) return MenuAction::ControllerBindings;
            if (command.confirm || command.start) return MenuAction::Apply;
            if (command.horizontal) return command.horizontal<0 ? MenuAction::PreviousValue : MenuAction::NextValue;
            return MenuAction::None;
        }
        if (screen==LocalScreen::KeyBindings || screen==LocalScreen::PadBindings)
            return command.confirm ? (selected==count-1 ? MenuAction::ResetBindings : MenuAction::CaptureBinding) : MenuAction::None;
        if (screen==LocalScreen::Title && command.horizontal) return MenuAction::Opponent;
        if (command.start)
            return screen==LocalScreen::Title ? MenuAction::Start :
                   screen==LocalScreen::Paused ? MenuAction::Resume : MenuAction::Restart;
        if (!command.confirm) return MenuAction::None;
        constexpr std::array title{MenuAction::Start,MenuAction::Settings,MenuAction::Accessibility,MenuAction::Controls,MenuAction::Players,MenuAction::Tutorial,MenuAction::Practice,MenuAction::Trophy,MenuAction::Quit};
        constexpr std::array paused{MenuAction::Resume,MenuAction::Restart,MenuAction::Settings,
                                   MenuAction::Accessibility,MenuAction::Controls,MenuAction::SwapControllers,MenuAction::Title};
        constexpr std::array results{MenuAction::Restart,MenuAction::Replay,MenuAction::Settings,MenuAction::Accessibility,MenuAction::Controls,MenuAction::Title};
        const auto index=static_cast<std::size_t>(selected);
        if (screen==LocalScreen::Paused && tutorial)
        {
            if (selected==2) return MenuAction::SkipLesson;
            if (selected==5) return MenuAction::PreviousLesson;
        }
        if (practice && selected==2 && (screen==LocalScreen::Paused || screen==LocalScreen::Results))
            return MenuAction::Practice;
        return screen==LocalScreen::Title ? title[index] :
               screen==LocalScreen::Paused ? paused[index] : results[index];
    }
};

// Client presentation time; advancing this never steps the authoritative World.
struct MatchIntro
{
    double remaining{0};
    void reset() { remaining=3.0; }
    [[nodiscard]] bool active() const { return remaining>0; }
    [[nodiscard]] int count() const { return active() ? (remaining>2 ? 3 : remaining>1 ? 2 : 1) : 0; }
    bool advance(double elapsed, bool allowed)
    {
        if (!active() || !allowed || !(elapsed>0)) return false;
        remaining=std::max(0.0,remaining-std::min(elapsed,0.25));
        return !active();
    }
};

// Repeated fire only requests normal-cooldown shots. Fresh presses remain separate
// so holding a button cannot spend the rapid-slide allowance on consecutive ticks.
inline bool heldThrowRequested(bool held, Tick nextTick, Tick throwReady) noexcept
{
    return held && nextTick>=throwReady;
}
// Nested options/help screens pause the same music stream as their originating screen.
inline bool titleMusicContext(LocalScreen screen, LocalScreen settingsReturn, LocalScreen controlsReturn,
                              LocalScreen accessibilityReturn, LocalScreen diagnosticsReturn, LocalScreen playersReturn=LocalScreen::Title) noexcept
{
    for (int depth=0;depth<8;++depth)
    {
        switch (screen)
        {
        case LocalScreen::Offer:
        case LocalScreen::Title: return true;
        case LocalScreen::Practice: screen=settingsReturn; break;
        case LocalScreen::Players: screen=playersReturn; break;
        case LocalScreen::Settings: screen=settingsReturn; break;
        case LocalScreen::Controls: screen=controlsReturn; break;
        case LocalScreen::Reset:
        case LocalScreen::Accessibility:
        case LocalScreen::KeyBindings:
        case LocalScreen::PadBindings: screen=accessibilityReturn; break;
        case LocalScreen::ControllerTest: screen=diagnosticsReturn; break;
        default: return false;
        }
    }
    return false;
}
} // namespace snowstorm
