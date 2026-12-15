/* ============================================================================
 * sound/music_data.c -- the soundtrack, written as text. Original
 * compositions for this game (no third-party music, nothing to license).
 *
 * Format: see sound/music.h. One "|" per bar, 16 steps per bar, lengths in
 * 16th notes (/4 = one beat, /8 = half note, /16 = whole bar).
 *
 * Each song is 8 bars: a 4-bar phrase and an answer, looped forever.
 *   Title   D minor, 100 bpm   Dm  Bb  C   A      (heroic, i-VI-VII-V)
 *   Guild   F major,  88 bpm   F   Dm  Bb  C      (calm tavern)
 *   Battle  A minor, 140 bpm   Am  F   G   E      (driving)
 *   Boss    E minor, 152 bpm   Em  C   D   B      (menacing)
 * ========================================================================== */

#include "sound/music.h"

#include <stddef.h>

/* --- Title ------------------------------------------------------------------ */
static const char TITLE_LEAD[] =
    "D5/4 F5/2 A5/2 G5/4 F5/4 | D5/4 F5/2 D5/2 Bb4/8 | C5/4 E5/2 G5/2 F5/4 E5/4 | E5/4 C#5/4 A4/8 |"
    "A5/4 F5/2 A5/2 D6/6 C6/2 | Bb5/4 A5/2 G5/2 F5/8 | G5/4 E5/2 C5/2 E5/2 G5/2 C6/4 | A5/6 G5/2 F5/2 E5/2 C#5/4";
static const char TITLE_HARMONY[] =
    "F4/8 A4/8 | D4/8 F4/8 | E4/8 G4/8 | C#4/8 E4/8 |"
    "F4/8 A4/8 | D4/8 F4/8 | E4/8 G4/8 | C#4/8 E4/8";
static const char TITLE_BASS[] =
    "D3/2 D3/2 A2/2 D3/2 D3/2 D3/2 A2/2 D3/2 | Bb2/2 Bb2/2 F2/2 Bb2/2 Bb2/2 Bb2/2 F2/2 Bb2/2 |"
    "C3/2 C3/2 G2/2 C3/2 C3/2 C3/2 G2/2 C3/2 | A2/2 A2/2 E2/2 A2/2 A2/2 A2/2 E2/2 A2/2 |"
    "D3/2 D3/2 A2/2 D3/2 D3/2 D3/2 A2/2 D3/2 | Bb2/2 Bb2/2 F2/2 Bb2/2 Bb2/2 Bb2/2 F2/2 Bb2/2 |"
    "C3/2 C3/2 G2/2 C3/2 C3/2 C3/2 G2/2 C3/2 | A2/2 A2/2 E2/2 A2/2 A2/2 A2/2 E2/2 A2/2";
static const char TITLE_DRUMS[] =
    "k/4 h/2 h/2 s/4 h/2 h/2 | k/4 h/2 h/2 s/4 h/2 h/2 | k/4 h/2 h/2 s/4 h/2 h/2 | k/4 h/2 k/2 s/4 s/2 s/2 |"
    "k/4 h/2 h/2 s/4 h/2 h/2 | k/4 h/2 h/2 s/4 h/2 h/2 | k/4 h/2 h/2 s/4 h/2 h/2 | k/4 h/2 k/2 s/2 s/2 s/2 s/2";

/* --- Guild ------------------------------------------------------------------ */
static const char GUILD_LEAD[] =
    "A4/6 C5/2 F5/8 | F5/4 E5/2 D5/2 A4/8 | Bb4/4 D5/4 F5/4 D5/4 | E5/8 G5/4 E5/4 |"
    "F5/6 E5/2 F5/4 A5/4 | G5/4 F5/4 D5/8 | D5/4 F5/4 Bb5/4 A5/4 | G5/12 -/4";
static const char GUILD_HARMONY[] =
    "F4/2 A4/2 C5/2 A4/2 F4/2 A4/2 C5/2 A4/2 | D4/2 F4/2 A4/2 F4/2 D4/2 F4/2 A4/2 F4/2 |"
    "Bb3/2 D4/2 F4/2 D4/2 Bb3/2 D4/2 F4/2 D4/2 | C4/2 E4/2 G4/2 E4/2 C4/2 E4/2 G4/2 E4/2 |"
    "F4/2 A4/2 C5/2 A4/2 F4/2 A4/2 C5/2 A4/2 | D4/2 F4/2 A4/2 F4/2 D4/2 F4/2 A4/2 F4/2 |"
    "Bb3/2 D4/2 F4/2 D4/2 Bb3/2 D4/2 F4/2 D4/2 | C4/2 E4/2 G4/2 E4/2 C4/2 E4/2 G4/2 E4/2";
