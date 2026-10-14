#pragma once

#include "snowstorm/core/Movement.hpp"
#include <SDL.h>
#include <array>
#include <filesystem>
#include <memory>
#include <string>

namespace snowstorm
{
struct ControllerInput
{
    Vector2 movement;
    Vector2 aim;
    bool connected{false};
    bool throwPressed{false};
    bool buildPressed{false};
    bool pausePressed{false};
    bool confirmPressed{false};
    bool anyHeld{false};
};
struct ControllerFrame
{
    std::array<ControllerInput, 2> players;
    bool disconnected{false};
};
class Controllers
{
public:
    explicit Controllers(const std::filesystem::path& mappings = {});
    ~Controllers();
    Controllers(const Controllers&) = delete;
    Controllers& operator=(const Controllers&) = delete;
    [[nodiscard]] ControllerFrame poll();
    [[nodiscard]] std::array<std::string, 2> labels() const;
    void blockUntilNeutral();
    void swapPlayers();

private:
    struct Close { void operator()(SDL_GameController* pad) const { SDL_GameControllerClose(pad); } };
    struct Slot
    {
        std::unique_ptr<SDL_GameController, Close> pad;
        SDL_JoystickID id{-1};
        bool armed{false};
        bool throwing{false};
        bool building{false};
        bool pausing{false};
        bool confirming{false};
        bool rightTrigger{false};
        bool leftTrigger{false};
    };
    std::array<Slot, 2> slots_;
};
} // namespace snowstorm
