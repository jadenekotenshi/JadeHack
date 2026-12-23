/*
 * nx_ui.m -- the NeXTSTEP 3 side of JadeHack's "appkit" window port.
 *
 * NeXTSTEP 3.3's Application Kit is the one before OpenStep: classes without
 * the NS prefix, C strings, rectangles passed by pointer, events as structs
 * and no Foundation.  This file is to that kit what ../appkit_ui.m is to the
 * later ones: the functions of ../appkit_ui.h, nothing more.  All of the
 * layout and everything about the game is in ../winappkit.c, which is the
 * same for both.  Written for the system's own cc (gcc 2.5.8).
 */
#import <appkit/appkit.h>
#import <dpsclient/psops.h>
#import <dpsclient/wraps.h>
#import <drivers/event_status_driver.h>
#import <sound/sound.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libc.h>
#include <sys/time.h>
#include "../appkit_ui.h"
#include "../ak_menus.h"
#include "nx_panels.h"

/* ---- events for the game ---- */

#define EVQ 64
static struct ui_event evq[EVQ];
static int evq_n = 0;

/* JADEHACK_AKTRACE set: say how far start-up got, to find where a crash is */
static void stage(const char *what)
{
    if (getenv("JADEHACK_AKTRACE")) {
	fprintf(stderr, "appkit: %s\n", what);
	fflush(stderr);
    }
}

static void post_event(int type, int key, int x, int y, int button)
{
    if (evq_n >= EVQ) return;
    memset(&evq[evq_n], 0, sizeof(struct ui_event));
    evq[evq_n].type = type;
    evq[evq_n].key = key;
    evq[evq_n].x = x;
    evq[evq_n].y = y;
    evq[evq_n].button = button;
    evq_n++;
}

static int take_event(struct ui_event *ev)
{
    int i;

    if (evq_n <= 0) return 0;
    *ev = evq[0];
    for (i = 1; i < evq_n; i++) evq[i - 1] = evq[i];
    evq_n--;
    return 1;
}

void ui_post_key(int key) { post_event(UIEV_KEY, key, 0, 0, 0); }

/* the windows of the panels (options, help, controls, scores, endings, about) */
static id panel_windows[16];
static int n_panel_windows = 0;

void ui_register_panel(void *w)
{
    if (n_panel_windows < 16) panel_windows[n_panel_windows++] = (id)w;
}

static int is_panel_window(id w)
{
    int i;

    for (i = 0; i < n_panel_windows; i++)
	if (panel_windows[i] == w) return 1;
    return 0;
}

/* ---- the application ---- */

/* The kit counts how deep its event loops are nested, and leaves an alert's
   loop only when that is inside another one.  Ours is not one it knows of
   (see appDidInit:), so it has to be told. */
@interface AKApplication : Application
{
}
- inLoop;
@end

@implementation AKApplication
- inLoop
{
    running = 1;
    return self;
}
@end

/* the application there is, made when first asked for */
static void need_app(void)
{
    if (!NXApp) [AKApplication new];
}

/* ---- state ---- */

@class AKView;
static Window *akwin = nil;
static AKView *akview = nil;
static id akdel = nil;
static Scroller *bars[4];		/* 1 to 3, see ui_scroller_place */
static int bar_in[4];			/* whether they are in the view */
static void (*scroll_cb)(int, int, int) = 0;

/* A letter is placed on a grid of whole-pixel cells, but its real advance is
   seldom a whole number (12 point Courier is 7.2): cellx is what has to be
   added to it, usually less than nothing. */
struct akfont {
    Font *font;
    float w, h, asc;		/* the cell, and the baseline in it */
    float cellx;
};
static struct akfont fonts[2];	/* UIF_TEXT and UIF_MAP */

static int curH = 0;			/* height of the view while painting */
/* the part being repainted (top-left points, x1/y1 exclusive) */
static int dx0 = 0, dy0 = 0, dx1 = 0x7fffffff, dy1 = 0x7fffffff;
#define HIT(x, y, w, h) ((x) < dx1 && (x) + (w) > dx0 && (y) < dy1 && (y) + (h) > dy0)

static const unsigned char *tilebytes = 0;
static int ntiles = 0, tilew = 16, tileh = 16;

/* the colour and font last set while painting, to set them only when they
   change (each is a call to the window server, which is felt on a 68k) */
static unsigned cur_rgb = 0;
static int cur_rgb_ok = 0;
static int cur_font_ok = 0;	/* 0, or 1 + the number of the font */

static void set_rgb(unsigned rgb)
{
    if (cur_rgb_ok && cur_rgb == rgb) return;
    cur_rgb = rgb;
    cur_rgb_ok = 1;
    PSsetrgbcolor(((rgb >> 16) & 255) / 255.0, ((rgb >> 8) & 255) / 255.0,
		  (rgb & 255) / 255.0);
}

/* ---- what has to be repainted ----
   This kit's views only know "all of it needs display", so the parts are kept
   here (top-left points) and drawn by ui_flush.  Parts that touch are joined;
   when there are too many, all of them are. */
#define NDIRTY 12
static struct dirty { int x0, y0, x1, y1; } dirty[NDIRTY];
static int ndirty = 0;

