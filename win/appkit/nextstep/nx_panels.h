/*
 * nx_panels.h -- shared by the NeXTSTEP 3 versions of the port's windows
 * (nx_panels.m, nx_options.m) and nx_ui.m.  See nx_ui.m.
 */
#ifndef NX_PANELS_H
#define NX_PANELS_H

#import <appkit/appkit.h>

/* A window with a close button (and, with big set, a miniaturize button and a
   resize bar), kept when closed and known to the event loop.  A size of 0 in
   minw is no smallest size. */
id nx_window(const char *title, const NXRect *content, int big, int minw);
id nx_label(id view, const char *text, float x, float y, float w, float h);
id nx_field(id view, float x, float y, float w);
id nx_button(id view, const char *title, float x, float y, float w, float h,
	     id target, SEL action, int tag);

/* A read-only text in a scroll view that grows with the window; returns the
   Text.  With wrap 0 long lines run on to the right. */
id nx_text(id view, const NXRect *frame, int wrap);
void nx_set_text(id text, const char *s);

/* A pop-up list with its button: this kit has them apart.  The action is sent
   with the AKPop itself as the sender. */
@interface AKPop : Object
{
    id list, button;
    id target;
    SEL action;
    int tag, count, sel;
}
- initIn:view x:(float)x y:(float)y width:(float)w target:t action:(SEL)a tag:(int)n;
- button;
- (int)tag;
- (unsigned)count;
- addTitle:(const char *)title;
- removeAll;
- truncateTo:(int)n;
- (int)selected;
- select:(int)i;
- picked:sender;
@end

/* The game side: implemented in winappkit.c. */
int  ak_at_command(void);
void ak_type_string(const char *s);
int  ak_option_status(const char *name);
int  ak_option_live(const char *name, char *buf, int size);
const char *ak_options_file(void);
const char *ak_player_name(void);
char *ak_read_file(const char *path);
int  ak_dumplogs(char names[][64], long *times, int max);
void ak_format_time(long t, char *buf, int size);
char *ak_read_data(const char *name);

#endif
