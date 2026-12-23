/*
 * nx_panels.m -- the help, controls, scores and endings windows for
 * NeXTSTEP 3, and the helpers they share with the options window
 * (nx_options.m).  What is in them is the same as in ../appkit_help.m,
 * ../appkit_controls.m and ../appkit_scores.m, from the same tables.
 */
#import "nx_panels.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../appkit_ui.h"
#include "../ak_controls.h"
#include "../ak_topics.h"
#include "../ak_scores.h"
#include "../md/md.h"

/* ---------------------------------------------------------------- */
/* helpers                                                          */

/* the smallest width of the windows that have one */
@interface AKMinSize : Object
{
}
@end
@implementation AKMinSize
- windowWillResize:sender toSize:(NXSize *)size
{
    if (size->width < 520.0) size->width = 520.0;
    if (size->height < 260.0) size->height = 260.0;
    return self;
}
@end

id nx_window(const char *title, const NXRect *content, int big, int minw)
{
    static id min = nil;
    id w = [[Window alloc] initContent:content
				 style:(big ? NX_RESIZEBARSTYLE : NX_TITLEDSTYLE)
			       backing:NX_BUFFERED
			    buttonMask:(NX_CLOSEBUTTONMASK
					| (big ? NX_MINIATURIZEBUTTONMASK : 0))
				 defer:NO];

    [w setFreeWhenClosed:NO];
    [w setTitle:title];
    [w addToEventMask:(NX_KEYDOWNMASK | NX_KEYUPMASK)];
    if (minw) {
	if (!min) min = [[AKMinSize alloc] init];
	[w setDelegate:min];
    }
    ui_register_panel(w);
    return w;
}

id nx_label(id view, const char *text, float x, float y, float w, float h)
{
    NXRect r;
    id l;

    NXSetRect(&r, x, y, w, h);
    l = [[TextField alloc] initFrame:&r];
    [l setBezeled:NO];
    [l setBordered:NO];
    [l setBackgroundTransparent:YES];
    [l setEditable:NO];
    [l setSelectable:NO];
    [l setStringValue:text];
    [view addSubview:l];
    return l;
}

id nx_field(id view, float x, float y, float w)
{
    NXRect r;
    id f;

    NXSetRect(&r, x, y, w, 22.0);
    f = [[TextField alloc] initFrame:&r];
    [f setBezeled:YES];
    [f setEditable:YES];
    [[f cell] setScrollable:YES];
    [view addSubview:f];
    return f;
}

id nx_button(id view, const char *title, float x, float y, float w, float h,
	     id target, SEL action, int tag)
{
    NXRect r;
    id b;

    NXSetRect(&r, x, y, w, h);
    b = [[Button alloc] initFrame:&r title:title tag:tag target:target
			   action:action key:0 enabled:YES];
    [view addSubview:b];
    return b;
}

id nx_text(id view, const NXRect *frame, int wrap)
{
    id scroll = [[ScrollView alloc] initFrame:frame];
    id text;
    NXRect r;
    NXSize s;

    [scroll setVertScrollerRequired:YES];
    [scroll setHorizScrollerRequired:(wrap ? NO : YES)];
    [scroll setBorderType:NX_BEZEL];
    [scroll setAutosizing:(NX_WIDTHSIZABLE | NX_HEIGHTSIZABLE)];
    [scroll setAutoresizeSubviews:YES];
    [scroll getContentSize:&s];
    NXSetRect(&r, 0.0, 0.0, s.width, s.height);
    text = [[Text alloc] initFrame:&r text:"" alignment:NX_LEFTALIGNED];
    [text notifyAncestorWhenFrameChanged:YES];
    [text setVertResizable:YES];
    [text setMinSize:&s];
    if (wrap) {
	[text setHorizResizable:NO];
	[text setAutosizing:NX_WIDTHSIZABLE];
    } else {
	[text setNoWrap];
	[text setHorizResizable:YES];
    }
    s.width = wrap ? s.width : 1.0e6;
    s.height = 1.0e6;
    [text setMaxSize:&s];
    [text setMonoFont:YES];
    [text setFont:[Font userFixedPitchFontOfSize:12.0 matrix:NX_FLIPPEDMATRIX]];
    [text setEditable:NO];
    [text setSelectable:YES];
    [text setOpaque:YES];
    [text setMarginLeft:6.0 right:6.0 top:4.0 bottom:4.0];
    [scroll setDocView:text];
    [[text superview] setAutoresizeSubviews:YES];
    [view addSubview:scroll];
    return text;
}