static void join(struct dirty *a, const struct dirty *b)
{
    if (b->x0 < a->x0) a->x0 = b->x0;
    if (b->y0 < a->y0) a->y0 = b->y0;
    if (b->x1 > a->x1) a->x1 = b->x1;
    if (b->y1 > a->y1) a->y1 = b->y1;
}

void ui_invalidate_rect(int x, int y, int w, int h)
{
    struct dirty d;
    int i;

    if (w <= 0 || h <= 0) return;
    d.x0 = x - 1; d.y0 = y - 1; d.x1 = x + w + 1; d.y1 = y + h + 1;
    for (i = 0; i < ndirty; ) {
	if (dirty[i].x0 <= d.x1 && dirty[i].x1 >= d.x0
	    && dirty[i].y0 <= d.y1 && dirty[i].y1 >= d.y0) {
	    join(&d, &dirty[i]);
	    dirty[i] = dirty[--ndirty];
	    i = 0;			/* it may touch others now */
	} else
	    i++;
    }
    if (ndirty == NDIRTY) {
	for (i = 0; i < ndirty; i++) join(&d, &dirty[i]);
	ndirty = 0;
    }
    dirty[ndirty++] = d;
}

void ui_invalidate(void)
{
    ndirty = 1;
    dirty[0].x0 = dirty[0].y0 = 0;
    dirty[0].x1 = dirty[0].y1 = 30000;
}

/* The game learns of a new size here; one already known is not told again. */
static int last_vw = -1, last_vh = -1;

static void ak_view_resized(int w, int h)
{
    if (w == last_vw && h == last_vh) return;
    last_vw = w;
    last_vh = h;
    core_resized(w, h);
    post_event(UIEV_REDRAW, 0, 0, 0, 0);
}

/* paint the part r of view v with the given function */
static void paint(id v, const NXRect *r, void (*fn)(int, int))
{
    NXRect b;

    [v getBounds:&b];
    curH = (int)b.size.height;
    dx0 = (int)r->origin.x - 1;
    dx1 = (int)(r->origin.x + r->size.width) + 2;
    dy0 = curH - (int)(r->origin.y + r->size.height) - 1;
    dy1 = curH - (int)r->origin.y + 2;
    cur_rgb_ok = cur_font_ok = 0;
    (*fn)((int)b.size.width, curH);
    dx0 = dy0 = 0;
    dx1 = dy1 = 0x7fffffff;
}

/* ---- keys ---- */

/* With Alternate held a key gives another character (Alternate-p is a Greek
   letter), but the game wants to know which key it was.  The system's key
   mapping says what each key gives without it.  Its form, as bytes or, if the
   first short is not zero, as shorts: the modifier keys (a count; for each
   its bit, a count and the keys), then a count of keys and for each a mask of
   the modifiers that matter to it (all ones: it gives nothing) and a pair,
   character set and code, for every combination of these. */
static unsigned char *keymap = 0;
static int keymap_len = 0, keymap_short = 0, keymap_at = 0;

static int keymap_next(void)
{
    int v;

    if (keymap_short) {
	short s;

	if (keymap_at + 2 > keymap_len) return -1;
	memcpy(&s, keymap + keymap_at, 2);
	keymap_at += 2;
	v = (unsigned short)s;
    } else {
	if (keymap_at + 1 > keymap_len) return -1;
	v = keymap[keymap_at++];
    }
    return v;
}

static void keymap_load(void)
{
    static int tried = 0;
    NXEventHandle h;
    NXKeyMapping km;
    short first;

    if (tried) return;
    tried = 1;
    h = NXOpenEventStatus();
    if (!h) return;
    km.size = NXKeyMappingLength(h);
    if (km.size > 4 && (km.mapping = (char *)malloc(km.size)) != 0) {
	if (NXGetKeyMapping(h, &km)) {
	    keymap = (unsigned char *)km.mapping;
	    keymap_len = km.size;
	    memcpy(&first, keymap, 2);
	    keymap_short = (first != 0);
	} else
	    free(km.mapping);
    }
    NXCloseEventStatus(h);
}

/* the plain character of a key, with or without Shift; -1 if not known */
static int keymap_char(int code, int flags)
{
    int i, j, n, mask, none, want = 0, bit = 0, combos = 1, set = -1, ch = -1;

    keymap_load();
    if (!keymap) return -1;
    keymap_at = 2;
    none = keymap_short ? 0xFFFF : 0xFF;
    n = keymap_next();
    for (i = 0; i < n; i++) {
	(void)keymap_next();
	for (j = keymap_next(); j > 0; j--)
	    if (keymap_next() < 0) return -1;
    }
    n = keymap_next();
    if (code < 0 || code >= n) return -1;
    for (i = 0; i <= code; i++) {
	mask = keymap_next();
	if (mask < 0) return -1;
	if (mask == none) {
	    if (i == code) return -1;
	    continue;
	}
	combos = 1;
	want = bit = 0;
	for (j = 0; j < 16; j++)
	    if (mask & (1 << j)) {
		/* bit 0 is Alpha Lock, bit 1 Shift */
		if (((j == 0 && (flags & NX_ALPHASHIFTMASK))
		     || (j == 1 && (flags & NX_SHIFTMASK))))
		    want |= 1 << bit;
		bit++;
		combos <<= 1;
	    }
	for (j = 0; j < combos; j++) {
	    int s = keymap_next(), c = keymap_next();

	    if (c < 0) return -1;
	    if (i == code && j == want) { set = s; ch = c; }
	}
    }
    return (set == NX_ASCIISET) ? ch : -1;
}

