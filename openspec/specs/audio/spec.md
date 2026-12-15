# Audio Specification

## Purpose
Music and sound effects. Implemented in `src/sound/` (songs + synth, pure C) and `src/platform/audio.c` (playback).

## Requirements

### Requirement: Original soundtrack as data
The music SHALL be original compositions written as text in `src/sound/music_data.c`: one string per channel of `NOTE/LENGTH` tokens (lengths in 16th notes), `|` between bars. Every bar SHALL last 16 steps and every channel SHALL have the same number of bars; the unit tests SHALL reject any song that does not, naming the song, channel and bar.

#### Scenario: A bar with the wrong length
- WHEN a song bar adds up to 18 steps
- THEN the music tests fail with "<song>, channel <n>, bar <b>: 18 steps (expected 16)"

### Requirement: Synthesizer
Songs SHALL be rendered at startup with four voices: a 25% pulse (lead), a 50% pulse (harmony), a triangle (bass) and noise drums (kick, snare, hi-hat), through a gentle low-pass, normalised to the same peak so every song has the same loudness, and seamlessly loopable.

#### Scenario: Seamless loop
- WHEN a rendered song reaches its last sample
- THEN it continues from its first sample with no audible jump, and its peak matches every other song

### Requirement: Songs per context
| Song | Plays on | Key, tempo |
|---|---|---|
| Title | title, slots, options | D minor, 100 bpm |
| Guild | guild, results | F major, 88 bpm |
| Battle | regular waves | A minor, 140 bpm |
| Boss | boss waves | E minor, 152 bpm |

The song SHALL switch as soon as the context changes and loop without a gap.

#### Scenario: Boss wave
- WHEN a boss wave starts during a run
- THEN the boss song replaces the battle song

### Requirement: Mixing
Music SHALL play on its own audio stream, mixed with the sound effects. Frequent effects (hits, crits, heals, kills) SHALL be dropped when more than 30 ms of sound is already queued, so they never lag behind the action.

#### Scenario: Many hits at once
- WHEN several hits happen in the same instant
- THEN only the hit sounds that fit within 30 ms of queued audio play, and the music keeps playing

### Requirement: Volume
Music and sound volume SHALL each be set from 0 to 10 in Options, mapped through a square curve (gain = max x (v / 10)^2) with maximum gains 0.20 (music) and 0.30 (sound). Volume 0 SHALL be silent.

#### Scenario: Default volumes
- WHEN the settings are at their defaults (music 6, sound 8)
- THEN music plays at gain 0.072 and sound effects at gain 0.192

### Requirement: Sound effects
Effects SHALL be short synthesised tones for: hit, crit, heal, foe death, member death, level up, boss, relic, recruit, floor clear and UI click.

#### Scenario: Level up
- WHEN a member levels up during a run
- THEN the level-up tone plays

### Requirement: No audio device
If no audio device is available, the game SHALL run silently.

#### Scenario: Machine without sound output
- WHEN the audio device cannot be opened
- THEN the game starts, runs and saves normally, silently
