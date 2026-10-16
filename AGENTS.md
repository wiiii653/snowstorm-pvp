# Project instructions

These instructions apply throughout this repository. Read the relevant guides in
[AgentDocs](AgentDocs/AGENTS.md) before implementation.

## Project constraints

- Use C++17, CMake, and the SFML 3.0.2 API baseline.
- Prefer the installed SFML package; use SFML 3 APIs and namespaced CMake targets.
- Keep gameplay independent of SFML, rendering, audio, UI, and wall-clock time.
- Prioritize simultaneous shared-screen local multiplayer. Run the authoritative
  simulation locally; dedicated-server networking is deferred.
- Prefer composition, RAII, explicit ownership, and small testable systems.
- Use fixed simulation steps and seeded randomness; do not claim cross-platform
  bitwise determinism without evidence.
- Keep changes scoped to the current roadmap milestone. Do not add deferred
  features or new dependencies without documenting their purpose.

## Working procedure

Inspect the existing files and dependency boundaries, implement a coherent change,
then build and run relevant checks. Keep the project buildable once bootstrapped.
Do not report planned commands as executed or passing. If a check cannot run,
explain the blocker. Report changed behavior, validation, and remaining limitations.

The build foundation and shared-screen combat prototype are implemented, including
health, respawns, scoring, match results, and buildable snow walls. F2 match setup, JSON maps/settings, LDtk import, and tick-based combat effects
are implemented. A basic title screen with local-play entry and streamed title/gameplay music is implemented. Player customization and networking remain planned. PS4/PS5/Xbox input and independent proportional
movement/aim are implemented through a client-only SDL adapter; hardware checks
remain outstanding.
P2 can be a human or computer opponent, selected on the title screen or in F2.
The headless AI input adapter uses ordinary World commands at fixed ticks; it
does not change combat rules or require SFML/SDL. Human remains the default.
Controller left sticks walk; right sticks aim and automatically shoot at the
normal cooldown while deflected. Centering stops fire. R2/RT builds snow walls;
R1/RB and Cross/A throws
remain edge-triggered, and neutral gating applies to stick fire too.
Do not describe planned commands or features as already available.
