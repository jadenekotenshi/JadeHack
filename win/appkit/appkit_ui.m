/*
 * appkit_ui.m -- the AppKit side of JadeHack's "appkit" window port.
 *
 * Opens one window with one view, turns AppKit events into the small event
 * set of appkit_ui.h, and draws the rectangles, text and tiles that
 * winappkit.c asks for.  Builds for current macOS (12.0 and later), with
 * -DGNUSTEP (set by gnustep-config) for GNUstep (macOS' drawing, OPENSTEP's
 * constant names and scroller calls; see AK_GNUSTEP in appkit_ui.h) and, with
 * -DOPENSTEP, for OPENSTEP 4.2, whose AppKit is older: text is drawn with the
 * PostScript operators and tiles with NSBitmapImageRep, as StepHack does.
 * Lines marked [V] are the ones not yet checked on a real OPENSTEP machine.
 */

#if defined(__NeXT__) && !defined(__APPLE__) && !defined(OPENSTEP)
#define OPENSTEP 1
#endif
#import <Foundation/Foundation.h>
#import <AppKit/AppKit.h>
#ifdef OPENSTEP
#import <AppKit/psops.h>	/* [V] or <dpsclient/psops.h> */
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#ifdef OPENSTEP
#include <errno.h>
#include <fcntl.h>
#include <sys/wait.h>
#endif
#include "appkit_ui.h"

/* ---- names that differ between OPENSTEP and current AppKit ---- */
#if defined(OPENSTEP) || defined(AK_GNUSTEP)	/* GNUstep: the older names are the safe ones */
#define AK_ANYEVENT      NSAnyEventMask
#define AK_KEYDOWN       NSKeyDown
#define AK_KEYUP         NSKeyUp
#define AK_LEFTDOWN      NSLeftMouseDown
#define AK_RIGHTDOWN     NSRightMouseDown
#define AK_FLAG_SHIFT    NSShiftKeyMask
#define AK_FLAG_CTRL     NSControlKeyMask
#define AK_FLAG_ALT      NSAlternateKeyMask
#define AK_FLAG_CMD      NSCommandKeyMask
#define AK_STYLE (NSTitledWindowMask | NSClosableWindowMask | NSMiniaturizableWindowMask | NSResizableWindowMask)
#else
#define AK_ANYEVENT      NSEventMaskAny
#define AK_KEYDOWN       NSEventTypeKeyDown
#define AK_KEYUP         NSEventTypeKeyUp
#define AK_LEFTDOWN      NSEventTypeLeftMouseDown
#define AK_RIGHTDOWN     NSEventTypeRightMouseDown
#define AK_FLAG_SHIFT    NSEventModifierFlagShift
#define AK_FLAG_CTRL     NSEventModifierFlagControl
#define AK_FLAG_ALT      NSEventModifierFlagOption
#define AK_FLAG_CMD      NSEventModifierFlagCommand
#define AK_STYLE (NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable)
#endif

#define EVQ 64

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

@class AKView;
static NSWindow *akwin = nil;
static AKView *akview = nil;
static NSScroller *akvscr = nil, *akhscr = nil;	/* the map's scroll bars */
static NSScroller *akmscr = nil;		/* the message window's (bar 3) */
static int akv_in = 0, akh_in = 0, akm_in = 0;	/* whether they are in the view */
static void (*scroll_cb)(int, int, int) = NULL;
/* The game places text on a grid of whole-pixel cells (the cell width given
   to the game), but a font's real advance is seldom a whole number of pixels
   (OPENSTEP's 12 point Courier is 7.2, the game's cell 7), so a run of
   characters drifts away from the grid and the next run, which starts on the
   grid, lands on top of its last character ("HP:" and the digits after it).
   Each glyph is therefore spaced out (or in) to the grid's cell width. */
struct akfont {
    NSFont *norm, *bold;
    float w, h, asc;		/* the cell, and the baseline in it */
    float cellx;		/* OPENSTEP: extra width of a glyph, usually <= 0 */
    float kern_n, kern_b;	/* elsewhere: the same, normal and bold */
};
static struct akfont fonts[2];	/* UIF_TEXT and UIF_MAP */
static int curH = 0;			/* height of the view while painting */
static int painting = 0;
/* the part of the view being repainted (top-left points, x1/y1 exclusive):
   drawing outside it is skipped, which is what keeps a slow machine usable */
static int dx0 = 0, dy0 = 0, dx1 = 0x7fffffff, dy1 = 0x7fffffff;
#define HIT(x, y, w, h) ((x) < dx1 && (x) + (w) > dx0 && (y) < dy1 && (y) + (h) > dy0)
static id *tilereps = NULL;		/* lazily made NSBitmapImageRep per tile */
static const unsigned char *tilebytes = NULL;
static int ntiles = 0, tilew = 16, tileh = 16;

static NSColor *rgbcolor(unsigned rgb)
{
    return [NSColor colorWithCalibratedRed:((rgb >> 16) & 255) / 255.0
				     green:((rgb >> 8) & 255) / 255.0
				      blue:(rgb & 255) / 255.0
				     alpha:1.0];
}

/* The colour and font last set while painting, so that a run of draws in one
   does not set them again (each set is a message, an object made and a call
   to the window server, which is felt on a 68k).  Forgotten at the start of
   every paint. */
static unsigned cur_rgb = 0;
static int cur_rgb_ok = 0;
static int cur_font_ok = 0;	/* 0, or 1 + the number of the font */

static void set_rgb(unsigned rgb)
{
    if (cur_rgb_ok && cur_rgb == rgb) return;
    cur_rgb = rgb;
    cur_rgb_ok = 1;
#ifdef OPENSTEP
    PSsetrgbcolor(((rgb >> 16) & 255) / 255.0, ((rgb >> 8) & 255) / 255.0,
		  (rgb & 255) / 255.0);
#else
    [rgbcolor(rgb) set];
#endif
}

/* The game learns of a new size here.  AppKit calls -setFrameSize: on the
   view for a resize, GNUstep's window sends -windowDidResize: to its delegate
   and may not call -setFrameSize:, so both come here; a size already known is
   not told again. */
static int last_vw = -1, last_vh = -1;

static void ak_view_resized(int w, int h)
{
    if (w == last_vw && h == last_vh) return;
    last_vw = w;
    last_vh = h;
    core_resized(w, h);
    post_event(UIEV_REDRAW, 0, 0, 0, 0);
}

/* ---- the view ---- */
@interface AKView : NSView
@end

static void font_chosen(id sender);

@implementation AKView
- (BOOL)isOpaque { return YES; }
- (void)changeFont:(id)sender { font_chosen(sender); }
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent *)e { return YES; }
#ifndef OPENSTEP
- (void)scrollWheel:(NSEvent *)e
{
    NSPoint wp = [e locationInWindow];
    float d = [e deltaY];
    int lines = (int)d;

    if (lines == 0 && d != 0.0) lines = d > 0 ? 1 : -1;
    if (lines != 0)
	post_event(UIEV_WHEEL, lines, (int)wp.x, (int)([self bounds].size.height - wp.y), 0);
}
#endif
- (void)drawRect:(NSRect)r
{
    NSRect b = [self bounds];
    curH = (int)b.size.height;
    dx0 = (int)r.origin.x - 1;
    dx1 = (int)(r.origin.x + r.size.width) + 2;
    dy0 = curH - (int)(r.origin.y + r.size.height) - 1;
    dy1 = curH - (int)r.origin.y + 2;
    painting = 1;
    cur_rgb_ok = cur_font_ok = 0;
#ifndef OPENSTEP
    [[NSGraphicsContext currentContext] setImageInterpolation:NSImageInterpolationNone];
#endif
    core_paint((int)b.size.width, curH);
    painting = 0;
    dx0 = dy0 = 0;
    dx1 = dy1 = 0x7fffffff;
}
- (void)setFrameSize:(NSSize)s
{
    [super setFrameSize:s];
    ak_view_resized((int)s.width, (int)s.height);
}
@end

