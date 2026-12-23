# The AppKit tiled interface

A graphical front end for JadeHack that runs inside the game process, using
the tiles from `win/share`.  One game-side file, one AppKit-side file:

- `winappkit.c` -- the window port (`appkit_procs`).  Knows NetHack, not Cocoa.
  It keeps the messages, map, status and menus, does all of the layout, and
  draws everything into one window: messages on top, the tiled map (scrolled
  to follow the hero) in the middle, status below, menus and text as a box
  over the map.  Plain C89.
- `appkit_ui.m` / `appkit_ui.h` -- the AppKit side.  Opens the window, turns
  events into a small set of key/click/resize events, and draws rectangles,
  text and tiles.  Builds for current macOS and, with `-DOPENSTEP`
  (set automatically by gcc on NeXT), for OPENSTEP 4.2.
- `nextstep/nx_ui.m` -- the same functions for NeXTSTEP 3, whose Application
  Kit is the one before OpenStep.  See "NeXTSTEP 3.3" below.

Tiles come from the `x11tiles` file (`make x11tiles` in `dat/`).  Without it
the port draws the ASCII map.  The View menu or the `tile_width`
option picks the tile size (1x, 2x, 3x; automatic by default).  Closing the
window or choosing Quit saves the game, as a hangup does.

Windows made of ordinary controls, each in its own file (`appkit_panels.[hm]`
has the shared helpers):

- `appkit_options.m` -- Game > Options (Cmd-O).  See below.
- `appkit_help.m` -- Help > JadeHack Help (Cmd-?).
- `appkit_controls.m` -- Game > Controls (Cmd-K).
- `appkit_scores.m` -- Game > Scores and Game > Endings.
- `nextstep/nx_panels.m`, `nextstep/nx_options.m` -- all of these for NeXTSTEP 3.
- `ak_menus.h`, `ak_controls.h`, `ak_topics.h`, `ak_scores.h` -- what is in the
  menus, the controls window and the help window, and the reader of `xlogfile`:
  shared by both sets of windows, so change them there.
- `ak_rcfile.[ch]`, `ak_schema.[ch]`, `schemas/jadehack.txt`,
  `tools/gen_schemas.py` -- the options file editor and the option list the
  options window shows (from StepHack, which runs on OPENSTEP 4.2 too).

## The windows

**Options.**  Switches, pop-up menus and fields grouped by topic.  They show
the running game's own values where it can say (the true/false options and a
few others) and the options file's otherwise.  A change is applied to the game
at once when the game can change that option in play (it is handed to the
options parser when the game next waits for a command), and is written to the
options file by Save: only the line of the option touched changes, so the
comments, other options and layout of the file stay.  Options the game can
only read at start-up are marked `*`; they take effect next game.  The file is
`JADEHACKOPTIONS` if that names a file, else `~/.jadehackrc`, else
`~/.nethackrc` if that is what the game reads, else a new `~/.jadehackrc`.
The list of options is `schemas/jadehack.txt`; after changing it run
`python3 win/appkit/tools/gen_schemas.py`, and `tools/check_options.py` reports
anything the list names that the game does not have and what the game can set
in play that the list leaves out.

**Help.**  A topic pop-up (Guidebook, what JadeHack adds, README, the game's own
help files, history, license) and a search box.  The texts are read from
`nhdat`, which gets `guidebk`, `newfeat` and `readme` (copies of the Guidebook,
`NEWFEATURES.md` and `README`, made in `dat/`).  "What JadeHack adds" is
Markdown and is shown formatted: `md/` holds the Markdown-to-RTF converter
from Pilcrow (MIT), and the topic is converted to RTF and loaded into the text
view.

