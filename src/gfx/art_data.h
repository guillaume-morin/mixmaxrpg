#ifndef MMR_GFX_ART_DATA_H
#define MMR_GFX_ART_DATA_H

/* ============================================================================
 * gfx/art_data.h -- raw string-art tables. Internal to gfx/: only art.c
 * should include this. Index order of art_data_sprite() == SpriteId.
 * ========================================================================== */

#include <SDL3/SDL.h>
#include <stdbool.h>

typedef struct {
    char  key;
    Uint8 rgb[3];
} PaletteEntry;

typedef struct {
    const char *const *rows;
    int                height;
} SpriteArt;

const SpriteArt *art_data_sprite(int index);
int              art_data_sprite_count(void);
/** Look up a palette letter; false for '.' / unknown (transparent). */
bool             art_data_palette(char key, Uint8 rgb[3]);

#endif
