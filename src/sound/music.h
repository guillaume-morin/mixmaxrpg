#ifndef MMR_SOUND_MUSIC_H
#define MMR_SOUND_MUSIC_H

/* ============================================================================
 * sound/music.h -- songs as text, and the chiptune synth that plays them.
 *
 * Same idea as the sprites in gfx/art_data.c: the music is DATA written in
 * the source (no audio files, no licences to track), turned into PCM at
 * startup. Pure C: no SDL, so the songs are validated by the unit tests.
 *
 * Song text format, one string per channel:
 *
 *     "D5/4 F5/2 A5/2 G5/4 F5/4 | D5/4 ..."
 *
 *   - a token is NOTE/LENGTH; LENGTH is in 16th-note steps (4 = a beat)
 *   - NOTE is a pitch (C D E F G A B, optional # or b, octave 0-8: "C#5",
 *     "Bb3"), "-" for a rest, or on the drum channel: k (kick), s (snare),
 *     h (hi-hat)
 *   - "|" separates bars; every bar must last exactly 16 steps (4/4) and
 *     every channel must have the same number of bars. The renderer checks
 *     this and reports the song, channel and bar of any mistake.
 *
 * Voices are the classic 8/16-bit set: two pulse waves (lead, harmony), a
 * triangle (bass) and noise (drums).
 * ========================================================================== */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    SONG_TITLE,   /**< title, slots, options */
    SONG_GUILD,   /**< between runs */
    SONG_BATTLE,  /**< regular waves */
    SONG_BOSS,    /**< boss waves */
    SONG_COUNT
} SongId;

typedef enum {
    VOICE_PULSE_25, /**< thin, bright: lead */
    VOICE_PULSE_50, /**< hollow square: harmony */
    VOICE_TRIANGLE, /**< soft: bass */
    VOICE_NOISE,    /**< drums: k / s / h tokens */
} Voice;

#define SONG_MAX_CHANNELS 4
#define SONG_STEPS_PER_BAR 16

typedef struct {
    Voice       voice;
    float       volume;  /**< 0..1 mix level */
    const char *notes;   /**< NULL = channel unused */
} ChannelDef;

typedef struct {
    const char *name;
    int         bpm;
    ChannelDef  channels[SONG_MAX_CHANNELS];
} SongDef;

/** Song table (sound/music_data.c). */
const SongDef *music_song(SongId id);

typedef struct {
    int16_t *samples; /**< mono */
    int      frames;
} PcmBuffer;

/**
 * Check a song's text. Returns true when valid; otherwise writes a message
 * such as "battle, channel 1, bar 3: 18 steps (expected 16)" into err.
 */
bool music_validate(const SongDef *song, char *err, size_t err_size);

/**
 * Render a whole song (one loop) to mono 16-bit PCM. The end joins the
 * start seamlessly, so the buffer can be looped. Free with music_free.
 */
bool music_render(const SongDef *song, int sample_rate, PcmBuffer *out, char *err, size_t err_size);
void music_free(PcmBuffer *pcm);

#endif