static void to_top(id text)
{
    NXPoint p;

    p.x = p.y = 0.0;
    [text sizeToFit];
    [text scrollPoint:&p];
    [[text window] display];
}

void nx_set_text(id text, const char *s)
{
    [text setMonoFont:YES];
    [text setText:s];
    [text setFont:[Font userFixedPitchFontOfSize:12.0 matrix:NX_FLIPPEDMATRIX]];
    to_top(text);
}

@implementation AKPop

- initIn:view x:(float)x y:(float)y width:(float)w target:t action:(SEL)a tag:(int)n
{
    [super init];
    list = [[PopUpList alloc] init];
    [list setTarget:self];
    [list setAction:@selector(picked:)];
    [list addItem:" "];
    button = NXCreatePopUpListButton(list);
    [button moveTo:x :y];
    [button sizeTo:w :20.0];
    [view addSubview:button];
    target = t;
    action = a;
    tag = n;
    count = 0;
    sel = -1;
    return self;
}

- button { return button; }
- (int)tag { return tag; }
- (unsigned)count { return count; }
- (int)selected { return sel; }

/* a list has each title only once: a second one of the same is numbered */
- addTitle:(const char *)title
{
    char t[200];
    int k = 1;

    sprintf(t, "%.180s", title);
    if (count == 0)
	while ([list count] > 0) [list removeItemAt:0];
    while (count > 0 && [list indexOfItem:t] >= 0)
	sprintf(t, "%.180s (%d)", title, ++k);
    [list addItem:t];
    count++;
    if (sel < 0) [self select:0];
    return self;
}

- removeAll
{
    count = 0;
    sel = -1;
    [button setTitle:" "];
    return self;
}

- truncateTo:(int)n
{
    while (count > n && count > 1) [list removeItemAt:(unsigned)--count];
    if (sel >= count) [self select:count - 1];
    return self;
}

- select:(int)i
{
    id cell;

    if (i < 0 || i >= count) return self;
    sel = i;
    cell = [[list itemList] cellAt:i :0];
    [[list itemList] selectCellAt:i :0];
    [button setTitle:[cell title]];
    return self;
}

- picked:sender
{
    int i = [[list itemList] selectedRow];

    if (i < 0 || i >= count) return self;
    sel = i;
    [target perform:action with:self];
    return self;
}
@end

/* ---------------------------------------------------------------- */
/* controls                                                         */

#define PAD_W   40.0
#define PAD_H   28.0
#define BTN_W   84.0
#define BTN_H   24.0
#define MARGIN  10.0

@interface AKControls : Object
{
    id panel;
}
- show;
@end

@implementation AKControls

