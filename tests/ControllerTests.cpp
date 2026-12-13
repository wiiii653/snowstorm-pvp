#include "Controllers.hpp"
#include "InputProjection.hpp"
#include "PlayerSprite.hpp"
#include "snowstorm/simulation/World.hpp"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

namespace
{
class VirtualPad
{
public:
    VirtualPad(const char* name, Uint16 vendor, Uint16 product, const char* type)
    {
        SDL_VirtualJoystickDesc desc{};
        desc.version=SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
        desc.type=SDL_JOYSTICK_TYPE_GAMECONTROLLER;
        desc.naxes=6;
        desc.nbuttons=19;
        desc.axis_mask=(1U<<6)-1;
        desc.button_mask=(1U<<19)-1;
        desc.vendor_id=vendor;
        desc.product_id=product;
        desc.name=name;
        desc.userdata=this;
        desc.Rumble=[](void* data,Uint16 low,Uint16 high) {
            auto& pad=*static_cast<VirtualPad*>(data);
            pad.lowMotor=low;
            pad.highMotor=high;
            ++pad.calls;
            return 0;
        };
        const int index=SDL_JoystickAttachVirtualEx(&desc);
        REQUIRE(index>=0);
        stick_=SDL_JoystickOpen(index);
        REQUIRE(stick_!=nullptr);
        id_=SDL_JoystickInstanceID(stick_);
        char guid[33]{};
        SDL_JoystickGetGUIDString(SDL_JoystickGetGUID(stick_),guid,sizeof(guid));
        const std::string mapping=std::string(guid)+","+name+
            ",a:b0,b:b1,x:b2,y:b3,back:b4,guide:b5,start:b6,leftstick:b7,rightstick:b8,"
            "leftshoulder:b9,rightshoulder:b10,leftx:a0,lefty:a1,rightx:a2,righty:a3,"
            "lefttrigger:a4,righttrigger:a5,dpup:b15,dpdown:b16,dpleft:b17,dpright:b18,type:"+type+",";
        REQUIRE(SDL_GameControllerAddMapping(mapping.c_str())>=0);
        axis(4,-32768); axis(5,-32768);
    }
    Uint16 lowMotor{}, highMotor{};
    unsigned calls{};
    ~VirtualPad() { disconnect(); }
    void axis(int index, Sint16 value) { REQUIRE(SDL_JoystickSetVirtualAxis(stick_,index,value)==0); }
    void button(int index, bool held) { REQUIRE(SDL_JoystickSetVirtualButton(stick_,index,held?1:0)==0); }
    void disconnect()
    {
        if (!stick_) return;
        SDL_JoystickClose(stick_);
        stick_=nullptr;
        for(int i=0;i<SDL_NumJoysticks();++i)
            if (SDL_JoystickGetDeviceInstanceID(i)==id_) { SDL_JoystickDetachVirtual(i); break; }
    }
private:
    SDL_Joystick* stick_{nullptr};
    SDL_JoystickID id_{-1};
};
}

