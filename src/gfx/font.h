#ifndef MMR_GFX_FONT_H
#define MMR_GFX_FONT_H

/* ============================================================================
 * gfx/font.h -- 5x8 bitmap font, built at startup from string art
 * (font_glyphs.inc) into one white atlas texture. Colour is applied with
 * texture colour modulation, so one atlas serves every colour.
 *
 * Metrics: glyphs advance 6 px, lines are 9 px. At 320x180 that is 53
 * characters x 20 lines. Text is drawn with a 1 px drop shadow by default
 * (font_draw), which keeps it readable over the combat scene, as SNES
 * games did.
 * ========================================================================== */

#include "gfx/palette.h"

#include <SDL3/SDL.h>
#include <stdbool.h>

#define FONT_GLYPH_W 5
#define FONT_GLYPH_H 8
#define FONT_ADVANCE 6
#define FONT_LINE_H  9

typedef struct {
    SDL_Texture *atlas;
} Font;

bool font_init(Font *font, SDL_Renderer *renderer);
void font_shutdown(Font *font);

/** Width in pixels of a single line (no wrapping). */
int  font_text_width(const char *text);

/** Draw with a drop shadow. */
void font_draw(const Font *font, SDL_Renderer *r, int x, int y, const char *text, Color color);
/** Draw with a drop shadow, every pixel scaled by `scale` (titles). */
void font_draw_scaled(const Font *font, SDL_Renderer *r, int x, int y, const char *text,
                      Color color, int scale);
/** Draw without shadow. */
void font_draw_flat(const Font *font, SDL_Renderer *r, int x, int y, const char *text, Color color);

/**
 * Word-wrap `text` to `max_w` pixels and draw it (if font/r non-NULL).
 * Returns the number of lines. Call with font == NULL to only measure.
 */
int font_draw_wrapped(const Font *font, SDL_Renderer *r, int x, int y, int max_w,
                      const char *text, Color color);

#endif
