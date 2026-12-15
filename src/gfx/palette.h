#ifndef MMR_GFX_PALETTE_H
#define MMR_GFX_PALETTE_H

/* ============================================================================
 * gfx/palette.h -- named colours. Taken from the adlez sprites (dark plum
 * outline, saturated SNES-like hues) so both projects share a look.
 * Use these names instead of raw RGB anywhere in UI code.
 * ========================================================================== */

#include "sim/types.h"

#include <SDL3/SDL.h>

typedef struct {
    Uint8 r, g, b, a;
} Color;

#define C_RGB(r_, g_, b_)      ((Color){ (r_), (g_), (b_), 255 })
#define C_RGBA(r_, g_, b_, a_) ((Color){ (r_), (g_), (b_), (a_) })

/* Base */
#define COL_OUTLINE     C_RGB( 44,  30,  46)
#define COL_INK         C_RGB( 38,  43,  68)
#define COL_WHITE       C_RGB(248, 248, 248)
#define COL_TEXT        C_RGB(248, 240, 224)
#define COL_TEXT_DIM    C_RGB(160, 168, 196)
#define COL_TEXT_SHADOW C_RGB( 20,  16,  32)
#define COL_GOLD        C_RGB(246, 204,  84)
#define COL_GOLD_DARK   C_RGB(196, 136,  44)

/* Window frames (Secret of Mana style blue menus) */
#define COL_WIN_TOP     C_RGB( 56,  80, 168)
#define COL_WIN_BOTTOM  C_RGB( 28,  36, 104)
#define COL_WIN_BORDER  C_RGB(205, 215, 232)
#define COL_WIN_SHADE   C_RGB(128, 145, 178)

/* Buttons (wood, from the adlez tileset) */
#define COL_BTN         C_RGB(189, 108,  74)
#define COL_BTN_HOVER   C_RGB(234, 165, 108)
#define COL_BTN_DOWN    C_RGB(118,  59,  54)
#define COL_BTN_OFF     C_RGB( 90, 105, 136)
#define COL_BTN_HILITE  C_RGB(252, 188, 143)

/* Bars */
#define COL_HP          C_RGB(101, 200,  86)
#define COL_HP_LOW      C_RGB(232,  69,  55)
#define COL_SHIELD      C_RGB(150, 205, 250)
#define COL_XP          C_RGB(140,  86, 196)
#define COL_BAR_BACK    C_RGB( 38,  24,  40)

/* Feedback */
#define COL_DMG         C_RGB(248, 248, 248)
#define COL_DMG_TAKEN   C_RGB(255, 112, 109)
#define COL_CRIT        C_RGB(254, 231,  97)
#define COL_HEAL        C_RGB(139, 216, 125)

Color palette_tag_color(Tag tag);
Color palette_class_color(ClassId cls);
/** Class colour brightened for text on blue windows. */
Color palette_class_text(ClassId cls);

#endif
