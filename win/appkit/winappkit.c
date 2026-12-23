/*
 * winappkit.c -- the "appkit" window port: a tiled graphical interface
 * for JadeHack that runs inside the game process.
 *
 * This file knows NetHack and nothing about Cocoa.  It keeps all of the
 * interface state (messages, map, status, menus), does all of the layout
 * and decides what to draw; appkit_ui.m (see appkit_ui.h) opens the window,
 * delivers events and draws rectangles, text and tiles.  The same two files
 * build on macOS and on OPENSTEP 4.2, which is why this one sticks to plain
 * C89: no // comments, no declarations after statements, no snprintf.
 *
 * Everything is drawn into the one window: the message area at the top, the
 * map under it (scrolled to follow the hero when it does not fit), the
 * status lines at the bottom, and menus and text as a box drawn over the
 * map.  The game thread is the main thread; reading a key runs the AppKit
 * event loop until one arrives, like the X11 port does.
 *
 * Tiles come from the "x11tiles" file made by `make x11tiles`.
 */

#include "hack.h"
#include "patchlevel.h"
#include "dlb.h"
#include "tile2x11.h"
#include "func_tab.h"
#include "appkit_ui.h"
#include <signal.h>
#include <unistd.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>

/* from tile.c (made by util/tilemap) */
extern short glyph2tile[];
extern int total_tiles_used;

/* ------------------------------------------------------------------ */
/* declarations of the window procedures */

void ak_init_nhwindows(int *, char **);
void ak_player_selection(void);
void ak_askname(void);
void ak_get_nh_event(void);
void ak_exit_nhwindows(const char *);
void ak_suspend_nhwindows(const char *);
void ak_resume_nhwindows(void);
winid ak_create_nhwindow(int);
void ak_clear_nhwindow(winid);
void ak_display_nhwindow(winid, BOOLEAN_P);
void ak_destroy_nhwindow(winid);
void ak_curs(winid, int, int);
void ak_putstr(winid, int, const char *);
void ak_display_file(const char *, BOOLEAN_P);
void ak_start_menu(winid);
void ak_add_menu(winid, int, const ANY_P *, CHAR_P, CHAR_P, int,
		 const char *, BOOLEAN_P);
void ak_end_menu(winid, const char *);
int ak_select_menu(winid, int, MENU_ITEM_P **);
void ak_update_inventory(void);
void ak_mark_synch(void);
void ak_wait_synch(void);
#ifdef CLIPPING
void ak_cliparound(int, int);
#endif
void ak_print_glyph(winid, XCHAR_P, XCHAR_P, int);
void ak_raw_print(const char *);
void ak_raw_print_bold(const char *);
int ak_nhgetch(void);
int ak_nh_poskey(int *, int *, int *);
void ak_nhbell(void);
int ak_doprev_message(void);
char ak_yn_function(const char *, const char *, CHAR_P);
void ak_getlin(const char *, char *);
int ak_get_ext_cmd(void);
void ak_number_pad(int);
void ak_delay_output(void);
#ifdef CHANGE_COLOR
void ak_change_color(int, long, int);
char *ak_get_color_string(void);
#endif
void ak_start_screen(void);
void ak_end_screen(void);
void ak_preference_update(const char *);
void ak_outrip(winid, int);

static void ak_donull(void) { }

struct window_procs appkit_procs = {
    "appkit",
    WC_COLOR | WC_HILITE_PET | WC_ASCII_MAP | WC_TILED_MAP | WC_MOUSE_SUPPORT
	| WC_PERM_INVENT | WC_POPUP_DIALOG | WC_MAP_MODE
	| WC_FONT_TEXT | WC_FONT_MAP | WC_FONTSIZ_TEXT | WC_FONTSIZ_MAP,
    0L,
    ak_init_nhwindows,
    ak_player_selection,
    ak_askname,
    ak_get_nh_event,
    ak_exit_nhwindows,
    ak_suspend_nhwindows,
    ak_resume_nhwindows,
    ak_create_nhwindow,
    ak_clear_nhwindow,
    ak_display_nhwindow,
    ak_destroy_nhwindow,
    ak_curs,
    ak_putstr,
    ak_display_file,
    ak_start_menu,
    ak_add_menu,
    ak_end_menu,
    ak_select_menu,
    genl_message_menu,
    ak_update_inventory,
    ak_mark_synch,
    ak_wait_synch,
#ifdef CLIPPING
    ak_cliparound,
#endif
#ifdef POSITIONBAR
    (void (*)(char *)) ak_donull,
#endif
    ak_print_glyph,
    ak_raw_print,
    ak_raw_print_bold,
    ak_nhgetch,
    ak_nh_poskey,
    ak_nhbell,
    ak_doprev_message,
    ak_yn_function,
    ak_getlin,
    ak_get_ext_cmd,
    ak_number_pad,
    ak_delay_output,
#ifdef CHANGE_COLOR
    ak_change_color,
#ifdef MAC
    (void (*)(int)) ak_donull,
    (short (*)(winid, char *)) ak_donull,
#endif
    ak_get_color_string,
#endif
    ak_start_screen,
    ak_end_screen,
    ak_outrip,
    ak_preference_update,
};

#include "ak_toolbar.h"
#include "ak_staticons.h"
#include "ak_rip.h"

/* the toolbar: a row of buttons above the messages, from the Qt interface.
   Each types a command's keys (as the menus do) when the game is waiting for
   a command. */
static const struct tb_button {
    const char *label;
    const char *keys;
    const char *const *pic;
} tb_buttons[] = {
    { "Again", "\001", tb_pic_again },
    { "Get", ",", tb_pic_get },
    { "Kick", "\004", tb_pic_kick },
    { "Throw", "t", tb_pic_throw },
    { "Fire", "f", tb_pic_fire },
    { "Drop", "D", tb_pic_drop },
    { "Eat", "e", tb_pic_eat },
    { "Rest", ".", tb_pic_rest },
    { "Cast A", "Za", tb_pic_cast_a },
    { "Cast B", "Zb", tb_pic_cast_b },
    { "Cast C", "Zc", tb_pic_cast_c }
};
#define NTB     ((int) (sizeof tb_buttons / sizeof tb_buttons[0]))
#define TB_GAP  3
#define TB_FACE 0xd8d8d8u
#define TB_EDGE 0x707078u
#define TB_TEXT 0x101018u

/* ------------------------------------------------------------------ */
/* state */

#define AK_MAXWIN   16
#define AK_GRID     0	/* window 0 is the character-selection grid */
#define AK_GRIDT    99	/* its type (0 would mean "unused") */
#define GRID_COLS   80
#define GRID_ROWS   24
#define MSGHIST     200
#define MSGMIN      4	/* fewest message lines kept on screen */
#define MARGIN      6
#define KEYQ        64
#define RAWMAX      200

#define OV_NONE     0
#define OV_MENU     1	/* menu or text window drawn over the map */
#define OV_GRID     2	/* the character-selection grid, full window */
#define OV_SPLASH   3	/* the title picture at start-up */
#define OV_RIP      4	/* the tombstone, full window */
#define OV_EXT      5	/* typing a # command, with the list of them */
#define OV_FULL(k)  ((k) == OV_GRID || (k) == OV_SPLASH || (k) == OV_RIP)

#define BG_RGB      0x101018u
#define PANEL_RGB   0x202838u
#define EDGE_RGB    0x8090b0u
#define TEXT_RGB    0xd8d8d8u
#define DIM_RGB     0x8890a0u
#define HEAD_RGB    0xffffffu
#define SEL_RGB     0x405890u
#define ALERT_RGB   0xff8838u
#define STATBG      0x181820u

struct amitem {
    anything id;
    char accel, gacc;
    int attr;
    int mcolor, mattr;	/* from the MENUCOLOR lines; mcolor -1 = none matched */
    int glyph;
    char *text;
    int selected;
    long count;
    int hasid;		/* selectable */
    int page, row;	/* filled in by layout */
};

struct awin {
    int type;		/* 0 = unused; NHW_* otherwise; AK_GRID for the grid */
    int cury;		/* status window: line being written */
    int curx;		/* grid window cursor */
    struct amitem *items;
    int nitems, maxitems;
    char *prompt;
    /* grid window cells */
    unsigned char *gch, *gcol, *gattr;
};

static struct awin wins[AK_MAXWIN];

static int ui_up = 0;		/* AppKit side is running */
static int game_started = 0;	/* the map window has been created */
static int use_tiles = 0;
static int tiles_loaded = 0;
static int tile_scale = 0;	/* 0 = automatic, -1 = what fits the window */
static int ts = 16;		/* tile size in points on screen */

/* geometry */
static int W = 800, H = 600;
static int cw = 8, chh = 16;		/* a letter of the text */
static int mcw = 8, mchh = 16;		/* a letter of the map, when it is in ASCII */
static int msg_y0, msg_h, map_y0, map_h, stat_y0, stat_h;
static int msglines = MSGMIN;		/* message lines on screen (grows with a tall window) */
static int Wl = 800;			/* width left of the inventory pane */
static int inv_w = 0;			/* pane width in points; 0 when it is not showing */
static int map_x0, map_cols, map_rows;	/* visible area in cells */
/* the map's scroll bars, NeXT style: the vertical one on the left, the
   horizontal one along the bottom (len 0 = not showing, as the whole map
   fits).  They are the system's own NSScrollers, laid over the game's view by
   the AppKit side; this is where they go and how wide they are. */
static int sbw = 17;
#define SBW (sbw)
static int sv_x, sv_y, sv_len;
static int sh_x, sh_y, sh_len;
static int sm_len;		/* the message window's scroll bar (at x 0, y msg_y0) */
static int vx = 1, vy = 0;		/* first visible map cell */
static void ak_scrollers_place(void);
static void ak_scrollers_sync(void);
static int cell_w, cell_h;		/* map cell size in points */

/* messages */
static char *msghist[MSGHIST];
static int msg_back = 0;	/* lines the message window is scrolled back from the newest */
static int nmsgs = 0;
static int unseen = 0;
static int suppress_more = 0;
static int alert_on = 0;	/* a MSGTYPE=alert message is waiting for Tab */

/* status: the text of the two lines, and the colour and attributes of each
   character (set by botl.c through status_color_hook when statuscolors is on) */
static char statline[3][BUFSZ];
static unsigned char statcol[3][BUFSZ];
static unsigned char statatr[3][BUFSZ];
static int stat_color = NO_COLOR;
static int stat_attr = 0;

/* the status area made of icons and labelled fields (as the Qt interface has),
   instead of the text lines */
static int tb_icons_ok = 0, si_icons_ok = 0;	/* the pictures are kept as images (ui_icons_load) */
static int st_on = 0;		/* it is showing */
static int st_prev[6] = { -1, -1, -1, -1, -1, -1 };
static long st_chg_turn[6];	/* the turn an attribute last changed */
static int st_chg_dir[6];	/* 1 up, -1 down */
static int st_sx, st_sy, st_sw, st_sdraw, st_rowh;
static int ak_stat_build(int width, int draw);
static void ak_stage(const char *what);
static void ak_stage1(int *flag, const char *what);
static int ak_seen[24];	/* the flags of ak_stage1() calls */
static int ak_stat_ready(void);

/* the toolbar's geometry (see ak_tb_geometry) */
static int tb_on = 0;		/* the row is showing */
static int tb_s = 2;		/* pixel size of the pictures */
static int tb_bw = 0, tb_bh = 0;	/* a button */
static int tb_labels = 1;	/* names under the pictures (not when narrow) */
static int tb_x0 = 0, tb_y0 = 0;	/* top left of the first button */

/* permanent inventory pane, filled by capturing display_inventory() */
#define INVMAX 120
struct invline { char accel; int attr; int mcolor, mattr; int glyph; char *text; };
static struct invline invl[INVMAX];
static int ninv = 0;
static int inv_cap = 0;		/* a display_inventory() call is being captured */
static int inv_dirty = 0;	/* the inventory changed since it was captured */
static int inv_on = 0;		/* the pane is showing */
static int inv_decided = 0;	/* the default has been applied */

/* map */
static int mapg[ROWNO][COLNO];
static unsigned char mapsp[ROWNO][COLNO];	/* MG_STAIRS and MG_OBJPILE there */
static int curs_x = 1, curs_y = 0;

/* input */
static int keyq[KEYQ], keyq_n = 0;
struct qclick { int x, y, button; };
static struct qclick clickq;
static int click_pending = 0;

/* prompt line (getlin, yn) */
static int pl_active = 0;
static char pl_text[BUFSZ + 40];
static char pl_input[BUFSZ];
static int pl_has_input = 0;
static int popup_shown = 0;	/* the prompt was drawn as a popup box */

/* overlay (menu/text) */
static int ov_kind = OV_NONE;
static winid ov_win = WIN_ERR;
static int ov_how = PICK_NONE;
static int ov_page = 0, ov_npages = 1;
static int ov_pagerows = 10;
static int ov_count = 0;		/* typed count prefix */
static int ov_gcols = 0;		/* columns kept for the pictures of the items */
static int ov_finding = 0;		/* a menu search is being typed */
static char ov_find[60];
static int ov_x, ov_y, ov_w, ov_h;	/* box in points */
static int ov_cols = 40;		/* box width in cells */
static int ov_selmode_done = 0;

/* raw_print lines shown in the grid when no game window is up */
static char *rawlines[RAWMAX];
static int nraw = 0;
static int grid_color = CLR_GRAY;

/* tile pictures */
static unsigned char *tilergb = 0;
static int tile_w = 16, tile_h = 16, ntiles_loaded = 0;

static const unsigned colors[16] = {
    0x606888, 0xc83030, 0x30a830, 0xb07830, 0x5070e8, 0xb848b8, 0x30b8b8,
    0xc8c8c8, 0xc8c8c8, 0xff8838, 0x58ff58, 0xffff58, 0x7888ff, 0xff78ff,
    0x78ffff, 0xffffff
};

static void ak_menucolor(const char *, int *, int *);
static void ak_menu_layout(struct awin *);
static int ak_pic_cols(void);
static void ak_repaint(void);
static void ak_repaint_rect(int, int, int, int);
static void ak_layout(void);

/* the overlay kind changes: the character-selection grid and the title picture
   cover the whole window, so the map's scroll bars are not wanted then */
static void
ak_set_overlay(int kind)
{
    int was = OV_FULL(ov_kind);
    int now = OV_FULL(kind);

    ov_kind = kind;
    if (was != now && ui_up) ak_layout();
}
static void ak_quit_now(void);
static void ak_more(void);
static int ak_wait(int *, int *, int *, int *, int *, int);
extern const char *const killed_by_prefix[];

/* ------------------------------------------------------------------ */
/* helpers */

static char *
ak_dup(const char *s)
{
    char *p = (char *) alloc((unsigned) strlen(s) + 1);
    strcpy(p, s);
    return p;
}

static void ak_msgbar_sync(void);

static int
ak_cols(void)	/* message line capacity in characters */
{
    int c = (Wl - 2 * MARGIN - SBW) / cw;
    if (c < 20) c = 20;
    if (c > BUFSZ - 2) c = BUFSZ - 2;
    return c;
}

static void
ak_hist_add(const char *s, int combine)
{
    int i;
    char *p;

    msg_back = 0;	/* a new message brings the window back to the end */
    if (combine && nmsgs > 0 && unseen > 0) {
	char *last = msghist[nmsgs - 1];
	int len = strlen(last) + 2 + strlen(s);
	if (len <= ak_cols()) {
	    p = (char *) alloc((unsigned) len + 1);
	    sprintf(p, "%s  %s", last, s);
	    free((genericptr_t) last);
	    msghist[nmsgs - 1] = p;
	    ak_msgbar_sync();
	    return;
	}
    }
    if (nmsgs == MSGHIST) {
	free((genericptr_t) msghist[0]);
	for (i = 1; i < MSGHIST; i++) msghist[i - 1] = msghist[i];
	nmsgs--;
    }
    msghist[nmsgs++] = ak_dup(s);
    unseen++;
    ak_msgbar_sync();
}

static void
ak_mark_seen(void)
{
    unseen = 0;
    suppress_more = 0;
}

/* ------------------------------------------------------------------ */
/* tiles */

static int
ak_load_tiles(void)
{
    FILE *fp;
    x11_header header;
    unsigned char *cmap = 0, *tb = 0;
    long size, tcount, nbytes;
    unsigned long i;
    int x, y;
    int result = 0;
    const char *name = "x11tiles";
    int row, col;

    if (iflags.wc_tile_file && *iflags.wc_tile_file)
	name = iflags.wc_tile_file;
    fp = fopen_datafile(name, RDBMODE, FALSE);
    if (!fp) return 0;
    if (fread((char *) &header, sizeof(header), 1, fp) != 1) goto done;
    if (header.version != 2 || header.tile_width < 1 || header.tile_height < 1
	|| header.per_row < 1 || header.ncolors > 256) goto done;
    size = 3L * header.ncolors;
    cmap = (unsigned char *) alloc((unsigned) size);
    if (fread((char *) cmap, 1, (size_t) size, fp) != (size_t) size) goto done;
    tcount = header.ntiles;
    if (tcount % header.per_row) tcount += header.per_row - (tcount % header.per_row);
    nbytes = tcount * header.tile_width * header.tile_height;
    tb = (unsigned char *) alloc((unsigned) nbytes);
    if (fread((char *) tb, 1, (size_t) nbytes, fp) != (size_t) nbytes) goto done;
    if ((long) header.ntiles < (long) total_tiles_used) goto done;

    tile_w = (int) header.tile_width;
    tile_h = (int) header.tile_height;
    ntiles_loaded = (int) header.ntiles;
    tilergb = (unsigned char *)
	alloc((unsigned) (ntiles_loaded * tile_w * tile_h * 3));
    {
	/* the palette as it is used: an index past the colours is colour 0.
	   Pointers and no multiplying in the pixel loop, which is where a 68k
	   spends the seconds of start-up. */
	unsigned char pal[256][3];
	int pi;

	for (pi = 0; pi < 256; pi++) {
	    int ci = (pi >= (int) header.ncolors) ? 0 : pi;

	    pal[pi][0] = cmap[3 * ci];
	    pal[pi][1] = cmap[3 * ci + 1];
	    pal[pi][2] = cmap[3 * ci + 2];
	}
	for (i = 0; i < header.ntiles; i++) {
	    row = (int) (i / header.per_row);
	    col = (int) (i % header.per_row);
	    for (y = 0; y < tile_h; y++) {
		const unsigned char *src = tb
		    + ((long) row * tile_h + y) * (long) (tile_w * header.per_row)
		    + col * tile_w;
		unsigned char *d = tilergb
		    + ((long) i * tile_w * tile_h + y * tile_w) * 3;

		for (x = 0; x < tile_w; x++) {
		    const unsigned char *c = pal[*src++];

		    *d++ = c[0];
		    *d++ = c[1];
		    *d++ = c[2];
		}
	    }
	}
    }
    result = 1;
done:
    (void) fclose(fp);
    if (cmap) free((genericptr_t) cmap);
    if (tb) free((genericptr_t) tb);
    if (!result && tilergb) { free((genericptr_t) tilergb); tilergb = 0; }
    return result;
}

/* ------------------------------------------------------------------ */
/* layout and painting */

/* the size of a button, for a row at most avail pixels wide */
static void
ak_tb_geometry(int avail)
{
    int namew = 6 * cw;		/* "Cast A" */

    tb_s = 2;
    tb_labels = 1;
    tb_bw = (12 * tb_s > namew ? 12 * tb_s : namew) + 8;
    if (NTB * tb_bw + (NTB - 1) * TB_GAP > avail) {
	tb_labels = 0;		/* pictures only */
	tb_bw = 12 * tb_s + 8;
    }
    tb_bh = 13 * tb_s + 6 + (tb_labels ? chh : 0);
}

/* the room the row takes at the top of the window, with the space under it */
static int
ak_tb_space(int avail)
{
    if (!iflags.toolbar) return 0;
    ak_tb_geometry(avail);
    return tb_bh + MARGIN;
}

static void
ak_paint_toolbar(void)
{
    int i, x, y, r, c, run;
    char buf[16];

    ak_stage1(&ak_seen[0], "first paint: toolbar");
    if (!tb_on) return;
    for (i = 0; i < NTB; i++) {
	const struct tb_button *b = &tb_buttons[i];
	int bx = tb_x0 + i * (tb_bw + TB_GAP), by = tb_y0;
	int px = bx + (tb_bw - 12 * tb_s) / 2, py = by + 3;

	ui_fill_rect(bx, by, tb_bw, tb_bh, TB_FACE);
	ui_frame_rect(bx, by, tb_bw, tb_bh, TB_EDGE);
	if (tb_icons_ok) ui_icon_draw(1, i, px, py);
	else for (r = 0; r < 13; r++) {
	    const char *row = b->pic[r];
	    for (c = 0; c < 12; c = c + (run > 0 ? run : 1)) {
		unsigned rgb;

		run = 0;
		switch (row[c]) {
		case 'k': rgb = 0x000000u; break;
		case 'o': rgb = 0xff6d00u; break;
		case 'p': rgb = 0xffb696u; break;
		case 'r': rgb = 0xb64500u; break;
		default: rgb = 0; break;
		}
		if (!rgb && row[c] != 'k') continue;
		while (c + run < 12 && row[c + run] == row[c]) run++;
		ui_fill_rect(px + c * tb_s, py + r * tb_s, run * tb_s, tb_s, rgb);
	    }
	}
	if (tb_labels) {
	    int n = (int) strlen(b->label);

	    strcpy(buf, b->label);
	    x = bx + (tb_bw - n * cw) / 2;
	    y = by + 3 + 13 * tb_s + 1;
	    ui_text(x, y, buf, n, TB_TEXT, 0);
	}
    }
}

/* the button at this point of the window, or -1 */
static int
ak_tb_hit(int x, int y)
{
    int i;

    if (!tb_on || y < tb_y0 || y >= tb_y0 + tb_bh || x < tb_x0) return -1;
    i = (x - tb_x0) / (tb_bw + TB_GAP);
    if (i >= NTB || (x - tb_x0) % (tb_bw + TB_GAP) >= tb_bw) return -1;
    return i;
}