- build
{
    float w = 2 * MARGIN + 3 * BTN_W + 2 * 4.0, h, y;
    int rows = (NCOMMANDS + 2) / 3, i;
    id v, small, head, b;
    NXRect r;

    small = [Font systemFontOfSize:10.0 matrix:NX_FLIPPEDMATRIX];
    head = [Font boldSystemFontOfSize:12.0 matrix:NX_FLIPPEDMATRIX];
    h = MARGIN + 18.0 + 3 * PAD_H + 26.0 + 18.0 + rows * (BTN_H + 3.0) + MARGIN;
    NXSetRect(&r, 0.0, 0.0, w, h);
    panel = [[Panel alloc] initContent:&r style:NX_TITLEDSTYLE backing:NX_BUFFERED
			    buttonMask:NX_CLOSEBUTTONMASK defer:NO];
    [panel setFreeWhenClosed:NO];
    [panel setTitle:"Controls"];
    [panel setFloatingPanel:YES];
    [panel setBecomeKeyOnlyIfNeeded:YES];
    ui_register_panel(panel);
    v = [panel contentView];

    y = h - MARGIN - 16.0;
    [nx_label(v, "Move", MARGIN, y, 100.0, 16.0) setFont:head];
    y -= 3 * PAD_H;
    for (i = 0; i < 9; i++)
	(void)nx_button(v, pad[i].title, MARGIN + (i % 3) * (PAD_W + 2.0),
			y + (2 - i / 3) * PAD_H, PAD_W, PAD_H - 2.0,
			self, @selector(move:), i);
    for (i = 0; i < 6; i++) {
	b = nx_button(v, side[i].title,
		      MARGIN + 3 * (PAD_W + 2.0) + 6.0 + (i % 2) * 64.0,
		      y + (2 - i / 2) * PAD_H, 62.0, PAD_H - 2.0,
		      self, @selector(other:), i);
	[b setFont:small];
    }
    y -= 24.0 + 16.0;
    [nx_label(v, "Commands", MARGIN, y + 14.0, 100.0, 16.0) setFont:head];
    for (i = 0; i < NCOMMANDS; i++) {
	b = nx_button(v, commands[i].title, MARGIN + (i % 3) * (BTN_W + 4.0),
		      y - (i / 3 + 1) * (BTN_H + 3.0) + 14.0, BTN_W, BTN_H,
		      self, @selector(command:), i);
	[b setFont:small];
    }
    [panel moveTopLeftTo:40.0 :700.0];
    [panel display];
    return self;
}

/* keys go to the game only when it is waiting for a command; otherwise they
   would end up in the middle of some prompt */
- (BOOL)ready
{
    if (ak_at_command()) return YES;
    NXBeep();
    return NO;
}

- command:sender
{
    int i = [sender tag];

    if (i >= 0 && i < NCOMMANDS && [self ready]) ak_type_string(commands[i].keys);
    ui_focus_game();
    return self;
}

- move:sender
{
    int i = [sender tag];

    if (i >= 0 && i < 9 && [self ready]) ui_post_key(pad[i].key);
    ui_focus_game();
    return self;
}

- other:sender
{
    int i = [sender tag];

    if (i >= 0 && i < 6 && [self ready]) ui_post_key(side[i].key);
    ui_focus_game();
    return self;
}

- show
{
    if (!panel) [self build];
    [panel orderFront:nil];
    return self;
}
@end

void panel_controls(void)
{
    static id w = nil;

    if (!w) w = [[AKControls alloc] init];
    [w show];
}

/* ---------------------------------------------------------------- */
/* help                                                             */

#define HELP_W 780.0
#define HELP_H 640.0

@interface AKHelp : Object
{
    id window, pop, search, status, text;
    int topic_of[NTOPICS];	/* index into the tables for each item */
}
- show;
@end

@implementation AKHelp

- build
{
    id v, b;
    NXRect r;
    int i;

    NXSetRect(&r, 0.0, 0.0, HELP_W, HELP_H);
    window = nx_window("JadeHack Help", &r, 1, 1);
    v = [window contentView];
    [v setAutoresizeSubviews:YES];
    pop = [[AKPop alloc] initIn:v x:12.0 y:HELP_H - 34.0 width:230.0
			 target:self action:@selector(choose:) tag:0];
    for (i = 0; i < NTOPICS; i++) {
	char *t = ak_read_data(topic_file[i]);

	if (!t) continue;
	free(t);
	topic_of[[pop count]] = i;
	[pop addTitle:topic_title[i]];
    }
    [[pop button] setAutosizing:NX_MINYMARGINSIZABLE];
    search = nx_field(v, 260.0, HELP_H - 35.0, 220.0);
    [search setTarget:self];
    [search setAction:@selector(find:)];
    [search setAutosizing:NX_MINYMARGINSIZABLE];
    b = nx_button(v, "Find", 488.0, HELP_H - 36.0, 80.0, 24.0,
		  self, @selector(find:), 0);
    [b setAutosizing:NX_MINYMARGINSIZABLE];
    status = nx_label(v, "", 578.0, HELP_H - 33.0, 190.0, 18.0);
    [status setAutosizing:NX_MINYMARGINSIZABLE];
    NXSetRect(&r, 12.0, 12.0, HELP_W - 24.0, HELP_H - 54.0);
    text = nx_text(v, &r, 1);
    [window center];
    return self;
}

