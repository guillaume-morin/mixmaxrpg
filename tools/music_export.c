/* ============================================================================
 * tools/music_export.c -- render every song to a WAV file, to listen to the
 * soundtrack (and to edits of sound/music_data.c) without starting the game.
 *
 *   ./build/bin/minmaxrpg_music [output folder]     (default: current folder)
 *   make music                                       (writes to build/music/)
 * ========================================================================== */

#include "sound/music.h"

#include <stdint.h>
#include <stdio.h>

#define RATE 44100

static void put16(FILE *f, uint16_t v) {
    fputc(v & 0xFF, f);
    fputc(v >> 8, f);
}

static void put32(FILE *f, uint32_t v) {
    put16(f, (uint16_t)(v & 0xFFFF));
    put16(f, (uint16_t)(v >> 16));
}

static int write_wav(const char *path, const PcmBuffer *pcm) {
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    const uint32_t data = (uint32_t)pcm->frames * 2u;
    fwrite("RIFF", 1, 4, f);
    put32(f, 36u + data);
    fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16);         /* fmt chunk size */
    put16(f, 1);          /* PCM */
    put16(f, 1);          /* mono */
    put32(f, RATE);
    put32(f, RATE * 2u);  /* byte rate */
    put16(f, 2);          /* block align */
    put16(f, 16);         /* bits */
    fwrite("data", 1, 4, f);
    put32(f, data);
    for (int i = 0; i < pcm->frames; i++) put16(f, (uint16_t)pcm->samples[i]);
    return fclose(f) == 0;
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    int failures = 0;
    for (int s = 0; s < SONG_COUNT; s++) {
        const SongDef *song = music_song((SongId)s);
        char err[160], path[512];
        PcmBuffer pcm;
        if (!music_render(song, RATE, &pcm, err, sizeof(err))) {
            fprintf(stderr, "error: %s\n", err);
            failures++;
            continue;
        }
        snprintf(path, sizeof(path), "%s/%s.wav", dir, song->name);
        if (write_wav(path, &pcm)) {
            printf("%-8s %5.1f s  -> %s\n", song->name, pcm.frames / (double)RATE, path);
        } else {
            fprintf(stderr, "error: cannot write %s\n", path);
            failures++;
        }
        music_free(&pcm);
    }
    return failures ? 1 : 0;
}
