#include "Controllers.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace
{
float axis(Sint16 value)
{
    return value < 0 ? static_cast<float>(value)/32768.0F : static_cast<float>(value)/32767.0F;
}
bool trigger(SDL_GameController* pad, SDL_GameControllerAxis which, bool& held)
{
    const float value = axis(SDL_GameControllerGetAxis(pad, which));
    // Hysteresis prevents noisy trigger values from repeatedly firing at the threshold.
    held = value >= (held ? 0.35F : 0.55F);
    return held;
}
bool button(SDL_GameController* pad, SDL_GameControllerButton which)
{
    return SDL_GameControllerGetButton(pad, which) != 0;
}
bool edge(bool held, bool& previous)
{
    const bool pressed = held && !previous;
    previous = held;
    return pressed;
}
}
namespace snowstorm
{
Controllers::Controllers(const std::filesystem::path& mappings, ControllerDevices devices)
    : devices_(devices)
{
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS) != 0)
        throw std::runtime_error(std::string("Controller initialization failed: ")+SDL_GetError());
    if (!mappings.empty() && SDL_GameControllerAddMappingsFromFile(mappings.string().c_str()) < 0)
    {
        const std::string error = SDL_GetError();
        SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS);
        throw std::runtime_error("Cannot load controller mappings: "+error);
    }
}
Controllers::~Controllers()
{
    for (auto& slot : slots_) slot.pad.reset();
    SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS);
}
ControllerFrame Controllers::poll()
{
    SDL_PumpEvents();
    SDL_Event event;
    while (SDL_PollEvent(&event)) {} // SDL owns only controller events, never the SFML window.
    SDL_GameControllerUpdate();
    ControllerFrame frame;
    for (auto& slot : slots_)
    {
        if (slot.pad && !SDL_GameControllerGetAttached(slot.pad.get()))
        {
            slot = Slot{};
            frame.disconnected = true;
        }
    }
    for (int device=0; device<SDL_NumJoysticks(); ++device)
    {
        if (devices_ == ControllerDevices::VirtualOnly && !SDL_JoystickIsVirtual(device)) continue;
        const auto id = SDL_JoystickGetDeviceInstanceID(device);
        const bool assigned = std::any_of(slots_.begin(), slots_.end(),
            [id](const auto& slot) { return slot.pad && slot.id == id; });
        if (assigned || !SDL_IsGameController(device)) continue;
        auto free = std::find_if(slots_.begin(), slots_.end(), [](const auto& slot) { return !slot.pad; });
        if (free == slots_.end()) break;
        free->pad.reset(SDL_GameControllerOpen(device));
        if (free->pad)
        {
            free->id = id;
            SDL_GameControllerSetPlayerIndex(free->pad.get(), static_cast<int>(free-slots_.begin()));
            std::cout << "P" << (free-slots_.begin()+1) << " controller: "
                      << SDL_GameControllerName(free->pad.get()) << '\n';
        }
    }
    for (std::size_t i=0; i<slots_.size(); ++i)
    {
        auto& slot = slots_[i];
        auto& input = frame.players[i];
        if (!slot.pad) continue;
        auto* pad = slot.pad.get();
        input.connected = true;
        auto& telemetry = input.telemetry;
        telemetry.throwPresses = slot.throwPresses;
        telemetry.buildPresses = slot.buildPresses;
        telemetry.slidePresses = slot.slidePresses;
        telemetry.pausePresses = slot.pausePresses;
        telemetry.rawMovement = {axis(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX)),
                                 axis(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY))};
        telemetry.rawAim = {axis(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_RIGHTX)),
                            axis(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_RIGHTY))};
        const auto move = radialDeadzone(telemetry.rawMovement, movementDeadzone_);
        const auto aim = radialDeadzone(telemetry.rawAim, aimDeadzone_);
        telemetry.movementDeadzone=movementDeadzone_;
        telemetry.aimDeadzone=aimDeadzone_;
        telemetry.filteredMovement = move;
        telemetry.filteredAim = aim;
        telemetry.leftTrigger = std::max(0.0F, axis(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT)));
        telemetry.rightTrigger = std::max(0.0F, axis(SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT)));
        static_assert(SDL_CONTROLLER_BUTTON_MAX <= 32);
        for (unsigned b=0; b<SDL_CONTROLLER_BUTTON_MAX; ++b)
            if (button(pad, static_cast<SDL_GameControllerButton>(b))) telemetry.buttons |= (1U<<b);
        const bool rt = trigger(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, slot.rightTrigger);
        const bool lt = trigger(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT, slot.leftTrigger);
        const bool confirm = button(pad, SDL_CONTROLLER_BUTTON_A);
        const bool throwing = button(pad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) || confirm;
        const bool building = rt || lt || button(pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) || button(pad, SDL_CONTROLLER_BUTTON_X);
        const bool sliding = button(pad, SDL_CONTROLLER_BUTTON_B);
        const bool pausing = button(pad, SDL_CONTROLLER_BUTTON_START);
        input.anyHeld = move.x != 0 || move.y != 0 || aim.x != 0 || aim.y != 0 || throwing || building || sliding || pausing;
        // Connect/resume with all controls neutral before accepting actions.
        if (!slot.armed)
        {
            slot.throwing = throwing;
            slot.building = building;
            slot.sliding = sliding;
            slot.pausing = pausing;
            slot.confirming = confirm;
            if (!input.anyHeld) slot.armed = true;
            telemetry.ready = slot.armed;
            continue;
        }
        telemetry.ready = true;
        input.movement = move;
        input.aim = aim;
        input.throwPressed = edge(throwing, slot.throwing);
        input.buildPressed = edge(building, slot.building);
        input.slidePressed = edge(sliding, slot.sliding);
        input.pausePressed = edge(pausing, slot.pausing);
        input.confirmPressed = edge(confirm, slot.confirming);
        if (input.throwPressed) ++slot.throwPresses;
        if (input.buildPressed) ++slot.buildPresses;
        if (input.slidePressed) ++slot.slidePresses;
        if (input.pausePressed) ++slot.pausePresses;
        telemetry.throwPresses = slot.throwPresses;
        telemetry.buildPresses = slot.buildPresses;
        telemetry.slidePresses = slot.slidePresses;
        telemetry.pausePresses = slot.pausePresses;
    }
    return frame;
}
std::array<std::string, 2> Controllers::labels() const
{
    std::array<std::string, 2> result;
    for (std::size_t i=0; i<slots_.size(); ++i)
    {
        if (!slots_[i].pad) continue;
        switch (SDL_GameControllerGetType(slots_[i].pad.get()))
        {
        case SDL_CONTROLLER_TYPE_PS4: result[i] = "PS4"; break;
        case SDL_CONTROLLER_TYPE_PS5: result[i] = "PS5"; break;
        case SDL_CONTROLLER_TYPE_XBOX360:
        case SDL_CONTROLLER_TYPE_XBOXONE: result[i] = "XBOX"; break;
        default: result[i] = "PAD"; break;
        }
    }
    return result;
}
std::array<std::string, 2> Controllers::names() const
{
    std::array<std::string, 2> result;
    for (std::size_t i=0; i<slots_.size(); ++i)
        if (slots_[i].pad)
        {
            const auto* name = SDL_GameControllerName(slots_[i].pad.get());
            result[i] = name ? name : "Unnamed controller";
        }
    return result;
}
void Controllers::blockUntilNeutral()
{
    for (auto& slot : slots_) slot.armed = false;
}
void Controllers::swapPlayers()
{
    std::swap(slots_[0], slots_[1]);
    for (std::size_t i=0; i<slots_.size(); ++i)
        if (slots_[i].pad) SDL_GameControllerSetPlayerIndex(slots_[i].pad.get(), static_cast<int>(i));
    blockUntilNeutral();
}
void Controllers::resetPressCounts()
{
    for (auto& slot : slots_)
        slot.throwPresses = slot.buildPresses = slot.slidePresses = slot.pausePresses = 0;
}
void Controllers::setDeadzones(float movement, float aim)
{
    if (!std::isfinite(movement) || !std::isfinite(aim) || movement<0 || movement>0.5F || aim<0 || aim>0.5F)
        throw std::invalid_argument("Controller deadzones must be between 0 and 0.5");
    movementDeadzone_=movement;
    aimDeadzone_=aim;
    blockUntilNeutral();
}
} // namespace snowstorm
