/*
 * ak_controls.h -- the buttons of the controls window and what they type.
 * Included by appkit_controls.m and nextstep/nx_panels.m; needs appkit_ui.h.
 */
#ifndef AK_CONTROLS_H
#define AK_CONTROLS_H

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

#endif
