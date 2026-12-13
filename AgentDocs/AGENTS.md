# Documentation index

The repository-wide instructions are in [../AGENTS.md](../AGENTS.md).
This directory contains the design and implementation contract for Snowstorm PvP.

## Reading order

1. [Game design](GAME_DESIGN_DOCUMENT.md): scope, rules, and tuning defaults.
2. [Architecture](ARCHITECTURE.md): ownership and allowed dependencies.
3. [Project structure](PROJECT_STRUCTURE.md): current source tree and target layout.
4. [Roadmap](ROADMAP.md): deliverables and completion gates.
5. [Networking](NETWORKING_SPEC.md): protocol and authoritative simulation.

## Implementation guides

- [Coding rules](CODING_RULES.md)
- [CMake standards](CMAKE_STANDARDS.md)
- [Entity and component guide](ENTITY_COMPONENT_GUIDE.md)
- [Asset pipeline](ASSET_PIPELINE.md)
- [Maps and settings](MAPS_AND_SETTINGS.md)
- [UI and UX](UI_UX_GUIDELINES.md)
- [Controller support](CONTROLLER_SUPPORT.md)
- [Physical controller playtest](CONTROLLER_PLAYTEST.md)
- [Local playtest session](LOCAL_PLAYTEST.md)
- [AI balance sweep](BALANCE_SWEEP.md)
- [Accessibility settings and rebinding](ACCESSIBILITY.md)
- [Player style outfits](PLAYER_STYLE.md)
- [Computer difficulty](AI_DIFFICULTY.md)
- [Dynamic weather](WEATHER.md)
- [Local playtest readiness](../packaging/PLAYTEST.md)
- [Testing strategy](TESTING_STRATEGY.md)
- [Task execution](TASK_EXECUTION_RULES.md)

## Decision status

Each guide distinguishes implemented behavior from deferred design. The game
design and networking documents include proposal sections; values there are not
runtime guarantees unless identified as implemented and covered by the current
code. Update dependent guides when behavior changes.
