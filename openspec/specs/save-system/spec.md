# Save System Specification

## Purpose
Three save slots and the options file. Implemented in `src/sim/save.c` (format, pure C) and `src/app/slots.c`, `src/app/settings.c` (files on disk).

## Requirements

### Requirement: Location
Saves SHALL live in SDL's per-user folder: `~/Library/Application Support/MinMaxRPG/MinMaxRPG/` on macOS, `~/.local/share/MinMaxRPG/MinMaxRPG/` on Linux, `%APPDATA%\MinMaxRPG\MinMaxRPG\` on Windows, or in `$MMR_SAVE_DIR` when set.

#### Scenario: Custom folder
- WHEN MMR_SAVE_DIR is set to a folder
- THEN slots and settings are read from and written to that folder

### Requirement: Three slots
The game SHALL offer 3 slots, files `save_1.txt` to `save_3.txt`, each holding one guild. An empty slot SHALL start a new game when opened; opening a slot SHALL create its file at once.

#### Scenario: New game
- WHEN the player opens an empty slot
- THEN a new guild starts with the Warrior and its save file is created

### Requirement: Save format
A save SHALL be a text file of `key values` lines starting with `minmaxrpg-save <version>`. Unknown keys SHALL be ignored and missing keys SHALL keep their defaults, so adding a field never breaks old saves. Saves SHALL store gold, lifetime gold, best floor, runs, relics, play time, last saved time, and per member: recruited, level, XP, skill points, gear levels, skill ranks.

#### Scenario: Older save
- WHEN a save lacks a key added in a later version
- THEN it loads, and that value takes its default

### Requirement: Safe writes
A save SHALL be written to a `.tmp` file then renamed over the old one, so a crash never corrupts the previous save.

#### Scenario: Crash while saving
- WHEN the game stops in the middle of a save
- THEN the previous save file is intact

### Requirement: Unreadable saves are never overwritten
A slot whose file cannot be read SHALL be shown as "Unreadable", SHALL NOT be opened, and SHALL only be reusable after the player deletes it.

#### Scenario: Corrupted slot
- WHEN a slot file cannot be parsed
- THEN the slot shows "Unreadable", cannot be opened and is left untouched until deleted

### Requirement: Autosave
The open slot SHALL be saved 1 s after any purchase, every 30 s while playing (gold and XP are credited during runs), at the end of a run, when returning to the title and on quit.

#### Scenario: Purchase
- WHEN the player buys an upgrade
- THEN the slot is saved about 1 s later

### Requirement: Deleting a slot
Deleting a slot SHALL require two presses (Delete, then "Sure?") and SHALL remove its file.

#### Scenario: Single press
- WHEN the player presses Delete once
- THEN the button reads "Sure?" and nothing is deleted yet

### Requirement: Settings
`settings.txt` SHALL store the last slot played (highlighted on the slot screen), music volume and sound volume (0-10, defaults 6 and 8), fullscreen (default off), screen shake (default on), damage numbers (default on), damage meter (default off), auto-pick boons (default off) and the damage meter mode (default damage). Missing keys SHALL take their default, so older files still load.

#### Scenario: Volume change
- WHEN the player changes the music volume
- THEN settings.txt is updated immediately

### Requirement: Migration
- Saves written before the rename (header `incremental-save`) SHALL still load.
- At first launch, if the MinMaxRPG folder is empty, files from the old `incremental` pref folder SHALL be copied over; the old folder SHALL be kept as a backup.
- A v0.1 single `save.txt` SHALL be moved to slot 1 if slot 1 is free.

#### Scenario: First launch after the rename
- WHEN the MinMaxRPG folder is empty and the old incremental folder has saves
- THEN the saves are copied over and appear in their slots