TEST_CASE("PS4 PS5 and Xbox normalized layouts expose analog movement and aim", "[controllers]")
{
    snowstorm::Controllers controllers({}, snowstorm::ControllerDevices::VirtualOnly);
    const char* name=nullptr;
    const char* type=nullptr;
    Uint16 vendor=0, product=0;
    SECTION("DualShock 4") { name="Virtual DualShock4";type="PS4";vendor=0x054c;product=0x09cc; }
    SECTION("DualSense") { name="Virtual DualSense";type="PS5";vendor=0x054c;product=0x0ce6; }
    SECTION("Xbox") { name="Virtual Xbox";type="XboxOne";vendor=0x045e;product=0x0b13; }
    VirtualPad pad(name,vendor,product,type);
    const auto initial=controllers.poll();
    REQUIRE(initial.players[0].connected);
    pad.axis(0,19333); // Roughly 59% deflection -> 50% after radial deadzone.
    pad.axis(2,24575);
    pad.axis(3,-12000);
    const auto sample=controllers.poll();
    REQUIRE(sample.players[0].movement.x == Catch::Approx(0.5F).margin(0.001));
    REQUIRE(sample.players[0].movement.y == 0);
    REQUIRE(sample.players[0].aim.x > 0);
    REQUIRE(sample.players[0].aim.y < 0);
    REQUIRE(sample.players[0].aim.y/sample.players[0].aim.x == Catch::Approx((-12000.0F/32768)/(24575.0F/32767)));
    pad.axis(4,12000);
    pad.axis(5,12000);
    pad.button(10,true); // R1/RB remains an alternate throw button.
    const auto actions=controllers.poll();
    REQUIRE(actions.players[0].throwPressed);
    REQUIRE(actions.players[0].buildPressed);
    REQUIRE(actions.players[0].slidePressed);
    pad.axis(4,-32768); pad.axis(5,-32768); pad.button(10,false);
    (void)controllers.poll();
    pad.button(1,true); // Circle/B still goes back in menus, without sliding.
    const auto back=controllers.poll().players[0];
    REQUIRE(back.backPressed);
    REQUIRE_FALSE(back.slidePressed);
    REQUIRE(controllers.labels()[0] == (std::string(type) == "XboxOne" ? "XBOX" : type));
    snowstorm::World world;
    const auto aim=snowstorm::camera::worldInput(sample.players[0].aim);
    world.step({}, {true,false}, {}, {{aim,{}}}, {true,false});
    REQUIRE(world.snowballs().size() == 1);
    const auto velocity=world.snowballs()[0].velocity;
    REQUIRE((velocity.y*snowstorm::camera::yPixelsPerUnit)/(velocity.x*snowstorm::camera::xPixelsPerUnit)
        == Catch::Approx(sample.players[0].aim.y/sample.players[0].aim.x));
}

TEST_CASE("Triggers use hysteresis and cannot repeat while held", "[controllers]")
{
    snowstorm::Controllers controllers({}, snowstorm::ControllerDevices::VirtualOnly);
    VirtualPad pad("Virtual Xbox",0x045e,0x0b13,"XboxOne");
    (void)controllers.poll();
    pad.axis(5,12000); // 68% trigger pressure.
    auto sample=controllers.poll().players[0];
    REQUIRE(sample.buildPressed);
    REQUIRE_FALSE(sample.throwPressed);
    REQUIRE_FALSE(controllers.poll().players[0].buildPressed);
    pad.axis(5,0); // 50%: remains held above the release threshold.
    REQUIRE_FALSE(controllers.poll().players[0].buildPressed);
    pad.axis(5,12000);
    REQUIRE_FALSE(controllers.poll().players[0].buildPressed);
    pad.axis(5,-32768);
    (void)controllers.poll();
    pad.axis(5,12000);
    REQUIRE(controllers.poll().players[0].buildPressed);
    pad.axis(5,-32768);
    (void)controllers.poll();
    pad.axis(4,12000);
    sample=controllers.poll().players[0];
    REQUIRE(sample.slidePressed);
    REQUIRE_FALSE(sample.buildPressed);
    REQUIRE_FALSE(sample.throwPressed);
    REQUIRE_FALSE(controllers.poll().players[0].slidePressed);
    pad.axis(4,0); // 50%: stays latched until pressure falls below 35%.
    REQUIRE_FALSE(controllers.poll().players[0].slidePressed);
    pad.axis(4,12000);
    REQUIRE_FALSE(controllers.poll().players[0].slidePressed);
    pad.axis(4,-32768);
    (void)controllers.poll();
    pad.axis(4,12000);
    REQUIRE(controllers.poll().players[0].slidePressed);
}