static void
ak_choose_scale(void)
{
    int sw, sh;

    ui_screen_size(&sw, &sh);
    if (tile_scale > 0) ts = tile_w * tile_scale;
    else ts = (sw >= 1800 && sh >= 1000) ? tile_w * 2 : tile_w;
}

/* ---- fonts ---- */

#define FONT_MIN 7
#define FONT_MAX 48
static char fn_name[2][80];	/* what the options said when they were last applied */
static int fn_want[2] = { -1, -1 };
static int fn_text = 0, fn_map = 0;	/* the sizes in use */
static int fit_w = -1, fit_h = -1;	/* the room the map's font was last fitted to */

static const char *
ak_font_opt(const char *s)
{
    return (s && strcmpi(s, "default")) ? s : "";
}

/* Set the fonts from the font_text, font_map, font_size_text and font_size_map
   options, if they are not what was set before.  The screens of text the game
   shows (80 by 24) have to fit maxw by maxh.  Returns 1 if something changed. */
static int
ak_fonts_sync(int maxw, int maxh)
{
    const char *tn = ak_font_opt(iflags.wc_font_text);
    const char *mn = ak_font_opt(iflags.wc_font_map);
    int want = iflags.wc_fontsiz_text, mwant = iflags.wc_fontsiz_map, ok, mok;
    int newtn, newmn;

    if (want == fn_want[0] && mwant == fn_want[1]
	&& !strncmp(tn, fn_name[0], sizeof fn_name[0] - 1)
	&& !strncmp(mn, fn_name[1], sizeof fn_name[1] - 1)) return 0;
    newtn = strncmp(tn, fn_name[0], sizeof fn_name[0] - 1);
    newmn = strncmp(mn, fn_name[1], sizeof fn_name[1] - 1);
    strncpy(fn_name[0], tn, sizeof fn_name[0] - 1);
    strncpy(fn_name[1], mn, sizeof fn_name[1] - 1);

    if (want > 0 && want < FONT_MIN) want = FONT_MIN;
    if (want > FONT_MAX) want = FONT_MAX;
    ok = ui_set_font(UIF_TEXT, fn_name[0], want, &fn_text);
    ui_font_metrics(UIF_TEXT, &cw, &chh);
    while (want > 0 && fn_text > FONT_MIN
	   && (GRID_COLS * cw > maxw || GRID_ROWS * chh > maxh)) {
	(void) ui_set_font(UIF_TEXT, fn_name[0], fn_text - 1, &fn_text);
	ui_font_metrics(UIF_TEXT, &cw, &chh);
	want = fn_text;
    }
    iflags.wc_fontsiz_text = fn_want[0] = want;

    /* the map's, which is the text's unless it has its own */
    if (mwant < 0) mwant = 0;
    if (mwant > 0 && mwant < FONT_MIN) mwant = FONT_MIN;
    if (mwant > FONT_MAX) mwant = FONT_MAX;
    mok = ui_set_font(UIF_MAP, fn_name[1][0] ? fn_name[1] : fn_name[0],
		      mwant ? mwant : fn_text, &fn_map);
    ui_font_metrics(UIF_MAP, &mcw, &mchh);
    iflags.wc_fontsiz_map = fn_want[1] = mwant;
    fit_w = fit_h = -1;
    if (!ok && newtn) newmn = 0;
    else ok = 1;
    if (!ok || (!mok && fn_name[1][0] && newmn)) {
	char buf[BUFSZ];

	sprintf(buf, "There is no fixed-width font called \"%s\".",
		ok ? fn_name[1] : fn_name[0]);
	ak_hist_add(buf, 0);
    }
    return 1;
}

/* the map_mode:fit_to_screen option: the size of a tile, or of the map's font,
   with which the whole map just fits in w by h */
static void
ak_fit_map(int w, int h)
{
    int lo, hi, mid;

    if (use_tiles) {
	ts = w / (COLNO - 1);
	if (h / ROWNO < ts) ts = h / ROWNO;
	if (ts < 8) ts = 8;
	if (ts > 64) ts = 64;
	return;
    }
    if (w == fit_w && h == fit_h) return;
    fit_w = w;
    fit_h = h;
    lo = FONT_MIN;
    hi = FONT_MAX + 1;		/* lo fits (or has to do), hi does not */
    while (hi - lo > 1) {
	mid = (lo + hi) / 2;
	(void) ui_set_font(UIF_MAP, fn_name[1][0] ? fn_name[1] : fn_name[0],
			   mid, &fn_map);
	ui_font_metrics(UIF_MAP, &mcw, &mchh);
	if (mcw * (COLNO - 1) <= w && mchh * ROWNO <= h) lo = mid;
	else hi = mid;
    }
    (void) ui_set_font(UIF_MAP, fn_name[1][0] ? fn_name[1] : fn_name[0],
		       lo, &fn_map);
    ui_font_metrics(UIF_MAP, &mcw, &mchh);
}

/* Take over the map_mode and tile_width options if they changed. */
static int
ak_scale_sync(void)
{
    static int seen_width = 0;
    int fit = (iflags.wc_map_mode == MAP_MODE_ASCII_FIT_TO_SCREEN), old = tile_scale;

    if (iflags.wc_tile_width != seen_width) {
	seen_width = iflags.wc_tile_width;
	if (tile_w > 0 && seen_width > 0 && seen_width % tile_w == 0 && !fit)
	    tile_scale = seen_width / tile_w;
    }
    if (fit) tile_scale = -1;
    else if (tile_scale < 0) tile_scale = 0;
    if (tile_scale == old) return 0;
    if (old < 0) fn_want[1] = -1;	/* the map's font has its own size again */
    ak_choose_scale();
    return 1;
}

static void
ak_layout(void)
{
    int rows, cols, spare, tbspace;

    inv_w = 0;
    if (inv_on) {
	inv_w = (44 + ak_pic_cols()) * cw + 2 * MARGIN;
	if (inv_w > W / 3) inv_w = W / 3;
	if (W - inv_w < 480) inv_w = 0;
    }
    Wl = W - inv_w;
    tbspace = ak_tb_space(Wl - 2 * MARGIN);
    tb_on = tbspace > 0;
    tb_x0 = MARGIN;
    tb_y0 = MARGIN;
    if (tile_scale < 0) {
	int sth = (iflags.statusicons && ak_stat_ready())
		  ? ak_stat_build(Wl - 2 * MARGIN, 0) : 3 * chh;

	ak_fit_map(Wl - 2 * MARGIN,
		   H - 4 * MARGIN - sth - tbspace - MSGMIN * chh);
    }
    if (use_tiles) { cell_w = cell_h = ts; }
    else { cell_w = mcw; cell_h = mchh; }
    /* three status lines (the conditions get one to themselves) when the
       window is tall enough to also show the message line and the whole map,
       two otherwise */
    {
	int lines = 2, old = status_lines;

	if (H - MARGIN - 3 * chh - 3 * MARGIN - tbspace - MSGMIN * chh - ROWNO * cell_h >= 0)
	    lines = 3;
	status_lines = lines;
	if (lines != old) {
	    int i;

	    /* the third line is not used with two: wipe it, and have botl.c
	       send the whole status again */
	    for (i = 0; i < BUFSZ; i++) statline[2][i] = 0;
	    flags.botl = flags.botlx = 1;
	}
    }
    st_on = (iflags.statusicons && ak_stat_ready()) ? 1 : 0;
    stat_h = st_on ? ak_stat_build(Wl - 2 * MARGIN, 0) : status_lines * chh;
    stat_y0 = H - MARGIN - stat_h;
    /* a tall window gives the extra height to the message lines (up to 4 more) */
    msglines = MSGMIN;
    spare = stat_y0 - 3 * MARGIN - tbspace - MSGMIN * chh - ROWNO * cell_h;
    if (spare > 0) msglines += (spare / chh > 4) ? 4 : spare / chh;
    msg_y0 = MARGIN + tbspace;
    msg_h = msglines * chh;
    map_y0 = msg_y0 + msg_h + MARGIN;
    map_h = stat_y0 - MARGIN - map_y0;
    {
	int need_h = 0, need_v = 0, pass;

	/* a scroll bar takes room, which can make the other one necessary */
	for (pass = 0; pass < 4; pass++) {
	    cols = (Wl - 2 * MARGIN - (need_v ? SBW : 0)) / cell_w;
	    rows = (map_h - (need_h ? SBW : 0)) / cell_h;
	    if (cols < COLNO - 1) need_h = 1;
	    if (rows < ROWNO) need_v = 1;
	}
	if (cols > COLNO - 1) cols = COLNO - 1;
	if (rows > ROWNO) rows = ROWNO;
	if (cols < 10) cols = 10;
	if (rows < 5) rows = 5;
	map_cols = cols;
	map_rows = rows;
	sv_len = sh_len = 0;
	if (need_v && map_h > 4 * SBW) {
	    sv_x = 0;
	    sv_y = map_y0;
	    sv_len = map_h - (need_h ? SBW : 0);
	}
	if (need_h && Wl > 6 * SBW) {
	    sh_x = need_v ? SBW : 0;
	    sh_y = map_y0 + map_h - SBW;
	    sh_len = Wl - sh_x;
	}
	if (!game_started || OV_FULL(ov_kind))
	    sv_len = sh_len = 0;	/* no map showing: no bars (the character
					   selection screen, the title picture) */
	sm_len = (game_started && !OV_FULL(ov_kind)
		  && msg_h > 4 * SBW) ? msg_h : 0;
	spare = need_v ? SBW : 0;	/* the map starts right of the vertical bar */
	map_x0 = spare + (Wl - spare - cols * cell_w) / 2;
	if (map_x0 < spare + MARGIN) map_x0 = spare + MARGIN;
    }
    ak_scrollers_place();
}

static void ak_scroll_to(int, int);

/* the layout again, after a change of the window, the fonts or the tiles */
static void
ak_relayout(void)
{
    ak_layout();
    if (game_started) ak_scroll_to(curs_x, curs_y);
    if (ov_kind == OV_MENU && ov_win != WIN_ERR) {
	ak_menu_layout(&wins[ov_win]);
	if (ov_page >= ov_npages) ov_page = ov_npages - 1;
    }
    ak_repaint();
}

static void
ak_scroll_to(int x, int y)
{
    int mx = (map_cols >= 8) ? 6 : 1;
    int my = (map_rows >= 8) ? 3 : 1;

    /* when the hero gets close to an edge the view jumps to put them in the
       middle, rather than creeping a cell at a time: every scroll repaints the
       whole map, which is slow on a slow machine */
    if (map_cols >= COLNO - 1) vx = 1;
    else {
	if (x < vx + mx || x > vx + map_cols - 1 - mx) vx = x - map_cols / 2;
	if (vx < 1) vx = 1;
	if (vx > COLNO - map_cols) vx = COLNO - map_cols;
    }
    if (map_rows >= ROWNO) vy = 0;
    else {
	if (y < vy + my || y > vy + map_rows - 1 - my) vy = y - map_rows / 2;
	if (vy < 0) vy = 0;
	if (vy > ROWNO - map_rows) vy = ROWNO - map_rows;
    }
    ak_scrollers_sync();
}

static void
ak_draw_heart(int x, int y, int size)
{
    static const char *heart[6] = {
	".XX.XX.", "XXXXXXX", "XXXXXXX", ".XXXXX.", "..XXX..", "...X..."
    };
    int px = size / 16, r, c;

    if (px < 1) px = 1;
    for (r = 0; r < 6; r++)
	for (c = 0; c < 7; c++)
	    if (heart[r][c] == 'X')
		ui_fill_rect(x + 1 + c * px, y + 1 + r * px, px, px, 0xff3860u);
}

/* hilite_hidden_stairs and hilite_obj_piles on a tile: a red badge with steps
   in the lower left corner, a blue one with a plus in the lower right */
static void
ak_draw_marks(x, y, size, special)
int x, y, size;
unsigned special;
{
    int px = size / 16, b;

    if (px < 1) px = 1;
    b = 5 * px;
    if ((special & MG_STAIRS) && iflags.hilite_hidden_stairs) {
	int by = y + size - b;

	ui_fill_rect(x, by, b, b, 0xc02020u);
	ui_fill_rect(x + px, by + 3 * px, 3 * px, px, 0xffffffu);
	ui_fill_rect(x + 2 * px, by + 2 * px, 2 * px, px, 0xffffffu);
	ui_fill_rect(x + 3 * px, by + px, px, px, 0xffffffu);
    }
    if ((special & MG_OBJPILE) && iflags.hilite_obj_piles) {
	int bx = x + size - b, by = y + size - b;

	ui_fill_rect(bx, by, b, b, 0x2848d8u);
	ui_fill_rect(bx + 2 * px, by + px, px, 3 * px, 0xffffffu);
	ui_fill_rect(bx + px, by + 2 * px, 3 * px, px, 0xffffffu);
    }
}

static void
ak_paint_map(void)
{
    int x, y, glyph, idx;
    int px, py;
    int ch, color;
    unsigned special;

    ak_stage1(&ak_seen[1], "first paint: map");
    for (y = vy; y < vy + map_rows && y < ROWNO; y++) {
	for (x = vx; x < vx + map_cols && x < COLNO; x++) {
	    px = map_x0 + (x - vx) * cell_w;
	    py = map_y0 + (y - vy) * cell_h;
	    glyph = mapg[y][x];
	    if (use_tiles) {
		idx = glyph2tile[glyph];
		if (idx < 0 || idx >= ntiles_loaded) idx = 0;
		ui_tile(idx, px, py, ts);
		if (iflags.hilite_pet && glyph_is_pet(glyph))
		    ak_draw_heart(px, py, ts);
		if (mapsp[y][x]) ak_draw_marks(px, py, ts, (unsigned) mapsp[y][x]);
	    } else {
		mapglyph(glyph, &ch, &color, &special, x, y);
		if (color < 0 || color > 15) color = CLR_GRAY;
		if (iflags.hilite_pet && glyph_is_pet(glyph))
		    ui_fill_rect(px, py, cell_w, cell_h, 0x602030u);
		else if ((mapsp[y][x] & MG_STAIRS) && iflags.hilite_hidden_stairs)
		    ui_fill_rect(px, py, cell_w, cell_h, 0x901818u);
		else if ((mapsp[y][x] & MG_OBJPILE) && iflags.hilite_obj_piles)
		    ui_fill_rect(px, py, cell_w, cell_h, 0x2038a0u);
		if (ch != ' ') ui_map_char(px, py, ch, colors[color]);
	    }
	}
    }
    /* cursor */
    if (curs_x >= vx && curs_x < vx + map_cols
	&& curs_y >= vy && curs_y < vy + map_rows) {
	px = map_x0 + (curs_x - vx) * cell_w;
	py = map_y0 + (curs_y - vy) * cell_h;
	ui_frame_rect(px, py, cell_w, cell_h, 0xffff58u);
	if (use_tiles && ts >= 32)
	    ui_frame_rect(px + 1, py + 1, cell_w - 2, cell_h - 2, 0xffff58u);
    }
}

/* ---- scrolling back through the messages (the Qt interface's message
   window is a list you can scroll) ---- */

/* with popup_dialog a question is asked in a box over the map, not on the
   last message line (before the game has a map it stays on the line) */
static int
ak_popup_on(void)
{
    return pl_active && iflags.wc_popup_dialog && game_started
	   && ov_kind == OV_NONE;
}

static int
ak_msg_avail(void)
{
    return (pl_active && !ak_popup_on()) ? msglines - 1 : msglines;
}

/* how many lines the window can go back from the newest */
static int
ak_msg_maxback(void)
{
    int m = nmsgs - ak_msg_avail();

    return m > 0 ? m : 0;
}

/* the message window's native scroll bar (on the left, as the NeXT interface
   guidelines have vertical bars): position 0 is the oldest message; with
   nothing to scroll back to the knob fills the bar.  The values are only sent
   when they changed. */
static int mb_pos = -1, mb_range = -1, mb_page = -1, mb_total = -1;

static void
ak_msgbar_sync(void)
{
    int range = ak_msg_maxback(), pos = range - msg_back;
    int page = ak_msg_avail(), total = nmsgs;

    if (range <= 0) { pos = 0; range = 0; page = total = 1; }
    if (pos == mb_pos && range == mb_range && page == mb_page && total == mb_total)
	return;
    mb_pos = pos; mb_range = range; mb_page = page; mb_total = total;
    ui_scroller_set(3, pos, range, page, total);
}

/* go back (positive) or forward (negative) by this many lines */
static void
ak_msg_scroll(int delta)
{
    int old = msg_back;

    msg_back += delta;
    if (msg_back > ak_msg_maxback()) msg_back = ak_msg_maxback();
    if (msg_back < 0) msg_back = 0;
    if (msg_back != old) ak_repaint_rect(0, msg_y0 - 2, Wl, msg_h + 4);
    ak_msgbar_sync();
}

static void
ak_paint_messages(void)
{
    int i, first, line, y;
    int nshow, avail, end;

    ak_stage1(&ak_seen[2], "first paint: messages");
    ui_fill_rect(0, msg_y0 - 2, Wl, msg_h + 4, 0x181820u);
    /* a prompt takes the last line and scrolls the messages up one, as
       the curses port does, so the line before it stays readable */
    avail = (pl_active && !ak_popup_on()) ? msglines - 1 : msglines;
    if (msg_back > ak_msg_maxback()) msg_back = ak_msg_maxback();
    end = nmsgs - msg_back;
    nshow = end < avail ? end : avail;
    first = end - nshow;
    for (i = 0, line = 0; i < nshow; i++, line++) {
	int idx = first + i;
	int isnew = (msg_back == 0 && idx >= nmsgs - unseen);
	y = msg_y0 + (avail - nshow + i) * chh;
	ui_text(MARGIN + SBW, y, msghist[idx], (int) strlen(msghist[idx]),
		isnew ? HEAD_RGB : DIM_RGB, 0);
    }
    if (alert_on && nmsgs > 0) {
	/* "<TAB>" after the message (over its end, if the line is full) and a
	   frame round the message lines */
	int col = (int) strlen(msghist[nmsgs - 1]) + 1, fx = SBW;

	if (col > ak_cols() - 5) col = ak_cols() - 5;
	if (col < 0) col = 0;
	y = msg_y0 + (avail - 1) * chh;
	ui_fill_rect(MARGIN + SBW + col * cw, y, 5 * cw, chh, ALERT_RGB);
	ui_text(MARGIN + SBW + col * cw, y, "<TAB>", 5, 0x101018u, 1);
	ui_frame_rect(fx, msg_y0 - 2, Wl - fx, msg_h + 4, ALERT_RGB);
	ui_frame_rect(fx + 1, msg_y0 - 1, Wl - fx - 2, msg_h + 2, ALERT_RGB);
    }
    if (pl_active && !ak_popup_on()) {
	char buf[BUFSZ + 60];
	int n;
	ui_fill_rect(SBW, msg_y0 + (msglines - 1) * chh, Wl - SBW, chh, 0x303860u);
	if (pl_has_input) sprintf(buf, "%s%s_", pl_text, pl_input);
	else sprintf(buf, "%s_", pl_text);
	n = (int) strlen(buf);
	if (n > ak_cols()) {	/* keep the end visible */
	    ui_text(MARGIN + SBW, msg_y0 + (msglines - 1) * chh,
		    buf + (n - ak_cols()), ak_cols(), HEAD_RGB, 1);
	} else
	    ui_text(MARGIN + SBW, msg_y0 + (msglines - 1) * chh, buf, n, HEAD_RGB, 1);
    }
}

/* called from botl.c around each coloured piece of the status line */
#if defined(STATUS_COLORS) && defined(TEXTCOLOR)
static void
ak_status_color(color, attr_bits)
int color, attr_bits;
{
    stat_color = (color >= 0 && color < 16) ? color : NO_COLOR;
    stat_attr = attr_bits;
}
#endif


/* ---- the map's scroll bars ---- */

static int ak_handle_other(struct ui_event *);

/* the scrollers show where the view of the map is: pos of 0..range, with
   map_rows of ROWNO rows and map_cols of COLNO-1 columns showing */
static void
ak_scrollers_sync(void)
{
    ui_scroller_set(1, vy, ROWNO - map_rows, map_rows, ROWNO);
    ui_scroller_set(2, vx - 1, COLNO - 1 - map_cols, map_cols, COLNO - 1);
    ak_msgbar_sync();
}

static void
ak_scrollers_place(void)
{
    ui_scroller_place(1, sv_x, sv_y, sv_len);
    ui_scroller_place(2, sh_x, sh_y, sh_len);
    ui_scroller_place(3, 0, msg_y0, sm_len);
    mb_pos = -1;		/* the bar may be new: tell it where it is */
    ak_scrollers_sync();
}

/* move the view of the map by dx, dy cells */
static void
ak_sb_scroll(int dx, int dy)
{
    int ox = vx, oy = vy;

    vx += dx;
    vy += dy;
    if (vx > COLNO - map_cols) vx = COLNO - map_cols;
    if (vx < 1) vx = 1;
    if (vy > ROWNO - map_rows) vy = ROWNO - map_rows;
    if (vy < 0) vy = 0;
    if (vx != ox || vy != oy) {
	ak_repaint_rect(0, map_y0, Wl, map_h);
	ui_flush();
    }
    ak_scrollers_sync();
}

/* what the user did with a scroller (bar 1 vertical, 2 horizontal; the part is
   a UISB_* value, and the position 0..1000 matters for the knob).  It runs
   while the mouse is still down, so the map follows a drag as it happens. */
static void
ak_scroll_cb(int bar, int part, int value)
{
    int range, page, cur, target;

    if (bar == 3) {
	/* the message window: the knob's position counts from the oldest
	   message, msg_back from the newest */
	int mx = ak_msg_maxback(), pg = ak_msg_avail() - 1, want;

	if (pg < 1) pg = 1;
	switch (part) {
	case UISB_LINE_BACK: want = msg_back + 1; break;
	case UISB_LINE_FWD: want = msg_back - 1; break;
	case UISB_PAGE_BACK: want = msg_back + pg; break;
	case UISB_PAGE_FWD: want = msg_back - pg; break;
	default: want = mx - (int) (((long) value * mx + 500L) / 1000L); break;
	}
	if (want != msg_back) {
	    ak_msg_scroll(want - msg_back);
	    ui_flush();
	}
	return;
    }
    if (!game_started) return;
    if (bar == 1) { range = ROWNO - map_rows; page = map_rows; cur = vy; }
    else { range = COLNO - 1 - map_cols; page = map_cols; cur = vx - 1; }
    switch (part) {
    case UISB_LINE_BACK: target = cur - 1; break;
    case UISB_LINE_FWD: target = cur + 1; break;
    case UISB_PAGE_BACK: target = cur - (page - 1); break;
    case UISB_PAGE_FWD: target = cur + (page - 1); break;
    default: target = (int) (((long) value * range + 500L) / 1000L); break;
    }
    if (bar == 1) ak_sb_scroll(0, target - cur);
    else ak_sb_scroll(target - cur, 0);
}


