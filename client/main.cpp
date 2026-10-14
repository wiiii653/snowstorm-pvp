#include "SceneRenderer.hpp"
#include "Controllers.hpp"
#include "InputProjection.hpp"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <array>
#include <iostream>
#include <cmath>
#include <filesystem>
#include <optional>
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
    std::optional<std::filesystem::path> screenshot;
    std::filesystem::path controllerMappings;
    bool listControllers = false;
    bool controllerTest = false;
    for (int i = 1; i < argc; ++i)
    {
        const std::string_view argument(argv[i]);
        if (argument == "--help")
        {
            std::cout << "Usage: snowstorm_client [--assets DIR] [--screenshot FILE] [--list-controllers]\n"
                         "       [--controller-mappings FILE] [--controller-test]\n"
                         "P1 WASD / F throw / G build / LShift slide;\n"
                         "P2 arrows / K throw / L build / RShift slide; Escape pause; R rematch.\n"
                         "Pads: LS move / RS aim / RT throw / LT build / Circle or B slide / Start pause / A rematch.\n"
                         "F3 tests pads. Tab swaps pad slots and pauses. First to 10 points or 5 minutes.\n";
            return 0;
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
            const auto frame = pads.poll();
            renderer.drawControllerTest(pixelFrame, frame, pads.labels(), pads.names());
        }
        else renderer.draw(pixelFrame, snowstorm::World{}, false);
        pixelFrame.display();
        present(frame, pixelFrame.getTexture());
        frame.display();
        return frame.getTexture().copyToImage().saveToFile(*screenshot) ? 0 : 1;
    }
    snowstorm::Controllers controllers(controllerMappings);
    sf::RenderWindow window(sf::VideoMode({1280, 720}), "Snowstorm PvP | P1 WASD | P2 arrows");
    window.setFramerateLimit(60);
    window.setKeyRepeatEnabled(false);
    window.setView(sf::View(sf::FloatRect({0.0F, 0.0F}, {1280.0F, 720.0F})));
    snowstorm::World world;
    sf::Clock clock;
    double accumulator = 0.0;
    bool paused = controllerTest;
    bool waitForRelease = false;
    std::array<bool, 2> pendingThrows{};
    std::array<bool, 2> pendingBuilds{};
    std::array<bool, 2> pendingSlides{};
    const auto resetControls = [&] {
        pendingThrows = {};
        pendingBuilds = {};
        pendingSlides = {};
        waitForRelease = true;
        controllers.blockUntilNeutral();
        accumulator = 0;
        (void)clock.restart();
    };
    const auto rematch = [&] {
        world = snowstorm::World{};
        paused = false;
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
                if (key->code == Key::F3)
                {
                    controllerTest = !controllerTest;
                    paused = true;
                    controllers.resetPressCounts();
                    resetControls();
                }
                if (controllerTest && key->code == Key::C) controllers.resetPressCounts();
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
        if (!controllerTest && window.hasFocus() && !pads.disconnected)
        {
            const bool start = pads.players[0].pausePressed || pads.players[1].pausePressed;
            const bool confirm = pads.players[0].confirmPressed || pads.players[1].confirmPressed;
            if (world.result() != snowstorm::MatchResult::Playing && (start || confirm)) rematch();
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
                if (!paused && !waitForRelease && world.result() == snowstorm::MatchResult::Playing)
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
            const bool keyboardHeld = std::any_of(keys.begin(), keys.end(),
                [](Key key) { return sf::Keyboard::isKeyPressed(key); });
            const bool padHeld = pads.players[0].anyHeld || pads.players[1].anyHeld;
            if (!keyboardHeld && !padHeld) waitForRelease = false;
            input = {};
            aim = {};
            pendingThrows = {};
            pendingBuilds = {};
            pendingSlides = {};
        }
        if (!paused && !controllerTest)
        {
            accumulator = std::min(accumulator + elapsed, 5.0 * snowstorm::tickSeconds);
            while (accumulator >= snowstorm::tickSeconds)
            {
                world.step(input, pendingThrows, pendingBuilds, aim, twinStick, pendingSlides);
                pendingThrows = {};
                pendingBuilds = {};
                pendingSlides = {};
                accumulator -= snowstorm::tickSeconds;
            }
        }
        window.setTitle(controllerTest ? "Snowstorm PvP | Controller check - F3 or Escape to return" : paused ? "Snowstorm PvP | PAUSED - Escape / Start to resume" :
                                  "Snowstorm PvP | Keyboard or PS4 / PS5 / Xbox | Tab swaps pads");
        if (window.getSize().x == 0 || window.getSize().y == 0) continue;
        if (controllerTest) renderer.drawControllerTest(pixelFrame, pads, controllers.labels(), controllers.names());
        else renderer.draw(pixelFrame, world, paused, controllers.labels());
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
                  << "\nCheck the pixel sprite assets or use --assets DIR.\n";
        return 1;
    }
}