TEST_CASE("PS5 R2 builds a snow wall without firing and requires a fresh press", "[controllers][walls]")
{
    snowstorm::Controllers controllers({},snowstorm::ControllerDevices::VirtualOnly);
    VirtualPad pad("Virtual DualSense",0x054c,0x0ce6,"PS5");
    (void)controllers.poll();
    snowstorm::World world;
    pad.axis(0,32767);
    world.step({{controllers.poll().players[0].movement,{}}});
    pad.axis(0,0);
    REQUIRE(world.buildPlacement(0).status==snowstorm::BuildStatus::Ready);
    pad.axis(5,12000);
    auto sample=controllers.poll().players[0];
    REQUIRE(sample.buildPressed);
    REQUIRE_FALSE(sample.throwPressed);
    world.step({}, {}, {sample.buildPressed,false});
    REQUIRE(world.walls().size()==1);
    REQUIRE(world.walls()[0].owner==0);
    REQUIRE(world.snowballs().empty());
    for (int i=0; i<5; ++i)
    {
        sample=controllers.poll().players[0];
        REQUIRE_FALSE(sample.buildPressed);
        world.step({}, {}, {sample.buildPressed,false});
    }
    REQUIRE(sample.telemetry.buildPresses==1);
    REQUIRE(sample.telemetry.throwPresses==0);
    controllers.blockUntilNeutral();
    REQUIRE_FALSE(controllers.poll().players[0].buildPressed);
    pad.axis(5,-32768);
    (void)controllers.poll();
    pad.axis(5,12000);
    sample=controllers.poll().players[0];
    REQUIRE(sample.buildPressed);
    world.step({}, {}, {sample.buildPressed,false});
    REQUIRE(world.players()[0].lastBuildStatus==snowstorm::BuildStatus::Cooldown);
    REQUIRE(world.walls().size()==1);
    pad.disconnect();
    REQUIRE_FALSE(controllers.poll().players[0].buildPressed);
}

TEST_CASE("Right stick shoots at fixed cooldown intervals and centering stops fire", "[controllers]")
{
    snowstorm::Controllers controllers({},snowstorm::ControllerDevices::VirtualOnly);
    const char* type="XboxOne";
    const char* name="Virtual Xbox";
    Uint16 vendor=0x045e,product=0x0b13;
    SECTION("PS4") { type="PS4";name="Virtual DualShock4";vendor=0x054c;product=0x09cc; }
    SECTION("PS5") { type="PS5";name="Virtual DualSense";vendor=0x054c;product=0x0ce6; }
    SECTION("Xbox") {}
    VirtualPad pad(name,vendor,product,type);
    (void)controllers.poll();
    pad.axis(0,16000);
    auto sample=controllers.poll().players[0];
    REQUIRE(sample.movement.x>0);
    REQUIRE_FALSE(sample.stickThrowRequested(1,0)); // Walking never fires.
    pad.axis(2,32767);
    sample=controllers.poll().players[0];
    REQUIRE_FALSE(sample.throwPressed); // Manual-button edges remain independent.
    REQUIRE(sample.stickThrowRequested(1,0));
    snowstorm::World world;
    const auto aim=snowstorm::camera::worldInput(sample.aim);
    unsigned shots=0;
    // Reuse one polled frame across multiple fixed steps, as in render catch-up.
    for (int tick=0; tick<46; ++tick)
    {
        const bool fire=sample.stickThrowRequested(world.tick()+1,world.players()[0].throwReady);
        if (fire)
        {
            REQUIRE(world.tick()%snowstorm::World::throwCooldown==0);
            ++shots;
        }
        world.step({}, {fire,false}, {}, {{aim,{}}}, {true,false});
    }
    REQUIRE(shots==4);
    snowstorm::World sliding;
    sliding.step({}, {}, {}, {{aim,{}}}, {true,false}, {true,false});
    unsigned slideShots=0;
    for (int tick=0; tick<46; ++tick)
    {
        const bool fire=sample.stickThrowRequested(sliding.tick()+1,sliding.players()[0].throwReady);
        if (fire)
        {
            REQUIRE((sliding.tick()-1)%snowstorm::World::throwCooldown==0);
            ++slideShots;
        }
        sliding.step({}, {fire,false}, {}, {{aim,{}}}, {true,false});
    }
    REQUIRE(slideShots==4); // A held stick does not spend rapid shots every tick.
    pad.axis(2,0);
    sample=controllers.poll().players[0];
    REQUIRE_FALSE(sample.stickThrowRequested(100,0));
    const auto facing=world.players()[0].facing;
    world.step({}, {}, {}, {{sample.aim,{}}}, {true,false});
    REQUIRE(world.players()[0].facing.x==facing.x);
    REQUIRE(world.players()[0].facing.y==facing.y);
    pad.axis(2,1000); // Drift inside the aim deadzone must not fire.
    REQUIRE_FALSE(controllers.poll().players[0].stickThrowRequested(100,0));
    pad.axis(2,32767);
    controllers.blockUntilNeutral();
    REQUIRE_FALSE(controllers.poll().players[0].stickThrowRequested(100,0));
    pad.axis(0,0); pad.axis(2,0);
    (void)controllers.poll();
    pad.axis(2,32767);
    REQUIRE(controllers.poll().players[0].stickThrowRequested(100,0));
    pad.disconnect();
    REQUIRE_FALSE(controllers.poll().players[0].stickThrowRequested(100,0));
}

