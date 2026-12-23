/*
 * appkit_options.m -- the options window: the game's options as switches,
 * pop-up menus and fields, grouped by topic.  The list (schemas/jadehack.txt)
 * is compiled in; the values come from the running game where it can say
 * (booleans and a few others) and otherwise from the options file.  A change
 * is applied to the running game at once, when the game can change that option
 * in play, and written to the options file by Save, which keeps its comments,
 * other directives and layout: only the option touched is changed.
 * The controls are laid out as StepHack's options window does.
 */
#include "appkit_panels.h"
#include "appkit_ui.h"
#include "ak_schema.h"
#include "ak_rcfile.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define WIN_W      580.0
#define WIN_H      620.0
#define DOC_W      520.0
#define ROW_PAD    4.0
#define LABEL_W    320.0
#define CONTROL_X  336.0
#define CONTROL_W  176.0

@interface AKOptions : NSObject
{
    HkSchema        *schema;
    HkRc            *rc;
    NSString        *path;
    NSWindow        *window;
    NSTextField     *pathLabel;
    NSButton        *saveButton;
    NSMutableArray  *controls;	/* one control per schema item; a placeholder for a group */
    BOOL             dirty;
}
- (id)init;
- (void)showWindow;
- (void)buildWindow;
- (void)buildRows;
- (void)loadFile;
- (BOOL)writeFile;
- (void)refreshControls;
- (void)syncFields;
- (BOOL)fieldsDiffer;
- (void)setDirty:(BOOL)flag;
- (void)applyItem:(const HkSchemaItem *)it value:(const char *)v;
- (void)controlChanged:(id)sender;
- (void)save:(id)sender;
- (void)revert:(id)sender;
#ifdef AK_TESTKEYS
- (void)selftest;
#endif
@end

static AKOptions *optionsWindow = nil;

@implementation AKOptions

- (id)init
{
    char *text;

    self = [super init];
    if (!self) return nil;
    text = hks_builtin("jadehack");
    if (text) { schema = hks_parse(text); free(text); }
    controls = [[NSMutableArray alloc] init];
    return self;
}

- (void)dealloc
{
    hks_free(schema);
    hkrc_free(rc);
    [path release];
    [controls release];
    [window release];
    [super dealloc];
}

/* ---------------------------------------------------------------- */
/* the file                                                         */

- (void)loadFile
{
    NSData *data;

    hkrc_free(rc);
    [path release];
    path = [[NSString stringWithCString:ak_options_file()] retain];
    data = [NSData dataWithContentsOfFile:path];
    rc = hkrc_parse(data ? (const char *)[data bytes] : "", data ? [data length] : 0);
}

- (BOOL)writeFile
{
    size_t len;
    char *text = hkrc_text(rc, &len);
    NSData *out;
    BOOL ok;

    if (!text) return NO;
    out = [NSData dataWithBytes:text length:len];
    free(text);
    ok = [out writeToFile:path atomically:YES];
    if (!ok)
	NSRunAlertPanel(@"Options", @"%@", @"OK", nil, nil,
			[NSString stringWithFormat:@"Could not write %@.", path]);
    return ok;
}

/* ---------------------------------------------------------------- */
/* window                                                           */