/* ---- the icon status area ---- */

enum { SI_STR, SI_DEX, SI_CON, SI_INT, SI_WIS, SI_CHA, SI_CHAOTIC, SI_NEUTRAL,
       SI_LAWFUL, SI_SATIATED, SI_HUNGRY, SI_CONFUSED, SI_SICK_FP, SI_SICK_IL,
       SI_BLIND, SI_STUNNED, SI_HALLU, SI_ENC1 /* ..SI_ENC1 + 4 */ };
#define SI_PX 20
#define ST_GAP 10
#define ST_FLASH 3	/* turns an attribute that changed stays green or red */

extern const char *hu_stat[];
#define SATIATED 0	/* the hunger states, from eat.c */
#define HUNGRY 2
extern const char *const enc_stat[];

/* The toolbar's and status area's pictures as opaque images with the colour
   behind them baked in, so each is drawn with one call instead of one per run
   of pixels (see ui_icons_load()).  Strip 0: the status pictures, SI_CELL
   points square; strip 1: the toolbar's, at twice the size on the button face. */
#define SI_CELL (SI_PX + 2)
#define TB_CW   24
#define TB_CH   26

static unsigned
tb_pic_rgb(c)
int c;
{
    switch (c) {
    case 'o': return 0xff6d00u;
    case 'p': return 0xffb696u;
    case 'r': return 0xb64500u;
    default: return 0x000000u;	/* 'k' */
    }
}

static void
ak_bake_icons(void)
{
    static unsigned char *si_rgb = 0, *tb_rgb = 0;
    int i, r, c, k, n = (int) (sizeof si_icons / sizeof si_icons[0]);
    unsigned char *p, *q;
    unsigned rgb;

    si_rgb = (unsigned char *) alloc((unsigned) (n * SI_CELL * SI_CELL * 3));
    for (i = 0; i < n; i++) {
	p = si_rgb + (long) i * SI_CELL * SI_CELL * 3;
	for (k = 0; k < SI_CELL * SI_CELL; k++) {
	    p[3 * k] = 0xc4; p[3 * k + 1] = 0xc4; p[3 * k + 2] = 0xcc;
	}
	for (r = 0; r < SI_PX; r++)
	    for (c = 0; c < SI_PX; c++) {
		int ch = si_icons[i].pic[r][c];

		if (ch == ' ') continue;
		rgb = si_icons[i].pal[ch - '0'];
		q = p + ((long) (r + 1) * SI_CELL + c + 1) * 3;
		q[0] = (unsigned char) (rgb >> 16);
		q[1] = (unsigned char) (rgb >> 8);
		q[2] = (unsigned char) rgb;
	    }
    }
    si_icons_ok = ui_icons_load(0, si_rgb, n, SI_CELL, SI_CELL);

    tb_rgb = (unsigned char *) alloc((unsigned) (NTB * TB_CW * TB_CH * 3));
    for (i = 0; i < NTB; i++) {
	p = tb_rgb + (long) i * TB_CW * TB_CH * 3;
	for (k = 0; k < TB_CW * TB_CH; k++) {
	    p[3 * k] = (unsigned char) (TB_FACE >> 16);
	    p[3 * k + 1] = (unsigned char) (TB_FACE >> 8);
	    p[3 * k + 2] = (unsigned char) TB_FACE;
	}
	for (r = 0; r < 13; r++)
	    for (c = 0; c < 12; c++) {
		int ch = tb_buttons[i].pic[r][c];
		int dy, dx;

		if (ch == ' ') continue;
		rgb = tb_pic_rgb(ch);
		for (dy = 0; dy < 2; dy++)
		    for (dx = 0; dx < 2; dx++) {
			q = p + ((long) (2 * r + dy) * TB_CW + 2 * c + dx) * 3;
			q[0] = (unsigned char) (rgb >> 16);
			q[1] = (unsigned char) (rgb >> 8);
			q[2] = (unsigned char) rgb;
		    }
	    }
    }
    tb_icons_ok = ui_icons_load(1, tb_rgb, NTB, TB_CW, TB_CH);
}

/* the status area reads the hero (u.*), which does not exist until the game
   is started or restored; the map window is made before that */
static int
ak_stat_ready(void)
{
    return game_started && u.uhpmax > 0;
}

/* note which attributes have changed, for the green and red flashes */
static void
ak_stat_sample(void)
{
    int i, v;

    if (!ak_stat_ready()) return;
    for (i = 0; i < 6; i++) {
	v = ACURR(i);
	if (st_prev[i] >= 0 && v != st_prev[i]) {
	    st_chg_turn[i] = moves;
	    st_chg_dir[i] = v > st_prev[i] ? 1 : -1;
	}
	st_prev[i] = v;
    }
}

static void
ak_si_draw(which, x, y)
int which, x, y;
{
    const struct si_icon *ic = &si_icons[which];
    int r, c, run;

    if (si_icons_ok) {
	ui_icon_draw(0, which, x - 1, y - 1);
	return;
    }
    /* a light plate: some of the pictures are dark */
    ui_fill_rect(x - 1, y - 1, SI_PX + 2, SI_PX + 2, 0xc4c4ccu);

    for (r = 0; r < SI_PX; r++) {
	const char *row = ic->pic[r];

	for (c = 0; c < SI_PX; c += run) {
	    run = 1;
	    if (row[c] == ' ') continue;
	    while (c + run < SI_PX && row[c + run] == row[c]) run++;
	    ui_fill_rect(x + c, y + r, run, 1, ic->pal[row[c] - '0']);
	}
    }
}

/* ---- statuscolors, hitpointbar and energybar ---- */

#if defined(STATUS_COLORS) && defined(TEXTCOLOR)
extern const struct percent_color_option *hp_colors;
extern const struct percent_color_option *pw_colors;
extern const struct text_color_option *text_colors;
extern struct color_option FDECL(text_color_of,
			(const char *, const struct text_color_option *));
extern struct color_option FDECL(percentage_color_of,
			(int, int, const struct percent_color_option *));
#endif

/* for the next st_cell(): ATR_* bits, and whether a bar is behind it (1 the hit
   points, 2 the power) */
static int st_attrs = 0, st_bar = 0;

#if defined(STATUS_COLORS) && defined(TEXTCOLOR)
/* the colour a STATUSCOLOR rule gives, or dflt when it gives none; its
   attributes are left for the next st_cell() */
static unsigned
st_rule(co, dflt)
struct color_option co;
unsigned dflt;
{
    st_attrs = co.attr_bits;
    if (co.color < 0 || co.color > 15 || co.color == NO_COLOR) return dflt;
    return co.color == CLR_BLACK ? DIM_RGB : colors[co.color];
}
#endif

/* the colour of the hit points or the power (is_hp 0): a rule of the options
   file, else dflt */
static unsigned
st_pct_rgb(is_hp, cur, max, dflt)
int is_hp, cur, max;
unsigned dflt;
{
#if defined(STATUS_COLORS) && defined(TEXTCOLOR)
    if (iflags.use_status_colors)
	return st_rule(percentage_color_of(cur, max, is_hp ? hp_colors : pw_colors),
		       dflt);
#endif
    return dflt;
}

/* the same for hunger, burden and the conditions, which go by their text */
static unsigned
st_text_rgb(text, dflt)
const char *text;
unsigned dflt;
{
#if defined(STATUS_COLORS) && defined(TEXTCOLOR)
    if (iflags.use_status_colors)
	return st_rule(text_color_of(text, text_colors), dflt);
#endif
    return dflt;
}

/* the hitpointbar and energybar options: a bar w wide at x,y, filled by how
   many hit points (or, with is_hp 0, how much power) you have left, for the
   text to be drawn on */
static void
ak_pct_bar(is_hp, x, y, w)
int is_hp, x, y, w;
{
    int hp = !is_hp ? u.uen : Upolyd ? u.mh : u.uhp;
    int hpmax = !is_hp ? u.uenmax : Upolyd ? u.mhmax : u.uhpmax;
    int fill, keep = st_attrs;
    unsigned rgb = colors[CLR_GREEN];

    if (hp < 0) hp = 0;
    if (hpmax < 1) hpmax = 1;
    if (hp > hpmax) hp = hpmax;
    if (!is_hp) rgb = (hp * 3 <= hpmax) ? 0xa040d0u : 0x4068f0u;
    else if (hp * 7 <= hpmax || hp < 6) rgb = colors[CLR_RED];
    else if (hp * 3 <= hpmax) rgb = 0xd0a000u;
    rgb = st_pct_rgb(is_hp, hp, hpmax, rgb);
    st_attrs = keep;
    fill = (int) ((long) w * hp / hpmax);
    if (hp > 0 && fill < 1) fill = 1;
    ui_fill_rect(x, y, w, chh, 0x383844u);
    /* darkened, so that light text can be read on it */
    if (fill > 0) ui_fill_rect(x, y, fill, chh, (rgb >> 1) & 0x7f7f7fu);
}

/* one field: an optional picture and a text, at least minc characters wide;
   starts a new row if it does not fit on this one */
static void
st_cell(icon, text, fg, bold, minc)
int icon;
const char *text;
unsigned fg;
int bold, minc;
{
    int n = (int) strlen(text), w;

    if (n < minc) n = minc;
    w = (icon >= 0 ? SI_PX + 4 : 0) + n * cw + ST_GAP;
    if (st_sx > 0 && st_sx + w > st_sw) {
	st_sx = 0;
	st_sy += st_rowh;
    }
    if (st_sdraw && st_sy + st_rowh <= stat_h) {
	int x = MARGIN + st_sx, y = stat_y0 + st_sy;

	if (icon >= 0) {
	    ak_si_draw(icon, x, y + (st_rowh - SI_PX) / 2);
	    x += SI_PX + 4;
	}
	if (text[0]) {
	    int ty = y + (st_rowh - chh) / 2, tw = (int) strlen(text) * cw;

	    if (st_bar) {
		ak_pct_bar(st_bar == 1, x, ty, tw);
		fg = HEAD_RGB;
	    } else if (st_attrs & (1 << ATR_INVERSE)) {
		ui_fill_rect(x, ty, tw, chh, fg);
		fg = STATBG;
	    } else if (st_attrs & (1 << ATR_DIM))
		fg = ((fg >> 1) & 0x7f7f7fu) + ((fg >> 3) & 0x1f1f1fu);
	    if (st_attrs & ((1 << ATR_BOLD) | (1 << ATR_BLINK))) bold = 1;
	    ui_text(x, ty, text, (int) strlen(text), fg, bold);
	    if (st_attrs & (1 << ATR_ULINE))
		ui_fill_rect(x, ty + chh - 1, tw, 1, fg);
	}
    }
    st_attrs = st_bar = 0;
    st_sx += w;
}

static void
st_group(void)
{
    if (st_sx > 0) {
	st_sx = 0;
	st_sy += st_rowh;
    }
}

/* hunger, burden or a condition: rgb is its colour when no rule has another */
static void
st_cond(icon, text, rgb)
int icon;
const char *text;
unsigned rgb;
{
    rgb = st_text_rgb(text, rgb);
    st_cell(icon, text, rgb, 0, 0);
}

/* d is the place in the display order (STR, DEX, CON, INT, WIS, CHA: the
   order of the icons and of the status lines); the game numbers its
   attributes in another order (A_STR, A_INT, A_WIS, A_DEX, A_CON, A_CHA) */
static void
st_attr(d)
int d;
{
    static const char *const nm[6] = { "STR", "DEX", "CON", "INT", "WIS", "CHA" };
    static const int game_attr[6] = { A_STR, A_DEX, A_CON, A_INT, A_WIS, A_CHA };
    int i = game_attr[d];
    char buf[24];
    unsigned fg = TEXT_RGB;
    int v = ACURR(i);

    if (i == A_STR && v > 18) {
	if (v > STR18(100)) Sprintf(buf, "%s:%d", nm[d], v - 100);
	else if (v < STR18(100)) Sprintf(buf, "%s:18/%02d", nm[d], v - 18);
	else Sprintf(buf, "%s:18/**", nm[d]);
    } else
	Sprintf(buf, "%s:%d", nm[d], v);
    if (st_chg_turn[i] > 0 && moves < st_chg_turn[i] + ST_FLASH)
	fg = st_chg_dir[i] > 0 ? 0x60ff60u : 0xff6060u;
    st_cell(SI_STR + d, buf, fg, 0, 10);
}

/* the whole area: width is what it may use; with draw set it is painted
   (at stat_y0, within stat_h), else only its height is returned */
static int
ak_stat_build(width, draw)
int width, draw;
{
    char buf[BUFSZ], tb[32], name[BUFSZ];
    int hp = Upolyd ? u.mh : u.uhp, hpmax = Upolyd ? u.mhmax : u.uhpmax;
    unsigned fg;
    long money;

    ak_stage1(&ak_seen[draw ? 9 : 8], draw ? "first status paint build" : "first status size build");
    st_sx = st_sy = 0;
    st_sw = width;
    st_sdraw = draw;
    st_rowh = (chh + 4 > SI_PX + 2) ? chh + 4 : SI_PX + 2;
    if (hp < 0) hp = 0;

    /* name and place */
    strncpy(name, plname, 10);
    name[10] = 0;
    if (name[0] >= 'a' && name[0] <= 'z') name[0] += 'A' - 'a';
    if (Upolyd) Sprintf(buf, "%s the %s", name, mons[u.umonnum].mname);
    else Sprintf(buf, "%s the %s", name,
		 rank_of(u.ulevel, Role_switch, flags.female));
    st_cell(-1, buf, HEAD_RGB, 1, 26);
    (void) describe_level(buf);
    {
	int n = (int) strlen(buf);

	while (n > 0 && buf[n - 1] == ' ') buf[--n] = 0;
    }
    st_cell(-1, buf, HEAD_RGB, 1, 12);
    st_group();

    /* attributes */
    {
	int i;

	for (i = 0; i < 6; i++) st_attr(i);
    }
    st_group();

    /* the numbers */
#ifndef GOLDOBJ
    money = u.ugold;
#else
    money = money_cnt(invent);
#endif
    Sprintf(buf, "Au:%ld", money);
    st_cell(-1, buf, 0xffd860u, 0, 11);
    fg = TEXT_RGB;
    if (hp * 7 <= hpmax || hp < 6) fg = colors[CLR_RED];
    else if (hp * 3 <= hpmax) fg = colors[CLR_YELLOW];
    Sprintf(buf, "HP:%d(%d)", hp, hpmax);
    fg = st_pct_rgb(1, hp, hpmax, fg);
    st_bar = iflags.hitpointbar ? 1 : 0;
    st_cell(-1, buf, fg, 0, 13);
    fg = TEXT_RGB;
    if (u.uen * 3 <= u.uenmax && u.uenmax > 0) fg = colors[CLR_YELLOW];
    Sprintf(buf, "Pw:%d(%d)", u.uen, u.uenmax);
    fg = st_pct_rgb(0, u.uen, u.uenmax, fg);
    st_bar = iflags.energybar ? 2 : 0;
    st_cell(-1, buf, fg, 0, 13);
    Sprintf(buf, "AC:%d", u.uac);
    st_cell(-1, buf, TEXT_RGB, 0, 6);
    if (iflags.showthac0) {
	thac0_text(tb);
	Sprintf(buf, "%s:%s", thac0_label(), tb);
	st_cell(-1, buf, TEXT_RGB, 0, 11);
    }
    if (iflags.showdmgbonus) {
	dmgbonus_text(tb);
	Sprintf(buf, "Dmg:%s", tb);
	st_cell(-1, buf, TEXT_RGB, 0, 8);
    }
    if (Upolyd) Sprintf(buf, "HD:%d", mons[u.umonnum].mlevel);
    else Sprintf(buf, "Lvl:%u", u.ulevel);
    st_cell(-1, buf, TEXT_RGB, 0, 7);
#ifdef EXP_ON_BOTL
    if (!Upolyd && flags.showexp) {
	Sprintf(buf, "Exp:%ld", u.uexp);
	st_cell(-1, buf, TEXT_RGB, 0, 10);
    }
#endif
    if (iflags.showweight) {
	int wcap = weight_cap();
	long wcur = (long) (inv_weight() + wcap);

	Sprintf(buf, "Wt:%ld/%ld", wcur, (long) wcap);
	st_cell(-1, buf, wcur > wcap ? colors[CLR_YELLOW] : TEXT_RGB, 0, 12);
    }
    if (iflags.showdmg) {
	Sprintf(buf, "Took:%d", iflags.last_dmg_taken);
	st_cell(-1, buf, iflags.last_dmg_taken ? 0xff8080u : DIM_RGB, 0, 9);
	if (u.ulevel >= showdmg_level()) {
	    Sprintf(buf, "Dealt:%d", iflags.last_dmg_dealt);
	    st_cell(-1, buf, iflags.last_dmg_dealt ? 0x80ff80u : DIM_RGB, 0, 10);
	}
    }
    if (flags.time) {
	Sprintf(buf, "T:%ld", moves);
	st_cell(-1, buf, TEXT_RGB, 0, 8);
    }
#ifdef SCORE_ON_BOTL
    if (flags.showscore) {
	Sprintf(buf, "S:%ld", botl_score());
	st_cell(-1, buf, TEXT_RGB, 0, 10);
    }
#endif
    st_group();

    if (!draw) {
	/* alignment, hunger, burden and conditions: two rows are kept for
	   them, so the map does not move as they come and go */
	return st_sy + 2 * st_rowh;
    }

    /* alignment, hunger, burden and the conditions */
    st_cell(u.ualign.type == A_CHAOTIC ? SI_CHAOTIC
	    : u.ualign.type == A_NEUTRAL ? SI_NEUTRAL : SI_LAWFUL,
	    u.ualign.type == A_CHAOTIC ? "Chaotic"
	    : u.ualign.type == A_NEUTRAL ? "Neutral" : "Lawful", TEXT_RGB, 0, 7);
    if (strcmp(hu_stat[u.uhs], "        ")) {
	char *e;

	strcpy(buf, hu_stat[u.uhs]);
	for (e = buf + strlen(buf); e > buf && e[-1] == ' '; ) *--e = 0;
	st_cond(u.uhs == SATIATED ? SI_SATIATED : SI_HUNGRY, buf,
		u.uhs > HUNGRY ? colors[CLR_RED] : colors[CLR_YELLOW]);
    }
    {
	int cap = near_capacity();

	if (cap > UNENCUMBERED)
	    st_cond(SI_ENC1 + cap - 1, enc_stat[cap], colors[CLR_YELLOW]);
    }
    if (Confusion) st_cond(SI_CONFUSED, "Conf", colors[CLR_YELLOW]);
    if (Sick) {
	if (u.usick_type & SICK_VOMITABLE)
	    st_cond(SI_SICK_FP, "FoodPois", colors[CLR_RED]);
	if (u.usick_type & SICK_NONVOMITABLE)
	    st_cond(SI_SICK_IL, "Ill", colors[CLR_RED]);
    }
    if (Blind) st_cond(SI_BLIND, "Blind", colors[CLR_YELLOW]);
    if (Stunned) st_cond(SI_STUNNED, "Stun", colors[CLR_YELLOW]);
    if (Hallucination) st_cond(SI_HALLU, "Hallu", colors[CLR_YELLOW]);
    /* the conditions that have no picture in the Qt interface */
    if (u.upoison) st_cond(-1, "Pois", colors[CLR_RED]);
    if (wither_stacks()) {
	Sprintf(buf, wither_stacks() > 1 ? "Wither%d" : "Wither", wither_stacks());
	st_cond(-1, buf, colors[CLR_RED]);
    }
    if (u.utorment)
	st_cond(-1, u.utormentnumb ? "Numb" : "Torm", colors[CLR_RED]);
    if (u.uadrenaline > 0) st_cond(-1, "Adren", colors[CLR_BRIGHT_GREEN]);
    else if (u.uexhaust > 0) st_cond(-1, "Exhaust", colors[CLR_YELLOW]);
    if (Slow) st_cond(-1, "Slow", colors[CLR_YELLOW]);
    if (Levitation) st_cond(-1, "Lev", colors[CLR_CYAN]);
    if (Flying) st_cond(-1, "Fly", colors[CLR_CYAN]);
    if (u.usteed) st_cond(-1, "Ride", colors[CLR_CYAN]);
    if (Slimed) st_cond(-1, "Slime", colors[CLR_RED]);
    if (Stoned) st_cond(-1, "Stone", colors[CLR_RED]);
    if (Strangled) st_cond(-1, "Strngl", colors[CLR_RED]);
    return st_sy + st_rowh;
}