static const char GUILD_BASS[] =
    "F2/8 C3/8 | D2/8 A2/8 | Bb1/8 F2/8 | C2/8 G2/8 |"
    "F2/8 C3/8 | D2/8 A2/8 | Bb1/8 F2/8 | C2/8 G2/8";
static const char GUILD_DRUMS[] =
    "k/4 h/4 h/4 h/4 | k/4 h/4 h/4 h/4 | k/4 h/4 h/4 h/4 | k/4 h/4 h/4 h/2 h/2 |"
    "k/4 h/4 h/4 h/4 | k/4 h/4 h/4 h/4 | k/4 h/4 h/4 h/4 | k/4 h/4 h/4 h/2 h/2";

/* --- Battle ----------------------------------------------------------------- */
static const char BATTLE_LEAD[] =
    "A4/2 C5/2 E5/2 A5/2 G5/2 E5/2 C5/2 E5/2 | F5/4 E5/2 C5/2 A4/4 C5/4 |"
    "B4/2 D5/2 G5/2 B5/2 A5/2 G5/2 D5/2 B4/2 | G#4/4 B4/4 E5/8 |"
    "E5/2 E5/2 A5/4 G5/2 F5/2 E5/4 | F5/2 F5/2 A5/4 C6/4 A5/4 |"
    "G5/2 F5/2 E5/2 D5/2 B4/4 D5/4 | E5/4 G#5/4 B5/4 E6/4";
static const char BATTLE_HARMONY[] =
    "-/2 C5/2 -/2 C5/2 -/2 C5/2 -/2 C5/2 | -/2 A4/2 -/2 A4/2 -/2 A4/2 -/2 A4/2 |"
    "-/2 B4/2 -/2 B4/2 -/2 B4/2 -/2 B4/2 | -/2 G#4/2 -/2 G#4/2 -/2 G#4/2 -/2 G#4/2 |"
    "-/2 C5/2 -/2 C5/2 -/2 C5/2 -/2 C5/2 | -/2 A4/2 -/2 A4/2 -/2 A4/2 -/2 A4/2 |"
    "-/2 B4/2 -/2 B4/2 -/2 B4/2 -/2 B4/2 | -/2 G#4/2 -/2 G#4/2 -/2 G#4/2 -/2 G#4/2";
static const char BATTLE_BASS[] =
    "A2/2 A3/2 A2/2 A3/2 A2/2 A3/2 A2/2 A3/2 | F2/2 F3/2 F2/2 F3/2 F2/2 F3/2 F2/2 F3/2 |"
    "G2/2 G3/2 G2/2 G3/2 G2/2 G3/2 G2/2 G3/2 | E2/2 E3/2 E2/2 E3/2 E2/2 E3/2 E2/2 E3/2 |"
    "A2/2 A3/2 A2/2 A3/2 A2/2 A3/2 A2/2 A3/2 | F2/2 F3/2 F2/2 F3/2 F2/2 F3/2 F2/2 F3/2 |"
    "G2/2 G3/2 G2/2 G3/2 G2/2 G3/2 G2/2 G3/2 | E2/2 E3/2 E2/2 E3/2 E2/2 E3/2 E2/2 E3/2";
static const char BATTLE_DRUMS[] =
    "k/2 h/2 s/2 h/2 k/2 k/2 s/2 h/2 | k/2 h/2 s/2 h/2 k/2 k/2 s/2 h/2 |"
    "k/2 h/2 s/2 h/2 k/2 k/2 s/2 h/2 | k/2 h/2 s/2 h/2 k/2 s/2 s/2 s/2 |"
    "k/2 h/2 s/2 h/2 k/2 k/2 s/2 h/2 | k/2 h/2 s/2 h/2 k/2 k/2 s/2 h/2 |"
    "k/2 h/2 s/2 h/2 k/2 k/2 s/2 h/2 | k/2 s/2 s/2 s/2 k/2 s/2 s/2 s/2";