/* the About window: the same picture as the start-up splash, in a view of its own */
@interface AKSplashView : NSView
@end

@implementation AKSplashView
- (BOOL)isOpaque { return YES; }
- (void)drawRect:(NSRect)r
{
    NSRect b = [self bounds];
    curH = (int)b.size.height;
    dx0 = (int)r.origin.x - 1;
    dx1 = (int)(r.origin.x + r.size.width) + 2;
    dy0 = curH - (int)(r.origin.y + r.size.height) - 1;
    dy1 = curH - (int)r.origin.y + 2;
    painting = 1;
    cur_rgb_ok = cur_font_ok = 0;
#ifndef OPENSTEP
    [[NSGraphicsContext currentContext] setImageInterpolation:NSImageInterpolationNone];
#endif
    core_paint_splash((int)b.size.width, curH);
    painting = 0;
    dx0 = dy0 = 0;
    dx1 = dy1 = 0x7fffffff;
}
@end

static NSWindow *aboutwin = nil;

void panel_about(void)
{
    if (!aboutwin) {
	aboutwin = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 640, 380)
					       styleMask:(NSTitledWindowMask | NSClosableWindowMask)
						 backing:NSBackingStoreBuffered
						   defer:NO];
	[aboutwin setReleasedWhenClosed:NO];
	ui_register_panel(aboutwin);
	[aboutwin setTitle:@"About JadeHack"];
	[aboutwin setContentView:[[[AKSplashView alloc] initWithFrame:NSMakeRect(0, 0, 640, 380)] autorelease]];
	[aboutwin center];
    }
    [aboutwin makeKeyAndOrderFront:nil];
}

/* ---- application and window delegate (menu actions) ---- */
#if defined(OPENSTEP) || defined(AK_GNUSTEP)
/* OPENSTEP's delegate protocols are informal: no protocol list (and older
   GNUstep has no NSApplicationDelegate / NSWindowDelegate to adopt) */
@interface AKDelegate : NSObject
#else
@interface AKDelegate : NSObject <NSApplicationDelegate, NSWindowDelegate>
#endif
- (BOOL)windowShouldClose:(id)sender;
- (void)windowDidResize:(NSNotification *)note;
- (void)quitAction:(id)sender;
- (void)scaleAction:(id)sender;
- (void)optionsAction:(id)sender;
- (void)helpAction:(id)sender;
- (void)controlsAction:(id)sender;
- (void)scoresAction:(id)sender;
- (void)endingsAction:(id)sender;
- (void)macroAction:(id)sender;
- (void)toolbarAction:(id)sender;
- (void)fontSizeAction:(id)sender;
- (void)fontPanelAction:(id)sender;
- (void)changeFont:(id)sender;
- (void)aboutAction:(id)sender;
- (void)scrollAction:(id)sender;
@end

static void menu_macro(int tag);
static void show_font_panel(int slot);

@implementation AKDelegate
- (BOOL)windowShouldClose:(id)sender { post_event(UIEV_QUIT, 0, 0, 0, 0); return NO; }
- (void)windowDidResize:(NSNotification *)note
{
    NSRect b;

    if ([note object] != akwin || !akview) return;
    b = [akview bounds];
    ak_view_resized((int)b.size.width, (int)b.size.height);
}
- (BOOL)applicationShouldTerminate:(id)sender { post_event(UIEV_QUIT, 0, 0, 0, 0); return NO; }
- (void)quitAction:(id)sender { post_event(UIEV_QUIT, 0, 0, 0, 0); }
- (void)scaleAction:(id)sender { post_event(UIEV_SCALE, (int)[sender tag], 0, 0, 0); }
- (void)optionsAction:(id)sender { panel_options(); }
- (void)helpAction:(id)sender { panel_help(); }
- (void)controlsAction:(id)sender { panel_controls(); }
- (void)scoresAction:(id)sender { panel_scores(); }
- (void)endingsAction:(id)sender { panel_endings(); }
- (void)macroAction:(id)sender { menu_macro([sender tag]); }
- (void)toolbarAction:(id)sender { ak_option_apply(ak_toolbar_shown() ? "!toolbar" : "toolbar"); }
- (void)fontSizeAction:(id)sender { post_event(UIEV_FONT, (int)[sender tag], 0, 0, 0); }
- (void)fontPanelAction:(id)sender { show_font_panel((int)[sender tag]); }
- (void)changeFont:(id)sender { font_chosen(sender); }
- (void)aboutAction:(id)sender { panel_about(); }
- (void)scrollAction:(id)sender
{
    int bar = (sender == akhscr) ? 2 : (sender == akmscr) ? 3 : 1, part;
    float f;

    if (!scroll_cb) return;
    switch ([sender hitPart]) {
    case NSScrollerDecrementLine: part = UISB_LINE_BACK; break;
    case NSScrollerIncrementLine: part = UISB_LINE_FWD; break;
    case NSScrollerDecrementPage: part = UISB_PAGE_BACK; break;
    case NSScrollerIncrementPage: part = UISB_PAGE_FWD; break;
    case NSScrollerKnob: case NSScrollerKnobSlot: part = UISB_KNOB; break;
    default: return;
    }
    f = [sender floatValue];
    scroll_cb(bar, part, (int)(f * 1000.0 + 0.5));
}
@end

static AKDelegate *akdel = nil;

/* The game menus of the Qt interface (Gear, Action, Magic, Info, and parts of
   Game and Help): each item types the keys of a command into the game, as if
   they were typed in the window.  A "?" after the command letter asks for the
   list of things to use it on.  The text after the name is the key, for
   people who want to learn it: ^ is Control, M- is Alt (or Option).  The
   menus can be torn off where the toolkit has that (OPENSTEP, GNUstep). */
enum { MG_GAME, MG_GEAR, MG_ACTION, MG_MAGIC, MG_INFO, MG_HELP, MG_COUNT };

