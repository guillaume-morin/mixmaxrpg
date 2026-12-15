#ifndef MMR_PLATFORM_AUDIO_H
#define MMR_PLATFORM_AUDIO_H

/* ============================================================================
 * audio -- SDL3 audio stream and SFX playback.
 *
 * One audio stream is opened against the default playback device at a
 * canonical format (44.1 kHz, mono, signed 16-bit). All clips are stored in
 * that format -- WAV files are converted at load time, tones are generated
 * directly. Playing a clip is one call to SDL_PutAudioStreamData, which
 * queues PCM bytes for the device to consume.
 *
 * Current limitation, intentional: clips queued in quick succession PLAY IN
 * SEQUENCE, not simultaneously. To overlap two sounds (e.g. sword swing +
 * enemy hit on the same frame) you need a software mixer that adds multiple
 * voices into the stream. audio_play_throttled() works around this for
 * rapid-fire combat sounds by skipping a clip when the queue is busy.
 *
 * Ported from adlez (platform layer).
 * ========================================================================== */

#include <SDL3/SDL.h>
#include <stdbool.h>

/**
 * A single playable audio sample, stored in the device's canonical format
 * (44.1 kHz mono S16). Ownership of `pcm` belongs to this struct -- free it
 * with audio_clip_destroy().
 */
typedef struct {
    Uint8 *pcm;
    Uint32 pcm_byte_count;
} AudioClip;

/**
 * Runtime state of the audio subsystem.
 *
 * `stream` is the single SDL_AudioStream we push PCM into. `spec` records
 * the canonical format so callers can ask audio_generate_tone() to produce
 * samples at the right rate.
 */
typedef struct {
    SDL_AudioStream *stream;      /**< sound effects */
    SDL_AudioSpec    spec;

    /* Music: a second stream on its own device handle, mixed by SDL. The
     * current song buffer (owned by the caller) is fed in small chunks and
     * wraps around, so it loops forever without a gap. */
    SDL_AudioStream *music;
    const Sint16    *music_pcm;
    int              music_frames;
    int              music_pos;
} Audio;

/**
 * Initialize SDL's audio subsystem, open the default playback device with
 * the canonical spec, and resume the stream so pushed data is consumed.
 *
 * @return true on success, false if SDL failed to init audio or open a
 *         device.
 */
bool audio_init(Audio *audio);

/**
 * Destroy the audio stream and quit SDL's audio subsystem.
 */
void audio_shutdown(Audio *audio);

/**
 * Set a master gain multiplier applied to everything pushed into the stream.
 *
 * @param gain  1.0 = unchanged, 0.5 = half-volume, 0 = silent. Clipped above
 *              1.0 by SDL.
 */
void audio_set_master_gain(Audio *audio, float gain);
/** Gain of the music stream only (0 = silent, 1 = full). */
void audio_set_music_gain(Audio *audio, float gain);

/**
 * Start looping a mono S16 buffer (canonical rate) as music, replacing the
 * current song immediately. The buffer must stay alive until it is replaced
 * or audio_music_stop is called. NULL stops the music.
 */
void audio_music_play(Audio *audio, const Sint16 *pcm, int frames);
void audio_music_stop(Audio *audio);
/** Keep the music queue topped up. Call once per update tick. */
void audio_music_update(Audio *audio);

/**
 * Load a WAV file and store its PCM in `clip`, converting to the canonical
 * format so playback never has to re-convert at runtime.
 *
 * @return true on success.
 */
bool audio_load_wav(Audio *audio, AudioClip *clip, const char *path);

/**
 * Synthesize a sine-wave tone into `clip` in the canonical format.
 *
 * Includes a 5 ms linear fade-in / fade-out envelope to suppress click and
 * pop artifacts at sample boundaries -- without the envelope a sample that
 * starts at non-zero amplitude makes the speaker membrane jerk audibly.
 *
 * @param freq_hz       Tone frequency in Hz (e.g. 440 = A4).
 * @param duration_sec  How long the tone plays.
 * @param gain          Amplitude in [0, 1].
 * @return              true on success.
 */
bool audio_generate_tone(const Audio *audio, AudioClip *clip,
                         float freq_hz, float duration_sec, float gain);

/**
 * Free the PCM buffer owned by `clip` and zero the struct.
 */
void audio_clip_destroy(AudioClip *clip);

/**
 * Queue `clip` for playback. Returns immediately; the device plays the
 * sound asynchronously.
 *
 * Multiple plays of the same or different clips QUEUE serially. See module
 * note for the future mixer.
 */
void audio_play(Audio *audio, const AudioClip *clip);

/**
 * Like audio_play, but drops the clip if more than `max_queued_ms` of audio
 * is already waiting. Use for frequent sounds (hits) so they never pile up
 * behind each other and lag the action.
 */
void audio_play_throttled(Audio *audio, const AudioClip *clip, int max_queued_ms);

#endif
