/*
 * appkit_panels.m -- helpers shared by the AppKit port's control windows.
 * (The control factories are as in StepHack, which runs on OPENSTEP 4.2.)
 */
#include "appkit_panels.h"
#include <stdlib.h>
#include <string.h>

NSTextField *pn_label(NSString *text, NSRect frame)
{
    NSTextField *l = [[NSTextField alloc] initWithFrame:frame];
    [l setStringValue:text];
    [l setEditable:NO];
    [l setSelectable:NO];
    [l setBezeled:NO];
    [l setBordered:NO];
    [l setDrawsBackground:NO];
    return [l autorelease];
}

NSTextField *pn_wrapping_label(NSString *text, NSRect frame)
{
    NSTextField *l = pn_label(text, frame);
    [[l cell] setWraps:YES];
    return l;
}

NSTextField *pn_field(NSRect frame)
{
    NSTextField *f = [[NSTextField alloc] initWithFrame:frame];
    [f setEditable:YES];
    [f setBezeled:YES];
    return [f autorelease];
}

/* A check box whose image is explicitly to the left of its title. */
NSButton *pn_switch(NSString *title, NSRect frame)
{
    NSButton *b = [[NSButton alloc] initWithFrame:frame];
    [b setButtonType:NSSwitchButton];
    [b setTitle:title];
    [[b cell] setImagePosition:NSImageLeft];
    [b setAlignment:NSLeftTextAlignment];
    return [b autorelease];
}

NSButton *pn_button(NSString *title, NSRect frame, id target, SEL action)
{
    NSButton *b = [[NSButton alloc] initWithFrame:frame];
    [b setTitle:title];
    [b setTarget:target];
    [b setAction:action];
    return [b autorelease];
}

NSString *pn_trim(NSString *s)
{
    unsigned a = 0, b = [s length];
    while (a < b && ([s characterAtIndex:a] == ' ' || [s characterAtIndex:a] == '\t')) a++;
    while (b > a && ([s characterAtIndex:b - 1] == ' ' || [s characterAtIndex:b - 1] == '\t')) b--;
    return [s substringWithRange:NSMakeRange(a, b - a)];
}

static NSMutableArray *kept = nil;

void pn_keep(id obj)
{
    if (!kept) kept = [[NSMutableArray alloc] init];
    [kept addObject:obj];
}

NSString *pn_string_from_bytes(const char *s)
{
    NSData *d = [NSData dataWithBytes:s length:strlen(s)];
    NSString *r = [[[NSString alloc] initWithData:d encoding:NSISOLatin1StringEncoding] autorelease];
    return r ? r : @"";
}

NSScrollView *pn_text_scroll(NSRect frame, NSTextView **tv, BOOL wrap)
{
    NSScrollView *scroll = [[[NSScrollView alloc] initWithFrame:frame] autorelease];
    NSTextView *text;

    [scroll setHasVerticalScroller:YES];
    [scroll setHasHorizontalScroller:!wrap];
    [scroll setBorderType:NSBezelBorder];
    [scroll setAutoresizingMask:(NSViewWidthSizable | NSViewHeightSizable)];
    text = [[NSTextView alloc] initWithFrame:[[scroll contentView] frame]];
    [text setEditable:NO];
    [text setSelectable:YES];
    [text setRichText:NO];
    [text setFont:[NSFont userFixedPitchFontOfSize:12.0]];
    [text setVerticallyResizable:YES];
    [text setMinSize:NSMakeSize(0, 0)];
    [text setMaxSize:NSMakeSize(1.0e7, 1.0e7)];
    if (wrap) {
	[text setHorizontallyResizable:NO];
	[text setAutoresizingMask:NSViewWidthSizable];
	[[text textContainer] setWidthTracksTextView:YES];
	[[text textContainer] setContainerSize:
	    NSMakeSize([[scroll contentView] frame].size.width, 1.0e7)];
    } else {
	[text setHorizontallyResizable:YES];
	[text setAutoresizingMask:NSViewNotSizable];
	[[text textContainer] setWidthTracksTextView:NO];
	[[text textContainer] setContainerSize:NSMakeSize(1.0e7, 1.0e7)];
    }
    [scroll setDocumentView:text];
    [text release];
    *tv = text;
    return scroll;
}

void pn_set_text(NSTextView *tv, NSString *s)
{
    [tv setString:s];
    [tv setSelectedRange:NSMakeRange(0, 0)];
    [tv scrollRangeToVisible:NSMakeRange(0, 0)];
}
