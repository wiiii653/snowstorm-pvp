#include "SceneRenderer.hpp"
#include "ArcadeAudio.hpp"
#include "Controllers.hpp"
#include "InputProjection.hpp"
#include "snowstorm/data/Files.hpp"
#include "snowstorm/ai/ComputerPlayer.hpp"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <array>
#include <iostream>
#include <cmath>
#include <filesystem>
#include <optional>
#include <memory>
#include <cstdlib>
#include <vector>
#include <string_view>

namespace
{
using Key = sf::Keyboard::Key;

float axis(Key negative, Key positive)
{
    return static_cast<float>(sf::Keyboard::isKeyPressed(positive)) -
           static_cast<float>(sf::Keyboard::isKeyPressed(negative));
}

void present(sf::RenderTarget& target, const sf::Texture& pixels)
{
    const auto size = target.getSize();
    const float fit = std::min(static_cast<float>(size.x) / snowstorm::SceneRenderer::pixelWidth,
                               static_cast<float>(size.y) / snowstorm::SceneRenderer::pixelHeight);
    // Whole-number enlargement preserves evenly sized pixels. Tiny windows use
    // nearest-neighbor downscaling to keep the entire arena available.
    const float scale = fit >= 1.0F ? std::floor(fit) : fit;
    target.setView(sf::View(sf::FloatRect({0, 0},
        {static_cast<float>(size.x), static_cast<float>(size.y)})));
    target.clear(sf::Color(13, 29, 44));
    sf::Sprite screen(pixels);
    screen.setScale({scale, scale});
    screen.setPosition({std::floor((size.x - snowstorm::SceneRenderer::pixelWidth * scale) / 2),
                        std::floor((size.y - snowstorm::SceneRenderer::pixelHeight * scale) / 2)});
    target.draw(screen);
}
} // namespace

