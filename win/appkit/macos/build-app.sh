#!/bin/sh
# Build JadeHack.app (the AppKit tiled interface) on macOS.
#
#   win/appkit/macos/build-app.sh [BUILD_TREE]
#
# BUILD_TREE is a configured JadeHack tree (include/, src/, dat/, util/ ...;
# default: the directory this script's repository root).  Set ARCHS="arm64
# x86_64" for a universal binary and MINVER to change the macOS deployment
# target (default 12.0, the oldest Xcode 27 supports).  The app is written to
# BUILD_TREE/JadeHack.app; its data lives in ~/Library/Application Support/JadeHack.
#
# The app is signed for use on this Mac ("ad hoc").  Set SIGN_ID to the name of
# a certificate in your keychain to sign it with that instead.
set -e
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
tree=${1:-$root}
MINVER=${MINVER:-12.0}
ARCHS=${ARCHS:-$(uname -m)}
SIGN_ID=${SIGN_ID:--}
archflags=""
for a in $ARCHS; do archflags="$archflags -arch $a"; done
cflags="-O2 -fcommon -Wno-format-overflow -I../include -mmacosx-version-min=$MINVER $archflags"

cd "$tree/src"
touch ../win/appkit/*.c ../win/appkit/*.m ../sys/unix/unixmain.c windows.c
make APPKIT=1 CFLAGS="$cflags" LFLAGS="$archflags -mmacosx-version-min=$MINVER" \
     LINK="cc $archflags -mmacosx-version-min=$MINVER"
cd "$tree/util" && make tile2x11
cd "$tree/dat" && make && make x11tiles
cd "$tree" && make dlb

app="$tree/JadeHack.app"
version=$(sed -n 's/.*HACKDIR "\/jadehack-\([0-9.]*\)\/var".*/\1/p' "$tree/include/config.h" | head -1)
[ -n "$version" ] || version=1.0
rm -rf "$app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
cp "$tree/src/jadehack" "$app/Contents/MacOS/JadeHack"
sed "s/@VERSION@/$version/g" "$here/Info.plist" > "$app/Contents/Info.plist"
cp "$here/JadeHack.icns" "$app/Contents/Resources/JadeHack.icns"
for f in nhdat dungeon quest.dat x11tiles license symbols; do
    [ -f "$tree/dat/$f" ] && cp "$tree/dat/$f" "$app/Contents/Resources/$f"
done

# The linker signs only the bare program.  Sign the finished bundle, so that
# the signature covers Info.plist and the resources too; this must stay the
# last change to the app.  Stray Finder attributes would make codesign refuse.
xattr -cr "$app"
codesign --force --sign "$SIGN_ID" "$app"
codesign --verify --strict "$app"
echo "built $app"