static const struct macro_item {
    int menu;
    const char *title;		/* 0 for a separator */
    const char *keys;
} macro_items[] = {
    { MG_GAME, 0, 0 },
    { MG_GAME, "Version (v)", "v" },
    { MG_GAME, "Compilation info (M-v)", "\366" },
    { MG_GAME, "History (V)", "V" },
    { MG_GAME, "Redraw (^R)", "\022" },
    { MG_GAME, "Options as a list (O)", "O" },

    { MG_GEAR, "Take off all armor and accessories (A)", "A" },
    { MG_GEAR, 0, 0 },
    { MG_GEAR, "Wield weapon (w)", "w" },
    { MG_GEAR, "Exchange weapons (x)", "x" },
    { MG_GEAR, "Two weapon combat (X)", "X" },
    { MG_GEAR, "Load quiver (Q)", "Q" },
    { MG_GEAR, 0, 0 },
    { MG_GEAR, "Wear armor (W)", "W" },
    { MG_GEAR, "Take off armor (T)", "T" },
    { MG_GEAR, 0, 0 },
    { MG_GEAR, "Put on non-armor (P)", "P" },
    { MG_GEAR, "Remove non-armor (R)", "R" },

    { MG_ACTION, "Again (^A)", "\001" },
    { MG_ACTION, 0, 0 },
    { MG_ACTION, "Apply (a)", "a?" },
    { MG_ACTION, "Chat (M-c)", "\343" },
    { MG_ACTION, "Close door (c)", "c" },
    { MG_ACTION, "Down (>)", ">" },
    { MG_ACTION, "Drop many (D)", "D" },
    { MG_ACTION, "Drop (d)", "d?" },
    { MG_ACTION, "Eat (e)", "e?" },
    { MG_ACTION, "Engrave (E)", "E" },
    { MG_ACTION, "Fight (F)", "F" },
    { MG_ACTION, "Fire from quiver (f)", "f" },
    { MG_ACTION, "Force (M-f)", "\346" },
    { MG_ACTION, "Get (,)", "," },
    { MG_ACTION, "Jump (M-j)", "\352" },
    { MG_ACTION, "Kick (^D)", "\004" },
    { MG_ACTION, "Loot (M-l)", "\354" },
    { MG_ACTION, "Open door (o)", "o" },
    { MG_ACTION, "Pay (p)", "p" },
    { MG_ACTION, "Rest (.)", "." },
    { MG_ACTION, "Ride (#ride)", "#ride\n" },
    { MG_ACTION, "Search (s)", "s" },
    { MG_ACTION, "Sit (M-s)", "\363" },
    { MG_ACTION, "Throw (t)", "t" },
    { MG_ACTION, "Untrap (#untrap)", "#untrap\n" },
    { MG_ACTION, "Up (<)", "<" },
    { MG_ACTION, "Wipe face (M-w)", "\367" },

    { MG_MAGIC, "Quaff potion (q)", "q?" },
    { MG_MAGIC, "Read scroll or book (r)", "r?" },
    { MG_MAGIC, "Zap wand (z)", "z?" },
    { MG_MAGIC, "Cast spell (Z)", "Z" },
    { MG_MAGIC, "Dip (M-d)", "\344" },
    { MG_MAGIC, "Rub (M-r)", "\362" },
    { MG_MAGIC, "Invoke (M-i)", "\351" },
    { MG_MAGIC, 0, 0 },
    { MG_MAGIC, "Offer (M-o)", "\357" },
    { MG_MAGIC, "Pray (M-p)", "\360" },
    { MG_MAGIC, 0, 0 },
    { MG_MAGIC, "Teleport (^T)", "\024" },
    { MG_MAGIC, "Monster action (M-m)", "\355" },
    { MG_MAGIC, "Turn undead (M-t)", "\364" },

    { MG_INFO, "Inventory (i)", "i" },
    { MG_INFO, "Conduct (#conduct)", "#conduct\n" },
    { MG_INFO, "Discoveries (\\)", "\\" },
    { MG_INFO, "List and reorder spells (+)", "+" },
    { MG_INFO, "Adjust letters (M-a)", "\341" },
    { MG_INFO, 0, 0 },
    { MG_INFO, "Name object (M-n)", "\356y?" },
    { MG_INFO, "Name object type (M-n)", "\356n?" },
    { MG_INFO, "Name creature (C)", "C" },
    { MG_INFO, 0, 0 },
    { MG_INFO, "Attributes (^X)", "\030" },
    { MG_INFO, "Dungeon overview (#overview)", "#overview\n" },
    { MG_INFO, "Skills and qualifications (M-e)", "\345" },

    { MG_HELP, 0, 0 },
    { MG_HELP, "Game help (?)", "?" },
    { MG_HELP, 0, 0 },
    { MG_HELP, "What is here (:)", ":" },
    { MG_HELP, "What is there (;)", ";" },
    { MG_HELP, "What is... (/)", "/y" }
};
#define N_MACRO (sizeof macro_items / sizeof macro_items[0])

/* the item with this tag was chosen: type its keys */
static void menu_macro(int tag)
{
    const unsigned char *k;

    if (tag < 0 || tag >= (int) N_MACRO || !macro_items[tag].keys) return;
    for (k = (const unsigned char *) macro_items[tag].keys; *k; k++)
	post_event(UIEV_KEY, *k, 0, 0, 0);
}

/* NSMenuItem is a protocol on OPENSTEP, a class now: id covers both, and
   addItemWithTitle:action:keyEquivalent: and setSubmenu:forItem: exist in both */
static id add_item(NSMenu *m, NSString *title, SEL act, NSString *key, int tag)
{
    id it = [m addItemWithTitle:title action:act keyEquivalent:key];
    [it setTarget:akdel];
    [it setTag:tag];
    return it;
}

/* a line between groups of items; OPENSTEP's menus have no such item */
static void add_separator(NSMenu *m)
{
#ifndef OPENSTEP
    [m addItem:[NSMenuItem separatorItem]];
#endif
}

/* view menu: tile size, fonts */
static void view_menu(NSMenu *main)
{
    id top;
    NSMenu *sub;

    top = [main addItemWithTitle:@"View" action:NULL keyEquivalent:@""];
    sub = [[NSMenu alloc] initWithTitle:@"View"];
    add_item(sub, @"Automatic tile size", @selector(scaleAction:), @"0", 0);
    add_item(sub, @"Tiles 1x", @selector(scaleAction:), @"1", 1);
    add_item(sub, @"Tiles 2x", @selector(scaleAction:), @"2", 2);
    add_item(sub, @"Tiles 3x", @selector(scaleAction:), @"3", 3);
    add_item(sub, @"Fit the map to the window", @selector(scaleAction:), @"4", -1);
    add_separator(sub);
    add_item(sub, @"Larger text", @selector(fontSizeAction:), @"+", 1);
    add_item(sub, @"Smaller text", @selector(fontSizeAction:), @"-", -1);
    add_item(sub, @"Usual text size", @selector(fontSizeAction:), @"", 0);
    add_item(sub, @"Text font...", @selector(fontPanelAction:), @"t", UIF_TEXT);
    add_item(sub, @"Font of the ASCII map...", @selector(fontPanelAction:), @"", UIF_MAP);
    add_separator(sub);
    add_item(sub, @"Show or hide the toolbar", @selector(toolbarAction:), @"", 0);
    [main setSubmenu:sub forItem:top];
#ifndef OPENSTEP
    [sub release];	/* OPENSTEP: keep it, the menu lives as long as the app */
#endif
}