/* a key press for the game; 0 if it is not a key the game knows */
static int key_from_event(const NXEvent *e, struct ui_event *ev)
{
    int c = e->data.key.charCode, set = e->data.key.charSet;

    memset(ev, 0, sizeof *ev);
    ev->type = UIEV_KEY;
    ev->shift = (e->flags & NX_SHIFTMASK) != 0;
    ev->ctrl = (e->flags & NX_CONTROLMASK) != 0;
    ev->repeat = e->data.key.repeat != 0;
    if (set == NX_SYMBOLSET) {
	/* the arrows; with Shift they are the double ones */
	switch (c) {
	case 0xAC: case 0xDC: ev->key = UIK_LEFT; return 1;
	case 0xAD: case 0xDD: ev->key = UIK_UP; return 1;
	case 0xAE: case 0xDE: ev->key = UIK_RIGHT; return 1;
	case 0xAF: case 0xDF: ev->key = UIK_DOWN; return 1;
	default: break;
	}
    }
    if (e->flags & NX_ALTERNATEMASK) {
	int plain = keymap_char(e->data.key.keyCode, e->flags);

	ev->meta = 1;
	if (plain > 0) {
	    c = plain;
	    set = NX_ASCIISET;
	}
    }
    if (set != NX_ASCIISET || c <= 0 || c > 0xFF) return 0;
    if (c == 0x0D || c == 0x03) c = '\n';
    ev->key = c;
    return 1;
}

/* ---- the view ---- */

@interface AKView : View
{
}
@end

static void font_chosen(id sender);

@implementation AKView
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)acceptsFirstMouse { return YES; }
- changeFont:sender { font_chosen(sender); return self; }

- drawSelf:(const NXRect *)rects :(int)n
{
    paint(self, &rects[0], core_paint);
    return self;
}

- sizeTo:(NXCoord)w :(NXCoord)h
{
    [super sizeTo:w :h];
    ak_view_resized((int)w, (int)h);
    return self;
}

- click:(NXEvent *)e button:(int)b
{
    NXPoint p;
    NXRect r;

    p = e->location;
    [self convertPoint:&p fromView:nil];
    [self getBounds:&r];
    post_event(UIEV_CLICK, 0, (int)p.x, (int)(r.size.height - p.y), b);
    return self;
}

- mouseDown:(NXEvent *)e
{
    return [self click:e button:((e->flags & NX_CONTROLMASK) ? 2 : 1)];
}

- rightMouseDown:(NXEvent *)e { return [self click:e button:2]; }

/* the event loop hands the keys to the game itself; one that comes here all
   the same (sent on by the kit) must not beep */
- keyDown:(NXEvent *)e
{
    struct ui_event ev;

    if (key_from_event(e, &ev) && evq_n < EVQ) evq[evq_n++] = ev;
    return self;
}
@end

/* the About window: the start-up picture in a view of its own */
@interface AKSplashView : View
{
}
@end

@implementation AKSplashView
- drawSelf:(const NXRect *)rects :(int)n
{
    paint(self, &rects[0], core_paint_splash);
    return self;
}
@end

void panel_about(void)
{
    static id win = nil;
    NXRect r;

    if (!win) {
	id v;

	NXSetRect(&r, 0.0, 0.0, 640.0, 380.0);
	win = nx_window("About JadeHack", &r, 0, 0);
	v = [[AKSplashView alloc] initFrame:&r];
	[v setOpaque:YES];
	[[win setContentView:v] free];
	[win center];
	[win display];
    }
    [win makeKeyAndOrderFront:nil];
}

/* ---- menu actions ---- */

@interface AKDelegate : Object
{
}
@end

static void menu_macro(int tag);
static void show_font_panel(int slot);

@implementation AKDelegate
/* The event loop is the game's, not -run's; but the kit only finishes its
   start-up (the menu on the screen, the application active) inside -run, so
   ui_init calls that and it is stopped as soon as it has got this far.  The
   event is there because -run looks whether to stop after each one. */