TEST_CASE("Connect and resume require neutral controls without phantom actions", "[controllers]")
{
    snowstorm::Controllers controllers({}, snowstorm::ControllerDevices::VirtualOnly);
    VirtualPad pad("Virtual DualSense",0x054c,0x0ce6,"PS5");
    pad.button(0,true);
    REQUIRE_FALSE(controllers.poll().players[0].throwPressed);
    REQUIRE_FALSE(controllers.poll().players[0].throwPressed);
    pad.button(0,false);
    (void)controllers.poll();
    pad.button(0,true);
    REQUIRE(controllers.poll().players[0].throwPressed);
    controllers.blockUntilNeutral();
    REQUIRE_FALSE(controllers.poll().players[0].throwPressed);
    pad.button(0,false);
    (void)controllers.poll();
    pad.button(6,true);
    REQUIRE(controllers.poll().players[0].pausePressed);
    REQUIRE_FALSE(controllers.poll().players[0].pausePressed);
}

TEST_CASE("Two controller assignments survive hot unplug and support swapping", "[controllers]")
{
    snowstorm::Controllers controllers({}, snowstorm::ControllerDevices::VirtualOnly);
    VirtualPad first("Virtual PS4",0x054c,0x09cc,"PS4");
    VirtualPad second("Virtual Xbox",0x045e,0x0b13,"XboxOne");
    (void)controllers.poll();
    first.axis(0,32767);
    second.axis(1,-32768);
    auto sample=controllers.poll();
    REQUIRE(sample.players[0].movement.x == 1);
    REQUIRE(sample.players[1].movement.y == -1);
    controllers.swapPlayers();
    first.axis(0,0); second.axis(1,0);
    (void)controllers.poll();
    first.axis(0,32767);
    sample=controllers.poll();
    REQUIRE(sample.players[1].movement.x == 1);
    REQUIRE(sample.players[0].movement.x == 0);
    first.disconnect();
    sample=controllers.poll();
    REQUIRE(sample.disconnected);
    REQUIRE_FALSE(sample.players[1].connected);
    REQUIRE(sample.players[0].connected);
    REQUIRE(sample.players[1].movement.x == 0);
    REQUIRE_FALSE(sample.players[1].throwPressed);
    REQUIRE_FALSE(controllers.poll().disconnected);
    VirtualPad replacement("Virtual PS5",0x054c,0x0ce6,"PS5");
    sample=controllers.poll();
    REQUIRE(sample.players[0].connected);
    REQUIRE(sample.players[1].connected);
    REQUIRE(controllers.labels()[0] == "XBOX");
    REQUIRE(controllers.labels()[1] == "PS5");
}