static void build_menus(void)
{
    NSMenu *main = [[NSMenu alloc] initWithTitle:@"MainMenu"];
    id top;
    NSMenu *sub;

    /* application menu */
    top = [main addItemWithTitle:@"JadeHack" action:NULL keyEquivalent:@""];
    sub = [[NSMenu alloc] initWithTitle:@"JadeHack"];
    add_item(sub, @"About JadeHack", @selector(aboutAction:), @"", 0);
    add_item(sub, @"Save and Quit JadeHack", @selector(quitAction:), @"q", 0);
    [main setSubmenu:sub forItem:top];
#ifndef OPENSTEP
    [sub release];	/* OPENSTEP: keep it, the menu lives as long as the app */
#endif

    /* the game menus: the windows made of controls, then the Qt interface's
       menus; each is a pair (the menu, its item in the menu bar) */
    {
	static const char *const names[MG_COUNT] =
	    { "Game", "Gear", "Action", "Magic", "Info", "Help" };
	NSMenu *gm[MG_COUNT];
	id gtop[MG_COUNT];
	int g;
	unsigned int n;

	for (g = 0; g < MG_COUNT; g++) {
	    gm[g] = [[NSMenu alloc] initWithTitle:
			[NSString stringWithCString:names[g]]];
	}
	add_item(gm[MG_GAME], @"Options...", @selector(optionsAction:), @"o", 0);
	add_item(gm[MG_GAME], @"Controls", @selector(controlsAction:), @"k", 0);
	add_item(gm[MG_GAME], @"Scores...", @selector(scoresAction:), @"", 0);
	add_item(gm[MG_GAME], @"Endings...", @selector(endingsAction:), @"", 0);
	add_item(gm[MG_HELP], @"JadeHack Help", @selector(helpAction:), @"?", 0);
	for (n = 0; n < N_MACRO; n++) {
	    if (macro_items[n].title)
		add_item(gm[macro_items[n].menu],
			 [NSString stringWithCString:macro_items[n].title],
			 @selector(macroAction:), @"", (int) n);
	    else
		add_separator(gm[macro_items[n].menu]);
	}
	/* in the bar: Game, Gear, Action, Magic, Info, then View (below), Help */
	for (g = MG_GAME; g < MG_HELP; g++) {
	    gtop[g] = [main addItemWithTitle:[NSString stringWithCString:names[g]]
				      action:NULL keyEquivalent:@""];
	    [main setSubmenu:gm[g] forItem:gtop[g]];
#ifndef OPENSTEP
	    [gm[g] release];	/* OPENSTEP: keep it, the menu lives as long as the app */
#endif
	}
	view_menu(main);
	gtop[MG_HELP] = [main addItemWithTitle:@"Help" action:NULL keyEquivalent:@""];
	[main setSubmenu:gm[MG_HELP] forItem:gtop[MG_HELP]];
#ifndef OPENSTEP
	[gm[MG_HELP] release];
#endif
    }

    [NSApp setMainMenu:main];
#ifndef OPENSTEP
    [main release];
#endif
}

/* ---- ui_* ---- */

int ui_init(int *argc, char **argv, int *w, int *h)
{
    NSRect r;
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];

    (void)pool;
    stage("ui_init: start");
    [NSApplication sharedApplication];
    stage("ui_init: NSApplication made");
    akdel = [[AKDelegate alloc] init];
    [NSApp setDelegate:akdel];
#ifndef OPENSTEP
#ifndef AK_GNUSTEP
    [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
#endif
#endif
    stage("ui_init: delegate set");
    build_menus();
    stage("ui_init: menus built");

    r = NSMakeRect(60, 60, *w, *h);
    akwin = [[NSWindow alloc] initWithContentRect:r styleMask:AK_STYLE
					  backing:NSBackingStoreBuffered defer:NO];
    if (!akwin) return 0;
    stage("ui_init: window made");
    akview = [[AKView alloc] initWithFrame:NSMakeRect(0, 0, *w, *h)];
    stage("ui_init: view made");
    [akwin setContentView:akview];
    [akwin setDelegate:akdel];
    [akwin setTitle:@"JadeHack"];
    [akwin setReleasedWhenClosed:NO];
#ifndef OPENSTEP
    [akwin setMinSize:NSMakeSize(640, 480)];
#endif
    [akwin makeFirstResponder:akview];
    stage("ui_init: window set up");
    [akwin makeKeyAndOrderFront:nil];
    stage("ui_init: window shown");
#ifndef OPENSTEP
    [NSApp activateIgnoringOtherApps:YES];
    [NSApp finishLaunching];
#endif
    {
	NSRect b = [akview bounds];
	*w = (int)b.size.width;
	*h = (int)b.size.height;
    }
    stage("ui_init: done");
    return 1;
}

void ui_set_title(const char *title)
{
    if (akwin) [akwin setTitle:[NSString stringWithCString:title]];
}

/* ---- the fonts: one for the text, one for the map in ASCII ---- */

/* (GNUstep's widthOfString: is that of the ink, not how far the pen moves) */
static float text_width(NSFont *f, NSString *str)
{
#ifdef OPENSTEP
    return (float)[f widthOfString:str];
#else
    return (float)[str sizeWithAttributes:
	[NSDictionary dictionaryWithObject:f forKey:NSFontAttributeName]].width;
#endif
}

/* everything is placed on a grid, so only a font with all its letters equally
   wide will do */
static int is_fixed(NSFont *f)
{
    float d = text_width(f, @"MMMMMMMMMM") - text_width(f, @"iiiiiiiiii");

    return d < 0.5 && d > -0.5;
}

/* the font of that name, a full name ("Courier-Bold") or that of a family
   ("Courier"), or nil if there is none or it is not a fixed-width one */
static NSFont *find_font(const char *name, float size)
{
    NSString *nm = [NSString stringWithCString:name];
    NSFont *f = [NSFont fontWithName:nm size:size];

    if (!f)
	f = [[NSFontManager sharedFontManager] fontWithFamily:nm traits:0
						       weight:5 size:size];
    return (f && is_fixed(f)) ? f : nil;
}

#ifdef OPENSTEP
#define DEFAULT_SIZE 12
#define DEFAULT_FONT @"Courier"
#else
#define DEFAULT_SIZE 13
#define DEFAULT_FONT @"Menlo"
#endif

int ui_set_font(int slot, const char *name, int size, int *used)
{
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
    struct akfont *f;
    NSFont *nf = nil;
    int ok = 1;

    if (slot != UIF_MAP) slot = UIF_TEXT;
    f = &fonts[slot];
    if (size <= 0) size = DEFAULT_SIZE;
    if (name && *name) {
	nf = find_font(name, (float)size);
	if (!nf) ok = 0;
    }
    if (!nf) nf = [NSFont userFixedPitchFontOfSize:(float)size];
    if (!nf) nf = [NSFont fontWithName:DEFAULT_FONT size:(float)size];
    if (nf) {
	[nf retain];
	if (f->bold && f->bold != f->norm) [f->bold release];
	if (f->norm) [f->norm release];
	f->norm = f->bold = nf;
    }
#ifdef OPENSTEP
    {
	NSRect bb = [f->norm boundingRectForFont];
	float w = text_width(f->norm, @"M");	/* [V] */

	f->w = (float)((int)w);
	f->cellx = f->w - w;	/* the game's cell is the whole pixels */
	f->h = (float)((int)(bb.size.height + 0.99));
	f->asc = -bb.origin.y;
	/* PSshow wants the baseline: it is measured from the cell bottom */
    }
#else
    f->bold = [[NSFontManager sharedFontManager] convertFont:f->norm
						 toHaveTrait:NSBoldFontMask];
    if (!f->bold) f->bold = f->norm;
    if (f->bold != f->norm) [f->bold retain];
    {
	float wn = text_width(f->norm, @"MMMMMMMMMM") / 10.0;
	float wb = text_width(f->bold, @"MMMMMMMMMM") / 10.0;

	f->w = (float)ceil(wn - 0.01);
	f->kern_n = f->w - wn;
	f->kern_b = f->w - wb;
	f->h = (float)ceil([f->norm ascender] - [f->norm descender]
			   + [f->norm leading]);
	f->asc = (float)ceil([f->norm ascender]);
    }
#endif
    if (f->w < 4) f->w = 8;
    if (f->h < 8) f->h = 16;
    cur_font_ok = 0;
    if (used) *used = size;
    [pool release];
    return ok;
}

static void make_fonts(void)
{
    if (!fonts[UIF_TEXT].norm) (void)ui_set_font(UIF_TEXT, NULL, 0, NULL);
    if (!fonts[UIF_MAP].norm) (void)ui_set_font(UIF_MAP, NULL, 0, NULL);
}

void ui_font_metrics(int slot, int *cw, int *ch)
{
    make_fonts();
    *cw = (int)fonts[slot].w;
    *ch = (int)fonts[slot].h;
}

/* The system's Font panel, for one of the two fonts.  What is chosen in it
   comes to -changeFont:, of the game's view or of the application's delegate,
   whichever window is the main one. */