**Controls.**  A floating palette with the extended commands (#pray, #loot,
#enhance and so on) and a pad for the eight directions, wait, stairs and a few
other keys.  A button types the command into the game, so it works only while
the game is waiting for a command.

**Scores and Endings.**  Scores lists the games in `xlogfile`, best first, for
everyone or for the current name.  Endings shows the end-of-game dumps the game
writes to `dumplog/` (the last map, attributes and inventory of each game); the
port makes that directory at start-up.

**Splash.**  With the `splash_screen` option (on by default) the window opens
on a title picture drawn from the game's own tiles, until a key, a click or six
seconds.  About JadeHack, in the application menu, shows it again.
`JADEHACK_NOSPLASH` in the environment turns it off.

`tools/lint_openstep.sh` checks the AppKit sources against the things OPENSTEP
4.2's compiler and frameworks lack (it is StepHack's lint, adapted).  Run it
after changing any of these files.

## The status lines and the map's scroll bars

The status lines are drawn from the same `bot()` calls as the tty's, piece by
piece at their columns, so the second line shows the dungeon level, gold, HP,
Pw, AC and so on; with `statuscolors` on (the default) the pieces are coloured
and styled by the `hpcolor`, `pwcolor` and `statuscolor` rules in the options
file (`status_color_hook` in `botl.c` hands the colour to the port in place of
the terminal escape sequences).

When the map is bigger than the window, scroll bars appear in the NeXT
arrangement: the vertical one on the left, the horizontal one along the
bottom.  They are the system's own `NSScroller`s, laid over the game's view by
`appkit_ui.m` (`ui_scroller_place`, `ui_scroller_set`); `winappkit.c` only says
where they go and where the view of the map is, and gets told what the user
did with them (`ui_scroller_callback`) while the mouse is still down, so the
map follows a drag as it happens.  Arrows move one cell, the groove a page.
The map still follows the hero when they walk out of view.  On OPENSTEP
the default window is 150 points narrower than the screen, so it does not
cover the dock.

## The inventory pane and the window

A new game shows a permanent inventory pane down the right-hand side, built
from the ordinary inventory menu calls (as the curses port does), so it follows
every change; it is refreshed once per turn, when the game waits for input.
The `perm_invent` option turns it on and off (`O` in the game, or in the
options file, where an explicit setting wins over the default); a restored
game keeps what it was saved with.  The default window is a few lines taller
than before and the extra height goes to the message lines.

## macOS (12.0 and later)

In a configured build tree (the same one you build the tty game in):

    win/appkit/macos/build-app.sh /path/to/tree

builds `JadeHack.app` there.  `ARCHS="arm64 x86_64"` makes a universal binary
(only the native architecture has been tried), `MINVER=` changes the
deployment target (default 12.0, the oldest the current SDK supports).
`win/appkit/macos/JadeHack.xcodeproj` is an Xcode project whose one target
runs the same script (set `JADEHACK_TREE` to the build tree).  The bundle's
icon, `Resources/JadeHack.icns`, is the same sprite as the OPENSTEP and
GNUstep icons, in its original colours (those two are four grays);
`win/appkit/macos/gen_icns.py` makes the checked-in `JadeHack.icns` from
`win/appkit/openstep/JadeHack-src.tiff`, so building the app needs no
`iconutil`.

The script signs the finished app for use on this Mac (an "ad hoc" signature);
`SIGN_ID="name of a certificate"` signs it with one from your keychain instead.
Changing anything inside the app afterwards breaks the signature: run the
script again rather than editing the app.  Neither kind is notarised by Apple.

Launched from the Finder the app plays in
`~/Library/Application Support/JadeHack`: the read-only data files are linked
in from the bundle at every start, and saves, bones and the score file stay
there.  It selects the appkit interface whatever `~/.jadehackrc` says.

To use the interface from a terminal-built game, build with
`make APPKIT=1` in `src/` and set `OPTIONS=windowtype:appkit`.

## GNUstep

`-DGNUSTEP` (gnustep-config sets it) turns on `AK_GNUSTEP`: the constant names
and scroller calls that OPENSTEP has (GNUstep follows them in every version),
with macOS' drawing (text by `NSString`, tiles by `NSBitmapImageRep`), no
delegate protocols and no activation policy.  The window's size is learned
from `-windowDidResize:` as well as `-setFrameSize:` (GNUstep may not call the
second).  In a configured build tree (`sh sys/unix/setup.sh`; bison, flex and
the ncurses development files are needed, as for any build of the game):

    make -C win/appkit/gnustep [TREE=/path/to/tree] [CC=gcc]

