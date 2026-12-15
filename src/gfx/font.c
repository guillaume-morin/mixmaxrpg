/* ============================================================================
 * gfx/font.c -- bitmap font atlas and text drawing. See font.h.
 *
 * Atlas layout: 95 glyphs (ASCII 32..126) in a 16-column grid of
 * FONT_GLYPH_W x FONT_GLYPH_H cells. Pixels are white RGBA so colour
 * modulation gives any colour.
 * ========================================================================== */

#include "gfx/font.h"

#include "platform/sprite.h"

#include <string.h>

#define FIRST_CHAR  32
#define GLYPH_COUNT 95
#define ATLAS_COLS  16
#define ATLAS_ROWS  ((GLYPH_COUNT + ATLAS_COLS - 1) / ATLAS_COLS)
#define ATLAS_W     (ATLAS_COLS * FONT_GLYPH_W)
#define ATLAS_H     (ATLAS_ROWS * FONT_GLYPH_H)

typedef struct {
    char        ch;
    const char *rows[FONT_GLYPH_H];
} GlyphArt;

#define GLYPH(c, r0, r1, r2, r3, r4, r5, r6, r7) { (c), { r0, r1, r2, r3, r4, r5, r6, r7 } }

static const GlyphArt GLYPHS[GLYPH_COUNT] = {
#include "gfx/font_glyphs.inc"
};

bool font_init(Font *font, SDL_Renderer *renderer) {
    *font = (Font){0};
    Uint32 *px = (Uint32 *)SDL_calloc((size_t)ATLAS_W * ATLAS_H, sizeof(Uint32));
    if (!px) return false;

    for (int g = 0; g < GLYPH_COUNT; g++) {
        const int ox = (g % ATLAS_COLS) * FONT_GLYPH_W;
        const int oy = (g / ATLAS_COLS) * FONT_GLYPH_H;
        for (int y = 0; y < FONT_GLYPH_H; y++) {
            const char *row = GLYPHS[g].rows[y];
            for (int x = 0; x < FONT_GLYPH_W; x++) {
                /* 0xFFFFFFFF = opaque white in any byte order. */
                if (row[x] == '#') px[(oy + y) * ATLAS_W + ox + x] = 0xFFFFFFFFu;
            }
        }
    }

    Sprite sprite;
    const bool ok = sprite_create_from_pixels(&sprite, renderer, ATLAS_W, ATLAS_H, px);
    SDL_free(px);
    if (!ok) return false;
    SDL_SetTextureBlendMode(sprite.texture, SDL_BLENDMODE_BLEND);
    font->atlas = sprite.texture;
    return true;
}

void font_shutdown(Font *font) {
    if (font->atlas) SDL_DestroyTexture(font->atlas);
    *font = (Font){0};
}

int font_text_width(const char *text) {
    const int n = (int)strlen(text);
    return n > 0 ? n * FONT_ADVANCE - 1 : 0;
}

static void draw_run_scaled(const Font *font, SDL_Renderer *r, int x, int y, const char *text,
                            int len, Color c, int scale) {
    SDL_SetTextureColorMod(font->atlas, c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(font->atlas, c.a);
    for (int i = 0; i < len; i++) {
        int code = (unsigned char)text[i];
        if (code < FIRST_CHAR || code >= FIRST_CHAR + GLYPH_COUNT) code = '?';
        const int g = code - FIRST_CHAR;
        if (code != ' ') {
            const SDL_FRect src = { (float)((g % ATLAS_COLS) * FONT_GLYPH_W),
                                    (float)((g / ATLAS_COLS) * FONT_GLYPH_H),
                                    FONT_GLYPH_W, FONT_GLYPH_H };
            const SDL_FRect dst = { (float)(x + i * FONT_ADVANCE * scale), (float)y,
                                    (float)(FONT_GLYPH_W * scale), (float)(FONT_GLYPH_H * scale) };
            SDL_RenderTexture(r, font->atlas, &src, &dst);
        }
    }
}

static void draw_run(const Font *font, SDL_Renderer *r, int x, int y, const char *text, int len,
                     Color c) {
    draw_run_scaled(font, r, x, y, text, len, c, 1);
}

void font_draw_scaled(const Font *font, SDL_Renderer *r, int x, int y, const char *text,
                      Color c, int scale) {
    if (scale < 1) scale = 1;
    const int len = (int)strlen(text);
    Color shadow = COL_TEXT_SHADOW;
    shadow.a = c.a;
    draw_run_scaled(font, r, x + scale, y + scale, text, len, shadow, scale);
    draw_run_scaled(font, r, x, y, text, len, c, scale);
}

void font_draw_flat(const Font *font, SDL_Renderer *r, int x, int y, const char *text, Color c) {
    draw_run(font, r, x, y, text, (int)strlen(text), c);
}

void font_draw(const Font *font, SDL_Renderer *r, int x, int y, const char *text, Color c) {
    const int len = (int)strlen(text);
    Color shadow = COL_TEXT_SHADOW;
    shadow.a = c.a;
    draw_run(font, r, x + 1, y + 1, text, len, shadow);
    draw_run(font, r, x, y, text, len, c);
}

int font_draw_wrapped(const Font *font, SDL_Renderer *r, int x, int y, int max_w,
                      const char *text, Color c) {
    const int max_chars = max_w / FONT_ADVANCE > 0 ? max_w / FONT_ADVANCE : 1;
    int lines = 0;
    const char *p = text;
    while (*p) {
        /* Take as many whole words as fit on this line. */
        int len = 0, last_space = -1;
        while (p[len] && p[len] != '\n' && len < max_chars) {
            if (p[len] == ' ') last_space = len;
            len++;
        }
        int take = len, skip = 0;
        if (p[len] && p[len] != '\n' && p[len] != ' ' && last_space > 0) {
            take = last_space;
            skip = 1;
        } else if (p[len] == ' ' || p[len] == '\n') {
            skip = 1;
        }
        if (font && r) {
            Color shadow = COL_TEXT_SHADOW;
            shadow.a = c.a;
            draw_run(font, r, x + 1, y + lines * FONT_LINE_H + 1, p, take, shadow);
            draw_run(font, r, x, y + lines * FONT_LINE_H, p, take, c);
        }
        lines++;
        p += take + skip;
    }
    return lines;
}
