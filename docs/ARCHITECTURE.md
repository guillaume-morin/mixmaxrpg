# MinMaxRPG architecture — prototype v0.1

Pure C11 + SDL3, same foundations as **adlez** (fixed 320×180 pixel-perfect target, 60 Hz fixed timestep, action-based input, procedural art). The game on top is completely different, so only the platform layer is shared; everything else is new.

## Layers and the one rule

```
            main.c
              │
            app/            screens, combat view, orchestration
           ╱    ╲
         ui/     sim/       ui: immediate-mode widgets   sim: game rules (pure C)
          │      sound/     songs + chiptune synth (pure C)
          │
         gfx/               font, sprites (string art), palette
          │
       platform/            SDL3: window/renderer, input, audio, fx, sprite  (from adlez)
```

**Dependencies only point down.** In particular:

- `sim/` includes nothing outside `sim/` and the C standard library. **No SDL.** CMake enforces it: `minmaxrpg_sim` is a separate static library that does not link SDL, and the tests and the balance tool link only that library.
- The sim never calls the presentation. It talks outward through one channel: the **event queue** (`sim/events.h`). The view drains it to spawn floating numbers, flashes, particles, banners and sounds.
- The presentation changes game state **only through `sim_*` commands** (`sim/sim.h`). Each command checks its own preconditions and returns `false` when the action is not allowed, so UI code can call them directly from a button.

Why it matters: rules can be unit-tested and balanced headless, replays are deterministic from a seed, and the art/UI can be rewritten without touching the economy.

## Folder map

| Path | Role |
|---|---|
| `Makefile` | Cross-platform wrapper around CMake: `make`, `make run`, `make test`, `make help` |
| `src/main.c` | SDL init/shutdown, fixed-timestep loop, screenshot hook |
| `src/platform/` | Ported from adlez: `renderer` (+ mouse → internal pixel mapping), `input` (+ mouse, game-specific actions), `audio` (+ throttled play), `sprite`, `fx`, `stb_impl` |
| `src/gfx/` | `font` (5×8 bitmap font from string art), `art` + `art_data` (sprites as string art, adlez tileset), `palette` (named colours) |
| `src/ui/` | Immediate-mode widgets: button, panel, bar, text, tooltip, modal, and keyboard focus (spatial navigation) |
| `src/app/` | `app` (orchestrator, saving, sounds, music choice, screen flow), `slots` (3 save slots), `settings` (options file), `screen_options`, `combat_view` (live scene), `damage_meter` (per-member meter, fed by sim events), `screen_menu`, `screen_slots`, `screen_guild`, `screen_run`, `screen_results` |
| `src/sim/` | Game rules: `sim` (facade, phases), `combat`, `stats`, `guild`, `save`, `events`, `rng`, `num`, `balance.h` (all tuning knobs) |
| `src/sound/` | `music` (song text parser + validator + chiptune synth), `music_data` (the 4 songs as text). Pure C, no SDL, own library `minmaxrpg_sound` |
| `src/sim/data/` | Content tables: `classes.c` (classes + skill trees), `enemies.c`, `loot.c` (boons + relics) |
| `tests/test_sim.c` | Unit tests for the sim (no framework, `ctest`) |
| `tools/balance.c` | Headless pacing simulator |
| `assets/sprites/tileset.png` | The adlez tileset (dungeon backdrop). Optional: flat colours if missing |

## Data vs rules vs tuning

| Change you want | Where |
|---|---|
| A new boon, relic, enemy, skill | Add a row in `src/sim/data/*.c` — no new code |
| A number (growth rate, boss HP, enrage…) | `src/sim/balance.h` |
| A new *kind* of effect or a new rule | `src/sim/types.h` (`EffectKind`), `stats.c`, `combat.c` |
| A sprite or a glyph | Edit the string art in `src/gfx/art_data.c` / `font_glyphs.inc` |
| A song or a melody | Edit the note text in `src/sound/music_data.c`; `make test` checks every bar, `make music` exports WAVs to listen to |

Content is referenced by **index** from runtime state and save files: append to tables, don't reorder them.

## The stacking rule (exponential through synergies)

Implemented in `sim/stats.c`:

- A **source** is: the member's skill tree, each gear slot, each owned relic, each boon picked this run.
- Within a source, values on the same stat **add** (5 ranks × 10% = +50%).
- Across sources, multiplier stats **multiply** (two +20% boons = ×1.44).
- Chances (crit, tag chances) and crit damage always add. A tag chance above 100% gives extra stacks.
- A party-wide tag chance only counts for classes whose action can apply that tag (`ClassDef.applies`).