builds the game with `make APPKIT=1 GNUSTEP=1` (the Objective-C flags and the
libraries come from `gnustep-config`; see `Makefile.src`) and wraps it in
`TREE/JadeHack.app`; `make -C win/appkit/gnustep install` copies that to
`~/GNUstep/Applications` (`APPS=` changes it) and you start it with
`openapp JadeHack` (or run `JadeHack.app/JadeHack` after sourcing
`GNUstep.sh`).  Started that way the app plays in
`~/GNUstep/Library/ApplicationSupport/JadeHack` (filled from the bundle's
Resources the first time) with the appkit interface; started from a terminal
the program is the ordinary game (`OPTIONS=windowtype:appkit` for the window).
The GNUmakefile is in its own directory because GNU make would read a
`GNUmakefile` in the source tree's top before the game's `Makefile`.

With `./configure --windowports=tty,curses,gnustep` the normal
`make` and `make install` do all of this: `make` builds `JadeHack.app` in the
build tree (`win/appkit/gnustep/build-app.sh`: the game binary with
`Info-gnustep.plist`, the icon and the data files in `Resources`) and
`make install` (`win/appkit/gnustep/install-app.sh`) puts it in the GNUstep
system Applications folder, the `GNUSTEP_SYSTEM_APPS` that `gnustep-config`
reports (`--with-gnustep-apps=DIR`, or `GSAPPDIR=` to make, change it); that is
where GWorkspace opens its Applications folder and where `openapp`, the dock
and the Window Maker menus look.  On Window Maker Live (found by its
`/etc/profile.wmlive`), where that folder is
`/usr/lib/<arch>/GNUstep/Applications` beside `GWorkspace.app`, the install
also writes the freedesktop launcher `/usr/share/applications/JadeHack.desktop`
and the Debian menu entry `/usr/share/menu/jadehack`
(Applications > Games > Adventure) and runs `update-menus`, so the game is in the
Window Maker Applications menu at once.  Elsewhere only the bundle is installed,
plus the launcher if `--with-desktop-dir=DIR` (`GSDESKTOPDIR=`) names a
directory.  The installing user needs write access to those directories (use
root, as for the rest of `make install`); if not, the script says so and the
game itself is still installed.  Removing it again: delete
`JadeHack.app` from that folder and, on Window Maker Live, the two launcher
files, then run `update-menus`.

Tried on Debian 13 (arm64) with gnustep-gui 0.32, gnustep-back (Cairo) and
gcc/gobjc 14, no clang: it compiles without errors, and in the X11 session
the character selection, a new game with tiles, the inventory pane, the three
status lines, menus clear of the scroll bars, the options window (Alt-O),
saving and restoring, quitting from the selection screen and resizing the
window by the window manager all work.  Not yet looked at on GNUstep: the
help, controls and scores windows, the View menu's tile sizes, mouse clicks on
the map, the arrow keys and the Alt key as meta, `make install` and `openapp`,
and anything on a GNUstep older than 0.32.  The main menu is its own small
window there, as on any GNUstep application.

## Menus (from the Qt interface)

The menu bar is Game, Gear, Action, Magic, Info, View and Help.  Gear, Action,
Magic and Info, and the lower parts of Game and Help, are the Qt interface's
menus: each item types the keys of a command into the game as if they had been
typed in the window, so the command works exactly as it does from the keyboard
(an item such as Apply or Quaff types the letter and then `?`, which lists what
you can use).  The key is shown in the item's name in brackets, `^` for
Control and `M-` for Alt/Option, so the menus teach the keys.  The table is
`macro_items[]` in `appkit_ui.m`.  Left out of the Qt set: Save and Quit (the
JadeHack menu has Save and Quit) and Explore mode (this game has no such
command); added: Attributes and Dungeon overview in Info.  The menus can be torn
off where the toolkit allows (OPENSTEP, GNUstep); OPENSTEP's menus have no
separator lines.  Not run on any of the three: the file compiles for macOS with
and without `-DAK_GNUSTEP`, and `lint_openstep.sh` is clean.

