/* ============================================================================
 * sound/music.c -- parser and chiptune synthesizer. See music.h.
 *
 * Rendering: every note is synthesised straight into a float mix buffer
 * (index taken modulo the song length, so drum tails that ring past the end
 * wrap into the start and the loop is seamless). The mix goes through a
 * gentle low-pass (raw pulse waves are harsh) and is normalised to a fixed
 * peak, so every song plays at the same loudness.
 * ========================================================================== */

#include "sound/music.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TWO_PI      6.283185307179586
#define PEAK_LEVEL  0.85f

/* --- Tokens ---------------------------------------------------------------- */

typedef enum { TOK_NOTE, TOK_REST, TOK_KICK, TOK_SNARE, TOK_HAT, TOK_BAR, TOK_END, TOK_ERROR } TokKind;

typedef struct {
    TokKind kind;
    double  freq;   /* TOK_NOTE */
    int     steps;  /* all but TOK_BAR / TOK_END */
} Token;

static const char *skip_space(const char *p) {
    while (*p && isspace((unsigned char)*p)) p++;
    return p;
}

/** Parse "C#5" style pitch at p. Returns chars consumed, 0 on error. */
static int parse_pitch(const char *p, double *freq) {
    static const int BASE[7] = { 9, 11, 0, 2, 4, 5, 7 }; /* A B C D E F G */
    if (*p < 'A' || *p > 'G') return 0;
    int semi = BASE[*p - 'A'];
    int n    = 1;
    if (p[n] == '#') { semi++; n++; }
    else if (p[n] == 'b') { semi--; n++; }
    if (!isdigit((unsigned char)p[n])) return 0;
    const int octave = p[n] - '0';
    n++;
    const int midi = 12 * (octave + 1) + semi;
    *freq = 440.0 * pow(2.0, (midi - 69) / 12.0);
    return n;
}

static const char *next_token(const char *p, Token *t) {
    p = skip_space(p);
    t->steps = 0;
    if (!*p) { t->kind = TOK_END; return p; }
    if (*p == '|') { t->kind = TOK_BAR; return p + 1; }

    int used = 0;
    if (*p == '-')      { t->kind = TOK_REST;  used = 1; }
    else if (*p == 'k') { t->kind = TOK_KICK;  used = 1; }
    else if (*p == 's') { t->kind = TOK_SNARE; used = 1; }
    else if (*p == 'h') { t->kind = TOK_HAT;   used = 1; }
    else {
        used = parse_pitch(p, &t->freq);
        t->kind = used ? TOK_NOTE : TOK_ERROR;
    }
    if (t->kind == TOK_ERROR) return p;
    p += used;
    if (*p != '/' || !isdigit((unsigned char)p[1])) { t->kind = TOK_ERROR; return p; }
    p++;
    while (isdigit((unsigned char)*p)) t->steps = t->steps * 10 + (*p++ - '0');
    if (t->steps <= 0) t->kind = TOK_ERROR;
    return p;
}

/** Walk a channel; returns bar count or -1 (err filled). */
static int count_bars(const char *song, int ch, const char *notes, char *err, size_t err_size) {
    int bars = 0, steps = 0;
    Token t;
    const char *p = notes;
    for (;;) {
        p = next_token(p, &t);
        if (t.kind == TOK_ERROR) {
            snprintf(err, err_size, "%s, channel %d, bar %d: bad token near \"%.8s\"", song, ch,
                     bars + 1, p);
            return -1;
        }
        if (t.kind == TOK_BAR || t.kind == TOK_END) {
            if (steps == 0 && t.kind == TOK_END) break;
            if (steps != SONG_STEPS_PER_BAR) {
                snprintf(err, err_size, "%s, channel %d, bar %d: %d steps (expected %d)", song, ch,
                         bars + 1, steps, SONG_STEPS_PER_BAR);
                return -1;
            }
            bars++;
            steps = 0;
            if (t.kind == TOK_END) break;
            continue;
        }
        steps += t.steps;
    }
    return bars;
}

bool music_validate(const SongDef *song, char *err, size_t err_size) {
    int bars = -1;
    for (int c = 0; c < SONG_MAX_CHANNELS; c++) {
        if (!song->channels[c].notes) continue;
        const int b = count_bars(song->name, c, song->channels[c].notes, err, err_size);
        if (b < 0) return false;
        if (b == 0) {
            snprintf(err, err_size, "%s, channel %d: empty", song->name, c);
            return false;
        }
        if (bars >= 0 && b != bars) {
            snprintf(err, err_size, "%s, channel %d: %d bars, other channels have %d", song->name, c,
                     b, bars);
            return false;
        }
        bars = b;
    }
    if (bars < 0) {
        snprintf(err, err_size, "%s: no channels", song->name);
        return false;
    }
    if (song->bpm <= 0) {
        snprintf(err, err_size, "%s: bpm must be > 0", song->name);
        return false;
    }
    return true;
}

/* --- Voices ---------------------------------------------------------------- */

typedef struct {
    float *mix;
    int    frames;
    int    rate;
    uint32_t noise; /* 15-bit LFSR, NES-style */
} Render;

static void add(Render *r, long i, float v) {
    r->mix[((i % r->frames) + r->frames) % r->frames] += v;
}

static float noise_next(Render *r) {
    const uint32_t bit = ((r->noise >> 0) ^ (r->noise >> 1)) & 1u;
    r->noise = (r->noise >> 1) | (bit << 14);
    return (r->noise & 1u) ? 1.0f : -1.0f;
}

