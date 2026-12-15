# Runs Specification

## Purpose
The structure of a dungeon run: floors, waves, bosses, the boon draft, and how a run ends. Implemented in `src/sim/sim.c`.

## Requirements

### Requirement: Run structure
A run SHALL start at floor 1, wave 1, with every recruited member at full HP. Each floor SHALL have 4 waves; wave 4 is the boss wave. After a wave is cleared, the next one SHALL start 0.9 s later.

#### Scenario: Starting a run
- WHEN the player starts a run
- THEN it begins at floor 1, wave 1, with every recruited member at full HP

### Requirement: Wave composition
- Regular waves SHALL contain 1 + (floor + wave - 2) / 2 foes (integer division), at most 4.
- Foe types SHALL be drawn from the first min(4, 2 + (floor - 1) / 2) of: Slime, Bat, Goblin, Skeleton.
- A boss wave SHALL contain the floor's boss (cycling Slime King, Bat Matriarch, Goblin Chief, Bone Lord) plus (floor - 1) / 2 regular foes, at most 3.

#### Scenario: Early floor
- WHEN wave 1 of floor 1 starts
- THEN it contains one Slime or Bat

### Requirement: Depth scaling
Depth SHALL count waves started in the run, from 0. Foe HP SHALL scale by 1.14^depth, attack by 1.10^depth, gold and XP by 1.13^depth. Bosses SHALL have x7 HP, x1.8 attack and x6 rewards.

#### Scenario: Floor 2 boss
- WHEN the boss of floor 2 spawns (depth 7)
- THEN it has 7 x 1.14^7 times its base HP

### Requirement: Floor clear
When a boss wave is cleared, the run SHALL: advance to the next floor, update the best floor (and recruit members, see party), revive fallen members at 30% HP, heal living members by 35% of max HP, then offer the boon draft.

#### Scenario: Fallen member
- WHEN a member fell during the floor
- THEN it is revived at 30% HP before the draft

### Requirement: Boon draft
The draft SHALL offer 3 distinct boons; rare boons SHALL be offered about a third as often as common ones. The run SHALL pause until one is picked. The picked boon SHALL apply to the whole party for the rest of the run, and each pick SHALL be its own multiplicative source (see progression).

#### Scenario: Picking a boon
- WHEN the player picks a boon
- THEN every member's stats are recomputed keeping their HP ratio, and wave 1 of the next floor starts

### Requirement: Ending a run
A run SHALL end when every member has fallen (wipe) or when the player retreats (allowed while fighting, between waves or during the draft). Gold, XP and relics earned SHALL already be kept; only boons are lost. A run in progress SHALL NOT be saved.

#### Scenario: Wipe
- WHEN the last living member falls
- THEN the run ends, earned gold, XP and relics stay with the guild, and the boons are lost

### Requirement: No shopping during a run
Ranking skills and buying gear SHALL only be possible between runs.

#### Scenario: Buying mid-run
- WHEN a run is in progress
- THEN skills and gear cannot be bought

### Requirement: Content
The game SHALL ship 16 boons (10 common, 6 rare) and 8 relics, defined in `src/sim/data/loot.c`.

#### Scenario: Content tables
- WHEN the game starts
- THEN 16 boons and 8 relics are available