int run(int argc, char* argv[])
{
    std::error_code error;
    auto executable = std::filesystem::read_symlink("/proc/self/exe", error);
    if (error)
        executable = std::filesystem::absolute(argv[0]);
    auto assetRoot = executable.parent_path() / "assets";
    auto dataRoot=executable.parent_path()/"data";
    const auto* config=std::getenv("XDG_CONFIG_HOME");
    const auto* userHome=std::getenv("HOME");
    std::filesystem::path settingsPath = config && *config ? std::filesystem::path(config)/"snowstorm-pvp/settings.json" :
        userHome && *userHome ? std::filesystem::path(userHome)/".config/snowstorm-pvp/settings.json" : executable.parent_path()/"settings.json";
    std::optional<std::filesystem::path> mapOverride, validateMap, exportMap;
    std::string level;
    bool writeSettings=false;
    std::optional<std::filesystem::path> screenshot;
    std::filesystem::path controllerMappings;
    bool listControllers = false;
    bool controllerTest = false;
    bool noAudio = false;
    for (int i = 1; i < argc; ++i)
    {
        const std::string_view argument(argv[i]);
        if (argument == "--help")
        {
            std::cout << "Usage: snowstorm_client [--assets DIR] [--screenshot FILE] [--list-controllers]\n"
                         "       [--controller-mappings FILE] [--controller-test] [--no-audio]\n"
                         "       [--data DIR] [--map FILE] [--level ID] [--settings FILE]\n"
                         "       [--validate-map FILE] [--export-map FILE] [--save-settings]\n"
                         "P1 WASD / F throw / G build / LShift slide;\n"
                         "P2 arrows / K throw / L build / RShift slide; Escape pause; R rematch; M mute sound; F11 fullscreen.\n"
                         "Pads: LS walk / RS aim and shoot / R2 or RT build / R1 or RB alternate throw / Circle or B slide / Start pause / A rematch.\n"
                         "F2 match setup. F3 tests pads. Tab swaps pad slots and pauses. First to 10 points or 5 minutes.\n";
            std::cout << "Title: Left/Right or pad left stick/D-pad chooses Human/Computer opponent;\n"
                         "Enter / pad Start or A to play; Escape quits. Paused/results: Q returns to title.\n";
            return 0;
        }
        if (argument == "--no-audio") { noAudio=true; continue; }
        if (argument == "--save-settings") { writeSettings=true; continue; }
        if ((argument == "--data" || argument == "--map" || argument == "--level" ||
             argument == "--settings" || argument == "--validate-map" || argument == "--export-map") && i+1<argc)
        {
            const std::string value=argv[++i];
            if (argument=="--data") dataRoot=value;
            else if (argument=="--map") mapOverride=value;
            else if (argument=="--level") level=value;
            else if (argument=="--settings") settingsPath=value;
            else if (argument=="--validate-map") validateMap=value;
            else exportMap=value;
            continue;
        }
        if (argument == "--controller-test")
        {
            controllerTest = true;
            continue;
        }
        if (argument == "--list-controllers")
        {
            listControllers = true;
            continue;
        }
        if ((argument == "--assets" || argument == "--screenshot" ||
             argument == "--controller-mappings") && i + 1 < argc)
        {
            if (argument == "--assets") assetRoot = argv[++i];
            else if (argument == "--screenshot") screenshot = argv[++i];
            else controllerMappings = argv[++i];
        }
        else
        {
            std::cerr << "Unknown or incomplete argument. Use --help.\n";
            return 1;
        }
    }
    if (controllerMappings.empty() && std::filesystem::exists(assetRoot / "controllers/gamecontrollerdb.txt"))
        controllerMappings = assetRoot / "controllers/gamecontrollerdb.txt";
    if (listControllers)
    {
        snowstorm::Controllers controllers(controllerMappings);
        (void)controllers.poll();
        std::cout << "SDL " << SDL_MAJOR_VERSION << '.' << SDL_MINOR_VERSION << '.' << SDL_PATCHLEVEL << '\n';
        const int count = SDL_NumJoysticks();
        if (count == 0) std::cout << "No controllers detected. Connect or pair one and try again.\n";
        for (int i=0; i<count; ++i)
            std::cout << i << ": " << SDL_JoystickNameForIndex(i)
                      << (SDL_IsGameController(i) ? " [mapped]" : " [unmapped - supply a mapping]") << '\n';
        return 0;
    }
    if (validateMap)
    {
        const auto arena=snowstorm::loadArena(*validateMap,level);
        std::cout << "Valid arena: " << arena.name << " / " << arena.obstacles.size()
                  << " obstacles / " << arena.props.size() << " holiday props / "
                  << arena.spawns.size() << " spawns\n";
        return 0;
    }
    auto settings=std::filesystem::exists(settingsPath) ? snowstorm::loadSettings(settingsPath) : snowstorm::Settings{};
    if (mapOverride) settings.map=std::filesystem::absolute(*mapOverride).string();
    if (mapOverride) settings.level.clear();
    if (!level.empty()) settings.level=level;
    const auto loadSelected=[&](const snowstorm::Settings& value) {
        return snowstorm::loadArena(dataRoot/"maps"/value.map,value.level);
    };
    auto selectedArena=loadSelected(settings);
    if (writeSettings) { snowstorm::saveSettings(settingsPath,settings); return 0; }
    if (exportMap) { snowstorm::saveArena(*exportMap,selectedArena); return 0; }
    const snowstorm::ResourceManager resources(assetRoot);
    const snowstorm::SceneRenderer renderer(resources);
    sf::RenderTexture pixelFrame({snowstorm::SceneRenderer::pixelWidth,
                                   snowstorm::SceneRenderer::pixelHeight});
    pixelFrame.setSmooth(false);
    if (screenshot)
    {
        sf::RenderTexture frame({1280, 720});
        if (controllerTest)
        {
            snowstorm::Controllers pads(controllerMappings);
            pads.setDeadzones(settings.movementDeadzone,settings.aimDeadzone);
            const auto frame = pads.poll();
            renderer.drawControllerTest(pixelFrame, frame, pads.labels(), pads.names());
        }
        else renderer.draw(pixelFrame, snowstorm::World(settings.matchRules(),selectedArena), false,
                           {"",settings.opponent==snowstorm::Opponent::Computer ? "CPU" : ""});
        pixelFrame.display();
        present(frame, pixelFrame.getTexture());
        frame.display();
        return frame.getTexture().copyToImage().saveToFile(*screenshot) ? 0 : 1;
    }
    snowstorm::Controllers controllers(controllerMappings);
    controllers.setDeadzones(settings.movementDeadzone,settings.aimDeadzone);
    sf::RenderWindow window(sf::VideoMode({snowstorm::SceneRenderer::pixelWidth*static_cast<unsigned>(settings.pixelScale),
                                           snowstorm::SceneRenderer::pixelHeight*static_cast<unsigned>(settings.pixelScale)}), "Snowstorm PvP | P1 WASD | P2 arrows");
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
    window.setView(sf::View(sf::FloatRect({0.0F, 0.0F}, {1280.0F, 720.0F})));
    snowstorm::World world(settings.matchRules(),selectedArena);
    snowstorm::ComputerPlayer computer;
    auto audio=noAudio ? nullptr : std::make_unique<snowstorm::ArcadeAudio>(assetRoot);
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    bool fullscreen=false;
    auto windowedSize=window.getSize();
    auto windowedPosition=window.getPosition();
    bool setupOpen=false;
    bool titleScreen=!controllerTest;
    bool titleDirectionHeld=false;
    auto draft=settings;
    int setupRow=0;
    std::string setupStatus;
    std::vector<std::string> maps;
    if (std::filesystem::is_directory(dataRoot/"maps"))
        for (const auto& entry:std::filesystem::directory_iterator(dataRoot/"maps"))
            if (entry.is_regular_file() && (entry.path().extension()==".json" || entry.path().extension()==".ldtk"))
                maps.push_back(entry.path().filename().string());
    maps.push_back(settings.map);
    std::sort(maps.begin(),maps.end());
    maps.erase(std::unique(maps.begin(),maps.end()),maps.end());
    sf::Clock clock;
    double accumulator = 0.0;
    bool paused = controllerTest;
    bool waitForRelease = false;
    std::array<bool, 2> pendingThrows{};
    std::array<bool, 2> pendingBuilds{};
    std::array<bool, 2> pendingSlides{};
    const auto resetControls = [&] {
        if (audio) audio->silence();
        pendingThrows = {};
        pendingBuilds = {};
        pendingSlides = {};
        waitForRelease = true;
        controllers.blockUntilNeutral();
        accumulator = 0;
        (void)clock.restart();
    };
    const auto rematch = [&] {
        world = snowstorm::World(settings.matchRules(),selectedArena);
        computer.reset();
        feedback.reset(world);
        paused = false;
        titleScreen = false;
        resetControls();
    };
    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>()) window.close();
            if (event->is<sf::Event::FocusLost>())
            {
                paused = true;
                resetControls();
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            {
                if (!window.hasFocus()) continue;
                if (key->code == Key::F11)
                {
                    auto mode=sf::VideoMode::getDesktopMode();
                    if (!fullscreen)
                    {
                        if (!mode.isValid())
                        {
                            const auto& modes=sf::VideoMode::getFullscreenModes();
                            if (modes.empty())
                            {
                                std::cerr << "No fullscreen video mode available\n";
                                continue;
                            }
                            mode=modes.front();
                        }
                        windowedSize=window.getSize();
                        windowedPosition=window.getPosition();
                    }
                    fullscreen=!fullscreen;
                    window.create(fullscreen ? mode : sf::VideoMode(windowedSize),
                                  "Snowstorm PvP",sf::Style::Default,
                                  fullscreen ? sf::State::Fullscreen : sf::State::Windowed);
                    window.setFramerateLimit(60);
                    window.setKeyRepeatEnabled(false);
                    if (!fullscreen) window.setPosition(windowedPosition);
                    paused=true;
                    resetControls();
                    break;
                }
                if (key->code == Key::M && audio) audio->toggleMute();
                if (key->code == Key::F2)
                {
                    setupOpen=!setupOpen;
                    controllerTest=false;
                    paused=true;
                    draft=settings;
                    setupStatus="CHANGES START A NEW MATCH";
                    resetControls();
                    continue;
                }
                if (setupOpen)
                {
                    if (key->code==Key::Escape) { setupOpen=false; resetControls(); continue; }
                    if (key->code==Key::Up) setupRow=(setupRow+7)%8;
                    if (key->code==Key::Down) setupRow=(setupRow+1)%8;
                    const int direction=key->code==Key::Right ? 1 : key->code==Key::Left ? -1 : 0;
                    if (direction)
                    {
                        if (setupRow==0)
                        {
                            auto found=std::find(maps.begin(),maps.end(),draft.map);
                            const auto index=found==maps.end() ? 0 : static_cast<int>(found-maps.begin());
                            draft.map=maps[static_cast<std::size_t>((index+direction+static_cast<int>(maps.size()))%static_cast<int>(maps.size()))];
                            draft.level.clear();
                        }
                        if (setupRow==1) draft.scoreLimit=std::clamp(draft.scoreLimit+direction,1,50);
                        if (setupRow==2) draft.durationSeconds=std::clamp(draft.durationSeconds+direction*30,30,1800);
                        if (setupRow==3) draft.movementDeadzone=std::clamp(std::round(draft.movementDeadzone*100+direction)/100,0.0F,0.5F);
                        if (setupRow==4) draft.aimDeadzone=std::clamp(std::round(draft.aimDeadzone*100+direction)/100,0.0F,0.5F);
                        if (setupRow==5) draft.animations=!draft.animations;
                        if (setupRow==6) draft.pixelScale=std::clamp(draft.pixelScale+direction,1,4);
                        if (setupRow==7) draft.opponent=draft.opponent==snowstorm::Opponent::Human ?
                            snowstorm::Opponent::Computer : snowstorm::Opponent::Human;
                        setupStatus="CHANGES START A NEW MATCH";
                    }
                    if (key->code==Key::Enter)
                    {
                        try
                        {
                            auto arena=loadSelected(draft);
                            snowstorm::World next(draft.matchRules(),arena);
                            snowstorm::saveSettings(settingsPath,draft);
                            selectedArena=std::move(arena);
                            settings=draft;
                            world=std::move(next);
                            computer.reset();
                            controllers.setDeadzones(settings.movementDeadzone,settings.aimDeadzone);
                            feedback.reset(world);
                            setupOpen=false;
                            paused=false;
                            titleScreen=false;
                            windowedSize={snowstorm::SceneRenderer::pixelWidth*static_cast<unsigned>(settings.pixelScale),
                                          snowstorm::SceneRenderer::pixelHeight*static_cast<unsigned>(settings.pixelScale)};
                            if (!fullscreen) window.setSize(windowedSize);
                            resetControls();
                        }
                        catch (const std::exception& e)
                        {
                            std::cerr << "Cannot apply settings: " << e.what() << '\n';
                            setupStatus="CANNOT APPLY / CHECK MAP AND SETTINGS PATH";
                        }
                    }
                    continue;
                }
                if (key->code == Key::F3)
                {
                    controllerTest = !controllerTest;
                    paused = true;
                    controllers.resetPressCounts();
                    resetControls();
                }
                if (controllerTest && key->code == Key::C) controllers.resetPressCounts();
                if (!controllerTest && key->code == Key::Q && !titleScreen &&
                    (paused || world.result() != snowstorm::MatchResult::Playing))
                {
                    titleScreen=true;
                    paused=false;
                    resetControls();
                    continue;
                }
                if (titleScreen && !controllerTest)
                {
                    if (key->code==Key::Left || key->code==Key::Right)
                        settings.opponent=settings.opponent==snowstorm::Opponent::Human ?
                            snowstorm::Opponent::Computer : snowstorm::Opponent::Human;
                    if (key->code == Key::Enter) rematch();
                    else if (key->code == Key::Escape) window.close();
                    continue;
                }
                if (key->code == Key::Escape)
                {
                    if (controllerTest) { controllerTest = false; paused = true; }
                    else paused = !paused;
                    resetControls();
                }
                if (key->code == Key::Tab)
                {
                    controllers.swapPlayers();
                    paused = true;
                    resetControls();
                }
                if (!controllerTest && key->code == Key::R) rematch();
                if (!paused && !waitForRelease && world.result() == snowstorm::MatchResult::Playing)
                {
                    if (key->code == Key::F) pendingThrows[0] = true;
                    if (key->code == Key::K) pendingThrows[1] = true;
                    if (key->code == Key::G) pendingBuilds[0] = true;
                    if (key->code == Key::L) pendingBuilds[1] = true;
                    if (key->code == Key::LShift) pendingSlides[0] = true;
                    if (key->code == Key::RShift) pendingSlides[1] = true;
                }
            }
        }
        if (!window.isOpen()) break;
        const auto pads = controllers.poll();
        if (pads.disconnected)
        {
            paused = true;
            resetControls();
        }
        if (!setupOpen && !controllerTest && window.hasFocus() && !pads.disconnected)
        {
            if (titleScreen)
            {
                const auto& pad=pads.players[0];
                const auto directions=(1U<<SDL_CONTROLLER_BUTTON_DPAD_LEFT) | (1U<<SDL_CONTROLLER_BUTTON_DPAD_RIGHT);
                const bool held=pad.telemetry.ready &&
                    (std::abs(pad.movement.x)>.6F || (pad.telemetry.buttons & directions)!=0);
                if (held && !titleDirectionHeld)
                    settings.opponent=settings.opponent==snowstorm::Opponent::Human ?
                        snowstorm::Opponent::Computer : snowstorm::Opponent::Human;
                titleDirectionHeld=held;
            }
            const bool humanP2=settings.opponent==snowstorm::Opponent::Human;
            const bool start = pads.players[0].pausePressed || (humanP2 && pads.players[1].pausePressed);
            const bool confirm = pads.players[0].confirmPressed || (humanP2 && pads.players[1].confirmPressed);
            if (titleScreen && (start || confirm)) rematch();
            else if (world.result() != snowstorm::MatchResult::Playing && (start || confirm)) rematch();
            else if (start)
            {
                paused = !paused;
                resetControls();
            }
        }
        const double elapsed = clock.restart().asSeconds();
        std::array<snowstorm::Vector2, 2> input{}, aim{};
        std::array<bool, 2> twinStick{};
        if (window.hasFocus())
        {
            input = {{{axis(Key::A, Key::D), axis(Key::W, Key::S)},
                      {axis(Key::Left, Key::Right), axis(Key::Up, Key::Down)}}};
            for (std::size_t i=0; i<2; ++i)
            {
                const auto& pad = pads.players[i];
                const bool keyboardMoving = input[i].x != 0 || input[i].y != 0;
                if (!keyboardMoving) input[i] = snowstorm::camera::worldInput(pad.movement);
                aim[i] = snowstorm::camera::worldInput(pad.aim);
                twinStick[i] = pad.connected && !keyboardMoving;
                if (!titleScreen && !paused && !waitForRelease && world.result() == snowstorm::MatchResult::Playing)
                {
                    pendingThrows[i] = pendingThrows[i] || pad.throwPressed;
                    pendingBuilds[i] = pendingBuilds[i] || pad.buildPressed;
                    pendingSlides[i] = pendingSlides[i] || pad.slidePressed;
                }
            }
        }
        if (waitForRelease)
        {
            constexpr std::array keys{Key::W, Key::A, Key::S, Key::D, Key::Up, Key::Left,
                                      Key::Down, Key::Right, Key::F, Key::K, Key::G, Key::L,
                                      Key::LShift, Key::RShift};
            constexpr std::array p1Keys{Key::W,Key::A,Key::S,Key::D,Key::F,Key::G,Key::LShift};
            const auto held=[](Key key) { return sf::Keyboard::isKeyPressed(key); };
            const bool keyboardHeld = settings.opponent==snowstorm::Opponent::Computer ?
                std::any_of(p1Keys.begin(),p1Keys.end(),held) : std::any_of(keys.begin(), keys.end(),
                [](Key key) { return sf::Keyboard::isKeyPressed(key); });
            const bool padHeld = pads.players[0].anyHeld ||
                (settings.opponent==snowstorm::Opponent::Human && pads.players[1].anyHeld);
            if (!keyboardHeld && !padHeld) waitForRelease = false;
            input = {};
            aim = {};
            pendingThrows = {};
            pendingBuilds = {};
            pendingSlides = {};
        }
        if (!titleScreen && !paused && !controllerTest && !setupOpen)
        {
            accumulator = std::min(accumulator + elapsed, 5.0 * snowstorm::tickSeconds);
            while (accumulator >= snowstorm::tickSeconds)
            {
                if (!waitForRelease)
                    for (std::size_t i=0; i<2; ++i)
                    {
                        if (i==1 && settings.opponent==snowstorm::Opponent::Computer) continue;
                        if (pads.players[i].stickThrowRequested(world.tick()+1,world.players()[i].throwReady))
                            pendingThrows[i]=true;
                    }
                if (settings.opponent==snowstorm::Opponent::Computer)
                {
                    const auto command=waitForRelease ? snowstorm::ComputerCommand{} : computer.update(world,1);
                    input[1]=command.movement;
                    aim[1]=command.aim;
                    twinStick[1]=true;
                    pendingThrows[1]=command.throwPressed;
                    pendingBuilds[1]=command.buildPressed;
                    pendingSlides[1]=command.slidePressed;
                }
                world.step(input, pendingThrows, pendingBuilds, aim, twinStick, pendingSlides);
                feedback.observe(world);
                if (audio) audio->play(feedback.events());
                pendingThrows = {};
                pendingBuilds = {};
                pendingSlides = {};
                accumulator -= snowstorm::tickSeconds;
            }
        }
        if (audio) audio->updateMusic(titleScreen ? snowstorm::MusicTrack::Title : snowstorm::MusicTrack::Gameplay,
            !window.hasFocus() || setupOpen || controllerTest || (!titleScreen && paused));
        window.setTitle(titleScreen ? "Snowstorm PvP | Enter / pad Start to play" : controllerTest ? "Snowstorm PvP | Controller check - F3 or Escape to return" : paused ? "Snowstorm PvP | PAUSED - Escape / Start to resume" :
                                  "Snowstorm PvP | Keyboard or PS4 / PS5 / Xbox | Tab swaps pads");
        if (window.getSize().x == 0 || window.getSize().y == 0) continue;
        if (setupOpen) renderer.drawSettings(pixelFrame,draft,setupRow,setupStatus);
        else if (controllerTest) renderer.drawControllerTest(pixelFrame, pads, controllers.labels(), controllers.names());
        else if (titleScreen) renderer.drawTitle(pixelFrame,!audio || audio->muted(),settings.opponent);
        else
        {
            auto labels=controllers.labels();
            if (settings.opponent==snowstorm::Opponent::Computer) labels[1]="CPU";
            renderer.draw(pixelFrame, world, paused, labels,
                           settings.animations ? feedback.values() : std::array<snowstorm::PlayerFeedback,2>{},
                           feedback.bursts(),settings.animations,!audio || audio->muted(),feedback.puddles());
        }
        pixelFrame.display();
        present(window, pixelFrame.getTexture());
        window.display();
    }
    return 0;
}

int main(int argc, char* argv[])
{
    try
    {
        return run(argc, argv);
    }
    catch (const std::exception& error)
    {
        std::cerr << "Cannot start Snowstorm: " << error.what()
                  << "\nUse --help for map, settings, and asset options.\n";
        return 1;
    }
}