- (void)buildRows
{
    float y, total = 0.0;
    int i, n = hks_count(schema);
    NSView *doc;
    NSScrollView *scroll;
    float heights[400];
    char v[64], l[160];

    /* First the heights, so that the rows can be placed from the top of an unflipped view. */
    for (i = 0; i < n && i < 400; i++) {
	switch (hks_item(schema, i)->kind) {
	case HKS_GROUP: heights[i] = 34.0; break;
	case HKS_BOOL: heights[i] = 22.0 + ROW_PAD; break;
	default: heights[i] = 32.0 + ROW_PAD; break;
	}
	total += heights[i];
    }
    total += 8.0;
    doc = [[[NSView alloc] initWithFrame:NSMakeRect(0, 0, DOC_W, total)] autorelease];
    y = total - 4.0;
    for (i = 0; i < n && i < 400; i++) {
	const HkSchemaItem *it = hks_item(schema, i);
	id ctl = nil;
	float top = y;
	NSString *label;

	y -= heights[i];
	label = [NSString stringWithCString:(it->kind == HKS_GROUP) ? it->name : it->label];
	if (it->kind != HKS_GROUP && ak_option_status(it->name) == 2)
	    label = [label stringByAppendingString:@" *"];	/* from the next game */
	switch (it->kind) {
	case HKS_GROUP: {
	    NSTextField *h = pn_label(label, NSMakeRect(4, top - 26, DOC_W - 8, 18));
	    [h setFont:[NSFont boldSystemFontOfSize:12.0]];
	    [doc addSubview:h];
	    ctl = [NSObject class];
	    break;
	}
	case HKS_BOOL: {
	    NSButton *b = pn_switch(label, NSMakeRect(8, y + ROW_PAD / 2, DOC_W - 16, 22));
	    [b setTarget:self];
	    [b setAction:@selector(controlChanged:)];
	    [b setTag:i];
	    [doc addSubview:b];
	    ctl = b;
	    break;
	}
	case HKS_ENUM: {
	    NSPopUpButton *p = [[[NSPopUpButton alloc]
		initWithFrame:NSMakeRect(CONTROL_X, y + ROW_PAD / 2 + 4, CONTROL_W, 24)
		    pullsDown:NO] autorelease];
	    int k;
	    for (k = 0; hks_choice(it, k, v, sizeof(v), l, sizeof(l)); k++)
		[p addItemWithTitle:[NSString stringWithCString:l]];
	    [p setTarget:self];
	    [p setAction:@selector(controlChanged:)];
	    [p setTag:i];
	    [doc addSubview:pn_wrapping_label(label, NSMakeRect(8, y + ROW_PAD / 2, LABEL_W, 30))];
	    [doc addSubview:p];
	    ctl = p;
	    break;
	}
	default: {					/* HKS_INT, HKS_TEXT */
	    NSTextField *f = pn_field(NSMakeRect(CONTROL_X, y + ROW_PAD / 2 + 4,
						 it->kind == HKS_INT ? 70.0 : CONTROL_W, 22));
	    [f setTarget:self];
	    [f setAction:@selector(controlChanged:)];
	    [f setDelegate:self];
	    [f setTag:i];
	    [doc addSubview:pn_wrapping_label(label, NSMakeRect(8, y + ROW_PAD / 2, LABEL_W, 30))];
	    [doc addSubview:f];
	    ctl = f;
	    break;
	}
	}
	[controls addObject:ctl];
    }

    scroll = [[[NSScrollView alloc] initWithFrame:NSMakeRect(12, 54, WIN_W - 24, WIN_H - 54 - 44)] autorelease];
    [scroll setHasVerticalScroller:YES];
    [scroll setHasHorizontalScroller:NO];
    [scroll setBorderType:NSBezelBorder];
    [scroll setDocumentView:doc];
    [[window contentView] addSubview:scroll];
    [doc scrollPoint:NSMakePoint(0, total)];		/* start at the top */
}

- (void)buildWindow
{
    NSView *v;
    NSButton *rv;
    NSTextField *note;

    window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, WIN_W, WIN_H)
					 styleMask:(NSTitledWindowMask | NSClosableWindowMask |
						    NSMiniaturizableWindowMask | NSResizableWindowMask)
					   backing:NSBackingStoreBuffered
					     defer:NO];
    [window setReleasedWhenClosed:NO];
    ui_register_panel(window);
    [window setDelegate:(id)self];
    [window setMinSize:NSMakeSize(WIN_W, 300)];
    v = [window contentView];

    pathLabel = pn_label(@"", NSMakeRect(12, WIN_H - 34, WIN_W - 24, 18));
    [pathLabel setAutoresizingMask:(NSViewWidthSizable | NSViewMinYMargin)];
    [v addSubview:pathLabel];

    [self buildRows];

    saveButton = pn_button(@"Save", NSMakeRect(WIN_W - 100, 14, 88, 26), self, @selector(save:));
    [saveButton setAutoresizingMask:NSViewMinXMargin];
    [v addSubview:saveButton];
    rv = pn_button(@"Revert", NSMakeRect(WIN_W - 196, 14, 88, 26), self, @selector(revert:));
    [rv setAutoresizingMask:NSViewMinXMargin];
    [v addSubview:rv];
    note = pn_label(@"* applies from the next game",
		    NSMakeRect(12, 18, 370, 18));
    [note setAutoresizingMask:NSViewMaxXMargin];
    [v addSubview:note];
    [window center];
}