static void
ak_paint_status(void)
{
    int i, j, k, n, x, y;
    unsigned fg, bg;
    char run[BUFSZ];

    ak_stage1(&ak_seen[3], "first paint: status");
    ui_fill_rect(0, stat_y0 - 2, Wl, stat_h + 4, STATBG);
    if (st_on) {
	(void) ak_stat_build(Wl - 2 * MARGIN, 1);
	return;
    }
    for (i = 0; i < status_lines; i++) {
	int b0[2], b1[2], b;		/* the hit points and the power, for the bars */

	n = (int) strlen(statline[i]);
	y = stat_y0 + i * chh;
	for (b = 0; b < 2; b++) {
	    char *p, *q;

	    b0[b] = b1[b] = -1;
	    if (!(b ? iflags.energybar : iflags.hitpointbar) || !ak_stat_ready())
		continue;
	    p = strstr(statline[i], b ? "Pw:" : "HP:");
	    q = p ? strchr(p, ')') : 0;
	    if (q) {
		b0[b] = (int) (p - statline[i]);
		b1[b] = (int) (q - statline[i]) + 1;
		ak_pct_bar(!b, MARGIN + b0[b] * cw, y, (b1[b] - b0[b]) * cw);
	    }
	}
	for (j = 0; j < n; j = k) {
	    /* one run of characters that share a colour and attributes */
	    for (k = j; k < n && statcol[i][k] == statcol[i][j]
			 && statatr[i][k] == statatr[i][j]; k++)
		run[k - j] = statline[i][k];
	    x = MARGIN + j * cw;
	    fg = (statcol[i][j] < 16) ? colors[statcol[i][j]] : TEXT_RGB;
	    bg = STATBG;
	    if (statcol[i][j] == CLR_BLACK) fg = DIM_RGB;
	    if ((j >= b0[0] && j < b1[0]) || (j >= b0[1] && j < b1[1])) {
		if (statcol[i][j] < 16) fg = HEAD_RGB;	/* (the bar has the colour) */
	    } else if (statatr[i][j] & (1 << ATR_INVERSE)) {
		unsigned t = fg;
		fg = bg;
		bg = t;
		ui_fill_rect(x, y, (k - j) * cw, chh, bg);
	    }
	    ui_text(x, y, run, k - j, fg,
		    (statatr[i][j] & (1 << ATR_BOLD)) ? 1 : 0);
	}
    }
}

/* ---- MENUCOLOR ---- */

#ifdef MENU_COLOR
extern struct menucoloring *menu_colorings;
#endif

/* What the options file's MENUCOLOR lines say about this menu line: *color is
   -1 when none of them matches.  It is looked up once, when the line is made,
   and the menucolors option is checked when the line is drawn, so turning the
   option on or off needs only a repaint. */
