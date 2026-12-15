# Install, compile and run

How to build the prototype from source on macOS, Linux and Windows.

The game is written in C11 and uses SDL3 and stb. CMake downloads and compiles both on the first build, so you only need a C compiler, CMake and git.

---

## 1. Prerequisites

| Tool | Version |
|---|---|
| C compiler | clang, gcc or MSVC, with C11 support |
| CMake | 3.20 or newer |
| git | any recent version (used by CMake to fetch SDL3 and stb) |
| Internet access | on the first build only |

### macOS

```sh
xcode-select --install     # Apple's compiler (clang), if not installed yet
brew install cmake
```

### Linux (Debian / Ubuntu)

```sh
sudo apt-get install build-essential cmake git \
    libasound2-dev libpulse-dev libx11-dev libxext-dev libxrandr-dev \
    libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxkbcommon-dev \
    libwayland-dev libdecor-0-dev libgl1-mesa-dev libdrm-dev libgbm-dev
```

These are the development headers SDL3 needs for windows, input and sound.

### Windows

Install [CMake](https://cmake.org/download/), [git](https://git-scm.com/download/win), and either [Visual Studio](https://visualstudio.microsoft.com/) with the "Desktop development with C++" workload or [MSYS2](https://www.msys2.org/).

---

## 2. Quick start with make

The `Makefile` at the root wraps CMake, so the same commands work on macOS, Linux and Windows:

```sh
make run        # configure, build, then start the game
```

| Command | What it does |
|---|---|
| `make` | Build the game, tests and tools (Release) |
| `make run` | Build, then run the game |
| `make test` | Build, then run the unit tests |
| `make balance` | Build, then run the pacing simulator (`RUNS=30 SEED=1`) |
| `make music` | Build, then export the 4 songs as WAV files to `build/music/` |
| `make debug` | Build with sanitizers in `build-debug/` |
| `make run-debug` | Debug build, then run it |
| `make sim` | Build only the rules, tests and tools, no SDL (seconds) |
| `make clean` | Remove compiled files, keep the CMake setup |
| `make distclean` | Delete the build folders (full rebuild next time) |
| `make help` | List all of the above |

Options go on the command line, for example:

```sh
make run BUILD_TYPE=Debug                 # Debug instead of Release
make JOBS=8                               # parallel build jobs
make GENERATOR="Ninja"                    # a specific CMake generator (new build folder only)
make run CMAKE_FLAGS="-DFETCHCONTENT_SOURCE_DIR_SDL3=$PWD/../adlez/build/_deps/sdl3-src"
make balance RUNS=10 SEED=7
MMR_DEBUG=1 make run                      # environment variables reach the game
```

**Where to get `make`:**

- macOS: included with the Xcode command line tools (`xcode-select --install`).
- Linux: included in `build-essential`.
- Windows: install it with `winget install ezwinports.make` (or `choco install make`, or `pacman -S make` in MSYS2). Run it from a **Developer PowerShell for Visual Studio** (or the MSYS2 MinGW shell) so CMake finds the compiler. With Visual Studio, the game ends up in `build\bin\Release\`; `make run` finds it there on its own.

`make run` starts the game from the project folder, which is where it looks for `assets/`.

The rest of this file describes the underlying CMake commands, for when you want more control.

## 3. Compile with CMake

Run these from the project folder (the one containing `CMakeLists.txt`):

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

The first build takes a few minutes because SDL3 is compiled from source. Later builds take a few seconds.

On Windows with Visual Studio, add `--config Release` to the second command:

```sh
cmake --build build --config Release
```

### Faster first build: reuse adlez's SDL3

If `adlez` has already been built next to this folder, you can reuse its SDL3 download:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    -DFETCHCONTENT_SOURCE_DIR_SDL3="$PWD/../adlez/build/_deps/sdl3-src"
cmake --build build -j
```

SDL3 still has to be compiled once for this project, but nothing is downloaded.

---

## 4. Run

```sh
./build/bin/MinMaxRPG
```

On Windows with Visual Studio: `build\bin\Release\MinMaxRPG.exe`.

The game looks for its `assets/` folder **in the current directory**. Run it from either:

- the project folder (as above), or
- the folder that holds the executable (the build creates an `assets` link or copy there).

If the tileset is not found, the game still runs, with flat colours for the dungeon background, and logs `tileset.png missing`.

### Where the save file is

There are 3 save slots, chosen from the title screen. The open slot saves automatically (after purchases, every 30 s, at the end of a run, when going back to the title and on quit). The files are `save_1.txt`, `save_2.txt`, `save_3.txt` (plus `settings.txt`, with the options and the last slot played) in:

| System | Folder |
|---|---|
| macOS | `~/Library/Application Support/MinMaxRPG/MinMaxRPG/` |
| Linux | `~/.local/share/MinMaxRPG/MinMaxRPG/` |
| Windows | `%APPDATA%\MinMaxRPG\MinMaxRPG\` |

Saves made before the game was renamed (in the old `incremental` folder) are copied to the MinMaxRPG folder the first time it starts; the old folder is left untouched as a backup.

`settings.txt` holds the options (music and sound volume from 0 to 10, fullscreen, screen shake, damage numbers, damage meter and its mode, auto-pick boons) and the last slot played. Delete it to reset the options.

To start a slot over, delete it from the Save slots screen (D, then the slot number twice). A save from the first version (`save.txt`) is moved to slot 1 automatically.

---

## 5. Tests and balancing tool

These build with the game and do not need SDL:

```sh
ctest --test-dir build                  # unit tests of the game rules
./build/bin/minmaxrpg_balance 30      # 30 automated runs: floor, time and gold per run
./build/bin/minmaxrpg_balance 30 7    # same, with random seed 7
```

On Windows with Visual Studio: `ctest --test-dir build -C Release`.

To build only the rules, tests and balancing tool (no SDL, compiles in seconds):

```sh
cmake -S . -B build-sim -DMMR_BUILD_GAME=OFF
cmake --build build-sim -j
```

---

## 6. Build options

Pass them to the first `cmake` command with `-D<option>=ON`.

| Option | Default | Effect |
|---|---|---|
| `MMR_BUILD_GAME` | ON | Build the SDL3 game executable |
| `MMR_BUILD_TESTS` | ON | Build `minmaxrpg_tests` and `minmaxrpg_balance` |
| `MMR_WERROR` | OFF | Treat compiler warnings as errors |
| `MMR_ENABLE_ASAN` | OFF | AddressSanitizer (memory errors), clang/gcc only |
| `MMR_ENABLE_UBSAN` | OFF | UndefinedBehaviorSanitizer, clang/gcc only |

A development build with every check enabled:

```sh
cmake -S . -B build-dev -DCMAKE_BUILD_TYPE=Debug \
    -DMMR_WERROR=ON -DMMR_ENABLE_ASAN=ON -DMMR_ENABLE_UBSAN=ON
cmake --build build-dev -j
./build-dev/bin/MinMaxRPG
```

---

## 7. Developer settings (environment variables)

| Variable | Effect |
|---|---|
| `MMR_DEBUG=1` | Enables **F1** (dev only, not a game key): adds gold and 5 skill points to every member |
| `MMR_SAVE_DIR=folder` | Keep the 3 save slots in this folder instead of the default one (keeps your real saves safe) |
| `MMR_DEMO=guild\|run\|boon\|results\|slots` | Skip the title and start in a prepared showcase state (full party, mid-game, in slot 1) |
| `MMR_SCREENSHOT=out.png` | Save the 320x180 frame to a PNG, then quit |
| `MMR_SCREENSHOT_FRAME=N` | Frame for `MMR_SCREENSHOT` (default 60) |
| `MMR_MOUSE=x,y` | Force the mouse position, in game pixels (to capture tooltips) |
| `MMR_CLICK=x,y,N[;x,y,N]` | Send real left clicks at window point (x, y) on frame N, through SDL's event queue (automated mouse tests) |
| `MMR_KEYS=key@N[;key@N]` | Press a key on frame N: `up`, `down`, `left`, `right`, `space`, `esc` (automated keyboard tests), e.g. `MMR_KEYS="down@5;space@9"` |

Example, playing with debug keys on a throwaway save:

```sh
mkdir -p /tmp/mmr-test && MMR_DEBUG=1 MMR_SAVE_DIR=/tmp/mmr-test ./build/bin/MinMaxRPG
```

`MMR_DEMO` overwrites slot 1, so combine it with `MMR_SAVE_DIR`.

---

## 8. Troubleshooting

| Problem | Fix |
|---|---|
| `CMake 3.20 or higher is required` | Update CMake (`brew upgrade cmake`) |
| First configure fails while fetching SDL3 or stb | Check internet access and that `git` is on your PATH, then delete `build/` and configure again |
| Linux: configure stops on a missing X11 / Wayland / audio dependency | Install the packages listed in section 1 |
| The window opens but the background is plain colour | The game was started outside the project folder: run it from the project folder or from `build/bin/` |
| No sound or music | Check the volumes in **Options**. If no audio device is available the game runs silent and logs `Audio unavailable` |
| Want a clean rebuild | `make distclean`, or delete the `build/` folder, then run `make` (or both commands from section 3) again |
| `make: command not found` (Windows) | Install make (section 2) or use the CMake commands of section 3 |
