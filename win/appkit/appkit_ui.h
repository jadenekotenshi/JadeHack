/*
 * appkit_ui.h -- the plain-C boundary between JadeHack's AppKit window port
 * (winappkit.c, which knows NetHack but no Cocoa) and its AppKit side
 * (appkit_ui.m, which knows AppKit but no NetHack).
 *
 * Everything is in points, origin at the top left of the content area, and
 * the NetHack side does all layout: the AppKit side only opens a window,
 * delivers events and draws rectangles, text and tiles.  The same
 * appkit_ui.m builds on current macOS and on OPENSTEP 4.2 (-DOPENSTEP).
 */
#ifndef APPKIT_UI_H
#define APPKIT_UI_H

/* GNUstep (gnustep-config puts -DGNUSTEP on the command line): the calls and
   constant names this port already has for OPENSTEP, whose AppKit GNUstep
   follows, with the drawing of current AppKit (text by NSString, tiles by
   NSBitmapImageRep).  AK_GNUSTEP is what the sources test. */
#if defined(GNUSTEP) && !defined(OPENSTEP) && !defined(__APPLE__)
#define AK_GNUSTEP 1
#endif

#define UIEV_NONE    0
#define UIEV_KEY     1		/* key: character; see UIK_* for specials */
#define UIEV_CLICK   2		/* x, y, button (1 left, 2 right/ctrl) */
#define UIEV_RESIZE  3		/* the content area changed size */
#define UIEV_QUIT    4		/* window closed or Quit chosen */
#define UIEV_SCALE   5		/* View menu: key = new tile scale (0 = auto, -1 = fit the window) */
#define UIEV_REDRAW  6		/* something needs the whole window repainted */
#define UIEV_WHEEL   7		/* scroll wheel at x,y: key = lines, positive for up (not on OPENSTEP) */
#define UIEV_FONT    8		/* View menu: larger text (key 1), smaller (-1), the usual size (0) */

#define UIK_UP      0x100
#define UIK_DOWN    0x101
#define UIK_LEFT    0x102
#define UIK_RIGHT   0x103
#define UIK_HOME    0x104
#define UIK_END     0x105
#define UIK_PGUP    0x106
#define UIK_PGDN    0x107
#define UIK_DELETE  0x108	/* forward delete */
#define UIK_INSERT  0x109
#define UIK_CENTER  0x10A	/* the middle of the keypad (5 with Num Lock off) */

struct ui_event {
    int type;
    int key;
    int x, y;
    int button;
    int shift;		/* shift held (for running with the arrow keys) */
    int ctrl;
    int meta;		/* option/alt held: the key is meant as M-<key> */
    int repeat;		/* the key is the system's auto-repeat of one held down */
};

/* Open the application and its window; return the content size. 0 on failure. */
int  ui_init(int *argc, char **argv, int *w, int *h);
void ui_set_title(const char *title);
/* The two fonts.  ui_set_font takes a font by name (0 or "": the system's own
   fixed-width one) and size (0: the usual one, returned in *used); it returns
   0, and takes the system's font, if there is none of that name or its letters
   are not all equally wide.  ui_font_metrics gives the size of a letter. */
#define UIF_TEXT 0		/* all text */
#define UIF_MAP  1		/* the map, when it is in ASCII */
int  ui_set_font(int slot, const char *name, int size, int *used);
void ui_font_metrics(int slot, int *cellw, int *cellh);
void ui_screen_size(int *w, int *h);

/* Hand over the tiles: ntiles tiles of tw*th pixels, 3 bytes (r,g,b) per
   pixel, row by row. The memory stays the caller's. */
int  ui_load_tiles(const unsigned char *rgb, int ntiles, int tw, int th);

/* Paint now (calls core_paint) / ask for a repaint later. */
void ui_flush(void);
void ui_invalidate(void);
void ui_invalidate_rect(int x, int y, int w, int h);	/* repaint only this part */

/* Wait for the next event. timeout_ms < 0 waits forever, 0 polls.
   Returns 1 and fills *ev, or 0 on timeout. */
int  ui_next_event(struct ui_event *ev, int timeout_ms);
void ui_beep(void);
/* Start a sound file (volume 0..100) and return at once; one that cannot be
   played is silently ignored. */
void ui_play_sound(const char *path, int volume);
void ui_shutdown(void);

/* Drawing, only valid inside core_paint(). 0xRRGGBB colours. */
void ui_fill_rect(int x, int y, int w, int h, unsigned rgb);
void ui_frame_rect(int x, int y, int w, int h, unsigned rgb);
void ui_text(int x, int y, const char *s, int n, unsigned rgb, int bold);
void ui_map_char(int x, int y, int ch, unsigned rgb);	/* in the map's font */
void ui_tile(int index, int x, int y, int size);

/* Small opaque pictures, as strips of n cells of w by h pixels (RGB, cell
   after cell; the bytes stay with the caller).  Strips 0 to 2.  Returns 1 if
   the strip can be drawn; draw cell index with its top left at x,y. */
int  ui_icons_load(int strip, const unsigned char *rgb, int n, int w, int h);
void ui_icon_draw(int strip, int index, int x, int y);

/* Queue a key as if it had been typed in the game window (the other windows
   use this to send commands). */
void ui_post_key(int key);

/* The map's scroll bars are the system's own scrollers, laid over the game's
   view.  bar is 1 (the map's vertical one), 2 (the map's horizontal one) or 3
   (the message window's, vertical).  ui_scroller_place puts one
   at x,y (top left) with the given length -- the other side is
   ui_scroller_width() -- and a length of 0 takes it away; ui_scroller_set
   shows position pos of 0..range, with page of total cells in view.  What the
   user does with a scroller comes to the callback while the mouse is still
   down, so the game can follow a drag: part is a UISB_* value, and value, for
   the knob, the new position as 0..1000. */
#define UISB_LINE_BACK 1
#define UISB_LINE_FWD  2
#define UISB_PAGE_BACK 3
#define UISB_PAGE_FWD  4
#define UISB_KNOB      5
int  ui_scroller_width(void);
void ui_scroller_place(int bar, int x, int y, int len);
void ui_scroller_set(int bar, int pos, int range, int page, int total);
void ui_scroller_callback(void (*cb)(int bar, int part, int value));

/* Make the game window the one that gets the keys. */
void ui_focus_game(void);

/* The other windows tell the event loop that they are theirs: keys typed in
   one of them go to it, and keys typed anywhere else (the main menu, which on
   OPENSTEP can take the keyboard focus) go to the game. */
void ui_register_panel(void *window);

/* The other windows, made of ordinary controls: appkit_options.m,
   appkit_help.m, appkit_controls.m, appkit_scores.m. */
void panel_options(void);
#ifdef AK_TESTKEYS
void panel_options_selftest(void);
void panel_controls_press(int n);
#endif
void panel_help(void);
void panel_controls(void);
void panel_scores(void);
void panel_endings(void);
void panel_about(void);

/* Implemented by winappkit.c */
int ak_toolbar_shown(void);			/* the toolbar option is on */
void ak_option_apply(const char *opt);	/* "name", "!name" or "name:value" */
void core_paint(int w, int h);
void core_paint_splash(int w, int h);	/* the title picture, for the About window */
void core_resized(int w, int h);

/* Set up the data directory when launched from a Finder .app bundle;
   returns a directory name to use as the playground, or 0. */
const char *ui_bundle_playground(void);

#endif
