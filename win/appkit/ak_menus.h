/*
 * ak_menus.h -- the game menus of the AppKit port: what is in them and the
 * keys each item types.  Included by appkit_ui.m (macOS, GNUstep, OPENSTEP)
 * and nextstep/nx_ui.m (NeXTSTEP 3).
 */
#ifndef AK_MENUS_H
#define AK_MENUS_H

/* The game menus of the Qt interface (Gear, Action, Magic, Info, and parts of
   Game and Help): each item types the keys of a command into the game, as if
   they were typed in the window.  A "?" after the command letter asks for the
   list of things to use it on.  The text after the name is the key, for
   people who want to learn it: ^ is Control, M- is Alt (or Option).  The
   menus can be torn off where the toolkit has that (OPENSTEP, GNUstep). */
enum { MG_GAME, MG_GEAR, MG_ACTION, MG_MAGIC, MG_INFO, MG_HELP, MG_COUNT };

static const struct macro_item {
    int menu;
    const char *title;		/* 0 for a separator */
    const char *keys;
} macro_items[] = {
    { MG_GAME, 0, 0 },
    { MG_GAME, "Version (v)", "v" },
    { MG_GAME, "Compilation info (M-v)", "\366" },
    { MG_GAME, "History (V)", "V" },
    { MG_GAME, "Redraw (^R)", "\022" },
    { MG_GAME, "Options as a list (O)", "O" },

    { MG_GEAR, "Take off all armor and accessories (A)", "A" },
    { MG_GEAR, 0, 0 },
    { MG_GEAR, "Wield weapon (w)", "w" },
    { MG_GEAR, "Exchange weapons (x)", "x" },
    { MG_GEAR, "Two weapon combat (X)", "X" },
    { MG_GEAR, "Load quiver (Q)", "Q" },
    { MG_GEAR, 0, 0 },
    { MG_GEAR, "Wear armor (W)", "W" },
    { MG_GEAR, "Take off armor (T)", "T" },
    { MG_GEAR, 0, 0 },
    { MG_GEAR, "Put on non-armor (P)", "P" },
    { MG_GEAR, "Remove non-armor (R)", "R" },

    { MG_ACTION, "Again (^A)", "\001" },
    { MG_ACTION, 0, 0 },
    { MG_ACTION, "Apply (a)", "a?" },
    { MG_ACTION, "Chat (M-c)", "\343" },
    { MG_ACTION, "Close door (c)", "c" },
    { MG_ACTION, "Down (>)", ">" },
    { MG_ACTION, "Drop many (D)", "D" },
    { MG_ACTION, "Drop (d)", "d?" },
    { MG_ACTION, "Eat (e)", "e?" },
    { MG_ACTION, "Engrave (E)", "E" },
    { MG_ACTION, "Fight (F)", "F" },
    { MG_ACTION, "Fire from quiver (f)", "f" },
    { MG_ACTION, "Force (M-f)", "\346" },
    { MG_ACTION, "Get (,)", "," },
    { MG_ACTION, "Jump (M-j)", "\352" },
    { MG_ACTION, "Kick (^D)", "\004" },
    { MG_ACTION, "Loot (M-l)", "\354" },
    { MG_ACTION, "Open door (o)", "o" },
    { MG_ACTION, "Pay (p)", "p" },
    { MG_ACTION, "Rest (.)", "." },
    { MG_ACTION, "Ride (#ride)", "#ride\n" },
    { MG_ACTION, "Search (s)", "s" },
    { MG_ACTION, "Sit (M-s)", "\363" },
    { MG_ACTION, "Throw (t)", "t" },
    { MG_ACTION, "Untrap (#untrap)", "#untrap\n" },
    { MG_ACTION, "Up (<)", "<" },
    { MG_ACTION, "Wipe face (M-w)", "\367" },

    { MG_MAGIC, "Quaff potion (q)", "q?" },
    { MG_MAGIC, "Read scroll or book (r)", "r?" },
    { MG_MAGIC, "Zap wand (z)", "z?" },
    { MG_MAGIC, "Cast spell (Z)", "Z" },
    { MG_MAGIC, "Dip (M-d)", "\344" },
    { MG_MAGIC, "Rub (M-r)", "\362" },
    { MG_MAGIC, "Invoke (M-i)", "\351" },
    { MG_MAGIC, 0, 0 },
    { MG_MAGIC, "Offer (M-o)", "\357" },
    { MG_MAGIC, "Pray (M-p)", "\360" },
    { MG_MAGIC, 0, 0 },
    { MG_MAGIC, "Teleport (^T)", "\024" },
    { MG_MAGIC, "Monster action (M-m)", "\355" },
    { MG_MAGIC, "Turn undead (M-t)", "\364" },

    { MG_INFO, "Inventory (i)", "i" },
    { MG_INFO, "Conduct (#conduct)", "#conduct\n" },
    { MG_INFO, "Discoveries (\\)", "\\" },
    { MG_INFO, "List and reorder spells (+)", "+" },
    { MG_INFO, "Adjust letters (M-a)", "\341" },
    { MG_INFO, 0, 0 },
    { MG_INFO, "Name object (M-n)", "\356y?" },
    { MG_INFO, "Name object type (M-n)", "\356n?" },
    { MG_INFO, "Name creature (C)", "C" },
    { MG_INFO, 0, 0 },
    { MG_INFO, "Attributes (^X)", "\030" },
    { MG_INFO, "Dungeon overview (#overview)", "#overview\n" },
    { MG_INFO, "Skills and qualifications (M-e)", "\345" },

    { MG_HELP, 0, 0 },
    { MG_HELP, "Game help (?)", "?" },
    { MG_HELP, 0, 0 },
    { MG_HELP, "What is here (:)", ":" },
    { MG_HELP, "What is there (;)", ";" },
    { MG_HELP, "What is... (/)", "/y" }
};
#define N_MACRO (sizeof macro_items / sizeof macro_items[0])

#endif