/* Attack / decay / sustain / release, all in seconds; t and len in seconds. */
static float envelope(double t, double len, double attack, double decay, float sustain,
                      double release) {
    if (t < 0 || t >= len) return 0.0f;
    float e;
    if (t < attack) e = (float)(t / attack);
    else if (t < attack + decay) e = 1.0f - (1.0f - sustain) * (float)((t - attack) / decay);
    else e = sustain;
    const double tail = len - t;
    if (tail < release) e *= (float)(tail / release);
    return e;
}

static void render_tone(Render *r, Voice v, float vol, long start, long len, double freq) {
    const double sec = (double)len / r->rate;
    double phase = 0.0;
    const double inc = freq / r->rate;
    for (long i = 0; i < len; i++) {
        const double t = (double)i / r->rate;
        float s;
        float env;
        switch (v) {
        case VOICE_PULSE_25:
            s   = phase < 0.25 ? 1.0f : -1.0f;
            env = envelope(t, sec, 0.004, 0.10, 0.60f, 0.030);
            break;
        case VOICE_PULSE_50:
            s   = phase < 0.5 ? 1.0f : -1.0f;
            env = envelope(t, sec, 0.006, 0.15, 0.55f, 0.040);
            break;
        case VOICE_TRIANGLE:
        case VOICE_NOISE:
        default:
            s   = (float)(4.0 * fabs(phase - 0.5) - 1.0);
            env = envelope(t, sec, 0.003, 0.05, 0.90f, 0.020);
            break;
        }
        add(r, start + i, s * env * vol);
        phase += inc;
        if (phase >= 1.0) phase -= 1.0;
    }
}

static void render_drum(Render *r, TokKind kind, float vol, long start) {
    const double ring = kind == TOK_KICK ? 0.22 : (kind == TOK_SNARE ? 0.16 : 0.05);
    const long   len  = (long)(ring * r->rate);
    double phase = 0.0;
    for (long i = 0; i < len; i++) {
        const double t = (double)i / r->rate;
        float s = 0.0f;
        if (kind == TOK_KICK) {
            const double f = 48.0 + 110.0 * exp(-t / 0.025); /* pitch drop = thump */
            phase += f / r->rate;
            s = (float)(sin(TWO_PI * phase) * exp(-t / 0.08));
        } else if (kind == TOK_SNARE) {
            s = noise_next(r) * (float)exp(-t / 0.05) * 0.7f +
                (float)(sin(TWO_PI * 185.0 * t) * exp(-t / 0.03)) * 0.4f;
        } else {
            s = noise_next(r) * (float)exp(-t / 0.012) * 0.45f;
        }
        add(r, start + i, s * vol);
    }
}

static void render_channel(Render *r, const ChannelDef *ch, double step_frames) {
    Token t;
    const char *p    = ch->notes;
    long        step = 0;
    for (;;) {
        p = next_token(p, &t);
        if (t.kind == TOK_END || t.kind == TOK_ERROR) break;
        if (t.kind == TOK_BAR) continue;
        const long start = (long)(step * step_frames + 0.5);
        const long len   = (long)((step + t.steps) * step_frames + 0.5) - start;
        if (t.kind == TOK_NOTE) {
            render_tone(r, ch->voice, ch->volume, start, len, t.freq);
        } else if (t.kind == TOK_KICK || t.kind == TOK_SNARE || t.kind == TOK_HAT) {
            render_drum(r, t.kind, ch->volume, start);
        }
        step += t.steps;
    }
}

bool music_render(const SongDef *song, int sample_rate, PcmBuffer *out, char *err, size_t err_size) {
    memset(out, 0, sizeof(*out));
    if (!music_validate(song, err, err_size)) return false;

    int bars = 0;
    for (int c = 0; c < SONG_MAX_CHANNELS && bars == 0; c++) {
        if (song->channels[c].notes) bars = count_bars(song->name, c, song->channels[c].notes, err, err_size);
    }
    const double step_frames = (double)sample_rate * 60.0 / song->bpm / 4.0;
    const int    frames      = (int)(bars * SONG_STEPS_PER_BAR * step_frames + 0.5);

    Render r = { .frames = frames, .rate = sample_rate, .noise = 1u };
    r.mix = (float *)calloc((size_t)frames, sizeof(float));
    out->samples = (int16_t *)malloc((size_t)frames * sizeof(int16_t));
    if (!r.mix || !out->samples) {
        free(r.mix);
        free(out->samples);
        out->samples = NULL;
        snprintf(err, err_size, "%s: out of memory", song->name);
        return false;
    }

    for (int c = 0; c < SONG_MAX_CHANNELS; c++) {
        if (song->channels[c].notes) render_channel(&r, &song->channels[c], step_frames);
    }

    /* Low-pass (two passes so the loop seam starts from a settled state). */
    float y = 0.0f, peak = 1e-6f;
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < frames; i++) {
            y += 0.35f * (r.mix[i] - y);
            if (pass == 1) {
                r.mix[i] = y;
                if (fabsf(y) > peak) peak = fabsf(y);
            }
        }
    }
    const float gain = PEAK_LEVEL / peak;
    for (int i = 0; i < frames; i++) {
        float v = r.mix[i] * gain;
        if (v > 1.0f) v = 1.0f;
        if (v < -1.0f) v = -1.0f;
        out->samples[i] = (int16_t)(v * 32767.0f);
    }
    out->frames = frames;
    free(r.mix);
    return true;
}

void music_free(PcmBuffer *pcm) {
    free(pcm->samples);
    pcm->samples = NULL;
    pcm->frames  = 0;
}
