#ifndef MMR_APP_SCREENS_H
#define MMR_APP_SCREENS_H

/* ============================================================================
 * app/screens.h -- one function per screen. Each draws its screen and
 * handles its own widgets and keyboard shortcuts for the current frame.
 * Internal to app/.
 * ========================================================================== */

#include "app/app.h"

void screen_menu_frame(App *app);
void screen_slots_frame(App *app);
void screen_options_frame(App *app);
void screen_guild_frame(App *app);
void screen_run_frame(App *app);
void screen_results_frame(App *app);

/** Shared header strip (gold, best floor) used by several screens. */
void screens_draw_top_bar(App *app, const char *title);
/** Full-screen dungeon backdrop (menus), optionally darkened. */
void screens_draw_backdrop(App *app, Uint8 darken);
/** "[key] label" pairs in a row, e.g. footer legends. Returns end x. */
int  screens_draw_legend(App *app, int x, int y, const char *const *keys,
                         const char *const *labels, int count);

#endif
