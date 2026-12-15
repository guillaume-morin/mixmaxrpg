# Combat Specification

## Purpose
The fully automatic battle between the party and a wave of foes. Implemented in `src/sim/combat.c`; deterministic for a given RNG seed.

## Requirements

### Requirement: Automatic actions
Combat SHALL take no player input. Every living member and foe SHALL act each time its timer reaches its action interval. Members SHALL act only while at least one foe is alive.

#### Scenario: No input needed
- WHEN a wave is in progress and the player presses nothing
- THEN members and foes keep acting on their own timers until one side is defeated

### Requirement: Foe targeting and Taunt
Foes SHALL attack the Warrior while the Warrior is present and alive; otherwise a random living member.

#### Scenario: Warrior down
- WHEN the Warrior has fallen
- THEN foes attack a random living member

### Requirement: Damage pipeline
A member's hit SHALL deal: damage x action factor x (damage-vs-status bonus for each status the foe carries) x (1 + Mark bonus, if Marked) x (1 + Blessing bonus, if the attacker is Blessed) x crit multiplier (2.0 base, on crit).

#### Scenario: Statuses apply after the hit
- WHEN a hit applies Burn to a foe
- THEN that same hit does not benefit from "damage vs Burning"; the next hits do

### Requirement: Statuses
- Burn: up to 5 stacks; every 1 s deals stacks x (25% of the applier's hit damage x Burn power); stacks do not decay.
- Bleed: up to 10 stacks; every 1 s deals stacks x (15% of hit damage x Bleed power), then loses 1 stack.
- Chill: for 3 s the foe acts 40% slower.
- Mark: for 4 s the foe takes +25% x Mark power damage, damage over time included.
- Shield: absorbs damage before HP; a shield gain is 15% of the target's max HP x Shield power; total shield is capped at max HP.
- Blessing: for 4 s the ally deals +30% x Blessing power damage.

A tag chance above 100% SHALL give extra stacks (e.g. 140% = one stack plus a 40% chance of a second).

#### Scenario: Shield absorbs first
- WHEN a member with a 20-point shield takes 30 damage
- THEN the shield drops to 0 and the member loses 10 HP

### Requirement: Healing
The Priest SHALL heal the living ally with the lowest HP ratio below 99.9%, never above max HP; it may then grant that ally a Shield and a Blessing (separate chance rolls). When no ally is hurt, the Priest SHALL hit the front foe at full damage and may Bless a random living ally.

#### Scenario: Nobody hurt
- WHEN every living ally is at full HP when the Priest acts
- THEN the Priest hits the front foe and may Bless a random ally

### Requirement: Deaths and rewards
A foe at 0 HP SHALL die and immediately credit the guild: gold x the party's gold multiplier, and XP x the XP multiplier to every member present in the run (alive or fallen). A member at 0 HP SHALL fall and stop acting until revived.

#### Scenario: Fallen members still learn
- WHEN a foe dies while the Rogue has fallen
- THEN the Rogue still receives the XP

### Requirement: Enrage
After 20 s in the same wave, foe attacks SHALL deal +15% per extra second (linear), so a fight can never stall forever.

#### Scenario: Stalled fight
- WHEN a wave has lasted 30 s
- THEN foe attacks deal 2.5 times their normal damage

### Requirement: Relic drops
Each boss kill SHALL have a 25% chance to grant one random relic the guild does not own yet (no drop once all are owned).

#### Scenario: All relics owned
- WHEN a boss dies and the guild owns all 8 relics
- THEN no relic drops

### Requirement: Event attribution
Every damage, healing and shield-absorb event caused by the party SHALL name the member responsible, so the presentation can credit it: Burn and Bleed ticks to the member who applied them, and shield absorbs to the member who gave the shield. Attribution SHALL NOT change combat results.

#### Scenario: Burn tick
- WHEN a Burn applied by the Mage ticks on a foe
- THEN the damage event names the Mage as its source
