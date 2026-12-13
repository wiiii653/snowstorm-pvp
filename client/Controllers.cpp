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
int menuAxis(float value, int& previous)
{
    const float threshold=previous==0 ? 0.55F : 0.35F;
    const int direction=value>threshold ? 1 : value<-threshold ? -1 : 0;
    const int pressed=direction!=previous ? direction : 0;
    previous=direction;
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
        idle_.clear();
    SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS);
        throw std::runtime_error("Cannot load controller mappings: "+error);
    }
}
Controllers::~Controllers()
{
    for (auto& slot : slots_) slot.pad.reset();
    SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER | SDL_INIT_EVENTS);
}
void Controllers::rumble(std::size_t slot, std::uint16_t low, std::uint16_t high, unsigned milliseconds)
{
    if (slot>=slots_.size() || !milliseconds) return;
    auto* pad=slots_[slot].pad.get();
    if (pad && SDL_GameControllerHasRumble(pad))
        (void)SDL_GameControllerRumble(pad,low,high,milliseconds);
}
void Controllers::configureSlots(std::array<bool,maxPlayers> eligible, bool legacy)
{
    if (eligible==eligible_ && legacy==legacy_) return;
    eligible_=eligible;
    legacy_=legacy;
    fillSlots_=true;
    for (std::size_t i=0;i<slots_.size();++i)
        if (!eligible_[i] && slots_[i].pad)
        {
            SDL_GameControllerSetPlayerIndex(slots_[i].pad.get(),-1);
            slots_[i].armed=false;
            idle_.push_back(std::move(slots_[i]));
            slots_[i]=Slot{};
        }
}
ControllerFrame Controllers::poll(bool allowJoin)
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
    idle_.erase(std::remove_if(idle_.begin(),idle_.end(),[](const Slot& slot) {
        return !SDL_GameControllerGetAttached(slot.pad.get());
    }),idle_.end());
    for (int device=0;device<SDL_NumJoysticks();++device)
    {
        if (devices_==ControllerDevices::VirtualOnly && !SDL_JoystickIsVirtual(device)) continue;
        const auto id=SDL_JoystickGetDeviceInstanceID(device);
        const auto assigned=[id](const Slot& slot) { return slot.pad && slot.id==id; };
        if (!SDL_IsGameController(device) || std::any_of(slots_.begin(),slots_.end(),assigned) ||
            std::any_of(idle_.begin(),idle_.end(),assigned)) continue;
        Slot slot;
        slot.pad.reset(SDL_GameControllerOpen(device));
        if (slot.pad)
        {
            slot.id=id;
            idle_.push_back(std::move(slot));
        }
    }
    for (auto idle=idle_.begin();idle!=idle_.end();)
    {
        const bool start=button(idle->pad.get(),SDL_CONTROLLER_BUTTON_START);
        const bool joining=idle->armed && edge(start,idle->pausing);
        if (!start) idle->armed=true;
        std::size_t slot=0;
        while (slot<slots_.size() && (!eligible_[slot] || slots_[slot].pad)) ++slot;
        if (slot<slots_.size() && (legacy_ || fillSlots_ || (allowJoin && joining)))
        {
            slots_[slot]=std::move(*idle);
            slots_[slot].armed=false;
            SDL_GameControllerSetPlayerIndex(slots_[slot].pad.get(),static_cast<int>(slot));
            frame.joined=frame.joined || !legacy_;
            idle=idle_.erase(idle);
        }
        else ++idle;
    }
    fillSlots_=false;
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
        const bool back=button(pad,SDL_CONTROLLER_BUTTON_B);
        const std::array<bool,10> heldControls{confirm,back,button(pad,SDL_CONTROLLER_BUTTON_X),
            button(pad,SDL_CONTROLLER_BUTTON_Y),button(pad,SDL_CONTROLLER_BUTTON_LEFTSHOULDER),
            button(pad,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER),lt,rt,
            button(pad,SDL_CONTROLLER_BUTTON_LEFTSTICK),button(pad,SDL_CONTROLLER_BUTTON_RIGHTSTICK)};
        PadMask controls=0;
        for (std::size_t control=0;control<heldControls.size();++control)
            if (heldControls[control]) controls=static_cast<PadMask>(controls|padBit(static_cast<PadControl>(control)));
        const bool throwing=(controls & bindings_[i][0])!=0;
        const bool building=(controls & bindings_[i][1])!=0;
        const bool sliding=(controls & bindings_[i][2])!=0;
        const bool pausing = button(pad, SDL_CONTROLLER_BUTTON_START);
        const bool left=button(pad,SDL_CONTROLLER_BUTTON_DPAD_LEFT);
        const bool right=button(pad,SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
        const bool up=button(pad,SDL_CONTROLLER_BUTTON_DPAD_UP);
        const bool down=button(pad,SDL_CONTROLLER_BUTTON_DPAD_DOWN);
        const float navigationX=left || right ? static_cast<float>(right)-static_cast<float>(left) : move.x;
        const float navigationY=up || down ? static_cast<float>(down)-static_cast<float>(up) : move.y;
        input.anyHeld = move.x != 0 || move.y != 0 || aim.x != 0 || aim.y != 0 || controls!=0 || pausing || left || right || up || down;
        // Connect/resume with all controls neutral before accepting actions.
        if (!slot.armed)
        {
            slot.throwing = throwing;
            slot.building = building;
            slot.sliding = sliding;
            slot.pausing = pausing;
            slot.confirming = confirm;
            slot.backing = back;
            slot.previousControls=controls;
            (void)menuAxis(navigationX,slot.navigationX);
            (void)menuAxis(navigationY,slot.navigationY);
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
        input.backPressed = edge(back,slot.backing);
        input.controlsPressed=static_cast<PadMask>(controls & ~slot.previousControls);
        slot.previousControls=controls;
        input.menuHorizontal = menuAxis(navigationX,slot.navigationX);
        input.menuVertical = menuAxis(navigationY,slot.navigationY);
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
std::array<std::string, maxPlayers> Controllers::labels() const
{
    std::array<std::string, maxPlayers> result;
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
std::array<std::string, maxPlayers> Controllers::names() const
{
    std::array<std::string, maxPlayers> result;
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
    std::array<std::size_t,maxPlayers> eligible{};
    std::size_t count=0;
    for (std::size_t slot=0;slot<slots_.size();++slot)
        if (eligible_[slot]) eligible[count++]=slot;
    if (count<2) return;
    std::rotate(eligible.begin(),eligible.begin()+1,eligible.begin()+count);
    for (std::size_t i=0;i+1<count;++i) std::swap(slots_[eligible[i]],slots_[eligible[i+1]]);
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
void Controllers::setBindings(const PadBindings& bindings)
{
    validateBindings(bindings);
    bindings_=bindings;
    blockUntilNeutral();
}
} // namespace snowstorm
