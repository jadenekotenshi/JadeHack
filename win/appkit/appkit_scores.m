/*
 * appkit_scores.m -- the scores window (the games recorded in xlogfile, best
 * first) and the endings window (the end-of-game dumps the game writes to
 * dumplog/: the tombstone's last map, attributes and inventory of each game).
 */
#include "appkit_panels.h"
#include "appkit_ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SC_W 800.0
#define SC_H 520.0
#define MAXGAMES 3000
#define MAXEND 400

/* ---------------------------------------------------------------- */
/* scores                                                           */

struct game {
    long points;
    int level, turns;
    char name[32], role[8], race[8], gender[8], align[8];
    char date[16], death[96];
};

static struct game games[MAXGAMES];
static int ngames;

/* The value of key in one xlogfile line, copied to out; 0 if it is not there. */
static int xlog_field(const char *line, const char *key, char *out, int size)
{
    int klen = (int) strlen(key);
    const char *p = line;

    while (*p) {
	if ((p == line || p[-1] == '\t') && !strncmp(p, key, klen) && p[klen] == '=') {
	    int n = 0;
	    p += klen + 1;
	    while (*p && *p != '\t' && *p != '\n' && *p != '\r' && n < size - 1)
		out[n++] = *p++;
	    out[n] = 0;
	    return 1;
	}
	while (*p && *p != '\t') p++;
	if (*p == '\t') p++;
    }
    return 0;
}

static int by_points(const void *a, const void *b)
{
    long x = ((const struct game *) a)->points, y = ((const struct game *) b)->points;
    return (x < y) - (x > y);
}

static void load_games(void)
{
    char *text = ak_read_file("xlogfile"), *line, *next;
    char v[128];

    ngames = 0;
    if (!text) return;
    for (line = text; line && *line && ngames < MAXGAMES; line = next) {
	struct game *g = &games[ngames];
	next = strchr(line, '\n');
	if (next) *next++ = 0;
	if (!xlog_field(line, "points", v, sizeof v)) continue;
	memset(g, 0, sizeof *g);
	g->points = atol(v);
	if (xlog_field(line, "maxlvl", v, sizeof v)) g->level = atoi(v);
	if (xlog_field(line, "turns", v, sizeof v)) g->turns = atoi(v);
	xlog_field(line, "name", g->name, sizeof g->name);
	xlog_field(line, "role", g->role, sizeof g->role);
	xlog_field(line, "race", g->race, sizeof g->race);
	xlog_field(line, "gender", g->gender, sizeof g->gender);
	xlog_field(line, "align", g->align, sizeof g->align);
	xlog_field(line, "death", g->death, sizeof g->death);
	if (xlog_field(line, "deathdate", v, sizeof v) && strlen(v) == 8)
	    sprintf(g->date, "%.4s-%.2s-%.2s", v, v + 4, v + 6);
	ngames++;
    }
    free(text);
    qsort(games, ngames, sizeof games[0], by_points);
}

@interface AKScores : NSObject
{
    NSWindow      *window;
    NSPopUpButton *pop;
    NSTextView    *text;
}
- (void)showWindow;
- (void)refresh:(id)sender;
@end

static AKScores *scoresWindow = nil;

@implementation AKScores

- (void)showWindow
{
    if (!window) {
	NSView *v;
	NSScrollView *scroll;
	NSButton *b;

	window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, SC_W, SC_H)
					     styleMask:(NSTitledWindowMask | NSClosableWindowMask |
							NSMiniaturizableWindowMask | NSResizableWindowMask)
					       backing:NSBackingStoreBuffered
						 defer:NO];
	[window setReleasedWhenClosed:NO];
	ui_register_panel(window);
	[window setTitle:@"JadeHack Scores"];
	[window setMinSize:NSMakeSize(520, 260)];
	v = [window contentView];
	pop = [[[NSPopUpButton alloc] initWithFrame:NSMakeRect(12, SC_H - 36, 230, 24) pullsDown:NO] autorelease];
	[pop addItemWithTitle:@"All games"];
	[pop addItemWithTitle:[NSString stringWithFormat:@"Only %s", ak_player_name()]];
	[pop setTarget:self];
	[pop setAction:@selector(refresh:)];
	[pop setAutoresizingMask:NSViewMinYMargin];
	[v addSubview:pop];
	b = pn_button(@"Refresh", NSMakeRect(254, SC_H - 37, 90, 26), self, @selector(refresh:));
	[b setAutoresizingMask:NSViewMinYMargin];
	[v addSubview:b];
	scroll = pn_text_scroll(NSMakeRect(12, 12, SC_W - 24, SC_H - 54), &text, NO);
	[v addSubview:scroll];
	[window center];
    }
    [self refresh:nil];
    [window makeKeyAndOrderFront:nil];
}

