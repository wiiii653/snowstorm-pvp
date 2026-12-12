# CMake standards

Minimum CMake version is 3.20. Use target-based configuration and require C++17
with extensions disabled. Prefer out-of-source builds.

## Targets

| Target | Purpose |
| --- | --- |
| snowstorm_core | Shared primitives |
| snowstorm_simulation | Headless movement, arena, snowball combat, respawning, and match rules |
| snowstorm_ai | Headless computer input decisions and navigation; links simulation |
| snowstorm_data | JSON maps/settings and LDtk import, outside simulation |
| snowstorm_feedback | Headless tick-based presentation easing |
| snowstorm_protocol | Interface boundary for future encoding/decoding |
| snowstorm_transport | Optional server-only interface boundary linking SFML Network/System |
| snowstorm_client | Client executable and presentation |
| snowstorm_server | Optional headless tick-rate scaffold executable |
| snowstorm_tests | Catch2 tests, registered with CTest |

Link only required components. Simulation, core, and protocol must compile without
SFML. A server-only build must not require SFML Graphics, Window, or Audio.
Use `PUBLIC`/`PRIVATE` dependencies intentionally; avoid global include directories,
compiler flags, and link directories.

## Configuration

- `SNOWSTORM_BUILD_CLIENT=ON` controls client creation.
- `SNOWSTORM_BUILD_SERVER=OFF` controls the optional headless server scaffold.
- Standard `BUILD_TESTING=ON` enables tests through `include(CTest)`.
- `SNOWSTORM_WARNINGS_AS_ERRORS=ON` applies to project-owned targets.
- `SNOWSTORM_ENABLE_SANITIZERS=OFF` enables ASan/UBSan when set to ON on supported
  Unix GCC/Clang builds.
- `SNOWSTORM_FETCH_CATCH2=OFF` requires explicit opt-in for a dependency download.

Use installed SFML 3.0.2 via CMake config packages; do not fetch SFML 2.x.
Use capitalized component names and namespaced targets (`SFML::Graphics`,
`SFML::Window`, `SFML::Audio`, `SFML::Network`, and `SFML::System`).
Select components according to enabled executables:

```cmake
set(snowstorm_sfml_components System)
if(SNOWSTORM_BUILD_CLIENT)
    list(APPEND snowstorm_sfml_components Graphics Window Audio)
endif()
if(SNOWSTORM_BUILD_SERVER)
    list(APPEND snowstorm_sfml_components Network)
endif()
find_package(SFML 3.0.2 EXACT CONFIG REQUIRED
    COMPONENTS ${snowstorm_sfml_components})
```

This selection is implemented when either executable is enabled. Core/test-only
builds do not discover SFML. The server scaffold links `SFML::Network` and
`SFML::System` through an interface target, but currently performs no networking.
The client links graphics/window/audio components. Local play does not link
transport or SFML Network.
If the package is unavailable, report the missing dependency and document setup
rather than silently selecting another major version or downloading a replacement.
Catch2 is pinned to 3.7.1. Prefer its installed CMake config package. An explicit
fetch option downloads the hash-verified release archive; a local source override
via `FETCHCONTENT_SOURCE_DIR_CATCH2` permits offline builds. See the README.
nlohmann/json 3.12.0 and Tweeny 4.0.0 are vendored MIT headers.
See [provenance](../third_party/README.md) for immutable pins and checksums.
JSON stays private to snowstorm_data; gameplay never parses files.
Feedback observes world state and never changes simulation.

Apply warnings per compiler: GCC/Clang `-Wall -Wextra -Wpedantic`, MSVC `/W4`.
Support Debug and Release builds. Document runtime data paths and asset copying;
launching from a different working directory must not silently lose assets.
The client asset target copies `assets/`, `data/`, and third-party licenses beside
the executable on each build.
Resources resolve relative to the executable with a `--assets DIR` override.
Linux install rules place the executable, assets and maps together under
`lib/snowstorm-pvp`; `bin/snowstorm-pvp` is a relative-path launcher. CPack's TGZ
target packages that installation with a quick-start guide and attribution.
System runtime libraries are required and are not bundled.
See the [README](../README.md) for supported commands.

## Client controller dependency

Client builds require installed SDL2 2.32.10 exactly through `SDL2::SDL2`.
`snowstorm_controllers` owns SDL device mapping and links only to core and SDL.
`snowstorm_controller_tests` uses virtual SDL devices and Catch2 when client/tests
are enabled; the gameplay test executable remains free of SDL/SFML dependencies.
Core/server-only configurations do not discover or link SDL. SDL is not fetched.
This dependency replaces fragile per-vendor raw SFML joystick axis/button guesses.

The separate Linux stage archive uses `tools/playtest.sh build-stage --stage`
on the Debian/Ubuntu packaging host. It extends the competition package with
an explicit runtime list and distribution notices via dpkg-query, plus an
internal SHA-256 manifest. The launcher prepends its private runtime directory
only when present. Packaging checks ldd paths after extraction. The regular
CPack and --compo archives continue to rely on system libraries. See the
[stage build instructions](../README.md#linux-stage-kit) for flags and limits.
