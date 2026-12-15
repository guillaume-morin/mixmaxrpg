# Party Specification

## Purpose
Who fights: four adventurer classes, one of each, recruited at depth milestones. Defined in `src/sim/data/classes.c`.

## Requirements

### Requirement: Four classes, one of each
The party SHALL contain at most one member per class: Warrior (tank), Priest (healer), Mage (damage), Rogue (damage). There SHALL be no duplicates and no other party slots.

#### Scenario: Full party
- WHEN all four classes are recruited
- THEN the party has exactly one Warrior, one Priest, one Mage and one Rogue

### Requirement: Class kits
Each class SHALL have, at level 1 with no gear:

| Class | HP | Damage | Heal | Acts every | Crit | Action | Can apply |
|---|---|---|---|---|---|---|---|
| Warrior | 120 | 6 | - | 1.20 s | 5% | hits the front foe | Bleed, Shield (self) |
| Priest | 70 | 3 | 9 | 1.50 s | 5% | heals the most hurt ally, else smites the front foe | Shield, Blessing (on the healed ally) |
| Mage | 60 | 5 | - | 1.80 s | 5% | hits every foe at 60% damage | Burn (50% base chance), Chill |
| Rogue | 75 | 8 | - | 0.90 s | 15% | hits the foe with the lowest HP | Bleed (15% base chance), Mark |

The Warrior SHALL always have Taunt.

#### Scenario: Fresh Warrior
- WHEN a new game starts
- THEN the Warrior has 120 HP, deals 6 damage and acts every 1.2 s

### Requirement: Recruitment milestones
The Warrior SHALL be available from the start. The other classes SHALL join the guild the first time the party reaches a floor: Priest at floor 2, Mage at floor 4, Rogue at floor 7 (the guild's best floor).

#### Scenario: Recruited mid-run
- WHEN a floor clear makes the best floor reach a class's unlock floor
- THEN that class joins the guild and joins the current run immediately at full HP, and the scene shows "<Class> joins the party!"

### Requirement: Tag chances only for capable classes
A party-wide chance to apply a tag (from a boon or relic) SHALL only affect classes whose action can apply that tag (see "Can apply" above).

#### Scenario: Burn boon and the Warrior
- WHEN the party takes a boon that adds 25% Burn chance
- THEN the Mage's Burn chance rises and the Warrior's stays at 0
