# Rendering Specification

## Purpose
How the game looks: pixel-perfect output, sprites, font and the battle scene. Implemented in `src/platform/renderer.c`, `src/gfx/` and `src/app/combat_view.c`.

## Requirements

### Requirement: Pixel-perfect output
The game SHALL draw into a fixed 320x180 target, presented with the largest integer scale that fits the window, letterboxed, with nearest-neighbour filtering. The window SHALL open at x4 (1280x720) and be resizable; fullscreen is an option.

#### Scenario: Odd window size
- WHEN the window is 1500x900
- THEN the game is drawn at x4 (1280x720), centred with black bars

### Requirement: Fixed timestep
The simulation SHALL advance in fixed 1/60 s steps (at most 5 per frame, to avoid the spiral of death); rendering SHALL be VSYNC-paced. Game speed x2 / x4 SHALL run 2 / 4 sim steps per update.

#### Scenario: Speed x4
- WHEN the player sets the game speed to x4
- THEN the sim advances 4 steps per update and the fight plays four times faster

### Requirement: Art as data
Characters, foes, icons and the font SHALL be string art in the source (`src/gfx/art_data.c`, `src/gfx/font_glyphs.inc`), turned into textures at startup, using the adlez palette with dark outlines. Sprites SHALL be 16x16 (icons 8x8) and face right; foes are drawn mirrored, bosses at x2 with a crown.

#### Scenario: Editing a sprite
- WHEN a developer changes characters in the string art of a sprite and rebuilds
- THEN the new pixels appear in game with no asset file involved

### Requirement: Tileset
The dungeon backdrop SHALL use the adlez tileset (`assets/sprites/tileset.png`). If it is missing, the game SHALL still run with flat colours.

#### Scenario: Missing tileset
- WHEN assets/sprites/tileset.png is absent
- THEN the game runs with flat-colour walls and floor and logs that the tileset is missing

### Requirement: Font
The font SHALL be 5x8 pixels, advancing 6 px per character with 9 px lines, drawn with a 1 px drop shadow; titles MAY be drawn at an integer scale.

#### Scenario: Readable text over the scene
- WHEN text is drawn over the battle scene
- THEN it has a 1 px dark drop shadow

### Requirement: Battle scene
The scene SHALL show the party on the left facing right (Warrior in front) and up to 4 foes on the right, each with an HP bar (and shield bar for members), foe status pips (Burn, Bleed, Chill, Mark) and a Blessing icon on blessed members.

#### Scenario: Burning foe
- WHEN a foe is Burning and Marked
- THEN two status pips in the Burn and Mark colours show under its HP bar

### Requirement: Combat feedback
Sim events SHALL drive the feedback: floating numbers (damage, crits in yellow with "!", healing, gold, level ups), attack lunges, hit flashes, particles, screen shake on crits, boss kills and deaths, and banners (floor start, boss, member falls, relic found, member joins, run over). Screen shake and the damage and healing numbers SHALL follow their Options toggles.

#### Scenario: Critical hit
- WHEN a member lands a crit
- THEN a yellow number ending in "!" floats up, particles burst and the screen shakes slightly

### Requirement: UI style
Windows SHALL be blue gradient panels with a light frame (Secret of Mana style); buttons SHALL be wood-coloured slabs with a light top edge, darker when pressed, grey when disabled.

#### Scenario: Disabled button
- WHEN a button cannot be used
- THEN it is drawn grey with dim text
