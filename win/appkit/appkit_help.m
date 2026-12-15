/*
 * appkit_help.m -- the help window: the Guidebook, what the fork adds, the
 * README and the game's own help files, one topic at a time, with a search.
 * The texts are read from the game's data (nhdat), so they are always the ones
 * for the version running.
 */
#include "appkit_panels.h"
#include "appkit_ui.h"
#include <string.h>
#include <stdlib.h>
#include <string.h>
#include "md/md.h"

#define HELP_W 780.0
#define HELP_H 640.0
#define NTOPICS 9

/* title, data file */
static const char *topic_title[NTOPICS] = {
    "The Guidebook", "What JadeHack adds", "README", "Commands (the ? menu)",
    "Command help", "Option help", "Game help", "History of the game", "License"
};
static const char *topic_file[NTOPICS] = {
    "guidebk", "newfeat", "readme", "hh", "cmdhelp", "opthelp", "help", "history", "license"
};
/* the topics written in Markdown, which are shown formatted */
static const int topic_md[NTOPICS] = { 0, 1, 0, 0, 0, 0, 0, 0, 0 };

@interface AKHelp : NSObject
{
    NSWindow      *window;
    NSPopUpButton *pop;
    NSTextField   *search;
    NSTextField   *status;
    NSTextView    *text;
    int            topic_of[NTOPICS];	/* index into the tables for each pop-up item */
    int            count;
}
- (void)showWindow;
- (void)buildWindow;
- (void)choose:(id)sender;
- (void)find:(id)sender;
- (void)showMarkdown:(const char *)t;
- (void)showTopic:(int)i;
@end

static AKHelp *helpWindow = nil;

@implementation AKHelp

- (void)buildWindow
{
    NSView *v;
    NSScrollView *scroll;
    NSButton *b;
    int i;

    window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, HELP_W, HELP_H)
					 styleMask:(NSTitledWindowMask | NSClosableWindowMask |
						    NSMiniaturizableWindowMask | NSResizableWindowMask)
					   backing:NSBackingStoreBuffered
					     defer:NO];
    [window setReleasedWhenClosed:NO];
    ui_register_panel(window);
    [window setTitle:@"JadeHack Help"];
    [window setMinSize:NSMakeSize(520, 300)];
    v = [window contentView];

    pop = [[[NSPopUpButton alloc] initWithFrame:NSMakeRect(12, HELP_H - 36, 230, 24) pullsDown:NO] autorelease];
    count = 0;
    for (i = 0; i < NTOPICS; i++) {
	char *t = ak_read_data(topic_file[i]);
	if (!t) continue;
	free(t);
	[pop addItemWithTitle:[NSString stringWithCString:topic_title[i]]];
	topic_of[count++] = i;
    }
    [pop setTarget:self];
    [pop setAction:@selector(choose:)];
    [pop setAutoresizingMask:NSViewMinYMargin];
    [v addSubview:pop];

    search = pn_field(NSMakeRect(260, HELP_H - 35, 220, 22));
    [search setTarget:self];
    [search setAction:@selector(find:)];
    [search setAutoresizingMask:NSViewMinYMargin];
    [v addSubview:search];
    b = pn_button(@"Find", NSMakeRect(488, HELP_H - 37, 80, 26), self, @selector(find:));
    [b setAutoresizingMask:NSViewMinYMargin];
    [v addSubview:b];
    status = pn_label(@"", NSMakeRect(578, HELP_H - 34, 190, 18));
    [status setAutoresizingMask:NSViewMinYMargin];
    [v addSubview:status];

    scroll = pn_text_scroll(NSMakeRect(12, 12, HELP_W - 24, HELP_H - 54), &text, YES);
    [v addSubview:scroll];
    [window center];
}

/* Markdown to RTF with the same converter Pilcrow's preview uses */
- (void)showMarkdown:(const char *)t
{
    MdDoc *doc = md_parse(t, strlen(t));
    MdRtfOptions o;
    char *rtf = NULL;
    size_t n = 0;

    if (doc) {
	md_rtf_defaults(&o);
#ifdef OPENSTEP
	o.charset = MD_CHARSET_NEXTSTEP;
#endif
	rtf = md_to_rtf(doc, &o, &n);
	md_free(doc);
    }
    if (!rtf) {
	[text setRichText:NO];
	pn_set_text(text, pn_string_from_bytes(t));
	return;
    }
    [text setRichText:YES];
    [text replaceCharactersInRange:NSMakeRange(0, [[text string] length])
			   withRTF:[NSData dataWithBytes:rtf length:n]];
    free(rtf);
    [text setSelectedRange:NSMakeRange(0, 0)];
    [text scrollRangeToVisible:NSMakeRange(0, 0)];
}

- (void)showTopic:(int)i
{
    char *t = ak_read_data(topic_file[i]);

    if (!t) {
	pn_set_text(text, @"This help file is missing from the game's data.\n");
	return;
    }
    if (topic_md[i]) {
	[self showMarkdown:t];
    } else {
	[text setRichText:NO];
	pn_set_text(text, pn_string_from_bytes(t));
	[text setFont:[NSFont userFixedPitchFontOfSize:12.0]];
    }
    free(t);
    [status setStringValue:@""];
}

- (void)choose:(id)sender
{
    int k = [pop indexOfSelectedItem];
    if (k >= 0 && k < count) [self showTopic:topic_of[k]];
}

/* the next match after the selection, wrapping round to the start */
- (void)find:(id)sender
{
    NSString *q = pn_trim([search stringValue]);
    NSString *s = [text string];
    NSRange sel = [text selectedRange], r;
    unsigned start = sel.location + sel.length, len = [s length];

    if ([q length] == 0) return;
    if (start > len) start = 0;
    r = [s rangeOfString:q options:NSCaseInsensitiveSearch range:NSMakeRange(start, len - start)];
    if (r.length == 0 && start > 0) {
	r = [s rangeOfString:q options:NSCaseInsensitiveSearch range:NSMakeRange(0, len)];
	if (r.length > 0) [status setStringValue:@"Wrapped to the start"];
    } else {
	[status setStringValue:@""];
    }
    if (r.length == 0) {
	[status setStringValue:@"Not found"];
	NSBeep();
	return;
    }
    [text setSelectedRange:r];
    [text scrollRangeToVisible:r];
    [window makeFirstResponder:text];
}

- (void)showWindow
{
    if (!window) {
	[self buildWindow];
#ifdef AK_TESTKEYS
	if (count > 1 && getenv("AK_TESTTOPIC")) {
	    int k = atoi(getenv("AK_TESTTOPIC"));
	    [pop selectItemAtIndex:k];
	    [self showTopic:topic_of[k]];
	} else
#endif
	if (count > 0) [self showTopic:topic_of[0]];
	else pn_set_text(text, @"The game's help files could not be found.\n");
    }
    [window makeKeyAndOrderFront:nil];
}

@end

void panel_help(void)
{
    if (!helpWindow) helpWindow = [[AKHelp alloc] init];
    [helpWindow showWindow];
}
