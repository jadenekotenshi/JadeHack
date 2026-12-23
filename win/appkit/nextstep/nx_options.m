/*
 * nx_options.m -- the options window for NeXTSTEP 3.  It is ../appkit_options.m
 * in the older kit: the same list (../schemas/jadehack.txt, compiled in), the
 * same rules (a change is applied to the running game at once where the game
 * can take it, and written to the options file by Save, which leaves the rest
 * of the file as it is).
 */
#import "nx_panels.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libc.h>
#include "../appkit_ui.h"
#include "../ak_schema.h"
#include "../ak_rcfile.h"

#define WIN_W      580.0
#define WIN_H      620.0
#define DOC_W      520.0
#define ROW_PAD    4.0
#define LABEL_W    320.0
#define CONTROL_X  336.0
#define CONTROL_W  176.0
#define MAXROWS    400

@interface AKOptions : Object
{
    HkSchema *schema;
    HkRc *rc;
    char path[1024];
    id window, pathLabel, saveButton;
    id controls[MAXROWS];	/* one per item of the list; nil for a group */
    int rows;
    BOOL dirty;
}
- show;
- setDirty:(BOOL)flag;
@end

/* the text without the blanks round it, in a static buffer */
static const char *trimmed(const char *s)
{
    static char buf[300];
    int n;

    while (*s == ' ' || *s == '\t') s++;
    strncpy(buf, s, sizeof buf - 1);
    buf[sizeof buf - 1] = 0;
    for (n = strlen(buf); n > 0 && (buf[n - 1] == ' ' || buf[n - 1] == '\t'); )
	buf[--n] = 0;
    return buf;
}

@implementation AKOptions

- init
{
    char *text;

    [super init];
    text = hks_builtin("jadehack");
    if (text) {
	schema = hks_parse(text);
	free(text);
    }
    if (schema) {
	rows = hks_count(schema);
	if (rows > MAXROWS) rows = MAXROWS;
    }
    return self;
}

/* ---- the file ---- */

- loadFile
{
    FILE *f;
    char *buf = 0;
    long n = 0;

    if (rc) hkrc_free(rc);
    strncpy(path, ak_options_file(), sizeof path - 1);
    f = fopen(path, "r");
    if (f) {
	fseek(f, 0L, 2);
	n = ftell(f);
	rewind(f);
	if (n > 0 && (buf = (char *)malloc(n)) != 0) n = fread(buf, 1, n, f);
	else n = 0;
	fclose(f);
    }
    rc = hkrc_parse(buf ? buf : "", (size_t)n);
    if (buf) free(buf);
    return self;
}

/* to a new file first, so that a full disk does not cost the old one */
- (BOOL)writeFile
{
    size_t len;
    char *text = hkrc_text(rc, &len), tmp[1040];
    struct stat st;
    FILE *f;
    BOOL ok = NO;

    if (!text) return NO;
    sprintf(tmp, "%s~new", path);
    f = fopen(tmp, "w");
    if (f) {
	ok = (fwrite(text, 1, len, f) == len);
	if (fclose(f)) ok = NO;
	if (ok && stat(path, &st) == 0) (void)chmod(tmp, st.st_mode & 0777);
	if (ok && rename(tmp, path)) ok = NO;
	if (!ok) (void)unlink(tmp);
    }
    free(text);
    if (!ok)
	NXRunAlertPanel("Options", "Could not write %s.", "OK", NULL, NULL, path);
    return ok;
}

/* ---- the window ---- */

