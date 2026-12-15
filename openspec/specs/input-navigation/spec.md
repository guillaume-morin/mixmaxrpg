# Input and Navigation Specification

## Purpose
How the player drives the UI: mouse, or keyboard and gamepad through a focus. Implemented in `src/platform/input.c` and `src/ui/ui.c`.

## Requirements

### Requirement: Only three kinds of keys
The keyboard SHALL use only the arrows (move focus), Space / Enter (press the focused element) and Esc (back). There SHALL be no other key bindings. A gamepad SHALL map d-pad to arrows, South to Space and East to Esc. (F1 exists only for development, with `MMR_DEBUG=1`.)

#### Scenario: Unbound key
- WHEN the player presses a letter or number key
- THEN nothing happens

### Requirement: Focus
Every clickable element (buttons, party members, skills, gear upgrades, boon cards, save slots) SHALL be able to take the focus; party cards and relics SHALL be focusable to read their tooltip. While the keyboard is in use, the focused element SHALL be drawn with a pulsing gold frame and SHALL show its tooltip. The first arrow press SHALL only reveal the focus.

#### Scenario: Keyboard tooltip
- WHEN the focus lands on a skill with the keyboard
- THEN the skill shows its gold focus frame and its tooltip next to it

### Requirement: Spatial navigation
An arrow SHALL move the focus to the nearest focusable element in that direction, preferring elements in a cone around the direction and those aligned with the current one; if none lies in the cone, the nearest element in that half of the screen SHALL be chosen. The focus SHALL NOT wrap around.

#### Scenario: Buying armor with the keyboard
- WHEN the player moves the focus to the Priest, presses Space, moves to the armor upgrade and presses Space
- THEN the Priest is selected, then their armor is upgraded and the gold is spent

### Requirement: Default focus
When the focused element disappears (screen change), the focus SHALL go to the screen's main action: Play, the last played slot (or slot 1), Back (options), Start run, game speed (run), the first boon card, Back to guild.

#### Scenario: Opening the guild
- WHEN the player enters the guild screen
- THEN the focus is on Start run

### Requirement: Mouse
Clicking SHALL press an element; hovering SHALL show its tooltip and move the focus to it, so mouse and keyboard can be mixed. A click whose press and release arrive in the same frame SHALL still count. Mouse coordinates SHALL map to game pixels through the integer scale and letterbox, HiDPI included.

#### Scenario: Quick trackpad tap
- WHEN the button press and release arrive within the same frame
- THEN the click still presses the element under the pointer

### Requirement: Modals
While the boon draft is open, only its cards SHALL receive clicks and focus.

#### Scenario: Draft open
- WHEN the boon draft is open and the player clicks the Retreat button behind it
- THEN nothing happens, and arrows only move between the three boon cards
