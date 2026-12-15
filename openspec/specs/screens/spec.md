# Screens Specification

## Purpose
The screens and the flow between them. Implemented in `src/app/screen_*.c` and `src/app/app.c`.

## Requirements

### Requirement: Screen flow
The game SHALL start on the title screen. Flow: Title -> Play (slot screen) -> Guild <-> Run -> Results -> Guild; Title -> Options. Esc SHALL go back one level, saving on the way; it SHALL quit only from the title. The window close button SHALL quit from anywhere and save the open slot.

#### Scenario: Leaving a run with Esc
- WHEN the player presses Esc during a run
- THEN a toast asks to press Esc again; a second press within 2 s ends the run and returns to the title

### Requirement: Title screen
The title SHALL show the game name, the idle party, and three buttons: Play, Options, Quit.

#### Scenario: Quit from the title
- WHEN the player selects Quit or presses Esc on the title
- THEN the game closes

### Requirement: Slot screen
Each slot SHALL show either "Empty / New game", "Unreadable", or a summary: recruited members, best floor, gold, runs, relics, play time and last saved date. The last slot played SHALL be highlighted. Filled and unreadable slots SHALL have a Delete button.

#### Scenario: Filled slot
- WHEN slot 1 holds a save
- THEN its card shows the recruited members, best floor, gold, runs, relics, play time and last saved date

### Requirement: Options screen
Options SHALL provide music volume and sound volume (0-10, with - and + buttons) and a fullscreen toggle, applied and saved immediately.

#### Scenario: Fullscreen
- WHEN the player presses the fullscreen toggle
- THEN the window switches to fullscreen and the setting is saved

### Requirement: Guild screen
The guild screen SHALL show: the four members (locked ones with their unlock floor), the selected member's level, XP, skill points and stats, its skill tree (ranks, locks, "+1" when rankable), weapon and armor upgrades with their costs, owned relics, and a Start run button.

#### Scenario: Locked member
- WHEN the Mage is not recruited yet
- THEN its entry shows a lock and "Floor 4"

### Requirement: Run screen
The run screen SHALL show the live battle scene, the floor and wave (or BOSS), boons taken (listed in a tooltip), gold, a game speed button (x1 / x2 / x4) and a Retreat button needing two presses. Party cards SHALL show each member's level, HP, shield, XP and damage or healing.

#### Scenario: Retreat
- WHEN the player presses Retreat
- THEN the button reads "Sure?", and a second press ends the run

### Requirement: Boon draft
After each boss, a modal SHALL show the 3 offered boons (icon, name, rarity, description); everything else SHALL be blocked until one is picked.

#### Scenario: Draft
- WHEN a boss wave is cleared
- THEN the draft shows three boons and the fight waits for a choice

### Requirement: Results screen
1.2 s after a run ends, a summary SHALL show: wiped or retreated, floor reached, best floor, foes defeated, gold, XP, levels gained, relics found, time, and unspent skill points.

#### Scenario: After a wipe
- WHEN the party is wiped out
- THEN about 1.2 s later the results show "Party wiped out" and the run summary

### Requirement: Tooltips
Every member, skill, gear upgrade, relic, boon list and main button SHALL have a tooltip, shown on mouse hover or on keyboard focus.

#### Scenario: Skill tooltip
- WHEN the player hovers or focuses a skill
- THEN its description, rank and any reason it cannot be ranked are shown