## Toolbar (from the Qt interface)

Held keys and the keypad.  A movement key held down does not keep moving
unless the `keyboard_repeat` option is on (default off): while the game waits for
a command, the system's auto-repeats of an arrow, keypad or movement key are
dropped (`ak_drop_repeat()` in `winappkit.c`; keys in prompts and menus always
repeat).  AppKit tags a repeat itself (`isARepeat`); GNUstep never does, its
repeats being plain presses with no release between them, so `is_repeat()` in
`appkit_ui.m` also counts a press of the key that is still held down (no key up
since, and within a second) as a repeat.  The keypad 5 (`UIK_CENTER`, which is
also what the Begin and Clear keys some keyboards send for it) gives 5 under
number_pad and g without, as curses does, so the game treats it as it does in
the other interfaces.

Above the messages is a row of buttons, as in the Qt interface: Again, Get, Kick,
Throw, Fire, Drop, Eat, Rest and Cast A, B and C, with the Qt icons (12 by 13
pixels, drawn at twice the size, converted by `tools/gen_toolbar.py` into
`ak_toolbar.h`) and their names under them; in a window too narrow for the names
only the pictures are drawn.  A click types the button's keys, as the menus do,
and only when the game is waiting for a command (the same rule as the Controls
window).  The `toolbar` option (on by default; View > Show or hide the toolbar)
turns the row off and gives its room back to the map.  The geometry and painting
are `ak_tb_geometry()`, `ak_paint_toolbar()` and `ak_tb_hit()` in `winappkit.c`.
Checked only by compiling and by drawing the row into an image with the painting
code lifted out; not run in a window.

## Status area (from the Qt interface)

The status is drawn as the Qt interface draws it instead of as text lines: the
name and rank, the dungeon level, the six attributes each with its Qt icon (the
label turns green or red for three turns after the attribute changes), then
labelled fields for gold, HP (yellow when low, red when nearly dead), Pw, AC,
level, experience (with `showexp`), time (`time`) and score (`showscore`), and
the ones the newer options add: THAC0 or to-hit (`showthac0`), the damage bonus
(`showdmgbonus`), the carried and carrying weight (`showweight`) and the last
damage you took and gave (`showdmg`, the second once your level allows it).  A last
row has the icons for alignment, hunger, burden and the conditions Confused,
Food poisoned, Ill, Blind, Stunned and Hallucinating; the other conditions
(Pois, Wither, Torm, Adren, Slow, Lev, Fly, Ride, Slime, Stone, Strngl, ...)
are coloured words beside them.  The 40 by 40 Qt icons are halved to 20 by 20 by
`tools/gen_staticons.py` into `ak_staticons.h` and drawn on a light plate.  The
fields wrap to the width of the window; the area keeps two rows for the last
line so the map does not move as conditions come and go.  `statusicons` (on by
default) switches it off for the old text lines, which keep `statuscolors` and
`hitpointbar`.  The data are read from the game at paint time (the text lines
are still built, and ignored); `ak_stat_sample()` notes attribute changes each
time botl.c updates the status.  Checked only by compiling and by drawing the
icons into an image; not run in a window.

## Worn equipment picture (from the Qt interface)