TEST_CASE("Northern edge leaves room for a full character above its feet", "[controllers][camera]")
{
    const float northernFeet = snowstorm::camera::groundTop +
                               snowstorm::World::playerRadius * snowstorm::camera::yPixelsPerUnit;
    REQUIRE(northernFeet - snowstorm::playerSprite::footY >= snowstorm::camera::boardTop);
    REQUIRE(snowstorm::camera::groundTop +
                snowstorm::World::arenaSize * snowstorm::camera::yPixelsPerUnit ==
            Catch::Approx(snowstorm::camera::boardTop + snowstorm::camera::boardHeight));
}

TEST_CASE("Screen-to-world projection retains analog magnitude and visible angle", "[controllers][analog]")
{
    const snowstorm::Vector2 screen{0.4F,-0.2F};
    const auto world=snowstorm::camera::worldInput(screen);
    REQUIRE(std::hypot(world.x,world.y) == Catch::Approx(std::hypot(screen.x,screen.y)));
    REQUIRE((world.y*snowstorm::camera::yPixelsPerUnit)/(world.x*snowstorm::camera::xPixelsPerUnit)
        == Catch::Approx(screen.y/screen.x));
}

TEST_CASE("Held sticks cannot move or aim until neutral after resume", "[controllers]")
{
    snowstorm::Controllers controllers({}, snowstorm::ControllerDevices::VirtualOnly);
    VirtualPad pad("Virtual PS4",0x054c,0x09cc,"PS4");
    (void)controllers.poll();
    pad.axis(0,32767); pad.axis(2,24000);
    REQUIRE(controllers.poll().players[0].movement.x == 1);
    controllers.blockUntilNeutral();
    auto sample=controllers.poll();
    REQUIRE(sample.players[0].movement.x == 0);
    REQUIRE(sample.players[0].aim.x == 0);
    REQUIRE(sample.players[0].anyHeld);
    pad.axis(0,0); pad.axis(2,0);
    (void)controllers.poll();
    pad.axis(0,32767);
    REQUIRE(controllers.poll().players[0].movement.x == 1);
}

TEST_CASE("Diagnostics show raw inputs while neutral gating blocks gameplay", "[controllers][diagnostics]")
{
    snowstorm::Controllers controllers({}, snowstorm::ControllerDevices::VirtualOnly);
    VirtualPad pad("Virtual Diagnostic PS5",0x054c,0x0ce6,"PS5");
    pad.axis(0,19333);
    pad.axis(2,-16384);
    pad.button(2,true);
    const auto frame=controllers.poll();
    const auto& input=frame.players[0];
    REQUIRE(input.connected);
    REQUIRE_FALSE(input.telemetry.ready);
    REQUIRE(input.movement.x == 0);
    REQUIRE(input.aim.x == 0);
    REQUIRE(input.telemetry.rawMovement.x == Catch::Approx(19333.0F/32767));
    REQUIRE(input.telemetry.rawAim.x == -0.5F);
    REQUIRE(input.telemetry.filteredMovement.x == Catch::Approx(0.5F).margin(0.001));
    REQUIRE((input.telemetry.buttons & (1U<<SDL_CONTROLLER_BUTTON_X)) != 0);
    REQUIRE(controllers.names()[0] == "Virtual Diagnostic PS5");
    pad.axis(0,0); pad.axis(2,0); pad.button(2,false);
    REQUIRE(controllers.poll().players[0].telemetry.ready);
    pad.disconnect();
    const auto disconnected=controllers.poll();
    REQUIRE(disconnected.players[0].telemetry.buttons == 0);
    REQUIRE(disconnected.players[0].telemetry.rawMovement.x == 0);
    REQUIRE(controllers.names()[0].empty());
}