static int panel_font = UIF_TEXT;

static void show_font_panel(int slot)
{
    static int registered = 0;
    NSFontManager *fm = [NSFontManager sharedFontManager];

    make_fonts();
    panel_font = slot;
    if (!registered) {
	registered = 1;
	ui_register_panel([fm fontPanel:YES]);
    }
    [fm setSelectedFont:fonts[slot].norm isMultiple:NO];
    [fm orderFrontFontPanel:nil];
}

static void font_chosen(id sender)
{
    static int told = 0;
    const char *what = (panel_font == UIF_MAP) ? "map" : "text";
    NSFont *f = [sender convertFont:fonts[panel_font].norm];
    char opt[200];

    if (!f) return;
    if (!is_fixed(f)) {
	if (told) NSBeep();
	else {
	    told = 1;
	    NSRunAlertPanel(@"Font", @"%@", @"OK", nil, nil,
		@"The game needs a font whose letters are all equally wide, such as Courier.");
	}
	return;
    }
    if (strlen([[f fontName] cString]) > 150) return;
    sprintf(opt, "font_%s:%s", what, [[f fontName] cString]);
    ak_option_apply(opt);
    sprintf(opt, "font_size_%s:%d", what, (int)([f pointSize] + 0.5));
    ak_option_apply(opt);
}

void ui_screen_size(int *w, int *h)
{
    NSRect f;
    [NSApplication sharedApplication];
#if defined(OPENSTEP) || defined(AK_GNUSTEP)
    f = [[NSScreen mainScreen] frame];
#else
    f = [[NSScreen mainScreen] visibleFrame];
#endif
    *w = (int)f.size.width;
    *h = (int)f.size.height;
}

int ui_load_tiles(const unsigned char *rgb, int n, int tw, int th)
{
    tilebytes = rgb;
    ntiles = n;
    tilew = tw;
    tileh = th;
    tilereps = (id *)calloc((size_t)n, sizeof(id));
    return tilereps != NULL;
}

void ui_flush(void)
{
    if (!akview) return;
    [akview displayIfNeeded];		/* only what was invalidated */
    [akwin flushWindow];
}

void ui_invalidate(void)
{
    if (akview) [akview setNeedsDisplay:YES];
}

void ui_invalidate_rect(int x, int y, int w, int h)
{
    NSRect vb;

    if (!akview) return;
    vb = [akview bounds];
    [akview setNeedsDisplayInRect:NSMakeRect(x - 1, (int)vb.size.height - y - h - 1,
					     w + 2, h + 2)];
}

/* Auto-repeat.  AppKit says so with isARepeat; GNUstep does not (its repeats
   are plain key presses with no release between them), so a key pressed again
   while the last press of it has had no release, and within a second, counts
   as one too. */
static int held_valid = 0;
static unichar held_c = 0;
static double held_t = 0;

static int is_repeat(NSEvent *e, unichar c)
{
    double now = (double)[e timestamp];
    int rep = [e isARepeat] ? 1 : 0;

    if (!rep && held_valid && held_c == c && now - held_t >= 0 && now - held_t < 1.0)
	rep = 1;
    held_valid = 1;
    held_c = c;
    held_t = now;
    return rep;
}

/* translate a key event; returns 1 if it yields a UIEV_KEY */
static int key_from_event(NSEvent *e, struct ui_event *ev)
{
    NSString *chars = [e characters];
    unsigned flags = (unsigned)[e modifierFlags];
    unichar c;

    if ([chars length] == 0) return 0;
    c = [chars characterAtIndex:0];
    memset(ev, 0, sizeof *ev);
    ev->type = UIEV_KEY;
    ev->shift = (flags & AK_FLAG_SHIFT) != 0;
    ev->ctrl = (flags & AK_FLAG_CTRL) != 0;
    if (flags & AK_FLAG_ALT) {
	NSString *plain = [e charactersIgnoringModifiers];
	if ([plain length] > 0) {
	    c = [plain characterAtIndex:0];
	    ev->meta = 1;
	}
    }
    ev->repeat = is_repeat(e, c);
    switch (c) {
    case 0xF700: ev->key = UIK_UP; return 1;
    case 0xF701: ev->key = UIK_DOWN; return 1;
    case 0xF702: ev->key = UIK_LEFT; return 1;
    case 0xF703: ev->key = UIK_RIGHT; return 1;
    case 0xF729: ev->key = UIK_HOME; return 1;
    case 0xF72B: ev->key = UIK_END; return 1;
    case 0xF72C: ev->key = UIK_PGUP; return 1;
    case 0xF72D: ev->key = UIK_PGDN; return 1;
    case 0xF728: ev->key = UIK_DELETE; return 1;
    case 0xF727: ev->key = UIK_INSERT; return 1;
    case 0xF72A: case 0xF739: ev->key = UIK_CENTER; return 1;	/* keypad 5: Begin, Clear */
    case 0x0D: case 0x03: ev->key = '\n'; return 1;
    default: break;
    }
    if (c >= 0xF700 && c <= 0xF8FF) return 0;	/* other function keys */
    if (c > 0xFF) return 0;
    ev->key = (int)c;
    return 1;
}

/* is the point (view coordinates) on this scroll bar?  Plain numbers only: no
   struct-returning send inside an expression, which gcc 2.7 gets wrong */
static int point_in_scroller(NSScroller *s, int in, float x, float y)
{
    NSRect fr;

    if (!in || !s) return 0;
    fr = [s frame];
    return x >= fr.origin.x && x < fr.origin.x + fr.size.width
	&& y >= fr.origin.y && y < fr.origin.y + fr.size.height;
}

static int ui_next_event_raw(struct ui_event *ev, int timeout_ms)
{
    NSDate *until;
    int result = 0;

    if (evq_n > 0) {
	*ev = evq[0];
	memmove(&evq[0], &evq[1], (size_t)(evq_n - 1) * sizeof(struct ui_event));
	evq_n--;
	return 1;
    }
    if (timeout_ms < 0) until = [NSDate distantFuture];
    else if (timeout_ms == 0) until = [NSDate distantPast];
    else until = [NSDate dateWithTimeIntervalSinceNow:timeout_ms / 1000.0];

    for (;;) {
	NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
	NSEvent *e = [NSApp nextEventMatchingMask:AK_ANYEVENT
					untilDate:until
					   inMode:NSDefaultRunLoopMode
					  dequeue:YES];
	int done = 0;

	if (!e) { [pool release]; return 0; }
	if ([e type] == AK_KEYUP) held_valid = 0;
	if ([e type] == AK_KEYDOWN) {
	    id kw = [e window];

	    if (([e modifierFlags] & AK_FLAG_CMD)
		|| (kw != nil && kw != akwin && is_panel_window(kw))) {
		[NSApp sendEvent:e];		/* menu shortcuts, and the other windows */
	    } else {
		/* the game's window, no window, or something that is not one of
		   ours (OPENSTEP's main menu takes the keyboard focus when it is
		   used): these keys are the game's, and the game's window gets the
		   focus back */
		if (kw != nil && kw != akwin) [akwin makeKeyWindow];
		if (key_from_event(e, ev)) {
		    result = 1; done = 1;
		}
	    }
	} else if (([e type] == AK_LEFTDOWN || [e type] == AK_RIGHTDOWN)
		   && [e window] == akwin) {
	    /* No nested struct-returning sends and no struct-by-value argument:
	       the content view fills the window and sits at its origin, so the
	       window point is the view point. */
	    NSPoint wp;
	    NSRect vb;

	    wp = [e locationInWindow];
	    vb = [akview bounds];
	    if (wp.x < 0 || wp.y < 0 || wp.x >= vb.size.width
		|| wp.y >= vb.size.height) {
		/* not on the game at all: the title bar, the resize bar or the
		   window's edge belong to AppKit (they are how the window is
		   moved, resized and put away) */
		[NSApp sendEvent:e];
	    } else if ([e type] == AK_LEFTDOWN
		&& (point_in_scroller(akvscr, akv_in, wp.x, wp.y)
		    || point_in_scroller(akhscr, akh_in, wp.x, wp.y)
		    || point_in_scroller(akmscr, akm_in, wp.x, wp.y))) {
		/* a click on a scroll bar is the scroller's: it follows the mouse
		   itself, telling the game as it goes */
		[NSApp sendEvent:e];
	    } else {
		if (getenv("JADEHACK_AKTRACE"))
		    fprintf(stderr, "appkit: click at %d,%d (view height %d)\n",
			    (int)wp.x, (int)wp.y, (int)vb.size.height);
		memset(ev, 0, sizeof *ev);
		ev->type = UIEV_CLICK;
		ev->x = (int)wp.x;
		ev->y = (int)(vb.size.height - wp.y);
		ev->button = ([e type] == AK_RIGHTDOWN
			      || ([e modifierFlags] & AK_FLAG_CTRL)) ? 2 : 1;
		result = 1; done = 1;
	    }
	} else {
	    [NSApp sendEvent:e];
	    if (evq_n > 0) {
		*ev = evq[0];
		memmove(&evq[0], &evq[1],
			(size_t)(evq_n - 1) * sizeof(struct ui_event));
		evq_n--;
		result = 1; done = 1;
	    }
	}
	[pool release];
	if (done) return result;
	if (timeout_ms == 0) return 0;
    }
}