/* ---------------------------------------------------------------- */
/* showing the values                                               */

- (void)refreshControls
{
    int i, n = hks_count(schema);
    char val[256], v[64], l[160];

    for (i = 0; i < n && i < (int)[controls count]; i++) {
	const HkSchemaItem *it = hks_item(schema, i);
	id ctl = [controls objectAtIndex:i];

	if (it->kind == HKS_GROUP) continue;
	/* the running game's own value when it can say, else the file's */
	if (ak_option_status(it->name) != 1 || !ak_option_live(it->name, val, sizeof(val)))
	    hks_effective(rc, it, val, sizeof(val));
	switch (it->kind) {
	case HKS_BOOL:
	    [ctl setState:(val[0] == '1') ? NSOnState : NSOffState];
	    break;
	case HKS_ENUM: {
	    int idx = hks_choice_index(it, val), k, count = 0;
	    for (k = 0; hks_choice(it, k, v, sizeof(v), l, sizeof(l)); k++) count++;
	    while ([ctl numberOfItems] > count)	/* a value of its own, shown before */
		[ctl removeItemAtIndex:[ctl numberOfItems] - 1];
	    if (idx < 0) {			/* a value the list doesn't have: show it as it is */
		[ctl addItemWithTitle:[NSString stringWithCString:val]];
		idx = count;
	    }
	    [ctl selectItemAtIndex:idx];
	    break;
	}
	default:
	    [ctl setStringValue:[NSString stringWithCString:val]];
	    break;
	}
    }
    [pathLabel setStringValue:path];
}

/* Text and number fields are applied when Return is pressed or the field is
   left, and again here before saving. */
- (void)syncFields
{
    int i, n = hks_count(schema);
    char cur[256];

    [window makeFirstResponder:window];		/* ends any editing in progress */
    for (i = 0; i < n && i < (int)[controls count]; i++) {
	const HkSchemaItem *it = hks_item(schema, i);
	id ctl = [controls objectAtIndex:i];
	const char *now;

	if (it->kind != HKS_INT && it->kind != HKS_TEXT) continue;
	now = [pn_trim([ctl stringValue]) cString];
	hks_effective(rc, it, cur, sizeof(cur));
	if (strcmp(now, cur) != 0) {
	    [self applyItem:it value:now];
	    [self setDirty:YES];
	}
    }
}

/* does a field show something else than the file has? */
- (BOOL)fieldsDiffer
{
    int i, n = hks_count(schema);
    char cur[256];

    for (i = 0; i < n && i < (int)[controls count]; i++) {
	const HkSchemaItem *it = hks_item(schema, i);

	if (it->kind != HKS_INT && it->kind != HKS_TEXT) continue;
	hks_effective(rc, it, cur, sizeof(cur));
	if (strcmp([pn_trim([[controls objectAtIndex:i] stringValue]) cString], cur) != 0)
	    return YES;
    }
    return NO;
}

- (void)setDirty:(BOOL)flag
{
    dirty = flag;
    [window setDocumentEdited:flag];
    [saveButton setEnabled:flag];
}

/* Writes the change into the file image and, if the game can take it now,
   hands it to the game. */
- (void)applyItem:(const HkSchemaItem *)it value:(const char *)v
{
    char opt[300];

    hks_apply(rc, it, v, 1);			/* every change is written: the list's defaults are not relied on */
    if (ak_option_status(it->name) != 1) return;
    if (it->kind == HKS_BOOL)
	sprintf(opt, "%s%s", (v[0] == '1') ? "" : "!", it->name);
    else if (v[0] == '\0' && !strncmp(it->name, "font_", 5))
	sprintf(opt, "%s:default", it->name);
    else if (v[0] == '\0')
	return;					/* an empty value cannot be given to the running game */
    else if (strlen(v) < sizeof(opt) - strlen(it->name) - 2)
	sprintf(opt, "%s:%s", it->name, v);
    else
	return;
    ak_option_apply(opt);
}

