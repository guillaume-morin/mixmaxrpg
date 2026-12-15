/* ============================================================================
 * gfx/art_data.c -- sprite pixels as string art.
 *
 * One character = one pixel. '.' is transparent; every other character is a
 * palette entry from PALETTE below. Sprites face RIGHT. To edit a sprite,
 * edit its rows; to add one, add an array, a SpriteId in art.h and a row in
 * SPRITES (same order as SpriteId).
 * ========================================================================== */

#include "gfx/art_data.h"

#include <stddef.h>

static const PaletteEntry PALETTE[] = {
    { 'o', {  44,  30,  46 } }, /* outline */
    { 'w', { 248, 248, 248 } }, /* white */
    { 's', { 252, 216, 182 } }, /* skin */
    { 'S', { 222, 158, 128 } }, /* skin shade */
    { 'h', { 205, 215, 232 } }, /* steel */
    { 'H', { 128, 145, 178 } }, /* steel shade */
    { 'b', {  74, 124, 214 } }, /* blue */
    { 'B', {  46,  82, 164 } }, /* blue shade */
    { 'r', { 226,  62,  74 } }, /* red */
    { 'R', { 150,  36,  52 } }, /* red shade */
    { 'y', { 246, 204,  84 } }, /* gold */
    { 'Y', { 196, 136,  44 } }, /* gold shade */
    { 'n', { 140,  92,  60 } }, /* leather */
    { 'N', {  92,  56,  40 } }, /* leather shade */
    { 'g', { 101, 165,  86 } }, /* green */
    { 'G', {  52, 108,  60 } }, /* green shade */
    { 'l', { 139, 216, 125 } }, /* light green */
    { 'p', { 140,  86, 196 } }, /* purple */
    { 'P', {  88,  50, 128 } }, /* purple shade */
    { 'k', {  38,  43,  68 } }, /* ink */
    { 'K', {  82,  96, 124 } }, /* slate */
    { 'c', {  67, 225, 179 } }, /* slime */
    { 'C', {  37, 149, 106 } }, /* slime shade */
    { 'L', { 160, 255, 224 } }, /* slime light */
    { 'm', { 232, 224, 200 } }, /* bone */
    { 'M', { 160, 150, 132 } }, /* bone shade */
    { 'f', { 254, 174,  52 } }, /* flame */
    { 'F', { 232,  69,  55 } }, /* flame red */
    { 'i', { 150, 205, 250 } }, /* ice */
    { 'I', {  72, 140, 220 } }, /* ice shade */
    { 'v', { 192, 203, 220 } }, /* silver */
};

static const char *const ART_WARRIOR[] = {
    "......rr........",
    ".....orRo.......",
    "....ohhhho......",
    "...ohhhhhho.....",
    "...ohhkkkHo.....",
    "...ohhhhhHo.....",
    "....oHHHHo...o..",
    "...obbbbbbo.ovo.",
    "..obbbybbbbo.ovo",
    "..ohbbybbBsooovo",
    "..ohbbybbBsoovo.",
    "..ohBbbbbBo.oo..",
    "...onnnnnno.....",
    "...obbo.obbo....",
    "...onno.onno....",
    "....oo...oo.....",
};

static const char *const ART_PRIEST[] = {
    "................",
    ".....oooo.......",
    "....owwwwo......",
    "...owwyywwo.....",
    "...owssssSo.....",
    "...ows.k.So.....",
    "...owssssSo.....",
    "..owwwyywwwo....",
    "..owwwyywwwwo...",
    ".owwyyyyyywwso..",
    ".owSwwyywwwSso..",
    "..owwwyywwwwo...",
    "..owwwwwwwwwo...",
    "..oSwwwwwwwSo...",
    "...oooooooooo...",
    "................",
};

