/* ============================================================================
 * app/app.c -- lifecycle, fixed-step update, saving, sounds, screen flow.
 *
 * Screen flow:
 *   GUILD --Start run--> RUN --run over (+1.2 s)--> RESULTS --Continue--> GUILD
 *
 * Screens: MENU -> SLOTS (Play) -> GUILD <-> RUN -> RESULTS, and
 *          MENU -> OPTIONS. Esc goes back up.
 *
 * Music: one song per context (title / guild / battle / boss), chosen every
 * tick by desired_song() and looped by the platform audio layer.
 *
 * Saving: the Guild of the open slot is written to <pref path>/save_N.txt
 *   - shortly after any purchase (debounced via `dirty`),
 *   - every 30 s while playing (gold and XP are credited live during runs),
 *   - when returning to the guild, and on quit.
 *
 * Dev hooks (environment variables, used for screenshots and testing):
 *   MMR_SAVE_DIR=folder     keep save slots in this folder instead of the pref path
 *   MMR_DEBUG=1             enable F1 (grant gold + skill points)
 *   MMR_DEMO=guild|run|boon|results|slots|options   prepare a showcase state
 *   MMR_MOUSE=x,y           force the mouse position (tooltips in shots)
 * ========================================================================== */

#include "app/app.h"

#include "app/screens.h"
#include "sim/num.h"
#include "sim/save.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AUTOSAVE_INTERVAL 30.0f
#define DIRTY_SAVE_DELAY  1.0f
#define RESULTS_DELAY     1.2f

static const int SPEEDS[APP_SPEED_STEPS] = { 1, 2, 4 };

/* --- Sounds ---------------------------------------------------------------- */

static void init_sounds(App *app) {
    static const struct { SoundCue cue; float hz, sec, gain; } TONES[] = {
        { CUE_HIT,       660.0f, 0.035f, 0.25f },
        { CUE_CRIT,      990.0f, 0.060f, 0.35f },
        { CUE_HEAL,      523.0f, 0.070f, 0.25f },
        { CUE_FOE_DIED,  196.0f, 0.090f, 0.35f },
        { CUE_ALLY_DIED, 110.0f, 0.250f, 0.45f },
        { CUE_LEVEL_UP,  784.0f, 0.120f, 0.35f },
        { CUE_BOSS,      147.0f, 0.300f, 0.45f },
        { CUE_RELIC,    1046.0f, 0.200f, 0.35f },
        { CUE_UNLOCK,    880.0f, 0.250f, 0.40f },
        { CUE_FLOOR,     659.0f, 0.150f, 0.35f },
        { CUE_CLICK,     880.0f, 0.025f, 0.20f },
    };
    for (size_t i = 0; i < sizeof(TONES) / sizeof(TONES[0]); i++) {
        audio_generate_tone(app->audio, &app->sounds[TONES[i].cue], TONES[i].hz, TONES[i].sec,
                            TONES[i].gain);
    }
}

void app_play(App *app, SoundCue cue) {
    if (app->muted || app->settings.sound_volume == 0 || cue == CUE_NONE || cue >= CUE_COUNT) return;
    /* Frequent combat sounds are throttled; rare ones always play. */
    if (cue == CUE_HIT || cue == CUE_CRIT || cue == CUE_HEAL || cue == CUE_FOE_DIED) {
        audio_play_throttled(app->audio, &app->sounds[cue], 30);
    } else {
        audio_play(app->audio, &app->sounds[cue]);
    }
}

/* --- Saving ---------------------------------------------------------------- */

static int64_t unix_now(void) {
    SDL_Time t = 0;
    return SDL_GetCurrentTime(&t) ? (int64_t)(t / SDL_NS_PER_SECOND) : 0;
}

void app_save_now(App *app) {
    app->dirty          = false;
    app->autosave_timer = 0;
    if (app->slot < 0) return; /* in the menus: nothing open */
    char path[600];
    slots_path(&app->slots, app->slot, path, sizeof(path));
    const SaveResult r = save_write(&app->sim.guild, path, unix_now());
    if (r != SAVE_OK) SDL_Log("save failed (%d): %s", (int)r, path);
}