TEST_CASE("Diagnostic press counters count edges rather than held frames", "[controllers][diagnostics]")
{
    snowstorm::Controllers controllers({}, snowstorm::ControllerDevices::VirtualOnly);
    VirtualPad pad("Virtual Diagnostic Xbox",0x045e,0x0b13,"XboxOne");
    (void)controllers.poll();
    pad.axis(5,12000);
    pad.button(10,true);
    auto frame=controllers.poll();
    REQUIRE(frame.players[0].telemetry.rightTrigger == Catch::Approx(0.6831F).margin(0.001));
    REQUIRE(frame.players[0].telemetry.throwPresses == 1);
    REQUIRE(frame.players[0].telemetry.buildPresses == 1);
    for(int i=0;i<10;++i) frame=controllers.poll();
    REQUIRE(frame.players[0].telemetry.throwPresses == 1);
    pad.button(2,true);
    pad.button(6,true);
    frame=controllers.poll();
    REQUIRE(frame.players[0].telemetry.buildPresses == 1);
    REQUIRE(frame.players[0].telemetry.pausePresses == 1);
    controllers.resetPressCounts();
    frame=controllers.poll();
    REQUIRE(frame.players[0].telemetry.throwPresses == 0);
    REQUIRE(frame.players[0].telemetry.buildPresses == 0);
    REQUIRE(frame.players[0].telemetry.pausePresses == 0);
    REQUIRE_FALSE(frame.players[0].throwPressed);
    pad.button(2,false);
    pad.axis(5,-32768); (void)controllers.poll();
    pad.axis(5,12000);
    frame=controllers.poll();
    REQUIRE(frame.players[0].telemetry.buildPresses == 1);
    REQUIRE(frame.players[0].telemetry.throwPresses == 0);
}

TEST_CASE("L2 slide requires neutral and counts only fresh edges", "[controllers][slide]")
{
    snowstorm::Controllers controllers({}, snowstorm::ControllerDevices::VirtualOnly);
    VirtualPad pad("Virtual Slide PS5",0x054c,0x0ce6,"PS5");
    (void)controllers.poll(); // Open the virtual device with neutral trigger axes.
    controllers.blockUntilNeutral();
    pad.axis(4,12000);
    auto sample=controllers.poll();
    REQUIRE(sample.players[0].anyHeld);
    REQUIRE_FALSE(sample.players[0].slidePressed);
    REQUIRE_FALSE(sample.players[0].telemetry.ready);
    pad.axis(4,-32768);
    (void)controllers.poll();
    pad.axis(4,12000);
    sample=controllers.poll();
    REQUIRE(sample.players[0].slidePressed);
    REQUIRE_FALSE(sample.players[0].buildPressed);
    REQUIRE(sample.players[0].telemetry.slidePresses == 1);
    REQUIRE_FALSE(controllers.poll().players[0].slidePressed);
    controllers.resetPressCounts();
    sample=controllers.poll();
    REQUIRE(sample.players[0].telemetry.slidePresses == 0);
    REQUIRE_FALSE(sample.players[0].slidePressed);
    controllers.blockUntilNeutral();
    REQUIRE_FALSE(controllers.poll().players[0].slidePressed);
    pad.axis(4,-32768);
    (void)controllers.poll();
    pad.axis(4,12000);
    REQUIRE(controllers.poll().players[0].slidePressed);
    pad.disconnect();
    REQUIRE_FALSE(controllers.poll().players[0].slidePressed);
}

