cmake_minimum_required(VERSION 3.20)
project(SnowstormPvP VERSION 0.4.0 LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "Use an out-of-source build: cmake -S . -B build")
endif()
set(CMAKE_CXX_EXTENSIONS OFF)
include(CTest)
option(SNOWSTORM_BUILD_CLIENT "Build the SFML client" ON)
option(SNOWSTORM_BUILD_SERVER "Build the deferred headless server scaffold" OFF)
option(SNOWSTORM_WARNINGS_AS_ERRORS "Treat project warnings as errors" ON)
option(SNOWSTORM_ENABLE_SANITIZERS "Enable address and undefined behavior sanitizers" OFF)
option(SNOWSTORM_FETCH_CATCH2 "Download pinned Catch2 if not installed" OFF)
option(SNOWSTORM_BUILD_TOOLS "Build headless playtest tools" OFF)
include(cmake/ProjectOptions.cmake)

# Pinned MIT headers are vendored; normal configuration never downloads them.
add_library(snowstorm_json INTERFACE)
target_include_directories(snowstorm_json SYSTEM INTERFACE third_party)
add_library(snowstorm_tweeny INTERFACE)
target_include_directories(snowstorm_tweeny SYSTEM INTERFACE third_party/tweeny/include)

add_library(snowstorm_core STATIC src/core/Movement.cpp)
target_include_directories(snowstorm_core PUBLIC include)
snowstorm_configure_target(snowstorm_core)

add_library(snowstorm_simulation STATIC src/simulation/World.cpp src/simulation/Arena.cpp src/simulation/Weather.cpp)
target_link_libraries(snowstorm_simulation PUBLIC snowstorm_core)
snowstorm_configure_target(snowstorm_simulation)

add_library(snowstorm_ai STATIC src/ai/ComputerPlayer.cpp)
target_link_libraries(snowstorm_ai PUBLIC snowstorm_simulation)
snowstorm_configure_target(snowstorm_ai)

add_library(snowstorm_data STATIC src/data/Progress.cpp src/data/ProgressFile.cpp src/data/Files.cpp src/data/MatchLog.cpp)
target_link_libraries(snowstorm_data PUBLIC snowstorm_simulation PRIVATE snowstorm_json)
snowstorm_configure_target(snowstorm_data)
add_library(snowstorm_feedback STATIC client/AudioDirector.cpp client/InstantReplay.cpp client/CombatFeedback.cpp client/WeatherFeedback.cpp client/Particles.cpp)
target_include_directories(snowstorm_feedback PUBLIC client)
target_link_libraries(snowstorm_feedback PUBLIC snowstorm_simulation snowstorm_tweeny)
snowstorm_configure_target(snowstorm_feedback)


# Future networking boundary; no networking implementation yet.
add_library(snowstorm_protocol INTERFACE)
target_link_libraries(snowstorm_protocol INTERFACE snowstorm_core)

if(SNOWSTORM_BUILD_CLIENT OR SNOWSTORM_BUILD_SERVER)
    set(snowstorm_sfml_components System)
    if(SNOWSTORM_BUILD_CLIENT)
        list(APPEND snowstorm_sfml_components Graphics Window Audio)
    endif()
    if(SNOWSTORM_BUILD_SERVER)
        list(APPEND snowstorm_sfml_components Network)
    endif()
    find_package(SFML 3.0.2 EXACT CONFIG REQUIRED COMPONENTS ${snowstorm_sfml_components})
endif()
if(SNOWSTORM_BUILD_SERVER)
    add_library(snowstorm_transport INTERFACE)
    target_link_libraries(snowstorm_transport INTERFACE
        snowstorm_protocol SFML::Network SFML::System)
endif()