## Frame lifecycle

```
main loop
  input_update                      once per frame
  app_update(1/60) × N              fixed step
     sim_tick × speed (1, 2 or 4)   rules
     drain events → combat_view     feedback + sound cues
     autosave timer, screen switch
  app_frame                         once per frame
     ui_begin_frame (mouse → internal pixels)
     screen_*_frame                 draws AND handles its widgets
     ui_end_frame (tooltip on top)
  renderer_end_frame                integer scale + letterbox + present
```

## Run state machine (`sim/sim.c`)

```
IDLE ─start─▶ FIGHTING ─foes dead─▶ WAVE_CLEAR ─delay─┬─▶ next wave (FIGHTING)
                 │                                   └─▶ boss wave: floor clear
                 │                                         heal, revive, unlocks
                 │                                         ─▶ BOON_PICK ─pick─▶ FIGHTING
                 └─wipe / retreat─▶ OVER ─leave─▶ IDLE
```

Gold, XP and relics go to the Guild **the moment they are earned**, so ending a run never loses them. Only boons are lost.

## Screens

```
MENU ──Play──▶ SLOTS ──pick──▶ GUILD ◀──▶ RUN ──▶ RESULTS
  │
  └──Options──▶ OPTIONS
  ▲                               │               │          │
  └────────────── Esc ────────────┴──── Esc ──────┴─ Esc×2 ──┘
```

Esc always goes back up one level, saving on the way; it quits only from the title. The window close button quits from anywhere (and saves).

## Keyboard: focus instead of key bindings

The only keys are the arrows, Space and Esc. `ui/ui.c` gives the UI a focus:

- every clickable widget registers its rect each frame (`ui_clicked`, used by `ui_button` and by cards); `ui_focusable` adds tooltip-only targets (party cards, relics);
- an arrow moves the focus to the nearest widget of the previous frame in that direction (within a cone, with a fallback so it never gets stuck);
- Space activates the focused widget through the same path as a click, so screens never check keys for their buttons;
- a widget is identified by its rect (layouts are fixed); when the focused rect disappears, focus goes to the screen's `ui_prefer_focus` widget (Play, Start run, first boon…) or the first one;
- while the keyboard is in use, the focus is drawn as a pulsing gold frame and its tooltip is shown next to it; moving the mouse switches back (hover moves the focus too).

Only `Esc` (back) is handled by the screens themselves.

## Music

Songs are text (`src/sound/music_data.c`): one string per channel, `NOTE/LENGTH` tokens in 16th notes, `|` between bars. `sound/music.c` validates them (16 steps per bar, same bar count on every channel) and synthesises them with four classic voices: two pulse waves, a triangle bass and noise drums, through a gentle low-pass, normalised to the same loudness. Each song is rendered once at startup and looped seamlessly.

`platform/audio.c` plays music on a second SDL audio stream (sound effects keep the first), topping it up every tick. `app.c` picks the song from the screen: title (menus), guild (guild and results), battle, boss (boss waves).

## Saving

`sim/save.c` writes one Guild as a small text file (`key values…` per line, versioned, unknown keys ignored, written to `.tmp` then renamed). It stays pure C: the caller passes the current time.

`app/slots.c` owns the three slots: `save_1.txt` … `save_3.txt` plus `settings.txt` (`last_slot N`, used by Continue), in SDL's pref path (`~/Library/Application Support/MinMaxRPG/MinMaxRPG/` on macOS) or `$MMR_SAVE_DIR`. Saves from the old `incremental` pref folder are copied over once, and a v0.1 `save.txt` is moved to slot 1. The save header is `minmaxrpg-save N`; the old `incremental-save N` header still loads. An unreadable file is shown as "Unreadable" and never overwritten: the player must delete it first. The run in progress is not saved.

## Conventions (same as adlez)

- No globals, no mutable statics. Every module takes its state struct as the first argument.
- Module prefix on every public function (`sim_`, `guild_`, `ui_`, `font_`…).
- Strict warnings (`-Wall -Wextra -Wpedantic -Wshadow …`), `MMR_WERROR`, `MMR_ENABLE_ASAN`, `MMR_ENABLE_UBSAN`.
- File header comment explains *why* the module exists and how it fits.