- appDidInit:sender
{
    NXEvent e;

    [NXApp stop:self];
    memset(&e, 0, sizeof e);
    e.type = NX_APPDEFINED;
    e.ctxt = [NXApp context];
    DPSPostEvent(&e, 0);
    return self;
}
- appWillTerminate:sender { post_event(UIEV_QUIT, 0, 0, 0, 0); return nil; }
- app:sender powerOffIn:(int)ms andSave:(int)flag
{
    post_event(UIEV_QUIT, 0, 0, 0, 0);
    return self;
}
- windowWillClose:sender { post_event(UIEV_QUIT, 0, 0, 0, 0); return nil; }
- windowWillResize:sender toSize:(NXSize *)size
{
    if (size->width < 480.0) size->width = 480.0;
    if (size->height < 320.0) size->height = 320.0;
    return self;
}
- quitAction:sender { post_event(UIEV_QUIT, 0, 0, 0, 0); return self; }
- tagOf:sender with:(int *)tag
{
    /* the sender of a menu's action is the menu's matrix */
    *tag = [[sender selectedCell] tag];
    return self;
}
- scaleAction:sender
{
    int t;

    [self tagOf:sender with:&t];
    post_event(UIEV_SCALE, t, 0, 0, 0);
    return self;
}
- fontSizeAction:sender
{
    int t;

    [self tagOf:sender with:&t];
    post_event(UIEV_FONT, t, 0, 0, 0);
    return self;
}
- fontPanelAction:sender
{
    int t;

    [self tagOf:sender with:&t];
    show_font_panel(t);
    return self;
}
- macroAction:sender
{
    int t;

    [self tagOf:sender with:&t];
    menu_macro(t);
    return self;
}
- optionsAction:sender { panel_options(); return self; }
- helpAction:sender { panel_help(); return self; }
- controlsAction:sender { panel_controls(); return self; }
- scoresAction:sender { panel_scores(); return self; }
- endingsAction:sender { panel_endings(); return self; }
- aboutAction:sender { panel_about(); return self; }
- toolbarAction:sender
{
    ak_option_apply(ak_toolbar_shown() ? "!toolbar" : "toolbar");
    return self;
}
- changeFont:sender { font_chosen(sender); return self; }
- scrollAction:sender
{
    int bar = (sender == bars[2]) ? 2 : (sender == bars[3]) ? 3 : 1, part;

    if (!scroll_cb) return self;
    switch ([sender hitPart]) {
    case NX_DECLINE: part = UISB_LINE_BACK; break;
    case NX_INCLINE: part = UISB_LINE_FWD; break;
    case NX_DECPAGE: part = UISB_PAGE_BACK; break;
    case NX_INCPAGE: part = UISB_PAGE_FWD; break;
    case NX_KNOB: case NX_JUMP: part = UISB_KNOB; break;
    default: return self;
    }
    (*scroll_cb)(bar, part, (int)([sender floatValue] * 1000.0 + 0.5));
    return self;
}
@end

/* the item with this tag was chosen: type its keys */
static void menu_macro(int tag)
{
    const unsigned char *k;

    if (tag < 0 || tag >= (int)N_MACRO || !macro_items[tag].keys) return;
    for (k = (const unsigned char *)macro_items[tag].keys; *k; k++)
	post_event(UIEV_KEY, *k, 0, 0, 0);
}

/* an item for our own delegate, or, with target nil, for whatever window or
   control is in use (Copy, Close and the like) */
static void add_item(Menu *m, const char *title, SEL act, int key, id target, int tag)
{
    id it = [m addItem:title action:act keyEquivalent:(unsigned short)key];

    [it setTarget:target];
    [it setTag:tag];
}

static void add_submenu(Menu *bar, const char *title, Menu *sub)
{
    id it = [bar addItem:title action:(SEL)0 keyEquivalent:0];

    [sub sizeToFit];
    [bar setSubmenu:sub forItem:it];
}

/* The main menu, in the order NeXT's interface guidelines ask for: Info first,
   then the program's own, then Edit, Windows, Services, Hide and Quit. */