- (void)refresh:(id)sender
{
    NSMutableString *out = [NSMutableString string];
    int i, shown = 0, only = ([pop indexOfSelectedItem] == 1);
    char line[320];

    load_games();
    sprintf(line, "%4s %9s  %-12s %-15s %-10s %5s %7s  %s\n",
	    "#", "Points", "Name", "Character", "Date", "Level", "Turns", "How it ended");
    [out appendString:pn_string_from_bytes(line)];
    for (i = 0; i < ngames && shown < 200; i++) {
	struct game *g = &games[i];
	char who[32];

	if (only && strcmp(g->name, ak_player_name())) continue;
	sprintf(who, "%s %s %s %s", g->role, g->race, g->gender, g->align);
	shown++;
	sprintf(line, "%4d %9ld  %-12.12s %-15.15s %-10s %5d %7d  %s\n",
		shown, g->points, g->name, who, g->date, g->level, g->turns, g->death);
	[out appendString:pn_string_from_bytes(line)];
    }
    if (shown == 0)
	[out appendString:@"\nNo games have been recorded yet.\n"];
    pn_set_text(text, out);
}

@end

void panel_scores(void)
{
    if (!scoresWindow) scoresWindow = [[AKScores alloc] init];
    [scoresWindow showWindow];
}

/* ---------------------------------------------------------------- */
/* endings                                                          */

static char end_names[MAXEND][64];
static long end_times[MAXEND];
static int nend;

@interface AKEndings : NSObject
{
    NSWindow      *window;
    NSPopUpButton *pop;
    NSTextView    *text;
}
- (void)showWindow;
- (void)reload;
- (void)choose:(id)sender;
@end

static AKEndings *endingsWindow = nil;

@implementation AKEndings

- (void)showWindow
{
    if (!window) {
	NSView *v;
	NSScrollView *scroll;

	window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, SC_W, SC_H)
					     styleMask:(NSTitledWindowMask | NSClosableWindowMask |
							NSMiniaturizableWindowMask | NSResizableWindowMask)
					       backing:NSBackingStoreBuffered
						 defer:NO];
	[window setReleasedWhenClosed:NO];
	ui_register_panel(window);
	[window setTitle:@"JadeHack Endings"];
	[window setMinSize:NSMakeSize(520, 260)];
	v = [window contentView];
	pop = [[[NSPopUpButton alloc] initWithFrame:NSMakeRect(12, SC_H - 36, 420, 24) pullsDown:NO] autorelease];
	[pop setTarget:self];
	[pop setAction:@selector(choose:)];
	[pop setAutoresizingMask:NSViewMinYMargin];
	[v addSubview:pop];
	scroll = pn_text_scroll(NSMakeRect(12, 12, SC_W - 24, SC_H - 54), &text, NO);
	[v addSubview:scroll];
	[window center];
    }
    [self reload];
    [window makeKeyAndOrderFront:nil];
}

- (void)reload
{
    int i;

    nend = ak_dumplogs(end_names, end_times, MAXEND);
    [pop removeAllItems];
    for (i = 0; i < nend; i++) {
	char when[24], *body, who[96];
	char path[128];
	int k = 0;

	ak_format_time(end_times[i], when, sizeof when);
	sprintf(path, "dumplog/%s", end_names[i]);
	body = ak_read_file(path);
	who[0] = 0;
	if (body) {			/* the first line says who it was */
	    while (body[k] && body[k] != '\n' && k < (int) sizeof who - 1) { who[k] = body[k]; k++; }
	    who[k] = 0;
	    free(body);
	}
	[pop addItemWithTitle:[NSString stringWithFormat:@"%@   %@", pn_string_from_bytes(when),
							  pn_string_from_bytes(who)]];
    }
    if (nend == 0) {
	pn_set_text(text, @"No ending has been saved yet.\n\nWhen a game finishes, the last map, the attributes\n"
			  @"and the inventory are kept here.\n");
	return;
    }
    [pop selectItemAtIndex:0];
    [self choose:nil];
}

- (void)choose:(id)sender
{
    int i = [pop indexOfSelectedItem];
    char path[128], *body;

    if (i < 0 || i >= nend) return;
    sprintf(path, "dumplog/%s", end_names[i]);
    body = ak_read_file(path);
    if (!body) {
	pn_set_text(text, @"The saved ending could not be read.\n");
	return;
    }
    pn_set_text(text, pn_string_from_bytes(body));
    free(body);
}

@end

void panel_endings(void)
{
    if (!endingsWindow) endingsWindow = [[AKEndings alloc] init];
    [endingsWindow showWindow];
}
