/*
 * appkit_panels.h -- shared by the windows of the AppKit port that are made
 * of ordinary AppKit controls (the options window, the help window, the
 * controls window, the scores window).  Written for gcc 2.7.2 and the 1996
 * OpenStep AppKit as much as for current Cocoa: no properties, blocks, dot
 * syntax, literals or fast enumeration, and only methods OPENSTEP has.
 * tools/lint_openstep.sh checks for the usual slips.
 */
#ifndef APPKIT_PANELS_H
#define APPKIT_PANELS_H

#if defined(__NeXT__) && !defined(__APPLE__) && !defined(OPENSTEP)
#define OPENSTEP 1
#endif
#import <Foundation/Foundation.h>
#import <AppKit/AppKit.h>

/* OPENSTEP 4.2's AppKit does not declare NSOnState / NSOffState; -setState:
   takes a plain int there (1 on, 0 off).  See StepHack's Compat.h. */
#ifdef OPENSTEP
#ifndef NSOnState
#define NSOnState  1
#define NSOffState 0
#endif
#endif

/* Small control factories.  All return autoreleased objects. */
NSTextField *pn_label(NSString *text, NSRect frame);
NSTextField *pn_wrapping_label(NSString *text, NSRect frame);
NSTextField *pn_field(NSRect frame);
NSButton    *pn_switch(NSString *title, NSRect frame);
NSButton    *pn_button(NSString *title, NSRect frame, id target, SEL action);
NSString    *pn_trim(NSString *s);		/* OpenStep has no trimming method */

/* Menus: OPENSTEP's AppKit keeps bare pointers to the menus it is given, so
   anything that makes a menu hands it here and it is held for good. */
void pn_keep(id obj);

/* The game side: implemented in winappkit.c. */
int  ak_at_command(void);			/* the game is waiting for a command */
void ak_type_string(const char *s);		/* as if typed in the game window */
int  ak_option_status(const char *name);	/* 0 none, 1 changeable now, 2 file only */
int  ak_option_live(const char *name, char *buf, int size);	/* 1 if it fills buf */
int  ak_toolbar_shown(void);			/* the toolbar option is on */
void ak_option_apply(const char *opt);		/* "name", "!name" or "name:value" */
const char *ak_options_file(void);		/* the options file the game reads */
const char *ak_data_dir(void);			/* the game's data directory */
const char *ak_player_name(void);
char *ak_read_file(const char *path);		/* a plain file as a string, or 0 */
int  ak_dumplogs(char names[][64], long *times, int max);	/* dumplog/ files, newest first */
void ak_format_time(long t, char *buf, int size);
char *ak_read_data(const char *name);		/* a data file (nhdat or HACKDIR) as a string, or 0 */

/* A read-only monospaced text area in a scroll view; *tv gets the text view. */
NSScrollView *pn_text_scroll(NSRect frame, NSTextView **tv, BOOL wrap);
void pn_set_text(NSTextView *tv, NSString *s);	/* replaces the text and scrolls to the top */
NSString *pn_string_from_bytes(const char *s);	/* Latin-1, never nil */

#endif
