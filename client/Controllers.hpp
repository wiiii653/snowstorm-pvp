#pragma once

#include "snowstorm/core/Movement.hpp"
#include "snowstorm/core/Tick.hpp"
#include "snowstorm/core/Input.hpp"
#include <SDL.h>
#include <array>
#include <filesystem>
#include <memory>
#include <string>
#include <cstdint>
#include <vector>

namespace snowstorm
{
struct ControllerTelemetry
{
    Vector2 rawMovement;
    Vector2 rawAim;
    Vector2 filteredMovement;
    Vector2 filteredAim;
    float leftTrigger{0};
    float rightTrigger{0};
    std::uint32_t buttons{0};
    float movementDeadzone{0.18F};
    float aimDeadzone{0.22F};
    bool ready{false};
    std::uint64_t throwPresses{0};
    std::uint64_t buildPresses{0};
    std::uint64_t slidePresses{0};
    std::uint64_t pausePresses{0};
};
struct ControllerInput
{
    Vector2 movement;
    Vector2 aim;
    bool connected{false};
    bool throwPressed{false};
    bool buildPressed{false};
    bool slidePressed{false};
    bool pausePressed{false};
    bool confirmPressed{false};
    bool backPressed{false};
    int menuHorizontal{0};
    int menuVertical{0};
    PadMask controlsPressed{0};
    bool anyHeld{false};
    ControllerTelemetry telemetry;
    // The client calls this for each fixed tick, not once per render frame.
    // Aim is zero while neutral-gated; centering the stick stops automatic fire.
    [[nodiscard]] bool stickThrowRequested(Tick nextTick, Tick throwReady) const noexcept
    {
        return (aim.x!=0 || aim.y!=0) && nextTick>=throwReady;
    }
};
struct ControllerFrame
{
    std::array<ControllerInput, maxPlayers> players;
    bool disconnected{false};
    bool joined{false};
};
enum class ControllerDevices { All, VirtualOnly };

class Controllers
{
public:
    explicit Controllers(const std::filesystem::path& mappings = {},
                         ControllerDevices devices = ControllerDevices::All);
    ~Controllers();
    Controllers(const Controllers&) = delete;
    Controllers& operator=(const Controllers&) = delete;
    [[nodiscard]] ControllerFrame poll(bool allowJoin = false);
    void configureSlots(std::array<bool,maxPlayers> eligible, bool legacy);
    [[nodiscard]] std::array<std::string, maxPlayers> labels() const;
    [[nodiscard]] std::array<std::string, maxPlayers> names() const;
    void blockUntilNeutral();
    void swapPlayers();
    void rumble(std::size_t slot, std::uint16_t low, std::uint16_t high, unsigned milliseconds);
    void resetPressCounts();
    void setDeadzones(float movement, float aim);
    void setBindings(const PadBindings& bindings);

private:
    struct Close { void operator()(SDL_GameController* pad) const { SDL_GameControllerClose(pad); } };
    struct Slot
    {
        std::unique_ptr<SDL_GameController, Close> pad;
        SDL_JoystickID id{-1};
        bool armed{false};
        bool throwing{false};
        bool building{false};
        bool sliding{false};
        bool pausing{false};
        bool confirming{false};
        bool backing{false};
        PadMask previousControls{0};
        int navigationX{0};
        int navigationY{0};
        bool rightTrigger{false};
        bool leftTrigger{false};
        std::uint64_t throwPresses{0};
        std::uint64_t buildPresses{0};
        std::uint64_t slidePresses{0};
        std::uint64_t pausePresses{0};
    };
    std::array<Slot, maxPlayers> slots_;
    std::vector<Slot> idle_;
    std::array<bool,maxPlayers> eligible_{true,true,false,false};
    bool legacy_{true};
    bool fillSlots_{false};
    ControllerDevices devices_;
    float movementDeadzone_{0.18F};
    float aimDeadzone_{0.22F};
    PadBindings bindings_{defaultPadBindings};
};
} // namespace snowstorm