- buildRows
{
    float y, total = 8.0, heights[MAXROWS];
    char v[64], l[160], label[200];
    id doc, scroll, ctl;
    NXRect r;
    NXPoint top;
    int i, k;

    for (i = 0; i < rows; i++) {
	switch (hks_item(schema, i)->kind) {
	case HKS_GROUP: heights[i] = 34.0; break;
	case HKS_BOOL: heights[i] = 22.0 + ROW_PAD; break;
	default: heights[i] = 32.0 + ROW_PAD; break;
	}
	total += heights[i];
    }
    NXSetRect(&r, 0.0, 0.0, DOC_W, total);
    doc = [[View alloc] initFrame:&r];
    y = total - 4.0;
    for (i = 0; i < rows; i++) {
	const HkSchemaItem *it = hks_item(schema, i);

	y -= heights[i];
	ctl = nil;
	sprintf(label, "%.180s%s", (it->kind == HKS_GROUP) ? it->name : it->label,
		(it->kind != HKS_GROUP && ak_option_status(it->name) == 2) ? " *" : "");
	switch (it->kind) {
	case HKS_GROUP:
	    [nx_label(doc, label, 4.0, y + heights[i] - 26.0, DOC_W - 8.0, 18.0)
		setFont:[Font boldSystemFontOfSize:12.0 matrix:NX_FLIPPEDMATRIX]];
	    break;
	case HKS_BOOL:
	    ctl = nx_button(doc, label, 8.0, y + ROW_PAD / 2, DOC_W - 16.0, 22.0,
			    self, @selector(controlChanged:), i);
	    [ctl setType:NX_SWITCH];
	    [ctl setBordered:NO];
	    [ctl setIconPosition:NX_ICONLEFT];
	    [ctl setAlignment:NX_LEFTALIGNED];
	    break;
	case HKS_ENUM:
	    ctl = [[AKPop alloc] initIn:doc x:CONTROL_X y:y + ROW_PAD / 2 + 6.0
				  width:CONTROL_W target:self
				 action:@selector(controlChanged:) tag:i];
	    for (k = 0; hks_choice(it, k, v, sizeof v, l, sizeof l); k++)
		[ctl addTitle:l];
	    break;
	default:				/* HKS_INT, HKS_TEXT */
	    ctl = nx_field(doc, CONTROL_X, y + ROW_PAD / 2 + 4.0,
			   it->kind == HKS_INT ? 70.0 : CONTROL_W);
	    [ctl setTag:i];
	    [ctl setTarget:self];
	    [ctl setAction:@selector(controlChanged:)];
	    [ctl setTextDelegate:self];
	    break;
	}
	if (it->kind == HKS_ENUM || it->kind == HKS_INT || it->kind == HKS_TEXT)
	    [[nx_label(doc, label, 8.0, y + ROW_PAD / 2, LABEL_W, 30.0) cell]
		setWrap:YES];
	controls[i] = ctl;
    }
    NXSetRect(&r, 12.0, 54.0, WIN_W - 24.0, WIN_H - 54.0 - 44.0);
    scroll = [[ScrollView alloc] initFrame:&r];
    [scroll setVertScrollerRequired:YES];
    [scroll setBorderType:NX_BEZEL];
    [scroll setBackgroundGray:NX_LTGRAY];
    [scroll setDocView:doc];
    [[window contentView] addSubview:scroll];
    top.x = 0.0;
    top.y = total;
    [doc scrollPoint:&top];
    return self;
}

- build
{
    id v;
    NXRect r;

    NXSetRect(&r, 0.0, 0.0, WIN_W, WIN_H);
    window = nx_window("JadeHack Options", &r, 0, 0);
    [window setDelegate:self];
    v = [window contentView];
    pathLabel = nx_label(v, "", 12.0, WIN_H - 34.0, WIN_W - 24.0, 18.0);
    [self buildRows];
    saveButton = nx_button(v, "Save", WIN_W - 100.0, 14.0, 88.0, 26.0,
			   self, @selector(save:), 0);
    (void)nx_button(v, "Revert", WIN_W - 196.0, 14.0, 88.0, 26.0,
		    self, @selector(revert:), 0);
    (void)nx_label(v, "* applies from the next game", 12.0, 18.0, 360.0, 18.0);
    [window center];
    return self;
}

/* ---- the values ---- */

- refresh
{
    char val[256], v[64], l[160];
    int i, k, idx;

    for (i = 0; i < rows; i++) {
	const HkSchemaItem *it = hks_item(schema, i);

	if (it->kind == HKS_GROUP) continue;
	/* the running game's own value when it can say, else the file's */
	if (ak_option_status(it->name) != 1 || !ak_option_live(it->name, val, sizeof val))
	    hks_effective(rc, it, val, sizeof val);
	switch (it->kind) {
	case HKS_BOOL:
	    [controls[i] setState:(val[0] == '1')];
	    break;
	case HKS_ENUM:
	    for (k = 0; hks_choice(it, k, v, sizeof v, l, sizeof l); k++) ;
	    [controls[i] truncateTo:k];	/* a value of its own, shown before */
	    idx = hks_choice_index(it, val);
	    if (idx < 0) {		/* a value the list doesn't have */
		[controls[i] addTitle:val];
		idx = (int)[controls[i] count] - 1;
	    }
	    [controls[i] select:idx];
	    break;
	default:
	    [controls[i] setStringValue:val];
	    break;
	}
    }
    [pathLabel setStringValue:path];
    return self;
}

