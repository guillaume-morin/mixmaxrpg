#ifndef MMR_SIM_EVENTS_H
#define MMR_SIM_EVENTS_H

/* ============================================================================
 * sim/events.h -- one-way channel from the simulation to the presentation.
 *
 * The sim pushes an event for everything the player should *see or hear*
 * (a hit, a crit, a heal, a death, a level up). The view drains the queue
 * each frame to spawn floating numbers, particles, flashes and sounds.
 *
 * The sim never depends on anyone draining the queue: when it is full the
 * oldest event is dropped. Headless code (tests, balance tool) simply
 * clears it.
 * ========================================================================== */

#include "sim/types.h"

typedef enum {
    SIDE_ALLY,
    SIDE_FOE,
} Side;

typedef enum {
    EV_ACTION,      /**< actor performed its action (drives lunge anim) */
    EV_DAMAGE,      /**< target took `amount` damage; `tag` = source tag or -1 */
    EV_HEAL,        /**< target healed `amount` */
    EV_SHIELD,      /**< target gained `amount` shield */
    EV_ABSORB,      /**< target's shield absorbed `amount`; actor = who gave it */
    EV_STATUS,      /**< tag `tag` applied to target */
    EV_DIED,        /**< target died */
    EV_WAVE_START,  /**< `value` = wave number; `crit` = 1 if boss wave */
    EV_FLOOR_CLEAR, /**< `value` = floor just cleared */
    EV_RELIC,       /**< `value` = relic index found */
    EV_LEVEL_UP,    /**< ally `target` reached level `value` */
    EV_UNLOCK,      /**< class `target` joined the guild */
    EV_GOLD,        /**< `amount` gold earned from foe `target` */
    EV_RUN_OVER,    /**< `value` = RunEnd */
} EventKind;

typedef struct {
    EventKind kind;
    Side      actor_side;
    int       actor;
    Side      target_side;
    int       target;
    Num       amount;
    int       tag;   /**< Tag or -1 */
    int       value;
    bool      crit;
} SimEvent;

#define EVENT_QUEUE_CAP 512

typedef struct {
    SimEvent items[EVENT_QUEUE_CAP];
    int      head;  /**< index of the oldest event */
    int      count;
} EventQueue;

void events_clear(EventQueue *q);
void events_push(EventQueue *q, const SimEvent *ev);
/** Pop the oldest event into *out. Returns false when empty. */
bool events_pop(EventQueue *q, SimEvent *out);

#endif