/* --- Boss ------------------------------------------------------------------- */
static const char BOSS_LEAD[] =
    "E5/4 -/2 E5/2 G5/2 F#5/2 E5/4 | C5/4 -/2 C5/2 E5/2 D5/2 C5/4 |"
    "D5/4 -/2 D5/2 F#5/2 E5/2 D5/4 | B4/4 D#5/4 F#5/4 B5/4 |"
    "G5/2 F#5/2 E5/2 B4/2 G5/2 F#5/2 E5/4 | G5/2 E5/2 C5/2 G4/2 E5/2 D5/2 C5/4 |"
    "A5/2 F#5/2 D5/2 A4/2 F#5/2 E5/2 D5/4 | B5/4 A5/4 F#5/4 D#5/4";
static const char BOSS_HARMONY[] =
    "B4/8 G4/8 | G4/8 E4/8 | A4/8 F#4/8 | F#4/8 D#4/8 |"
    "B4/8 G4/8 | G4/8 E4/8 | A4/8 F#4/8 | F#4/8 D#4/8";
static const char BOSS_BASS[] =
    "E2/2 E2/2 E3/2 E2/2 E2/2 E2/2 E3/2 E2/2 | C2/2 C2/2 C3/2 C2/2 C2/2 C2/2 C3/2 C2/2 |"
    "D2/2 D2/2 D3/2 D2/2 D2/2 D2/2 D3/2 D2/2 | B1/2 B1/2 B2/2 B1/2 B1/2 B1/2 B2/2 B1/2 |"
    "E2/2 E2/2 E3/2 E2/2 E2/2 E2/2 E3/2 E2/2 | C2/2 C2/2 C3/2 C2/2 C2/2 C2/2 C3/2 C2/2 |"
    "D2/2 D2/2 D3/2 D2/2 D2/2 D2/2 D3/2 D2/2 | B1/2 B1/2 B2/2 B1/2 B1/2 B1/2 B2/2 B1/2";
static const char BOSS_DRUMS[] =
    "k/2 k/2 s/2 h/2 k/2 h/2 s/2 s/2 | k/2 k/2 s/2 h/2 k/2 h/2 s/2 s/2 |"
    "k/2 k/2 s/2 h/2 k/2 h/2 s/2 s/2 | k/2 s/2 k/2 s/2 s/2 s/2 s/2 s/2 |"
    "k/2 k/2 s/2 h/2 k/2 h/2 s/2 s/2 | k/2 k/2 s/2 h/2 k/2 h/2 s/2 s/2 |"
    "k/2 k/2 s/2 h/2 k/2 h/2 s/2 s/2 | k/2 s/2 k/2 s/2 s/2 s/2 s/2 s/2";

/* Mix levels: lead on top, harmony behind, bass solid, drums light. */
#define LEAD(n)    { VOICE_PULSE_25, 0.32f, n }
#define HARMONY(n) { VOICE_PULSE_50, 0.14f, n }
#define BASS(n)    { VOICE_TRIANGLE, 0.45f, n }
#define DRUMS(n)   { VOICE_NOISE,    0.30f, n }

static const SongDef SONGS[SONG_COUNT] = {
    [SONG_TITLE]  = { "title",  100, { LEAD(TITLE_LEAD),  HARMONY(TITLE_HARMONY),  BASS(TITLE_BASS),  DRUMS(TITLE_DRUMS) } },
    [SONG_GUILD]  = { "guild",   88, { LEAD(GUILD_LEAD),  HARMONY(GUILD_HARMONY),  BASS(GUILD_BASS),  DRUMS(GUILD_DRUMS) } },
    [SONG_BATTLE] = { "battle", 140, { LEAD(BATTLE_LEAD), HARMONY(BATTLE_HARMONY), BASS(BATTLE_BASS), DRUMS(BATTLE_DRUMS) } },
    [SONG_BOSS]   = { "boss",   152, { LEAD(BOSS_LEAD),   HARMONY(BOSS_HARMONY),   BASS(BOSS_BASS),   DRUMS(BOSS_DRUMS) } },
};

const SongDef *music_song(SongId id) {
    if ((int)id < 0 || id >= SONG_COUNT) return NULL;
    return &SONGS[id];
}
