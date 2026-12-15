# MinMaxRPG

A party-based incremental game in SNES-style pixel art: build a guild of four adventurers, watch them auto-fight through dungeon floors, draft boons between floors, and compound skill trees, gear and relics into exponential growth.

This folder holds two things:

- **The prototype** (v0.1): C11 + SDL3, built on the same foundations as `adlez`.
- **The specifications** under `openspec/`, in [OpenSpec](https://github.com/Fission-AI/OpenSpec) format.

---

## Quick play

Never used a terminal or GitHub before? Follow these steps exactly.

### 1. Install the tools

**macOS:** open Terminal (search "Terminal" in Spotlight) and type:

```sh
xcode-select --install
```

Click "Install" when prompted. This gives you `git`, a C compiler and `make`. Then install CMake, either with [Homebrew](https://brew.sh) (`brew install cmake`) or from [cmake.org](https://cmake.org/download/).

**Linux (Ubuntu/Debian):** open a terminal and type:

```sh
sudo apt update && sudo apt install git build-essential cmake \
    libasound2-dev libpulse-dev libx11-dev libxext-dev libxrandr-dev \
    libxcursor-dev libxfixes-dev libxi-dev libxss-dev libxkbcommon-dev \
    libwayland-dev libdecor-0-dev libgl1-mesa-dev libdrm-dev libgbm-dev
```

**Windows:** install [git](https://git-scm.com/download/win), [CMake](https://cmake.org/download/) and [Visual Studio](https://visualstudio.microsoft.com/) with the "Desktop development with C++" workload, then `make` with `winget install ezwinports.make`. Open a **Developer PowerShell for Visual Studio** for step 2, and type `make run` instead of `./play.sh`.

### 2. Download and play

```sh
git clone https://github.com/guillaume-morin/mixmaxrpg.git
cd mixmaxrpg
./play.sh
```

That's it. The script gets the latest code, builds, and starts the game. The first build downloads and compiles SDL3, so it takes a few minutes; later starts take seconds.

Your saves live outside this folder and are never affected by updates (see [INSTALL.md](INSTALL.md#where-the-save-file-is) for the exact place).

### 3. Update

From now on, just run `./play.sh` from inside the `mixmaxrpg` folder.

---

## Prototype

### Build and run

Full instructions for macOS, Linux and Windows, build options and troubleshooting: **[INSTALL.md](INSTALL.md)**.

```sh
brew install cmake          # once (macOS)
make run                    # build, then start the game
```

To reuse the SDL3 checkout already downloaded by adlez: `make run CMAKE_FLAGS="-DFETCHCONTENT_SOURCE_DIR_SDL3=$PWD/../adlez/build/_deps/sdl3-src"`.

`make help` lists the other targets (`make`, `make test`, `make balance`, `make music`, `make debug`, `make sim`, `make clean`, `make distclean`). The Makefile only wraps CMake, so the plain CMake commands still work:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/bin/MinMaxRPG
```

The first build compiles SDL3 from source, which takes a few minutes. Later builds take seconds. To reuse the SDL checkout already downloaded by adlez and skip the download:

```sh
cmake -S . -B build -DFETCHCONTENT_SOURCE_DIR_SDL3="$PWD/../adlez/build/_deps/sdl3-src"
```

Run the game from the repo root or from `build/bin/` (it finds `assets/` in both). Saves are kept in `~/Library/Application Support/MinMaxRPG/MinMaxRPG/` (`save_1.txt` to `save_3.txt`). Saves from before the rename (in `.../incremental/incremental/`) are copied there automatically on first launch.

### Tests and balancing

```sh
ctest --test-dir build                 # sim unit tests (no SDL needed)
./build/bin/minmaxrpg_balance 30     # 30 automated runs, prints pacing per run
```

To build only the rules and the tools (fast, no SDL): `-DMMR_BUILD_GAME=OFF`.

### How to play

1. **Title screen**: **Play** opens the 3 save slots (continue one, start a new game in an empty one, or delete one). **Options** sets music volume, sound volume, fullscreen, screen shake, damage numbers, the damage meter and auto-pick boons.
2. **Guild**: pick a member on the left. Click skill nodes to spend skill points (1 per level). Buy weapon and armor upgrades with gold. Then **Start run**.
3. **Run**: the party fights on its own. Turn on the **damage meter** in Options to see each member's damage, healing or absorbs per second in the corner (press its header to switch). Every floor is 3 waves plus a boss. After each boss, **choose 1 of 3 boons**: they last for the run and multiply together (or turn on **Auto-pick boons** in Options to take one at random and let the run go on alone).
4. The run ends when the party wipes or you **Retreat**. Gold, XP and relics are always kept; only boons are lost.
5. New members join when the party first reaches a floor: Priest at 2, Mage at 4, Rogue at 7.

The game uses only three kinds of keys (or a gamepad: d-pad, South button, East button):

| Key | Action |
|---|---|
| Arrows | Move the focus (gold frame) to the nearest button in that direction |
| Space / Enter | Press the focused button |
| Esc | Back: guild or slot screen to the title, title to quit. During a run, Esc twice ends the run |

Everything is a button you can reach: party members, skills, gear upgrades, Reset, Start run, game speed, Retreat (press it twice), boon cards, the damage meter header, save slots and their Delete button (twice), the option controls. Relics and party cards can be focused too, to read their tooltip: the focused element always shows its tooltip. The first arrow press only shows the focus; the next ones move it.

The mouse works everywhere as well: clicking presses a button, hovering shows tooltips and moves the focus. The window close button quits from anywhere (and saves).


Dev only: `MMR_DEBUG=1 ./build/bin/MinMaxRPG` enables **F1** (adds gold and skill points). Other dev hooks (`MMR_DEMO`, `MMR_SAVE_DIR`, `MMR_SCREENSHOT`, `MMR_CLICK`, `MMR_KEYS`) are listed in INSTALL.md.

### What is in v0.1

- 4 classes, each with a 3-branch skill tree (6 skills, 5 ranks)
- 9 tags with real combat rules: Taunt, Shield, Burn, Chill, Bleed, Crit, Heal, Blessing, Mark
- 4 enemies and 4 bosses, scaling exponentially with depth, plus an enrage timer so fights can't stall
- 16 boons (draft 1 of 3, rares included) and 8 relics (boss drops, permanent)
- Light gear (weapon and armor), levels, autosave
- Title screen and 3 save slots (with summary: floor, gold, runs, relics, play time, last saved)
- Options: music volume, sound volume, fullscreen, screen shake, damage numbers, damage meter, auto-pick boons (saved in `settings.txt`)
- Original chiptune soundtrack: 4 looping songs (title, guild, battle, boss), written as text in `src/sound/music_data.c` and synthesised at startup. `make music` exports them as WAV files
- Not yet: guild prestige, meta perks, offline progress, music, settings menu

### Code structure

See **[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)**. In short:

```
src/platform/   SDL3 layer ported from adlez (renderer, input+mouse, audio, fx, sprite)
src/gfx/        font, sprites (string art), palette
src/sound/      songs as text + chiptune synthesizer (pure C, no SDL, tested)
src/ui/         immediate-mode widgets + keyboard focus navigation
src/app/        screens, combat scene, orchestration, saving
src/sim/        game rules: pure C, no SDL, unit-tested
src/sim/data/   content tables (classes, skills, enemies, boons, relics)
src/sim/balance.h   every tuning number in one place
```

The rule: the sim (`src/sim/`) never depends on SDL or on the presentation. It is a separate library, tested headless.

The dungeon tileset (`assets/sprites/tileset.png`) comes from adlez.

---

## Specifications

The specifications follow the OpenSpec layout: they describe what the game does today, as requirements (SHALL) with WHEN / THEN scenarios.

| File | Covers |
|---|---|
| `openspec/project.md` | Vision, design pillars, tech stack, architecture, conventions, open questions |
| `openspec/specs/party/spec.md` | The four classes, their kits and recruitment |
| `openspec/specs/combat/spec.md` | Auto-battle, targeting, damage pipeline, statuses, enrage, relic drops |
| `openspec/specs/runs/spec.md` | Floors, waves, bosses, scaling, boon draft, ending a run |
| `openspec/specs/progression/spec.md` | Levels, skill trees, gear, relics, stacking rule, number display |
| `openspec/specs/save-system/spec.md` | Save slots, format, autosave, settings, migration |
| `openspec/specs/screens/spec.md` | Screen flow and the content of every screen |
| `openspec/specs/input-navigation/spec.md` | Arrows / Space / Esc focus navigation, mouse |
| `openspec/specs/rendering/spec.md` | Pixel-perfect output, art as data, battle scene, feedback |
| `openspec/specs/audio/spec.md` | Soundtrack as data, synthesizer, mixing, volume |
| `openspec/specs/tooling/spec.md` | Build, Makefile, tests, balance tool, dev hooks |

To change the game, update the matching spec in the same change, so the specs stay the source of truth.