/* the events the game gets; JADEHACK_AKTRACE=2 lists them on stderr, which
   shows whether a game that seems stuck is still being sent anything */
int ui_next_event(struct ui_event *ev, int timeout_ms)
{
    static int trace = -1;
    int r;

    if (trace < 0) {
	const char *t = getenv("JADEHACK_AKTRACE");
	trace = (t && atoi(t) >= 2) ? 1 : 0;
    }
    r = ui_next_event_raw(ev, timeout_ms);
    if (trace && r)
	fprintf(stderr, "appkit: event %d key %d at %d,%d\n",
		ev->type, ev->key, ev->x, ev->y);
    return r;
}

void ui_beep(void) { NSBeep(); }

/* ---- the sounds of the options file's SOUND= lines ---- */

#ifdef OPENSTEP
/* OPENSTEP 4.2's AppKit has no NSSound: the system's own sndplay plays the
   file (a .snd one).  It is started from a child that exits at once, so
   nobody has to wait for it. [V] */
void ui_play_sound(const char *path, int volume)
{
    int pid, fd;

    pid = fork();
    if (pid < 0) return;
    if (pid == 0) {
	if (fork() == 0) {
	    setgid(getgid());
	    setuid(getuid());
	    fd = open("/dev/null", O_RDWR, 0);
	    if (fd >= 0) {
		dup2(fd, 0);
		dup2(fd, 1);
		dup2(fd, 2);
	    }
	    execl("/usr/bin/sndplay", "sndplay", path, (char *)0);
	    execlp("sndplay", "sndplay", path, (char *)0);
	}
	_exit(0);
    }
    while (wait4(pid, (void *)0, 0, (void *)0) < 0 && errno == EINTR)
	;
}
#else
#define AK_NSOUNDS 32
static NSSound *sounds[AK_NSOUNDS];	/* kept once loaded; nil if it would not load */
static char *sound_path[AK_NSOUNDS];
static int n_sounds = 0;

void ui_play_sound(const char *path, int volume)
{
    NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
    NSSound *s = nil;
    int i;

    for (i = 0; i < n_sounds; i++)
	if (!strcmp(sound_path[i], path)) break;
    if (i < n_sounds) {
	s = sounds[i];
    } else {
	NSString *name = [[NSFileManager defaultManager]
	    stringWithFileSystemRepresentation:path length:strlen(path)];

	s = [[NSSound alloc] initWithContentsOfFile:name byReference:YES];
	if (n_sounds < AK_NSOUNDS && (sound_path[n_sounds] = malloc(strlen(path) + 1)) != NULL) {
	    strcpy(sound_path[n_sounds], path);
	    sounds[n_sounds++] = s;
	} else
	    [s autorelease];
    }
    if (s) {
	if (volume < 0) volume = 0;
	if (volume > 100) volume = 100;
	if ([s isPlaying]) [s stop];	/* the same one again: from the start */
	[s setVolume:volume / 100.0];
	[s play];
    }
    [pool release];
}
#endif

void ui_post_key(int key) { post_event(UIEV_KEY, key, 0, 0, 0); }

void ui_focus_game(void) { if (akwin) [akwin makeKeyWindow]; }

/* ---- the map's scroll bars ---- */

int ui_scroller_width(void)
{
#if defined(OPENSTEP) || defined(AK_GNUSTEP)
    return (int)[NSScroller scrollerWidth];
#else
    return (int)[NSScroller scrollerWidthForControlSize:NSControlSizeRegular
					   scrollerStyle:NSScrollerStyleLegacy];
#endif
}

void ui_scroller_callback(void (*cb)(int, int, int)) { scroll_cb = cb; }

static NSScroller *make_scroller(int vertical)
{
    NSScroller *s;
    float w = (float)ui_scroller_width();
    NSRect r;

    /* a scroller is vertical when it is taller than wide */
    r = NSMakeRect(0, 0, vertical ? w : 100.0, vertical ? 100.0 : w);
    s = [[NSScroller alloc] initWithFrame:r];
    [s setTarget:akdel];
    [s setAction:@selector(scrollAction:)];
#if defined(OPENSTEP) || defined(AK_GNUSTEP)
    /* NeXT puts both scrollers' arrows at the corner where they meet:
       the vertical one's at the bottom, the horizontal one's at the left
       (1 is NSScrollerArrowsMinEnd) */
    [s setArrowsPosition:(vertical ? 0 : 1)];
#else
    [s setScrollerStyle:NSScrollerStyleLegacy];
#endif
    [s setEnabled:YES];
    return s;
}

void ui_scroller_place(int bar, int x, int y, int len)
{
    NSScroller **sp = (bar == 1) ? &akvscr : (bar == 3) ? &akmscr : &akhscr;
    int *in = (bar == 1) ? &akv_in : (bar == 3) ? &akm_in : &akh_in;
    NSRect vb, r;
    float w;

    if (!akview) return;
    if (len <= 0) {
	if (*in) {
	    [*sp removeFromSuperview];
	    *in = 0;
	    [akview setNeedsDisplay:YES];
	}
	return;
    }
    if (!*sp) *sp = make_scroller(bar != 2);
    w = (float)ui_scroller_width();
    vb = [akview bounds];
    if (bar != 2) r = NSMakeRect(x, vb.size.height - y - len, w, len);
    else r = NSMakeRect(x, vb.size.height - y - w, len, w);
    [*sp setFrame:r];
    if (!*in) {
	[akview addSubview:*sp];
	*in = 1;
    }
    [*sp setNeedsDisplay:YES];
}

void ui_scroller_set(int bar, int pos, int range, int page, int total)
{
    NSScroller *s = (bar == 1) ? akvscr : (bar == 3) ? akmscr : akhscr;
    float v = 0.0, p = 1.0;

    if (!s) return;
    if (range > 0) v = (float)pos / (float)range;
    if (total > 0) p = (float)page / (float)total;
    if (v < 0.0) v = 0.0;
    if (v > 1.0) v = 1.0;
    if (p > 1.0) p = 1.0;
    [s setFloatValue:v knobProportion:p];
}

