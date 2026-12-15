#ifndef MMR_APP_APP_H
#define MMR_APP_APP_H

/* ============================================================================
 * app/app.h -- top-level orchestrator (the equivalent of adlez's game.c).
 *
 * Owns the presentation resources (font, art, fx, ui, sounds), the Sim and
 * the CombatView, and knows which screen is showing. main.c drives it:
 *
 *   app_update(dt)   fixed 60 Hz: advances the sim (x speed), feeds sim
 *                    events to the view, autosaves, switches screens
 *   app_frame()      once per rendered frame: the current screen draws
 *                    itself and handles its widgets (immediate-mode UI)
 *
 * Dependency direction: app -> ui -> gfx -> platform, and app -> sim.
 * The sim never includes anything from app/, ui/, gfx/ or platform/.
 * ========================================================================== */

#include "app/combat_view.h"
#include "app/damage_meter.h"
#include "app/settings.h"
#include "app/slots.h"
#include "gfx/art.h"
#include "gfx/font.h"
#include "platform/audio.h"
#include "platform/fx.h"
#include "platform/input.h"
#include "platform/renderer.h"
#include "sim/sim.h"
#include "sound/music.h"
#include "ui/ui.h"

#define APP_SPEED_STEPS 3

typedef enum {
    SCREEN_MENU,    /**< title screen: Play / Options / Quit */
    SCREEN_SLOTS,   /**< Play: pick, start or delete one of the 3 save slots */
    SCREEN_OPTIONS, /**< music / sound volume, fullscreen */
    SCREEN_GUILD,   /**< between runs: skills, gear, start run */
    SCREEN_RUN,     /**< live combat + boon draft */
    SCREEN_RESULTS, /**< run summary */
} ScreenId;

typedef struct App {
    Renderer  *renderer;
    Input     *input;
    Audio     *audio;

    Font       font;
    Art        art;
    Fx         fx;
    Ui         ui;
    AudioClip  sounds[CUE_COUNT];
    PcmBuffer  songs[SONG_COUNT];   /**< rendered once at startup */
    int        current_song;        /**< SongId playing, -1 = none */

    Sim        sim;
    CombatView view;
    DamageMeter meter;

    ScreenId   screen;
    Slots      slots;
    Settings   settings;
    int        slot;          /**< open save slot (0-based), -1 in the menus */
    int        delete_armed;  /**< slot waiting for a 2nd delete confirm, -1 none */
    float      delete_timer;
    float      back_confirm;  /**< run screen: >0 means a 2nd Esc leaves */
    bool       quit_requested;
    ClassId    selected;      /**< member shown on the guild screen */
    int        speed_index;   /**< 0..APP_SPEED_STEPS-1 -> x1, x2, x4 */
    bool       muted;
    bool       debug_keys;    /**< F1 grant enabled (MMR_DEBUG=1) */
    float      over_timer;    /**< delay before showing results */
    float      retreat_confirm; /**< >0: a second Retreat press confirms */
    float      autosave_timer;
    bool       dirty;         /**< guild changed since last save */

    char       toast[64];
    float      toast_timer;
} App;

bool app_init(App *app, Renderer *renderer, Input *input, Audio *audio);
void app_shutdown(App *app);
void app_update(App *app, float dt);
void app_frame(App *app);

/* --- Services for screens (implemented in app.c) --------------------------- */
int  app_speed_multiplier(const App *app);
void app_cycle_speed(App *app);
void app_play(App *app, SoundCue cue);
void app_toast(App *app, const char *text);
void app_mark_dirty(App *app);
void app_save_now(App *app);
void app_go(App *app, ScreenId screen);
/** Load (or create, if empty) a save slot and go to the guild. */
bool app_open_slot(App *app, int slot);
/** Save, close the slot and return to the main menu. */
void app_close_slot(App *app);
/** Clear the battle scene and the damage meter for a new run. */
void app_reset_run_view(App *app);
/** Push volumes / fullscreen to the platform and write settings.txt. */
void app_apply_settings(App *app, bool save);

#endif