- topic:(int)i
{
    char *t = ak_read_data(topic_file[i]), *rtf = 0;
    size_t n = 0;

    [status setStringValue:""];
    if (!t) {
	nx_set_text(text, "This help file is missing from the game's data.\n");
	return self;
    }
    if (topic_md[i]) {		/* Markdown, shown formatted */
	MdDoc *doc = md_parse(t, strlen(t));
	MdRtfOptions o;

	if (doc) {
	    md_rtf_defaults(&o);
	    o.charset = MD_CHARSET_NEXTSTEP;
	    rtf = md_to_rtf(doc, &o, &n);
	    md_free(doc);
	}
    }
    if (rtf) {
	NXStream *st = NXOpenMemory(rtf, (int)n, NX_READONLY);

	[text setMonoFont:NO];
	[text readRichText:st];
	NXClose(st);
	free(rtf);
	to_top(text);
    } else
	nx_set_text(text, t);
    free(t);
    return self;
}

- choose:sender
{
    int k = [pop selected];

    if (k >= 0) [self topic:topic_of[k]];
    return self;
}

/* the next match after the selection, wrapping round to the start */
- find:sender
{
    const char *q = [search stringValue];

    if (!q || !*q) return self;
    if ([text findText:q ignoreCase:YES backwards:NO wrap:YES]) {
	[text scrollSelToVisible];
	[window makeFirstResponder:text];
	[status setStringValue:""];
    } else {
	[status setStringValue:"Not found"];
	NXBeep();
    }
    return self;
}

- show
{
    if (!window) {
	[self build];
	if ([pop count] > 0) [self topic:topic_of[0]];
	else nx_set_text(text, "The game's help files could not be found.\n");
    }
    [window makeKeyAndOrderFront:nil];
    return self;
}
@end

void panel_help(void)
{
    static id w = nil;

    if (!w) w = [[AKHelp alloc] init];
    [w show];
}

/* ---------------------------------------------------------------- */
/* scores                                                           */

#define SC_W 800.0
#define SC_H 520.0
#define MAXEND 400
#define MAXSHOWN 200

@interface AKScores : Object
{
    id window, pop, text;
}
- show;
@end

@implementation AKScores

- refresh:sender
{
    int i, shown = 0, only = ([pop selected] == 1);
    char *out, *p;

    load_games();
    out = p = (char *)malloc((MAXSHOWN + 2) * 320);
    if (!out) return self;
    sprintf(p, "%4s %9s  %-12s %-15s %-10s %5s %7s  %s\n",
	    "#", "Points", "Name", "Character", "Date", "Level", "Turns", "How it ended");
    p += strlen(p);
    for (i = 0; i < ngames && shown < MAXSHOWN; i++) {
	struct game *g = &games[i];
	char who[40];

	if (only && strcmp(g->name, ak_player_name())) continue;
	sprintf(who, "%s %s %s %s", g->role, g->race, g->gender, g->align);
	shown++;
	sprintf(p, "%4d %9ld  %-12.12s %-15.15s %-10s %5d %7d  %s\n",
		shown, g->points, g->name, who, g->date, g->level, g->turns, g->death);
	p += strlen(p);
    }
    if (!shown) strcpy(p, "\nNo games have been recorded yet.\n");
    nx_set_text(text, out);
    free(out);
    return self;
}

