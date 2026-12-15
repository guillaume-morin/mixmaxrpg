#ifndef MMR_PLATFORM_INPUT_H
#define MMR_PLATFORM_INPUT_H

/* ============================================================================
 * platform/input.h -- action-based keyboard + gamepad input, plus mouse.
 * Ported from adlez. The game uses only arrows, Space and Escape (plus the
 * mouse): the arrows move a focus between buttons and Space presses the
 * focused one (see ui/ui.h). There are no other key bindings.
 *
 * Per frame (driven from main.c):
 *   1. input_handle_event() for every SDL event (quit, gamepads, wheel)
 *   2. input_update() once: rotate current -> previous, sample devices
 *   3. game code queries input_held / input_pressed / input_released and
 *      the mouse_* helpers. Mouse position is in WINDOW coordinates; the
 *      app maps it to internal pixels with renderer_window_to_internal().
 * ========================================================================== */

#include <SDL3/SDL.h>
#include <stdbool.h>

typedef enum {
    ACTION_CONFIRM,     /**< Space / Enter / pad South: press the focused button */
    ACTION_UP,          /**< arrows / d-pad: move the focus */
    ACTION_DOWN,
    ACTION_LEFT,
    ACTION_RIGHT,
    ACTION_BACK,        /**< Escape / pad East: back (quits from the title) */
    ACTION_DEBUG,       /**< F1: debug grant, only with MMR_DEBUG=1 (dev) */
    ACTION_QUIT,        /**< window close button only */
    ACTION_COUNT
} Action;

typedef enum {
    MOUSE_LEFT,
    MOUSE_RIGHT,
    MOUSE_BUTTON_COUNT
} MouseButton;

typedef struct {
    bool         current[ACTION_COUNT];
    bool         previous[ACTION_COUNT];
    bool         quit_requested;
    SDL_Gamepad *gamepad;

    float        mouse_x;   /**< window coordinates */
    float        mouse_y;
    bool         mouse_current[MOUSE_BUTTON_COUNT];
    bool         mouse_previous[MOUSE_BUTTON_COUNT];
    bool         mouse_down[MOUSE_BUTTON_COUNT];  /**< between DOWN and UP events */
    bool         mouse_latch[MOUSE_BUTTON_COUNT]; /**< a DOWN arrived this frame */
    float        wheel_accum; /**< collected from events during the frame */
    float        wheel;       /**< wheel delta for this frame */
} Input;

bool input_init(Input *input);
void input_shutdown(Input *input);
void input_handle_event(Input *input, const SDL_Event *event);
void input_update(Input *input);

bool input_held(const Input *input, Action action);
bool input_pressed(const Input *input, Action action);
bool input_released(const Input *input, Action action);

bool mouse_held(const Input *input, MouseButton b);
bool mouse_pressed(const Input *input, MouseButton b);
bool mouse_released(const Input *input, MouseButton b);

#endif
