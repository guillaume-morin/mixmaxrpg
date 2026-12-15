# Progression Specification

## Purpose
What persists between runs (the guild) and how it turns into effective stats. Implemented in `src/sim/guild.c` and `src/sim/stats.c`; every number in `src/sim/balance.h`.

## Requirements

### Requirement: Levels
A member SHALL need 10 x 1.32^(level - 1) XP to reach the next level. Each level SHALL add +10% HP and damage (linear) and 1 skill point.

#### Scenario: Two levels at once
- WHEN a level-1 member receives 10 + 13.2 XP
- THEN the member reaches level 3 and gains 2 skill points

### Requirement: Skill trees
Each class SHALL have 3 branches of 2 skills (6 skills), each with 5 ranks costing 1 point per rank. The second skill of a branch SHALL require 3 ranks in the first. A member's skills SHALL be resettable at any time between runs, refunding every point (free in the prototype).

#### Scenario: Locked second tier
- WHEN the first skill of a branch has fewer than 3 ranks
- THEN the second skill cannot be ranked and its tooltip says why

### Requirement: Gear
Each member SHALL have a weapon and an armor, upgraded with gold, never swapped. Each weapon level SHALL multiply damage and healing by 1.12; each armor level SHALL multiply max HP by 1.12. Upgrade costs SHALL be 15 x 1.38^level gold (weapon) and 12 x 1.38^level gold (armor).

#### Scenario: Weapon upgrade
- WHEN the player buys a level-1 weapon for 15 gold
- THEN the gold drops by 15, the weapon is level 1, and damage and healing are multiplied by 1.12

### Requirement: Relics
Relics SHALL be permanent, party-wide, and come only from boss drops (see combat).

#### Scenario: Relic across runs
- WHEN a relic dropped in a run that later wiped
- THEN the guild still owns it and its effect applies to every following run

### Requirement: Stacking rule
Effective stats SHALL be computed from sources: the member's skill tree, each gear slot, each owned relic, each boon picked this run.
- Inside one source, values on the same stat SHALL add (5 ranks of +10% = +50%).
- Across sources, multiplier stats (damage, max HP, attack speed, healing, gold, XP, tag power, damage vs status) SHALL multiply.
- Crit chance, crit damage and tag chances SHALL add across sources.
- Crit chance SHALL be capped at 100%; the action interval SHALL be at least 0.15 s.

#### Scenario: Two identical boons
- WHEN the party picks "Fury" (+20% damage) twice
- THEN damage is multiplied by 1.44, not 1.40

### Requirement: Gold
Gold SHALL be earned from every kill, kept forever, and spent only on gear.

#### Scenario: Not enough gold
- WHEN an upgrade costs more than the gold the guild has
- THEN the upgrade button is disabled and its tooltip says so

### Requirement: Number display
Numbers SHALL show 3 significant digits with suffixes K, M, B, T, Qa, Qi, Sx, Sp, Oc, No, Dc, then scientific notation (e.g. 1.23K, 45.6M, 1.00e40).

#### Scenario: Large value
- WHEN a value of 1234 is displayed
- THEN it reads "1.23K"
