# Tooling Specification

## Purpose
Building, testing and balancing. Defined in `CMakeLists.txt`, `Makefile`, `tests/` and `tools/`.

## Requirements

### Requirement: Build
CMake SHALL build: `minmaxrpg_sim` and `minmaxrpg_sound` (static libraries, no SDL), the game `MinMaxRPG`, the tests and the tools. SDL3 and stb SHALL be fetched automatically. The rules libraries SHALL never link SDL.

#### Scenario: Rules without SDL
- WHEN the project is configured with -DMMR_BUILD_GAME=OFF
- THEN the rules libraries, tests and tools build without fetching SDL3

### Requirement: Makefile
A `Makefile` SHALL wrap CMake identically on macOS, Linux and Windows, with targets `build` (default), `run`, `test`, `balance`, `music`, `debug`, `run-debug`, `sim`, `clean`, `distclean`, `help`, and options `BUILD_TYPE`, `BUILD_DIR`, `GENERATOR`, `JOBS`, `CMAKE_FLAGS`, `ARGS`. It SHALL find binaries in both single-config (`bin/`) and multi-config (`bin/<config>/`) layouts.

#### Scenario: Run in one command
- WHEN a developer types make run on any of the three platforms
- THEN the project is configured, built and the game starts

### Requirement: Tests
`ctest` (or `make test`) SHALL run the sim tests (number format, guild rules, stacking, deterministic runs, unlocks, save round-trip and migration) and the music tests (every song valid and loopable, validator errors), linking only the pure-C libraries.

#### Scenario: Broken rule
- WHEN a change breaks the stacking rule
- THEN make test fails and names the failing check

### Requirement: Balance tool
`minmaxrpg_balance [runs] [seed]` SHALL play automated runs with a greedy policy (spend skill points, buy the cheapest gear, take the first boon) and print, per run, the floor reached, time, members, gold, relics and Warrior level.

#### Scenario: Pacing check
- WHEN a developer runs minmaxrpg_balance 30
- THEN it prints one line per run with floor, time, members, gold, relics and Warrior level

### Requirement: Music export
`minmaxrpg_music [folder]` (`make music`) SHALL write every song as a WAV file.

#### Scenario: Listening to songs
- WHEN a developer runs make music
- THEN title.wav, guild.wav, battle.wav and boss.wav are written to build/music/

### Requirement: Dev hooks
Environment variables SHALL support development and automated checks: `MMR_DEBUG=1` (F1 grant), `MMR_SAVE_DIR`, `MMR_DEMO=guild|run|boon|results|slots|options`, `MMR_SCREENSHOT` and `MMR_SCREENSHOT_FRAME`, `MMR_MOUSE`, `MMR_CLICK` (real clicks through the SDL event queue) and `MMR_KEYS` (key presses by frame).

#### Scenario: Scripted keyboard test
- WHEN MMR_KEYS="down@5;space@9" is set
- THEN the game receives Down on frame 5 and Space on frame 9

### Requirement: Quality gates
The code SHALL compile without warnings under the strict warning set with gcc and clang; sanitizer builds (`make debug`) SHALL be available.

#### Scenario: Strict build
- WHEN the project is built with -DMMR_WERROR=ON
- THEN it compiles with no warning on gcc and clang
