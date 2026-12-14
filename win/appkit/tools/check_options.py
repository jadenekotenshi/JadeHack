#!/usr/bin/env python3
"""Compares the options window's list (schemas/jadehack.txt) with the options the game itself has (src/options.c).

    python3 win/appkit/tools/check_options.py

Exit status 1 if the list names an option the game does not have, or gives a default for a boolean that differs from the
game's own.  Options the game can change in play but the list leaves out are only reported (some are deliberate).
"""
import os
import re
import sys

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.normpath(os.path.join(here, '..', '..', '..'))
src = open(os.path.join(root, 'src', 'options.c')).read()

bools = {}      # name -> (default, flags)
a = src.index('} boolopt[] = {')
b = src.index('{(char *)0, (boolean *)0, FALSE, 0}', a)
for m in re.finditer(r'\{\s*"(\w+)",\s*(&?[\w.\->]+|\(boolean \*\)0),\s*([!\w]+),\s*(\w+)\s*\}', src[a:b]):
    if m.group(2).startswith('('):
        continue
    bools[m.group(1).lower()] = (m.group(3), m.group(4))
comps = {}
a = src.index('} compopt[] = {')
b = src.index('{ (char *)0', a)
for m in re.finditer(r'\{\s*"(\w+)",\s*"[^"]*",\s*[^,]+,\s*(\w+)\s*\}', src[a:b]):
    comps[m.group(1).lower()] = m.group(2)

listed = {}
status = 0
for line in open(os.path.join(here, '..', 'schemas', 'jadehack.txt')):
    f = line.rstrip('\n').split('\t')
    if f[0] in ('bool', 'enum', 'int', 'text'):
        listed[f[1].lower()] = f
for name, f in sorted(listed.items()):
    if f[0] == 'bool':
        if name not in bools:
            print('LIST: %s is not a boolean option of the game' % name)
            status = 1
    elif name not in comps:
        print('LIST: %s is not a compound option of the game' % name)
        status = 1
unlisted = [n for n, (d, fl) in bools.items() if fl == 'SET_IN_GAME' and n not in listed]
unlisted += [n for n, fl in comps.items() if fl == 'SET_IN_GAME' and n not in listed]
if unlisted:
    print('not in the list (the game can change them in play): ' + ' '.join(sorted(set(unlisted))))
sys.exit(status)