static void build_menus(void)
{
    static const char *const names[MG_COUNT] =
	{ "Game", "Gear", "Action", "Magic", "Things known", "Help" };
    Menu *bar = [[Menu alloc] initTitle:"JadeHack"];
    Menu *gm[MG_COUNT], *m;
    int g, n;

    for (g = 0; g < MG_COUNT; g++) gm[g] = [[Menu alloc] initTitle:names[g]];
    add_item(gm[MG_GAME], "Controls", @selector(controlsAction:), 'k', akdel, 0);
    add_item(gm[MG_GAME], "Scores...", @selector(scoresAction:), 0, akdel, 0);
    add_item(gm[MG_GAME], "Endings...", @selector(endingsAction:), 0, akdel, 0);
    add_item(gm[MG_HELP], "JadeHack Help...", @selector(helpAction:), '?', akdel, 0);
    for (n = 0; n < (int)N_MACRO; n++)
	if (macro_items[n].title)	/* these menus have no lines between groups */
	    add_item(gm[macro_items[n].menu], macro_items[n].title,
		     @selector(macroAction:), 0, akdel, n);

    m = [[Menu alloc] initTitle:"Info"];
    add_item(m, "Info Panel...", @selector(aboutAction:), 0, akdel, 0);
    add_item(m, "Preferences...", @selector(optionsAction:), 'o', akdel, 0);
    add_submenu(m, "Help", gm[MG_HELP]);
    add_submenu(bar, "Info", m);

    for (g = MG_GAME; g < MG_HELP; g++) add_submenu(bar, names[g], gm[g]);

    m = [[Menu alloc] initTitle:"View"];
    add_item(m, "Automatic tile size", @selector(scaleAction:), '0', akdel, 0);
    add_item(m, "Tiles 1x", @selector(scaleAction:), '1', akdel, 1);
    add_item(m, "Tiles 2x", @selector(scaleAction:), '2', akdel, 2);
    add_item(m, "Tiles 3x", @selector(scaleAction:), '3', akdel, 3);
    add_item(m, "Fit the map to the window", @selector(scaleAction:), '4', akdel, -1);
    add_item(m, "Larger text", @selector(fontSizeAction:), '+', akdel, 1);
    add_item(m, "Smaller text", @selector(fontSizeAction:), '-', akdel, -1);
    add_item(m, "Usual text size", @selector(fontSizeAction:), 0, akdel, 0);
    add_item(m, "Text font...", @selector(fontPanelAction:), 't', akdel, UIF_TEXT);
    add_item(m, "Font of the ASCII map...", @selector(fontPanelAction:), 0, akdel, UIF_MAP);
    add_item(m, "Show or hide the toolbar", @selector(toolbarAction:), 0, akdel, 0);
    add_submenu(bar, "View", m);

    m = [[Menu alloc] initTitle:"Edit"];
    add_item(m, "Cut", @selector(cut:), 'x', nil, 0);
    add_item(m, "Copy", @selector(copy:), 'c', nil, 0);
    add_item(m, "Paste", @selector(paste:), 'v', nil, 0);
    add_item(m, "Select All", @selector(selectAll:), 'a', nil, 0);
    add_submenu(bar, "Edit", m);

    m = [[Menu alloc] initTitle:"Windows"];
    add_item(m, "Arrange in Front", @selector(arrangeInFront:), 0, nil, 0);
    add_item(m, "Miniaturize Window", @selector(performMiniaturize:), 'm', nil, 0);
    add_item(m, "Close Window", @selector(performClose:), 'w', nil, 0);
    add_submenu(bar, "Windows", m);
    [NXApp setWindowsMenu:m];

    m = [[Menu alloc] initTitle:"Services"];
    add_submenu(bar, "Services", m);
    [NXApp setServicesMenu:m];

    add_item(bar, "Hide", @selector(hide:), 'h', NXApp, 0);
    add_item(bar, "Save and Quit", @selector(quitAction:), 'q', akdel, 0);
    [bar sizeToFit];
    [NXApp setMainMenu:bar];
}

/* ---- start and end ---- */

int ui_init(int *argc, char **argv, int *w, int *h)
{
    NXRect r;

    stage("ui_init: start");
    need_app();
    stage("ui_init: Application made");
    akdel = [[AKDelegate alloc] init];
    [NXApp setDelegate:akdel];
    build_menus();
    stage("ui_init: menus built");

    NXSetRect(&r, 80.0, 60.0, (float)*w, (float)*h);
    akwin = [[Window alloc] initContent:&r
				  style:NX_RESIZEBARSTYLE
				backing:NX_BUFFERED
			     buttonMask:(NX_CLOSEBUTTONMASK | NX_MINIATURIZEBUTTONMASK)
				  defer:NO];
    if (!akwin) return 0;
    [akwin setFreeWhenClosed:NO];
    [akwin setTitle:"JadeHack"];
    [akwin setMiniwindowTitle:"JadeHack"];
    [akwin addToEventMask:(NX_KEYDOWNMASK | NX_KEYUPMASK | NX_LMOUSEDOWNMASK
			   | NX_LMOUSEUPMASK | NX_RMOUSEDOWNMASK)];
    stage("ui_init: window made");
    NXSetRect(&r, 0.0, 0.0, (float)*w, (float)*h);
    akview = [[AKView alloc] initFrame:&r];
    [akview setOpaque:YES];
    [[akwin setContentView:akview] free];
    [akwin setDelegate:akdel];
    [akwin makeFirstResponder:akview];
    stage("ui_init: view made");
    [NXApp run];			/* comes back at once, see appDidInit: */
    [NXApp inLoop];
    stage("ui_init: application started");
    /* started from a shell rather than the Workspace it would stay behind */
    [NXApp activateSelf:YES];
    [akwin makeKeyAndOrderFront:nil];
    [akwin display];
    NXPing();
    [akview getBounds:&r];
    *w = (int)r.size.width;
    *h = (int)r.size.height;
    stage("ui_init: done");
    return 1;
}

void ui_set_title(const char *title) { [akwin setTitle:title]; }
void ui_focus_game(void) { [akwin makeKeyWindow]; }
void ui_beep(void) { NXBeep(); }

void ui_shutdown(void)
{
    if (akwin) {
	[akwin orderOut:nil];
	NXPing();
    }
}

void ui_screen_size(int *w, int *h)
{
    NXSize s;

    need_app();
    [NXApp getScreenSize:&s];
    *w = (int)s.width;
    *h = (int)s.height;
}

/* the bundle is dealt with in unixmain.c, as on OPENSTEP */
const char *ui_bundle_playground(void) { return 0; }

/* A sound file (.snd) of the options file's SOUND= lines: the sound library
   plays it in the background.  It has no volume of its own. */
void ui_play_sound(const char *path, int volume)
{
    if (volume > 0) (void)SNDPlaySoundfile((char *)path, 0);
}

/* ---- the fonts ---- */

#define DEFAULT_SIZE 12

static int is_fixed(Font *f)
{
    float d = [f getWidthOf:"MMMMMMMMMM"] - [f getWidthOf:"iiiiiiiiii"];

    return d < 0.5 && d > -0.5;
}