TEST_CASE("Configured deadzones filter input and require neutral after changes", "[controllers][settings]")
{
    snowstorm::Controllers controllers({}, snowstorm::ControllerDevices::VirtualOnly);
    VirtualPad pad("Virtual settings Xbox",0x045e,0x0b13,"XboxOne");
    (void)controllers.poll();
    pad.axis(0,8192); pad.axis(2,8192);
    REQUIRE(controllers.poll().players[0].movement.x>0);
    controllers.setDeadzones(.3F,.4F);
    auto sample=controllers.poll();
    REQUIRE(sample.players[0].movement.x==0);
    REQUIRE(sample.players[0].aim.x==0);
    pad.axis(0,0); pad.axis(2,0); (void)controllers.poll();
    pad.axis(0,22937); pad.axis(2,22937);
    sample=controllers.poll();
    REQUIRE(sample.players[0].movement.x==Catch::Approx((.7F-.3F)/.7F).margin(.001));
    REQUIRE(sample.players[0].aim.x==Catch::Approx(.5F).margin(.001));
    REQUIRE(sample.players[0].telemetry.movementDeadzone==.3F);
    REQUIRE_THROWS(controllers.setDeadzones(.6F,.2F));
    REQUIRE(controllers.poll().players[0].telemetry.movementDeadzone==.3F);
}

TEST_CASE("Menu stick and D-pad navigation use edges and neutral gating", "[controllers][menus]")
{
    snowstorm::Controllers controllers({},snowstorm::ControllerDevices::VirtualOnly);
    VirtualPad pad("Virtual menu pad",0x045e,0x0b13,"XboxOne");
    pad.button(16,true); // Held D-pad at connection must never select a menu row.
    auto frame=controllers.poll();
    REQUIRE_FALSE(frame.players[0].telemetry.ready);
    REQUIRE(frame.players[0].anyHeld);
    REQUIRE(frame.players[0].menuVertical==0);
    pad.button(16,false);
    (void)controllers.poll();
    pad.button(16,true);
    REQUIRE(controllers.poll().players[0].menuVertical==1);
    REQUIRE(controllers.poll().players[0].menuVertical==0);
    pad.button(16,false);
    (void)controllers.poll();
    pad.axis(0,30000);
    REQUIRE(controllers.poll().players[0].menuHorizontal==1);
    REQUIRE(controllers.poll().players[0].menuHorizontal==0);
    pad.axis(0,21000); // Remains latched, without repeat near activation threshold.
    REQUIRE(controllers.poll().players[0].menuHorizontal==0);
    pad.axis(0,0);
    (void)controllers.poll();
    pad.axis(0,-30000);
    REQUIRE(controllers.poll().players[0].menuHorizontal==-1);
    pad.axis(0,0);
    pad.button(1,true);
    REQUIRE(controllers.poll().players[0].backPressed);
    REQUIRE_FALSE(controllers.poll().players[0].backPressed);
    controllers.blockUntilNeutral();
    REQUIRE_FALSE(controllers.poll().players[0].backPressed);
    pad.button(1,false);
    (void)controllers.poll();
    pad.button(1,true);
    REQUIRE(controllers.poll().players[0].backPressed);
}

TEST_CASE("Rebound pad actions preserve fixed menu buttons and neutral gating", "[controllers][bindings]")
{
    snowstorm::Controllers controllers({},snowstorm::ControllerDevices::VirtualOnly);
    VirtualPad pad("Virtual rebound pad",0x045e,0x0b13,"XboxOne");
    (void)controllers.poll();
    auto bindings=snowstorm::defaultPadBindings;
    (void)snowstorm::rebindPad(bindings,0,0,snowstorm::PadControl::Y);
    (void)snowstorm::rebindPad(bindings,0,2,snowstorm::PadControl::RB);
    controllers.setBindings(bindings);
    pad.button(3,true); // Y held while applying must be gated.
    REQUIRE_FALSE(controllers.poll().players[0].throwPressed);
    pad.button(3,false); (void)controllers.poll();
    pad.button(3,true);
    auto frame=controllers.poll();
    REQUIRE(frame.players[0].throwPressed);
    REQUIRE(frame.players[0].controlsPressed & snowstorm::padBit(snowstorm::PadControl::Y));
    REQUIRE_FALSE(controllers.poll().players[0].throwPressed);
    pad.button(3,false); (void)controllers.poll();
    pad.button(0,true);
    frame=controllers.poll();
    REQUIRE(frame.players[0].confirmPressed);
    REQUIRE_FALSE(frame.players[0].throwPressed);
    pad.button(0,false); (void)controllers.poll();
    pad.button(1,true);
    frame=controllers.poll();
    REQUIRE(frame.players[0].backPressed);
    REQUIRE_FALSE(frame.players[0].slidePressed);
    pad.button(1,false); (void)controllers.poll();
    pad.button(10,true); // Right shoulder now slides.
    frame=controllers.poll();
    REQUIRE(frame.players[0].slidePressed);
    REQUIRE_FALSE(frame.players[0].backPressed);
    auto invalid=bindings; invalid[0][0]=0;
    REQUIRE_THROWS(controllers.setBindings(invalid));
}

