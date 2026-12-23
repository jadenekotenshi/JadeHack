#!/bin/sh
# Build JadeHack.app, the Workspace Manager wrapper for the AppKit interface,
# on NeXTSTEP/OPENSTEP.
#
#   win/appkit/openstep/build-app.sh [BUILD_TREE [OUTPUT_DIR [GAMEDIR]]]
#
# BUILD_TREE is a tree in which the game has been built with `make APPKIT=1`
# in src/ (default: the tree this script is in); the wrapper is written to
# OUTPUT_DIR/JadeHack.app (default: BUILD_TREE).  GAMEDIR, if given, is the
# directory the installed `jadehack` shell script plays in (the GAMEDIR of
# sys/unix/Makefile.top); the wrapper gets a symlink to it,
# Resources/playground, and plays there, so that it shares the command line's
# saves, record, bones and help files.  Without it, or if the directory is
# not there, the wrapper plays in the HACKDIR compiled into it.  Only
# commands the OPENSTEP /bin/sh and base system have are used.
#
# The wrapper is this tree's game binary under another name, plus the
# property list and icon the Workspace Manager looks at.  Run from the
# Workspace (that is, by a path with ".app/" in it) the program plays in the
# normal playground, with the appkit interface; see unixmain.c.  Exit status:
# 0 built, 1 the game is missing, 2 it was built without the AppKit port.
# (NeXTSTEP 3.3 has no dirname)
case "$0" in
*/*) here=`echo "$0" | sed 's#/[^/]*$##'` ;;
*) here=. ;;
esac
here=`cd "$here" && pwd`
root=`cd "$here/../../.." && pwd`
tree=${1-$root}
out=${2-$tree}
gamedir=${3-}
exe=$tree/src/jadehack
app=$out/JadeHack.app

if test ! -f "$exe"; then
    echo "build-app.sh: $exe is not there: build the game first" >&2
    exit 1
fi
if grep appkit "$exe" > /dev/null 2>&1; then
    :
else
    echo "build-app.sh: $exe was built without the AppKit port (make APPKIT=1 in src/)" >&2
    exit 2
fi
# the Workspace Manager takes the icon from, and starts only a program with,
# an __ICON segment; src/Makefile links it when it knows this is OPENSTEP
if type otool > /dev/null 2>&1; then
    if otool -l "$exe" 2>/dev/null | grep __ICON > /dev/null 2>&1; then
	:
    else
	echo "build-app.sh: warning: $exe has no __ICON segment, so the Workspace will show no icon" >&2
	echo "build-app.sh: and will not start it; relink it with: make -C src APPKIT=1 OPENSTEP=1" >&2
    fi
fi
version=`sed -n 's/.*HACKDIR "\/jadehack-\([0-9.]*\)\/var".*/\1/p' "$tree/include/config.h" | head -1`
test -n "$version" || version=1.0

rm -rf "$app"
mkdir "$app" "$app/Resources" || exit 1
cp "$exe" "$app/JadeHack" || exit 1
chmod 755 "$app/JadeHack"
sed "s/@VERSION@/$version/g" "$here/Info-nextstep.plist" > "$app/Info.plist"
cp "$app/Info.plist" "$app/Resources/Info-nextstep.plist"
if test -f "$here/JadeHack.tiff"; then
    cp "$here/JadeHack.tiff" "$app/JadeHack.tiff"
    cp "$here/JadeHack.tiff" "$app/Resources/JadeHack.tiff"
fi
if test -n "$gamedir"; then
    ln -s "$gamedir" "$app/Resources/playground" || exit 1
fi
echo "built $app"
exit 0