/* a full name ("Courier-Bold") or that of a family ("Courier") */
static Font *find_font(const char *name, float size)
{
    id fm = [FontManager new];
    char **all = [fm availableFonts], **p;
    Font *f = nil;
    int there = 0;

    /* asking for a font there is not makes the kit complain on the console */
    for (p = all; p && *p; p++)
	if (!strcmp(*p, name)) there = 1;
    if (all) free(all);
    if (there) f = [Font newFont:name size:size matrix:NX_IDENTITYMATRIX];
    if (!f) f = [fm findFont:name traits:0 weight:5 size:size];
    return (f && is_fixed(f)) ? f : nil;
}

int ui_set_font(int slot, const char *name, int size, int *used)
{
    struct akfont *f;
    Font *nf = nil;
    NXFontMetrics *fm;
    float w, ps;
    int ok = 1;

    need_app();
    if (slot != UIF_MAP) slot = UIF_TEXT;
    f = &fonts[slot];
    if (size <= 0) size = DEFAULT_SIZE;
    if (name && *name) {
	nf = find_font(name, (float)size);
	if (!nf) ok = 0;
    }
    if (!nf) nf = [Font userFixedPitchFontOfSize:(float)size matrix:NX_IDENTITYMATRIX];
    if (!nf || !is_fixed(nf))
	nf = [Font newFont:"Courier" size:(float)size matrix:NX_IDENTITYMATRIX];
    if (nf) f->font = nf;	/* fonts are shared and never freed */
    w = [f->font getWidthOf:"M"];
    f->w = (float)((int)(w + 0.01));
    f->cellx = f->w - w;
    fm = [f->font metrics];
    ps = [f->font pointSize];
    f->h = (float)((int)((fm->fontBBox[3] - fm->fontBBox[1]) * ps + 0.99));
    f->asc = -fm->fontBBox[1] * ps;
    if (f->w < 4) f->w = 8;
    if (f->h < 8) f->h = 16;
    cur_font_ok = 0;
    if (used) *used = size;
    return ok;
}

static void make_fonts(void)
{
    if (!fonts[UIF_TEXT].font) (void)ui_set_font(UIF_TEXT, 0, 0, 0);
    if (!fonts[UIF_MAP].font) (void)ui_set_font(UIF_MAP, 0, 0, 0);
}

void ui_font_metrics(int slot, int *cw, int *ch)
{
    make_fonts();
    *cw = (int)fonts[slot].w;
    *ch = (int)fonts[slot].h;
}

/* The system's Font panel, for one of the two fonts; what is chosen in it
   comes to -changeFont: of the view or of the delegate. */
static int panel_font = UIF_TEXT;

static void show_font_panel(int slot)
{
    static int registered = 0;
    id fm = [FontManager new];

    make_fonts();
    panel_font = slot;
    if (!registered) {
	registered = 1;
	ui_register_panel([fm getFontPanel:YES]);
    }
    [fm setSelFont:fonts[slot].font isMultiple:NO];
    [fm orderFrontFontPanel:nil];
}

static void font_chosen(id sender)
{
    static int told = 0;
    const char *what = (panel_font == UIF_MAP) ? "map" : "text";
    Font *f = [sender convertFont:fonts[panel_font].font];
    char opt[200];

    if (!f) return;
    if (!is_fixed(f)) {
	if (told) NXBeep();
	else {
	    told = 1;
	    NXRunAlertPanel("Font", "%s", "OK", NULL, NULL,
		"The game needs a font whose letters are all equally wide, such as Courier.");
	}
	return;
    }
    if (strlen([f name]) > 150) return;
    sprintf(opt, "font_%s:%s", what, [f name]);
    ak_option_apply(opt);
    sprintf(opt, "font_size_%s:%d", what, (int)([f pointSize] + 0.5));
    ak_option_apply(opt);
}

/* ---- the event loop ---- */

static double now(void)
{
    struct timeval tv;

    gettimeofday(&tv, (struct timezone *)0);
    return tv.tv_sec + tv.tv_usec / 1000000.0;
}

static int next_event(struct ui_event *ev, int timeout_ms)
{
    double until = 0.0, wait = NX_FOREVER;
    NXEvent *e;

    if (take_event(ev)) return 1;
    if (timeout_ms >= 0) until = now() + timeout_ms / 1000.0;
    for (;;) {
	if (timeout_ms >= 0) {
	    wait = until - now();
	    if (wait < 0.0) wait = 0.0;
	}
	e = [NXApp getNextEvent:NX_ALLEVENTS waitFor:wait threshold:NX_BASETHRESHOLD];
	if (!e) {
	    if (timeout_ms >= 0) return 0;
	    continue;
	}
	if (e->type == NX_KEYDOWN && !(e->flags & NX_COMMANDMASK)) {
	    id kw = [NXApp findWindow:e->window];

	    if (kw != nil && kw != akwin && is_panel_window(kw))
		[NXApp sendEvent:e];
	    else {
		/* the game's window, or a menu that took the keyboard */
		if (kw != akwin) [akwin makeKeyWindow];
		if (key_from_event(e, ev)) return 1;
	    }
	} else
	    [NXApp sendEvent:e];	/* clicks come back through the view */
	if (take_event(ev)) return 1;
	if (timeout_ms == 0) return 0;
    }
}

