#ifndef MMR_UI_UI_H
#define MMR_UI_UI_H

/* ============================================================================
 * ui/ui.h -- tiny immediate-mode UI for the 320x180 target.
 *
 * Immediate mode: widgets are function calls made every frame while
 * drawing. A button call draws the button AND returns true on the frame it
 * is clicked, so screen code reads top-to-bottom:
 *
 *     if (ui_button(ui, r, "Start run", can_start)) sim_start_run(sim);
 *
 * No widget objects, no callbacks. A modal rect (ui_set_modal) blocks clicks
 * everywhere else, for the boon draft.
 *
 * Keyboard / gamepad focus: every clickable widget registers its rect each
 * frame. The arrows move the focus to the nearest widget in that direction
 * (spatial navigation, computed from last frame's widgets); Space
 * activates the focused widget exactly like a click. While the keyboard is
 * in use, the focus is drawn as a gold frame and the focused widget shows
 * its tooltip. Moving the mouse hands control back to the mouse (hover
 * moves the focus too, so both stay in sync).
 *
 * A widget is identified by its rect: layouts are fixed, so the same button
 * has the same rect every frame. When the focused rect disappears (screen
 * change), focus goes to the rect given by ui_prefer_focus, else the first
 * widget of the frame.
 *
 * Coordinates are internal pixels. Depends on gfx (font, art), not on sim.
 * ========================================================================== */

#include "gfx/art.h"
#include "gfx/font.h"

#include <SDL3/SDL.h>
#include <stdbool.h>

typedef struct {
    int x, y, w, h;
} Rect;

typedef enum {
    PANEL_WINDOW, /**< blue gradient menu window with light frame */
    PANEL_INSET,  /**< dark recessed area inside a window */
    PANEL_CARD,   /**< lighter frame for selectable cards */
} PanelStyle;

#define UI_MAX_FOCUS 64

typedef struct {
    Rect items[UI_MAX_FOCUS];
    int  count;
} FocusList;

typedef enum {
    NAV_NONE,
    NAV_UP,
    NAV_DOWN,
    NAV_LEFT,
    NAV_RIGHT,
} UiNav;

typedef struct {
    SDL_Renderer *r;
    const Font   *font;
    const Art    *art;

    int  mx, my;          /**< mouse in internal pixels */
    bool mouse_inside;    /**< false when over the letterbox */
    bool pressed;         /**< left button went down this frame */
    bool down;            /**< left button held */
    bool consumed;        /**< a widget already took this frame's click */

    bool has_modal;
    Rect modal;

    /* Focus (keyboard / gamepad). */
    FocusList prev;          /**< widgets of the previous frame */
    FocusList cur;           /**< widgets registered so far this frame */
    bool      has_focus;
    Rect      focus;
    bool      has_preferred;
    Rect      preferred;
    bool      activate;      /**< Space pressed this frame */
    bool      keyboard_mode; /**< last input came from keys: draw focus */
    bool      mouse_moved;
    int       last_mx, last_my;
    Uint64    ticks;         /**< for the focus pulse */

    bool tooltip_set;
    char tooltip_title[64];
    char tooltip_body[256];
    Color tooltip_color;
    bool  tooltip_by_key;   /**< shown because of focus: anchor to the widget */
    Rect  tooltip_anchor;
} Ui;

void ui_init(Ui *ui, SDL_Renderer *r, const Font *font, const Art *art);
/**
 * `nav` = arrow pressed this frame, `activate` = Space / Enter pressed.
 * Mouse coordinates are internal pixels.
 */
void ui_begin_frame(Ui *ui, int mx, int my, bool inside, bool pressed, bool down, UiNav nav,
                    bool activate);
/** Draws the tooltip (if any) on top of everything. */
void ui_end_frame(Ui *ui);

/** Clicks outside `r` are ignored until the next frame. */
void ui_set_modal(Ui *ui, Rect r);

bool ui_hover(const Ui *ui, Rect r);
/**
 * Registers `r` as focusable, and returns true once if it was clicked, or
 * activated with Space while focused (consumes the action).
 */
bool ui_clicked(Ui *ui, Rect r);
/** Focusable but not clickable (e.g. a card that only has a tooltip). */
bool ui_focusable(Ui *ui, Rect r);
/** true if `r` has the focus and the keyboard is in use (draw it "hot"). */
bool ui_focused(const Ui *ui, Rect r);
/** Where the focus lands when it has nowhere else to go (screen's main action). */
void ui_prefer_focus(Ui *ui, Rect r);

/** Disabled buttons can still take the focus (to read their tooltip). */
bool ui_button(Ui *ui, Rect r, const char *label, bool enabled);
/** Draw a "[key]" hint at (x, y): gold when usable, dim otherwise. */
void ui_key_hint(Ui *ui, int x, int y, const char *key, bool enabled);
/** Width in pixels of ui_key_hint(key). */
int  ui_key_hint_width(const char *key);
void ui_panel(Ui *ui, Rect r, PanelStyle style);
void ui_fill(Ui *ui, Rect r, Color c);
void ui_frame(Ui *ui, Rect r, Color c);
void ui_text(Ui *ui, int x, int y, const char *text, Color c);
void ui_text_centered(Ui *ui, Rect r, const char *text, Color c);
void ui_text_right(Ui *ui, int right_x, int y, const char *text, Color c);
int  ui_text_wrapped(Ui *ui, int x, int y, int max_w, const char *text, Color c);
void ui_bar(Ui *ui, Rect r, float fraction, Color fill, Color back);
void ui_icon(Ui *ui, SpriteId icon, int x, int y);

/** Show a tooltip this frame if the mouse is over `r`, or `r` has the keyboard focus. */
void ui_tooltip(Ui *ui, Rect r, const char *title, const char *body, Color title_color);

Rect rect_make(int x, int y, int w, int h);
Rect rect_inset(Rect r, int by);
bool rect_contains(Rect r, int x, int y);

#endif