static const char *const ART_MAGE[] = {
    "......oo........",
    ".....opPo.......",
    "....oppPo.......",
    "....opppPo......",
    "...oppyppPo.....",
    "..oooooooooo....",
    "...ossssSo...oy.",
    "...os.k.So..oyfo",
    "...oSssSSo...on.",
    "..opppppppo..on.",
    "..oppppppsso.on.",
    "..opPpppPpoooon.",
    "..opPpppPpo..on.",
    "..oPPPPPPPPo.on.",
    "...oooooooo..oo.",
    "................",
};

static const char *const ART_ROGUE[] = {
    "................",
    ".....oooo.......",
    "....oGGGGo......",
    "...oGggggGo.....",
    "...oGsssSGo.....",
    "...oGk.ksGo.....",
    "...oGssSSGo.....",
    "...ookkkkoo.....",
    "..okkGggkkko....",
    "..okGgggGkso.o..",
    "..okGgggGksoovo.",
    "..okkkkkkkoovo..",
    "...onnnnnno.o...",
    "...okko.okko....",
    "...oNNo.oNNo....",
    "....oo...oo.....",
};

static const char *const ART_SLIME[] = {
    "................",
    "................",
    "................",
    "................",
    "................",
    "......oooo......",
    "....ooLLccoo....",
    "...oLLcccccco...",
    "..oLcccccccCco..",
    "..occkcccckcco..",
    ".occcccccccccCo.",
    ".occcccccccccCo.",
    ".oCcccccccccCCo.",
    "..oCCCCCCCCCCo..",
    "...oooooooooo...",
    "................",
};

static const char *const ART_BAT[] = {
    "................",
    "................",
    "................",
    "................",
    "..o..........o..",
    ".oPo..oo.oo.oPo.",
    ".oPPo.oPPPo.oPPo",
    "oPpPPoPpppPoPPpo",
    "oPppPPppppppPppo",
    "oPpoPPpwppwpPopo",
    ".oo.oPppppppPoo.",
    ".....oPpFFpPo...",
    "......oPppPo....",
    ".......oPPo.....",
    "........oo......",
    "................",
};

static const char *const ART_GOBLIN[] = {
    "................",
    "................",
    "....oo....oo....",
    "...ogloooolgo...",
    "....oglllllgo...",
    "....olkllklgo...",
    "....ollllllgo...",
    "..oo.oGllGGo....",
    "..oMo.onnnno....",
    "..oMoonNnnnNo...",
    "..oMognnnnnGgo..",
    "...ooonnnnnno...",
    ".....oNNNNNo....",
    ".....ogo.ogo....",
    ".....oGo.oGo....",
    "......o...o.....",
};

static const char *const ART_SKELETON[] = {
    "................",
    ".....oooooo.....",
    "....ommmmmmo....",
    "....omkmmkmo....",
    "....ommmmmmo....",
    ".....omkkmo.....",
    "......oooo......",
    "..o..ommmmo.....",
    ".omo.omMmMo.....",
    ".omoommmmmmo....",
    ".omomMmMmMmMo...",
    ".omoo.mmmmoMo...",
    ".omo..oMMMo.o...",
    "..o...omomo.....",
    "......omomo.....",
    ".....oo.oo......",
};

static const char *const ART_CROWN[] = {
    "o.o.o.o",
    "oyoyoyo",
    "oyyyyyo",
    "oYyYyYo",
    "ooooooo",
};

static const char *const ART_ICO_TAUNT[] = {
    "..oooo..",
    ".orrrro.",
    "orrwwrro",
    "orrwwrro",
    "orrwwrro",
    ".orrrro.",
    "..orro..",
    "...oo...",
};

static const char *const ART_ICO_SHIELD[] = {
    "oooooooo",
    "ohhhhhHo",
    "ohhhhhHo",
    "ohhhhhHo",
    ".ohhhHo.",
    ".ohhHHo.",
    "..ohHo..",
    "...oo...",
};

static const char *const ART_ICO_BURN[] = {
    "...o....",
    "..ofo...",
    "..offo.o",
    ".offfoof",
    ".ofyffFo",
    "ofyyyfFo",
    "ofyyfFFo",
    ".oooooo.",
};

