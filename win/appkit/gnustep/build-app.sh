#!/bin/sh
# Build JadeHack.app, the GNUstep application bundle for the AppKit interface.
#
#   win/appkit/gnustep/build-app.sh [BUILD_TREE [OUTPUT_DIR]]
#
# BUILD_TREE is a tree in which the game has been built with the GNUstep
# AppKit port (./configure --windowports=tty,gnustep, or `make APPKIT=1
# GNUSTEP=1` in src/; default: the tree this script is in); the bundle is
# written to OUTPUT_DIR/JadeHack.app (default: BUILD_TREE).  Like the OPENSTEP
# wrapper (win/appkit/openstep/build-app.sh) it is the game binary under
# another name with the property list and icon the workspace looks at, but it
# carries its data files in Resources, because it plays in the user's own
# ~/GNUstep/Library/ApplicationSupport/JadeHack, which it fills from them the
# first time it starts (see ui_bundle_playground in win/appkit/appkit_ui.m).
# Exit status: 0 built, 1 the game is missing, 2 it has no AppKit port.
here=`dirname "$0"`
here=`cd "$here" && pwd`
root=`cd "$here/../../.." && pwd`
tree=${1-$root}
out=${2-$tree}
exe=$tree/src/jadehack
app=$out/JadeHack.app

if test ! -f "$exe"; then
    echo "build-app.sh: $exe is not there: build the game first" >&2
    exit 1
fi
if grep appkit "$exe" > /dev/null 2>&1; then
    :
else
    echo "build-app.sh: $exe was built without the AppKit port" >&2
    exit 2
fi
version=`sed -n 's/.*HACKDIR "\/jadehack-\([0-9.]*\)\/var".*/\1/p' "$tree/include/config.h" | head -1`
test -n "$version" || version=1.0

rm -rf "$app"
mkdir "$app" "$app/Resources" || exit 1
cp "$exe" "$app/JadeHack" || exit 1
chmod 755 "$app/JadeHack"
sed "s/@VERSION@/$version/g" "$here/Info-gnustep.plist" > "$app/Resources/Info-gnustep.plist"
cp "$here/JadeHack.tiff" "$app/Resources/JadeHack.tiff"
test -f "$here/JadeHack.png" && cp "$here/JadeHack.png" "$app/Resources/JadeHack.png"
# the data the game reads (the same set the playground needs)
for f in nhdat dungeon quest.dat x11tiles license symbols; do
    if test -f "$tree/dat/$f"; then
	cp "$tree/dat/$f" "$app/Resources/$f"
    fi
done
if test ! -f "$app/Resources/nhdat"; then
    echo "build-app.sh: warning: $tree/dat/nhdat is missing (make dlb first); the bundle will not run" >&2
fi
if test ! -f "$app/Resources/x11tiles"; then
    echo "build-app.sh: warning: $tree/dat/x11tiles is missing (make x11tiles first); the bundle will have no tiles" >&2
fi
echo "built $app"
exit 0