- (void)controlChanged:(id)sender
{
    int i = [sender tag];
    const HkSchemaItem *it = hks_item(schema, i);
    char v[64], l[160];

    if (!it) return;
    switch (it->kind) {
    case HKS_BOOL:
	[self applyItem:it value:([sender state] == NSOnState) ? "1" : "0"];
	break;
    case HKS_ENUM:
	if (hks_choice(it, [sender indexOfSelectedItem], v, sizeof(v), l, sizeof(l)))
	    [self applyItem:it value:v];
	break;
    default:
	[self applyItem:it value:[pn_trim([sender stringValue]) cString]];
	break;
    }
    [self setDirty:YES];
}

- (void)controlTextDidChange:(NSNotification *)note
{
    [self setDirty:YES];
}

- (void)save:(id)sender
{
    [self syncFields];
    if ([self writeFile]) [self setDirty:NO];
}

/* Back to what the file says; what differs from the game is applied to it. */
- (void)revert:(id)sender
{
    int i, n = hks_count(schema);
    char val[256], now[256];

    [self loadFile];
    for (i = 0; i < n; i++) {
	const HkSchemaItem *it = hks_item(schema, i);

	if (it->kind == HKS_GROUP || ak_option_status(it->name) != 1) continue;
	if (!ak_option_live(it->name, now, sizeof(now))) continue;
	hks_effective(rc, it, val, sizeof(val));
	if (strcmp(now, val) != 0 && hks_is_set(rc, it)) {
	    char opt[300];
	    if (it->kind == HKS_BOOL)
		sprintf(opt, "%s%s", (val[0] == '1') ? "" : "!", it->name);
	    else if (val[0] != '\0' && strlen(val) < sizeof(opt) - strlen(it->name) - 2)
		sprintf(opt, "%s:%s", it->name, val);
	    else
		continue;
	    ak_option_apply(opt);
	}
    }
    [self refreshControls];
    [self setDirty:NO];
}

#ifdef AK_TESTKEYS
- (void)selftest
{
    int i, n = hks_count(schema);

    for (i = 0; i < n; i++) {
	const HkSchemaItem *it = hks_item(schema, i);
	if (it->kind == HKS_BOOL && !strcmp(it->name, "autoopen"))
	    [self applyItem:it value:"0"];
	if (it->kind == HKS_ENUM && !strcmp(it->name, "runmode"))
	    [self applyItem:it value:"walk"];
	if (it->kind == HKS_TEXT && !strcmp(it->name, "catname"))
	    [self applyItem:it value:"Tibbles"];
    }
    [self save:nil];
}
#endif

- (void)showWindow
{
    if (!schema) {
	NSRunAlertPanel(@"Options", @"%@", @"OK", nil, nil, @"The list of options is missing.");
	return;
    }
    if (!window) {
	[self loadFile];
	[self buildWindow];
	[window setTitle:@"JadeHack Options"];
	[self refreshControls];
	[self setDirty:NO];
    } else if (!dirty) {
	[self loadFile];			/* picks up changes made to the file elsewhere */
	[self refreshControls];
    } else {
	[self refreshControls];
    }
    /* a font chosen in the View menu is not in the file yet: it can be saved */
    if ([self fieldsDiffer]) [self setDirty:YES];
    [window makeKeyAndOrderFront:nil];
}

/* Closing with unsaved changes asks first. */
- (BOOL)windowShouldClose:(id)sender
{
    int answer;

    [self syncFields];
    if (!dirty) return YES;
    answer = NSRunAlertPanel(@"Options", @"%@", @"Save", @"Don't Save", @"Cancel",
			     [NSString stringWithFormat:@"Save the changes to %@?", path]);
    if (answer == NSAlertDefaultReturn) { [self save:nil]; return !dirty; }
    if (answer == NSAlertAlternateReturn) { [self revert:nil]; return YES; }
    return NO;
}

@end

#ifdef AK_TESTKEYS
/* developer aid: change three options through the window's own code and save,
   as clicking would */
void panel_options_selftest(void)
{
    panel_options();
    [optionsWindow selftest];
}
#endif

void panel_options(void)
{
    if (!optionsWindow) optionsWindow = [[AKOptions alloc] init];
    [optionsWindow showWindow];
}
