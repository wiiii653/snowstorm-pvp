#pragma once

#include "snowstorm/core/Input.hpp"
#include <SFML/Window/Keyboard.hpp>

namespace snowstorm
{
inline sf::Keyboard::Key sfKey(KeyboardKey key)
{
    using K=KeyboardKey;
    using S=sf::Keyboard::Key;
    if (key>=K::A && key<=K::Z) return static_cast<S>(static_cast<int>(S::A)+static_cast<int>(key));
    if (key>=K::Num0 && key<=K::Num9) return static_cast<S>(static_cast<int>(S::Num0)+static_cast<int>(key)-static_cast<int>(K::Num0));
    if (key>=K::Numpad0 && key<=K::Numpad9) return static_cast<S>(static_cast<int>(S::Numpad0)+static_cast<int>(key)-static_cast<int>(K::Numpad0));
    switch (key)
    {
    case K::Up: return S::Up;
    case K::Down: return S::Down;
    case K::Left: return S::Left;
    case K::Right: return S::Right;
    case K::LShift: return S::LShift;
    case K::RShift: return S::RShift;
    case K::LControl: return S::LControl;
    case K::RControl: return S::RControl;
    case K::Space: return S::Space;
    case K::LAlt: return S::LAlt;
    case K::RAlt: return S::RAlt;
    case K::Comma: return S::Comma;
    case K::Period: return S::Period;
    case K::Slash: return S::Slash;
    case K::Semicolon: return S::Semicolon;
    case K::Apostrophe: return S::Apostrophe;
    case K::Backslash: return S::Backslash;
    case K::LBracket: return S::LBracket;
    case K::RBracket: return S::RBracket;
    case K::Hyphen: return S::Hyphen;
    case K::Equal: return S::Equal;
    case K::Backspace: return S::Backspace;
    case K::Home: return S::Home;
    case K::End: return S::End;
    case K::PageUp: return S::PageUp;
    case K::PageDown: return S::PageDown;
    case K::Insert: return S::Insert;
    case K::Delete: return S::Delete;
    default: return S::Unknown;
    }
}
inline std::optional<KeyboardKey> keyboardKey(sf::Keyboard::Key key)
{
    for (std::size_t i=0;i<keyNames.size();++i)
    {
        const auto value=static_cast<KeyboardKey>(i);
        if (bindableKey(value) && sfKey(value)==key) return value;
    }
    return std::nullopt;
}
inline bool keyHeld(KeyboardKey key) { return sf::Keyboard::isKeyPressed(sfKey(key)); }
} // namespace snowstorm