void app_mark_dirty(App *app) {
    if (!app->dirty) app->autosave_timer = AUTOSAVE_INTERVAL - DIRTY_SAVE_DELAY;
    app->dirty = true;
}

bool app_open_slot(App *app, int slot) {
    if (slot < 0 || slot >= SLOT_COUNT) return false;
    char path[600];
    slots_path(&app->slots, slot, path, sizeof(path));
    Guild g;
    const SaveResult r = save_read(&g, path);
    if (r == SAVE_BAD_FORMAT || r == SAVE_IO_ERROR) {
        /* Never overwrite a file we cannot read: the player decides. */
        app_toast(app, "This save is unreadable");
        return false;
    }
    sim_load_guild(&app->sim, &g);
    app_reset_run_view(app);
    app->slot         = slot;
    app->selected     = CLASS_WARRIOR;
    app->over_timer   = 0;
    app->back_confirm = 0;
    app->settings.last_slot = slot;
    settings_save(&app->settings, app->slots.dir);
    app->screen = SCREEN_GUILD;
    app_save_now(app); /* creates the file for a new game */
    slots_refresh(&app->slots);
    return true;
}

void app_close_slot(App *app) {
    app_save_now(app);
    app->slot   = -1;
    app->screen = SCREEN_MENU;
    slots_refresh(&app->slots);
}

/* --- Music and settings ---------------------------------------------------- */

static void init_music(App *app) {
    app->current_song = -1;
    for (int s = 0; s < SONG_COUNT; s++) {
        char err[160];
        if (!music_render(music_song((SongId)s), app->audio->spec.freq, &app->songs[s], err,
                          sizeof(err))) {
            SDL_Log("music: %s", err); /* that song stays silent */
        }
    }
}

/* Which song fits what is on screen. */
static SongId desired_song(const App *app) {
    switch (app->screen) {
    case SCREEN_GUILD:
    case SCREEN_RESULTS:
        return SONG_GUILD;
    case SCREEN_RUN:
        return (run_is_boss_wave(&app->sim.run) && app->sim.run.phase != RUN_BOON_PICK)
                   ? SONG_BOSS : SONG_BATTLE;
    case SCREEN_MENU:
    case SCREEN_SLOTS:
    case SCREEN_OPTIONS:
    default:
        return SONG_TITLE;
    }
}

static void update_music(App *app) {
    const SongId want = desired_song(app);
    if ((int)want != app->current_song) {
        app->current_song = (int)want;
        audio_music_play(app->audio, app->songs[want].samples, app->songs[want].frames);
    }
    audio_music_update(app->audio);
}

/*
 * Loudness. Gain at volume 10; songs are normalised to 0.85 peak, so these
 * keep music well under the sound effects and far from full scale.
 * The 0..10 setting maps through a square curve: hearing is logarithmic,
 * so a linear slider jumps from silent to loud in the first few steps.
 * Default volume 6 -> music gain 0.07 (about -23 dB), sound 8 -> 0.19.
 */
#define MUSIC_MAX_GAIN 0.20f
#define SOUND_MAX_GAIN 0.30f

static float volume_to_gain(int volume, float max_gain) {
    const float v = (float)volume / SETTINGS_VOLUME_MAX;
    return max_gain * v * v;
}

void app_apply_settings(App *app, bool save) {
    const Settings *s = &app->settings;
    const float music = app->muted ? 0.0f : volume_to_gain(s->music_volume, MUSIC_MAX_GAIN);
    const float sound = app->muted ? 0.0f : volume_to_gain(s->sound_volume, SOUND_MAX_GAIN);
    audio_set_music_gain(app->audio, music);
    audio_set_master_gain(app->audio, sound);
    SDL_SetWindowFullscreen(app->renderer->window, s->fullscreen);
    if (save) settings_save(s, app->slots.dir);
}

/* --- Small services -------------------------------------------------------- */

void app_reset_run_view(App *app) {
    combat_view_reset(&app->view);
    damage_meter_reset(&app->meter);
}

static ViewOptions view_options(const App *app) {
    return (ViewOptions){ .screen_shake   = app->settings.screen_shake,
                          .damage_numbers = app->settings.damage_numbers };
}