static void
ak_menucolor(str, color, attr)
const char *str;
int *color, *attr;
{
#ifdef MENU_COLOR
    struct menucoloring *mc;

    for (mc = menu_colorings; mc; mc = mc->next)
# ifdef MENU_COLOR_REGEX
#  ifdef MENU_COLOR_REGEX_POSIX
	if (regexec(&mc->match, str, 0, NULL, 0) == 0) {
#  else
	if (re_search(&mc->match, str, strlen(str), 0, 9999, 0) >= 0) {
#  endif
# else
	if (pmatch(mc->match, str)) {
# endif
	    *color = (mc->color >= 0 && mc->color < 16) ? mc->color : NO_COLOR;
	    *attr = mc->attr;
	    return;
	}
#endif
    *color = -1;
    *attr = ATR_NONE;
}

/* ---- the pictures of the items in menus (the menu_glyphs option) ---- */

/* The size of a picture: a tile that fits a line of text, or 0 for the map's
   symbol instead.  OPENSTEP keeps the tiles ready in one size only, the map's,
   and would make them all again for another. */
static int
ak_pic_size(void)
{
#if defined(__NeXT__) && !defined(__APPLE__)
    return (use_tiles && ts <= chh) ? ts : 0;
#else
    return !use_tiles ? 0 : chh < 16 ? chh : 16;
#endif
}

/* how many columns of text a picture and the space after it take */
static int
ak_pic_cols(void)
{
    int size = ak_pic_size();

    if (!iflags.use_menu_glyphs) return 0;
    return size ? (size + 4 + cw - 1) / cw : 2;
}

static void
ak_menu_pic(glyph, x, y)
int glyph, x, y;
{
    int size = ak_pic_size(), idx, ch, color;
    unsigned special;
    char one[2];

    if (glyph < 0 || glyph >= NO_GLYPH) return;
    if (size) {
	idx = glyph2tile[glyph];
	if (idx < 0 || idx >= ntiles_loaded) return;
	ui_tile(idx, x, y + (chh - size) / 2, size);
	return;
    }
    mapglyph(glyph, &ch, &color, &special, 0, 0);
    if (color < 0 || color > 15) color = CLR_GRAY;
    one[0] = (char) ch;
    one[1] = 0;
    ui_text(x, y, one, 1, colors[color], 0);
}

/* Draw a menu line whose first pre characters (the letter in front) are not
   part of what MENUCOLOR colours.  rgb and bold are for a line, or the part
   of it, that has no colour of its own; bg is what it is drawn on.  After the
   letter come gcols columns (0 for none) with the picture of the item. */
static void
ak_menu_text(x, y, s, n, pre, gcols, glyph, rgb, bold, mcolor, mattr, bg)
int x, y, n, pre, gcols, glyph, bold, mcolor, mattr;
const char *s;
unsigned rgb, bg;
{
    unsigned fg = rgb;
    int plain = (mcolor < 0 || !iflags.use_menu_color);

    if (plain && gcols == 0) {
	ui_text(x, y, s, n, rgb, bold);
	return;
    }
    if (pre > n) pre = n;
    if (pre > 0) ui_text(x, y, s, pre, rgb, 0);
    x += pre * cw;
    s += pre;
    n -= pre;
    if (gcols > 0) {
	ak_menu_pic(glyph, x, y);
	x += gcols * cw;
    }
    if (n <= 0) return;
    if (plain) {
	ui_text(x, y, s, n, rgb, bold);
	return;
    }
    if (mcolor != NO_COLOR) {
	fg = colors[mcolor];
	/* the dark colours would be lost on a selected line */
	if (bg == SEL_RGB) fg = ((fg >> 1) & 0x7f7f7fu) + 0x7f7f7fu;
    }
    if (mattr == ATR_DIM)
	fg = ((fg >> 1) & 0x7f7f7fu) + ((fg >> 3) & 0x1f1f1fu);
    if (mattr == ATR_INVERSE) {
	ui_fill_rect(x, y, n * cw, chh, fg);
	fg = 0x101018u;
    }
    /* (nothing here blinks: such a line is bold) */
    ui_text(x, y, s, n, fg, mattr == ATR_BOLD || mattr == ATR_BLINK);
    if (mattr == ATR_ULINE) ui_fill_rect(x, y + chh - 1, n * cw, 1, fg);
}

/* the permanent inventory pane on the right */
/* What you wear and wield, as a picture of the body (the Qt interface's
   inventory usage window): three columns and six rows of cells, each the
   item in that place, an empty floor tile where there could be one and
   nothing in the corners.  (Not in the Qt picture: the belt and the readied
   launcher, in the cells at the waist beside the shirt.)

       0 1 2
     0 s h b      s second weapon, h helmet, b blindfold
     1 S " w      S shield, " amulet, w weapon
     2 g C g      g gloves, C cloak
     3 = A =      = rings, A body armor
     4 B u L      B belt, u shirt (boots when there is none), L readied launcher
     5   f        f boots                                          */
#define DOLL_COLS 3
#define DOLL_ROWS 6

static void
ak_doll_cell(obj, canbe, px, py, dw, dh)
struct obj *obj;
int canbe, px, py, dw, dh;
{
    int glyph, idx, ch, color;
    unsigned special;
    char s[2];

    if (obj) glyph = obj_to_glyph(obj);
    else if (canbe) glyph = cmap_to_glyph(S_room);
    else return;
    if (use_tiles) {
	idx = glyph2tile[glyph];
	if (idx < 0 || idx >= ntiles_loaded) idx = 0;
	ui_tile(idx, px, py, dw);
    } else {
	mapglyph(glyph, &ch, &color, &special, 0, 0);
	if (color < 0 || color > 15) color = CLR_GRAY;
	if (ch != ' ') {
	    s[0] = (char) ch; s[1] = 0;
	    ui_text(px + (dw - cw) / 2, py + (dh - chh) / 2, s, 1, colors[color], 0);
	}
    }
}

/* the size of one cell of the picture that fits the pane and leaves room
   for the list under it, or 0 for no picture */
static int
ak_doll_size(int *dwp, int *dhp)
{
    int dw, dh;

    if (!iflags.invusage || inv_w <= 0) return 0;
    if (use_tiles) {
	dw = dh = ts > 32 ? 32 : ts;
	if (dw * DOLL_COLS > inv_w - 2 * MARGIN) dw = dh = (inv_w - 2 * MARGIN) / DOLL_COLS;
    } else {
	dw = 2 * cw;
	dh = chh;
    }
    if (dw < 8) return 0;
    /* the header, the picture and at least four lines of the list */
    if (MARGIN + chh + 2 + dh * DOLL_ROWS + 4 + 4 * chh > H) return 0;
    *dwp = dw;
    *dhp = dh;
    return dh * DOLL_ROWS + 4;
}

static void
ak_paint_doll(x0, y0, dw, dh)
int x0, y0, dw, dh;
{
#define DC(o, canbe, c, r) ak_doll_cell(o, canbe, x0 + (c) * dw, y0 + (r) * dh, dw, dh)
    DC((struct obj *) 0, 0, 0, 5);
    DC((struct obj *) 0, 0, 2, 5);
    DC(uarmb, 1, 0, 4);
    DC(ulauncher, 1, 2, 4);
    DC(uarm, 1, 1, 3);
    DC(uarmc, 1, 1, 2);
    DC(uarmh, 1, 1, 0);
    DC(uarms, 1, 0, 1);
    DC(uarmg, 1, 0, 2);
    DC(uarmg, 1, 2, 2);
#ifdef TOURIST
    DC(uarmf, 1, 1, 5);
    DC(uarmu, 1, 1, 4);
#else
    DC((struct obj *) 0, 0, 1, 5);
    DC(uarmf, 1, 1, 4);
#endif
    DC(uleft, 1, 0, 3);
    DC(uright, 1, 2, 3);
    DC(uwep, 1, 2, 1);
    DC(uswapwep, 1, 0, 0);
    DC(uamul, 1, 1, 1);
    DC(ublindf, 1, 2, 0);
#undef DC
}

static void
ak_paint_inv(void)
{
    int i, y, rows, maxc, shown;
    char buf[BUFSZ + 8];

    ak_stage1(&ak_seen[4], "first paint: inventory pane");
    ui_fill_rect(Wl, 0, inv_w, H, 0x181820u);
    ui_fill_rect(Wl, 0, 1, H, EDGE_RGB);
    ui_text(Wl + MARGIN, MARGIN, "Inventory", 9, HEAD_RGB, 1);
    y = MARGIN + chh + 2;
    {
	int dw, dh, used = ak_doll_size(&dw, &dh);

	if (used > 0) {
	    ak_paint_doll(Wl + MARGIN, y, dw, dh);
	    y += used;
	}
    }
    rows = (H - MARGIN - y) / chh;
    maxc = (inv_w - 2 * MARGIN) / cw;
    if (maxc > BUFSZ - 1) maxc = BUFSZ - 1;
    if (ninv == 0) {
	ui_text(Wl + MARGIN, y, "Not carrying anything", 21, DIM_RGB, 0);
	return;
    }
    shown = (ninv > rows) ? rows - 1 : ninv;
    for (i = 0; i < shown; i++) {
	struct invline *l = &invl[i];
	int n, g = l->accel ? ak_pic_cols() : 0;

	if (l->accel) sprintf(buf, "%c) %s", l->accel, l->text);
	else strncpy(buf, l->text, sizeof buf - 1);
	buf[sizeof buf - 1] = 0;
	n = (int) strlen(buf);
	if (n > maxc - g) { n = maxc - g; buf[n - 1] = '~'; }	/* cut off */
	ak_menu_text(Wl + MARGIN, y + i * chh, buf, n, l->accel ? 3 : 0,
		     g, l->glyph,
		     l->accel ? TEXT_RGB : HEAD_RGB, l->accel ? 0 : 1,
		     l->mcolor, l->mattr, 0x181820u);
    }
    if (shown < ninv) {
	sprintf(buf, "(%d more)", ninv - shown);
	ui_text(Wl + MARGIN, y + shown * chh, buf, (int) strlen(buf), DIM_RGB, 0);
    }
}

/* the line at the bottom of the menu/text box */
static void
ak_menu_foot(foot, page)
char *foot;
int page;
{
    if (ov_how == PICK_NONE)
	strcpy(foot, ov_npages > 1 ?
	       "Space: next page   Esc: close" : "Press a key to continue");
    else if (ov_how == PICK_ONE)
	strcpy(foot, "Press the letter to choose   Esc: cancel");
    else
	strcpy(foot, "Letters select   Return: done   Esc: cancel");
    if (ov_npages > 1)
	sprintf(foot + strlen(foot), "  (page %d of %d)", page, ov_npages);
}

/* the menu/text box */
static void
ak_paint_overlay(void)
{
    struct awin *w;
    int i, y, n, shown;
    char buf[BUFSZ + 16];
    char foot[96];
    int tx;

    if (ov_win == WIN_ERR) return;
    w = &wins[ov_win];
    ui_fill_rect(ov_x, ov_y, ov_w, ov_h, PANEL_RGB);
    ui_frame_rect(ov_x, ov_y, ov_w, ov_h, EDGE_RGB);
    ui_frame_rect(ov_x + 1, ov_y + 1, ov_w - 2, ov_h - 2, EDGE_RGB);
    y = ov_y + chh / 2;
    tx = ov_x + cw;
    if (w->prompt && w->prompt[0]) {
	ui_text(tx, y, w->prompt, (int) strlen(w->prompt), HEAD_RGB, 1);
    }
    y += chh + chh / 2;
    shown = 0;
    for (i = 0; i < w->nitems; i++) {
	struct amitem *it = &w->items[i];
	int color = TEXT_RGB, pre = 0, g;
	unsigned bg = PANEL_RGB;
	if (it->page != ov_page) continue;
	if (it->hasid && ov_how != PICK_NONE) {
	    if (it->selected) {
		bg = SEL_RGB;
		ui_fill_rect(ov_x + 3, y, ov_w - 6, chh, SEL_RGB);
	    }
	    if (it->selected && it->count > 0)
		sprintf(buf, "%c %c %ld %s", it->accel ? it->accel : ' ', '#',
			it->count, it->text);
	    else
		sprintf(buf, "%c %c %s", it->accel ? it->accel : ' ',
			it->selected ? '+' : '-', it->text);
	    pre = (int) (strlen(buf) - strlen(it->text));
	} else {
	    strncpy(buf, it->text, BUFSZ);
	    buf[BUFSZ] = 0;
	    if (it->attr == ATR_BOLD || it->attr == ATR_INVERSE) color = HEAD_RGB;
	    else if (it->attr == ATR_DIM) color = DIM_RGB;
	    if (ov_how != PICK_NONE && !it->hasid) color = 0xa8c0ffu;
	}
	g = (it->hasid || it->glyph != NO_GLYPH) ? ov_gcols : 0;
	n = (int) strlen(buf);
	if (n > ov_cols - 2 - g) n = ov_cols - 2 - g;
	ak_menu_text(tx, y, buf, n, pre, g, it->glyph, color, it->attr == ATR_BOLD,
		     it->mcolor, it->mattr, bg);
	y += chh;
	shown++;
    }
    /* footer */
    y = ov_y + ov_h - chh - chh / 2;
    if (ov_finding) {
	sprintf(foot, "Search for: %s_", ov_find);
	n = (int) strlen(foot);
	shown = n > ov_cols ? n - ov_cols : 0;	/* keep the end visible */
	ui_text(tx, y, foot + shown, n - shown, HEAD_RGB, 1);
	return;
    }
    if (ov_count > 0) {
	sprintf(foot, "Count: %d   then the letter of an item", ov_count);
	ui_text(tx, y, foot, (int) strlen(foot), HEAD_RGB, 1);
	return;
    }
    ak_menu_foot(foot, ov_page + 1);
    n = (int) strlen(foot);
    if (n > ov_cols) n = ov_cols;
    ui_text(tx, y, foot, n, DIM_RGB, 0);
}

static void
ak_paint_grid(void)
{
    struct awin *w = &wins[AK_GRID];
    int r, c, x0, y0;
    char s[2];

    ui_fill_rect(0, 0, W, H, BG_RGB);
    if (!w->gch) return;
    x0 = (W - GRID_COLS * cw) / 2;
    if (x0 < 0) x0 = 0;
    y0 = (H - GRID_ROWS * chh) / 2;
    if (y0 < 0) y0 = 0;
    for (r = 0; r < GRID_ROWS; r++)
	for (c = 0; c < GRID_COLS; c++) {
	    unsigned char ch = w->gch[r * GRID_COLS + c];
	    int col = w->gcol[r * GRID_COLS + c];
	    int attr = w->gattr[r * GRID_COLS + c];
	    unsigned fg = colors[col & 15];
	    if (ch == ' ' && attr != ATR_INVERSE) continue;
	    if (attr == ATR_INVERSE) {
		ui_fill_rect(x0 + c * cw, y0 + r * chh, cw, chh, fg);
		fg = BG_RGB;
	    }
	    s[0] = (char) ch; s[1] = 0;
	    ui_text(x0 + c * cw, y0 + r * chh, s, 1, fg, 0);
	}
}

/* ---- the title picture ---- */

/* the letters of the title, 5 by 7 */
static const char *title_font[7][7] = {	/* J A D E H C K, one row of each per line */
    { "....X", ".XXX.", "XXXX.", "XXXXX", "X...X", ".XXXX", "X...X" },
    { "....X", "X...X", "X...X", "X....", "X...X", "X....", "X..X." },
    { "....X", "X...X", "X...X", "X....", "X...X", "X....", "X.X.." },
    { "....X", "XXXXX", "X...X", "XXXX.", "XXXXX", "X....", "XX..." },
    { "X...X", "X...X", "X...X", "X....", "X...X", "X....", "X.X.." },
    { "X...X", "X...X", "X...X", "X....", "X...X", "X....", "X..X." },
    { ".XXX.", "X...X", "XXXX.", "XXXXX", "X...X", ".XXXX", "X...X" }
};
#define TITLE "JADEHACK"

/* The letter whose number in "JADEHCK" is n, in blocks of p pixels at x,y. */
static void
ak_title_letter(n, x, y, p, rgb)
int n, x, y, p;
unsigned rgb;
{
    int r, c;

    for (r = 0; r < 7; r++)
	for (c = 0; c < 5; c++)
	    if (title_font[r][n][c] == 'X')
		ui_fill_rect(x + c * p, y + r * p, p, p, rgb);
}

/* the picture itself: the title in big pixels over rows of heroes and
   monsters drawn from the game's own tiles; used at start-up and by About */
static void
ak_paint_splash(w, h, prompt)
int w, h, prompt;
{
    static const int order[8] = { 0, 1, 2, 3, 4, 1, 5, 6 };	/* J A D E H A C K */
    static const short monsters[] = {
	PM_NEWT, PM_RABITE, PM_SILKTAIL, PM_FLOATING_EYE, PM_COCKATRICE, PM_PURPLE_WORM,
	PM_MINOTAUR, PM_MASTER_MIND_FLAYER, PM_LICH, PM_MIRALT, PM_VLAD_THE_IMPALER,
	PM_YEENOGHU, PM_GERYON, PM_DEMOGORGON, PM_SILVER_DRAGON, PM_RED_DRAGON
    };
    char line[80];
    int p, tw, x, y, i, n, tsz = ts, textw;
    int nmon = (int) (sizeof monsters / sizeof monsters[0]);

    ui_fill_rect(0, 0, w, h, 0x0a0e1cu);
    p = (w - 60) / 47;
    if (p > 8) p = 8;
    if (p < 2) p = 2;
    tw = 47 * p;
    x = (w - tw) / 2;
    /* centre the whole picture up and down */
    {
	int total = 7 * p + 2 * chh + chh + 4 + 2 * chh;
	if (use_tiles && tsz > 0) total += 3 * tsz + tsz / 2;
	if (prompt) total += 2 * chh;
	y = (h - total) / 2;
	if (y < 8) y = 8;
    }
    for (i = 0; i < 8; i++) {
	ak_title_letter(order[i], x + 3 + i * 6 * p, y + 3 + p / 2, p, 0x5a1028u);	/* shadow */
	ak_title_letter(order[i], x + i * 6 * p, y, p, 0xffc030u);
    }
    y += 7 * p + 2 * chh;
    strcpy(line, "A SporkHack fork with NetHack 5.0 features");
    textw = (int) strlen(line) * cw;
    ui_text((w - textw) / 2, y, line, (int) strlen(line), 0xc0c8d8u, 0);
    y += chh + 4;
    sprintf(line, "Version %d.%d.%d", VERSION_MAJOR, VERSION_MINOR, PATCHLEVEL);
    textw = (int) strlen(line) * cw;
    ui_text((w - textw) / 2, y, line, (int) strlen(line), 0x8890a8u, 0);
    y += 2 * chh;

    if (use_tiles && tsz > 0) {
	/* the heroes, then the monsters; as many as fit across */
	int across = (w - 20) / tsz, shown;

	for (n = 0; roles[n].name.m; n++) continue;
	shown = n < across ? n : across;
	x = (w - shown * tsz) / 2;
	for (i = 0; i < shown; i++) {
	    int idx = glyph2tile[monnum_to_glyph(roles[i].malenum)];
	    if (idx < 0 || idx >= ntiles_loaded) idx = 0;
	    ui_tile(idx, x + i * tsz, y, tsz);
	}
	y += tsz + tsz / 2;
	shown = nmon < across ? nmon : across;
	x = (w - shown * tsz) / 2;
	for (i = 0; i < shown; i++) {
	    int idx = glyph2tile[monnum_to_glyph(monsters[i])];
	    if (idx < 0 || idx >= ntiles_loaded) idx = 0;
	    ui_tile(idx, x + i * tsz, y, tsz);
	}
	y += tsz;
	/* a floor under them, as wide as the row of heroes */
	{
	    int idx = glyph2tile[cmap_to_glyph(S_room)];
	    if (idx < 0 || idx >= ntiles_loaded) idx = 0;
	    n = across < 17 ? across : 17;
	    x = (w - n * tsz) / 2;
	    for (i = 0; i < n; i++) ui_tile(idx, x + i * tsz, y, tsz);
	}
    }
    if (prompt) {
	strcpy(line, "Press a key to begin");
	textw = (int) strlen(line) * cw;
	ui_text((w - textw) / 2, y + tsz + 2 * chh, line, (int) strlen(line), 0xffff58u, 0);
    }
}

void
core_paint_splash(int w, int h)
{
    ak_paint_splash(w, h, 0);
}

/* the question box of popup_dialog: the prompt and what has been typed, wrapped
   at spaces, in a box a third of the way down the map */
#define POP_LINES 40

static void
ak_paint_popup(void)
{
    char buf[BUFSZ + 80];
    int start[POP_LINES], len[POP_LINES];
    int maxc, nl = 0, i, n, cut, w = 0, bw, bh, bx, by, total;
    char *p;

    if (!ak_popup_on()) return;
    popup_shown = 1;
    if (pl_has_input) sprintf(buf, "%s%s_", pl_text, pl_input);
    else sprintf(buf, "%s_", pl_text);
    maxc = (Wl - 4 * MARGIN - 16) / cw;
    if (maxc > 64) maxc = 64;
    if (maxc < 16) maxc = 16;
    total = (int) strlen(buf);
    for (p = buf; *p && nl < POP_LINES; ) {
	n = (int) strlen(p);
	cut = n;
	if (n > maxc) {
	    cut = maxc;
	    while (cut > 0 && p[cut] != ' ') cut--;
	    if (cut == 0) cut = maxc;
	}
	start[nl] = (int) (p - buf);
	len[nl] = cut;
	if (cut > w) w = cut;
	nl++;
	p += cut;
	while (*p == ' ') p++;
    }
    if (w < 24) w = 24;
    if (w > maxc) w = maxc;
    bw = (w + 2) * cw;
    bh = nl * chh + 16;
    bx = (Wl - bw) / 2;
    if (bx < 0) bx = 0;
    by = map_y0 + (map_h - bh) / 3;
    if (by < map_y0) by = map_y0;
    ui_fill_rect(bx, by, bw, bh, 0x303860u);
    ui_frame_rect(bx, by, bw, bh, EDGE_RGB);
    ui_frame_rect(bx + 2, by + 2, bw - 4, bh - 4, EDGE_RGB);
    for (i = 0; i < nl; i++)
	ui_text(bx + cw, by + 8 + i * chh, buf + start[i],
		len[i] > w ? w : len[i], HEAD_RGB, 1);
    (void) total;
}

/* ---- the tombstone ---- */

/* the blank panel of the stone in the picture */
#define RIP_PX 107
#define RIP_PY 62
#define RIP_PW 98
#define RIP_PH 104
#define RIP_LINES 7		/* name, gold, four of what killed you, year */
static char rip_line[RIP_LINES][BUFSZ];
static int rip_k = 0;		/* how many times enlarged */
static int rip_w = 0;		/* the width that is shown, enlarged */

static void
ak_paint_rip(void)
{
    int x0 = (W - rip_w) / 2, y0, i, n, cx, y;
    static const char more[] = "Press a key to continue";

    ui_fill_rect(0, 0, W, H, 0x000000u);
    y0 = (H - RIP_H * rip_k - 2 * chh) / 2;
    if (y0 < 0) y0 = 0;
    ui_icon_draw(2, 0, x0, y0);
    cx = x0 + (RIP_PX + RIP_PW / 2) * rip_k;
    y = y0 + RIP_PY * rip_k + (RIP_PH * rip_k - RIP_LINES * chh) / 2;
    for (i = 0; i < RIP_LINES; i++) {
	n = (int) strlen(rip_line[i]);
	ui_text(cx - n * cw / 2, y + i * chh, rip_line[i], n, 0x101010u, 1);
    }
    n = (int) strlen(more);
    ui_text((W - n * cw) / 2, y0 + RIP_H * rip_k + chh / 2, more, n, DIM_RGB, 0);
}

/* The stone with your name on it, before the text of the end of the game.  The
   picture is enlarged until the lines fit on the stone; when there is no room
   for that it is the one made of letters, in the text. */
void
ak_outrip(win, how)
winid win;
int how;
{
    static unsigned char *pic = 0;
    char buf[BUFSZ], *p;
    int i, k, x, y, maxc, line, n;
    int key, mx, my, button, shift;

    for (k = 1; RIP_PW * k < 17 * cw || RIP_PH * k < RIP_LINES * chh; k++) continue;
    rip_k = k;
    rip_w = (RIP_W * k > W) ? W / k * k : RIP_W * k;
    if (!ui_up || RIP_H * k + 2 * chh > H || rip_w < (RIP_PX + RIP_PW + 12) * k) {
	genl_outrip(win, how);
	return;
    }
    if (pic) free((genericptr_t) pic);
    pic = (unsigned char *) malloc((size_t) rip_w * RIP_H * k * 3);
    if (!pic) {
	genl_outrip(win, how);
	return;
    }
    {
	unsigned char *o = pic;

	for (y = 0; y < RIP_H * k; y++)
	    for (x = 0; x < rip_w; x++) {
		const char *c = strchr(rip_chars, rip_pic[y / k][x / k]);
		unsigned rgb = rip_pal[c ? (int) (c - rip_chars) : 0];

		*o++ = (unsigned char) (rgb >> 16);
		*o++ = (unsigned char) (rgb >> 8);
		*o++ = (unsigned char) rgb;
	    }
    }
    if (!ui_icons_load(2, pic, 1, rip_w, RIP_H * k)) {
	genl_outrip(win, how);
	return;
    }

    maxc = RIP_PW * k / cw - 1;
    sprintf(rip_line[0], "%.*s", maxc, plname);
#ifndef GOLDOBJ
    sprintf(rip_line[1], "%ld Au", u.ugold);
#else
    sprintf(rip_line[1], "%ld Au", done_money);
#endif
    switch (killer_format) {
    case KILLED_BY_AN:
	sprintf(buf, "%s%s", killed_by_prefix[how], an(killer));
	break;
    case KILLED_BY:
	sprintf(buf, "%s%s", killed_by_prefix[how], killer);
	break;
    default:
	strcpy(buf, killer);
	break;
    }
    for (line = 2, p = buf; line < RIP_LINES - 1; line++) {
	n = (int) strlen(p);
	if (n > maxc) {
	    for (i = maxc; i > 0 && p[i] != ' '; i--) continue;
	    n = i > 0 ? i : maxc;
	}
	sprintf(rip_line[line], "%.*s", n, p);
	p += n;
	while (*p == ' ') p++;
    }
    sprintf(rip_line[RIP_LINES - 1], "%4d", getyear());

    ak_set_overlay(OV_RIP);
    ak_repaint();
    (void) ak_wait(&key, &mx, &my, &button, &shift, -1);
    ak_set_overlay(OV_NONE);
    ak_repaint();
}

/* ---- typing a # command ---- */

#define EXT_MAX 200
#define EXT_NAMEW 17		/* columns for the name of a command */
static char ex_text[40];
static int ex_sel = -1;		/* the line chosen with the arrows, or -1 */
static int ex_top = 0;		/* the first line shown */
static int ex_rows = 8;		/* lines in the box */
static int ex_all = 0;		/* list the commands before anything is typed */
static int ex_n = 0;
static short ex_match[EXT_MAX];	/* the commands that start with ex_text */

static void
ak_ext_find(void)
{
    int i, j, len = (int) strlen(ex_text);

    ex_n = 0;
    if (len || ex_all)
	for (i = 0; extcmdlist[i].ef_txt && ex_n < EXT_MAX; i++) {
	    if (strncmpi(ex_text, extcmdlist[i].ef_txt, len)) continue;
	    /* the game's table is not quite in order */
	    for (j = ex_n++; j > 0; j--) {
		if (strcmp(extcmdlist[ex_match[j - 1]].ef_txt,
			   extcmdlist[i].ef_txt) <= 0) break;
		ex_match[j] = ex_match[j - 1];
	    }
	    ex_match[j] = (short) i;
	}
    if (ex_sel >= ex_n) ex_sel = ex_n - 1;
    if (ex_sel >= 0 && ex_sel < ex_top) ex_top = ex_sel;
    if (ex_sel >= ex_top + ex_rows) ex_top = ex_sel - ex_rows + 1;
    if (ex_top > ex_n - ex_rows) ex_top = ex_n - ex_rows;
    if (ex_top < 0) ex_top = 0;
}

/* the box keeps its size while you type, so only it has to be painted; it
   stays clear of the map's scroll bars, which lie above all that is painted */
static void
ak_ext_box(void)
{
    int lx = (sv_len > 0) ? SBW : 0, availw = Wl - lx - 2 * MARGIN;
    int bottom = (sh_len > 0) ? sh_y - 1 : map_y0 + map_h;

    ov_cols = 66;
    if (ov_cols > availw / cw - 2) ov_cols = availw / cw - 2;
    ov_w = (ov_cols + 2) * cw;
    ex_rows = (bottom - map_y0 - 4 * chh) / chh;
    if (ex_rows > 16) ex_rows = 16;
    if (ex_rows < 3) ex_rows = 3;
    ov_h = (ex_rows + 4) * chh;
    ov_x = lx + MARGIN + (availw - ov_w) / 2;
    ov_y = map_y0;
}

static void
ak_paint_ext(void)
{
    char buf[BUFSZ];
    int i, n, y, tx;

    ak_ext_box();
    ui_fill_rect(ov_x, ov_y, ov_w, ov_h, PANEL_RGB);
    ui_frame_rect(ov_x, ov_y, ov_w, ov_h, EDGE_RGB);
    ui_frame_rect(ov_x + 1, ov_y + 1, ov_w - 2, ov_h - 2, EDGE_RGB);
    tx = ov_x + cw;
    y = ov_y + chh / 2;
    sprintf(buf, "# %s_", ex_text);
    ui_text(tx, y, buf, (int) strlen(buf), HEAD_RGB, 1);
    y += chh + chh / 2;
    for (i = ex_top; i < ex_n && i < ex_top + ex_rows; i++, y += chh) {
	const struct ext_func_tab *e = &extcmdlist[ex_match[i]];

	if (i == ex_sel) ui_fill_rect(ov_x + 3, y, ov_w - 6, chh, SEL_RGB);
	n = (int) strlen(e->ef_txt);
	ui_text(tx, y, e->ef_txt, n, HEAD_RGB, 0);
	if (n < EXT_NAMEW) n = EXT_NAMEW;
	else n++;
	sprintf(buf, "%.*s", ov_cols > n ? ov_cols - n : 0, e->ef_desc);
	ui_text(tx + n * cw, y, buf, (int) strlen(buf), TEXT_RGB, 0);
    }
    if (!ex_n)
	ui_text(tx, y, ex_text[0] ? "No command starts with that."
				  : "Type a command, or Tab for the list.",
		ex_text[0] ? 28 : 36, DIM_RGB, 0);
    strcpy(buf, "Tab: complete   Arrows: choose   Return: do it");
    if (ex_n > ex_rows)
	sprintf(buf + strlen(buf), "   (%d-%d of %d)", ex_top + 1,
		ex_top + ex_rows, ex_n);
    n = (int) strlen(buf);
    if (n > ov_cols) n = ov_cols;
    ui_text(tx, ov_y + ov_h - chh - chh / 2, buf, n, DIM_RGB, 0);
}

/* Tab: to the end of the line chosen, or as far as all that match agree */
static void
ak_ext_complete(void)
{
    const char *t;
    int i, len;

    if (!ex_n) {
	if (ex_text[0]) ak_nhbell();
	else ex_all = 1;
	return;
    }
    t = extcmdlist[ex_match[ex_sel >= 0 ? ex_sel : 0]].ef_txt;
    len = (int) strlen(t);
    if (ex_sel < 0)
	for (i = 1; i < ex_n; i++)
	    while (len > 0 && strncmpi(t, extcmdlist[ex_match[i]].ef_txt, len)) len--;
    if (len >= (int) sizeof ex_text) len = (int) sizeof ex_text - 1;
    if (len <= (int) strlen(ex_text)) {
	if (ex_n > 1 && ex_text[0]) ak_nhbell();
	return;
    }
    strncpy(ex_text, t, len);
    ex_text[len] = 0;
    ex_sel = -1;
}

void
core_paint(int w, int h)
{
    static int painted = 0;

    if (!painted) {
	painted = 1;
	ak_stage("first paint");
    }
    W = w; H = h;
    if (ov_kind == OV_SPLASH) {
	ak_paint_splash(w, h, 1);
	return;
    }
    if (ov_kind == OV_GRID) {
	ak_paint_grid();
	return;
    }
    if (ov_kind == OV_RIP) {
	ak_paint_rip();
	return;
    }
    ui_fill_rect(0, 0, W, H, BG_RGB);
    ak_paint_toolbar();
    ak_paint_messages();
    if (game_started) {
	ak_paint_map();
    }
    ak_paint_status();
    if (inv_w > 0) ak_paint_inv();
    if (ov_kind == OV_MENU) ak_paint_overlay();
    if (ov_kind == OV_EXT) ak_paint_ext();
    ak_paint_popup();
}

void
core_resized(int w, int h)
{
    W = w; H = h;
    ak_layout();
    if (game_started) ak_scroll_to(curs_x, curs_y);
}

static void
ak_repaint(void)
{
    if (ui_up) ui_invalidate();
}

static void
ak_flush(void)
{
    if (ui_up) ui_flush();
}

/* repaint only part of the window: the hot paths (one map cell, the message
   lines, the status lines) use these so a slow machine does not redraw every
   tile after every key */
static void
ak_repaint_rect(int x, int y, int w, int h)
{
    if (ui_up) ui_invalidate_rect(x, y, w, h);
}

/* ---- what the other windows (appkit_options.m and so on) ask of the game ---- */

#define PENDMAX 16
static char *pend_opt[PENDMAX];
static int npend = 0;
static int in_cmd_wait = 0;	/* the game is waiting for a command, so it can take option changes */
static char data_dir[1024];

int
ak_at_command()
{
    return in_cmd_wait;
}

/* the keys of s, typed in the game window */
void
ak_type_string(s)
const char *s;
{
    while (*s) ui_post_key((unsigned char) *s++);
}

int
ak_toolbar_shown()
{
    return iflags.toolbar ? 1 : 0;
}

int
ak_option_status(name)
const char *name;
{
    int on;

    return option_status(name, &on);
}

/* The running game's value of an option in the form the options list uses,
   for the options it can say; 0 if it cannot. */
int
ak_option_live(name, buf, size)
const char *name;
char *buf;
int size;
{
    int on;
    const char *v = 0;
    static const char burden[6] = { 'u', 'b', 's', 'n', 't', 'l' };
    char tmp[16];

    if (size < 2 || !option_status(name, &on)) return 0;
    if (on >= 0) {
	buf[0] = on ? '1' : '0';
	buf[1] = 0;
	return 1;
    }
    if (!strcmpi(name, "font_text")) v = ak_font_opt(iflags.wc_font_text);
    else if (!strcmpi(name, "font_map")) v = ak_font_opt(iflags.wc_font_map);
    else if (!strcmpi(name, "font_size_text")) {
	sprintf(tmp, "%d", iflags.wc_fontsiz_text);
	v = tmp;
    } else if (!strcmpi(name, "font_size_map")) {
	sprintf(tmp, "%d", iflags.wc_fontsiz_map);
	v = tmp;
    } else if (!strcmpi(name, "map_mode")) {
	v = iflags.wc_map_mode == MAP_MODE_ASCII_FIT_TO_SCREEN ? "fit_to_screen"
							       : "tiles";
    } else if (!strcmpi(name, "number_pad")) {
	tmp[0] = !iflags.num_pad ? '0' : iflags.num_pad_mode ? '2' : '1';
	tmp[1] = 0;
	v = tmp;
    } else if (!strcmpi(name, "runmode")) {
	v = iflags.runmode == RUN_TPORT ? "teleport" :
	    iflags.runmode == RUN_LEAP ? "run" :
	    iflags.runmode == RUN_STEP ? "walk" : "crawl";
    } else if (!strcmpi(name, "menustyle")) {
	v = flags.menu_style == MENU_TRADITIONAL ? "traditional" :
	    flags.menu_style == MENU_COMBINATION ? "combination" :
	    flags.menu_style == MENU_PARTIAL ? "partial" : "full";
    } else if (!strcmpi(name, "menu_headings")) {
	v = iflags.menu_headings == ATR_BOLD ? "bold" :
	    iflags.menu_headings == ATR_ULINE ? "underline" : "inverse";
    } else if (!strcmpi(name, "pickup_burden")) {
	if (flags.pickup_burden < 0 || flags.pickup_burden > 5) return 0;
	tmp[0] = burden[flags.pickup_burden];
	tmp[1] = 0;
	v = tmp;
    } else if (!strcmpi(name, "sortloot")) {
	tmp[0] = iflags.sortloot;
	tmp[1] = 0;
	v = tmp[0] == 'n' ? "none" : tmp[0] == 'l' ? "loot" :
	    tmp[0] == 'f' ? "full" : 0;
    }
    if (!v || (int) strlen(v) >= size) return 0;
    strcpy(buf, v);
    return 1;
}

/* Tiles or ASCII: tiles when there are any, unless the ascii_map or tiled_map
   option says otherwise (the last one given counts).  Returns 1 if that is a
   change, and the layout has to be done again. */
static int
ak_map_mode()
{
    int old = use_tiles;

    use_tiles = (tiles_loaded && iflags.wc_map_choice != 1) ? 1 : 0;
    iflags.wc_tiled_map = use_tiles ? TRUE : FALSE;
    iflags.wc_ascii_map = use_tiles ? FALSE : TRUE;
    return use_tiles != old;
}

/* what the options say about the map and the fonts; 1 if that changed */
static int
ak_prefs_sync()
{
    int changed = ak_map_mode();

    if (ak_scale_sync()) changed = 1;
    if (ak_fonts_sync(W, H)) changed = 1;
    return changed;
}

static void
ak_options_flush()
{
    int i;
    char buf[BUFSZ];

    if (npend == 0) return;
    for (i = 0; i < npend; i++) {
	strncpy(buf, pend_opt[i], BUFSZ - 1);
	buf[BUFSZ - 1] = 0;
	free((genericptr_t) pend_opt[i]);
	pend_opt[i] = 0;
	parseoptions(buf, FALSE, FALSE);
    }
    npend = 0;
    if (ak_prefs_sync()) ak_relayout();
    docrt();
    flush_screen(1);	/* docrt() only fills the game's own copy of the map */
    ak_repaint();
}

/* "name", "!name" or "name:value", for the running game: at once when it is
   waiting for a command, else as soon as it is. */
void
ak_option_apply(opt)
const char *opt;
{
    if (npend < PENDMAX) pend_opt[npend++] = ak_dup(opt);
    if (in_cmd_wait) ak_options_flush();
}

/* the options file the game reads: the one JADEHACKOPTIONS names, else
   ~/.jadehackrc, else the ~/.nethackrc it falls back on, else a new
   ~/.jadehackrc */
const char *
ak_options_file()
{
    static char path[1024];
    const char *e = getenv("JADEHACKOPTIONS"), *home = getenv("HOME");
    FILE *f;

    if (e && *e == '/') {
	strncpy(path, e, sizeof path - 1);
	path[sizeof path - 1] = 0;
	return path;
    }
    if (!home) home = ".";
    sprintf(path, "%.900s/.jadehackrc", home);
    if ((f = fopen(path, "r")) != 0) {
	fclose(f);
	return path;
    }
    sprintf(path, "%.900s/.nethackrc", home);
    if ((f = fopen(path, "r")) != 0) {
	fclose(f);
	return path;
    }
    sprintf(path, "%.900s/.jadehackrc", home);
    return path;
}

const char *
ak_data_dir()
{
    return data_dir;
}

/* the name of the player, for the scores window */
const char *
ak_player_name()
{
    return plname;
}

/* a plain file as a string the caller frees; 0 if it cannot be read */
char *
ak_read_file(path)
const char *path;
{
    FILE *fp = fopen(path, "r");
    char *buf = 0, chunk[4096];
    long len = 0, cap = 0;
    size_t n;

    if (!fp) return 0;
    while ((n = fread(chunk, 1, sizeof chunk, fp)) > 0) {
	if (len + (long) n + 1 > cap) {
	    char *nb;
	    cap = (cap ? cap * 2 : 16384);
	    while (cap < len + (long) n + 1) cap *= 2;
	    nb = (char *) alloc((unsigned) cap);
	    if (buf) { memcpy(nb, buf, (size_t) len); free((genericptr_t) buf); }
	    buf = nb;
	}
	memcpy(buf + len, chunk, n);
	len += (long) n;
    }
    fclose(fp);
    if (!buf) buf = (char *) alloc(1);
    buf[len] = 0;
    return buf;
}

/* the end-of-game dumps in dumplog/, newest first: file names (without the
   directory) and the times in them; empty files are left out */
int
ak_dumplogs(names, times, max)
char names[][64];
long *times;
int max;
{
    /* the directory is listed by ls: OPENSTEP's headers have no usable DIR */
    FILE *ls = popen("ls -1 dumplog 2>/dev/null", "r");
    char nm[256];
    int n = 0, i, j;

    if (!ls) return 0;
    while (n < max && fgets(nm, sizeof nm, ls) != 0) {
	const char *dot1, *dot2;
	struct stat sb;
	char path[300];
	size_t len = strlen(nm);

	while (len > 0 && (nm[len - 1] == '\n' || nm[len - 1] == '\r')) nm[--len] = 0;
	if (len < 7 || len >= 64 || strcmp(nm + len - 4, ".txt")) continue;
	sprintf(path, "dumplog/%s", nm);
	if (stat(path, &sb) != 0 || sb.st_size == 0) continue;
	dot2 = nm + len - 4;			/* the ".txt" */
	dot1 = dot2;
	while (dot1 > nm && dot1[-1] != '.') dot1--;
	strcpy(names[n], nm);
	times[n] = atol(dot1);
	n++;
    }
    (void) pclose(ls);
    for (i = 1; i < n; i++) {		/* insertion sort, newest first */
	char tmp[64];
	long t = times[i];
	strcpy(tmp, names[i]);
	for (j = i - 1; j >= 0 && times[j] < t; j--) {
	    strcpy(names[j + 1], names[j]);
	    times[j + 1] = times[j];
	}
	strcpy(names[j + 1], tmp);
	times[j + 1] = t;
    }
    return n;
}

/* a time as "2026-11-15 14:20" */
void
ak_format_time(t, buf, size)
long t;
char *buf;
int size;
{
    time_t tt = (time_t) t;
    struct tm *tm = localtime(&tt);

    if (!tm || size < 20) { if (size > 0) buf[0] = 0; return; }
    sprintf(buf, "%04d-%02d-%02d %02d:%02d", tm->tm_year + 1900, tm->tm_mon + 1,
	    tm->tm_mday, tm->tm_hour, tm->tm_min);
}

/* The whole of a data file (read through dlb, so it can be inside nhdat), as
   a string the caller frees; 0 if the game has no such file. */
char *
ak_read_data(name)
const char *name;
{
    dlb *fp = dlb_fopen(name, RDBMODE);
    char *buf = 0, chunk[4096];
    long len = 0, cap = 0;
    int n;

    if (!fp) return 0;
    while ((n = dlb_fread(chunk, 1, (int) sizeof chunk, fp)) > 0) {
	if (len + n + 1 > cap) {
	    char *nb;
	    cap = (cap ? cap * 2 : 16384);
	    while (cap < len + n + 1) cap *= 2;
	    nb = (char *) alloc((unsigned) cap);
	    if (buf) { memcpy(nb, buf, (size_t) len); free((genericptr_t) buf); }
	    buf = nb;
	}
	memcpy(buf + len, chunk, (size_t) n);
	len += n;
    }
    (void) dlb_fclose(fp);
    if (!buf) buf = (char *) alloc(1);
    buf[len] = 0;
    return buf;
}

/* ---- the permanent inventory ---- */

static void
ak_inv_clear(void)
{
    int i;

    for (i = 0; i < ninv; i++) free((genericptr_t) invl[i].text);
    ninv = 0;
}

static void
ak_inv_add(char accel, int attr, const char *str, int glyph)
{
    if (ninv >= INVMAX) return;
    invl[ninv].accel = accel;
    invl[ninv].attr = attr;
    invl[ninv].glyph = accel ? glyph : NO_GLYPH;
    invl[ninv].text = ak_dup(str);
    if (accel) ak_menucolor(str, &invl[ninv].mcolor, &invl[ninv].mattr);
    else invl[ninv].mcolor = -1;	/* the class headings are not coloured */
    ninv++;
}

/* The game builds the inventory through the ordinary menu calls; while
   inv_cap is set those calls land in invl[] instead of in a window. */
static void
ak_inv_capture(void)
{
    ak_stage1(&ak_seen[5], "first inventory capture");
    ak_inv_clear();
    inv_cap = 1;
    (void) display_inventory((char *) 0, FALSE);
    inv_cap = 0;
    inv_dirty = 0;
    if (inv_w > 0) ak_repaint_rect(Wl, 0, inv_w, H);
}

/* Called before waiting for input: apply the perm_invent default and any
   toggle, and bring the pane up to date (many inventory changes in one turn
   cost one capture). */
static void
ak_inv_sync(void)
{
    int want;

    if (!ui_up || !game_started || ov_kind != OV_NONE || pl_active || inv_cap)
	return;
    ak_stage1(&ak_seen[10], "first inventory sync");
    if (!inv_decided) {
	inv_decided = 1;
	/* a new game shows the pane unless the options file said otherwise */
#ifndef __m68k__	/* the pane costs a 68k too much to draw: ask for it */
	if (!iflags.perm_inv_set && moves <= 1) flags.perm_invent = TRUE;
#endif
	inv_dirty = 1;
    }
    if ((iflags.toolbar ? 1 : 0) != (tb_on ? 1 : 0)
	|| ((iflags.statusicons && ak_stat_ready()) ? 1 : 0) != st_on) {
	/* the toolbar option was changed: the map moves up or down */
	ak_layout();
	ak_scroll_to(curs_x, curs_y);
	ak_repaint();
    }
    want = flags.perm_invent ? 1 : 0;
    if (want != inv_on) {
	inv_on = want;
	ak_layout();
	ak_scroll_to(curs_x, curs_y);
	ak_repaint();
	inv_dirty = 1;
    }
    if (inv_on && inv_dirty) ak_inv_capture();
}

/* the message lines (and the prompt that is drawn on the last of them) */
static void
ak_repaint_msgs(void)
{
    ak_repaint_rect(0, msg_y0 - 2, Wl, msg_h + 4);
    ak_msgbar_sync();	/* a prompt takes a line of the window */
    if (popup_shown || ak_popup_on()) {
	/* the box is over the map: draw it, or take it away */
	popup_shown = 0;
	ak_repaint_rect(0, map_y0, Wl, map_h);
    }
}

static void
ak_repaint_cell(int x, int y)
{
    if (x < vx || x >= vx + map_cols || y < vy || y >= vy + map_rows) return;
    ak_repaint_rect(map_x0 + (x - vx) * cell_w, map_y0 + (y - vy) * cell_h,
		    cell_w, cell_h);
}

/* ------------------------------------------------------------------ */
/* events */

static void
ak_quit_now(void)
{
    if (game_started && program_state.something_worth_saving) {
	/* the same path as a hangup: save the game and leave */
	raise(SIGHUP);
    }
    if (ui_up) ui_shutdown();
    ui_up = 0;
    exit(EXIT_SUCCESS);
}

/* handle events that are not keys; returns 1 if the event was consumed */
static int
ak_handle_other(struct ui_event *ev)
{
    switch (ev->type) {
    case UIEV_RESIZE:
    case UIEV_REDRAW:
	ak_relayout();
	return 1;
    case UIEV_QUIT:
	ak_quit_now();
	return 1;
    case UIEV_WHEEL:
	/* over the message window: back through the messages */
	if (ov_kind == OV_NONE && ev->x < Wl
	    && ev->y >= msg_y0 - 2 && ev->y < msg_y0 + msg_h + 2)
	    ak_msg_scroll(ev->key * 3);
	return 1;
    case UIEV_SCALE:
	iflags.wc_map_mode = (ev->key < 0) ? MAP_MODE_ASCII_FIT_TO_SCREEN
					   : MAP_MODE_TILES;
	(void) ak_prefs_sync();
	if (ev->key >= 0) tile_scale = ev->key;
	ak_choose_scale();
	ak_relayout();
	return 1;
    case UIEV_FONT:
	{
	    int old = fn_text;

	    iflags.wc_fontsiz_text = ev->key ? fn_text + ev->key : 0;
	    (void) ak_prefs_sync();
	    if (ev->key && fn_text == old) ak_nhbell();
	    ak_relayout();
	}
	return 1;
    }
    return 0;
}

static int ak_drop_repeat(struct ui_event *);

/* Wait for a key or a click.  Returns 1 for a key (in *key), 2 for a
   click on the map (map cell in *mx,*my and *button), 3 for a click that
   is not on the map (x,y in points). */
static int
ak_wait(int *key, int *mx, int *my, int *button, int *shift, int timeout)
{
    struct ui_event ev;

    *shift = 0;
#ifdef AK_TESTKEYS
    /* developer aid: AK_TESTPANEL=options opens that window once the game runs */
    {
	static int opened = 0;
	const char *tp = getenv("AK_TESTPANEL");

	if (tp && !opened && game_started && moves >= 1) {
	    opened = 1;
	    if (!strcmp(tp, "options")) panel_options();
	    if (!strcmp(tp, "help")) panel_help();
	    if (!strcmp(tp, "controls")) panel_controls();
	    if (!strcmp(tp, "about")) panel_about();
	    if (!strcmp(tp, "scores")) panel_scores();
	    if (!strcmp(tp, "endings")) panel_endings();
	    if (!strcmp(tp, "controlspress")) panel_controls_press(7);
	    if (!strcmp(tp, "optionsave")) panel_options_selftest();
	}
	if (getenv("AK_TESTSCROLL") && game_started && moves >= 1) {
	    static int scrolled = 0;
	    int sdx = 0, sdy = 0;

	    if (!scrolled) {
		scrolled = 1;
		sscanf(getenv("AK_TESTSCROLL"), "%d,%d", &sdx, &sdy);
		ak_sb_scroll(sdx, sdy);
	    }
	}
	if (getenv("AK_TESTSBCB") && game_started && moves >= 1) {
	    static int sbdone = 0;
	    int b = 0, pt = 0, val = 0;

	    if (!sbdone) {
		sbdone = 1;
		sscanf(getenv("AK_TESTSBCB"), "%d,%d,%d", &b, &pt, &val);
		ak_scroll_cb(b, pt, val);
	    }
	}
	if (getenv("AK_TESTOPT") && game_started && moves >= 1) {
	    static int applied = 0;
	    if (!applied) { applied = 1; ak_option_apply(getenv("AK_TESTOPT")); }
	}
    }
#endif
    ak_inv_sync();
    if (keyq_n > 0) {
	int i;

	if (sparkle_pending()) sparkle_finish();
	*key = keyq[0];
	for (i = 1; i < keyq_n; i++) keyq[i - 1] = keyq[i];
	keyq_n--;
	return 1;
    }
    for (;;) {
	int sparks;

	ak_inv_sync();
	/* a sparkle plays while we wait (a frame every 50 ms), so the message
	   that goes with it is already up; a key or a click ends it */
	sparks = sparkle_pending() ? sparkle_tick() : 0;
	ak_flush();
	if (!ui_next_event(&ev, (sparks && (timeout < 0 || timeout > 50))
				? 50 : timeout)) {
	    if (sparks && timeout < 0) continue;
	    if (sparks && timeout > 50) { timeout -= 50; continue; }
	    return 0;
	}
	if ((ev.type == UIEV_KEY || ev.type == UIEV_CLICK) && sparkle_pending())
	    sparkle_finish();
	if (ev.type == UIEV_KEY && in_cmd_wait && !pl_active && ak_drop_repeat(&ev))
	    continue;
	if (ev.type == UIEV_KEY) {
	    *key = ev.key;
	    if (ev.meta && ev.key > 0 && ev.key < 0x7f) *key = ev.key | 0x80;
	    *shift = ev.shift;
	    return 1;
	}
	if (ev.type == UIEV_CLICK) {
	    *button = ev.button;
	    if (ov_kind == OV_NONE && ev.button != 2
		&& ak_tb_hit(ev.x, ev.y) >= 0) {
		/* a toolbar button: it types its command, but only when the
		   game is waiting for one (not in a prompt or at --More--) */
		if (in_cmd_wait && !pl_active)
		    ak_type_string(tb_buttons[ak_tb_hit(ev.x, ev.y)].keys);
		continue;
	    }
	    if (ov_kind == OV_NONE
		&& ev.x >= map_x0 && ev.x < map_x0 + map_cols * cell_w
		&& ev.y >= map_y0 && ev.y < map_y0 + map_rows * cell_h) {
		*mx = vx + (ev.x - map_x0) / cell_w;
		*my = vy + (ev.y - map_y0) / cell_h;
		return 2;
	    }
	    *mx = ev.x;
	    *my = ev.y;
	    return 3;
	}
	(void) ak_handle_other(&ev);
    }
}

/* Is this key a movement key, one the keyboard_repeat option governs? */
static int
ak_is_move_key(key)
int key;
{
    if (key >= UIK_UP && key <= UIK_CENTER) return key != UIK_DELETE && key != UIK_INSERT;
    if (key <= 0 || key > 0x7f) return 0;
    if (iflags.num_pad) return key >= '1' && key <= '9';
    return strchr("hjklyubnHJKLYUBN", key) != 0;
}

/* A held movement key's auto-repeats are dropped unless keyboard_repeat is on. */
static int
ak_drop_repeat(ev)
struct ui_event *ev;
{
    return ev->repeat && !ev->ctrl && !ev->meta && !iflags.keyboard_repeat
	&& ak_is_move_key(ev->key);
}

/* Translate a special key to what the game expects for movement. */
static int
ak_move_key(int key, int shift)
{
    static const char vi[8] = { 'k', 'j', 'h', 'l', 'y', 'b', 'u', 'n' };
    static const char nu[8] = { '8', '2', '4', '6', '7', '1', '9', '3' };
    int i;

    switch (key) {
    case UIK_UP: i = 0; break;
    case UIK_DOWN: i = 1; break;
    case UIK_LEFT: i = 2; break;
    case UIK_RIGHT: i = 3; break;
    case UIK_HOME: i = 4; break;
    case UIK_END: i = 5; break;
    case UIK_PGUP: i = 6; break;
    case UIK_PGDN: i = 7; break;
    case UIK_DELETE: return '\177';
    case UIK_INSERT: return 'i';
    case UIK_CENTER: return iflags.num_pad ? '5' : 'g';
    default: return key;
    }
    if (iflags.num_pad) return nu[i];
    return shift ? (vi[i] - 'a' + 'A') : vi[i];
}

/* A message the options file marks MSGTYPE=alert: wait for Tab and nothing
   else, so that neither the keys typed ahead nor a click can dismiss it, and
   do so even when Esc has been used to skip the turn's other --More--s. */
static void
ak_alert(void)
{
    int key, mx, my, button, shift;
    int saved_pl = pl_active;

    pl_active = 0;
    msg_back = 0;
    alert_on = 1;
    ak_msgbar_sync();
    ak_repaint_msgs();
    for (;;)
	if (ak_wait(&key, &mx, &my, &button, &shift, -1) == 1 && key == '\t')
	    break;
    alert_on = 0;
    pl_active = saved_pl;
    unseen = 0;
    ak_repaint_msgs();
}

/* the --More-- prompt */
static void
ak_more(void)
{
    int key, mx, my, button, shift;
    int saved_pl = pl_active;

    if (suppress_more) { unseen = 0; return; }
    if (nmsgs > 0) {
	char *m = msghist[nmsgs - 1];
	char *t = (char *) alloc((unsigned) strlen(m) + 12);
	sprintf(t, "%s --More--", m);
	free((genericptr_t) m);
	msghist[nmsgs - 1] = t;
    }
    ak_repaint_msgs();
    for (;;) {
	int r = ak_wait(&key, &mx, &my, &button, &shift, -1);
	if (r == 1) {
	    if (key == ' ' || key == '\n' || key == '\r') break;
	    if (key == '\033') { suppress_more = 1; break; }
	} else if (r == 2 || r == 3) break;
    }
    if (nmsgs > 0) {	/* take --More-- off again */
	char *m = msghist[nmsgs - 1];
	char *p = strstr(m, " --More--");
	if (p) *p = 0;
    }
    pl_active = saved_pl;
    unseen = 0;
    ak_repaint_msgs();
}

/* ------------------------------------------------------------------ */
/* window procedures */

static void ak_splash(void);

/* JADEHACK_AKTRACE set: say how far start-up got, to find where a crash is */
static void
ak_stage(what)
const char *what;
{
    if (getenv("JADEHACK_AKTRACE")) {
	fprintf(stderr, "appkit: %s\n", what);
	fflush(stderr);
    }
}

/* the same, but only the first time (flag is a static of the caller's) */
static void
ak_stage1(flag, what)
int *flag;
const char *what;
{
    if (*flag) return;
    *flag = 1;
    ak_stage(what);
}

void
ak_init_nhwindows(argcp, argv)
int *argcp;
char **argv;
{
    int dw, dh, sw, sh;

#if defined(STATUS_COLORS) && defined(TEXTCOLOR)
    status_color_hook = ak_status_color;
#endif
    /* botl.c drops status pieces that start past the terminal width (CO),
       which is 0 here as there is no terminal; the status line has room
       for a line as long as BUFSZ */
    ak_stage("ak_init_nhwindows: start");
    sparkle_async_on();	/* play sparkles while waiting for a key */
    CO = BUFSZ - 1;
    LI = 24;
    /* take the AppKit options out of the way */
    iflags.window_inited = 0;
    memset((genericptr_t) wins, 0, sizeof wins);
    {
	int mx, my;
	for (my = 0; my < ROWNO; my++)
	    for (mx = 0; mx < COLNO; mx++) {
		mapg[my][mx] = cmap_to_glyph(S_stone);
		mapsp[my][mx] = 0;
	    }
    }

    ak_stage("ak_init_nhwindows: screen size");
    ui_screen_size(&sw, &sh);
    ak_stage("ak_init_nhwindows: text metrics");
    (void) ak_fonts_sync(sw - 40, sh - 100);

    ak_stage("ak_init_nhwindows: loading tiles");
    tiles_loaded = ak_load_tiles();
    ak_stage("ak_init_nhwindows: tiles loaded");
    (void) ak_map_mode();
    (void) ak_scale_sync();
    ak_choose_scale();

    /* default window: the whole map plus the text around it */
    dw = (use_tiles ? ts : mcw) * (COLNO - 1) + 2 * MARGIN
	 + 44 * cw + 2 * MARGIN;		/* and the inventory pane */
    dh = (use_tiles ? ts : mchh) * ROWNO + (MSGMIN + 4) * chh
	 + (iflags.statusicons ? 6 * (chh + 4 > SI_PX + 2 ? chh + 4 : SI_PX + 2)
			       : 3 * chh)
	 + 4 * MARGIN + ak_tb_space(dw);
#if defined(__NeXT__) || defined(NeXT) || defined(OPENSTEP)
    /* the Workspace's dock runs down the right-hand edge of the screen, and
       the window starts a little way in from the left */
    if (dw > sw - 150) dw = sw - 150;
#else
    if (dw > sw - 40) dw = sw - 40;
#endif
    if (dh > sh - 100) dh = sh - 100;
    if (dw < 640) dw = 640;
    if (dh < 480) dh = 480;
    if (dw < GRID_COLS * cw) dw = GRID_COLS * cw;
    if (dh < GRID_ROWS * chh) dh = GRID_ROWS * chh;
    ak_stage("ak_init_nhwindows: opening the window");
    ui_scroller_callback(ak_scroll_cb);
    if (!ui_init(argcp, argv, &dw, &dh)) {
	fprintf(stderr, "appkit: cannot open a window\n");
	exit(EXIT_FAILURE);
    }
    ui_up = 1;
    ak_stage("ak_init_nhwindows: window open");
    sbw = ui_scroller_width();
    W = dw; H = dh;
#if (defined(__NeXT__) || defined(NeXT) || defined(AK_OSTEP_WRAPPER)) && !defined(__APPLE__)
    {	/* NeXT's libc has getwd, not getcwd */
	extern char *getwd();
	if (!getwd(data_dir)) data_dir[0] = 0;
    }
#else
    if (!getcwd(data_dir, sizeof data_dir)) data_dir[0] = 0;
#endif
    /* where the end-of-game dumps go (the game's umask would leave it unusable) */
    (void) mkdir("dumplog", 0755);
    (void) chmod("dumplog", 0755);
    if (getenv("JADEHACK_AKTRACE"))
	fprintf(stderr, "appkit: screen %dx%d window %dx%d tile %dx%d shown at %d cell %dx%d text %dx%d\n",
		sw, sh, dw, dh, tile_w, tile_h, ts, cell_w, cell_h, cw, chh);
    if (tiles_loaded)
	(void) ui_load_tiles(tilergb, ntiles_loaded, tile_w, tile_h);
    ak_bake_icons();
    ak_stage("ak_init_nhwindows: icons made");
    ui_set_title("JadeHack");
    ak_stage("ak_init_nhwindows: first layout");
    ak_layout();
    ak_stage("ak_init_nhwindows: laid out");

    /* window 0: the grid used before the game starts */
    wins[AK_GRID].type = AK_GRIDT;
    wins[AK_GRID].gch = (unsigned char *) alloc(GRID_COLS * GRID_ROWS);
    wins[AK_GRID].gcol = (unsigned char *) alloc(GRID_COLS * GRID_ROWS);
    wins[AK_GRID].gattr = (unsigned char *) alloc(GRID_COLS * GRID_ROWS);
    memset((genericptr_t) wins[AK_GRID].gch, ' ', GRID_COLS * GRID_ROWS);
    memset((genericptr_t) wins[AK_GRID].gcol, CLR_GRAY, GRID_COLS * GRID_ROWS);
    memset((genericptr_t) wins[AK_GRID].gattr, 0, GRID_COLS * GRID_ROWS);

#ifdef AK_TESTKEYS
    /* developer aid: AK_TESTKEYS="abc" queues those keys at start-up */
    {
	const char *tk = getenv("AK_TESTKEYS");
	while (tk && *tk && keyq_n < KEYQ) keyq[keyq_n++] = (unsigned char) *tk++;
    }
#endif
    set_wc_option_mod_status(WC_TILED_MAP | WC_ASCII_MAP | WC_HILITE_PET
			     | WC_TILE_WIDTH | WC_SPLASH_SCREEN | WC_POPUP_DIALOG
			     | WC_MAP_MODE | WC_FONT_TEXT | WC_FONT_MAP
			     | WC_FONTSIZ_TEXT | WC_FONTSIZ_MAP,
			     SET_IN_GAME);
    iflags.window_inited = 1;
    ak_splash();
}

/* The title picture at start-up (splash_screen option): until a key, a click
   or a few seconds pass.  Not shown when keys are already waiting (tests). */
static void
ak_splash()
{
    int key, mx, my, button, shift, r;

    if (!iflags.wc_splash_screen || keyq_n > 0 || getenv("JADEHACK_NOSPLASH")) return;
    ak_set_overlay(OV_SPLASH);
    ak_repaint();
    r = ak_wait(&key, &mx, &my, &button, &shift, 6000);
    ak_set_overlay(OV_NONE);
    ak_repaint();
    ak_flush();
}

/* ---- the character grid (player selection, name, raw messages) ---- */

static void
ak_grid_clear(void)
{
    struct awin *w = &wins[AK_GRID];
    memset((genericptr_t) w->gch, ' ', GRID_COLS * GRID_ROWS);
    memset((genericptr_t) w->gcol, CLR_GRAY, GRID_COLS * GRID_ROWS);
    memset((genericptr_t) w->gattr, 0, GRID_COLS * GRID_ROWS);
    w->curx = w->cury = 0;
    ak_repaint();
}

static void
ak_grid_puts(const char *s, int attr)
{
    struct awin *w = &wins[AK_GRID];
    int x = w->curx;

    if (w->cury >= GRID_ROWS) w->cury = GRID_ROWS - 1;
    while (*s && x < GRID_COLS) {
	w->gch[w->cury * GRID_COLS + x] = (unsigned char) *s;
	w->gcol[w->cury * GRID_COLS + x] = (unsigned char) grid_color;
	w->gattr[w->cury * GRID_COLS + x] = (unsigned char) attr;
	x++; s++;
    }
    w->curx = 0;
    if (w->cury < GRID_ROWS - 1) w->cury++;
    ak_repaint();	/* the grid has no rectangle of its own to invalidate */
}

static void
ak_toggle_color(int c, int on)
{
    grid_color = on ? c : CLR_GRAY;
}

void
ak_player_selection()
{
    int r;

    ak_stage1(&ak_seen[6], "player selection");
    ak_grid_clear();
    ak_set_overlay(OV_GRID);
    r = player_selection_menu(AK_GRID, ak_toggle_color);
    ak_set_overlay(OV_NONE);
    ak_repaint();
    if (r < 0) {
	clearlocks();	/* as tty does: the lock file would otherwise stay and
			   the next start would claim a game is in progress */
	ak_exit_nhwindows((char *) 0);
	terminate(EXIT_SUCCESS);
    }
}

/* Offer the saved games of this user when there are any but the one that
   would be taken up anyway (that of plname): a menu of them and of a new game.
   Returns 1, with the name in plname, if one was chosen.  Called by main()
   when no name was given with -u. */
#define SAVED_MAX 30
int
ak_saved_games()
{
    /* listed by ls, as the dumps are (see ak_dumplogs) */
    static char names[SAVED_MAX][PL_NSIZ];
    long times[SAVED_MAX];
    FILE *ls;
    char nm[256], uid[24], own[PL_NSIZ], path[300], line[BUFSZ], when[24], *p;
    int n = 0, others = 0, i, len, ulen, chosen = 0;
    struct stat sb;
    winid win;
    anything any;
    menu_item *sel = (menu_item *) 0;

    /* plname as it is in the name of a file, without a role after it */
    strncpy(own, plname, sizeof own - 1);
    own[sizeof own - 1] = 0;
    regularize(own);
    sprintf(uid, "%d", (int) getuid());
    ulen = (int) strlen(uid);
    if ((ls = popen("ls -1 save 2>/dev/null", "r")) == 0) return 0;
    while (n < SAVED_MAX && fgets(nm, sizeof nm, ls) != 0) {
	len = (int) strlen(nm);
	while (len > 0 && (nm[len - 1] == '\n' || nm[len - 1] == '\r')) nm[--len] = 0;
	sprintf(path, "save/%s", nm);
	if ((p = strchr(nm, '.')) != 0) {
	    if (strcmp(p, ".gz") && strcmp(p, ".Z")) continue;
	    *p = 0;
	}
	/* (a digit after the number: that of another user) */
	if (strncmp(nm, uid, ulen) || !nm[ulen]
	    || (nm[ulen] >= '0' && nm[ulen] <= '9')) continue;
	if (!strcmp(nm + ulen, "wizard") || strlen(nm + ulen) >= PL_NSIZ) continue;
	if (stat(path, &sb) != 0 || sb.st_size == 0) continue;
	strcpy(names[n], nm + ulen);
	times[n] = (long) sb.st_mtime;
	len = (int) strlen(names[n]);
	if (strcmp(names[n], own)
	    && (strncmp(names[n], own, len) || own[len] != '-')) others++;
	n++;
    }
    (void) pclose(ls);
    if (!others) return 0;

    win = ak_create_nhwindow(NHW_MENU);
    ak_start_menu(win);
    for (i = 0; i < n; i++) {
	any.a_void = 0;
	any.a_int = i + 1;
	ak_format_time(times[i], when, (int) sizeof when);
	sprintf(line, "%-20s saved %s", names[i], when);
	ak_add_menu(win, NO_GLYPH, &any, 0, 0, ATR_NONE, line, FALSE);
    }
    any.a_void = 0;
    ak_add_menu(win, NO_GLYPH, &any, 0, 0, ATR_NONE, "", FALSE);
    any.a_int = SAVED_MAX + 1;
    if (own[0] && (p = strrchr(own, '-')) != 0 && p > own) *p = 0;
    for (i = 0; i < n && strcmp(names[i], own); i++) continue;
    if (own[0] && i == n) {
	sprintf(line, "A new game, as %s", own);
	ak_add_menu(win, NO_GLYPH, &any, 'N', 0, ATR_NONE, line, FALSE);
    } else {
	/* that name has a saved game: a new one needs another name */
	ak_add_menu(win, NO_GLYPH, &any, 'N', 0, ATR_NONE,
		    "A new game, under another name", FALSE);
    }
    ak_end_menu(win, "Go on with a saved game?");
    if (ak_select_menu(win, PICK_ONE, &sel) > 0) {
	int k = sel[0].item.a_int;

	if (k <= SAVED_MAX) {
	    strcpy(plname, names[k - 1]);
	    chosen = 1;
	} else if (i < n || !own[0])
	    plname[0] = 0;		/* main() asks for it */
	free((genericptr_t) sel);
    }
    ak_destroy_nhwindow(win);
    return chosen;
}

void
ak_askname()
{
    int tries = 0;
    int key, mx, my, button, shift;
    int n;
    char *pp;

    ak_stage1(&ak_seen[7], "ask name");
    do {
	if (++tries > 20) {
	    ak_exit_nhwindows("Giving up after 20 tries.");
	    terminate(EXIT_FAILURE);
	}
	n = 0;
	plname[0] = 0;
	pl_active = 1;
	pl_has_input = 1;
	strcpy(pl_text, "Who are you? ");
	pl_input[0] = 0;
	ak_repaint();
	for (;;) {
	    int r = ak_wait(&key, &mx, &my, &button, &shift, -1);
	    if (r != 1) continue;
	    key = ak_move_key(key, shift);
	    if (key == '\n' || key == '\r') break;
	    if (key == '\033') { n = 0; pl_input[0] = 0; break; }
	    if (key == '\b' || key == '\177') {
		if (n) pl_input[--n] = 0;
	    } else if (key >= 32 && key < 127) {
		if (key != '-' && key != '@'
		    && (key < 'A' || (key > 'Z' && key < 'a') || key > 'z'))
		    key = '_';
		if (n < (int) sizeof plname - 1) {
		    pl_input[n++] = (char) key;
		    pl_input[n] = 0;
		}
	    }
	    ak_repaint();
	}
	pp = pl_input;
	strncpy(plname, pp, sizeof plname - 1);
	plname[sizeof plname - 1] = 0;
    } while (plname[0] == 0);
    pl_active = 0;
    pl_has_input = 0;
    ak_repaint();
}

void
ak_get_nh_event()
{
    struct ui_event ev;

    while (ui_up && ui_next_event(&ev, 0)) {
	if (ev.type == UIEV_KEY) {
	    if (ak_drop_repeat(&ev)) continue;
	    if (keyq_n < KEYQ) {
		keyq[keyq_n++] = (ev.meta && ev.key > 0 && ev.key < 0x7f)
				 ? (ev.key | 0x80) : ev.key;
	    }
	} else
	    (void) ak_handle_other(&ev);
    }
}

void
ak_exit_nhwindows(str)
const char *str;
{
    int i, key, mx, my, button, shift;

#if defined(STATUS_COLORS) && defined(TEXTCOLOR)
    status_color_hook = 0;
#endif
    if (!ui_up) {
	if (str) fprintf(stderr, "%s\n", str);
	return;
    }
    if (str && *str) ak_raw_print(str);
    if (nraw > 0 || (game_started && program_state.gameover)) {
	if (nraw == 0) {
	    ak_raw_print("Game over.");
	}
	ak_mark_seen();
	ak_grid_puts("", 0);
	ak_grid_puts("Press any key to close the window.", 0);
	ak_set_overlay(OV_GRID);
	ak_repaint();
	(void) ak_wait(&key, &mx, &my, &button, &shift, -1);
    } else if (game_started) {
	/* a normal save-and-quit: nothing more to show */
    }
    for (i = 0; i < AK_MAXWIN; i++)
	if (wins[i].type && i != AK_GRID) wins[i].type = 0;
    ui_shutdown();
    ui_up = 0;
    iflags.window_inited = 0;
}

void
ak_suspend_nhwindows(str)
const char *str;
{
    if (str) ak_raw_print(str);
}

void
ak_resume_nhwindows()
{
    ak_repaint();
}

winid
ak_create_nhwindow(type)
int type;
{
    int i;

    for (i = 1; i < AK_MAXWIN; i++)
	if (!wins[i].type) break;
    if (i == AK_MAXWIN) { panic("No window slots!"); return WIN_ERR; }
    memset((genericptr_t) &wins[i], 0, sizeof wins[i]);
    wins[i].type = type;
    if (type == NHW_MAP) {
	int x, y;
	game_started = 1;
	ak_stage("map window made");
	ak_layout();		/* the map's scroll bars may now be shown */
	ak_stage("map window laid out");
	for (y = 0; y < ROWNO; y++)
	    for (x = 0; x < COLNO; x++) {
		mapg[y][x] = cmap_to_glyph(S_stone);
		mapsp[y][x] = 0;
	    }
    }
    return i;
}

static void
ak_free_items(struct awin *w)
{
    int i;
    for (i = 0; i < w->nitems; i++)
	if (w->items[i].text) free((genericptr_t) w->items[i].text);
    if (w->items) free((genericptr_t) w->items);
    w->items = 0;
    w->nitems = w->maxitems = 0;
    if (w->prompt) free((genericptr_t) w->prompt);
    w->prompt = 0;
}

void
ak_clear_nhwindow(win)
winid win;
{
    int x, y;

    if (win < 0 || win >= AK_MAXWIN || !wins[win].type) return;
    switch (wins[win].type) {
    case NHW_MESSAGE:
	ak_mark_seen();
	break;
    case NHW_MAP:
	for (y = 0; y < ROWNO; y++)
	    for (x = 0; x < COLNO; x++) {
		mapg[y][x] = cmap_to_glyph(S_stone);
		mapsp[y][x] = 0;
	    }
	break;
    case NHW_STATUS:
	break;
    case NHW_MENU:
    case NHW_TEXT:
	ak_free_items(&wins[win]);
	break;
    case AK_GRIDT:
	ak_grid_clear();
	break;
    }
    ak_repaint();
}

/* ---- menus and text ---- */

static void
ak_item_add(struct awin *w, struct amitem *src)
{
    if (w->nitems == w->maxitems) {
	int n = w->maxitems ? w->maxitems * 2 : 32;
	struct amitem *p = (struct amitem *) alloc(n * sizeof(struct amitem));
	if (w->items) {
	    memcpy((genericptr_t) p, (genericptr_t) w->items,
		   w->nitems * sizeof(struct amitem));
	    free((genericptr_t) w->items);
	}
	w->items = p;
	w->maxitems = n;
    }
    w->items[w->nitems++] = *src;
}

/* lay the items out in pages; returns the number of pages */
static void
ak_menu_layout(struct awin *w)
{
    int i, row = 0, page = 0;
    int widest = 0, len;
    char next = 'a';
    int lx, availw, availh;

    /* The box must not reach the map's scroll bars: they are views of their
       own, drawn above everything the game paints, so a box under one would
       be cut across by it.  Keep to the right of the left-hand bar and above
       the bottom one (the box is centred in what is left). */
    lx = (sv_len > 0) ? SBW : 0;
    availw = Wl - lx - 2 * MARGIN;
    availh = ((sh_len > 0) ? sh_y - 1 : H - MARGIN) - MARGIN;

    ov_pagerows = (availh - 4 * chh) / chh;
    if (ov_pagerows < 4) ov_pagerows = 4;
    ov_npages = w->nitems > 0 ? (w->nitems - 1) / ov_pagerows + 1 : 1;

    /* pictures only when the menu is one of things that have them */
    ov_gcols = 0;
    for (i = 0; i < w->nitems; i++)
	if (w->items[i].glyph != NO_GLYPH) { ov_gcols = ak_pic_cols(); break; }

    /* box width: widest line, at most the window */
    for (i = 0; i < w->nitems; i++) {
	len = (int) strlen(w->items[i].text) + 6 + ov_gcols;
	if (len > widest) widest = len;
    }
    if (w->prompt && (int) strlen(w->prompt) + 4 > widest)
	widest = (int) strlen(w->prompt) + 4;
    if (widest < 44) widest = 44;
    {
	char foot[96];

	ak_menu_foot(foot, ov_npages);
	if ((int) strlen(foot) > widest) widest = (int) strlen(foot);
    }
    ov_cols = widest;
    if (ov_cols > availw / cw - 2) ov_cols = availw / cw - 2;
    ov_w = ov_cols * cw + 2 * cw;
    if (ov_w > availw) ov_w = availw;

    for (i = 0; i < w->nitems; i++) {
	struct amitem *it = &w->items[i];
	if (row >= ov_pagerows) { page++; row = 0; next = 'a'; }
	it->page = page;
	it->row = row++;
	if (it->hasid && ov_how != PICK_NONE && it->accel == 0) {
	    it->accel = next;
	    if (next == 'z') next = 'A';
	    else if (next == 'Z') next = 0;
	    else if (next) next++;
	}
    }
    ov_npages = page + 1;
    {
	int rows = (ov_npages > 1) ? ov_pagerows : 0;
	if (!rows) {
	    for (i = 0; i < w->nitems; i++)
		if (w->items[i].row + 1 > rows) rows = w->items[i].row + 1;
	}
	ov_h = (rows + 3) * chh + chh;
	if (ov_h > availh) ov_h = availh;
	ov_x = lx + MARGIN + (availw - ov_w) / 2;
	ov_y = MARGIN + (availh - ov_h) / 2;
	if (ov_y < MARGIN) ov_y = MARGIN;
    }
}

static int
ak_menu_pick_at(struct awin *w, int x, int y)
{
    int i, row;

    if (x < ov_x || x >= ov_x + ov_w) return -1;
    row = (y - (ov_y + chh / 2 + chh + chh / 2)) / chh;
    if (y < ov_y + chh / 2 + chh + chh / 2) return -1;
    for (i = 0; i < w->nitems; i++)
	if (w->items[i].page == ov_page && w->items[i].row == row)
	    return i;
    return -1;
}

/* Show a menu or text window and wait. For PICK_NONE any key dismisses it
   (space pages). Returns the number of selected items, or -1 on cancel. */
/* does a letter (or, with group set, a group letter) of the menu match? */
static int
ak_menu_has(struct awin *w, int key, int group)
{
    int i;

    for (i = 0; i < w->nitems; i++) {
	struct amitem *it = &w->items[i];

	if (!it->hasid) continue;
	if (it->accel == key && it->page == ov_page) return 1;
	if (group && it->gacc && it->gacc == key) return 1;
    }
    return 0;
}

/* Type what to search the menu for, at the bottom of the box; returns 0 if
   it was left with Esc or is empty. */
static int
ak_menu_ask(void)
{
    int key, mx, my, button, shift, n = 0;

    ov_find[0] = 0;
    ov_finding = 1;
    for (;;) {
	ak_repaint_rect(ov_x, ov_y, ov_w, ov_h);
	if (ak_wait(&key, &mx, &my, &button, &shift, -1) != 1) continue;
	if (key == '\n' || key == '\r') break;
	if (key == '\033') { n = 0; break; }
	if (key == '\b' || key == '\177' || key == UIK_DELETE) {
	    if (n > 0) n--;
	} else if (key == 0x15) {	/* ^U */
	    n = 0;
	} else if (key >= ' ' && key < 0x7f && n < (int) sizeof ov_find - 1)
	    ov_find[n++] = (char) key;
	ov_find[n] = 0;
    }
    ov_find[n] = 0;
    ov_finding = 0;
    return n > 0;
}

/* Search the menu: a menu to choose one thing from takes the first that has
   the text in it (returns 1: done), one to choose several from marks (or
   unmarks) all that have it, and a page to read goes to the next page with it.
   The case of letters does not matter. */
static int
ak_menu_search(struct awin *w, int how)
{
    int i, k, first = -1;

    if (!ak_menu_ask()) return 0;
    if (how == PICK_NONE) {
	for (k = 1; k <= ov_npages; k++) {
	    int page = (ov_page + k) % ov_npages;

	    for (i = 0; i < w->nitems; i++)
		if (w->items[i].page == page && strstri(w->items[i].text, ov_find)) {
		    ov_page = page;
		    return 0;
		}
	}
	ak_nhbell();
	return 0;
    }
    for (i = 0; i < w->nitems; i++) {
	struct amitem *it = &w->items[i];

	if (!it->hasid || !strstri(it->text, ov_find)) continue;
	if (first < 0) first = i;
	if (how == PICK_ONE) break;
	it->selected = !it->selected;
	it->count = 0;
    }
    if (first < 0) {
	ak_nhbell();
	return 0;
    }
    ov_page = w->items[first].page;
    if (how != PICK_ONE) return 0;
    for (i = 0; i < w->nitems; i++) w->items[i].selected = (i == first);
    return 1;
}

static int
ak_menu_run(winid win, int how)
{
    struct awin *w = &wins[win];
    int key, mx, my, button, shift;
    int i, n, done = 0, cancelled = 0;
    int count = 0, literal;

    ov_win = win;
    ov_how = how;
    ov_page = 0;
    ov_count = 0;
    ak_menu_layout(w);
    ov_kind = OV_MENU;
    pl_active = 0;
    ak_mark_seen();

    while (!done) {
	int r;
	ak_repaint_rect(ov_x, ov_y, ov_w, ov_h);
	r = ak_wait(&key, &mx, &my, &button, &shift, -1);
	if (r == 3) {
	    i = ak_menu_pick_at(w, mx, my);
	    if (how == PICK_NONE) {
		if (mx < ov_x || mx >= ov_x + ov_w || my < ov_y
		    || my >= ov_y + ov_h) done = 1;
		continue;
	    }
	    if (i >= 0 && w->items[i].hasid) {
		w->items[i].selected = !w->items[i].selected;
		w->items[i].count = 0;
		if (how == PICK_ONE) done = 1;
	    } else if (mx < ov_x || mx >= ov_x + ov_w || my < ov_y
		       || my >= ov_y + ov_h) {
		cancelled = 1; done = 1;
	    }
	    continue;
	}
	if (r != 1) continue;
	if (key == UIK_PGDN || key == UIK_DOWN) {
	    if (ov_page < ov_npages - 1) ov_page++;
	    continue;
	}
	if (key == UIK_PGUP || key == UIK_UP) {
	    if (ov_page > 0) ov_page--;
	    continue;
	}
	if (key == '\033') { cancelled = 1; done = 1; continue; }
	/* the menu_* options can give the menu commands other keys; a letter
	   shown in the menu means its item, not the command */
	literal = 0;
	if (key > 0 && key < 0x80) {
	    int cmd = map_menu_cmd((char) key);

	    if (cmd != key) key = cmd;
	    else if (how != PICK_NONE && !(key >= '1' && key <= '9' && how == PICK_ANY))
		literal = ak_menu_has(w, key, key == MENU_SEARCH
					      || (key == '0' && !count));
	}
	if (literal) goto item;
	if (key == MENU_NEXT_PAGE) {
	    if (ov_page < ov_npages - 1) ov_page++;
	    continue;
	}
	if (key == MENU_PREVIOUS_PAGE) {
	    if (ov_page > 0) ov_page--;
	    continue;
	}
	if (key == MENU_FIRST_PAGE) { ov_page = 0; continue; }
	if (key == MENU_LAST_PAGE) { ov_page = ov_npages - 1; continue; }
	if (key == MENU_SEARCH) {
	    if (ak_menu_search(w, how)) done = 1;
	    count = ov_count = 0;
	    continue;
	}
	if (how == PICK_NONE) {
	    if (key == ' ' && ov_page < ov_npages - 1) { ov_page++; continue; }
	    done = 1;
	    continue;
	}
	if (key == '\n' || key == '\r') { done = 1; continue; }
	if (key == ' ') {
	    if (ov_page < ov_npages - 1) ov_page++;
	    else done = 1;
	    continue;
	}
	if (key >= '0' && key <= '9' && how == PICK_ANY) {
	    count = count * 10 + (key - '0');
	    if (count > 99999) count = 99999;
	    ov_count = count;
	    continue;
	}
	if ((key == '\b' || key == '\177') && count > 0) {
	    count /= 10;
	    ov_count = count;
	    continue;
	}
	if (key == MENU_SELECT_ALL || key == MENU_UNSELECT_ALL
	    || key == MENU_INVERT_ALL) {
	    if (how == PICK_ANY)
		for (i = 0; i < w->nitems; i++)
		    if (w->items[i].hasid)
			w->items[i].selected = (key == MENU_SELECT_ALL) ? 1
			    : (key == MENU_UNSELECT_ALL) ? 0
			    : !w->items[i].selected;
	    continue;
	}
	if (key == MENU_SELECT_PAGE || key == MENU_UNSELECT_PAGE
	    || key == MENU_INVERT_PAGE) {
	    if (how == PICK_ANY)
		for (i = 0; i < w->nitems; i++)
		    if (w->items[i].hasid && w->items[i].page == ov_page)
			w->items[i].selected = (key == MENU_SELECT_PAGE) ? 1
			    : (key == MENU_UNSELECT_PAGE) ? 0
			    : !w->items[i].selected;
	    continue;
	}
	/* an item letter (or a group letter) */
 item:
	n = 0;
	for (i = 0; i < w->nitems; i++) {
	    struct amitem *it = &w->items[i];
	    if (!it->hasid) continue;
	    if ((it->accel == key && it->page == ov_page)
		|| (it->accel == key && ov_npages == 1)) {
		it->selected = !it->selected;
		it->count = it->selected ? count : 0;
		n++;
		if (how == PICK_ONE) done = 1;
		break;
	    }
	}
	if (!n) {	/* try group accelerators, then other pages */
	    int ngrp = 0;

	    for (i = 0; i < w->nitems; i++)
		if (w->items[i].hasid && w->items[i].gacc
		    && w->items[i].gacc == key) ngrp++;
	    /* to choose one thing, only a group of one will do */
	    if (how == PICK_ONE && ngrp == 1) done = 1;
	    for (i = 0; i < w->nitems && (how != PICK_ONE || ngrp == 1); i++) {
		struct amitem *it = &w->items[i];
		if (!it->hasid) continue;
		if (it->gacc && it->gacc == key) {
		    it->selected = !it->selected;
		    n++;
		}
	    }
	    if (!n)
		for (i = 0; i < w->nitems; i++) {
		    struct amitem *it = &w->items[i];
		    if (it->hasid && it->accel == key) {
			it->selected = !it->selected;
			it->count = it->selected ? count : 0;
			ov_page = it->page;
			n++;
			if (how == PICK_ONE) done = 1;
			break;
		    }
		}
	}
	count = 0;
	ov_count = 0;
    }
    ak_set_overlay(OV_NONE);
    ov_win = WIN_ERR;
    ak_repaint();
    if (cancelled) return -1;
    n = 0;
    for (i = 0; i < w->nitems; i++)
	if (w->items[i].hasid && w->items[i].selected) n++;
    return n;
}

void
ak_display_nhwindow(win, blocking)
winid win;
boolean blocking;
{
    if (win < 0 || win >= AK_MAXWIN || !wins[win].type) return;
    switch (wins[win].type) {
    case NHW_MESSAGE:
	if (blocking && iflags.msg_is_alert) ak_alert();
	else if (blocking && unseen) ak_more();
	break;
    case NHW_MAP:
	if (blocking && unseen) ak_more();
	ak_flush();
	break;
    case NHW_STATUS:
	ak_stat_sample();
	ak_repaint_rect(0, stat_y0 - 2, Wl, stat_h + 4);
	break;
    case NHW_MENU:
    case NHW_TEXT:
	if (wins[win].nitems) (void) ak_menu_run(win, PICK_NONE);
	break;
    }
}

void
ak_destroy_nhwindow(win)
winid win;
{
    if (win < 0 || win >= AK_MAXWIN || !wins[win].type || win == AK_GRID) return;
    ak_free_items(&wins[win]);
    wins[win].type = 0;
}

void
ak_curs(win, x, y)
winid win;
int x, y;
{
    if (win < 0 || win >= AK_MAXWIN || !wins[win].type) return;
    switch (wins[win].type) {
    case NHW_MAP:
	{
	    int ox = curs_x, oy = curs_y, ovx = vx, ovy = vy;

	    curs_x = x;
	    curs_y = y;
	    if (x < vx || x >= vx + map_cols || y < vy || y >= vy + map_rows)
		ak_scroll_to(x, y);
	    if (vx != ovx || vy != ovy) ak_repaint();
	    else {
		ak_repaint_cell(ox, oy);
		ak_repaint_cell(x, y);
	    }
	}
	break;
    case NHW_STATUS:
	wins[win].curx = x - 1 < 0 ? 0 : x - 1;
	wins[win].cury = y;
	break;
    case AK_GRIDT:
	wins[win].curx = x - 1 < 0 ? 0 : x - 1;
	wins[win].cury = y;
	if (wins[win].cury >= GRID_ROWS) wins[win].cury = GRID_ROWS - 1;
	break;
    default:
	break;
    }
}

void
ak_putstr(win, attr, str)
winid win;
int attr;
const char *str;
{
    struct awin *w;
    struct amitem it;
    char one[BUFSZ];

    if (win < 0 || win >= AK_MAXWIN || !wins[win].type || !str) return;
    w = &wins[win];
    switch (w->type) {
    case NHW_MESSAGE:
	if (!*str) return;
#ifdef USER_SOUNDS
	play_sound_for_message(str);
#endif
	/* long messages: wrap at spaces */
	while ((int) strlen(str) > ak_cols()) {
	    int cut = ak_cols();
	    while (cut > 0 && str[cut] != ' ') cut--;
	    if (cut <= 0) cut = ak_cols();
	    strncpy(one, str, cut);
	    one[cut] = 0;
	    if (unseen >= msglines) ak_more();
	    ak_hist_add(one, 1);
	    str += cut;
	    while (*str == ' ') str++;
	}
	if (*str) {
	    if (unseen >= msglines) {
		/* would scroll away something not yet read; combine first */
		char *last = nmsgs ? msghist[nmsgs - 1] : (char *) 0;
		if (!(last && (int) (strlen(last) + 2 + strlen(str)) <= ak_cols()))
		    ak_more();
	    }
	    ak_hist_add(str, 1);
	}
	ak_repaint_rect(0, msg_y0 - 2, Wl, msg_h + 4);
	break;
    case NHW_STATUS:
	/* as the tty does: the text goes at the cursor column and the rest of
	   the line is cleared; botl.c writes the second line in pieces */
	if (w->cury >= 0 && w->cury < status_lines) {
	    int line = w->cury, col = w->curx, len, n, i;

	    if (col < 0) col = 0;
	    if (col > BUFSZ - 2) col = BUFSZ - 2;
	    len = (int) strlen(statline[line]);
	    for (i = len; i < col; i++) {
		statline[line][i] = ' ';
		statcol[line][i] = NO_COLOR;
		statatr[line][i] = 0;
	    }
	    n = (int) strlen(str);
	    if (n > BUFSZ - 1 - col) n = BUFSZ - 1 - col;
	    for (i = 0; i < n; i++) {
		statline[line][col + i] = str[i];
		statcol[line][col + i] = (unsigned char) stat_color;
		statatr[line][col + i] = (unsigned char) stat_attr;
	    }
	    statline[line][col + n] = 0;
	    w->curx = col + n;
	}
	ak_repaint_rect(0, stat_y0 - 2, Wl, stat_h + 4);
	break;
    case NHW_MENU:
    case NHW_TEXT:
	memset((genericptr_t) &it, 0, sizeof it);
	it.text = ak_dup(str);
	it.attr = attr;
	it.mcolor = -1;		/* text, not a menu: MENUCOLOR leaves it alone */
	it.glyph = NO_GLYPH;
	ak_item_add(w, &it);
	break;
    case AK_GRIDT:
	ak_grid_puts(str, attr);
	break;
    }
}

void
ak_display_file(fname, complain)
const char *fname;
boolean complain;
{
    dlb *f;
    char buf[BUFSZ];
    winid win;
    char *p;

    f = dlb_fopen(fname, "r");
    if (!f) {
	if (complain) pline("Cannot open \"%s\".", fname);
	return;
    }
    win = ak_create_nhwindow(NHW_TEXT);
    while (dlb_fgets(buf, BUFSZ, f)) {
	p = strchr(buf, '\n');
	if (p) *p = 0;
	ak_putstr(win, 0, buf);
    }
    (void) dlb_fclose(f);
    ak_display_nhwindow(win, FALSE);
    ak_destroy_nhwindow(win);
}

void
ak_start_menu(win)
winid win;
{
    if (inv_cap) return;
    if (win < 0 || win >= AK_MAXWIN || !wins[win].type) return;
    ak_free_items(&wins[win]);
}

void
ak_add_menu(win, glyph, identifier, ch, gch, attr, str, preselected)
winid win;
int glyph;
const anything *identifier;
char ch, gch;
int attr;
const char *str;
boolean preselected;
{
    struct amitem it;

    if (inv_cap) {
	ak_inv_add(ch, attr, str, glyph);
	return;
    }
    if (win < 0 || win >= AK_MAXWIN || !wins[win].type) return;
    memset((genericptr_t) &it, 0, sizeof it);
    it.id = *identifier;
    it.hasid = (identifier->a_void != 0);
    it.accel = ch;
    it.gacc = gch;
    it.attr = attr;
    it.glyph = glyph;
    it.text = ak_dup(str);
    it.selected = it.hasid && preselected;
    ak_menucolor(str, &it.mcolor, &it.mattr);
    ak_item_add(&wins[win], &it);
}

void
ak_end_menu(win, prompt)
winid win;
const char *prompt;
{
    if (inv_cap) return;
    if (win < 0 || win >= AK_MAXWIN || !wins[win].type) return;
    if (wins[win].prompt) free((genericptr_t) wins[win].prompt);
    wins[win].prompt = prompt ? ak_dup(prompt) : (char *) 0;
}

int
ak_select_menu(win, how, menu_list)
winid win;
int how;
menu_item **menu_list;
{
    struct awin *w;
    int i, n, picked;
    menu_item *mi;

    *menu_list = (menu_item *) 0;
    if (inv_cap) return 0;
    if (win < 0 || win >= AK_MAXWIN || !wins[win].type) return -1;
    w = &wins[win];
    picked = ak_menu_run(win, how);
    if (picked <= 0) return picked < 0 ? -1 : 0;
    mi = (menu_item *) alloc(picked * sizeof(menu_item));
    n = 0;
    for (i = 0; i < w->nitems && n < picked; i++)
	if (w->items[i].hasid && w->items[i].selected) {
	    mi[n].item = w->items[i].id;
	    mi[n].count = w->items[i].count > 0 ? w->items[i].count : -1L;
	    n++;
	}
    *menu_list = mi;
    return n;
}

void
ak_update_inventory()
{
    inv_dirty = 1;	/* captured the next time input is awaited */
}

void
ak_mark_synch()
{
    ak_flush();
}

void
ak_wait_synch()
{
    ak_flush();
}

#ifdef CLIPPING
void
ak_cliparound(x, y)
int x, y;
{
    int ovx = vx, ovy = vy;

    if (!game_started) return;
    ak_scroll_to(x, y);
    if (vx != ovx || vy != ovy) ak_repaint();
}
#endif

void
ak_print_glyph(win, x, y, glyph)
winid win;
xchar x, y;
int glyph;
{
    if (x < 0 || x >= COLNO || y < 0 || y >= ROWNO) return;
    mapg[y][x] = glyph;
    mapsp[y][x] = 0;
    if (glyph_is_object(glyph) || glyph_is_body(glyph)) {
	/* asked now, as the terminals do, and not when the cell is painted:
	   by then what lies there may have changed out of your sight */
	int ch, color;
	unsigned special = 0;

	mapglyph(glyph, &ch, &color, &special, x, y);
	mapsp[y][x] = (unsigned char) (special & (MG_STAIRS | MG_OBJPILE));
    }
    ak_repaint_cell(x, y);
}

void
ak_raw_print(str)
const char *str;
{
    if (!ui_up) {
	puts(str);
	return;
    }
    if (nraw == 0) ak_grid_clear();
    if (nraw < RAWMAX) rawlines[nraw++] = ak_dup(str);
    ak_grid_puts(str, 0);
    ak_set_overlay(OV_GRID);
    ak_repaint();
    ak_flush();
}

void
ak_raw_print_bold(str)
const char *str;
{
    ak_raw_print(str);
}

int
ak_nhgetch()
{
    int key, mx, my, button, shift, r;

    ak_mark_seen();
    ak_options_flush();
    in_cmd_wait = 1;
    for (;;) {
	r = ak_wait(&key, &mx, &my, &button, &shift, -1);
	if (r == 1) { in_cmd_wait = 0; return ak_move_key(key, shift) & 0xff; }
    }
}

int
ak_nh_poskey(x, y, mod)
int *x, *y, *mod;
{
    int key, mx, my, button, shift, r;

    ak_mark_seen();
    ak_options_flush();
    in_cmd_wait = 1;
    for (;;) {
	r = ak_wait(&key, &mx, &my, &button, &shift, -1);
	if (r == 1) { in_cmd_wait = 0; return ak_move_key(key, shift) & 0xff; }
	if (r == 2) {
	    in_cmd_wait = 0;
	    *x = mx;
	    *y = my;
	    *mod = (button == 2) ? CLICK_2 : CLICK_1;
	    return 0;
	}
    }
}

#if defined(USER_SOUNDS) && !defined(QT_GRAPHICS)	/* (qt_win.cpp has its own) */
/* sounds.c found a SOUND= line for a message */
void
play_usersound(filename, volume)
const char *filename;
int volume;
{
    if (ui_up) ui_play_sound(filename, volume);
}
#endif

void
ak_nhbell()
{
    if (ui_up) ui_beep();
}

int
ak_doprev_message()
{
    winid win;
    int i;

    if (!ui_up) return 0;
    win = ak_create_nhwindow(NHW_TEXT);
    if (win == WIN_ERR) return 0;
    for (i = nmsgs - 1; i >= 0; i--)
	ak_putstr(win, 0, msghist[i]);
    ak_end_menu(win, "Previous messages (newest first)");
    ak_display_nhwindow(win, TRUE);
    ak_destroy_nhwindow(win);
    return 0;
}

/* Read a line in the message area. *answer gets the text; returns 0 on
   Enter, 1 on Escape. */
static int
ak_line_input(const char *prompt, char *buf, int bufsz, int hasinput)
{
    int key, mx, my, button, shift, n = 0;

    ak_mark_seen();
    pl_active = 1;
    pl_has_input = hasinput;
    strncpy(pl_text, prompt, sizeof pl_text - 1);
    pl_text[sizeof pl_text - 1] = 0;
    pl_input[0] = 0;
    buf[0] = 0;
    for (;;) {
	int r;
	ak_repaint_msgs();
	r = ak_wait(&key, &mx, &my, &button, &shift, -1);
	if (r != 1) continue;
	key = ak_move_key(key, shift);
	if (key == '\n' || key == '\r') break;
	if (key == '\033') {
	    pl_active = 0; pl_has_input = 0;
	    ak_repaint_msgs();
	    return 1;
	}
	if (key == '\b' || key == '\177') {
	    if (n) pl_input[--n] = 0;
	} else if (key == 0x15) {	/* ^U */
	    n = 0; pl_input[0] = 0;
	} else if (key >= 32 && key < 256 && key != 127) {
	    if (n < bufsz - 1 && n < (int) sizeof pl_input - 1) {
		pl_input[n++] = (char) key;
		pl_input[n] = 0;
	    }
	}
    }
    strncpy(buf, pl_input, bufsz - 1);
    buf[bufsz - 1] = 0;
    pl_active = 0;
    pl_has_input = 0;
    ak_repaint_msgs();
    return 0;
}

void
ak_getlin(query, bufp)
const char *query;
char *bufp;
{
    char line[BUFSZ + 80];
    char prompt[QBUFSZ + 4];

    strncpy(prompt, query, QBUFSZ - 1);
    prompt[QBUFSZ - 1] = 0;
    if (ak_line_input(prompt, line, BUFSZ, 1)) {
	bufp[0] = '\033';
	bufp[1] = 0;
	sprintf(line, "%s (cancelled)", prompt);
	ak_hist_add(line, 0);
	unseen = 0;
	return;
    }
    strncpy(bufp, line, BUFSZ - 1);
    bufp[BUFSZ - 1] = 0;
    sprintf(line, "%s %s", prompt, bufp);
    ak_hist_add(line, 0);
    unseen = 0;
    ak_repaint_msgs();
}

char
ak_yn_function(query, resp, def)
const char *query, *resp;
char def;
{
    char prompt[QBUFSZ + 60], rb[QBUFSZ], line[QBUFSZ + 80];
    char *q;
    int key, mx, my, button, shift;
    char answer = 0;
    char lowc;
    int digit_ok = (resp && strchr(resp, '#'));
    int n;
    char ynq[8];

    ak_mark_seen();
    if (resp) {
	strncpy(rb, resp, QBUFSZ - 1);
	rb[QBUFSZ - 1] = 0;
	/* the response list the player sees stops at the first non-letter */
	q = strchr(rb, '\033');
	if (q) *q = 0;
	if (def) sprintf(prompt, "%s [%s] (%c) ", query, rb, def);
	else sprintf(prompt, "%s [%s] ", query, rb);
    } else {
	sprintf(prompt, "%s ", query);
    }
    pl_active = 1;
    pl_has_input = 0;
    strncpy(pl_text, prompt, sizeof pl_text - 1);
    pl_text[sizeof pl_text - 1] = 0;
    ynq[0] = 0;
    for (;;) {
	int r;
	ak_repaint_msgs();
	r = ak_wait(&key, &mx, &my, &button, &shift, -1);
	if (r != 1) continue;
	key = ak_move_key(key, shift) & 0xff;
	lowc = (key >= 'A' && key <= 'Z') ? (char) (key + 32) : (char) key;
	if (!resp) {
	    answer = (char) key;
	    if (key == '\r') answer = '\n';
	    break;
	}
	if (key == '\033') {
	    if (strchr(resp, 'q')) answer = 'q';
	    else if (strchr(resp, 'n')) answer = 'n';
	    else answer = def ? def : '\033';
	    break;
	}
	if (key == ' ' || key == '\n' || key == '\r') {
	    if (def) { answer = def; break; }
	    ak_nhbell();
	    continue;
	}
	if (digit_ok && key >= '0' && key <= '9') {
	    /* a count, as in "Drop how many?" */
	    char nb[16];
	    n = key - '0';
	    nb[0] = (char) key; nb[1] = 0;
	    for (;;) {
		char tmp[QBUFSZ + 80];
		sprintf(tmp, "%s%s_", prompt, nb);
		strncpy(pl_text, tmp, sizeof pl_text - 1);
		pl_text[sizeof pl_text - 1] = 0;
		ak_repaint_msgs();
		r = ak_wait(&key, &mx, &my, &button, &shift, -1);
		if (r != 1) continue;
		if (key >= '0' && key <= '9' && strlen(nb) < 9) {
		    nb[strlen(nb) + 1] = 0;
		    nb[strlen(nb)] = (char) key;
		    continue;
		}
		if ((key == '\b' || key == 127) && nb[0]) {
		    nb[strlen(nb) - 1] = 0;
		    if (!nb[0]) break;
		    continue;
		}
		break;
	    }
	    if (!nb[0]) { strncpy(pl_text, prompt, sizeof pl_text - 1); continue; }
	    n = atoi(nb);
	    yn_number = n;
	    answer = '#';
	    break;
	}
	if (strchr(resp, (char) key)) { answer = (char) key; break; }
	if (strchr(resp, lowc)) { answer = lowc; break; }
	ak_nhbell();
    }
    pl_active = 0;
    if (answer == '#') sprintf(line, "%s%ld", prompt, (long) yn_number);
    else if (answer == '\033') sprintf(line, "%s(escaped)", prompt);
    else if (answer == '\n') sprintf(line, "%s", prompt);
    else sprintf(line, "%s%c", prompt, answer);
    ak_hist_add(line, 0);
    unseen = 0;
    ak_repaint_msgs();
    return answer;
}

int
ak_get_ext_cmd()
{
    int key, mx, my, button, shift, r, i, len, pick = -1;

    ak_mark_seen();
    ex_text[0] = 0;
    ex_sel = -1;
    ex_top = 0;
    ex_all = iflags.extmenu ? 1 : 0;
    ak_ext_box();
    ak_ext_find();
    ak_set_overlay(OV_EXT);
    for (;;) {
	ak_repaint_rect(ov_x, ov_y, ov_w, ov_h);
	r = ak_wait(&key, &mx, &my, &button, &shift, -1);
	len = (int) strlen(ex_text);
	if (r == 3) {
	    if (mx < ov_x || mx >= ov_x + ov_w || my < ov_y || my >= ov_y + ov_h)
		break;
	    i = my - (ov_y + 2 * chh);
	    i = (i < 0) ? -1 : ex_top + i / chh;
	    if (i < ex_top || i >= ex_n || i >= ex_top + ex_rows) continue;
	    pick = ex_match[i];
	    break;
	}
	if (r != 1) continue;
	if (key == '\033') break;
	if (key == '\n' || key == '\r') {
	    if (ex_sel >= 0) { pick = ex_match[ex_sel]; break; }
	    if (!len) break;
	    for (i = 0; i < ex_n; i++)
		if (!strcmpi(ex_text, extcmdlist[ex_match[i]].ef_txt))
		    pick = ex_match[i];
	    if (pick < 0 && ex_n == 1) pick = ex_match[0];
	    if (pick >= 0) break;
	    ak_nhbell();
	    if (!ex_n) break;
	    continue;		/* several: go on typing, or choose one */
	}
	if (key == UIK_DOWN || key == UIK_UP || key == UIK_PGDN || key == UIK_PGUP) {
	    ex_all = 1;
	    ak_ext_find();
	    if (key == UIK_DOWN) ex_sel++;
	    else if (key == UIK_PGDN) ex_sel += ex_rows;
	    else if (key == UIK_UP) ex_sel--;
	    else ex_sel -= ex_rows;
	    if (ex_sel < 0) ex_sel = 0;
	} else if (key == '\t' || key == ' ') {
	    ak_ext_complete();
	} else if (key == '\b' || key == '\177' || key == UIK_DELETE) {
	    if (len) ex_text[len - 1] = 0;
	    ex_sel = -1;
	} else if (key == 0x15) {	/* ^U */
	    ex_text[0] = 0;
	    ex_sel = -1;
	} else if (key > ' ' && key < 0x7f && len < (int) sizeof ex_text - 1) {
	    ex_text[len] = (char) key;
	    ex_text[len + 1] = 0;
	    ex_sel = -1;
	    ex_top = 0;
	}
	ak_ext_find();
    }
    ak_set_overlay(OV_NONE);
    ak_repaint_rect(ov_x, ov_y, ov_w, ov_h);
    return pick;
}

void
ak_number_pad(state)
int state;
{
    /* the keys are mapped in ak_move_key by iflags.num_pad */
}

void
ak_delay_output()
{
    struct ui_event ev;

    if (!ui_up) return;
    ak_flush();
    if (ui_next_event(&ev, 50)) {
	if (ev.type == UIEV_KEY && keyq_n < KEYQ)
	    keyq[keyq_n++] = ev.key;
	else
	    (void) ak_handle_other(&ev);
    }
}

#ifdef CHANGE_COLOR
void
ak_change_color(color, rgb, reverse)
int color, reverse;
long rgb;
{
}

char *
ak_get_color_string()
{
    return "";
}
#endif

void
ak_start_screen()
{
}

void
ak_end_screen()
{
}

void
ak_preference_update(pref)
const char *pref;
{
    if (!strcmp(pref, "tiled_map") || !strcmp(pref, "ascii_map")
	|| !strcmp(pref, "tile_width") || !strcmp(pref, "map_mode")
	|| !strncmp(pref, "font_", 5)) {
	(void) ak_prefs_sync();
	ak_relayout();
    }
}

/* ------------------------------------------------------------------ */
/* startup helper for the Finder-launched application */

/* Called from unixmain.c: when the game is started from a .app bundle,
   return the playground directory to use (prepared by the AppKit side). */
const char *
appkit_launch_dir()
{
    return ui_bundle_playground();
}
