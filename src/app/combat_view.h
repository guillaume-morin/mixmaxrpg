#ifndef MMR_APP_COMBAT_VIEW_H
#define MMR_APP_COMBAT_VIEW_H

/* ============================================================================
 * app/combat_view.h -- the live battle scene (openspec/specs/rendering:
 * "Battle scene", "Combat feedback").
 *
 * Reads sim state to draw the party and foes; consumes sim events to spawn
 * feedback: floating numbers, lunges, hit flashes, particles, banners. Holds
 * only cosmetic state, so dropping it never changes the game.
 *
 * Audio is not played here: combat_view_on_event returns a SoundCue and the
 * app decides whether/how to play it.
 * ========================================================================== */

#include "gfx/art.h"
#include "gfx/font.h"
#include "platform/fx.h"
#include "sim/sim.h"

#define VIEW_MAX_FLOATS 48
#define VIEW_SCENE_X    0
#define VIEW_SCENE_Y    12
#define VIEW_SCENE_W    320
#define VIEW_SCENE_H    96

typedef enum {
    CUE_NONE,
    CUE_HIT,
    CUE_CRIT,
    CUE_HEAL,
    CUE_FOE_DIED,
    CUE_ALLY_DIED,
    CUE_LEVEL_UP,
    CUE_BOSS,
    CUE_RELIC,
    CUE_UNLOCK,
    CUE_FLOOR,
    CUE_CLICK,
    CUE_COUNT
} SoundCue;

typedef struct {
    bool  active;
    float x, y, vy;
    float life, max_life;
    Color color;
    char  text[16];
} FloatText;

typedef struct {
    float lunge;  /**< seconds left in the attack lunge */
    float flash;  /**< seconds left in the hit flash */
    float fade;   /**< foes: seconds left in the death fade */
} UnitAnim;

typedef struct {
    FloatText floats[VIEW_MAX_FLOATS];
    UnitAnim  ally[CLASS_COUNT];
    UnitAnim  foe[BAL_MAX_FOES];
    char      banner[48];
    Color     banner_color;
    float     banner_timer;
    float     time;
} CombatView;

/** Player options that change the feedback (openspec/specs/screens, "Options"). */
typedef struct {
    bool screen_shake;   /**< shake the scene on crits, boss kills and deaths */
    bool damage_numbers; /**< floating damage and healing numbers */
} ViewOptions;

void combat_view_reset(CombatView *v);
void combat_view_update(CombatView *v, float dt);
/** Turn one sim event into feedback; returns the sound to play. */
SoundCue combat_view_on_event(CombatView *v, Fx *fx, const Sim *sim, const SimEvent *ev,
                              ViewOptions opts);
void combat_view_draw(const CombatView *v, const Sim *sim, const Art *art, const Font *font,
                      const Fx *fx, SDL_Renderer *r);

/** Show a centred banner over the scene. */
void combat_view_banner(CombatView *v, const char *text, Color color);

#endif
