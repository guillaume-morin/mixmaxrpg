# Project Context

## Purpose
MinMaxRPG: an active-optimization incremental game. The player builds and tunes a fantasy party of four adventurers, watches it auto-fight through dungeon floors in a live SNES-style pixel scene (Zelda: A Link to the Past, Secret of Mana), drafts boons between floors, and compounds skill trees, gear and relics into exponential growth. Desktop release (Steam and/or itch.io). Current state: playable prototype v0.1.

## Design Pillars
1. **The party is the puzzle**: optimizing the group, its skills and their synergies is the core decision space.
2. **Exponential through synergies**: growth is exponential mainly because skills, boons and relics multiply each other; discovering combos is the reward. It shows in the scene, not only in numbers.
3. **Medium complexity**: deeper than Magic Archery, much lighter than Lootun. Every system must earn its place.
4. **Decisions, not buckets**: no Wizard Tower-style "fill the bar, wait, spend" management. Combat is automatic; the decisions are what to bring, what to build and what to draft.

Inspirations: Wizard Tower (magic flavor; avoid its bucket-filling), Lootun (optimization depth; avoid its complexity), Magic Archery (readability; avoid its simplicity).

## Tech Stack
- C11, no globals; each module owns a state struct passed as first argument.
- SDL3 3.4.8 (static, CMake FetchContent), stb_image / stb_image_write.
- CMake 3.20+, with a cross-platform `Makefile` wrapper (macOS, Linux, Windows).
- Graphics, font and music are data written in the source (string art, note text); the only asset file is the dungeon tileset from adlez.

## Architecture
Layers, dependencies pointing down only:
- `app/` screens, combat view, orchestration, saving
- `ui/` immediate-mode widgets and keyboard focus
- `gfx/` font, sprites, palette
- `platform/` SDL3 window, input, audio, fx (ported from adlez)
- `sim/` game rules: pure C, no SDL, own static library, unit-tested
- `sound/` songs + chiptune synth: pure C, no SDL, own static library, unit-tested

The sim talks to the presentation only through its event queue; the presentation changes game state only through `sim_*` commands. Details: `docs/ARCHITECTURE.md`.

## Conventions
- Strict warnings (`-Wall -Wextra -Wpedantic -Wshadow -Wstrict-prototypes -Wmissing-prototypes ...`); options `MMR_WERROR`, `MMR_ENABLE_ASAN`, `MMR_ENABLE_UBSAN`, `MMR_BUILD_GAME`, `MMR_BUILD_TESTS`.
- Fixed 60 Hz simulation, VSYNC rendering, internal resolution 320x180, 16x16 sprites and tiles.
- Every tuning number lives in `src/sim/balance.h`; content lives in tables in `src/sim/data/` (append only: indices are saved).
- Module prefix on every public function; file header comment explains why the module exists.

## Domain Context
- Party: Warrior, Priest, Mage, Rogue (one each), classic tank / healer / damage roles.
- Run: dungeon floors of 3 waves + a boss; boons drafted after each boss; the run ends on wipe or retreat.
- Guild: persistent progression (gold, levels, skill trees, gear, relics), saved in 3 slots.
- Tags: Taunt, Shield, Burn, Chill, Bleed, Crit, Heal, Blessing, Mark. Synergies come from tags multiplying across sources.

## Capabilities
See `openspec/specs/`: party, combat, runs, progression, save-system, screens, input-navigation, rendering, audio, tooling.

## Out of Scope (current state)
No guild prestige and meta perks yet, no offline progress, no gamepad-specific UI, no narrative, no localization.

## Open Questions
- Validate the class kits, tags, unlock floors (2 / 4 / 7), boons and relics: they started as proposals and are placeholders.
- Prestige: what exactly resets, what the meta currency buys, when it unlocks (the balance tool shows a wall around floor 20-23 after about 2.5 h).
- Runs always restart at floor 1: add checkpoints or a "start at floor N" unlock?
- Target run length (late runs last 10-15 min at x1) and whether the enrage rule stays.
- Resources: is gold + XP enough, or should mana become a separate resource?
- Should combat ever take an active input (e.g. one ability), or stay fully automatic?
- Respec is free in the prototype: keep it free or give it a cost?
- The game's unique hook.
- Monetization, target length to finish.
