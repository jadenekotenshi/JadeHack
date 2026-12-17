# GNUmakefile -- build JadeHack with the AppKit interface on GNUstep.
#
#   make -C win/appkit/gnustep [TREE=/path/to/configured/tree] [CC=clang]
#
# It is here and not at the top of the source tree on purpose: GNU make reads
# a GNUmakefile before a Makefile, which would hide the game's own Makefile.
#
# TREE is a configured JadeHack tree (include/, src/, dat/, util/ with their
# Makefiles: `sh sys/unix/setup.sh` makes them; default: the tree this file is
# in).  The game is built as for `make APPKIT=1`, with the Objective-C flags
# and libraries from gnustep-config (see GNUSTEP in sys/unix/Makefile.src),
# then wrapped in TREE/JadeHack.app.  GNUstep needs a compiler that reads .m
# files: clang (with libobjc2) or gcc with gobjc.  This file does not use
# gnustep-make's own rules, only gnustep-config.
#
# Targets:  all (default)  game  app  install  clean
#   install copies JadeHack.app to $(APPS), default ~/GNUstep/Applications
#   (run it with `openapp JadeHack`).  The app plays in
#   ~/GNUstep/Library/ApplicationSupport/JadeHack, which it fills from the
#   app's Resources the first time it starts.

here  := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
ROOT  := $(abspath $(here)../../..)
TREE  ?= $(ROOT)
GSCONFIG ?= gnustep-config
ifeq ($(origin CC),default)
CC    := clang
endif
APPS  ?= $(HOME)/GNUstep/Applications
APP    = $(TREE)/JadeHack.app
VERSION := $(shell sed -n 's/.*HACKDIR "\/jadehack-\([0-9.]*\)\/var".*/\1/p' $(TREE)/include/config.h | head -1)
STAMP  = $(TREE)/src/.gnustep-built
DATA   = nhdat dungeon quest.dat x11tiles license symbols

.PHONY: all game app install clean check

all: app

check:
	@command -v $(GSCONFIG) >/dev/null 2>&1 || { echo "GNUmakefile: $(GSCONFIG) not found: install GNUstep (gnustep-make, -base, -gui, -back) and source GNUstep.sh" >&2; exit 1; }
	@test -f $(TREE)/src/Makefile || { echo "GNUmakefile: $(TREE) is not configured (run sh sys/unix/setup.sh there first)" >&2; exit 1; }

game: check
	$(MAKE) -C $(TREE)/util
	@# the window code and the start-up code are compiled differently with the AppKit port
	@test -f $(STAMP) || touch $(TREE)/win/appkit/*.c $(TREE)/win/appkit/*.m $(TREE)/sys/unix/unixmain.c $(TREE)/src/windows.c
	$(MAKE) -C $(TREE)/src APPKIT=1 GNUSTEP=1 CC="$(CC)"
	@touch $(STAMP)
	$(MAKE) -C $(TREE)/util tile2x11
	$(MAKE) -C $(TREE)/dat
	$(MAKE) -C $(TREE)/dat x11tiles
	$(MAKE) -C $(TREE) dlb

app: game
	rm -rf $(APP)
	mkdir -p $(APP)/Resources
	cp $(TREE)/src/jadehack $(APP)/JadeHack
	sed "s/@VERSION@/$(VERSION)/g" $(here)Info-gnustep.plist > $(APP)/Resources/Info-gnustep.plist
	cp $(here)JadeHack.tiff $(APP)/Resources/JadeHack.tiff
	for f in $(DATA); do test -f $(TREE)/dat/$$f && cp $(TREE)/dat/$$f $(APP)/Resources/$$f; done; true
	@echo "built $(APP)"

install: app
	mkdir -p $(APPS)
	rm -rf $(APPS)/JadeHack.app
	cp -R $(APP) $(APPS)/JadeHack.app
	@echo "installed in $(APPS): start it with  openapp JadeHack"

clean:
	rm -rf $(APP) $(STAMP)
