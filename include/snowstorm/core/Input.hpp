#pragma once

#include "snowstorm/core/Movement.hpp"
#include "snowstorm/core/PlayerSlot.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string_view>

namespace snowstorm
{
enum class PlayerAction { Up, Down, Left, Right, Throw, Build, Slide, AimLock, Count };
inline constexpr std::array<std::string_view,8> actionNames{
    "up","down","left","right","throw","build","slide","aim_lock"};
inline constexpr std::array<std::string_view,8> actionLabels{
    "MOVE UP","MOVE DOWN","MOVE LEFT","MOVE RIGHT","THROW","BUILD","SLIDE","AIM LOCK"};
enum class KeyboardKey
{
    A,B,C,D,E,F,G,H,I,J,K,L,M,N,O,P,Q,R,S,T,U,V,W,X,Y,Z,
    Num0,Num1,Num2,Num3,Num4,Num5,Num6,Num7,Num8,Num9,
    Up,Down,Left,Right,LShift,RShift,LControl,RControl,Space,LAlt,RAlt,
    Comma,Period,Slash,Semicolon,Apostrophe,Backslash,LBracket,RBracket,Hyphen,Equal,
    Backspace,Home,End,PageUp,PageDown,Insert,Delete,
    Numpad0,Numpad1,Numpad2,Numpad3,Numpad4,Numpad5,Numpad6,Numpad7,Numpad8,Numpad9,
    Count
};
inline constexpr std::array<std::string_view,static_cast<std::size_t>(KeyboardKey::Count)> keyNames{
    "A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z",
    "0","1","2","3","4","5","6","7","8","9",
    "UP","DOWN","LEFT","RIGHT","LSHIFT","RSHIFT","LCTRL","RCTRL","SPACE","LALT","RALT",
    "COMMA","PERIOD","SLASH","SEMICOLON","APOSTROPHE","BACKSLASH","LBRACKET","RBRACKET","HYPHEN","EQUAL",
    "BACKSPACE","HOME","END","PAGEUP","PAGEDOWN","INSERT","DELETE",
    "NUMPAD0","NUMPAD1","NUMPAD2","NUMPAD3","NUMPAD4","NUMPAD5","NUMPAD6","NUMPAD7","NUMPAD8","NUMPAD9"};
inline bool bindableKey(KeyboardKey key) noexcept
{
    return static_cast<std::size_t>(key)<keyNames.size() &&
           key!=KeyboardKey::M && key!=KeyboardKey::Q && key!=KeyboardKey::R;
}
inline std::optional<KeyboardKey> parseKey(std::string_view name)
{
    for (std::size_t i=0;i<keyNames.size();++i)
        if (keyNames[i]==name && bindableKey(static_cast<KeyboardKey>(i))) return static_cast<KeyboardKey>(i);
    return std::nullopt;
}
inline std::string_view keyName(KeyboardKey key) { return keyNames.at(static_cast<std::size_t>(key)); }
using KeyboardBindings=std::array<std::array<KeyboardKey,8>,2>;
inline constexpr KeyboardBindings defaultKeyboardBindings{{
    {KeyboardKey::W,KeyboardKey::S,KeyboardKey::A,KeyboardKey::D,KeyboardKey::F,KeyboardKey::G,KeyboardKey::LShift,KeyboardKey::LControl},
    {KeyboardKey::Up,KeyboardKey::Down,KeyboardKey::Left,KeyboardKey::Right,KeyboardKey::K,KeyboardKey::L,KeyboardKey::RShift,KeyboardKey::RControl}}};
inline void validateBindings(const KeyboardBindings& bindings)
{
    std::array<bool,keyNames.size()> used{};
    for (const auto& player:bindings)
        for (const auto key:player)
        {
            if (!bindableKey(key) || used[static_cast<std::size_t>(key)])
                throw std::invalid_argument("Keyboard bindings must be supported, unique and not reserved shortcuts");
            used[static_cast<std::size_t>(key)]=true;
        }
}
// Swapping conflicts keeps both local players fully bound, with no hidden duplicates.
inline bool rebindKey(KeyboardBindings& bindings, std::size_t player, std::size_t action, KeyboardKey key)
{
    if (!bindableKey(key)) throw std::invalid_argument("Reserved or unsupported key");
    auto& target=bindings.at(player).at(action);
    const auto previous=target;
    bool swapped=false;
    for (auto& row:bindings)
        for (auto& value:row)
            if (&value!=&target && value==key) { value=previous; swapped=true; }
    target=key;
    return swapped;
}
struct KeyboardCommand
{
    Vector2 movement;
    bool throwHeld;
    bool aimLocked;
    bool anyHeld;
};
template<class IsHeld>
KeyboardCommand sampleKeyboard(const std::array<KeyboardKey,8>& bindings, IsHeld held)
{
    const auto down=[&](PlayerAction action) { return held(bindings[static_cast<std::size_t>(action)]); };
    bool any=false;
    for (const auto key:bindings) any=held(key) || any;
    return {{static_cast<float>(down(PlayerAction::Right))-static_cast<float>(down(PlayerAction::Left)),
             static_cast<float>(down(PlayerAction::Down))-static_cast<float>(down(PlayerAction::Up))},
            down(PlayerAction::Throw),down(PlayerAction::AimLock),any};
}

enum class PadControl { A,B,X,Y,LB,RB,LT,RT,LS,RS,Count };
inline constexpr std::array<std::string_view,10> padControlNames{"A","B","X","Y","LB","RB","LT","RT","LS","RS"};
using PadMask=std::uint16_t;
inline constexpr PadMask padBit(PadControl control) { return static_cast<PadMask>(1U<<static_cast<unsigned>(control)); }
using PadBindings=std::array<std::array<PadMask,3>,maxPlayers>; // Throw, Build, Slide.
inline constexpr std::array<PadMask,3> defaultPadActions{
    padBit(PadControl::A)|padBit(PadControl::RB),
    padBit(PadControl::X)|padBit(PadControl::LB)|padBit(PadControl::RT),
    padBit(PadControl::LT)};
inline constexpr PadBindings defaultPadBindings{defaultPadActions,defaultPadActions,defaultPadActions,defaultPadActions};
inline void validateBindings(const PadBindings& bindings)
{
    for (const auto& player:bindings)
    {
        PadMask used=0;
        for (const auto mask:player)
        {
            if (!mask || (mask & ~((1U<<padControlNames.size())-1)) || (used & mask))
                throw std::invalid_argument("Controller actions must have distinct supported buttons or triggers");
            used=static_cast<PadMask>(used|mask);
        }
    }
}
inline bool rebindPad(PadBindings& bindings, std::size_t player, std::size_t action, PadControl control)
{
    if (static_cast<std::size_t>(control)>=padControlNames.size()) throw std::invalid_argument("Unsupported pad control");
    auto& row=bindings.at(player);
    auto& target=row.at(action);
    const auto old=target;
    const auto bit=padBit(control);
    bool swapped=false;
    for (auto& mask:row)
        if (&mask!=&target && (mask & bit))
        {
            mask=static_cast<PadMask>(mask & ~bit);
            if (!mask) { mask=old; swapped=true; }
        }
    target=bit;
    return swapped;
}
} // namespace snowstorm
