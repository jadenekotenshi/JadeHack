/*
 * appkit_controls.m -- the controls window: a palette of buttons that type
 * commands into the game (the extended commands and the other commands that
 * are awkward to reach from a keyboard), and a pad for moving.  Pressing a
 * button does what typing the same keys in the game window does, so it only
 * works while the game is waiting for a command.
 */
#include "appkit_panels.h"
#include "appkit_ui.h"
#include <string.h>

#define PAD_W   40.0
#define PAD_H   28.0
#define BTN_W   84.0
#define BTN_H   24.0
#define MARGIN  10.0

struct cmd { const char *title; const char *keys; };

static const struct cmd commands[] = {
    { "Pray", "#pray\r" },	{ "Name", "#name\r" },		{ "Call", "C" },
    { "Loot", "#loot\r" },	{ "Chat", "#chat\r" },		{ "Enhance", "#enhance\r" },
    { "Overview", "#overview\r" }, { "Attrib", "\030" },	{ "Conduct", "#conduct\r" },
    { "Force", "#force\r" },	{ "Untrap", "#untrap\r" },	{ "Turn", "#turn\r" },
    { "Offer", "#offer\r" },	{ "Sit", "#sit\r" },		{ "Ride", "#ride\r" },
    { "Wipe", "#wipe\r" },	{ "Rub", "#rub\r" },		{ "Dip", "#dip\r" },
    { "Invoke", "#invoke\r" },	{ "Jump", "#jump\r" },		{ "Monster", "#monster\r" },
    { "Adjust", "#adjust\r" },	{ "Annotate", "#annotate\r" }, { "2 Weapon", "#twoweapon\r" },
    { "Familiar", "#familiar\r" }, { "Hex", "#hex\r" },		{ "Unhex", "#unhex\r" },
    { "Lore", "#lore\r" },	{ "Discoveries", "\\" },	{ "Vanquished", "#vanquished\r" },
    { "Genocided", "#genocided\r" }, { "Redraw", "\022" },	{ "Look Here", ":" }
};
#define NCOMMANDS ((int)(sizeof(commands) / sizeof(commands[0])))

/* the nine squares of the pad; the centre waits */
static const struct { const char *title; int key; } pad[9] = {
    { "NW", UIK_HOME }, { "N", UIK_UP }, { "NE", UIK_PGUP },
    { "W", UIK_LEFT }, { ".", '.' }, { "E", UIK_RIGHT },
    { "SW", UIK_END }, { "S", UIK_DOWN }, { "SE", UIK_PGDN }
};

/* beside the pad */
static const struct { const char *title; int key; } side[6] = {
    { "Up <", '<' }, { "Down >", '>' }, { "Search", 's' },
    { "Pick Up", ',' }, { "Kick", '\004' }, { "Inventory", 'i' }
};

@interface AKControls : NSObject
{
    NSPanel *panel;
}
- (void)showWindow;
- (void)buildWindow;
- (void)command:(id)sender;
- (void)move:(id)sender;
- (void)other:(id)sender;
@end

static AKControls *controlsWindow = nil;

@implementation AKControls

- (void)buildWindow
{
    float cols = 3.0, w = 2 * MARGIN + cols * BTN_W + (cols - 1) * 4.0;
    int rows = (NCOMMANDS + 2) / 3, i;
    float h, y;
    NSView *v;
    NSTextField *hd;

    h = MARGIN + 18.0 + 3 * PAD_H + 26.0 + 18.0 + rows * (BTN_H + 3.0) + MARGIN;
    panel = [[NSPanel alloc] initWithContentRect:NSMakeRect(0, 0, w, h)
				       styleMask:(NSTitledWindowMask | NSClosableWindowMask)
					 backing:NSBackingStoreBuffered
					   defer:NO];
    [panel setReleasedWhenClosed:NO];
    ui_register_panel(panel);
    [panel setTitle:@"Controls"];
    [panel setFloatingPanel:YES];
    [panel setBecomesKeyOnlyIfNeeded:YES];
    v = [panel contentView];

    y = h - MARGIN - 16.0;
    hd = pn_label(@"Move", NSMakeRect(MARGIN, y, 100, 16));
    [hd setFont:[NSFont boldSystemFontOfSize:11.0]];
    [v addSubview:hd];
    y -= 3 * PAD_H;			/* the bottom of the pad */
    for (i = 0; i < 9; i++) {
	NSButton *b = pn_button([NSString stringWithCString:pad[i].title],
				NSMakeRect(MARGIN + (i % 3) * (PAD_W + 2.0),
					   y + (2 - i / 3) * PAD_H, PAD_W, PAD_H - 2.0),
				self, @selector(move:));
	[b setTag:i];
	[v addSubview:b];
    }
    /* the keys that go with moving, two columns beside the pad */
    for (i = 0; i < 6; i++) {
	NSButton *b = pn_button([NSString stringWithCString:side[i].title],
				NSMakeRect(MARGIN + 3 * (PAD_W + 2.0) + 6.0 + (i % 2) * 64.0,
					   y + (2 - i / 2) * PAD_H, 62.0, PAD_H - 2.0),
				self, @selector(other:));
	[b setTag:i];
	[[b cell] setFont:[NSFont systemFontOfSize:10.0]];
	[v addSubview:b];
    }

    y -= 24.0 + 16.0;
    hd = pn_label(@"Commands", NSMakeRect(MARGIN, y + 14.0, 100, 16));
    [hd setFont:[NSFont boldSystemFontOfSize:11.0]];
    [v addSubview:hd];
    for (i = 0; i < NCOMMANDS; i++) {
	NSButton *b = pn_button([NSString stringWithCString:commands[i].title],
				NSMakeRect(MARGIN + (i % 3) * (BTN_W + 4.0),
					   y - (i / 3 + 1) * (BTN_H + 3.0) + 14.0, BTN_W, BTN_H),
				self, @selector(command:));
	[b setTag:i];
	[[b cell] setFont:[NSFont systemFontOfSize:10.0]];
	[v addSubview:b];
    }
    [panel setFrameTopLeftPoint:NSMakePoint(40.0, 700.0)];
}

/* Keys go to the game only when it is waiting for a command; otherwise they
   would end up in the middle of some prompt. */
- (BOOL)ready
{
    if (!ak_at_command()) { NSBeep(); return NO; }
    return YES;
}

- (void)command:(id)sender
{
    int i = [sender tag];
    if (i >= 0 && i < NCOMMANDS && [self ready]) ak_type_string(commands[i].keys);
    ui_focus_game();
}

- (void)move:(id)sender
{
    int i = [sender tag];
    if (i >= 0 && i < 9 && [self ready]) ui_post_key(pad[i].key);
    ui_focus_game();
}

- (void)other:(id)sender
{
    int i = [sender tag];
    if (i >= 0 && i < 6 && [self ready]) ui_post_key(side[i].key);
    ui_focus_game();
}

- (void)showWindow
{
    if (!panel) [self buildWindow];
    [panel orderFront:nil];
}

@end

#ifdef AK_TESTKEYS
/* developer aid: press the button of command n, as a click would */
void panel_controls_press(int n)
{
    NSButton *b = [[[NSButton alloc] init] autorelease];

    panel_controls();
    [b setTag:n];
    [controlsWindow command:b];
}
#endif

void panel_controls(void)
{
    if (!controlsWindow) controlsWindow = [[AKControls alloc] init];
    [controlsWindow showWindow];
}