int app_speed_multiplier(const App *app) {
    return SPEEDS[app->speed_index];
}

void app_cycle_speed(App *app) {
    app->speed_index = (app->speed_index + 1) % APP_SPEED_STEPS;
}

void app_toast(App *app, const char *text) {
    snprintf(app->toast, sizeof(app->toast), "%s", text);
    app->toast_timer = 1.6f;
}

void app_go(App *app, ScreenId screen) {
    app->screen = screen;
    if (screen == SCREEN_GUILD) app_save_now(app);
}

/* --- Demo states (dev hook) ------------------------------------------------ */

static void setup_demo(App *app, const char *demo) {
    if (strcmp(demo, "slots") == 0 || strcmp(demo, "options") == 0) {
        app->screen = demo[0] == 's' ? SCREEN_SLOTS : SCREEN_OPTIONS;
        return;
    }
    if (!app_open_slot(app, 0)) return;
    Sim   *sim = &app->sim;
    Guild *g   = &sim->guild;
    g->best_floor = 9;
    bool unused[CLASS_COUNT];
    guild_update_unlocks(g, unused);
    for (int c = 0; c < CLASS_COUNT; c++) {
        g->members[c].level = 14 - 2 * c;
        g->members[c].skill_points = 3;
        g->members[c].gear_level[GEAR_WEAPON] = 6;
        g->members[c].gear_level[GEAR_ARMOR]  = 5;
        g->members[c].skill_rank[0] = 3;
        g->members[c].skill_rank[1] = 1;
        g->members[c].skill_rank[2] = 2;
    }
    g->relics = 0x13u;
    g->gold   = 4321;
    app->selected = CLASS_MAGE;

    if (strcmp(demo, "guild") == 0) return;

    sim_start_run(sim);
    app_reset_run_view(app);
    app->screen = SCREEN_RUN;
    /* Fast-forward so the scene is mid-fight. */
    const float dt = 1.0f / 60.0f;
    const int   target_floor = strcmp(demo, "boon") == 0 ? 2 : 6;
    for (int i = 0; i < 60 * 600; i++) {
        if (sim->run.phase == RUN_BOON_PICK) {
            if (strcmp(demo, "boon") == 0 && sim->run.floor >= target_floor) break;
            sim_pick_boon(sim, 0);
        }
        if (strcmp(demo, "run") == 0 && sim->run.floor >= target_floor &&
            sim->run.phase == RUN_FIGHTING && sim->run.wave == 3 && sim->run.wave_time > 0.3f) {
            break;
        }
        sim_tick(sim, dt);
        if (sim->run.phase == RUN_OVER) break;
        SimEvent ev; /* the meter has numbers to show in the demo */
        while (events_pop(&sim->events, &ev)) damage_meter_on_event(&app->meter, &ev);
    }
    events_clear(&sim->events);
    if (strcmp(demo, "results") == 0) {
        sim_retreat(sim);
        events_clear(&sim->events);
        app->screen = SCREEN_RESULTS;
    }
}

/* --- Lifecycle ------------------------------------------------------------- */

bool app_init(App *app, Renderer *renderer, Input *input, Audio *audio) {
    memset(app, 0, sizeof(*app));
    app->renderer = renderer;
    app->input    = input;
    app->audio    = audio;

    SDL_Renderer *r = renderer->renderer;
    if (!font_init(&app->font, r)) return false;
    if (!art_init(&app->art, r, "assets")) {
        font_shutdown(&app->font);
        return false;
    }
    if (!fx_init(&app->fx, r)) {
        art_shutdown(&app->art);
        font_shutdown(&app->font);
        return false;
    }
    ui_init(&app->ui, r, &app->font, &app->art);
    init_sounds(app);

    sim_init(&app->sim, (uint64_t)SDL_GetTicksNS() ^ 0xA5A5A5A5ull);
    slots_init(&app->slots);
    settings_load(&app->settings, app->slots.dir);
    init_music(app);
    app_apply_settings(app, false);
    app->slot         = -1;
    app->delete_armed = -1;

    const char *dbg = SDL_getenv("MMR_DEBUG");
    app->debug_keys = dbg && dbg[0] == '1';
    app->screen     = SCREEN_MENU;
    app->selected   = CLASS_WARRIOR;

    const char *demo = SDL_getenv("MMR_DEMO");
    if (demo && demo[0]) setup_demo(app, demo);
    return true;
}

