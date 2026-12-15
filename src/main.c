/* ============================================================================
 * main.c -- entry point and fixed-timestep main loop (adlez pattern).
 *
 * The ONLY file that calls SDL_Init / SDL_Quit. Owns Renderer, Input, Audio
 * and App on the stack. Init order: SDL -> renderer -> input -> audio ->
 * app; shutdown in reverse. Audio failing is not fatal (the game runs
 * silent), everything else is.
 *
 * Loop (Glenn Fiedler's "Fix Your Timestep"):
 *   poll events -> input_update -> accumulate wall time ->
 *   app_update(1/60) zero or more times -> app_frame (draw + UI) -> present
 * The accumulator is capped to avoid the spiral of death after a stall.
 *
 * Dev hooks:
 *   MMR_SCREENSHOT=out.png   write the internal 320x180 frame to a PNG at
 *   MMR_SCREENSHOT_FRAME=N   frame N (default 60), then quit.
 *   MMR_CLICK=x,y,N[;x,y,N]   at frame N, send a real left click at window
 *                             point (x, y) through the SDL event queue
 *                             (tests the whole mouse path, unlike MMR_MOUSE).
 *                             Up to 16 clicks, separated by ';'.
 *   MMR_KEYS=key@N[;key@N]    press a key on frame N (up, down, left, right,
 *                             space, esc), injected after input sampling
 *                             (automated keyboard tests). Up to 32 presses.
 *
 * Quitting: the window close button quits from anywhere (the open slot is
 * saved in app_shutdown). Esc quits only from the title screen.
 * ========================================================================== */

#include "app/app.h"
#include "platform/audio.h"
#include "platform/input.h"
#include "platform/renderer.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <stdio.h>
#include <stdlib.h>

#define WINDOW_TITLE    "MinMaxRPG (prototype)"
#define INITIAL_SCALE   4
#define UPDATE_HZ       60
#define MAX_STEPS_FRAME 5

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    Renderer renderer = {0};
    if (!renderer_init(&renderer, WINDOW_TITLE, INITIAL_SCALE)) {
        SDL_Quit();
        return 1;
    }

    Input input = {0};
    if (!input_init(&input)) {
        renderer_shutdown(&renderer);
        SDL_Quit();
        return 1;
    }

    Audio audio = {0};
    const bool has_audio = audio_init(&audio);
    if (!has_audio) {
        SDL_Log("Audio unavailable, running silent.");
        audio.spec.freq = 44100; /* lets tone generation still work */
        audio.spec.channels = 1;
        audio.spec.format = SDL_AUDIO_S16;
    }
    /* Volumes are applied by the app from the player's settings. */

    /* App is large (sim + view state): keep it off the stack. */
    App *app = (App *)SDL_calloc(1, sizeof(App));
    if (!app || !app_init(app, &renderer, &input, &audio)) {
        SDL_free(app);
        if (has_audio) audio_shutdown(&audio);
        input_shutdown(&input);
        renderer_shutdown(&renderer);
        SDL_Quit();
        return 1;
    }

    const char *shot_path  = SDL_getenv("MMR_SCREENSHOT");
    const char *shot_frame = SDL_getenv("MMR_SCREENSHOT_FRAME");
    const int   shot_at    = shot_frame ? atoi(shot_frame) : 60;

    const Uint64 step_ns     = SDL_NS_PER_SECOND / UPDATE_HZ;
    const float  dt          = 1.0f / (float)UPDATE_HZ;
    Uint64       last_ticks  = SDL_GetTicksNS();
    Uint64       accumulator = 0;
    int          frame       = 0;

    enum { MAX_CLICKS = 16 };
    int clicks[MAX_CLICKS][3];
    int click_count = 0;
    for (const char *p = SDL_getenv("MMR_CLICK"); p && *p && click_count < MAX_CLICKS;) {
        if (sscanf(p, "%d,%d,%d", &clicks[click_count][0], &clicks[click_count][1],
                   &clicks[click_count][2]) == 3) {
            click_count++;
        }
        p = SDL_strchr(p, ';');
        if (p) p++;
    }

    enum { MAX_KEYS = 32 };
    int keys[MAX_KEYS][2];
    int key_count = 0;
    for (const char *p = SDL_getenv("MMR_KEYS"); p && *p && key_count < MAX_KEYS;) {
        static const struct { const char *name; Action action; } NAMES[] = {
            { "up", ACTION_UP }, { "down", ACTION_DOWN }, { "left", ACTION_LEFT },
            { "right", ACTION_RIGHT }, { "space", ACTION_CONFIRM }, { "esc", ACTION_BACK },
        };
        char name[16] = "";
        int  at       = -1;
        if (sscanf(p, "%15[a-z]@%d", name, &at) == 2) {
            for (size_t n = 0; n < sizeof(NAMES) / sizeof(NAMES[0]); n++) {
                if (SDL_strcmp(name, NAMES[n].name) == 0) {
                    keys[key_count][0] = (int)NAMES[n].action;
                    keys[key_count][1] = at;
                    key_count++;
                }
            }
        }
        p = SDL_strchr(p, ';');
        if (p) p++;
    }

    bool running = true;
    while (running) {
        for (int c = 0; c < click_count; c++) {
            if (frame != clicks[c][2] && frame != clicks[c][2] + 1) continue;
            SDL_Event e;
            SDL_zero(e);
            e.type = frame == clicks[c][2] ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
            e.button.windowID = SDL_GetWindowID(renderer.window);
            e.button.button   = SDL_BUTTON_LEFT;
            e.button.down     = frame == clicks[c][2];
            e.button.x        = (float)clicks[c][0];
            e.button.y        = (float)clicks[c][1];
            SDL_PushEvent(&e);
        }
        SDL_Event event;
        while (SDL_PollEvent(&event)) input_handle_event(&input, &event);
        input_update(&input);
        for (int k = 0; k < key_count; k++) {
            if (keys[k][1] == frame) input.current[keys[k][0]] = true;
        }
        if (input_held(&input, ACTION_QUIT) || app->quit_requested) break;

        const Uint64 now = SDL_GetTicksNS();
        accumulator += now - last_ticks;
        last_ticks = now;
        if (accumulator > step_ns * MAX_STEPS_FRAME) accumulator = step_ns * MAX_STEPS_FRAME;

        /* Headless screenshot runs advance exactly one step per frame. */
        if (shot_path) accumulator = step_ns;

        int steps = 0;
        while (accumulator >= step_ns && steps < MAX_STEPS_FRAME) {
            app_update(app, dt);
            accumulator -= step_ns;
            steps++;
        }

        renderer_begin_frame(&renderer);
        app_frame(app);
        frame++;
        if (shot_path && frame == shot_at) {
            renderer_save_screenshot(&renderer, shot_path);
            running = false;
        }
        renderer_end_frame(&renderer);
    }

    app_shutdown(app);
    SDL_free(app);
    if (has_audio) audio_shutdown(&audio);
    input_shutdown(&input);
    renderer_shutdown(&renderer);
    SDL_Quit();
    return 0;
}
