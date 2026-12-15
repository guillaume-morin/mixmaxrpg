# =============================================================================
#  MinMaxRPG - party-based incremental game prototype (SDL3, pure C11)
#
#  Targets:
#    minmaxrpg_sim      static library, pure C, NO SDL (game rules)
#    minmaxrpg_sound    static library, pure C, NO SDL (songs + chiptune synth)
#    MinMaxRPG            the game (platform + gfx + ui + screens + sim)
#    minmaxrpg_tests    unit tests, link only minmaxrpg_sim
#    minmaxrpg_balance  headless pacing simulator, links only minmaxrpg_sim
# =============================================================================

cmake_minimum_required(VERSION 3.20)

project(MinMaxRPG
    VERSION     0.1.0
    DESCRIPTION "Party-based incremental game in SNES-style pixel art."
    LANGUAGES   C
)

set(CMAKE_C_STANDARD          11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS        OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# -----------------------------------------------------------------------------
#  Options
# -----------------------------------------------------------------------------
option(MMR_BUILD_GAME     "Build the SDL3 game executable"        ON)
option(MMR_BUILD_TESTS    "Build unit tests and the balance tool" ON)
option(MMR_WERROR         "Treat warnings as errors"              OFF)
option(MMR_ENABLE_ASAN    "Enable AddressSanitizer"               OFF)
option(MMR_ENABLE_UBSAN   "Enable UndefinedBehaviorSanitizer"     OFF)

# -----------------------------------------------------------------------------
#  Warnings (project sources only)
# -----------------------------------------------------------------------------
add_library(mmr_warnings INTERFACE)
if(MSVC)
    target_compile_options(mmr_warnings INTERFACE /W4 /permissive- /utf-8
        $<$<BOOL:${MMR_WERROR}>:/WX>)
else()
    target_compile_options(mmr_warnings INTERFACE
        -Wall -Wextra -Wpedantic -Wshadow -Wstrict-prototypes -Wmissing-prototypes
        -Wpointer-arith -Wcast-align -Wwrite-strings -Wno-unused-parameter
        $<$<BOOL:${MMR_WERROR}>:-Werror>)
    if(MMR_ENABLE_ASAN)
        target_compile_options(mmr_warnings INTERFACE -fsanitize=address -fno-omit-frame-pointer)
        target_link_options(mmr_warnings    INTERFACE -fsanitize=address)
    endif()
    if(MMR_ENABLE_UBSAN)
        target_compile_options(mmr_warnings INTERFACE -fsanitize=undefined)
        target_link_options(mmr_warnings    INTERFACE -fsanitize=undefined)
    endif()
endif()

# -----------------------------------------------------------------------------
#  Simulation library: pure C11, must never depend on SDL.
# -----------------------------------------------------------------------------
add_library(minmaxrpg_sim STATIC
    src/sim/num.c
    src/sim/rng.c
    src/sim/events.c
    src/sim/guild.c
    src/sim/stats.c
    src/sim/combat.c
    src/sim/sim.c
    src/sim/save.c
    src/sim/data/classes.c
    src/sim/data/enemies.c
    src/sim/data/loot.c
)
target_include_directories(minmaxrpg_sim PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(minmaxrpg_sim PRIVATE mmr_warnings)
if(NOT MSVC)
    target_link_libraries(minmaxrpg_sim PUBLIC m)
endif()

# -----------------------------------------------------------------------------
#  Sound library: songs as text + synthesizer. Pure C, no SDL either.
# -----------------------------------------------------------------------------
add_library(minmaxrpg_sound STATIC
    src/sound/music.c
    src/sound/music_data.c
)
target_include_directories(minmaxrpg_sound PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(minmaxrpg_sound PRIVATE mmr_warnings)
if(NOT MSVC)
    target_link_libraries(minmaxrpg_sound PUBLIC m)
endif()

# -----------------------------------------------------------------------------
#  Tests and tools (headless)
# -----------------------------------------------------------------------------
if(MMR_BUILD_TESTS)
    enable_testing()
    add_executable(minmaxrpg_tests tests/test_sim.c)
    target_link_libraries(minmaxrpg_tests PRIVATE minmaxrpg_sim mmr_warnings)
    add_test(NAME sim COMMAND minmaxrpg_tests WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

    add_executable(minmaxrpg_music_tests tests/test_music.c)
    target_link_libraries(minmaxrpg_music_tests PRIVATE minmaxrpg_sound mmr_warnings)
    add_test(NAME music COMMAND minmaxrpg_music_tests)

    add_executable(minmaxrpg_balance tools/balance.c)
    target_link_libraries(minmaxrpg_balance PRIVATE minmaxrpg_sim mmr_warnings)

    add_executable(minmaxrpg_music tools/music_export.c)
    target_link_libraries(minmaxrpg_music PRIVATE minmaxrpg_sound mmr_warnings)
endif()

# -----------------------------------------------------------------------------
#  Game executable
# -----------------------------------------------------------------------------
if(MMR_BUILD_GAME)
    include(FetchContent)

    # SDL3 static, same pin as adlez. To reuse a local checkout instead of
    # downloading: -DFETCHCONTENT_SOURCE_DIR_SDL3=/path/to/SDL
    set(SDL_SHARED          OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC          ON  CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY    OFF CACHE BOOL "" FORCE)
    set(SDL_TESTS           OFF CACHE BOOL "" FORCE)
    set(SDL_INSTALL         OFF CACHE BOOL "" FORCE)
    set(SDL_DISABLE_INSTALL ON  CACHE BOOL "" FORCE)
    FetchContent_Declare(SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG        release-3.4.8
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(SDL3)

    # stb_image (PNG loading) + stb_image_write (screenshots).
    FetchContent_Declare(stb
        GIT_REPOSITORY https://github.com/nothings/stb.git
        GIT_TAG        f0569113c93ad095470c54bf34a17b36646bbbb5)
    FetchContent_MakeAvailable(stb)

    add_executable(MinMaxRPG
        src/main.c
        src/platform/renderer.c
        src/platform/input.c
        src/platform/audio.c
        src/platform/sprite.c
        src/platform/fx.c
        src/platform/stb_impl.c
        src/gfx/palette.c
        src/gfx/font.c
        src/gfx/art.c
        src/gfx/art_data.c
        src/ui/ui.c
        src/app/app.c
        src/app/slots.c
        src/app/settings.c
        src/app/screen_options.c
        src/app/screen_menu.c
        src/app/screen_slots.c
        src/app/combat_view.c
        src/app/damage_meter.c
        src/app/screen_guild.c
        src/app/screen_run.c
        src/app/screen_results.c
    )
    target_include_directories(MinMaxRPG PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    # SYSTEM: third-party headers do not trigger our strict warnings.
    target_include_directories(MinMaxRPG SYSTEM PRIVATE ${stb_SOURCE_DIR})
    target_link_libraries(MinMaxRPG PRIVATE minmaxrpg_sim minmaxrpg_sound SDL3::SDL3-static mmr_warnings)

    if(WIN32)
        set_target_properties(MinMaxRPG PROPERTIES WIN32_EXECUTABLE $<NOT:$<CONFIG:Debug>>)
    endif()

    # Keep assets next to the binary while developing.
    if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
        add_custom_command(TARGET MinMaxRPG POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:MinMaxRPG>/assets"
            VERBATIM)
    else()
        add_custom_command(TARGET MinMaxRPG POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E create_symlink
                "${CMAKE_SOURCE_DIR}/assets" "$<TARGET_FILE_DIR:MinMaxRPG>/assets"
            VERBATIM)
    endif()
endif()