void app_shutdown(App *app) {
    app_save_now(app);
    audio_music_stop(app->audio);
    for (int s = 0; s < SONG_COUNT; s++) music_free(&app->songs[s]);
    for (int i = 0; i < CUE_COUNT; i++) audio_clip_destroy(&app->sounds[i]);
    fx_shutdown(&app->fx);
    art_shutdown(&app->art);
    font_shutdown(&app->font);
}

static void drain_events(App *app) {
    SimEvent ev;
    while (events_pop(&app->sim.events, &ev)) {
        damage_meter_on_event(&app->meter, &ev);
        if (app->screen == SCREEN_RUN) {
            app_play(app, combat_view_on_event(&app->view, &app->fx, &app->sim, &ev,
                                               view_options(app)));
        }
    }
}

/* Option "Auto-pick boons": choose one of the offered boons at random. The
 * random draw is the app's, not the sim's, so the option never changes what
 * the sim rolls afterwards. */
static void auto_pick_boon(App *app) {
    if (!app->settings.auto_boon || app->sim.run.phase != RUN_BOON_PICK) return;
    const int choice = (int)SDL_rand(BAL_BOON_CHOICES);
    const int boon   = app->sim.run.offer[choice];
    if (!sim_pick_boon(&app->sim, choice)) return;
    char buf[64]; /* a toast, since the "Floor N" banner follows right away */
    snprintf(buf, sizeof(buf), "Boon: %s", def_boon(boon)->name);
    app_toast(app, buf);
    app_play(app, CUE_FLOOR);
}

void app_update(App *app, float dt) {
    fx_update(&app->fx, dt);
    combat_view_update(&app->view, dt);
    if (app->toast_timer > 0) app->toast_timer -= dt;
    if (app->retreat_confirm > 0) app->retreat_confirm -= dt;
    if (app->back_confirm > 0) app->back_confirm -= dt;
    if (app->delete_timer > 0) {
        app->delete_timer -= dt;
        if (app->delete_timer <= 0) app->delete_armed = -1;
    }
    if (app->slot >= 0) sim_add_play_time(&app->sim, dt);
    update_music(app);

    if (app->screen == SCREEN_RUN) {
        const int steps = app_speed_multiplier(app);
        for (int i = 0; i < steps; i++) sim_tick(&app->sim, dt);
        drain_events(app);
        auto_pick_boon(app);

        if (app->sim.run.phase == RUN_OVER) {
            app->over_timer += dt;
            if (app->over_timer >= RESULTS_DELAY) {
                app->over_timer = 0;
                app->screen     = SCREEN_RESULTS;
                app_save_now(app);
            }
        }
    } else {
        events_clear(&app->sim.events);
    }

    app->autosave_timer += dt;
    if (app->autosave_timer >= AUTOSAVE_INTERVAL) app_save_now(app);
}

static void forced_mouse(int *mx, int *my) {
    const char *m = SDL_getenv("MMR_MOUSE");
    if (m && m[0]) sscanf(m, "%d,%d", mx, my);
}

