/* ============================================================================
 * platform/input.c -- physical input -> Actions. Ported from adlez.
 *
 * The whole key/button mapping lives in input_update(). Remap there.
 * ========================================================================== */

#include "platform/input.h"

#include <string.h>

bool input_init(Input *input) {
    memset(input, 0, sizeof(*input));
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
        SDL_Log("SDL_InitSubSystem(SDL_INIT_GAMEPAD) failed: %s", SDL_GetError());
        return false;
    }
    int count = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    if (ids) {
        if (count > 0) input->gamepad = SDL_OpenGamepad(ids[0]);
        SDL_free(ids);
    }
    return true;
}

void input_shutdown(Input *input) {
    if (input->gamepad) {
        SDL_CloseGamepad(input->gamepad);
        input->gamepad = NULL;
    }
    SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}

void input_handle_event(Input *input, const SDL_Event *event) {
    switch (event->type) {
    case SDL_EVENT_QUIT:
        input->quit_requested = true;
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        input->wheel_accum += event->wheel.y;
        break;
    case SDL_EVENT_MOUSE_MOTION:
        input->mouse_x = event->motion.x;
        input->mouse_y = event->motion.y;
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP: {
        /* Buttons come from events, not SDL_GetMouseState: a tap whose DOWN
         * and UP arrive in the same frame still counts as one press. */
        const int b = event->button.button == SDL_BUTTON_LEFT    ? MOUSE_LEFT
                    : event->button.button == SDL_BUTTON_RIGHT   ? MOUSE_RIGHT
                                                                 : -1;
        if (b < 0) break;
        input->mouse_x = event->button.x;
        input->mouse_y = event->button.y;
        if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            input->mouse_down[b]  = true;
            input->mouse_latch[b] = true;
        } else {
            input->mouse_down[b] = false;
        }
        break;
    }
    case SDL_EVENT_GAMEPAD_ADDED:
        if (!input->gamepad) input->gamepad = SDL_OpenGamepad(event->gdevice.which);
        break;
    case SDL_EVENT_GAMEPAD_REMOVED:
        if (input->gamepad && SDL_GetGamepadID(input->gamepad) == event->gdevice.which) {
            SDL_CloseGamepad(input->gamepad);
            input->gamepad = NULL;
        }
        break;
    default:
        break;
    }
}

void input_update(Input *input) {
    memcpy(input->previous, input->current, sizeof(input->current));
    memset(input->current, 0, sizeof(input->current));
    memcpy(input->mouse_previous, input->mouse_current, sizeof(input->mouse_current));

    bool *a = input->current;
    const bool *kb = SDL_GetKeyboardState(NULL);
    if (kb[SDL_SCANCODE_SPACE] || kb[SDL_SCANCODE_RETURN] || kb[SDL_SCANCODE_KP_ENTER])
        a[ACTION_CONFIRM] = true;
    if (kb[SDL_SCANCODE_UP])     a[ACTION_UP]    = true;
    if (kb[SDL_SCANCODE_DOWN])   a[ACTION_DOWN]  = true;
    if (kb[SDL_SCANCODE_LEFT])   a[ACTION_LEFT]  = true;
    if (kb[SDL_SCANCODE_RIGHT])  a[ACTION_RIGHT] = true;
    if (kb[SDL_SCANCODE_ESCAPE]) a[ACTION_BACK]  = true;
    if (kb[SDL_SCANCODE_F1])     a[ACTION_DEBUG] = true;

    if (input->gamepad) {
        SDL_Gamepad *g = input->gamepad;
        if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_SOUTH))     a[ACTION_CONFIRM] = true;
        if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_UP))   a[ACTION_UP]      = true;
        if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_DOWN)) a[ACTION_DOWN]    = true;
        if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_LEFT)) a[ACTION_LEFT]    = true;
        if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_DPAD_RIGHT)) a[ACTION_RIGHT]  = true;
        if (SDL_GetGamepadButton(g, SDL_GAMEPAD_BUTTON_EAST))      a[ACTION_BACK]    = true;
    }

    for (int b = 0; b < MOUSE_BUTTON_COUNT; b++) {
        input->mouse_current[b] = input->mouse_down[b] || input->mouse_latch[b];
        input->mouse_latch[b]   = false;
    }

    input->wheel       = input->wheel_accum;
    input->wheel_accum = 0.0f;

    if (input->quit_requested) a[ACTION_QUIT] = true;
}

bool input_held(const Input *input, Action action) {
    return input->current[action];
}

bool input_pressed(const Input *input, Action action) {
    return input->current[action] && !input->previous[action];
}

bool input_released(const Input *input, Action action) {
    return !input->current[action] && input->previous[action];
}

bool mouse_held(const Input *input, MouseButton b) {
    return input->mouse_current[b];
}

bool mouse_pressed(const Input *input, MouseButton b) {
    return input->mouse_current[b] && !input->mouse_previous[b];
}

bool mouse_released(const Input *input, MouseButton b) {
    return !input->mouse_current[b] && input->mouse_previous[b];
}
