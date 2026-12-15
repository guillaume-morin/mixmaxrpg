/* ============================================================================
 * audio.c -- SDL3 audio stream + WAV loading + procedural sine tones.
 *
 * Canonical format used internally: 44.1 kHz, mono, signed 16-bit. WAV files
 * are converted to this format at load time via SDL_ConvertAudioSamples so
 * the playback path stays simple (no per-frame format conversion).
 *
 * The 5 ms fade envelope around generated tones is the only piece of "audio
 * engineering" in here. Without it, a sample that starts at non-zero
 * amplitude produces a "click" because the speaker has to discontinuously
 * jump from its rest position. The same click happens at sample end.
 *
 * See audio.h for the public API. Ported from adlez unchanged except for
 * audio_play_throttled().
 * ========================================================================== */

#include "platform/audio.h"

#include <math.h>
#include <string.h>

#define MMR_AUDIO_FREQ     44100
#define MMR_AUDIO_CHANNELS 1

bool audio_init(Audio *audio) {
    memset(audio, 0, sizeof(*audio));

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        SDL_Log("SDL_InitSubSystem(SDL_INIT_AUDIO) failed: %s", SDL_GetError());
        return false;
    }

    audio->spec.format   = SDL_AUDIO_S16;
    audio->spec.channels = MMR_AUDIO_CHANNELS;
    audio->spec.freq     = MMR_AUDIO_FREQ;

    audio->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                              &audio->spec, NULL, NULL);
    if (!audio->stream) {
        SDL_Log("SDL_OpenAudioDeviceStream failed: %s", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return false;
    }

    SDL_ResumeAudioStreamDevice(audio->stream);

    /* Music gets its own stream; failing to open it only means no music. */
    audio->music = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                             &audio->spec, NULL, NULL);
    if (audio->music) SDL_ResumeAudioStreamDevice(audio->music);
    else SDL_Log("music stream unavailable: %s", SDL_GetError());
    return true;
}

void audio_shutdown(Audio *audio) {
    if (audio->music) {
        SDL_DestroyAudioStream(audio->music);
        audio->music = NULL;
    }
    if (audio->stream) {
        SDL_DestroyAudioStream(audio->stream);
        audio->stream = NULL;
    }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

void audio_set_master_gain(Audio *audio, float gain) {
    if (audio->stream) {
        SDL_SetAudioStreamGain(audio->stream, gain);
    }
}

bool audio_load_wav(Audio *audio, AudioClip *clip, const char *path) {
    *clip = (AudioClip){0};

    SDL_AudioSpec src_spec;
    Uint8 *src_pcm = NULL;
    Uint32 src_len = 0;
    if (!SDL_LoadWAV(path, &src_spec, &src_pcm, &src_len)) {
        SDL_Log("SDL_LoadWAV failed for '%s': %s", path, SDL_GetError());
        return false;
    }

    Uint8 *dst_pcm = NULL;
    int    dst_len = 0;
    if (!SDL_ConvertAudioSamples(&src_spec, src_pcm, (int)src_len,
                                 &audio->spec, &dst_pcm, &dst_len)) {
        SDL_Log("SDL_ConvertAudioSamples failed: %s", SDL_GetError());
        SDL_free(src_pcm);
        return false;
    }
    SDL_free(src_pcm);

    clip->pcm            = dst_pcm;
    clip->pcm_byte_count = (Uint32)dst_len;
    return true;
}

bool audio_generate_tone(const Audio *audio, AudioClip *clip,
                         float freq_hz, float duration_sec, float gain) {
    *clip = (AudioClip){0};

    if (duration_sec <= 0.0f || freq_hz <= 0.0f) {
        return false;
    }

    const int sample_count = (int)((float)audio->spec.freq * duration_sec);
    if (sample_count <= 0) {
        return false;
    }

    const Uint32 byte_count = (Uint32)sample_count * sizeof(Sint16);
    Sint16 *samples = (Sint16 *)SDL_malloc(byte_count);
    if (!samples) {
        return false;
    }

    const float two_pi   = 6.28318530717958647692f;
    const float amplitude = gain * 32767.0f;
    const float dt_per_sample = 1.0f / (float)audio->spec.freq;
    const float fade_samples  = (float)audio->spec.freq * 0.005f;  /* 5ms anti-click envelope */

    for (int i = 0; i < sample_count; i++) {
        const float t = (float)i * dt_per_sample;
        float env = 1.0f;
        if ((float)i < fade_samples) {
            env = (float)i / fade_samples;
        } else if ((float)(sample_count - i) < fade_samples) {
            env = (float)(sample_count - i) / fade_samples;
        }
        const float wave = sinf(two_pi * freq_hz * t);
        samples[i] = (Sint16)(wave * amplitude * env);
    }

    clip->pcm            = (Uint8 *)samples;
    clip->pcm_byte_count = byte_count;
    return true;
}

void audio_clip_destroy(AudioClip *clip) {
    if (clip->pcm) {
        SDL_free(clip->pcm);
    }
    *clip = (AudioClip){0};
}

void audio_play(Audio *audio, const AudioClip *clip) {
    if (!audio->stream || !clip->pcm || clip->pcm_byte_count == 0) {
        return;
    }
    SDL_PutAudioStreamData(audio->stream, clip->pcm, (int)clip->pcm_byte_count);
}

void audio_play_throttled(Audio *audio, const AudioClip *clip, int max_queued_ms) {
    if (!audio->stream) return;
    const int bytes_per_ms = audio->spec.freq * (int)sizeof(Sint16) * audio->spec.channels / 1000;
    if (SDL_GetAudioStreamQueued(audio->stream) > max_queued_ms * bytes_per_ms) return;
    audio_play(audio, clip);
}

/* --- Music ------------------------------------------------------------------ */

#define MUSIC_QUEUE_MS 200 /* keep this much queued: small enough to switch fast */
#define MUSIC_CHUNK_MS 100

void audio_set_music_gain(Audio *audio, float gain) {
    if (audio->music) SDL_SetAudioStreamGain(audio->music, gain);
}

void audio_music_play(Audio *audio, const Sint16 *pcm, int frames) {
    audio->music_pcm    = (pcm && frames > 0) ? pcm : NULL;
    audio->music_frames = audio->music_pcm ? frames : 0;
    audio->music_pos    = 0;
    if (audio->music) SDL_ClearAudioStream(audio->music);
    audio_music_update(audio);
}

void audio_music_stop(Audio *audio) {
    audio_music_play(audio, NULL, 0);
}

void audio_music_update(Audio *audio) {
    if (!audio->music || !audio->music_pcm) return;
    const int frame_bytes = (int)sizeof(Sint16) * audio->spec.channels;
    const int rate        = audio->spec.freq;
    while (SDL_GetAudioStreamQueued(audio->music) < rate * MUSIC_QUEUE_MS / 1000 * frame_bytes) {
        int n = rate * MUSIC_CHUNK_MS / 1000;
        if (n > audio->music_frames - audio->music_pos) n = audio->music_frames - audio->music_pos;
        if (!SDL_PutAudioStreamData(audio->music, audio->music_pcm + audio->music_pos,
                                    n * frame_bytes)) {
            return;
        }
        audio->music_pos += n;
        if (audio->music_pos >= audio->music_frames) audio->music_pos = 0; /* loop */
    }
}