/* JADEHACK_AKTRACE=2 lists the events the game gets on stderr */
int ui_next_event(struct ui_event *ev, int timeout_ms)
{
    static int trace = -1;
    int r;

    if (trace < 0) {
	const char *t = getenv("JADEHACK_AKTRACE");
	trace = (t && atoi(t) >= 2) ? 1 : 0;
    }
    r = next_event(ev, timeout_ms);
    if (trace && r)
	fprintf(stderr, "appkit: event %d key %d at %d,%d%s%s\n", ev->type, ev->key,
		ev->x, ev->y, ev->meta ? " meta" : "", ev->repeat ? " repeat" : "");
    return r;
}

void ui_flush(void)
{
    struct dirty d[NDIRTY];
    NXRect b, r;
    int i, n = ndirty;

    if (!akview || !n) {
	DPSFlush();
	return;
    }
    for (i = 0; i < n; i++) d[i] = dirty[i];
    ndirty = 0;
    [akview getBounds:&b];
    [akwin disableFlushWindow];
    for (i = 0; i < n; i++) {
	NXSetRect(&r, (float)d[i].x0, b.size.height - d[i].y1,
		  (float)(d[i].x1 - d[i].x0), (float)(d[i].y1 - d[i].y0));
	if (NXIntersectionRect(&b, &r))
	    [akview display:&r :1 :YES];
    }
    [akwin reenableFlushWindow];
    [akwin flushWindow];
    DPSFlush();
}

/* ---- the scroll bars ---- */

int ui_scroller_width(void) { return (int)NX_SCROLLERWIDTH; }

void ui_scroller_callback(void (*cb)(int, int, int)) { scroll_cb = cb; }

void ui_scroller_place(int bar, int x, int y, int len)
{
    NXRect vb, r;
    float w = NX_SCROLLERWIDTH;

    if (!akview || bar < 1 || bar > 3) return;
    if (len <= 0) {
	if (bar_in[bar]) {
	    [bars[bar] removeFromSuperview];
	    bar_in[bar] = 0;
	    ui_invalidate();
	}
	return;
    }
    [akview getBounds:&vb];
    if (bar != 2) NXSetRect(&r, (float)x, vb.size.height - y - len, w, (float)len);
    else NXSetRect(&r, (float)x, vb.size.height - y - w, (float)len, w);
    if (!bars[bar]) {
	/* it is vertical when it is taller than wide */
	bars[bar] = [[Scroller alloc] initFrame:&r];
	[bars[bar] setTarget:akdel];
	[bars[bar] setAction:@selector(scrollAction:)];
	/* the arrows of both at the corner where they meet */
	[bars[bar] setArrowsPosition:(bar != 2) ? NX_SCROLLARROWSMAXEND
						: NX_SCROLLARROWSMINEND];
	[bars[bar] setEnabled:YES];
    } else
	[bars[bar] setFrame:&r];
    if (!bar_in[bar]) {
	[akview addSubview:bars[bar]];
	bar_in[bar] = 1;
    }
    if (bar != 2) ui_invalidate_rect(x, y, (int)w, len);
    else ui_invalidate_rect(x, y, len, (int)w);
}

void ui_scroller_set(int bar, int pos, int range, int page, int total)
{
    float v = 0.0, p = 1.0;

    if (bar < 1 || bar > 3 || !bars[bar]) return;
    if (range > 0) v = (float)pos / (float)range;
    if (total > 0) p = (float)page / (float)total;
    if (v < 0.0) v = 0.0;
    if (v > 1.0) v = 1.0;
    if (p > 1.0) p = 1.0;
    [bars[bar] setFloatValue:v :p];
}

/* ---- drawing ---- */

void ui_fill_rect(int x, int y, int w, int h, unsigned rgb)
{
    int x1 = x + w, y1 = y + h;

    if (!HIT(x, y, w, h)) return;
    /* only the part inside what is being repainted */
    if (x < dx0) x = dx0;
    if (y < dy0) y = dy0;
    if (x1 > dx1) x1 = dx1;
    if (y1 > dy1) y1 = dy1;
    if (x1 <= x || y1 <= y) return;
    set_rgb(rgb);
    PSrectfill((float)x, (float)(curH - y1), (float)(x1 - x), (float)(y1 - y));
}

void ui_frame_rect(int x, int y, int w, int h, unsigned rgb)
{
    ui_fill_rect(x, y, w, 1, rgb);
    ui_fill_rect(x, y + h - 1, w, 1, rgb);
    ui_fill_rect(x, y, 1, h, rgb);
    ui_fill_rect(x + w - 1, y, 1, h, rgb);
}

static void draw_text(int slot, int x, int y, const char *s, int n, unsigned rgb, int bold)
{
    struct akfont *f = &fonts[slot];
    char buf[512];
    float base;

    if (n <= 0) return;
    if (n > (int)sizeof buf - 1) n = (int)sizeof buf - 1;
    make_fonts();
    if (!HIT(x, y, n * (int)f->w + 2, (int)f->h + 2)) return;
    memcpy(buf, s, n);
    buf[n] = 0;
    if (cur_font_ok != slot + 1) {
	[f->font set];
	cur_font_ok = slot + 1;
    }
    set_rgb(rgb);
    base = curH - y - f->h + f->asc;
    PSmoveto((float)x, base);
    PSashow(f->cellx, 0.0, buf);
    if (bold) {
	PSmoveto((float)(x + 1), base);
	PSashow(f->cellx, 0.0, buf);
    }
}