if(SNOWSTORM_BUILD_CLIENT)
    # SDL normalizes PlayStation/Xbox mappings; SFML retains window/render ownership.
    find_package(SDL2 2.32.10 EXACT CONFIG REQUIRED)
    add_library(snowstorm_controllers STATIC client/Controllers.cpp)
    target_include_directories(snowstorm_controllers PUBLIC client)
    target_link_libraries(snowstorm_controllers PUBLIC snowstorm_core SDL2::SDL2)
    target_compile_definitions(snowstorm_controllers PUBLIC SDL_MAIN_HANDLED)
    snowstorm_configure_target(snowstorm_controllers)
    add_executable(snowstorm_client client/main.cpp client/TrophyRoom.cpp client/ReplayView.cpp client/TrainingPanel.cpp client/SceneRenderer.cpp client/ArenaBrowser.cpp client/PostProcess.cpp
        client/Lighting.cpp
        client/ArcadeEffects.cpp client/TitleEffects.cpp client/WeatherRenderer.cpp client/MatchHud.cpp client/ArcadeAudio.cpp)
    target_link_libraries(snowstorm_client PRIVATE snowstorm_data snowstorm_controllers snowstorm_feedback snowstorm_ai
        SFML::Graphics SFML::Window SFML::Audio)
    target_compile_definitions(snowstorm_client PRIVATE SNOWSTORM_BUILD_VERSION="${PROJECT_VERSION}")
    snowstorm_configure_target(snowstorm_client)
    add_custom_target(snowstorm_assets
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:snowstorm_client>/assets"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/data" "$<TARGET_FILE_DIR:snowstorm_client>/data"
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:snowstorm_client>/licenses"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/nlohmann/LICENSE.MIT"
            "$<TARGET_FILE_DIR:snowstorm_client>/licenses/nlohmann-json.txt"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/tweeny/LICENSE"
            "$<TARGET_FILE_DIR:snowstorm_client>/licenses/tweeny.txt"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/third_party/LDtk-LICENSE.txt"
            "$<TARGET_FILE_DIR:snowstorm_client>/licenses/ldtk.txt"
        COMMENT "Copying client assets" VERBATIM)
    add_dependencies(snowstorm_client snowstorm_assets)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        configure_file(packaging/snowstorm-pvp.in snowstorm-pvp @ONLY)
        install(TARGETS snowstorm_client RUNTIME DESTINATION lib/snowstorm-pvp)
        install(DIRECTORY assets data DESTINATION lib/snowstorm-pvp)
        install(PROGRAMS "${CMAKE_CURRENT_BINARY_DIR}/snowstorm-pvp" DESTINATION bin)
        install(FILES packaging/QUICKSTART.txt packaging/PLAYTEST.md DESTINATION .)
        install(FILES third_party/nlohmann/LICENSE.MIT DESTINATION lib/snowstorm-pvp/licenses RENAME nlohmann-json.txt)
        install(FILES third_party/tweeny/LICENSE DESTINATION lib/snowstorm-pvp/licenses RENAME tweeny.txt)
        install(FILES third_party/LDtk-LICENSE.txt DESTINATION lib/snowstorm-pvp/licenses)
        set(CPACK_GENERATOR "TGZ")
        set(CPACK_PACKAGE_NAME "snowstorm-pvp")
        set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
        include(CPack)
    endif()
endif()
if(SNOWSTORM_BUILD_SERVER)
    add_executable(snowstorm_server server/main.cpp)
    target_link_libraries(snowstorm_server PRIVATE snowstorm_simulation snowstorm_transport)
    snowstorm_configure_target(snowstorm_server)
endif()

if(BUILD_TESTING OR SNOWSTORM_BUILD_TOOLS)
    add_executable(snowstorm_sweep tools/BalanceSweep.cpp)
    target_link_libraries(snowstorm_sweep PRIVATE snowstorm_ai snowstorm_data)
    snowstorm_configure_target(snowstorm_sweep)
    add_executable(snowstorm_audio_preview tools/AudioPreview.cpp)
    target_link_libraries(snowstorm_audio_preview PRIVATE snowstorm_ai snowstorm_feedback)
    snowstorm_configure_target(snowstorm_audio_preview)
endif()

if(BUILD_TESTING)
    include(cmake/Testing.cmake)
    add_test(NAME sweep_smoke COMMAND ${CMAKE_COMMAND}
        -DSWEEP=$<TARGET_FILE:snowstorm_sweep> -DDATA=${CMAKE_CURRENT_SOURCE_DIR}/data
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/SweepSmoke.cmake)
    add_executable(snowstorm_tests tests/MovementTests.cpp tests/WorldTests.cpp tests/CombatTests.cpp tests/WallTests.cpp tests/AnalogTests.cpp tests/DataTests.cpp tests/FeedbackTests.cpp tests/ObstacleTests.cpp tests/SlideTests.cpp tests/ComputerTests.cpp tests/LocalPlayTests.cpp tests/MapRoutesTests.cpp tests/WeatherTests.cpp)
    target_link_libraries(snowstorm_tests PRIVATE snowstorm_data snowstorm_feedback snowstorm_ai snowstorm_json Catch2::Catch2WithMain)
    target_sources(snowstorm_tests PRIVATE tests/ProgressTests.cpp tests/AudioTests.cpp tests/RumbleTests.cpp tests/ReplayTests.cpp tests/TrainingTests.cpp tests/ParticleTests.cpp tests/WeatherFeedbackTests.cpp tests/ObjectiveTests.cpp tests/MultiplayerTests.cpp tests/RecapTests.cpp)
    target_compile_definitions(snowstorm_tests PRIVATE SNOWSTORM_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
    snowstorm_configure_target(snowstorm_tests)
    include(Catch)
    catch_discover_tests(snowstorm_tests)
    if(SNOWSTORM_BUILD_CLIENT)
        add_executable(snowstorm_controller_tests tests/ControllerTests.cpp)
        target_link_libraries(snowstorm_controller_tests PRIVATE snowstorm_controllers snowstorm_simulation Catch2::Catch2WithMain)
        snowstorm_configure_target(snowstorm_controller_tests)
        catch_discover_tests(snowstorm_controller_tests TEST_PREFIX "controller: ")
        add_test(NAME client_help COMMAND snowstorm_client --help)
    endif()
    if(SNOWSTORM_BUILD_SERVER)
        add_test(NAME server_help COMMAND snowstorm_server --help)
    endif()
endif()