void ui_shutdown(void)
{
    if (akwin) { [akwin orderOut:nil]; }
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
    w = x1 - x; h = y1 - y;
    set_rgb(rgb);
#ifdef OPENSTEP
    PSrectfill(x, curH - y - h, w, h);
#else
    NSRectFill(NSMakeRect(x, curH - y - h, w, h));
#endif
}

void ui_frame_rect(int x, int y, int w, int h, unsigned rgb)
{
    if (!HIT(x, y, w, h)) return;
    set_rgb(rgb);
#ifdef OPENSTEP
    PSrectfill(x, curH - y - 1, w, 1);
    PSrectfill(x, curH - y - h, w, 1);
    PSrectfill(x, curH - y - h, 1, h);
    PSrectfill(x + w - 1, curH - y - h, 1, h);
#else
    NSRectFill(NSMakeRect(x, curH - y - 1, w, 1));
    NSRectFill(NSMakeRect(x, curH - y - h, w, 1));
    NSRectFill(NSMakeRect(x, curH - y - h, 1, h));
    NSRectFill(NSMakeRect(x + w - 1, curH - y - h, 1, h));
#endif
}

static void draw_text(int slot, int x, int y, const char *s, int n, unsigned rgb, int bold)
{
    struct akfont *f = &fonts[slot];
    char buf[512];

    if (n <= 0) return;
    if (n > (int)sizeof buf - 1) n = (int)sizeof buf - 1;
    make_fonts();
    if (!HIT(x, y, n * (int)f->w + 2, (int)f->h + 2)) return;
    memcpy(buf, s, (size_t)n);
    buf[n] = 0;
#ifdef OPENSTEP
    if (cur_font_ok != slot + 1) {
	[f->norm set];
	cur_font_ok = slot + 1;
    }
    set_rgb(rgb);
    PSmoveto(x, curH - y - f->h + f->asc);
    if (f->cellx < -0.01 || f->cellx > 0.01) PSashow(f->cellx, 0.0, buf);
    else PSshow(buf);
    if (bold) {
	PSmoveto(x + 1, curH - y - f->h + f->asc);
	if (f->cellx < -0.01 || f->cellx > 0.01) PSashow(f->cellx, 0.0, buf);
	else PSshow(buf);
    }
#else
    {
	NSString *str = [[NSString alloc] initWithBytes:buf length:(NSUInteger)n
					       encoding:NSISOLatin1StringEncoding];
	NSDictionary *attr = [NSDictionary dictionaryWithObjectsAndKeys:
	    bold ? f->bold : f->norm, NSFontAttributeName,
	    rgbcolor(rgb), NSForegroundColorAttributeName,
	    [NSNumber numberWithFloat:(bold ? f->kern_b : f->kern_n)], NSKernAttributeName,
	    /* no fi and fl drawn as one letter: that moves what follows */
	    [NSNumber numberWithInt:0], NSLigatureAttributeName,
	    nil];
	[str drawAtPoint:NSMakePoint(x, curH - y - f->h) withAttributes:attr];
	[str release];
	/* drawing text with attributes may leave the text colour as the
	   current colour (GNUstep does): do not trust the cached one, or the
	   next fill in the colour just before the text goes out in the
	   colour of the text (the inventory pane came out gray on gray) */
	cur_rgb_ok = 0;
    }
#endif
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

#if defined(OPENSTEP) || defined(AK_ATLAS)
/* All the tiles in one off-screen image, made once: drawing a tile is then a
   copy inside the window server instead of sending its pixels every time
   (which is what made the OPENSTEP build crawl).  Rebuilt when the tile
   size on screen changes.  AK_ATLAS builds the same path on current macOS
   so it can be tried there. */
#define ATLAS_COLS 32
#if defined(OPENSTEP) || defined(AK_GNUSTEP)
#define AK_COPY NSCompositeCopy
#else
#define AK_COPY NSCompositingOperationCopy
#endif
static id atlas = nil;
static int atlas_size = 0, atlas_rows = 0;

static void make_atlas(int size)
{
    int rows = (ntiles + ATLAS_COLS - 1) / ATLAS_COLS;
    int aw = ATLAS_COLS * tilew, ah = rows * tileh;
    unsigned char *buf, *planes[1];
    int i, y;
    id rep, img;

    if (atlas) { [atlas release]; atlas = nil; }
    atlas_size = 0;
    buf = (unsigned char *)malloc((size_t)aw * ah * 3);
    if (!buf) return;
    memset(buf, 0, (size_t)aw * ah * 3);
    for (i = 0; i < ntiles; i++) {
	int cx = (i % ATLAS_COLS) * tilew, cy = (i / ATLAS_COLS) * tileh;
	for (y = 0; y < tileh; y++)
	    memcpy(buf + ((size_t)(cy + y) * aw + cx) * 3,
		   tilebytes + ((size_t)i * tileh + y) * tilew * 3,
		   (size_t)tilew * 3);
    }
    planes[0] = buf;
    rep = [[NSBitmapImageRep alloc]
	initWithBitmapDataPlanes:planes
		      pixelsWide:aw
		      pixelsHigh:ah
		   bitsPerSample:8
		 samplesPerPixel:3
			hasAlpha:NO
			isPlanar:NO
		  colorSpaceName:NSDeviceRGBColorSpace
		     bytesPerRow:aw * 3
		    bitsPerPixel:24];
    img = [[NSImage alloc] initWithSize:NSMakeSize(ATLAS_COLS * size, rows * size)];
    [img lockFocus];
#ifndef OPENSTEP
    [[NSGraphicsContext currentContext] setImageInterpolation:NSImageInterpolationNone];
#endif
    [rep drawInRect:NSMakeRect(0, 0, ATLAS_COLS * size, rows * size)];
    [img unlockFocus];
    [rep release];
    free(buf);
    atlas = img;
    atlas_size = size;
    atlas_rows = rows;
    cur_rgb_ok = cur_font_ok = 0;	/* lockFocus may have changed them */
}

void ui_tile(int index, int x, int y, int size)
{
    if (!tilebytes || index < 0 || index >= ntiles) return;
    if (!HIT(x, y, size, size)) return;
    if (!atlas || atlas_size != size) make_atlas(size);
    if (!atlas) return;
    [atlas compositeToPoint:NSMakePoint(x, curH - y - size)
		   fromRect:NSMakeRect((index % ATLAS_COLS) * size,
				       (atlas_rows - 1 - index / ATLAS_COLS) * size,
				       size, size)
		  operation:AK_COPY];
}
#else
void ui_tile(int index, int x, int y, int size)
{
    id rep;

    if (!tilereps || index < 0 || index >= ntiles) return;
    if (!HIT(x, y, size, size)) return;
    rep = tilereps[index];
    if (!rep) {
	unsigned char *planes[1];
	planes[0] = (unsigned char *)(tilebytes + (long)index * tilew * tileh * 3);
	rep = [[NSBitmapImageRep alloc]
	    initWithBitmapDataPlanes:planes
			  pixelsWide:tilew
			  pixelsHigh:tileh
		       bitsPerSample:8
		     samplesPerPixel:3
			    hasAlpha:NO
			    isPlanar:NO
		      colorSpaceName:NSDeviceRGBColorSpace
			 bytesPerRow:tilew * 3
			bitsPerPixel:24];
	tilereps[index] = rep;
    }
    [(NSBitmapImageRep *)rep drawInRect:NSMakeRect(x, curH - y - size, size, size)];
}
#endif

/* ---- small pictures ---- */

/* The toolbar's and the status area's pictures are made of a few hundred
   pixels each; drawn as rectangles that is a call to the window server per
   run of pixels, hundreds per picture.  They are made opaque (the game bakes
   the colour behind them in), kept as images, and drawn with one call.  A
   strip is n cells of w by h pixels, RGB, cell after cell; the bytes must stay
   where they are.  Strips 0 and 1 are the
   small pictures of the window, 2 the tombstone. */
#define NSTRIPS 3
static struct icon_strip {
    int n, w, h;
    const unsigned char *bytes;
    id image;		/* OPENSTEP: all the cells side by side, off screen */
    id *reps;		/* elsewhere: a bitmap per cell, made when first used */
} strips[NSTRIPS];

int ui_icons_load(int strip, const unsigned char *rgb, int n, int w, int h)
{
    struct icon_strip *st;

    if (strip < 0 || strip >= NSTRIPS || n < 1 || w < 1 || h < 1) return 0;
    st = &strips[strip];
    st->n = n; st->w = w; st->h = h; st->bytes = rgb;
#ifdef OPENSTEP
    {
	int aw = n * w, i, y;
	unsigned char *buf, *planes[1];
	id rep, img;

	buf = (unsigned char *)malloc((size_t)aw * h * 3);
	if (!buf) return 0;
	for (i = 0; i < n; i++)
	    for (y = 0; y < h; y++)
		memcpy(buf + ((size_t)y * aw + (size_t)i * w) * 3,
		       rgb + ((size_t)i * h + y) * w * 3, (size_t)w * 3);
	planes[0] = buf;
	rep = [[NSBitmapImageRep alloc]
	    initWithBitmapDataPlanes:planes
			  pixelsWide:aw
			  pixelsHigh:h
		       bitsPerSample:8
		     samplesPerPixel:3
			    hasAlpha:NO
			    isPlanar:NO
		      colorSpaceName:NSDeviceRGBColorSpace
			 bytesPerRow:aw * 3
			bitsPerPixel:24];
	img = [[NSImage alloc] initWithSize:NSMakeSize(aw, h)];
	[img lockFocus];
	[rep drawInRect:NSMakeRect(0, 0, aw, h)];
	[img unlockFocus];
	[rep release];
	free(buf);
	st->image = img;
	cur_rgb_ok = cur_font_ok = 0;
    }
    return st->image != nil;
#else
    st->reps = (id *)calloc((size_t)n, sizeof(id));
    return st->reps != NULL;
#endif
}

void ui_icon_draw(int strip, int index, int x, int y)
{
    struct icon_strip *st;

    if (strip < 0 || strip >= NSTRIPS) return;
    st = &strips[strip];
    if (index < 0 || index >= st->n) return;
    if (!HIT(x, y, st->w, st->h)) return;
#ifdef OPENSTEP
    if (!st->image) return;
    [st->image compositeToPoint:NSMakePoint(x, curH - y - st->h)
		       fromRect:NSMakeRect(index * st->w, 0, st->w, st->h)
		      operation:NSCompositeCopy];
#else
    {
	id rep;

	if (!st->reps) return;
	rep = st->reps[index];
	if (!rep) {
	    unsigned char *planes[1];

	    planes[0] = (unsigned char *)(st->bytes + (size_t)index * st->w * st->h * 3);
	    rep = [[NSBitmapImageRep alloc]
		initWithBitmapDataPlanes:planes
			      pixelsWide:st->w
			      pixelsHigh:st->h
			   bitsPerSample:8
			 samplesPerPixel:3
				hasAlpha:NO
				isPlanar:NO
			  colorSpaceName:NSDeviceRGBColorSpace
			     bytesPerRow:st->w * 3
			    bitsPerPixel:24];
	    st->reps[index] = rep;
	}
	[(NSBitmapImageRep *)rep drawInRect:NSMakeRect(x, curH - y - st->h, st->w, st->h)];
    }
#endif
}

/* ---- running from a Finder .app: where the game keeps its files ---- */

const char *ui_bundle_playground(void)
{
#ifdef OPENSTEP
    return 0;
#else
    static char dir[1024];
    NSAutoreleasePool *pool;
    NSString *res, *support;
    NSFileManager *fm;
    NSArray *files;
    NSUInteger i;
    const char *exe;

    /* the pool first: this runs before the program has opened any, and the
       strings made here are autoreleased (GNUstep says so for each one) */
    pool = [[NSAutoreleasePool alloc] init];
    exe = [[[NSBundle mainBundle] bundlePath] fileSystemRepresentation];
    if (!exe || !strstr(exe, ".app")) { [pool release]; return 0; }
    res = [[NSBundle mainBundle] resourcePath];
#ifdef AK_GNUSTEP
    {
	/* GNUstep's user library (~/GNUstep/Library/ApplicationSupport) */
	NSArray *dirs = NSSearchPathForDirectoriesInDomains(
	    NSApplicationSupportDirectory, NSUserDomainMask, YES);

	if ([dirs count] > 0)
	    support = [[dirs objectAtIndex:0]
			  stringByAppendingPathComponent:@"JadeHack"];
	else
	    support = [NSHomeDirectory() stringByAppendingPathComponent:
			   @"GNUstep/Library/ApplicationSupport/JadeHack"];
    }
#else
    support = [NSHomeDirectory() stringByAppendingPathComponent:
				     @"Library/Application Support/JadeHack"];
#endif
    fm = [NSFileManager defaultManager];
    /* the game's umask is 0117: make the directories searchable anyway */
    {
	NSDictionary *d755 = [NSDictionary dictionaryWithObject:
	    [NSNumber numberWithInt:0755] forKey:NSFilePosixPermissions];
	[fm createDirectoryAtPath:support withIntermediateDirectories:YES
		       attributes:d755 error:NULL];
	[fm setAttributes:d755 ofItemAtPath:support error:NULL];
    }
    /* read-only data is linked in from the bundle so updates replace it */
    files = [fm contentsOfDirectoryAtPath:res error:NULL];
    for (i = 0; i < [files count]; i++) {
	NSString *f = [files objectAtIndex:i];
	NSString *dst = [support stringByAppendingPathComponent:f];
	NSString *src = [res stringByAppendingPathComponent:f];
	if ([f hasSuffix:@".icns"] || [f isEqualToString:@"Info.plist"]
	    || [f isEqualToString:@"Info-gnustep.plist"]
	    || [f hasSuffix:@".tiff"]) continue;
	[fm removeItemAtPath:dst error:NULL];
	[fm createSymbolicLinkAtPath:dst withDestinationPath:src error:NULL];
    }
    /* files the game expects to find and write */
    {
	static const char *mine[] = { "perm", "record", "logfile", "xlogfile",
				      "livelog", "wishtracker", 0 };
	int k;
	for (k = 0; mine[k]; k++) {
	    NSString *p = [support stringByAppendingPathComponent:
				       [NSString stringWithCString:mine[k]]];
	    if (![fm fileExistsAtPath:p])
		[fm createFileAtPath:p contents:[NSData data] attributes:nil];
	}
	[fm createDirectoryAtPath:[support stringByAppendingPathComponent:@"save"]
      withIntermediateDirectories:YES
		       attributes:[NSDictionary dictionaryWithObject:
			   [NSNumber numberWithInt:0755] forKey:NSFilePosixPermissions]
			    error:NULL];
    }
    strncpy(dir, [support fileSystemRepresentation], sizeof dir - 1);
    dir[sizeof dir - 1] = 0;
    [pool release];
    return dir;
#endif
}
