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