At the top of the inventory pane (under its heading) is the Qt interface's
"inventory usage" picture: three columns by six rows of tiles showing what you
wear and wield where it goes on a body (helmet, amulet and blindfold along the
top; secondary weapon, shield, gloves, ring, with the weapon, cloak, gloves and
ring on the other side; body armor; shirt; boots), each an empty floor tile
where nothing is worn there.  Two places are not in the Qt picture: the belt,
left of the shirt, and the launcher you have readied (`F`ire's launcher, not
the weapon in your hands), right of it.  With tiles the cells are at most 32 points (less
if the pane is narrow); without, they are glyphs of two characters' width.  It
is skipped when the pane has no room for it and four lines of the list.  The
`invusage` option (on by default) turns it off.  It is part of the inventory
pane, so it needs `perm_invent`.  Checked only by compiling; not run in a window.

## Scrolling back through the messages (from the Qt interface)

The Qt interface's message window is a list you can scroll.  The AppKit message
lines now keep the last 200 messages (they were 60) and can be scrolled back
through, without ^P: the window has the system's own scroll bar, on the left as
the NeXT interface guidelines have vertical bars (the same kind, with the
arrows at the bottom, as the map's), and its knob shows which part of the 200
messages is in view; the arrows move a line a click, the track above or below
the knob a page, and the knob can be dragged.  With nothing to scroll back to
the knob fills the bar.  On macOS and GNUstep the scroll wheel over the message
lines moves three lines a notch (there is no wheel on OPENSTEP).  A new message
brings the window back to the newest.  While scrolled back the lines are all
drawn in the dimmer colour.  The text starts to the right of the bar.  (This
replaces a bar the game drew itself at the right end, which had no dragging.)
Run and clicked on GNUstep under a virtual display (arrows and the track
checked in screenshots); macOS and OPENSTEP only compiled.

## Menu colours and sounds (`MENUCOLOR`, `SOUND`)

With the `menucolors` option on, the `MENUCOLOR` lines of the options file
colour menu lines and the items of the inventory pane, as in the terminal
interfaces: `MENUCOLOR=" cursed "=red&bold`.  Only the text is coloured, not
the letter in front of it, and the pane's class headings are left alone.  The
attributes are bold, dim, underline and inverse (blink is shown as bold); on a
selected line the colour is lightened so it reads on the highlight.  Turning
the option on or off shows at once.  The patterns are regular expressions,
except on OPENSTEP, which has no `regex.h`: there they are the game's own
wildcards, so write `"* cursed *"`.

`SOUND` lines play a sound file when a matching message appears:

    SOUNDDIR=/home/me/sounds
    SOUND=MESG "*chime of a cash register*" "gong.wav" 50

`SOUNDDIR` has to come before the `SOUND` lines that use it.  These patterns
are the game's own wildcards on every system, and must match the whole message.
The sound plays while the game goes on; one that is still playing when it is
wanted again starts over.  What can be played is up to the system:

- macOS: WAV, AIFF, MP3, FLAC, Ogg (Vorbis and Opus), AAC and the like, through
  `NSSound`.  That does not play Ogg files itself, so the game decodes them
  first (all of the file, up to some six minutes); it relies on macOS for the
  decoding, which has been tried on macOS 27 only.
- GNUstep: `NSSound`, which reads files through libsndfile and plays them
  through libao: WAV, AIFF, FLAC, Ogg (Vorbis and Opus), and MP3 where
  libsndfile is 1.1 or newer.  The last number, the volume, made no difference there.
- OPENSTEP and NeXTSTEP play only `.snd` files themselves.  The game decodes
  WAV, MP3, Ogg Vorbis and FLAC files (not Opus, AIFF or AAC) to a `.snd` file and
  runs the system's `sndplay` on it, all in the background.  Each file is decoded
  once in a game, so the first time it is wanted it may come a little late; the
  decoded files are in `/tmp/jadehack-snd.<process number>`, about 10 MB for a
  minute of stereo, and are removed when the game ends.  On a 68k machine short
  `.snd` or WAV files are still the best choice.  The volume works for all but
  `.snd` files.  See `win/appkit/snd/README`.  **Not tried on OPENSTEP.**

Run on GNUstep under a virtual display: the colours checked in screenshots, the
sounds by recording what was sent to the sound device.

## Message types (`MSGTYPE`)

`MSGTYPE` lines in the options file work as in the terminal interfaces, with
the game's own wildcards for the pattern:

    MSGTYPE=hide  "You swap places with *"
    MSGTYPE=norep "You hear *"
    MSGTYPE=stop  "You feel hungry*"
    MSGTYPE=alert "*turning to stone*"

`hide` (or `noshow`) leaves the message out, `norep` shows it once when it
comes several times in a row, and `stop` (or `more`) waits at `--More--` after
it.  `alert` puts an orange frame round the message lines and `<TAB>` after the
message, and only the Tab key goes on: other keys and clicks are ignored, and
it waits even when Esc has skipped the rest of the turn's `--More--`s.

## Menus: pictures, searching, your own keys

With `menu_glyphs` on (the default) each item in a menu and in the inventory
pane has its tile in front of it, or its map symbol in colour when the map is
in ASCII.  OPENSTEP keeps the tiles ready in one size only, so there it is the
symbol too unless the map's tiles fit a line of text (`tile_width` 16).

`:` in a menu asks for a text to search for (upper and lower case are the
same).  A menu to choose one thing takes the first item with it, a menu to
choose several marks every item with it (or unmarks it, if it was marked), and
a page to read goes to the next page with it.  When `:` is itself the letter
of an item it means the item.  The `menu_next_page`, `menu_search` and other
`menu_*` options work.  A count typed before an item's letter shows at the
bottom of the menu, and Backspace corrects it.

## Tiles or ASCII

The map is drawn with tiles when the tile file is there.  `ascii_map` (or
`!tiled_map`) in the options file gives the ASCII map instead, and either can
be changed in play with `O` or in the Options window.  They are opposites: if
both are given, the last one counts.

## Highlights on the map and in the status area

- `hilite_obj_piles` puts a blue badge with a plus on a tile with more than one
  object, and `hilite_hidden_stairs` a red one with steps on an object that
  lies on stairs.  In ASCII they are a blue and a red background.
- `hitpointbar` draws a bar behind the hit points, filled by how many you have
  left: green, then yellow from a third, then red from a seventh (or under 6).
- With `statuscolors` on, the `STATUSCOLOR` lines apply to the status area with
  the icons too: hit points (and the bar), power, hunger, burden and the
  conditions.  What no line covers keeps the colours it had.
- `energybar` (or `pwbar`, `mpbar`, `manabar`) does for your power what
  `hitpointbar` does for hit points: blue, then purple from a third.

## Fonts and the size of the map

- View > Larger text (Command-+), Smaller text (Command--) and Usual text size;
  View > Text font... (Command-t) and Font of the ASCII map... open the
  system's Font panel.  Only a font whose letters are all equally wide is taken.
- As options: `font_text` and `font_map` (a font or family name, or `default`),
  `font_size_text` and `font_size_map` (7 to 48, or 0 for the usual size).  The
  map's font is that of the text unless it has its own.  A text size at which
  an 80 by 24 screen of text would not fit is made smaller.
- What is chosen in the View menu lasts for the game; to keep it, open the
  Options window, which then has it, and choose Save.
- View > Fit the map to the window (Command-4), or `map_mode:fit_to_screen`:
  the tiles, or the letters of an ASCII map, are as large as they can be with
  the whole map in view, also when the window changes size.  Sizes between 16
  and 32 pixels scale the tiles unevenly.  On OPENSTEP every new size rebuilds
  the picture of all the tiles, which takes a while on a slow machine.
- GNUstep's Font panel wants Set twice after a size was typed: the first click
  only ends the typing.

## `#` commands, the tombstone, saved games

- `#` opens a box with the commands that start with what is typed.  Tab (or
  Space) completes; the arrows, Page Up and Page Down choose; Return or a click
  does it; Esc or a click elsewhere leaves.  With nothing typed, Tab or an arrow
  lists them all; with the `extmenu` option they are listed at once.
- The tombstone is `win/X11/rip.xpm`, made into `ak_rip.h` by
  `tools/gen_rip.py`, enlarged until the lines fit on the stone.  In a window
  too small for that it is the one made of letters.  `!tombstone` turns it off.
- At the start, if `save` has games of yours under other names than the one you
  are starting with, a menu offers them and a new game.  Not with `-u` or in
  wizard mode.  (`ak_saved_games()`, called by `main()`.)

## Speed on slow machines (68k)

Drawing is what costs on a 68k NeXT, so: the colour and the font are set only
when they change, not for every rectangle and string (each was a message, an
object made and a call to the window server); on OPENSTEP rectangles and colours
are drawn with `PSrectfill` and `PSsetrgbcolor` directly, without `NSColor`
objects or `NSRectFill`; the toolbar's and status area's pictures are kept as
opaque images with their background colour baked in (`ak_bake_icons()`,
`ui_icons_load()`, `ui_icon_draw()`; one `compositeToPoint` each instead of a
rectangle per run of pixels, some hundreds a picture); the tile file is turned
into RGB with pointers and a palette table, without multiplying in the pixel
loop, which is most of the start-up.  On a 68k (`__m68k__`) the `toolbar`,
`statusicons` and `invusage` options are off by default and the inventory pane
is not opened for a new game (`perm_invent` on turns it on); on other machines
they are as before.  Checked only by compiling (the OPENSTEP drawing calls cannot be
compiled on macOS); the speed-up is not measured.

## Questions in a box (`popup_dialog`)

With the `popup_dialog` option on, the questions the game asks (yes/no and
choice prompts, counts, text lines such as "Call it:", the `#` extended command
prompt) are drawn in a box over the map, a third of the way down, instead of on
the last message line; the message lines then keep all their room.  The prompt
is wrapped at spaces to at most 64 characters, with what you have typed and a
cursor at the end.  It is only used once the game has a map (the name prompt
and the character selection still use the message line).  The answer is added
to the message history as before.  Off by default.  Checked only by compiling;
not run in a window.

## OPENSTEP 4.2

The Workspace Manager takes an application's icon from a read-only `__ICON`
segment linked into the program, not from a file in the `.app` folder, and
refuses to start a bundle whose program has none.  `sys/unix/Makefile.src`
adds it (`ICONFLAGS`, where `/NextLibrary` or `/NextApps` exists, the compiler defines `__NeXT__`, or `OPENSTEP=1` is given to make) from
`win/appkit/openstep/JadeHack.iconheader` and `JadeHack.tiff`, the icon in
NeXT's own two-image layout; `gen_icon.py` there makes it from
`JadeHack-src.tiff`.  If the link with the segment fails, it is retried
without.  `build-app.sh` warns when the program it wraps has no `__ICON` segment (checked with `otool -l`): relink with `rm src/jadehack src/Sysunix; make -C src APPKIT=1 OPENSTEP=1`.  `JADEHACK_AKTRACE=2` lists the events the game is sent on stderr
(`=1` gives the start-up sizes).

The same two files build with `make APPKIT=1` (GNU make) and link
`-framework AppKit -framework Foundation`.  Text is drawn with the PostScript
operators; tiles are copied out of one off-screen `NSImage` atlas built on first
use (`lockFocus`, `compositeToPoint:fromRect:operation:`), because sending each
tile's pixels on every repaint was far too slow.  `-DAK_ATLAS` builds the same
atlas path on current macOS so it can be tried there.  **This has
not been compiled on OPENSTEP yet**; the lines in `appkit_ui.m` marked `[V]`
are the ones most likely to need a change (the `psops.h` path, `widthOfString:`
for the cell width, the event-loop calls).  NeXTSTEP 3.3 has its own files,
see below.

### JadeHack.app on OPENSTEP

On NeXTSTEP/OPENSTEP (where `/NextLibrary` or `/NextApps` exists) a game built with
`make APPKIT=1` also gets an application wrapper for the Workspace Manager.
`make` in the top directory builds it as `JadeHack.app` (script:
`win/appkit/openstep/build-app.sh`), and `make install` installs it in
`/usr/local/Apps` (`APPDIR=`) as well as doing the normal installation.
`APPBUNDLE=yes` builds it on any system and fails if there is no AppKit port,
`APPBUNDLE=no` never builds it.  For a staged install (a package) pass
`APPDIR=$DESTDIR/usr/local/Apps`.

The wrapper holds a copy of the game as `JadeHack.app/JadeHack`, an
`Info.plist` (also as `Resources/Info-nextstep.plist`) and an icon.  Started
from the Workspace it plays in the same playground as the shell script (the
installed `GAMEDIR`), so saves, bones, scores and the help files (`nhdat`) are
shared with the terminal game.  The bundle finds it through a symlink,
`JadeHack.app/Resources/playground`, which `build-app.sh` makes from its third
argument (`make` passes `GAMEDIR`) and `make install-app` makes again in the
installed copy; `JADEHACKDIR` in the environment still wins, and with no such
link (or if it points nowhere) the program plays in the `HACKDIR` built into
it, as before.  It always uses the appkit interface, whatever the options
file says; the arguments the Workspace passes (`-NXAutoLaunch` and the like)
are ignored.  Run any other way the program behaves as before.  The check is
that the path the program was started by contains `.app/` (see `unixmain.c`).
**This has not been tried on OPENSTEP.**  The bundle layout follows the other
application wrappers in the openstep-pkg tree; if the Workspace does not
show the icon or will not start the program, the property list and where
the icon sits are what to look at first.

## NeXTSTEP 3.3

NeXTSTEP 3 has the Application Kit from before OpenStep: no Foundation, no
`NS` names, C strings, and events and rectangles as plain structs.  The port
for it is in `win/appkit/nextstep`:

- `nx_ui.m` -- the functions of `appkit_ui.h`;
- `nx_panels.m` -- the help, controls, scores and endings windows;
- `nx_options.m` -- the options window.

`winappkit.c`, the option list, the options file editor and the Markdown
converter are the same files as everywhere else, so the game's window looks
and works the same.  It is written for the system's own `cc` (gcc 2.5.8) and
links with `-lNeXT_s` alone.

`./configure --windowports=tty,appkit` finds out by itself which of the two
kits the system has.  Without configure, `make APPKIT=1` uses this one where
`/NextLibrary` exists and has no `Frameworks/AppKit.framework`;
`NEXTSTEP3=1` asks for it.  `make` also builds `JadeHack.app`, as on OPENSTEP.

What is particular to it:

- The game has its own event loop, so `-run` is called once at the start, to
  let the kit finish starting, and stopped at once.  The kit then thinks it is
  in no loop at all, and an alert would never close; `AKApplication` tells it
  otherwise.
- Views have no list of parts to repaint, so `nx_ui.m` keeps one.
- With Alternate held a key gives another character (Alternate-p is a Greek
  letter).  The game wants the key itself for its Meta commands; it is looked
  up in the system's key mapping.
- The usual font is the user's own fixed-width font (Ohlfs, unless changed in
  Preferences).
- Sounds are decoded and played as on OPENSTEP (see "Menu colours and sounds").

## Developer aid

Set `JADEHACK_AKTRACE=1` to have the port print the screen, window, tile and
text sizes at start-up and a line for every mouse click on stderr.
It also prints a line as each stage of the start-up is passed (`appkit: ui_init: menus built`, `appkit: first paint`, ...), so when the game crashes early the last line says where.

Only the part of the window that changed is repainted (one map cell, the
message lines, the status lines), because a full tile repaint after every key
is far too slow on an emulated or old machine.

Compile with `-DAK_TESTKEYS` and set `AK_TESTKEYS="wHMN.  i"` to queue keys
at start-up for scripted screenshots.

The window type may be given as `appkit`, `openstep`, `gnustep` or `cocoa` (`windowtype:` in the options, or `-w` on the command line); `choose_windows()` in `src/windows.c` maps the last three to `appkit`.
