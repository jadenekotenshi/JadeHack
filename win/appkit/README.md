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

Tiles come from the `x11tiles` file (`make x11tiles` in `dat/`).  Without it
the port draws the ASCII map.  The View menu (macOS) or the `tile_width`
option picks the tile size (1x, 2x, 3x; automatic by default).  Closing the
window or choosing Quit saves the game, as a hangup does.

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
runs the same script (set `JADEHACK_TREE` to the build tree).

Launched from the Finder the app plays in
`~/Library/Application Support/JadeHack`: the read-only data files are linked
in from the bundle at every start, and saves, bones and the score file stay
there.  It selects the appkit interface whatever `~/.jadehackrc` says.

To use the interface from a terminal-built game, build with
`make APPKIT=1` in `src/` and set `OPTIONS=windowtype:appkit`.

## OPENSTEP 4.2

The same two files build with `make APPKIT=1` (GNU make) and link
`-framework AppKit -framework Foundation`.  Text is drawn with the PostScript
operators; tiles are copied out of one off-screen `NSImage` atlas built on first
use (`lockFocus`, `compositeToPoint:fromRect:operation:`), because sending each
tile's pixels on every repaint was far too slow.  `-DAK_ATLAS` builds the same
atlas path on current macOS so it can be tried there.  **This has
not been compiled on OPENSTEP yet**; the lines in `appkit_ui.m` marked `[V]`
are the ones most likely to need a change (the `psops.h` path, `widthOfString:`
for the cell width, the event-loop calls).  NeXTSTEP 3.3 is not supported
yet: it has no Foundation, so it needs its own UI file behind
`appkit_ui.h`.

## Developer aid

Set `JADEHACK_AKTRACE=1` to have the port print the screen, window, tile and
text sizes at start-up and a line for every mouse click on stderr.

Only the part of the window that changed is repainted (one map cell, the
message lines, the status lines), because a full tile repaint after every key
is far too slow on an emulated or old machine.

Compile with `-DAK_TESTKEYS` and set `AK_TESTKEYS="wHMN.  i"` to queue keys
at start-up for scripted screenshots.
