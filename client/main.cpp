#include "SceneRenderer.hpp"
#include "TitleEffects.hpp"
#include "Exhibition.hpp"
#include "ArcadeAudio.hpp"
#include "Controllers.hpp"
#include "InputProjection.hpp"
#include "Keyboard.hpp"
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
    bool demo = false;
    bool fullscreen = false;
    for (int i = 1; i < argc; ++i)
    {
        const std::string_view argument(argv[i]);
        if (argument == "--help")
        {
            std::cout << "Usage: snowstorm_client [--assets DIR] [--screenshot FILE] [--list-controllers]\n"
                         "       [--controller-mappings FILE] [--controller-test] [--no-audio] [--demo] [--fullscreen]\n"
                         "       [--data DIR] [--map FILE] [--level ID] [--settings FILE]\n"
                         "       [--validate-map FILE] [--export-map FILE] [--save-settings]\n"
                         "P1 WASD / F throw (hold to repeat) / G build / LShift slide / LCtrl aim lock;\n"
                         "P2 arrows / K throw (hold to repeat) / L build / RShift slide / RCtrl aim lock.\n"
                         "Escape pause; R rematch; M mute sound; F11 fullscreen.\n"
                         "Pads: LS walk / RS aim and shoot / R2 or RT build / R1 or RB alternate throw / L2 or LT slide / Start pause / A rematch.\n"
                         "F1 how to play. F2 setup includes Points, Last Snowman Standing, Quick Match, weather, keyboard fire, and Classic/Tactical slides.\n"
                         "F4 accessibility: keyboard/pad bindings, independent music/effects volume, large UI.\n"
                         "F5 player style: distinct P1/P2 outfit colours, saved without restarting a match.\n"
                         "F6 or --demo starts a live CPU duel on the title. Enter/A plays. Esc returns.\n"
                         "F3 tests pads. Tab swaps pad slots. Default: first to 10 points or 5 minutes.\n";
            std::cout << "Title: Left/Right or pad left stick/D-pad chooses Human/Computer opponent;\n"
                         "Up/Down or pad D-pad/left stick selects; Enter/A confirms; Escape/B goes back.\n"
                         "Pad Start plays/resumes/rematches. Paused/results: Q returns to title.\n";
            return 0;
        }
        if (argument == "--fullscreen") { fullscreen=true; continue; }
        if (argument == "--demo") { demo=true; continue; }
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
    snowstorm::TitleEffects titleEffects;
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
            pads.setBindings(settings.padBindings);
            const auto frame = pads.poll();
            renderer.drawControllerTest(pixelFrame, frame, pads.labels(), pads.names());
        }
        else
        {
            snowstorm::PlayOverlay overlay;
            overlay.uiScale=settings.uiScale;
            overlay.keyboardAutoFire=settings.keyboardAutoFire;
            overlay.keyboardBindings=settings.keyboardBindings;
            overlay.padBindings=settings.padBindings;
            overlay.outfits=settings.outfits;
            const snowstorm::World initialWorld(settings.matchRules(),selectedArena);
            snowstorm::WeatherFeedback initialWeather;
            initialWeather.reset(initialWorld);
            renderer.draw(pixelFrame,initialWorld,false,
                          {"",settings.opponent==snowstorm::Opponent::Computer ? "CPU" : ""},
                          {},{},settings.animations,noAudio,{},overlay,initialWeather);
        }
        pixelFrame.display();
        present(frame, pixelFrame.getTexture());
        frame.display();
        return frame.getTexture().copyToImage().saveToFile(*screenshot) ? 0 : 1;
    }
    snowstorm::Controllers controllers(controllerMappings);
    controllers.setDeadzones(settings.movementDeadzone,settings.aimDeadzone);
    controllers.setBindings(settings.padBindings);
    sf::Vector2u windowedSize{snowstorm::SceneRenderer::pixelWidth*static_cast<unsigned>(settings.pixelScale),
                              snowstorm::SceneRenderer::pixelHeight*static_cast<unsigned>(settings.pixelScale)};
    const auto desktop=sf::VideoMode::getDesktopMode();
    if (fullscreen && !desktop.isValid())
    {
        std::cerr << "Desktop fullscreen mode unavailable. Starting windowed.\n";
        fullscreen=false;
    }
    sf::RenderWindow window(fullscreen ? desktop : sf::VideoMode(windowedSize),
                            "Snowstorm PvP | P1 WASD | P2 arrows",sf::Style::Default,
                            fullscreen ? sf::State::Fullscreen : sf::State::Windowed);
    window.setMouseCursorVisible(!fullscreen);
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
    window.setView(sf::View(sf::FloatRect({0.0F, 0.0F}, {1280.0F, 720.0F})));
    snowstorm::World world(settings.matchRules(),selectedArena);
    snowstorm::ComputerPlayer computer(settings.difficulty);
    auto audio=noAudio ? nullptr : std::make_unique<snowstorm::ArcadeAudio>(assetRoot);
    if (audio) audio->setVolumes(settings.musicVolume,settings.effectsVolume);
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    auto windowedPosition=window.getPosition();
    if (fullscreen)
        windowedPosition={std::max(0,(static_cast<int>(desktop.size.x)-static_cast<int>(windowedSize.x))/2),
                          std::max(0,(static_cast<int>(desktop.size.y)-static_cast<int>(windowedSize.y))/2)};
    using Screen = snowstorm::LocalScreen;
    using Action = snowstorm::MenuAction;
    snowstorm::LocalMenu menu;
    if (controllerTest) menu.show(Screen::ControllerTest);
    Screen settingsReturn=Screen::Title, controlsReturn=Screen::Title, diagnosticsReturn=Screen::Paused;
    int settingsReturnSelection=0, controlsReturnSelection=0;
    auto draft=settings;
    auto accessDraft=settings;
    Screen accessReturn=Screen::Title;
    int accessReturnSelection=0;
    auto styleDraft=settings;
    Screen styleReturn=Screen::Title;
    int styleReturnSelection=0;
    std::string styleStatus="CHANGES APPLY WHEN SAVED";
    bool capturingBinding=false;
    std::string accessStatus="CHANGES APPLY WHEN SAVED";
    std::string bindingStatus="SELECT AN ACTION AND PRESS ENTER OR A";
    std::string setupStatus;
    std::vector<std::string> maps;
    if (std::filesystem::is_directory(dataRoot/"maps"))
        for (const auto& entry:std::filesystem::directory_iterator(dataRoot/"maps"))
            if (entry.is_regular_file() && (entry.path().extension()==".json" || entry.path().extension()==".ldtk"))
                maps.push_back(entry.path().filename().string());
    maps.push_back(settings.map);
    std::sort(maps.begin(),maps.end());
    maps.erase(std::unique(maps.begin(),maps.end()),maps.end());
    snowstorm::AttractMode attract;
    if (demo && menu.screen==Screen::Title) attract.start(selectedArena);
    sf::Clock clock;
    double accumulator=0.0;
    snowstorm::MatchIntro matchIntro;
    double victorySeconds=0;
    bool waitForRelease=false;
    std::array<bool,2> pendingThrows{}, pendingBuilds{}, pendingSlides{};
    const auto resetControls=[&] {
        if (audio) audio->silence();
        pendingThrows={}; pendingBuilds={}; pendingSlides={};
        waitForRelease=true;
        controllers.blockUntilNeutral();
        accumulator=0;
        (void)clock.restart();
    };
    const auto show=[&](Screen next) {
        attract.cancel();
        menu.show(next);
        resetControls();
    };
    const auto rematch=[&] {
        world=snowstorm::World(settings.matchRules(),selectedArena);
        computer=snowstorm::ComputerPlayer(settings.difficulty);
        feedback.reset(world);
        matchIntro.reset();
        victorySeconds=0;
        show(Screen::Playing);
    };
    const auto openSettings=[&] {
        settingsReturn=menu.screen==Screen::Playing ? Screen::Paused : menu.screen;
        settingsReturnSelection=menu.selected;
        draft=settings;
        setupStatus="CHANGES START A NEW MATCH";
        show(Screen::Settings);
    };
    const auto changeSetting=[&](int direction) {
        if (menu.screen==Screen::PlayerStyle)
        {
            const auto slot=static_cast<std::size_t>(menu.selected);
            styleDraft.outfits[slot]=snowstorm::cycleOutfit(styleDraft.outfits[slot],styleDraft.outfits[1-slot],direction);
            styleStatus="CHANGES APPLY WHEN SAVED";
            return;
        }
        if (menu.screen==Screen::Accessibility)
        {
            if (menu.selected==0) accessDraft.musicVolume=std::clamp(accessDraft.musicVolume+direction*5,0,100);
            if (menu.selected==1) accessDraft.effectsVolume=std::clamp(accessDraft.effectsVolume+direction*5,0,100);
            if (menu.selected==2) accessDraft.uiScale=3-accessDraft.uiScale;
            if (menu.selected==3) accessDraft.keyboardAutoFire=!accessDraft.keyboardAutoFire;
            return;
        }
        using Row = snowstorm::SetupRow;
        switch (snowstorm::setupRow(menu.selected,draft.mode))
        {
        case Row::Mode:
            draft.mode=draft.mode==snowstorm::MatchMode::Points ?
                snowstorm::MatchMode::LastSnowmanStanding : snowstorm::MatchMode::Points;
            break;
        case Row::Preset:
            if (draft.mode==snowstorm::MatchMode::LastSnowmanStanding)
                draft.durationSeconds=draft.durationSeconds==180 ? 300 : 180;
            else if (draft.scoreLimit==5 && draft.durationSeconds==180)
            { draft.scoreLimit=10; draft.durationSeconds=300; }
            else { draft.scoreLimit=5; draft.durationSeconds=180; }
            break;
        case Row::Arena:
        {
            const auto found=std::find(maps.begin(),maps.end(),draft.map);
            const auto index=found==maps.end() ? 0 : static_cast<int>(found-maps.begin());
            draft.map=maps[static_cast<std::size_t>((index+direction+static_cast<int>(maps.size()))%static_cast<int>(maps.size()))];
            draft.level.clear();
            break;
        }
        case Row::Score: draft.scoreLimit=std::clamp(draft.scoreLimit+direction,1,50); break;
        case Row::Duration: draft.durationSeconds=std::clamp(draft.durationSeconds+direction*30,30,1800); break;
        case Row::MoveDeadzone: draft.movementDeadzone=std::clamp(std::round(draft.movementDeadzone*100+direction)/100,0.0F,0.5F); break;
        case Row::AimDeadzone: draft.aimDeadzone=std::clamp(std::round(draft.aimDeadzone*100+direction)/100,0.0F,0.5F); break;
        case Row::Animations: draft.animations=!draft.animations; break;
        case Row::Scale: draft.pixelScale=std::clamp(draft.pixelScale+direction,1,4); break;
        case Row::Opponent: draft.opponent=draft.opponent==snowstorm::Opponent::Human ? snowstorm::Opponent::Computer : snowstorm::Opponent::Human; break;
        case Row::Fire: draft.keyboardAutoFire=!draft.keyboardAutoFire; break;
        case Row::Slides: draft.slideBalance=draft.slideBalance==snowstorm::SlideBalance::Classic ? snowstorm::SlideBalance::Tactical : snowstorm::SlideBalance::Classic; break;
        case Row::Difficulty: draft.difficulty=static_cast<snowstorm::ComputerDifficulty>((static_cast<int>(draft.difficulty)+direction+3)%3); break;
        case Row::Weather: draft.weather=static_cast<snowstorm::WeatherMode>((static_cast<int>(draft.weather)+direction+5)%5); break;
        case Row::Count: break;
        }
        setupStatus="CHANGES START A NEW MATCH";
    };
    const auto act=[&](Action action) {
        switch (action)
        {
        case Action::Start:
        case Action::Restart: rematch(); break;
        case Action::Pause: show(Screen::Paused); break;
        case Action::Resume: show(Screen::Playing); break;
        case Action::Settings: openSettings(); break;
        case Action::Accessibility:
            accessReturn=menu.screen==Screen::Playing ? Screen::Paused : menu.screen;
            accessReturnSelection=menu.selected;
            accessDraft=menu.screen==Screen::Settings ? draft : settings;
            accessStatus="CHANGES APPLY WHEN SAVED";
            show(Screen::Accessibility);
            break;
        case Action::PlayerStyle:
            styleReturn=menu.screen==Screen::Playing ? Screen::Paused : menu.screen;
            styleReturnSelection=menu.selected;
            styleDraft=settings;
            styleStatus="CHANGES APPLY WHEN SAVED";
            show(Screen::PlayerStyle);
            break;
        case Action::KeyboardBindings:
            show(Screen::KeyBindings);
            bindingStatus="CONFLICTING KEYS SWAP AUTOMATICALLY";
            break;
        case Action::ControllerBindings:
            show(Screen::PadBindings);
            bindingStatus="CAPTURE FROM EITHER CONNECTED PAD";
            break;
        case Action::CaptureBinding:
            capturingBinding=true;
            bindingStatus=menu.screen==Screen::KeyBindings ? "PRESS A KEY / ESC CANCELS" : "PRESS A PAD BUTTON OR TRIGGER / START CANCELS";
            resetControls();
            break;
        case Action::ResetBindings:
            if (menu.screen==Screen::KeyBindings) accessDraft.keyboardBindings=snowstorm::defaultKeyboardBindings;
            else accessDraft.padBindings=snowstorm::defaultPadBindings;
            bindingStatus="DEFAULT BINDINGS RESTORED / SAVE IN ACCESSIBILITY";
            break;
        case Action::Controls:
            controlsReturn=menu.screen==Screen::Playing ? Screen::Paused : menu.screen;
            controlsReturnSelection=menu.selected;
            show(Screen::Controls);
            menu.controlsPages=snowstorm::SceneRenderer::controlsPages(settings);
            break;
        case Action::Title: show(Screen::Title); break;
        case Action::Quit: window.close(); break;
        case Action::SwapControllers:
            controllers.swapPlayers();
            resetControls();
            break;
        case Action::Opponent:
            settings.opponent=settings.opponent==snowstorm::Opponent::Human ? snowstorm::Opponent::Computer : snowstorm::Opponent::Human;
            break;
        case Action::PreviousValue: changeSetting(-1); break;
        case Action::NextValue: changeSetting(1); break;
        case Action::Cancel:
            if (capturingBinding)
            { capturingBinding=false; bindingStatus="CAPTURE CANCELLED"; resetControls(); }
            else if (menu.screen==Screen::KeyBindings || menu.screen==Screen::PadBindings)
            { const bool pad=menu.screen==Screen::PadBindings; show(Screen::Accessibility); menu.selected=pad ? 5 : 4; }
            else if (menu.screen==Screen::Accessibility)
            { show(accessReturn); menu.selected=accessReturnSelection; }
            else if (menu.screen==Screen::PlayerStyle)
            { show(styleReturn); menu.selected=styleReturnSelection; }
            else if (menu.screen==Screen::Controls)
            { show(controlsReturn); menu.selected=controlsReturnSelection; }
            else if (menu.screen==Screen::Settings)
            { show(settingsReturn); menu.selected=settingsReturnSelection; }
            break;
        case Action::Apply:
            if (menu.screen==Screen::PlayerStyle)
            {
                try
                {
                    auto next=snowstorm::playerStyleSettings(settings,styleDraft);
                    snowstorm::saveSettings(settingsPath,next);
                    settings=std::move(next);
                    draft.outfits=settings.outfits;
                    show(styleReturn);
                    menu.selected=styleReturnSelection;
                }
                catch (const std::exception& e)
                {
                    std::cerr << "Cannot save player style: " << e.what() << '\n';
                    styleStatus="CANNOT SAVE / CHECK SETTINGS PATH";
                }
                break;
            }
            if (menu.screen==Screen::Accessibility)
            {
                try
                {
                    auto next=snowstorm::accessibilitySettings(settings,accessDraft);
                    snowstorm::saveSettings(settingsPath,next);
                    settings=std::move(next);
                    draft=snowstorm::accessibilitySettings(draft,settings);
                    controllers.setBindings(settings.padBindings);
                    if (audio) audio->setVolumes(settings.musicVolume,settings.effectsVolume);
                    show(accessReturn);
                    menu.selected=accessReturnSelection;
                }
                catch (const std::exception& e)
                {
                    std::cerr << "Cannot save accessibility: " << e.what() << '\n';
                    accessStatus="CANNOT SAVE / CHECK SETTINGS PATH";
                }
                break;
            }
            try
            {
                auto arena=loadSelected(draft);
                snowstorm::World next(draft.matchRules(),arena);
                snowstorm::saveSettings(settingsPath,draft);
                selectedArena=std::move(arena);
                settings=draft;
                world=std::move(next);
                computer=snowstorm::ComputerPlayer(settings.difficulty);
                controllers.setDeadzones(settings.movementDeadzone,settings.aimDeadzone);
                controllers.setBindings(settings.padBindings);
                if (audio) audio->setVolumes(settings.musicVolume,settings.effectsVolume);
                feedback.reset(world);
                matchIntro.reset();
                victorySeconds=0;
                windowedSize={snowstorm::SceneRenderer::pixelWidth*static_cast<unsigned>(settings.pixelScale),
                              snowstorm::SceneRenderer::pixelHeight*static_cast<unsigned>(settings.pixelScale)};
                if (!fullscreen) window.setSize(windowedSize);
                show(Screen::Playing);
            }
            catch (const std::exception& e)
            {
                std::cerr << "Cannot apply settings: " << e.what() << '\n';
                setupStatus="CANNOT APPLY / CHECK MAP AND SETTINGS PATH";
            }
            break;
        case Action::None: break;
        }
    };
    while (window.isOpen())
    {
        while (const auto event=window.pollEvent())
        {
            if (event->is<sf::Event::Closed>()) window.close();
            if (event->is<sf::Event::FocusLost>())
            {
                if (menu.screen==Screen::Playing) show(Screen::Paused);
                else resetControls();
            }
            if (const auto* key=event->getIf<sf::Event::KeyPressed>())
            {
                if (!window.hasFocus()) continue;
                if (capturingBinding)
                {
                    if (key->code==Key::Escape) act(Action::Cancel);
                    else if (menu.screen==Screen::KeyBindings)
                    {
                        if (const auto value=snowstorm::keyboardKey(key->code))
                        {
                            const bool swapped=snowstorm::rebindKey(accessDraft.keyboardBindings,
                                static_cast<std::size_t>(menu.selected/8),static_cast<std::size_t>(menu.selected%8),*value);
                            capturingBinding=false;
                            bindingStatus=swapped ? "BOUND / CONFLICTING KEY SWAPPED" : "BOUND / SAVE IN ACCESSIBILITY";
                            resetControls();
                        }
                        else bindingStatus="RESERVED OR UNSUPPORTED KEY / TRY ANOTHER OR ESC";
                    }
                    continue;
                }
                if (key->code==Key::F11)
                {
                    auto mode=sf::VideoMode::getDesktopMode();
                    if (!fullscreen)
                    {
                        if (!mode.isValid())
                        {
                            const auto& modes=sf::VideoMode::getFullscreenModes();
                            if (modes.empty())
                            { std::cerr << "No fullscreen video mode available\n"; continue; }
                            mode=modes.front();
                        }
                        windowedSize=window.getSize();
                        windowedPosition=window.getPosition();
                    }
                    fullscreen=!fullscreen;
                    window.create(fullscreen ? mode : sf::VideoMode(windowedSize),"Snowstorm PvP",sf::Style::Default,
                                  fullscreen ? sf::State::Fullscreen : sf::State::Windowed);
                    window.setFramerateLimit(60);
                    window.setKeyRepeatEnabled(false);
                    window.setMouseCursorVisible(!fullscreen);
                    if (!fullscreen) window.setPosition(windowedPosition);
                    if (menu.screen==Screen::Playing) show(Screen::Paused);
                    else resetControls();
                    break;
                }
                if (key->code==Key::M) { if (audio) audio->toggleMute(); continue; }
                if (menu.screen==Screen::Title)
                {
                    const bool watching=attract.current()!=nullptr;
                    attract.cancel();
                    if (watching)
                    {
                        if (key->code==Key::Enter) rematch();
                        continue;
                    }
                    if (key->code==Key::F6)
                    {
                        attract.start(selectedArena);
                        continue;
                    }
                }
                if (key->code==Key::F3)
                {
                    if (menu.screen==Screen::ControllerTest) show(diagnosticsReturn);
                    else
                    {
                        diagnosticsReturn=menu.screen==Screen::Playing ? Screen::Paused : menu.screen;
                        show(Screen::ControllerTest);
                        controllers.resetPressCounts();
                    }
                    continue;
                }
                if (menu.screen==Screen::ControllerTest)
                {
                    if (key->code==Key::C) controllers.resetPressCounts();
                    if (key->code==Key::Tab) { controllers.swapPlayers(); resetControls(); }
                    if (key->code==Key::Escape) show(diagnosticsReturn);
                    continue;
                }
                if (key->code==Key::F5)
                {
                    if (menu.screen==Screen::PlayerStyle) act(Action::Cancel);
                    else if (menu.screen==Screen::Title || menu.screen==Screen::Playing ||
                             menu.screen==Screen::Paused || menu.screen==Screen::Results)
                        act(Action::PlayerStyle);
                    continue;
                }
                if (menu.screen==Screen::PlayerStyle && (key->code==Key::F1 || key->code==Key::F2 || key->code==Key::F4))
                    continue;
                if (key->code==Key::F4)
                {
                    if (menu.screen==Screen::Accessibility) act(Action::Cancel);
                    else if (menu.screen==Screen::KeyBindings || menu.screen==Screen::PadBindings) act(Action::Cancel);
                    else
                    {
                        if (menu.screen==Screen::Controls) act(Action::Cancel);
                        if (menu.screen!=Screen::Accessibility) act(Action::Accessibility);
                    }
                    continue;
                }
                const bool accessibilityScreen=menu.screen==Screen::Accessibility || menu.screen==Screen::KeyBindings || menu.screen==Screen::PadBindings;
                if (accessibilityScreen && (key->code==Key::F1 || key->code==Key::F2)) continue;
                if (key->code==Key::F2)
                {
                    if (menu.screen==Screen::Settings) act(Action::Cancel);
                    else
                    {
                        if (menu.screen==Screen::Controls) act(Action::Cancel);
                        if (menu.screen!=Screen::Settings) openSettings();
                    }
                    continue;
                }
                if (key->code==Key::F1)
                { act(menu.screen==Screen::Controls ? Action::Cancel : Action::Controls); continue; }
                if (key->code==Key::Tab)
                {
                    controllers.swapPlayers();
                    if (menu.screen==Screen::Playing) show(Screen::Paused);
                    else resetControls();
                    continue;
                }
                const bool inMatch=menu.screen==Screen::Playing || menu.screen==Screen::Paused || menu.screen==Screen::Results;
                if (inMatch && key->code==Key::R) { rematch(); continue; }
                if ((menu.screen==Screen::Paused || menu.screen==Screen::Results) && key->code==Key::Q)
                { act(Action::Title); continue; }
                snowstorm::MenuCommand command;
                command.horizontal=key->code==Key::Right ? 1 : key->code==Key::Left ? -1 : 0;
                command.vertical=key->code==Key::Down ? 1 : key->code==Key::Up ? -1 : 0;
                command.confirm=key->code==Key::Enter;
                command.back=key->code==Key::Escape;
                act(menu.input(command,draft.mode));
                if (menu.screen==Screen::Playing && !waitForRelease)
                {
                    for (std::size_t slot=0;slot<2;++slot)
                    {
                        const auto& binds=settings.keyboardBindings[slot];
                        if (key->code==snowstorm::sfKey(binds[4])) pendingThrows[slot]=true;
                        if (key->code==snowstorm::sfKey(binds[5])) pendingBuilds[slot]=true;
                        if (key->code==snowstorm::sfKey(binds[6])) pendingSlides[slot]=true;
                    }
                }
            }
        }
        if (!window.isOpen()) break;
        const auto pads=controllers.poll();
        if (pads.disconnected)
        {
            if (menu.screen==Screen::Playing) show(Screen::Paused);
            else resetControls();
        }
        if (window.hasFocus() && !pads.disconnected && menu.screen!=Screen::ControllerTest)
        {
            snowstorm::MenuCommand command;
            for (std::size_t i=0;i<2;++i)
            {
                if (menu.screen==Screen::Playing && i==1 && settings.opponent==snowstorm::Opponent::Computer) continue;
                const auto& pad=pads.players[i];
                if (!command.horizontal) command.horizontal=pad.menuHorizontal;
                if (!command.vertical) command.vertical=pad.menuVertical;
                command.confirm=command.confirm || pad.confirmPressed;
                command.back=command.back || pad.backPressed;
                command.start=command.start || pad.pausePressed;
            }
            if (menu.screen==Screen::Title && (command.horizontal || command.vertical ||
                command.confirm || command.start || command.back || pads.players[0].anyHeld || pads.players[1].anyHeld))
            {
                const bool watching=attract.current()!=nullptr;
                attract.cancel();
                if (watching)
                {
                    if (command.confirm || command.start) rematch();
                    else resetControls();
                    command={};
                }
            }
            if (capturingBinding)
            {
                if (command.start) act(Action::Cancel);
                else if (menu.screen==Screen::PadBindings)
                {
                    snowstorm::PadMask pressed=0;
                    for (const auto& pad:pads.players) pressed=static_cast<snowstorm::PadMask>(pressed|pad.controlsPressed);
                    for (std::size_t control=0;control<snowstorm::padControlNames.size();++control)
                        if (pressed & snowstorm::padBit(static_cast<snowstorm::PadControl>(control)))
                        {
                            const bool swapped=snowstorm::rebindPad(accessDraft.padBindings,
                                static_cast<std::size_t>(menu.selected/3),static_cast<std::size_t>(menu.selected%3),
                                static_cast<snowstorm::PadControl>(control));
                            capturingBinding=false;
                            bindingStatus=swapped ? "BOUND / CONFLICTING ACTION SWAPPED" : "BOUND / SAVE IN ACCESSIBILITY";
                            resetControls();
                            break;
                        }
                }
                else if (command.back) act(Action::Cancel);
            }
            else
            {
                // A/B are combat actions while playing, never menu confirmation/back.
                if (menu.screen==Screen::Playing) command.confirm=command.back=false;
                act(menu.input(command,draft.mode));
            }
        }
        if (!window.isOpen()) break;
        const double elapsed=clock.restart().asSeconds();
        if (menu.screen==Screen::Results && window.hasFocus() && settings.animations)
            victorySeconds=std::fmod(victorySeconds+std::min(elapsed,0.25),24.0);
        if (menu.screen==Screen::Title && window.hasFocus())
        {
            attract.advance(elapsed,selectedArena,settings.animations);
            if (!attract.current() && settings.animations) titleEffects.update(elapsed);
        }
        std::array<snowstorm::Vector2,2> input{}, aim{};
        std::array<bool,2> twinStick{}, aimLocked{}, keyboardThrowHeld{};
        if (window.hasFocus())
        {
            for (std::size_t i=0;i<2;++i)
            {
                const auto keyboard=snowstorm::sampleKeyboard(settings.keyboardBindings[i],snowstorm::keyHeld);
                input[i]=keyboard.movement;
                keyboardThrowHeld[i]=keyboard.throwHeld;
                const auto& pad=pads.players[i];
                const bool keyboardMoving=input[i].x!=0 || input[i].y!=0;
                aimLocked[i]=keyboard.aimLocked;
                if (!keyboardMoving) input[i]=snowstorm::camera::worldInput(pad.movement);
                aim[i]=aimLocked[i] ? snowstorm::Vector2{} : snowstorm::camera::worldInput(pad.aim);
                twinStick[i]=aimLocked[i] || (pad.connected && !keyboardMoving);
                if (menu.screen==Screen::Playing && !waitForRelease)
                {
                    pendingThrows[i]=pendingThrows[i] || pad.throwPressed;
                    pendingBuilds[i]=pendingBuilds[i] || pad.buildPressed;
                    pendingSlides[i]=pendingSlides[i] || pad.slidePressed;
                }
            }
        }
        if (waitForRelease)
        {
            const bool keyboardHeld=snowstorm::sampleKeyboard(settings.keyboardBindings[0],snowstorm::keyHeld).anyHeld ||
                (settings.opponent==snowstorm::Opponent::Human && snowstorm::sampleKeyboard(settings.keyboardBindings[1],snowstorm::keyHeld).anyHeld);
            const bool padHeld=pads.players[0].anyHeld ||
                (settings.opponent==snowstorm::Opponent::Human && pads.players[1].anyHeld);
            if (!keyboardHeld && !padHeld) waitForRelease=false;
            input={}; aim={}; pendingThrows={}; pendingBuilds={}; pendingSlides={};
        }
        if (matchIntro.active())
        {
            pendingThrows={}; pendingBuilds={}; pendingSlides={};
            if (matchIntro.advance(elapsed,menu.screen==Screen::Playing &&
                                   window.hasFocus() && !waitForRelease))
                resetControls();
        }
        if (menu.screen==Screen::Playing && !waitForRelease && !matchIntro.active())
        {
            accumulator=std::min(accumulator+elapsed,5.0*snowstorm::tickSeconds);
            while (accumulator>=snowstorm::tickSeconds)
            {
                for (std::size_t i=0;i<2;++i)
                {
                    if (i==1 && settings.opponent==snowstorm::Opponent::Computer) continue;
                    const bool held=(settings.keyboardAutoFire && keyboardThrowHeld[i]) || aim[i].x!=0 || aim[i].y!=0;
                    if (snowstorm::heldThrowRequested(held,world.tick()+1,world.players()[i].throwReady)) pendingThrows[i]=true;
                }
                if (settings.opponent==snowstorm::Opponent::Computer)
                {
                    const auto command=computer.update(world,1);
                    input[1]=command.movement; aim[1]=command.aim; twinStick[1]=true;
                    pendingThrows[1]=command.throwPressed;
                    pendingBuilds[1]=command.buildPressed;
                    pendingSlides[1]=command.slidePressed;
                }
                world.step(input,pendingThrows,pendingBuilds,aim,twinStick,pendingSlides);
                feedback.observe(world);
                pendingThrows={}; pendingBuilds={}; pendingSlides={};
                accumulator-=snowstorm::tickSeconds;
                if (world.result()!=snowstorm::MatchResult::Playing)
                {
                    victorySeconds=0;
                    show(Screen::Results);
                    if (audio) audio->play(feedback.events());
                    break;
                }
                if (audio) audio->play(feedback.events());
            }
        }
        const bool titleMusic=snowstorm::titleMusicContext(menu.screen,settingsReturn,controlsReturn,accessReturn,
                                                           diagnosticsReturn,styleReturn);
        if (audio) audio->updateMusic(titleMusic ? snowstorm::MusicTrack::Title : snowstorm::MusicTrack::Gameplay,
            !window.hasFocus() || (menu.screen!=Screen::Title && menu.screen!=Screen::Playing && menu.screen!=Screen::Results));
        window.setTitle(menu.screen==Screen::Title ? "Snowstorm PvP | Local snowball showdown" :
                        menu.screen==Screen::Paused ? "Snowstorm PvP | PAUSED" : "Snowstorm PvP");
        if (window.getSize().x==0 || window.getSize().y==0) continue;
        const auto drawMatchFrame=[&](bool paused, bool backgroundOnly=false) {
            auto labels=controllers.labels();
            if (settings.opponent==snowstorm::Opponent::Computer) labels[1]="CPU";
            snowstorm::PlayOverlay overlay;
            overlay.selected=menu.selected;
            overlay.introCount=matchIntro.count();
            overlay.victoryTick=static_cast<snowstorm::Tick>(victorySeconds*30);
            overlay.backgroundOnly=backgroundOnly;
            overlay.waitingForRelease=waitForRelease && menu.screen==Screen::Playing;
            overlay.keyboardAutoFire=settings.keyboardAutoFire;
            overlay.aimLocked=aimLocked;
            overlay.notices=feedback.notices();
            overlay.uiScale=settings.uiScale;
            overlay.keyboardBindings=settings.keyboardBindings;
            overlay.padBindings=settings.padBindings;
            overlay.outfits=settings.outfits;
            renderer.draw(pixelFrame,world,paused,labels,
                          settings.animations ? feedback.values() : std::array<snowstorm::PlayerFeedback,2>{},
                          feedback.bursts(),settings.animations,!audio || audio->muted(),
                          feedback.puddles(),overlay,feedback.weather());
        };
        const bool menuWindow=menu.screen==Screen::Accessibility || menu.screen==Screen::KeyBindings ||
            menu.screen==Screen::PadBindings || menu.screen==Screen::Settings || menu.screen==Screen::PlayerStyle ||
            menu.screen==Screen::Controls || menu.screen==Screen::ControllerTest;
        if (menuWindow)
        {
            if (titleMusic)
            {
                titleEffects.drawBackdrop(pixelFrame,settings.animations);
                if (settings.animations) titleEffects.drawSnow(pixelFrame);
            }
            else drawMatchFrame(false,true);
        }
        if (menu.screen==Screen::Accessibility)
            renderer.drawAccessibility(pixelFrame,accessDraft,menu.selected,accessStatus,true);
        else if (menu.screen==Screen::KeyBindings || menu.screen==Screen::PadBindings)
            renderer.drawBindings(pixelFrame,accessDraft,menu.screen==Screen::PadBindings,
                                  menu.selected,capturingBinding,bindingStatus,true);
        else if (menu.screen==Screen::PlayerStyle)
            renderer.drawPlayerStyle(pixelFrame,styleDraft,menu.selected,styleStatus,true);
        else if (menu.screen==Screen::Settings)
            renderer.drawSettings(pixelFrame,draft,menu.selected,setupStatus,true);
        else if (menu.screen==Screen::Controls)
            renderer.drawControls(pixelFrame,settings,menu.controlsPage,true);
        else if (menu.screen==Screen::ControllerTest)
            renderer.drawControllerTest(pixelFrame,pads,controllers.labels(),controllers.names(),true);
        else if (const auto* exhibition=attract.current())
        {
            snowstorm::PlayOverlay overlay;
            overlay.backgroundOnly=true;
            overlay.exhibition=true;
            overlay.uiScale=settings.uiScale;
            overlay.outfits=settings.outfits;
            const auto& cues=exhibition->feedback;
            renderer.draw(pixelFrame,exhibition->world,false,{"",""},
                          settings.animations ? cues.values() : std::array<snowstorm::PlayerFeedback,2>{},
                          cues.bursts(),settings.animations,!audio || audio->muted(),
                          cues.puddles(),overlay,cues.weather());
        }
        else if (menu.screen==Screen::Title)
            renderer.drawTitle(pixelFrame,titleEffects,!audio || audio->muted(),settings.opponent,
                               menu.selected,controllers.labels(),settings.uiScale,
                               settings.difficulty,settings.animations,settings.outfits,settings.mode);
        else drawMatchFrame(menu.screen==Screen::Paused);
        pixelFrame.display();
        present(window,pixelFrame.getTexture());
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