TEST_CASE("Multiplayer pads fill controller slots and late Start joins require release", "[controllers]")
{
    using namespace snowstorm;
    Controllers controllers({},ControllerDevices::VirtualOnly);
    VirtualPad first("Virtual P3",0x045e,0x0b13,"XboxOne");
    controllers.configureSlots({false,false,true,true},false);
    auto frame=controllers.poll(true);
    REQUIRE(frame.joined);
    REQUIRE_FALSE(frame.players[0].connected);
    REQUIRE_FALSE(frame.players[1].connected);
    REQUIRE(frame.players[2].connected);
    REQUIRE_FALSE(frame.players[3].connected);

    VirtualPad late("Virtual P4",0x054c,0x0ce6,"PS5");
    frame=controllers.poll(true);
    REQUIRE_FALSE(frame.players[3].connected);
    late.axis(2,24000);
    late.button(6,true);
    frame=controllers.poll(false);
    REQUIRE_FALSE(frame.players[3].connected);
    late.button(6,false);
    (void)controllers.poll(true);
    late.button(6,true);
    frame=controllers.poll(true);
    REQUIRE(frame.joined);
    REQUIRE(frame.players[3].connected);
    REQUIRE_FALSE(frame.players[3].pausePressed);
    REQUIRE_FALSE(frame.players[3].telemetry.ready);
    late.button(6,false);
    frame=controllers.poll(true);
    REQUIRE_FALSE(frame.players[3].telemetry.ready);
    late.axis(2,0);
    REQUIRE(controllers.poll().players[3].telemetry.ready);
    late.axis(2,24000);
    frame=controllers.poll();
    REQUIRE(frame.players[3].aim.x>0);
    REQUIRE(frame.players[2].aim.x==0);
    late.disconnect();
    REQUIRE(controllers.poll().disconnected);
}

TEST_CASE("SDL rumble follows the assigned virtual pad across swaps", "[controllers][rumble]")
{
    snowstorm::Controllers controllers({},snowstorm::ControllerDevices::VirtualOnly);
    VirtualPad a("Virtual Xbox",0x045e,0x0b13,"XboxOne");
    VirtualPad b("Virtual DualSense",0x054c,0x0ce6,"PS5");
    const auto frame=controllers.poll();
    REQUIRE(frame.players[1].connected);
    controllers.rumble(1,36500,18000,125);
    CHECK(a.calls==0);
    CHECK(b.calls==1);
    CHECK(b.lowMotor==36500);
    CHECK(b.highMotor==18000);
    std::cout<<"P2 DualSense motors "<<b.lowMotor<<" "<<b.highMotor<<" calls "<<b.calls<<'\n';
    controllers.swapPlayers();
    controllers.rumble(1,29000,18500,260);
    CHECK(a.calls==1);
    CHECK(a.lowMotor==29000);
    CHECK(a.highMotor==18500);
    std::cout<<"P2 after swap Xbox motors "<<a.lowMotor<<" "<<a.highMotor<<" calls "<<a.calls<<'\n';
    controllers.rumble(1,0,0,0);
    controllers.rumble(3,123,456,100);
    CHECK(a.calls==1);
    CHECK(b.calls==1);
}
