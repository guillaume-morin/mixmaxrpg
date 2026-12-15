/* ============================================================================
 * tests/test_music.c -- checks the soundtrack text and the synthesizer.
 *
 * Every song must parse, have 16 steps per bar and the same bar count on
 * all channels, and render to a loop of the expected length. A typo in
 * sound/music_data.c fails here with the song, channel and bar.
 * ========================================================================== */

#include "sound/music.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_failures = 0;
static int g_checks   = 0;

#define CHECK(cond)                                                                    \
    do {                                                                               \
        g_checks++;                                                                    \
        if (!(cond)) {                                                                 \
            g_failures++;                                                              \
            fprintf(stderr, "  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
        }                                                                              \
    } while (0)

static void test_all_songs_render(void) {
    for (int s = 0; s < SONG_COUNT; s++) {
        const SongDef *song = music_song((SongId)s);
        char err[160] = "";
        CHECK(song != NULL);
        const bool ok = music_validate(song, err, sizeof(err));
        if (!ok) fprintf(stderr, "  %s\n", err);
        CHECK(ok);

        PcmBuffer pcm;
        CHECK(music_render(song, 44100, &pcm, err, sizeof(err)));
        /* 8 bars of 4 beats at the song's tempo. */
        const double seconds = 8 * 4 * 60.0 / song->bpm;
        CHECK(abs(pcm.frames - (int)(seconds * 44100 + 0.5)) <= 1);
        int peak = 0;
        for (int i = 0; i < pcm.frames; i++) {
            const int v = abs((int)pcm.samples[i]);
            if (v > peak) peak = v;
        }
        CHECK(peak > 20000 && peak <= 32767); /* normalised, not silent */
        music_free(&pcm);
        CHECK(pcm.samples == NULL);
    }
}

static void test_validation_errors(void) {
    char err[160];
    const SongDef short_bar = { "t", 120, { { VOICE_PULSE_25, 1.0f, "C4/4 D4/4 E4/4" } } };
    CHECK(!music_validate(&short_bar, err, sizeof(err)));
    CHECK(strstr(err, "12 steps") != NULL);

    const SongDef bad_token = { "t", 120, { { VOICE_PULSE_25, 1.0f, "C4/4 X4/4 E4/8" } } };
    CHECK(!music_validate(&bad_token, err, sizeof(err)));
    CHECK(strstr(err, "bad token") != NULL);

    const SongDef mismatch = { "t", 120, {
        { VOICE_PULSE_25, 1.0f, "C4/16 | C4/16" },
        { VOICE_TRIANGLE, 1.0f, "C3/16" },
    } };
    CHECK(!music_validate(&mismatch, err, sizeof(err)));
    CHECK(strstr(err, "bars") != NULL);

    const SongDef good = { "t", 120, {
        { VOICE_PULSE_25, 1.0f, "C4/4 Eb4/4 G4/4 Bb4/4 | C#5/8 -/8" },
        { VOICE_NOISE,    1.0f, "k/4 h/4 s/4 h/4 | k/8 s/8" },
    } };
    CHECK(music_validate(&good, err, sizeof(err)));
}

int main(void) {
    test_all_songs_render();
    printf("%-22s %s\n", "all_songs_render", g_failures ? "FAILED" : "ok");
    const int before = g_failures;
    test_validation_errors();
    printf("%-22s %s\n", "validation_errors", g_failures == before ? "ok" : "FAILED");
    printf("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
