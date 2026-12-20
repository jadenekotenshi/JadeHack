#!/bin/sh
# Install JadeHack.app (made by build-app.sh) as a GNUstep application, and
# make it show up where people look for applications.
#
#   win/appkit/gnustep/install-app.sh APP APPSDIR DESKTOPDIR
#
# APPSDIR is the GNUstep Applications directory to put the bundle in; empty
# means the one gnustep-config calls GNUSTEP_SYSTEM_APPS, which is where
# GWorkspace opens its Applications folder and where `openapp JadeHack`, the
# dock and the Window Maker menus find it (on Window Maker Live it is
# /usr/lib/<arch>/GNUstep/Applications, next to GWorkspace.app itself).
# DESKTOPDIR is where the freedesktop launcher JadeHack.desktop goes (empty:
# /usr/share/applications on Window Maker Live, else not installed).  Window
# Maker Live builds its Applications menu from Debian menu entries, not from
# .desktop files, so there /usr/share/menu/jadehack is written too (section
# Applications/Games/Adventure) and update-menus is run.  Nothing here is fatal: when a
# directory cannot be written the script says so and goes on, because the
# game itself is already installed.
app=$1
appsdir=$2
desktopdir=$3

if test ! -d "$app"; then
    echo "install-app.sh: $app is not there" >&2
    exit 1
fi
wmlive=
if test -f /etc/profile.wmlive; then
    wmlive=yes
fi
if test -z "$appsdir"; then
    appsdir=`gnustep-config --variable=GNUSTEP_SYSTEM_APPS 2>/dev/null`
    test -n "$appsdir" || appsdir=/usr/lib/GNUstep/Applications
fi
if test -z "$desktopdir" -a -n "$wmlive"; then
    desktopdir=/usr/share/applications
fi

echo "installing JadeHack.app in $appsdir"
if mkdir -p "$appsdir" 2>/dev/null && rm -rf "$appsdir/JadeHack.app" && cp -R "$app" "$appsdir/JadeHack.app"; then
    chmod 755 "$appsdir/JadeHack.app/JadeHack"
else
    echo "install-app.sh: could not write $appsdir: JadeHack.app was not installed there." >&2
    echo "install-app.sh: run make install as root, or: make install-app GSAPPDIR=\$HOME/GNUstep/Applications" >&2
    exit 0
fi

if test -n "$desktopdir"; then
    here=`dirname "$0"`
    here=`cd "$here" && pwd`
    icon=$appsdir/JadeHack.app/Resources/JadeHack.png
    test -f "$icon" || icon=$appsdir/JadeHack.app/Resources/JadeHack.tiff
    echo "installing the JadeHack launcher in $desktopdir"
    if mkdir -p "$desktopdir" 2>/dev/null && \
	sed -e "s#@ICON@#$icon#" -e "s#@EXEC@#openapp $appsdir/JadeHack.app#" \
	    "$here/JadeHack.desktop.in" > "$desktopdir/JadeHack.desktop"; then
	chmod 644 "$desktopdir/JadeHack.desktop"
	if test -n "$wmlive" && type update-desktop-database > /dev/null 2>&1; then
	    update-desktop-database "$desktopdir" > /dev/null 2>&1
	fi
    else
	echo "install-app.sh: could not write $desktopdir/JadeHack.desktop" >&2
    fi
fi

if test -n "$wmlive" -a -d /usr/share/menu; then
    # Window Maker Live builds its Applications menu from the Debian menu
    # entries in /usr/share/menu (not from .desktop files): add one, in
    # Applications/Games/Adventure, and rebuild the menus
    here=`dirname "$0"`
    here=`cd "$here" && pwd`
    icon=$appsdir/JadeHack.app/Resources/JadeHack.png
    echo "adding JadeHack to the Window Maker Live Applications menu"
    if sed -e "s#@ICON@#$icon#" -e "s#@APPSDIR@#$appsdir#" \
	    "$here/jadehack.menu.in" > /usr/share/menu/jadehack 2>/dev/null; then
	chmod 644 /usr/share/menu/jadehack
	if type update-menus > /dev/null 2>&1; then
	    update-menus > /dev/null 2>&1
	fi
    else
	echo "install-app.sh: could not write /usr/share/menu/jadehack" >&2
    fi
fi
exit 0
