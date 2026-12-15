/* gfx/palette.c -- colour lookups for sim enums. See palette.h. */

#include "gfx/palette.h"

Color palette_tag_color(Tag tag) {
    switch (tag) {
    case TAG_TAUNT:    return C_RGB(226,  62,  74);
    case TAG_SHIELD:   return C_RGB(205, 215, 232);
    case TAG_BURN:     return C_RGB(254, 174,  52);
    case TAG_CHILL:    return C_RGB(150, 205, 250);
    case TAG_BLEED:    return C_RGB(232,  69,  55);
    case TAG_CRIT:     return C_RGB(254, 231,  97);
    case TAG_HEAL:     return C_RGB(139, 216, 125);
    case TAG_BLESSING: return C_RGB(246, 204,  84);
    case TAG_MARK:     return C_RGB(255, 112, 109);
    case TAG_COUNT:
    default:           return COL_TEXT;
    }
}

Color palette_class_color(ClassId cls) {
    switch (cls) {
    case CLASS_WARRIOR: return C_RGB( 74, 124, 214);
    case CLASS_PRIEST:  return C_RGB(246, 204,  84);
    case CLASS_MAGE:    return C_RGB(140,  86, 196);
    case CLASS_ROGUE:   return C_RGB(101, 165,  86);
    case CLASS_COUNT:
    default:            return COL_TEXT;
    }
}

Color palette_class_text(ClassId cls) {
    const Color c = palette_class_color(cls);
    /* Mix 45% toward white: keeps the hue, gains contrast on COL_WIN_*. */
    return C_RGB((Uint8)(c.r + (255 - c.r) * 45 / 100), (Uint8)(c.g + (255 - c.g) * 45 / 100),
                 (Uint8)(c.b + (255 - c.b) * 45 / 100));
}
