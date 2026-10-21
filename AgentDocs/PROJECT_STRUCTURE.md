# Project structure

This is the current repository layout. The networking protocol has an interface
target only; the optional server executable is a tick-rate-printing scaffold.
There is no protocol serialization, transport, admission, or network session
implementation.

```text
CMakeLists.txt
cmake/                  dependency and compiler configuration
include/snowstorm/
  core/                 movement and tick primitives
  simulation/           arena and authoritative local world API
  ai/                   headless computer input adapter API
  data/                 map/settings file API
src/
  core/                 movement implementation
  data/                 JSON/LDtk parsing, validation, and export
  simulation/           world, collision, combat, and match rules
  ai/                   computer navigation and combat decisions
client/
  main.cpp              SFML application, screens, input loop, CLI
  SceneRenderer.*       pixel-art rendering and HUD
  PlayerSprite.hpp      native player atlas cells, poses and foot anchors
  MatchHud.*            Christmas/copper scoreboard, health baubles and weather rail
  MenuStyle.hpp         translucent menu skin, sharing MatchHud's pixel/theme helpers
  TitleEffects.*        client-only snowfall, letter snow caps and copper/chrome title
  BitmapFont.hpp        shared original bitmap glyphs for menus and title geometry
  Controllers.*         client-only SDL controller input adapter
  InputProjection.hpp   camera/world directional conversion
  ArcadeAudio.*         client-only music and sound playback
  CombatFeedback.*      tick-based presentation feedback
  WeatherFeedback.*     headless tick-based cosmetic snow/wetness history
  WeatherRenderer.*     layered precipitation, landing contacts and ground effects
server/                 optional headless scaffold entry point
assets/                 sprites, music, sound, and license manifest
data/maps/              bundled native JSON and LDtk arenas
tests/                  simulation, data, feedback, and virtual-controller tests
third_party/            pinned JSON/Tweeny headers and licenses
tools/                  reproducible sprite and audio generators
AgentDocs/              design and engineering documentation
README.md
AGENTS.md
```

`snowstorm_core`, `snowstorm_simulation`, `snowstorm_data`, and
`snowstorm_feedback` are separate libraries. `snowstorm_ai` reads simulation and
emits normal player commands. Simulation has no SFML/SDL or file
I/O dependency. `snowstorm_controllers` is client-only and links SDL2. The client
links SFML Graphics, Window, and Audio. `snowstorm_protocol` and
`snowstorm_transport` are interface boundaries, not implemented services;
transport is created only for the optional server build.

Build output belongs in ignored out-of-source `build-*` directories. CMake
stages assets, maps, and third-party notices beside the client executable.
Reviewed vendored headers under `third_party/` are intentional source dependencies.