void app_frame(App *app) {
    int  mx = -1, my = -1;
    bool inside = renderer_window_to_internal(app->renderer, app->input->mouse_x,
                                              app->input->mouse_y, &mx, &my);
    forced_mouse(&mx, &my);
    if (SDL_getenv("MMR_MOUSE")) inside = true;

    /* Keyboard: arrows move the UI focus, Space presses the focused widget. */
    const Input *in  = app->input;
    UiNav        nav = NAV_NONE;
    if (input_pressed(in, ACTION_UP))         nav = NAV_UP;
    else if (input_pressed(in, ACTION_DOWN))  nav = NAV_DOWN;
    else if (input_pressed(in, ACTION_LEFT))  nav = NAV_LEFT;
    else if (input_pressed(in, ACTION_RIGHT)) nav = NAV_RIGHT;
    ui_begin_frame(&app->ui, mx, my, inside, mouse_pressed(in, MOUSE_LEFT),
                   mouse_held(in, MOUSE_LEFT), nav, input_pressed(in, ACTION_CONFIRM));
    if (app->debug_keys && app->slot >= 0 && input_pressed(app->input, ACTION_DEBUG)) {
        sim_debug_grant(&app->sim, 1000.0 + app->sim.guild.gold * 2.0, 5);
        app_mark_dirty(app);
        app_toast(app, "Debug: gold + skill points");
    }

    renderer_clear(app->renderer, 16, 12, 32);
    switch (app->screen) {
    case SCREEN_MENU:    screen_menu_frame(app);    break;
    case SCREEN_SLOTS:   screen_slots_frame(app);   break;
    case SCREEN_OPTIONS: screen_options_frame(app); break;
    case SCREEN_GUILD:   screen_guild_frame(app);   break;
    case SCREEN_RUN:     screen_run_frame(app);     break;
    case SCREEN_RESULTS: screen_results_frame(app); break;
    }

    if (app->toast_timer > 0 && app->toast[0]) {
        const int w = font_text_width(app->toast) + 10;
        const Rect box = rect_make((RENDER_INTERNAL_W - w) / 2, 150, w, 13);
        ui_fill(&app->ui, box, C_RGBA(16, 14, 40, 230));
        ui_frame(&app->ui, box, COL_WIN_BORDER);
        ui_text_centered(&app->ui, box, app->toast, COL_TEXT);
    }
    ui_end_frame(&app->ui);
}

/* --- Shared screen helper -------------------------------------------------- */

void screens_draw_top_bar(App *app, const char *title) {
    Ui *ui = &app->ui;
    ui_fill(ui, rect_make(0, 0, RENDER_INTERNAL_W, 12), C_RGB(28, 22, 52));
    ui_fill(ui, rect_make(0, 11, RENDER_INTERNAL_W, 1), COL_OUTLINE);
    ui_text(ui, 4, 2, title, COL_TEXT);

    char buf[32];
    num_format(buf, sizeof(buf), app->sim.guild.gold);
    const int gx = RENDER_INTERNAL_W - 4 - font_text_width(buf);
    ui_icon(ui, ICON_GOLD, gx - 10, 2);
    ui_text(ui, gx, 2, buf, COL_GOLD);
    ui_tooltip(ui, rect_make(gx - 10, 0, 70, 12), "Gold",
               "Earned from every kill, kept forever. Spend it on gear at the guild.", COL_GOLD);
}

void screens_draw_backdrop(App *app, Uint8 darken) {
    SDL_Renderer *r = app->ui.r;
    for (int y = 0; y < RENDER_INTERNAL_H; y += TILE_SIZE) {
        for (int x = 0; x < RENDER_INTERNAL_W; x += TILE_SIZE) {
            const int col = x / TILE_SIZE, row = y / TILE_SIZE;
            TileId t;
            if (row < 3) t = (row == 1 && col % 5 == 2) ? TILE_DUNGEON_BANNER : TILE_DUNGEON_WALL;
            else if (row == 3) t = (col % 7 == 3) ? TILE_DUNGEON_STATUE : TILE_DUNGEON_WALL;
            else t = ((col + row) % 3 == 0) ? TILE_FLOOR_ALT : TILE_FLOOR;
            art_draw_tile(&app->art, r, t, x, y);
        }
    }
    if (darken) ui_fill(&app->ui, rect_make(0, 0, RENDER_INTERNAL_W, RENDER_INTERNAL_H),
                        C_RGBA(10, 8, 24, darken));
}

int screens_draw_legend(App *app, int x, int y, const char *const *keys,
                        const char *const *labels, int count) {
    for (int i = 0; i < count; i++) {
        ui_key_hint(&app->ui, x, y, keys[i], true);
        x += ui_key_hint_width(keys[i]) + 3;
        ui_text(&app->ui, x, y, labels[i], COL_TEXT_DIM);
        x += font_text_width(labels[i]) + 9;
    }
    return x;
}