void ui_text(int x, int y, const char *s, int n, unsigned rgb, int bold)
{
    draw_text(UIF_TEXT, x, y, s, n, rgb, bold);
}

void ui_map_char(int x, int y, int ch, unsigned rgb)
{
    char one[2];

    one[0] = (char)ch;
    one[1] = 0;
    draw_text(UIF_MAP, x, y, one, 1, rgb, 0);
}

/* An off-screen picture of cols by rows cells, w by h pixels each, from n of
   them one after the other (RGB), drawn at dw by dh.  Copying a cell out of it
   is one call to the window server, with none of its pixels. */
static id make_sheet(const unsigned char *rgb, int n, int w, int h,
		     int cols, int rows, int dw, int dh)
{
    int aw = cols * w, ah = rows * h, i, y;
    unsigned char *buf, *planes[5];
    NXBitmapImageRep *rep;
    NXImage *img;
    NXSize size;
    NXRect r;

    buf = (unsigned char *)calloc(aw * ah, 3);
    if (!buf) return nil;
    for (i = 0; i < n; i++)
	for (y = 0; y < h; y++)
	    memcpy(buf + (((i / cols) * h + y) * aw + (i % cols) * w) * 3,
		   rgb + (i * h + y) * w * 3, w * 3);
    planes[0] = buf;
    planes[1] = planes[2] = planes[3] = planes[4] = 0;
    rep = [[NXBitmapImageRep alloc] initDataPlanes:planes
					pixelsWide:aw
					pixelsHigh:ah
				     bitsPerSample:8
				   samplesPerPixel:3
					  hasAlpha:NO
					  isPlanar:NO
					colorSpace:NX_RGBColorSpace
				       bytesPerRow:aw * 3
				      bitsPerPixel:24];
    size.width = cols * dw;
    size.height = rows * dh;
    img = [[NXImage alloc] initSize:&size];
    [img useCacheWithDepth:NX_DefaultDepth];
    if ([img lockFocus]) {
	NXSetRect(&r, 0.0, 0.0, size.width, size.height);
	[rep drawIn:&r];
	[img unlockFocus];
    } else {
	[img free];
	img = nil;
    }
    [rep free];
    free(buf);
    cur_rgb_ok = cur_font_ok = 0;	/* lockFocus may have changed them */
    return img;
}

static void sheet_copy(id img, int cx, int cy, int w, int h, int x, int y)
{
    NXRect r;
    NXPoint p;

    NXSetRect(&r, (float)cx, (float)cy, (float)w, (float)h);
    p.x = x;
    p.y = curH - y - h;
    [img composite:NX_COPY fromRect:&r toPoint:&p];
}

/* the tiles, at the size they were last drawn */
#define ATLAS_COLS 32
static id atlas = nil;
static int atlas_size = 0, atlas_rows = 0;

int ui_load_tiles(const unsigned char *rgb, int n, int tw, int th)
{
    tilebytes = rgb;
    ntiles = n;
    tilew = tw;
    tileh = th;
    return rgb != 0 && n > 0;
}

void ui_tile(int index, int x, int y, int size)
{
    if (!tilebytes || index < 0 || index >= ntiles) return;
    if (!HIT(x, y, size, size)) return;
    if (!atlas || atlas_size != size) {
	if (atlas) [atlas free];
	atlas_rows = (ntiles + ATLAS_COLS - 1) / ATLAS_COLS;
	atlas = make_sheet(tilebytes, ntiles, tilew, tileh, ATLAS_COLS, atlas_rows,
			   size, size);
	atlas_size = size;
    }
    if (atlas)
	sheet_copy(atlas, (index % ATLAS_COLS) * size,
		   (atlas_rows - 1 - index / ATLAS_COLS) * size, size, size, x, y);
}

/* the toolbar's and the status area's small pictures, and the tombstone */
#define NSTRIPS 3
static struct icon_strip {
    int n, w, h;
    id image;
} strips[NSTRIPS];

int ui_icons_load(int strip, const unsigned char *rgb, int n, int w, int h)
{
    struct icon_strip *st;

    if (strip < 0 || strip >= NSTRIPS || n < 1 || w < 1 || h < 1) return 0;
    st = &strips[strip];
    st->n = n; st->w = w; st->h = h;
    if (st->image) [st->image free];
    st->image = make_sheet(rgb, n, w, h, n, 1, w, h);
    return st->image != nil;
}

void ui_icon_draw(int strip, int index, int x, int y)
{
    struct icon_strip *st;

    if (strip < 0 || strip >= NSTRIPS) return;
    st = &strips[strip];
    if (!st->image || index < 0 || index >= st->n) return;
    if (!HIT(x, y, st->w, st->h)) return;
    sheet_copy(st->image, index * st->w, 0, st->w, st->h, x, y);
}