- (BOOL)isField:(int)i
{
    int kind = hks_item(schema, i)->kind;

    return kind == HKS_INT || kind == HKS_TEXT;
}

/* does a field show something else than the file has? */
- (BOOL)differs:(int)i
{
    char cur[256];

    hks_effective(rc, hks_item(schema, i), cur, sizeof cur);
    return strcmp(trimmed([controls[i] stringValue]), cur) != 0;
}

- apply:(const HkSchemaItem *)it value:(const char *)v
{
    char opt[400];

    hks_apply(rc, it, v, 1);
    if (ak_option_status(it->name) != 1) return self;
    if (it->kind == HKS_BOOL)
	sprintf(opt, "%s%s", (v[0] == '1') ? "" : "!", it->name);
    else if (!v[0] && !strncmp(it->name, "font_", 5))
	sprintf(opt, "%s:default", it->name);
    else if (!v[0])
	return self;		/* the running game cannot be given nothing */
    else
	sprintf(opt, "%.60s:%.300s", it->name, v);
    ak_option_apply(opt);
    return self;
}

/* fields are applied when Return is pressed, and here before saving */
- syncFields
{
    int i;

    [window makeFirstResponder:window];		/* ends any editing in progress */
    for (i = 0; i < rows; i++)
	if ([self isField:i] && [self differs:i]) {
	    [self apply:hks_item(schema, i) value:trimmed([controls[i] stringValue])];
	    [self setDirty:YES];
	}
    return self;
}

- setDirty:(BOOL)flag
{
    dirty = flag;
    [window setDocEdited:flag];
    [saveButton setEnabled:flag];
    return self;
}

- controlChanged:sender
{
    const HkSchemaItem *it = hks_item(schema, [sender tag]);
    char v[64], l[160];

    if (!it) return self;
    switch (it->kind) {
    case HKS_BOOL:
	[self apply:it value:([sender state] ? "1" : "0")];
	break;
    case HKS_ENUM:
	if (!hks_choice(it, [sender selected], v, sizeof v, l, sizeof l)) return self;
	[self apply:it value:v];
	break;
    default:
	[self apply:it value:trimmed([sender stringValue])];
	break;
    }
    return [self setDirty:YES];
}

- textDidChange:sender
{
    if (!dirty) [self setDirty:YES];
    return self;
}

- save:sender
{
    [self syncFields];
    if ([self writeFile]) [self setDirty:NO];
    return self;
}

/* back to what the file says; what differs from the game is applied to it */
- revert:sender
{
    char val[256], now[256];
    int i;

    [window makeFirstResponder:window];
    [self loadFile];
    for (i = 0; i < rows; i++) {
	const HkSchemaItem *it = hks_item(schema, i);

	if (it->kind == HKS_GROUP || ak_option_status(it->name) != 1) continue;
	if (!ak_option_live(it->name, now, sizeof now) || !hks_is_set(rc, it)) continue;
	hks_effective(rc, it, val, sizeof val);
	if (strcmp(now, val) != 0) [self apply:it value:val];
    }
    [self refresh];
    return [self setDirty:NO];
}

- show
{
    int i;

    if (!schema) {
	NXRunAlertPanel("Options", "The list of options is missing.", "OK", NULL, NULL);
	return self;
    }
    if (!window) {
	[self loadFile];
	[self build];
	[self refresh];
	[self setDirty:NO];
    } else {
	if (!dirty) [self loadFile];	/* changes made to the file elsewhere */
	[self refresh];
    }
    /* a font chosen in the View menu is not in the file yet: it can be saved */
    for (i = 0; i < rows; i++)
	if ([self isField:i] && [self differs:i]) {
	    [self setDirty:YES];
	    break;
	}
    [window display];
    [window makeKeyAndOrderFront:nil];
    return self;
}

/* closing with unsaved changes asks first; nil keeps the window open */
- windowWillClose:sender
{
    [self syncFields];
    if (!dirty) return self;
    switch (NXRunAlertPanel("Options", "Save the changes to %s?", "Save",
			    "Don't Save", "Cancel", path)) {
    case NX_ALERTDEFAULT:
	[self save:nil];
	return dirty ? nil : self;
    case NX_ALERTALTERNATE:
	[self revert:nil];
	return self;
    default:
	return nil;
    }
}
@end

void panel_options(void)
{
    static id w = nil;

    if (!w) w = [[AKOptions alloc] init];
    [w show];
}