static const char *const ART_ICO_CHILL[] = {
    "...oo...",
    "..oiio..",
    ".ooiioo.",
    "oiiwwiio",
    "oiiwwiio",
    ".ooiioo.",
    "..oiio..",
    "...oo...",
};

static const char *const ART_ICO_BLEED[] = {
    "...oo...",
    "..orro..",
    "..orro..",
    ".orrrro.",
    "orwrrrRo",
    "orrrrrRo",
    ".oRRRRo.",
    "..oooo..",
};

static const char *const ART_ICO_CRIT[] = {
    "...oo...",
    "..oyyo..",
    "ooyyyyoo",
    "oyyyyyYo",
    ".oyyyYo.",
    ".oyYoYo.",
    "oYYoooYo",
    "ooo..ooo",
};

static const char *const ART_ICO_HEAL[] = {
    "..oooo..",
    "..ogGo..",
    "ooogGooo",
    "oggggGGo",
    "oGGggGGo",
    "oooGGooo",
    "..oGGo..",
    "..oooo..",
};

static const char *const ART_ICO_BLESSING[] = {
    ".oooooo.",
    "oy....yo",
    ".oooooo.",
    "...oo...",
    "..oyyo..",
    ".oyyyyo.",
    "..oyyo..",
    "...oo...",
};

static const char *const ART_ICO_MARK[] = {
    "..oooo..",
    ".orrrro.",
    "orooooro",
    "orowwoRo",
    "orowwoRo",
    "orooooRo",
    ".oRRRRo.",
    "..oooo..",
};

static const char *const ART_ICO_GOLD[] = {
    "..oooo..",
    ".oyyyyo.",
    "oyyYYyYo",
    "oyYyyyYo",
    "oyYyyyYo",
    "oyyYYYYo",
    ".oYYYYo.",
    "..oooo..",
};

static const char *const ART_ICO_POINT[] = {
    "...oo...",
    "..owwo..",
    "oooywooo",
    "owyyyywo",
    ".oyyyyo.",
    ".oyooyo.",
    "oyo..oyo",
    "oo....oo",
};

static const char *const ART_ICO_LOCK[] = {
    "..oooo..",
    ".oKooKo.",
    ".oo..oo.",
    "oooooooo",
    "ohhhhhHo",
    "ohhkkhHo",
    "oHHHHHHo",
    "oooooooo",
};

#define ART(a) { a, (int)(sizeof(a) / sizeof(a[0])) }

static const SpriteArt SPRITES[] = {
    ART(ART_WARRIOR),
    ART(ART_PRIEST),
    ART(ART_MAGE),
    ART(ART_ROGUE),
    ART(ART_SLIME),
    ART(ART_BAT),
    ART(ART_GOBLIN),
    ART(ART_SKELETON),
    ART(ART_CROWN),
    ART(ART_ICO_TAUNT),
    ART(ART_ICO_SHIELD),
    ART(ART_ICO_BURN),
    ART(ART_ICO_CHILL),
    ART(ART_ICO_BLEED),
    ART(ART_ICO_CRIT),
    ART(ART_ICO_HEAL),
    ART(ART_ICO_BLESSING),
    ART(ART_ICO_MARK),
    ART(ART_ICO_GOLD),
    ART(ART_ICO_POINT),
    ART(ART_ICO_LOCK),
};

const SpriteArt *art_data_sprite(int index) {
    if (index < 0 || index >= (int)(sizeof(SPRITES) / sizeof(SPRITES[0]))) return NULL;
    return &SPRITES[index];
}

int art_data_sprite_count(void) {
    return (int)(sizeof(SPRITES) / sizeof(SPRITES[0]));
}

bool art_data_palette(char key, Uint8 rgb[3]) {
    for (size_t i = 0; i < sizeof(PALETTE) / sizeof(PALETTE[0]); i++) {
        if (PALETTE[i].key == key) {
            rgb[0] = PALETTE[i].rgb[0];
            rgb[1] = PALETTE[i].rgb[1];
            rgb[2] = PALETTE[i].rgb[2];
            return true;
        }
    }
    return false;
}
