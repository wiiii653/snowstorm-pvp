#include "LocalProgress.hpp"
#include "TrophyRoom.hpp"
#include "SceneRenderer.hpp"
#include "ArenaBrowser.hpp"
#include "InstantReplay.hpp"
#include "Rumble.hpp"
#include "ReplayView.hpp"
#include "TrainingPanel.hpp"
#include "TitleEffects.hpp"
#include "PostProcess.hpp"
#include "MatchPoint.hpp"
#include "Exhibition.hpp"
#include "ArcadeAudio.hpp"
#include "Controllers.hpp"
#include "InputProjection.hpp"
#include "Keyboard.hpp"
#include "snowstorm/data/Files.hpp"
#include "snowstorm/data/MatchLog.hpp"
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
    bool matchLog = false;
    bool fullscreen = false;
    for (int i = 1; i < argc; ++i)
    {
        const std::string_view argument(argv[i]);
        if (argument == "--help")
        {
            std::cout << "Usage: snowstorm_client [--assets DIR] [--screenshot FILE] [--list-controllers]\n"
                         "       [--controller-mappings FILE] [--controller-test] [--no-audio] [--demo] [--fullscreen] [--match-log]\n"
                         "       [--data DIR] [--map FILE] [--level ID] [--settings FILE]\n"
                         "       [--validate-map FILE] [--export-map FILE] [--save-settings]\n"
                         "P1 WASD / F throw (hold to repeat) / G build / LShift slide / LCtrl aim lock;\n"
                         "P2 arrows / K throw (hold to repeat) / L build / RShift slide / RCtrl aim lock.\n"
                         "Escape pause; R rematch; M mute sound; F11 fullscreen.\n"
                         "Pads: LS walk / RS aim and shoot / R2 or RT build / R1 or RB alternate throw / L2 or LT slide / Start pause / A rematch.\n"
                         "F1 how to play. F2 selects Free for All, King of the Hill, Last Snowman Standing or Capture the Flag. 2-4 players (CTF: 2 or 4), presents and weather.\n"
                         "F5 or Players on the title or in F2 saves local names, outfit colors and hats.\n"
                         "F4 accessibility: keyboard/pad bindings, independent music/effects volume, large UI, display style, screen shake, rumble, auto replay.\n"
                         "F6 or --demo starts a live CPU exhibition on the title. Enter/A plays. Esc returns.\n"
                         "F3 tests pads. Tab swaps pad slots. Default: first to 10 points or 5 minutes.\n";
            std::cout << "Title: Left/Right or pad left stick/D-pad chooses Human/Computer opponent;\n"
                         "Up/Down or pad D-pad/left stick selects; Enter/A confirms; Escape/B goes back.\n"
                         "Pad Start plays/resumes/rematches. Paused/results: Q returns to title.\n";
            return 0;
        }
        if (argument == "--fullscreen") { fullscreen=true; continue; }
        if (argument == "--match-log") { matchLog=true; continue; }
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
    snowstorm::LocalProgress progress(settingsPath);
    snowstorm::enforceUnlocks(settings,progress.careers);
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
    snowstorm::SceneRenderer renderer(resources);
    snowstorm::TitleEffects titleEffects;
    sf::RenderTexture pixelFrame({snowstorm::SceneRenderer::pixelWidth,
                                   snowstorm::SceneRenderer::pixelHeight});
    pixelFrame.setSmooth(false);
    snowstorm::PostProcess display(assetRoot);
    if (screenshot)
    {
        sf::RenderTexture frame({1280, 720});
        float warmth=0;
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
            overlay.players=settings.players;
            overlay.uiScale=settings.uiScale;
            overlay.keyboardAutoFire=settings.keyboardAutoFire;
            overlay.keyboardBindings=settings.keyboardBindings;
            overlay.padBindings=settings.padBindings;
            const snowstorm::World initialWorld(settings.matchRules(),selectedArena);
            if (snowstorm::matchPointMask(initialWorld))
                warmth=snowstorm::matchPointWarmth(initialWorld.tick(),settings.animations);
            snowstorm::WeatherFeedback initialWeather;
            initialWeather.reset(initialWorld);
            std::array<std::string,snowstorm::maxPlayers> labels{};
            for (std::size_t slot=0;slot<settings.playerCount;++slot)
                if (settings.type(slot)==snowstorm::Opponent::Computer) labels[slot]="CPU";
            renderer.draw(pixelFrame,initialWorld,false,labels,
                          {},{},settings.animations,noAudio,{},overlay,initialWeather);
        }
        pixelFrame.display();
        display.present(frame,pixelFrame.getTexture(),settings.displayStyle,warmth);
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
    std::array<snowstorm::ComputerPlayer,snowstorm::maxPlayers> computers{
        snowstorm::ComputerPlayer{},snowstorm::ComputerPlayer{},snowstorm::ComputerPlayer{},snowstorm::ComputerPlayer{}};
    snowstorm::Tutorial tutorial;
    std::optional<snowstorm::Settings> trainingRoster;
    const auto roster=[&]() -> const snowstorm::Settings& { return trainingRoster ? *trainingRoster : settings; };
    const auto resetComputers=[&] {
        for (std::size_t slot=0;slot<computers.size();++slot)
            computers[slot]=snowstorm::ComputerPlayer(roster().aiLevel(slot));
    };
    resetComputers();
    auto audio=noAudio ? nullptr : std::make_unique<snowstorm::ArcadeAudio>(assetRoot);
    if (audio) audio->setVolumes(settings.musicVolume,settings.effectsVolume);
    snowstorm::ReplayTape tape;
    std::optional<snowstorm::InstantReplay> replay;
    snowstorm::CombatFeedback feedback;
    feedback.reset(world);
    auto windowedPosition=window.getPosition();
    if (fullscreen)
        windowedPosition={std::max(0,(static_cast<int>(desktop.size.x)-static_cast<int>(windowedSize.x))/2),
                          std::max(0,(static_cast<int>(desktop.size.y)-static_cast<int>(windowedSize.y))/2)};
    using Screen = snowstorm::LocalScreen;
    using Cue = snowstorm::Cue;
    using Action = snowstorm::MenuAction;
    snowstorm::LocalMenu menu;
    bool padHints=false;
    const auto saveProgress=[&] {
        try
        {
            // Keep command-line map overrides and title-side opponent changes transient.
            auto saved=std::filesystem::exists(settingsPath) ?
                snowstorm::loadSettings(settingsPath) : snowstorm::Settings{};
            saved.tutorialStars=settings.tutorialStars;
            snowstorm::saveSettings(settingsPath,saved);
        }
        catch (const std::exception& e) { std::cerr<<"Cannot save tutorial progress: "<<e.what()<<'\n'; }
    };
    if (snowstorm::offerTutorial(std::filesystem::exists(settingsPath),demo,controllerTest))
        menu.show(Screen::Offer);
    if (controllerTest) menu.show(Screen::ControllerTest);
    Screen settingsReturn=Screen::Title, controlsReturn=Screen::Title, diagnosticsReturn=Screen::Paused;
    int settingsReturnSelection=0, controlsReturnSelection=0;
    std::size_t diagnosticsFirst=0;
    auto draft=settings;
    auto helpSettings=settings;
    auto playersDraft=settings;
    Screen playersReturn=Screen::Title;
    int playersReturnSelection=0;
    std::size_t profileSlot=0;
    Screen trophyReturn=Screen::Title;
    int trophySelection=0;
    std::optional<std::string> nameEntry;
    std::string profileStatus;
    double previewSeconds=0;
    auto accessDraft=settings;
    Screen accessReturn=Screen::Title;
    int accessReturnSelection=0;
    bool capturingBinding=false;
    std::string accessStatus="CHANGES APPLY WHEN SAVED";
    std::string bindingStatus="SELECT AN ACTION AND PRESS ENTER OR A";
    constexpr std::string_view teamNotice="CAPTURE THE FLAG NEEDS 2 OR 4 PLAYERS";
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
    if (demo && menu.screen==Screen::Title) attract.start(selectedArena,settings.matchRules());
    sf::Clock clock;
    double accumulator=0.0;
    snowstorm::MatchIntro matchIntro;
    snowstorm::ScreenTransition transition;
    bool showingTitle=false;
    double victorySeconds=0;
    bool waitForRelease=false;
    std::array<bool,snowstorm::maxPlayers> pendingThrows{}, pendingBuilds{}, pendingSlides{};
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
        if (next==Screen::Title)
        {
            trainingRoster.reset();
            menu.practice=menu.tutorial=false;
        }
        menu.show(next);
        resetControls();
    };
    const auto lesson=[&](int index) {
        if (index>=snowstorm::lessonCount) { show(Screen::Title); return; }
        menu.tutorial=true;
        trainingRoster=snowstorm::practiceRoster(settings,1,snowstorm::ComputerDifficulty::Easy);
        world=tutorial.start(static_cast<snowstorm::Lesson>(std::max(index,0)));
        if (audio) audio->beginMatch(world);
        resetComputers();
        feedback.reset(world);
        matchIntro={};
        show(Screen::Playing);
    };
    const auto rematch=[&] {
        if (menu.tutorial) { lesson(static_cast<int>(tutorial.lesson)); return; }
        world=menu.practice ? snowstorm::World(world.rules(),world.arena()) :
                              snowstorm::World(settings.matchRules(),selectedArena);
        resetComputers();
        feedback.reset(world);
        matchIntro.reset();
        if (audio) audio->beginMatch(world);
        transition.start(Screen::Playing);
        victorySeconds=0;
        show(Screen::Playing);
    };
    snowstorm::ArenaList previews;
    const auto openSettings=[&] {
        previews=snowstorm::previewArenas(dataRoot/"maps",maps,settings);
        settingsReturn=menu.screen==Screen::Playing ? Screen::Paused : menu.screen;
        settingsReturnSelection=menu.selected;
        draft=settings;
        setupStatus="CHANGES START A NEW MATCH";
        show(Screen::Settings);
    };
    const auto missingController=[&](const snowstorm::Settings& value) {
        const auto labels=controllers.labels();
        for (std::size_t slot=0;slot<value.playerCount;++slot)
            if (value.type(slot)==snowstorm::Opponent::Human && !value.keyboard(slot) && labels[slot].empty())
                return "P"+std::to_string(slot+1)+" NEEDS A PAD / PRESS START ON IT";
        return std::string{};
    };
    const auto cycleSlot=[](snowstorm::Settings& value, std::size_t slot, int direction) {
        const int first=slot<2 ? 0 : 1;
        const int current=value.type(slot)==snowstorm::Opponent::Computer ?
            2+static_cast<int>(value.aiLevel(slot)) : value.keyboard(slot) ? 0 : 1;
        const int next=first+(current-first+direction+5-first)%(5-first);
        auto& type=slot==1 ? value.opponent : value.slotTypes[slot];
        auto& level=slot==1 ? value.difficulty : value.slotDifficulties[slot];
        type=next>=2 ? snowstorm::Opponent::Computer : snowstorm::Opponent::Human;
        if (next>=2) level=static_cast<snowstorm::ComputerDifficulty>(next-2);
        else value.controllerOnly[slot]=next==1;
        snowstorm::normalizeProfiles(value.players,value.opponent);
    };
    const auto changeSetting=[&](int direction) {
        if (menu.screen==Screen::Trophy || (menu.screen==Screen::Accessibility && menu.selected==snowstorm::LocalMenu::accessibilityRows-1))
        {
            progress.slot=(progress.slot+snowstorm::maxPlayers+direction)%snowstorm::maxPlayers;
            return;
        }
        if (menu.screen==Screen::Players)
        {
            auto& profile=playersDraft.players[profileSlot];
            const auto cycle=[direction](std::size_t index,std::size_t count) {
                return (index+count+direction)%count;
            };
            switch (menu.selected)
            {
            case 0: profileSlot=cycle(profileSlot,playersDraft.players.size()); break;
            case 1:
            {
                const std::array<std::string_view,6> names{
                    profileSlot==1 && playersDraft.opponent==snowstorm::Opponent::Computer ? "CPU" : snowstorm::defaultPlayerProfiles[profileSlot].name,
                    "FROST","HOLLY","COMET","PIP","NOVA"};
                const auto found=std::find(names.begin(),names.end(),profile.name);
                profile.name=found==names.end() ? names[0] : names[cycle(found-names.begin(),names.size())];
                break;
            }
            case 2: case 3: case 5: case 6:
                snowstorm::cycleReward(playersDraft,progress.careers[profileSlot],profileSlot,menu.selected,direction);
                break;
            }
            return;
        }
        if (menu.screen==Screen::Accessibility)
        {
            if (menu.selected==0) accessDraft.musicVolume=std::clamp(accessDraft.musicVolume+direction*5,0,100);
            if (menu.selected==1) accessDraft.effectsVolume=std::clamp(accessDraft.effectsVolume+direction*5,0,100);
            if (menu.selected==2) accessDraft.uiScale=3-accessDraft.uiScale;
            if (menu.selected==3) accessDraft.keyboardAutoFire=!accessDraft.keyboardAutoFire;
            if (menu.selected==6) accessDraft.matchLog=!accessDraft.matchLog;
            if (menu.selected==7)
            {
                constexpr int count=static_cast<int>(snowstorm::displayStyleIds.size());
                accessDraft.displayStyle=static_cast<snowstorm::DisplayStyle>(
                    (static_cast<int>(accessDraft.displayStyle)+count+direction)%count);
            }
            if (menu.selected==8) accessDraft.screenShake=!accessDraft.screenShake;
            if (menu.selected==9) accessDraft.rumble=static_cast<snowstorm::Rumble>(
                (static_cast<int>(accessDraft.rumble)+direction+3)%3);
            if (menu.selected==10) accessDraft.autoReplay=!accessDraft.autoReplay;
            return;
        }
        using Row = snowstorm::SetupRow;
        const bool practice=menu.screen==Screen::Practice;
        constexpr std::array practiceRows{Row::PlayerCount,Row::P2,Row::Arena,Row::Mode};
        if (practice && menu.selected==1)
        {
            draft.difficulty=static_cast<snowstorm::ComputerDifficulty>((static_cast<int>(draft.difficulty)+direction+3)%3);
            return;
        }
        switch (practice ? practiceRows[menu.selected] : snowstorm::setupRow(menu.selected,draft.mode))
        {
        case Row::Preset:
            snowstorm::applyMatchPreset(draft,
                snowstorm::matchPreset(draft)==snowstorm::MatchPreset::Quick ?
                snowstorm::MatchPreset::Standard : snowstorm::MatchPreset::Quick);
            break;
        case Row::Arena:
        {
            const auto found=std::find(maps.begin(),maps.end(),draft.map);
            const auto index=found==maps.end() ? 0 : static_cast<int>(found-maps.begin());
            draft.map=maps[static_cast<std::size_t>((index+direction+static_cast<int>(maps.size()))%static_cast<int>(maps.size()))];
            draft.level.clear();
            break;
        }
        case Row::Score:
            snowstorm::applyMatchPreset(draft,snowstorm::MatchPreset::Custom);
            draft.scoreLimit=std::clamp(draft.scoreLimit+direction,1,snowstorm::maxScoreLimit(draft.mode)); break;
        case Row::Duration:
            snowstorm::applyMatchPreset(draft,snowstorm::MatchPreset::Custom);
            draft.durationSeconds=std::clamp(draft.durationSeconds+direction*30,30,1800); break;
        case Row::PlayerCount:
            snowstorm::cyclePlayerCount(draft,direction);
            break;
        case Row::P1: case Row::P2: case Row::P3: case Row::P4:
        {
            const auto slot=static_cast<std::size_t>(static_cast<int>(snowstorm::setupRow(menu.selected,draft.mode))-static_cast<int>(Row::P1));
            if (slot<draft.playerCount) cycleSlot(draft,slot,direction);
            break;
        }
        case Row::Mode:
        {
            const auto previousCount=draft.playerCount;
            snowstorm::changeMatchMode(draft,static_cast<snowstorm::MatchMode>((static_cast<int>(draft.mode)+direction+4)%4));
            if (!practice && draft.playerCount!=previousCount)
            {
                setupStatus=teamNotice;
                return;
            }
            break;
        }
        case Row::Drops: draft.presentDrops=!draft.presentDrops.value_or(draft.mode==snowstorm::MatchMode::KingOfTheHill); break;
        case Row::Weather: draft.weather=static_cast<snowstorm::WeatherMode>((static_cast<int>(draft.weather)+direction+5)%5); break;
        case Row::Slides: draft.slideBalance=draft.slideBalance==snowstorm::SlideBalance::Classic ? snowstorm::SlideBalance::Tactical : snowstorm::SlideBalance::Classic; break;
        case Row::Fire: draft.keyboardAutoFire=!draft.keyboardAutoFire; break;
        case Row::MoveDeadzone: draft.movementDeadzone=std::clamp(std::round(draft.movementDeadzone*100+direction)/100,0.0F,0.5F); break;
        case Row::AimDeadzone: draft.aimDeadzone=std::clamp(std::round(draft.aimDeadzone*100+direction)/100,0.0F,0.5F); break;
        case Row::Animations: draft.animations=!draft.animations; break;
        case Row::Scale: draft.pixelScale=std::clamp(draft.pixelScale+direction,1,4); break;
        case Row::Players: case Row::Count: break;
        }
        setupStatus=practice ? "NO SCORE LIMIT / STARTS A NEW ROUND" : "CHANGES START A NEW MATCH";
    };
    const auto pulse=[&](std::size_t slot, snowstorm::Pulse cue) {
        if (roster().type(slot)!=snowstorm::Opponent::Human) return;
        const auto p=snowstorm::pattern(cue,settings.rumble);
        if (p.milliseconds) controllers.rumble(slot,p.low,p.high,p.milliseconds);
    };
    const auto results=[&] {
        show(Screen::Results);
        if (settings.animations) transition.start(Screen::Results);
        for (std::size_t i=0;i<world.players().size();++i)
            pulse(i,snowstorm::resultPulse(world.result(),i));
    };
    const auto beginReplay=[&](bool automatic) {
        resetControls();
        // Preserve the live finish cue even when the highlight is skipped.
        if (automatic && audio) audio->observe(world,!progress.unlocks.empty());
        replay.emplace(tape,settings.animations,automatic);
        if (audio) audio->beginMatch(replay->world(),automatic);
    };
    const auto act=[&](Action action) {
        const auto origin=menu.screen;
        switch (action)
        {
        case Action::Replay:
            if (tape.size()) beginReplay(false);
            break;
        case Action::Tutorial:
            if (menu.screen==Screen::Offer) saveProgress();
            lesson(0);
            break;
        case Action::PreviousLesson: lesson(static_cast<int>(tutorial.lesson)-1); break;
        case Action::SkipLesson: lesson(static_cast<int>(tutorial.lesson)+1); break;
        case Action::Practice:
            settingsReturn=menu.screen;
            settingsReturnSelection=menu.selected;
            draft=roster();
            setupStatus="NO SCORE LIMIT / STARTS A NEW ROUND";
            show(Screen::Practice);
            break;
        case Action::Start:
        case Action::Restart:
            if (trainingRoster) { rematch(); break; }
            if (const auto missing=missingController(settings); !missing.empty())
            { openSettings(); setupStatus=missing; }
            else rematch();
            break;
        case Action::Pause: show(Screen::Paused); break;
        case Action::Resume:
            if (trainingRoster) { show(Screen::Playing); break; }
            if (const auto missing=missingController(settings); !missing.empty())
            { openSettings(); setupStatus=missing; }
            else show(Screen::Playing);
            break;
        case Action::Settings: openSettings(); break;
        case Action::Trophy:
            trophyReturn=menu.screen;
            trophySelection=menu.selected;
            progress.slot=menu.screen==Screen::Players ? profileSlot : 0;
            show(Screen::Trophy);
            break;
        case Action::Reset: show(Screen::Reset); break;
        case Action::Erase:
            if (progress.erase())
            {
                for (auto* value:{&settings,&draft,&playersDraft,&accessDraft})
                    snowstorm::enforceUnlocks(*value,progress.careers);
                accessStatus="CAREER RESET / REWARDS LOCKED";
                try
                {
                    auto saved=std::filesystem::exists(settingsPath) ?
                        snowstorm::loadSettings(settingsPath) : snowstorm::Settings{};
                    snowstorm::enforceUnlocks(saved,progress.careers);
                    snowstorm::saveSettings(settingsPath,saved);
                }
                catch (...) { accessStatus="CAREER RESET / OUTFIT SAVE FAILED"; }
            }
            else accessStatus="RESET FAILED / CHECK STORAGE";
            show(Screen::Accessibility);
            menu.selected=snowstorm::LocalMenu::accessibilityRows-1;
            break;
        case Action::Players:
            playersReturn=menu.screen==Screen::Playing ? Screen::Paused : menu.screen;
            playersReturnSelection=menu.selected;
            playersDraft=menu.screen==Screen::Settings ? draft : settings;
            profileSlot=0;
            nameEntry.reset();
            previewSeconds=0;
            profileStatus=menu.screen==Screen::Settings ? "PROFILE SAVES KEEP MATCH PROGRESS" : "";
            show(Screen::Players);
            break;
        case Action::EditName:
            nameEntry=playersDraft.players[profileSlot].name;
            resetControls();
            break;
        case Action::Accessibility:
            accessReturn=menu.screen==Screen::Playing ? Screen::Paused : menu.screen;
            accessReturnSelection=menu.selected;
            accessDraft=menu.screen==Screen::Settings ? draft : settings;
            accessStatus="CHANGES APPLY WHEN SAVED";
            show(Screen::Accessibility);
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
            helpSettings=roster();
            if (trainingRoster)
            {
                // Training overrides the roster and rules, but F4 bindings still apply.
                helpSettings.mode=world.rules().mode;
                helpSettings.slideBalance=world.rules().slideBalance;
                helpSettings.uiScale=settings.uiScale;
                helpSettings.keyboardBindings=settings.keyboardBindings;
                helpSettings.padBindings=settings.padBindings;
                helpSettings.keyboardAutoFire=settings.keyboardAutoFire;
            }
            menu.controlsPages=snowstorm::SceneRenderer::controlsPages(helpSettings);
            break;
        case Action::Title: show(Screen::Title); break;
        case Action::Quit: window.close(); break;
        case Action::SwapControllers:
            controllers.swapPlayers();
            resetControls();
            break;
        case Action::Opponent:
            if (settings.playerCount!=2) break;
            settings.opponent=settings.opponent==snowstorm::Opponent::Human ? snowstorm::Opponent::Computer : snowstorm::Opponent::Human;
            snowstorm::normalizeProfiles(settings.players,settings.opponent);
            break;
        case Action::PreviousValue: changeSetting(-1); break;
        case Action::NextValue: changeSetting(1); break;
        case Action::Cancel:
            if (menu.screen==Screen::Reset) { show(Screen::Accessibility); menu.selected=snowstorm::LocalMenu::accessibilityRows-1; break; }
            if (menu.screen==Screen::Trophy) { show(trophyReturn); menu.selected=trophySelection; break; }
            if (menu.screen==Screen::Offer) { saveProgress(); show(Screen::Title); break; }
            if (menu.screen==Screen::Practice) { show(settingsReturn); menu.selected=settingsReturnSelection; break; }
            if (menu.screen==Screen::Players)
            { nameEntry.reset(); show(playersReturn); menu.selected=playersReturnSelection; }
            else if (capturingBinding)
            { capturingBinding=false; bindingStatus="CAPTURE CANCELLED"; resetControls(); }
            else if (menu.screen==Screen::KeyBindings || menu.screen==Screen::PadBindings)
            { const bool pad=menu.screen==Screen::PadBindings; show(Screen::Accessibility); menu.selected=pad ? 5 : 4; }
            else if (menu.screen==Screen::Accessibility)
            { show(accessReturn); menu.selected=accessReturnSelection; }
            else if (menu.screen==Screen::Controls)
            { show(controlsReturn); menu.selected=controlsReturnSelection; }
            else if (menu.screen==Screen::Settings)
            { show(settingsReturn); menu.selected=settingsReturnSelection; }
            break;
        case Action::Apply:
            if (menu.screen==Screen::Practice)
            {
                try
                {
                    auto next=snowstorm::practiceRoster(draft,draft.playerCount-1,draft.difficulty);
                    snowstorm::World round(snowstorm::practiceRules(next),loadSelected(next));
                    trainingRoster=std::move(next);
                    menu.practice=true;
                    world=std::move(round);
                    if (audio) audio->beginMatch(world);
                    resetComputers();
                    feedback.reset(world);
                    matchIntro.reset();
                    transition.start(Screen::Playing);
                    victorySeconds=0;
                    show(Screen::Playing);
                }
                catch (const std::exception& e) { setupStatus=e.what(); }
                break;
            }
            if (menu.screen==Screen::Players)
            {
                auto next=snowstorm::profileSettings(settings,playersDraft.players);
                try
                {
                    snowstorm::saveSettings(settingsPath,next);
                    settings.players=next.players;
                    draft.players=next.players;
                    snowstorm::normalizeProfiles(draft.players,draft.opponent);
                    setupStatus="PLAYERS SAVED";
                    show(playersReturn);
                    menu.selected=playersReturnSelection;
                }
                catch (const std::exception& e)
                {
                    std::cerr << "Cannot save players: " << e.what() << '\n';
                    profileStatus="CANNOT SAVE / CHECK SETTINGS PATH";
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
                    playersDraft.uiScale=settings.uiScale;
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
            if (const auto missing=missingController(draft); !missing.empty())
            { setupStatus=missing; break; }
            try
            {
                auto arena=loadSelected(draft);
                snowstorm::World next(draft.matchRules(),arena);
                snowstorm::saveSettings(settingsPath,draft);
                trainingRoster.reset();
                menu.practice=menu.tutorial=false;
                selectedArena=std::move(arena);
                settings=draft;
                world=std::move(next);
                resetComputers();
                controllers.setDeadzones(settings.movementDeadzone,settings.aimDeadzone);
                controllers.setBindings(settings.padBindings);
                if (audio) audio->setVolumes(settings.musicVolume,settings.effectsVolume);
                feedback.reset(world);
                matchIntro.reset();
                if (audio) audio->beginMatch(world);
                transition.start(Screen::Playing);
                victorySeconds=0;
                windowedSize={snowstorm::SceneRenderer::pixelWidth*static_cast<unsigned>(settings.pixelScale),
                              snowstorm::SceneRenderer::pixelHeight*static_cast<unsigned>(settings.pixelScale)};
                if (!fullscreen) window.setSize(windowedSize);
                show(Screen::Playing);
            }
            catch (const std::exception& e)
            {
                std::cerr << "Cannot apply settings: " << e.what() << '\n';
                setupStatus=e.what();
            }
            break;
        case Action::None: return;
        }
        if (!audio) return;
        if ((action==Action::Apply && menu.screen==origin) ||
            ((action==Action::Start || action==Action::Restart || action==Action::Resume) &&
             menu.screen!=Screen::Playing))
            audio->play({Cue::Error});
        else if (action==Action::PreviousValue || action==Action::NextValue || action==Action::Opponent)
            audio->play({Cue::Move});
        else if (action==Action::Cancel || action==Action::Title || action==Action::Pause)
            audio->play({Cue::Back});
        else audio->play({action==Action::Start ? Cue::Start : Cue::Confirm});
    };
    const auto replayInput=[&](snowstorm::MenuCommand command) {
        replay->input(command);
        if (replay->automatic() || !audio) return;
        if (command.horizontal<0 || command.confirm) audio->silence();
        if (command.horizontal<0 && !command.confirm) audio->beginMatch(replay->world());
    };
    const auto navigate=[&](snowstorm::MenuCommand command) {
        const auto selected=menu.selected;
        const auto page=menu.controlsPage;
        const auto action=menu.input(command,draft.mode);
        if (selected!=menu.selected && menu.screen==Screen::Settings && setupStatus==teamNotice)
            setupStatus="CHANGES START A NEW MATCH";
        if (audio && (selected!=menu.selected || page!=menu.controlsPage)) audio->play({Cue::Move});
        act(action);
    };
    const auto finishName=[&](bool accept) {
        if (accept)
        {
            playersDraft.players[profileSlot].name=*nameEntry;
            snowstorm::normalizeProfiles(playersDraft.players,playersDraft.opponent);
        }
        nameEntry.reset();
        resetControls();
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
            if (const auto* typed=event->getIf<sf::Event::TextEntered>(); typed && nameEntry && window.hasFocus())
            {
                const auto c=snowstorm::playerNameCharacter(typed->unicode);
                if (c && nameEntry->size()<snowstorm::playerNameLimit) *nameEntry+=c;
            }
            if (const auto* key=event->getIf<sf::Event::KeyPressed>())
            {
                if (!window.hasFocus()) continue;
                if (nameEntry)
                {
                    if (key->code==Key::Enter || key->code==Key::Escape) finishName(key->code==Key::Enter);
                    else if (key->code==Key::Backspace && !nameEntry->empty()) nameEntry->pop_back();
                    continue;
                }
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
                        else
                        {
                            bindingStatus="RESERVED OR UNSUPPORTED KEY / TRY ANOTHER OR ESC";
                            if (audio) audio->play({Cue::Error});
                        }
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
                if (replay)
                {
                    const int direction=key->code==Key::Left || key->code==Key::R ? -1 : key->code==Key::Right ? 1 : 0;
                    replayInput({direction,0,key->code==Key::Space,key->code==Key::Escape,key->code==Key::Enter});
                    continue;
                }
                padHints=false;
                if ((menu.screen==Screen::Offer || menu.screen==Screen::Practice || menu.screen==Screen::Trophy || menu.screen==Screen::Reset) &&
                    key->code>=Key::F1 && key->code<=Key::F6) continue;
                if (key->code==Key::F5)
                {
                    if (menu.screen==Screen::Players) act(Action::Cancel);
                    else if (menu.screen==Screen::Title || menu.screen==Screen::Playing ||
                             menu.screen==Screen::Paused || menu.screen==Screen::Results ||
                             menu.screen==Screen::Settings) act(Action::Players);
                    continue;
                }
                if (menu.screen==Screen::Title)
                {
                    const bool watching=attract.current()!=nullptr;
                    attract.cancel();
                    if (watching)
                    {
                        if (key->code==Key::Enter) act(Action::Start);
                        continue;
                    }
                    if (key->code==Key::F6)
                    {
                        attract.start(selectedArena,settings.matchRules());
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
                        diagnosticsFirst=0;
                        controllers.resetPressCounts();
                    }
                    continue;
                }
                if (menu.screen==Screen::ControllerTest)
                {
                    if (key->code==Key::C) controllers.resetPressCounts();
                    if (key->code==Key::Left || key->code==Key::Right) diagnosticsFirst=2-diagnosticsFirst;
                    if (key->code==Key::Tab) { controllers.swapPlayers(); resetControls(); }
                    if (key->code==Key::Escape) show(diagnosticsReturn);
                    continue;
                }
                if (menu.screen==Screen::Players && key->code==Key::F2)
                { act(Action::Cancel); continue; }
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
                        if (menu.screen==Screen::Players) act(Action::Cancel);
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
                if (inMatch && key->code==Key::R) { act(Action::Restart); continue; }
                if ((menu.screen==Screen::Paused || menu.screen==Screen::Results) && key->code==Key::Q)
                { act(Action::Title); continue; }
                snowstorm::MenuCommand command;
                command.horizontal=key->code==Key::Right ? 1 : key->code==Key::Left ? -1 : 0;
                command.vertical=key->code==Key::Down ? 1 : key->code==Key::Up ? -1 : 0;
                command.confirm=key->code==Key::Enter;
                command.back=key->code==Key::Escape;
                navigate(command);
                if (menu.screen==Screen::Playing && !waitForRelease)
                {
                    for (std::size_t slot=0;slot<2;++slot)
                    {
                        if (!roster().keyboard(slot)) continue;
                        const auto& binds=settings.keyboardBindings[slot];
                        if (key->code==snowstorm::sfKey(binds[4])) pendingThrows[slot]=true;
                        if (key->code==snowstorm::sfKey(binds[5])) pendingBuilds[slot]=true;
                        if (key->code==snowstorm::sfKey(binds[6])) pendingSlides[slot]=true;
                    }
                }
            }
        }
        if (!window.isOpen()) break;
        const bool setupContext=menu.screen==Screen::Settings ||
            (menu.screen==Screen::Players && playersReturn==Screen::Settings) ||
            (menu.screen==Screen::Controls && controlsReturn==Screen::Settings) ||
            ((menu.screen==Screen::Accessibility || menu.screen==Screen::KeyBindings ||
              menu.screen==Screen::PadBindings) && accessReturn==Screen::Settings) ||
            (menu.screen==Screen::ControllerTest && diagnosticsReturn==Screen::Settings);
        const auto& slotSettings=setupContext ? draft : roster();
        const bool legacyPads=(!setupContext && trainingRoster) || (slotSettings.playerCount==2 &&
            !slotSettings.controllerOnly[0] && !slotSettings.controllerOnly[1]);
        std::array<bool,snowstorm::maxPlayers> eligiblePads{};
        for (std::size_t slot=0;slot<slotSettings.playerCount;++slot)
            eligiblePads[slot]=legacyPads || (slotSettings.type(slot)==snowstorm::Opponent::Human && !slotSettings.keyboard(slot));
        controllers.configureSlots(eligiblePads,legacyPads);
        const auto pads=controllers.poll(window.hasFocus() &&
            (menu.screen==Screen::Settings || menu.screen==Screen::Paused));
        if (pads.joined)
        {
            if (menu.screen==Screen::Settings) setupStatus="PAD ASSIGNED / RELEASE CONTROLS";
            resetControls();
        }
        if (pads.disconnected)
        {
            if (menu.screen==Screen::Playing) show(Screen::Paused);
            else resetControls();
        }
        if (window.hasFocus() && !pads.disconnected && !pads.joined && menu.screen!=Screen::ControllerTest)
        {
            snowstorm::MenuCommand command;
            for (std::size_t i=0;i<pads.players.size();++i)
            {
                if (menu.screen==Screen::Playing && (i>=roster().playerCount || roster().type(i)==snowstorm::Opponent::Computer)) continue;
                const auto& pad=pads.players[i];
                if (!command.horizontal) command.horizontal=pad.menuHorizontal;
                if (!command.vertical) command.vertical=pad.menuVertical;
                command.confirm=command.confirm || pad.confirmPressed;
                command.back=command.back || pad.backPressed;
                command.start=command.start || pad.pausePressed;
            }
            const bool anyPadHeld=std::any_of(pads.players.begin(),pads.players.end(),[](const auto& pad) {
                return pad.anyHeld;
            });
            if (pads.players[0].anyHeld) padHints=true;
            if (menu.screen==Screen::Title && (command.horizontal || command.vertical ||
                command.confirm || command.start || command.back || anyPadHeld))
            {
                const bool watching=attract.current()!=nullptr;
                attract.cancel();
                if (watching)
                {
                    if (command.confirm || command.start) act(Action::Start);
                    else resetControls();
                    command={};
                }
            }
            if (replay) replayInput(command);
            else if (nameEntry)
            {
                if (command.back || command.confirm || command.start) finishName(!command.back);
            }
            else if (capturingBinding)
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
                navigate(command);
            }
        }
        if (!window.isOpen()) break;
        const double elapsed=clock.restart().asSeconds();
        if (menu.screen==Screen::Players && window.hasFocus() && playersDraft.animations)
            previewSeconds=std::fmod(previewSeconds+std::min(elapsed,0.25),4.0);
        if (replay)
        {
            if (!window.hasFocus() || pads.disconnected) replay->pause();
            else if (replay->automatic()) replay->resume();
            replay->advance(elapsed,[&](const auto& frame) { if (audio) audio->observe(frame); });
            if (replay->finished())
            {
                const bool automatic=replay->automatic();
                replay.reset();
                if (automatic) results();
                else show(Screen::Results);
            }
        }
        else if (menu.screen==Screen::Results && window.hasFocus() && settings.animations)
            victorySeconds+=std::min(elapsed,0.25);
        if (menu.screen==Screen::Title && window.hasFocus())
        {
            attract.advance(elapsed,selectedArena,settings.animations,settings.matchRules());
            if (!attract.current() && settings.animations) titleEffects.update(elapsed);
        }
        const bool titleVisible=menu.screen==Screen::Title && !attract.current();
        if (titleVisible && !showingTitle) transition.start(Screen::Title);
        showingTitle=titleVisible;
        transition.advance(elapsed,window.hasFocus(),menu.screen,settings.animations);
        std::array<snowstorm::Vector2,snowstorm::maxPlayers> input{}, aim{};
        std::array<bool,snowstorm::maxPlayers> twinStick{}, aimLocked{}, keyboardThrowHeld{};
        if (window.hasFocus())
        {
            for (std::size_t i=0;i<roster().playerCount;++i)
            {
                if (roster().type(i)==snowstorm::Opponent::Computer) continue;
                const auto keyboard=roster().keyboard(i) ?
                    snowstorm::sampleKeyboard(settings.keyboardBindings[i],snowstorm::keyHeld) : snowstorm::KeyboardCommand{};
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
            bool held=false;
            for (std::size_t i=0;i<roster().playerCount;++i)
                if (roster().type(i)==snowstorm::Opponent::Human)
                    held=held || pads.players[i].anyHeld ||
                        (roster().keyboard(i) && snowstorm::sampleKeyboard(settings.keyboardBindings[i],snowstorm::keyHeld).anyHeld);
            if (!held) waitForRelease=false;
            input={}; aim={}; pendingThrows={}; pendingBuilds={}; pendingSlides={};
        }
        if (matchIntro.active())
        {
            pendingThrows={}; pendingBuilds={}; pendingSlides={};
            const bool running=menu.screen==Screen::Playing && window.hasFocus() && !waitForRelease;
            if (matchIntro.advance(elapsed,running)) resetControls();
            if (audio && running) audio->countdown(matchIntro.count());
        }
        if (menu.screen==Screen::Playing && !waitForRelease && !matchIntro.active())
        {
            accumulator=std::min(accumulator+elapsed,5.0*snowstorm::tickSeconds);
            while (accumulator>=snowstorm::tickSeconds)
            {
                for (std::size_t i=0;i<roster().playerCount;++i)
                {
                    if (roster().type(i)==snowstorm::Opponent::Computer)
                    {
                        const auto command=menu.tutorial ? tutorial.opponent(world,computers[i]) :
                                                         computers[i].update(world,i);
                        input[i]=command.movement; aim[i]=command.aim; twinStick[i]=true;
                        pendingThrows[i]=command.throwPressed;
                        pendingBuilds[i]=command.buildPressed;
                        pendingSlides[i]=command.slidePressed;
                    }
                    else
                    {
                        const bool held=(settings.keyboardAutoFire && keyboardThrowHeld[i]) || aim[i].x!=0 || aim[i].y!=0;
                        if (snowstorm::heldThrowRequested(held,world.tick()+1,world.players()[i].throwReady)) pendingThrows[i]=true;
                    }
                }
                // Isolate incoming fire so only the scripted thrower can damage the training wall.
                if (menu.tutorial && tutorial.lesson==snowstorm::Lesson::Wall) pendingThrows[0]=false;
                std::optional<snowstorm::AudioFrame> before;
                if (settings.rumble!=snowstorm::Rumble::Off && std::any_of(pads.players.begin(),pads.players.end(),
                    [](const auto& pad){ return pad.connected; })) before.emplace(world);
                tape.recordAndStep(world,{input,pendingThrows,pendingBuilds,aim,twinStick,pendingSlides});
                if (before)
                    for (std::size_t i=0;i<world.players().size();++i)
                        if (pads.players[i].connected) pulse(i,snowstorm::tickPulse(*before,world,i));
                if (!trainingRoster) progress.tracker.observe(world);
                feedback.observe(world);
                pendingThrows={}; pendingBuilds={}; pendingSlides={};
                accumulator-=snowstorm::tickSeconds;
                if (menu.tutorial)
                {
                    const bool stick=aim[0].x!=0 || aim[0].y!=0;
                    const bool done=tutorial.completed(world,stick || keyboardThrowHeld[0],padHints || stick || settings.keyboardAutoFire);
                    if (done)
                    {
                        settings.tutorialStars|=snowstorm::lessonStar(tutorial.lesson);
                        saveProgress();
                    }
                    if ((done && tutorial.lesson!=snowstorm::Lesson::Duel) || tutorial.needsRetry(world))
                    {
                        lesson(static_cast<int>(tutorial.lesson)+(done ? 1 : 0));
                        break;
                    }
                }
                if (world.result()!=snowstorm::MatchResult::Playing)
                {
                    if (!trainingRoster && (matchLog || settings.matchLog))
                    {
                        snowstorm::MatchInputKinds inputs{};
                        for (std::size_t slot=0;slot<settings.playerCount;++slot)
                        {
                            const bool pad=pads.players[slot].connected;
                            inputs[slot]=settings.type(slot)==snowstorm::Opponent::Computer ? "ai" :
                                settings.keyboard(slot) ? (pad ? "keyboard_or_controller" : "keyboard") :
                                pad ? "controller" : "disconnected";
                        }
                        if (!snowstorm::appendMatchLog(settingsPath.parent_path()/"matches.jsonl",world,
                            settings,inputs,SNOWSTORM_BUILD_VERSION,true))
                            std::cerr<<"Could not append the local match log.\n";
                    }
                    progress.finish(world,settings,!trainingRoster);
                    victorySeconds=0;
                    if (!trainingRoster && snowstorm::autoHighlight(world.endReason(),settings.autoReplay,settings.animations))
                    {
                        menu.show(Screen::Results);
                        beginReplay(true);
                    }
                    else
                    {
                        results();
                        if (audio) audio->observe(world,!progress.unlocks.empty());
                    }
                    break;
                }
                if (audio) audio->observe(world);
            }
        }
        const bool titleMusic=snowstorm::titleMusicContext(menu.screen==Screen::Trophy ? trophyReturn : menu.screen,settingsReturn,controlsReturn,accessReturn,diagnosticsReturn,playersReturn);
        if (audio && !replay && menu.screen==Screen::Results) audio->playPendingTrophy();
        if (audio) audio->updateMusic(titleMusic ? snowstorm::MusicTrack::Title : snowstorm::MusicTrack::Gameplay,
            !window.hasFocus() || (replay && replay->paused()) || (menu.screen!=Screen::Title && menu.screen!=Screen::Playing && menu.screen!=Screen::Results),
            elapsed,replay ? &replay->world() : menu.screen==Screen::Playing ? &world : nullptr);
        window.setTitle(menu.screen==Screen::Title ? "Snowstorm PvP | Local snowball showdown" :
                        menu.screen==Screen::Paused ? "Snowstorm PvP | PAUSED" : "Snowstorm PvP");
        if (window.getSize().x==0 || window.getSize().y==0) continue;
        const auto drawMatchFrame=[&](bool paused, bool backgroundOnly=false) {
            auto labels=controllers.labels();
            for (std::size_t slot=0;slot<roster().playerCount;++slot)
                if (roster().type(slot)==snowstorm::Opponent::Computer) labels[slot]="CPU";
            snowstorm::PlayOverlay overlay;
            overlay.practice=menu.practice;
            overlay.tutorial=menu.tutorial;
            overlay.tutorialStars=settings.tutorialStars;
            overlay.selected=menu.selected;
            overlay.introCount=matchIntro.count();
            overlay.introRemaining=matchIntro.remaining;
            if (!backgroundOnly && menu.screen==Screen::Results) overlay.toast=progress.toast(victorySeconds);
            overlay.victoryTick=static_cast<snowstorm::Tick>(victorySeconds*30);
            overlay.backgroundOnly=backgroundOnly;
            overlay.waitingForRelease=waitForRelease && menu.screen==Screen::Playing;
            overlay.keyboardAutoFire=settings.keyboardAutoFire;
            overlay.aimLocked=aimLocked;
            overlay.notices=feedback.notices();
            overlay.particles=&feedback.particles();
            overlay.screenShake=settings.screenShake;
            overlay.players=settings.players;
            overlay.uiScale=settings.uiScale;
            overlay.keyboardBindings=settings.keyboardBindings;
            overlay.padBindings=settings.padBindings;
            renderer.draw(pixelFrame,world,paused,labels,
                          settings.animations ? feedback.values() : std::array<snowstorm::PlayerFeedback,snowstorm::maxPlayers>{},
                          feedback.bursts(),settings.animations,!audio || audio->muted(),
                          feedback.puddles(),overlay,feedback.weather());
            if (menu.tutorial && menu.screen==Screen::Playing && !waitForRelease)
                snowstorm::drawLesson(pixelFrame,tutorial,world,settings,padHints ? labels[0] : "");
        };
        const bool menuWindow=menu.screen==Screen::Trophy || menu.screen==Screen::Reset || menu.screen==Screen::Offer || menu.screen==Screen::Practice ||
            menu.screen==Screen::Players || menu.screen==Screen::Accessibility || menu.screen==Screen::KeyBindings ||
            menu.screen==Screen::PadBindings || menu.screen==Screen::Settings ||
            menu.screen==Screen::Controls || menu.screen==Screen::ControllerTest;
        renderer.beginMenuFrame((attract.current() || replay) ? Screen::Playing : menu.screen,elapsed,
                                window.hasFocus(),settings.animations);
        auto& menuFrame=renderer.menuTarget(pixelFrame);
        if (menuWindow)
        {
            if (titleMusic)
            {
                titleEffects.drawBackdrop(pixelFrame,settings.animations);
                if (settings.animations) titleEffects.drawSnow(pixelFrame);
            }
            else drawMatchFrame(false,true);
        }
        if (menu.screen==Screen::Offer || menu.screen==Screen::Practice)
            renderer.drawTrainingMenu(menuFrame,menu.screen==Screen::Offer,draft,menu.selected,setupStatus);
        else if (menu.screen==Screen::Trophy)
            snowstorm::drawTrophyRoom(menuFrame,trophyReturn==Screen::Players ? playersDraft : settings,
                                     progress.careers[progress.slot],progress.slot,menu.selected);
        else if (menu.screen==Screen::Reset)
            snowstorm::drawReset(menuFrame,accessDraft.players[progress.slot],progress.slot,menu.selected);
        else if (menu.screen==Screen::Players)
            renderer.drawPlayers(menuFrame,playersDraft,profileSlot,menu.selected,nameEntry,
                                 static_cast<snowstorm::Tick>(previewSeconds*30),profileStatus,progress.careers[profileSlot]);
        else if (menu.screen==Screen::Accessibility)
            renderer.drawAccessibility(menuFrame,accessDraft,menu.selected,accessStatus,true,progress.slot);
        else if (menu.screen==Screen::KeyBindings || menu.screen==Screen::PadBindings)
            renderer.drawBindings(menuFrame,accessDraft,menu.screen==Screen::PadBindings,
                                  menu.selected,capturingBinding,bindingStatus,true);
        else if (menu.screen==Screen::Settings)
            renderer.drawSettings(menuFrame,draft,menu.selected,setupStatus,true,controllers.labels(),previews);
        else if (menu.screen==Screen::Controls)
            renderer.drawControls(menuFrame,helpSettings,menu.controlsPage,true);
        else if (menu.screen==Screen::ControllerTest)
            renderer.drawControllerTest(menuFrame,pads,controllers.labels(),controllers.names(),true,diagnosticsFirst);
        else if (replay) snowstorm::drawReplay(pixelFrame,renderer,*replay,world,settings);
        else if (const auto* exhibition=attract.current())
        {
            snowstorm::PlayOverlay overlay;
            overlay.backgroundOnly=true;
            overlay.exhibition=true;
            overlay.uiScale=settings.uiScale;
            overlay.players=settings.players;
            std::array<std::string,snowstorm::maxPlayers> labels{};
            for (std::size_t slot=0;slot<settings.playerCount;++slot) labels[slot]="CPU";
            const auto& cues=exhibition->feedback;
            overlay.particles=&cues.particles();
            overlay.screenShake=settings.screenShake;
            renderer.draw(pixelFrame,exhibition->world,false,labels,
                          settings.animations ? cues.values() : std::array<snowstorm::PlayerFeedback,snowstorm::maxPlayers>{},
                          cues.bursts(),settings.animations,!audio || audio->muted(),
                          cues.puddles(),overlay,cues.weather());
        }
        else if (menu.screen==Screen::Title)
            renderer.drawTitle(pixelFrame,titleEffects,!audio || audio->muted(),settings,
                               menu.selected,controllers.labels());
        else drawMatchFrame(menu.screen==Screen::Paused);
        renderer.finishMenuFrame(pixelFrame);
        if (!attract.current() && !replay) display.reveal(pixelFrame,menu.screen,transition);
        const auto& visibleWorld=attract.current() ? attract.current()->world : world;
        const float warmth=(attract.current() || menu.screen==Screen::Playing) && snowstorm::matchPointMask(visibleWorld)
            ? snowstorm::matchPointWarmth(visibleWorld.tick(),settings.animations) : 0.0F;
        pixelFrame.display();
        display.present(window,pixelFrame.getTexture(),settings.displayStyle,warmth);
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