- show
{
    if (!window) {
	char only[60];
	id v, b;
	NXRect r;

	NXSetRect(&r, 0.0, 0.0, SC_W, SC_H);
	window = nx_window("JadeHack Scores", &r, 1, 1);
	v = [window contentView];
	[v setAutoresizeSubviews:YES];
	pop = [[AKPop alloc] initIn:v x:12.0 y:SC_H - 34.0 width:230.0
			     target:self action:@selector(refresh:) tag:0];
	[pop addTitle:"All games"];
	sprintf(only, "Only %.40s", ak_player_name());
	[pop addTitle:only];
	[[pop button] setAutosizing:NX_MINYMARGINSIZABLE];
	b = nx_button(v, "Refresh", 254.0, SC_H - 36.0, 90.0, 24.0,
		      self, @selector(refresh:), 0);
	[b setAutosizing:NX_MINYMARGINSIZABLE];
	NXSetRect(&r, 12.0, 12.0, SC_W - 24.0, SC_H - 54.0);
	text = nx_text(v, &r, 0);
	[window center];
    }
    [self refresh:nil];
    [window makeKeyAndOrderFront:nil];
    return self;
}
@end

void panel_scores(void)
{
    static id w = nil;

    if (!w) w = [[AKScores alloc] init];
    [w show];
}

/* ---------------------------------------------------------------- */
/* endings                                                          */

static char end_names[MAXEND][64];
static long end_times[MAXEND];
static int nend;

@interface AKEndings : Object
{
    id window, pop, text;
}
- show;
@end

@implementation AKEndings

- choose:sender
{
    int i = [pop selected];
    char path[128], *body;

    if (i < 0 || i >= nend) return self;
    sprintf(path, "dumplog/%s", end_names[i]);
    body = ak_read_file(path);
    nx_set_text(text, body ? body : "The saved ending could not be read.\n");
    if (body) free(body);
    return self;
}

- reload
{
    int i, k;

    nend = ak_dumplogs(end_names, end_times, MAXEND);
    [pop removeAll];
    for (i = 0; i < nend; i++) {
	char when[24], path[128], title[140], *body;

	ak_format_time(end_times[i], when, sizeof when);
	sprintf(path, "dumplog/%s", end_names[i]);
	sprintf(title, "%s   ", when);
	k = strlen(title);
	body = ak_read_file(path);
	if (body) {			/* the first line says who it was */
	    char *p = body;

	    while (*p && *p != '\n' && k < (int)sizeof title - 1) title[k++] = *p++;
	    title[k] = 0;
	    free(body);
	}
	[pop addTitle:title];
    }
    if (!nend)
	nx_set_text(text, "No ending has been saved yet.\n\nWhen a game finishes, the last map, the attributes\nand the inventory are kept here.\n");
    else {
	[pop select:0];
	[self choose:nil];
    }
    return self;
}

- show
{
    if (!window) {
	id v;
	NXRect r;

	NXSetRect(&r, 0.0, 0.0, SC_W, SC_H);
	window = nx_window("JadeHack Endings", &r, 1, 1);
	v = [window contentView];
	[v setAutoresizeSubviews:YES];
	pop = [[AKPop alloc] initIn:v x:12.0 y:SC_H - 34.0 width:420.0
			     target:self action:@selector(choose:) tag:0];
	[[pop button] setAutosizing:NX_MINYMARGINSIZABLE];
	NXSetRect(&r, 12.0, 12.0, SC_W - 24.0, SC_H - 54.0);
	text = nx_text(v, &r, 0);
	[window center];
    }
    [self reload];
    [window makeKeyAndOrderFront:nil];
    return self;
}
@end

void panel_endings(void)
{
    static id w = nil;

    if (!w) w = [[AKEndings alloc] init];
    [w show];
}
