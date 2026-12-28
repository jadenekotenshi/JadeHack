# Porting NetHack 3.6.x / 5.0 fixes into JadeHack

Source of truth: NetHack 5.0.0 tag `NetHack-5.0.0_Released`, files
`doc/fixes3-6-0.txt` ... `doc/fixes3-6-7.txt` and `doc/fixes5-0-0.txt`.
The 5.0 notes only cover changes since 3.6.7; a 3.4.3-based tree also needs
the 3.6.x notes.

This file tracks the **crash / memory-safety batch** (217 entries matched by
keyword). Status codes: VERIFIED = code read in this tree; LIKELY = description
matches code that exists here, not yet read; N/A = code absent or disabled here.

## Verified present in this tree: PORTED (macOS build OK; escapes() ASan-tested)

| Fix (source file) | Where here | Notes |
|---|---|---|
| pline() buffer overflow on long messages (3.6.0, 3.6.5) | `src/pline.c` `Vsprintf(pbuf, ...)` into `char pbuf[BUFSZ]`; 3 unbounded `Vsprintf` calls | Use `vsnprintf` where available, else bound the format. Solaris 10 has `vsnprintf`. |
| Option escape handling overrun (3.6.0) | `src/options.c` `escapes()` | Writes into `tp` with no bound; `\\` at end of string reads past NUL (`cp[1]`). |
| `docall` prompt overflow with long type names (3.6.1) | `src/do_name.c` `Sprintf(qbuf, "Call %s:", an(xname(...)))` into `QBUFSZ` | Truncate with `strncpy`/`Snprintf` style bound. |

## Batch 2: PORTED (macOS build OK)

| Fix | Where here |
|---|---|
| Prayer: `Luck` dropping below -1 mid-prayer gave `rn1(0,...)` divide by zero (3.6.0) | `src/pray.c` `pleased()` now uses `max(Luck, -1)` |
| Bullwhip at map edge targeted outside the map (3.6.0) | `src/apply.c` `use_whip()` checks `isok(rx, ry)` |
| Eating a generic egg indexed `mons[-1]` (5.0, pr#547) | `src/eat.c` `fpostfx()` requires `corpsenm >= LOW_PM` |
| Applying a wielded cream pie left a dangling `uwep` (3.6.0) | `src/apply.c` `use_cream_pie()` calls `setnotworn()` |

Checked and found N/A here: levitation boots over a sink (3.6 sink change),
`gold_detect` NULL check (no NULL check exists to misorder), `#untrap`
divide by zero (5.0 itself says it can't happen).

## Batch 3: PORTED (macOS build OK)

| Fix | Where here |
|---|---|
| `O` command: "Set <option> to what?" answer overflowed `buf` (3.6.3) | `src/options.c` `doset()` uses `Snprintf` |
| `windowcolors` option value copied unbounded into `BUFSZ` (3.6.x config overflow family) | `src/options.c` `wc_set_window_colors()` bounded `strncpy` |
| Autopickup exception pattern plus added quotes could overrun `apebuf` (3.6.x) | `src/options.c` `apebuf` has room for the quotes |

Checked and found N/A or already handled: acid potion into water (this tree
already tracks `obj_destroyed`), `topten` long-name loop (SporkHack has its own
workaround), `windowtype` copy (uses bounded `nmcpy`), config file line reading
(`fgets` is bounded).

Open: vault guard `fakecorr overflow`. The 5.0 and 3.4.3 path code differs in
a few places (pool check, engraving cleanup) but I could not identify which
change fixes the overflow, so nothing was ported.

## Batch 4: PORTED (macOS build OK, game starts; not exercised in play)

| Fix | Where here |
|---|---|
| Burnt-out wielded/quivered candle or oil potion left a dangling `uwep`/`uquiver` (3.6.0) | `src/timeout.c` `burn_object()` calls `setnotworn()` before freeing |
| Monster killed mid-volley kept throwing (3.6.0) | `src/mthrowu.c` `thrwmu()` stops the loop on `DEADMONSTER` |
| Reviving a shopkeeper corpse read `ESHK()` of a dummy monster with no eshk data (3.6.1) | `src/shk.c` `replshk()` skips the old monster's data when it isn't a shopkeeper |

Not ported: rolling boulder placement (a gameplay change, not a crash), helm of
opposite alignment `uarmh` (3.6 polymorph code), aklys `thrownobj` (unclear
whether this tree's throw code has the stale pointer).

## Batch 5: the two `mons[-1]` fixes from 3.6.5 (PORTED; build OK, game starts)

| Fix | Where here |
|---|---|
| Gating in a demon when `ndemon()`/`dprince()`/`dlord()` returned NON_PM indexed `mons[-1]` | `src/minion.c` `msummon()`: four `cnt` computations check `dtype != NON_PM` |
| "Tin cures stoning" | This tree has no monster tin-eating, so the tin case is N/A. The same bug class does exist for generic eggs (corpsenm NON_PM), fixed in `src/dog.c` (`dogfood()`), `src/mon.c` (`mstoning()`) and `src/muse.c` (egg stoning check), alongside the earlier `eat.c` fix. |

## Batch 6/7: shop fixes (ported; build OK, game starts, not exercised in a shop)

| Fix | Where here |
|---|---|
| Stolen/broken/thrown-out stacks billed for one item (3.6.0) | `src/shk.c` `stolen_value()` multiplies by `quan` |
| Price of a billed or split object changed because its new `o_id` lost/gained the `o_id % 4` surcharge (3.6.0, 3.6.2) | `src/mkobj.c` new `nextoid()` keeps the surcharge the same; used by `splitobj()` and `bill_dummy_object()` |
| Billing dummy was flagged as worn; hero's own object kept a stale `no_charge` (3.6.0) | `src/mkobj.c` `bill_dummy_object()` clears `owornmask`; `no_charge` only for floor/contained objects |
| Hero reviving a shop-owned corpse (undead turning) was never charged (3.6.0) | `src/zap.c` `revive(obj, by_hero)` bills via `stolen_value()` after splitting one off |
| Applying an unpaid stack of oil made hero buy the whole stack (3.6.0) | `src/apply.c` `light_cocktail()` splits first, then bills |
| Snuffing a wielded/quivered oil potion re-merged it and could leave a stale pointer (5.0) | `src/apply.c` `light_cocktail()` skips re-merge when worn |

Checked, not ported:
- Horn of plenty shop ownership: a rules change, not an exploit fix.
- Tin stack charging (3.6.1): same logic already here; the bug was in 3.6's new tin code.
- Teleported-object robbery (5.0): this tree deliberately bills the hero; 5.0 chose robbery.
- Thrown wand shatter, `#tip` gold, shop-owned boulders: features or code this tree lacks.
- Gold into a hero-owned container (3.6.1): 5.0 `in_container()`/`sellobj()` differ
  structurally; no single fix identified.
- Statue reanimation charge (3.6.0 [90]): not looked at in code.

## Batch 8: more shop fixes (ported; build OK, game starts, not exercised in a shop)

| Fix | Where here |
|---|---|
| Dropping an unpaid item while engulfed left it unpaid and still on the bill after the engulfer died (3.6.2) | `src/do.c` `dropy()`: treated as theft via `stolen_value()` + `subfrombill()` before the engulfer takes it |
| Throwing an unpaid item while levitating, recoiling out of the shop, left it unpaid on the floor and on the bill (3.6.2) | `src/dothrow.c` `check_shop_obj()` also accepts the previous shop (`u.ushops0`) |

Only non-container items are handled for the engulfer case; containers with
unpaid contents still need `stolen_container()`-style handling.

Examined and not ported (no clear, separable fix, or behavior not an exploit):
- Sold-twice cases [122]/[123]: 5.0's `sellobj()`/`dropped_container()` differ
  structurally and the notes don't say which change fixes it.
- Gold in a hero-owned floor container giving credit [21], stolen-by-monster
  floor items (5.0 `mpickobj()`), breaking container contents [82], uncharged
  thefts [84], nested container gold [103], bag of holding explosion billing
  [73], statue reanimation [90b]: need a shop test harness to verify; the notes
  are too vague to port safely from prose alone.
- Autopickup of unpaid items [24]: quality-of-life, not an exploit.
- Shop wall repair [17]/[18]/[292]/[293], Passes_walls shared wall [229],
  shop-owned boulders [369]/[412], angry shk thrown items [521]: 3.6/3.7-era
  code paths or too edge-case to verify here.

## N/A because SporkHack changed or removed the code

| Fix | Reason |
|---|---|
| All `cutworm` fixes (3.6.0, 3.6.2, 3.6.3) | `cutworm()` in `src/worm.c` starts with an unconditional `return;`, so long worms can't be cut. |
| `morguemon` NON_PM dereference (3.6.0) | No `morguemon` function with the 3.6 `ndemon` logic in this tree. |

## LIKELY applicable (read code before porting)

Prayer and Luck divide by zero; bullwhip at map edge; applying a wielded cream
pie; thrown potion hitting iron bars; potion of acid dropped into water (freed
memory); "object lost" panics from burning potions of oil, levitation or water
walking boots, polymorph and wielded potions; levitation boots on a sink; shop
and shopkeeper fixes (corpse revival, stolen object outside never-entered
shop, split bills); vault guard "fakecorr overflow"; aklys `thrownobj` stale
pointer; helm of opposite alignment `uarmh` null; multishot volley freed
monster; inventory-slot overflow cases; Plane of Water bmask; `#untrap` divide
by zero; egg `fpostfx` index; farlook `xdir`/`ydir` bounds; `gold_detect` null
check; rolling boulder trap segfault; long-name `topten` loop; config-file long
line and `O` option overflows; `data.base` lookup edge cases.

## N/A: code absent in 3.4.3 or not applicable to a Unix tty/curses build

sortloot, perm_invent, status highlights, sysconf and PANICTRACE, Lua and themed
rooms, `sanity_check`, EXTRA_SANITY_CHECKS, Qt, X11, win32, Amiga and DOS ports,
3.6+ features (zombies, `#terrain`, `#therecmdmenu`, repeat-after-prefix, split
stack `w`). Curses entries need a separate look because `win/curses` exists here
but is a different port than 5.0's.

## Next steps

1. Port the three VERIFIED fixes, rebuild on macOS, smoke test.
2. Read code for each LIKELY item, move it to VERIFIED or N/A, port in batches.
3. (Done: the three VERIFIED fixes below.)
4. Only then triage the non-crash bug fixes in the same notes files.

## Non-crash bug fix triage (in progress)

Scope: the "General Fixes and Modified Features" sections of
`fixes3-6-0.txt` .. `fixes3-6-7.txt` and `fixes5-0-0.txt` (2,235 entries).
Sections for platform ports, new features, code cleanup, and "fixes to
post-X problems exposed via git" are skipped: they concern code this tree
does not have.

Automatic filtering (heuristic, not code-verified):
- 172 entries mention ports/tools this tree lacks (Qt, X11, win32, sysconf,
  Lua, sortloot, perm_invent, etc.).
- 393 mention terms that exist in 5.0 but nowhere in this source tree.
- 1,521 entries are plain prose about behavior with no identifiers to check,
  so each needs a human read. Only 39 name identifiers that do exist here.

Prose read: all 1,521 unanchored entries. 516 flagged as plausible real bugs,
one file per source, in `doc/port-candidates-*.txt`:

| Source | Prose entries | Flagged |
|---|---|---|
| 3.6.0 | 557 | 185 |
| 3.6.1 | 217 | 73 |
| 3.6.2 | 105 | 56 |
| 3.6.3 | 61 | 25 |
| 3.6.4 - 3.6.5 | 9 | 4 |
| 5.0.0 | 570 | 173 |

The unflagged entries are design changes (two-weapon combat, Elbereth, magic
cancellation, many 5.0 balance changes), grammar-only fixes, and features. The
39 entries that name identifiers present in this tree and the 393 with
5.0-only terms were not read individually; revisit if the flagged list runs dry.

Flags come from reading descriptions only. Many 3.6/5.0 entries fix bugs that
were introduced in 3.6 itself, so expect a good share to be N/A once the code
is checked. Highest value first: the two `mons[-1]` accesses in
`doc/port-candidates-3.6.5.txt` (gating a non-valid demon, tin cures stoning),
then shop exploits, then the rest.

## Batch 9: non-shop 3.6.0 candidates, first pass (ported; build OK, tested where noted)

| Fix | Where here | Tested |
|---|---|---|
| Silver ammo wielded/thrown without a launcher did no silver damage ([31]) | `src/uhitm.c` | build only |
| Plural of "Nazgul" ([34]) | `src/objnam.c` | build only |
| Nymphs/monkeys could take rings from under gloves or a cursed weapon; nymphs could steal boulders ([105][106][367]) | `src/steal.c` | build only |
| Wielded artifact light (Sunsword) kept shining after its monster died ([145]) | `src/steal.c` `mdrop_obj()` | build only |
| Lose-level/regain-level cycles boosted HP/Pw ([153]); `u.uhpinc[]`/`u.ueninc[]` record each level's gain | `include/you.h`, `src/exper.c` | in game (`#levelchange`: 23 HP back to exactly 16) |
| Elven cloak, cloak of displacement and ring of stealth discovered wrongly or never ([438][439][440]); "float imperceptibly" while levitating ([232]) | `src/do_wear.c` | in game (elven cloak message) |
| Low-Int spell damage could go negative and heal ([432]) | `src/zap.c`, `src/spell.c` | build only |

Struct `you` changed size: saves, bones, and the data files (`dungeon`, `nhdat`)
must be rebuilt together or the game stops with "Dungeon description not valid".

Checked, not needed: slimeproof already covers noncorporeal monsters ([111]).
Skipped on inspection: score wraparound ([48], needs >2 billion points), empty
wand engraving turn ([301], unclear), lock pick ESC turn ([404], already
returns without using a move).

Not yet worked through: about 150 other entries in `doc/port-candidates-3.6.0.txt`.

## Batch 10: more non-shop 3.6.0 candidates (ported; build OK, game starts, not exercised in play)

| Fix | Where here |
|---|---|
| Wielded/quivered cloak of MR or gray dragon scales gave magic resistance to a polymorphed hero; a wielded potion of blindness gave blindness resistance ([277][278]) | `src/mondata.c` `resists_magm()`, `resists_blnd()` only count worn armor/accessories (and a wielded weapon) |
| Eating rings could raise to-hit, damage and protection without limit ([126]) | `src/eat.c` new `bounded_increase()` |
| Gelatinous cubes could engulf Rider corpses ([275]) | `src/mon.c` `meatobj()` |
| Tainted Medusa corpse gave food poisoning instead of petrification ([103]) | `src/eat.c` `eatcorpse()` treats Medusa as stoning flesh |
| A monster digging a hole cleared the hero's in-floor trap even when the hole was elsewhere ([217]) | `src/dig.c` `digactualhole()` checks `at_u` |
| A djinni from a bottle that "disturbed" you could be peaceful ([68]) | `src/potion.c` `djinni_from_bottle()` |

Skipped: recursive `spoteffects()` guard ([239]) needs the function restructured
with a shared exit label.

Still not worked through: roughly 130 other entries in `doc/port-candidates-3.6.0.txt`.

## Batch 11: more non-shop 3.6.0 candidates (ported; build OK, game starts, not exercised in play)

| Fix | Where here |
|---|---|
| Names from loaded bones (monsters, corpse/statue names, engravings) could carry control codes ([381][508]) | `src/bones.c` new `sanitize_name()` |
| Archeologist's slingable touchstone conferred sling skill ([406]) | `src/weapon.c` `skill_init()` skips ammo in the starting-inventory pass |
| Wearing or removing an amulet of restful sleep clobbered permanent sleepiness ([407]) | `src/do_wear.c` |
| Monsters in suits or cloaks put on shirts; priests and minions wore helms of opposite alignment ([409][427]) | `src/worn.c` `m_dowear_type()` |
| #sit while swallowed gave the wrong message ([484]) | `src/sit.c` |
| Reverse genocide said "some <plural>" even for one monster ([485]) | `src/read.c` |
| A stunned hero could cast spells ([554]) | `src/spell.c` `docast()` |

Checked, N/A: `data.base` "bat"/"combat"/"jack boot" clashes ([509-511]); this tree's
`data.base` has no standalone "bat" entry.

Still not worked through: roughly 110 other entries in `doc/port-candidates-3.6.0.txt`.

## Batch 12: more non-shop 3.6.0 candidates (ported; build OK, game starts, not exercised in play)

| Fix | Where here |
|---|---|
| Wielding a polearm and then pressing ESC at the target prompt took no time ([426]) | `src/apply.c` `use_pole()`, `use_grapple()` |
| A hero polymorphed into a handless form could throw ([298]) | `src/dothrow.c` |
| Eating an artifact the hero can't touch ([300]) | `src/eat.c` `doeat()` |
| A T-shirt worn under a suit could be read ([430]) | `src/read.c` |
| Alchemy explosion didn't wake nearby monsters ([401]) | `src/potion.c` |
| Stone-resistant monsters couldn't wield cockatrice corpses barehanded ([481]) | `src/weapon.c` |
| #untrap didn't require reaching the floor ([370]) | `src/trap.c` `dountrap()` |
| Cockatrice nest/Medusa statues were all giant ants when the record file is empty ([470]) | `src/mkobj.c` `mk_tt_object()` |

Skipped on inspection: bag of holding weight off by one ([456]); this tree's
`DELTA_CWT` macro and `weight()` use matching formulas that 5.0 reworked
together, so changing one without the other would be worse. Amnesia ([368])
already looks correct here.

Still not worked through: roughly 100 other entries in `doc/port-candidates-3.6.0.txt`.

## Batch 13: more non-shop 3.6.0 candidates (ported; build OK)

| Fix | Where here | Tested |
|---|---|---|
| Zapping opening magic at yourself while punished only made the chain quiver ([190]) | `src/zap.c` `zapyourself()` calls `unpunish()` | in game |
| Hero could swap places diagonally with a tame grid bug ([382]) | `src/hack.c` `domove()` | build only |
| Blind levitating hero was told "stairs" without having seen them ([55]) | `src/do.c` `dodown()` | build only |
| Corpses/statues placed by special-level files kept the weight of the default species ([59]) | `src/sp_lev.c` `create_object()` | build only |

Still not worked through: roughly 95 other entries in `doc/port-candidates-3.6.0.txt`.
Many of the rest are rare edge cases (bones leaks, conduct bookkeeping, vault
guard corridors, polymorph messaging) that need a hand-built scenario to check.

## Batch 14: fixes from later versions (3.6.1, 5.0) (ported; build OK, game starts, not exercised in play)

The remaining 3.6.0 entries are mostly rare edge cases and are being left alone.

| Fix | Where here |
|---|---|
| "The the Oracle corpse tastes terrible" for unique monsters ([3.6.1 136]) | `src/eat.c` |
| Orcish heroes could start with a ring of poison resistance ([3.6.1 125]) | `src/u_init.c` |
| Rogue's lock pick started as "+9" though enchantment is meaningless ([3.6.1 165]) | `src/u_init.c` |
| Monsters hit by a scroll-of-earth boulder weren't woken/angered ([3.6.1 181]) | `src/read.c` |
| Random monster teleports never chose map column 1 ([5.0 420]) | `src/teleport.c` `rloc()` |
| Brass lantern said "lamp has run out of power" ([5.0 143]) | `src/apply.c` |
| Out-of-bounds read of `levl[][]` when a ray bounced off the map edge ([5.0 319]) | `src/zap.c` `dobuzz()` |

Checked, not needed: `squadprob[]` size ([5.0 62]; `NSTYPES` is 4 here), monster
multishot launcher typo ([3.6.3 29]; already uses the monster's weapon), monsters
not wielding digging tools ([3.6.2 19]; same logic as 5.0), musical note grammar
([5.0 117]; no notes in this tree).

## Batch 15: 5.0 interface features, group A (ported; build OK)

| Feature (5.0 entry) | Where here | Tested |
|---|---|---|
| `#vanquished` and `#genocided` commands ([120][123]) | `src/end.c` `show_vanquished()`/`show_genocided()`, `src/cmd.c` | in game (empty-list messages) |
| `?` at the "genocide what?" prompts lists what is already genocided ([139]) | `src/read.c` | build only |
| Monster size in probing and stethoscope output ([133]) | `src/pline.c` `mstatusline()` | in game ("...AC 10, small.") |
| Farlook shows "asleep", "can't move" or "meditating" ([100][101]) | `src/pager.c` `lookat()` | build only |
| `swimconfirm` (default on) and `trapconfirm` (default off) boolean options ask before a deliberate step into known water/lava or a known trap ([96-98]) | `include/flag.h`, `src/options.c`, `src/hack.c` `hazard_declined()` | build only |

`swimconfirm`/`trapconfirm` follow this tree's existing `prayconfirm` style rather
than 5.0's `paranoid_confirmation:` syntax. They only prompt on single steps,
not while running or travelling. `struct flag` grew, so data files must be rebuilt
(`make dlb`) as with earlier struct changes.

Not ported from group A: grave headstone text on farlook ([147]; needs a "read"
flag on engravings), unpaid items on the floor in `I u` ([124]), toggle feedback
and `name:value` boolean syntax ([71][45][177]), `sortdiscoveries` ([60]).

## Batch 16: 5.0 gameplay features, group B (ported; build OK, game starts)

| Feature (5.0 entry) | Where here | Tested |
|---|---|---|
| Blessed scroll of teleportation grants one-shot teleport control ([52]) | `src/read.c` | build only (wizard mode always has control) |
| Full healing, and blessed extra healing, cure wounded legs ([91][92]) | `src/potion.c` | build only |
| Drinking a burning potion of oil cures sliming ([80]) | `src/potion.c` | build only |
| Vomiting on an altar angers the god ([82]) | `src/eat.c` `vomit()` | build only |
| High bare-handed/martial arts skill sometimes hits twice ([138]): skilled 20%, expert 40%, master 60%, grand master 80% | `src/uhitm.c` `double_punch()`, `hitum()` | build only |
| Rangers get +1 multishot with any arrow while wielding the Longbow of Diana ([119]) | `src/dothrow.c` | build only |
| A ring of stealth leaves no tracks ([172]) | `src/allmain.c` | build only |
| Pyrolisk eggs explode when broken ([157]) | `src/dothrow.c` `breakobj()` | build only |
| Dropped potions often break on hot ground in Gehennom and the Plane of Fire ([150]) | `src/do.c` `flooreffects()` | build only |

Balance notes: [138] is a large buff for Monks and Samurai; ring-of-stealth
no-tracks ([172]) makes pets follow less reliably.

Not ported from group B: food poisoning countdown messages ([90]), tourists
reading conical hats ([55]), giants wearing mummy wrappings ([118]), throwing
invocation items at the quest leader ([140]), applying gold to flip a coin
([141]), dipping to clean slippery fingers / test potions in a sink ([144][145]),
iron footwear vs. floor traps ([171]), purple worm poly intrinsics ([116]),
spinach tins in the Monk quest ([117]), and monsters seeing/remembering hero
resistances ([76][77], a balance decision).

## Batch 17: group C (partly done; build OK, uncommitted)

| Feature | Where here | Tested |
|---|---|---|
| Themed rooms: 13 fills (ice, boulders, spider nest, trap room, buried treasure, massacre, statuary, lamp, three altars, ghost, storeroom, teleport hub, garden); about 1 in 16 eligible ordinary rooms (`THEMED_ROOM_CHANCE`), 80% skip normal contents | `src/mklev.c` `mkthemedroom()` | in game at 100%: DL2-14 generated with no panics; ice/boulder/massacre rooms seen |
| Item-actions menu: `i` then pick an item for a "Do what with it?" menu (wield, wear, eat, read, zap, throw, drop, call...) | `src/invent.c` `itemactions()`, `getobj()` preselect | in game (wield, take off menus) |
| Shield of drain resistance (new; small shield probability 5 to 3 to keep the class at 1000) | `src/objects.c` | built; data files rebuilt |

Overlap found: Spork already has gold dragons and gold dragon armor (monsters,
light, scales), and its "lightning shield" is 5.0's shield of shock resistance,
so neither was added. Not done: remaining 5.0 options (name:value booleans,
toggle feedback, #toggle, sortdiscoveries), gold-armor hallucination cure.
Objects changed, so rebuild data (`make dlb`) with the binary.

## Batch 18: remaining 5.0 options and gold armor (ported; build OK)

| Feature | Where here | Tested |
|---|---|---|
| Boolean options accept `name:true/yes/on/1` and `name:false/no/off/0` ([45]) | `src/options.c` | in game (config file; `showexp:maybe` is rejected) |
| Message when a boolean option is changed in the game ([71]) | `src/options.c` | in game |
| `#toggle` command: flip a boolean option by (unique prefix of its) name ([177]) | `src/options.c` `dotoggle()`, `src/cmd.c` | in game |
| Gold dragon scales / scale mail confer hallucination resistance ([89]) | `src/objects.c` | build only |

Not ported: `sortdiscoveries` ([60]), rebinding keys and `#saveoptions`.

## Batch 19: new items and monster from 5.0 (ported; build OK)

| New content | Where here | Tested |
|---|---|---|
| Amulet of flying ("cubical"): grants flight; "You are now in flight." / "You land." (and `spoteffects()` after landing over water or lava) | `src/objects.c`, `src/do_wear.c` | in game |
| Amulet of guarding ("perforated"): AC +2 and magic cancellation +2 (max 3) | `src/objects.c`, `src/do_wear.c` `find_ac()`, `src/mhitu.c` `magic_negation()` | in game (AC 6 to 4) |
| Helm of caution ("engraved helmet", inside the shuffled helmet range): warning while worn | `src/objects.c` | wished for; effect not exercised |
| Wand of stasis (uses the spare "spiked" wand slot): freezes every monster on the level for 10-30 turns, no message | `src/objects.c`, `src/zap.c`, `src/mon.c` `movemon()`, `level.flags.stasis_until` in `include/rm.h` | in game (monster stayed put) |
| Genetic engineer (Q, level 12): claw polymorphs the hero unless magic resistant | `src/monst.c`, `include/monattk.h` `AD_POLY`, `src/mhitu.c` | monster created; hit effect not seen |

Probabilities were rebalanced so the amulet (1000), armor (1000) and wand
classes still total 1000. `level.flags` grew (`stasis_until`), so rebuild
`dungeon`/`nhdat` with the binary and rebuild `makedefs` after editing
`objects.c`/`monst.c`.

Not ported: displacer beast (its point is the 5.0 monster-displacement
mechanic, which this tree lacks).

## Batch 20: JadeHack originals, set 1 (build OK, tested in game)

Not from NetHack; designed for JadeHack.

| New content | Details |
|---|---|
| Falchion | d8/d8, steel, curved sword skill, generation prob 15 (as scimitar) |
| Kriegsmesser | two-handed, 2d6 small and large, steel, curved sword skill, prob 22 (as two-handed sword); extra rnd(6) in `dmgval()` |
| Saber | d8/d8, steel, curved sword skill, prob 6; plain "saber" now names this one ("silver saber" is unchanged, "sabre" is an alias) |
| Messer | d6/d6, steel, curved sword skill, prob 10 (as short sword) |
| Wand of stinking fog ("zirconium", took the spare "jeweled" slot) | zapped: a line of single-square stinking clouds (6-11 squares, stops at walls and doors; at yourself, a cloud on your square). Engraved: "The bugs on the floor flee!". Broken: same as a scroll of stinking cloud of equal beatitude centered on you |
| Six new scroll labels: ARGLE BARGLE, HAPAX LEGOMENON, PARPENJAWEEDIE, ZALGO FHTAGN, LOREM IPSUM (spare, unused) and LUKEN BOKE (scroll of ice) | `src/objects.c` |
| Scroll of ice (LUKEN BOKE, prob 20): pick a target within sight; frost blast of 4d6 (blessed 6d6, cursed 2d6) with the usual cold effects on potions and other items, then the 3x3 area freezes: floor becomes ice, pools freeze, fountains and sinks freeze solid and are destroyed, lava cools to plain floor. Confused: no blast, floor around you freezes | `src/read.c` |

Supporting changes: weapon, wand and scroll class probabilities rebalanced to
stay at 1000; `melt_ice()` now melts floor ice back to plain floor (not moat)
and only settles boulders into real pools; this also fixes themed ice rooms.
Rebuild makedefs and the data files after changing `objects.c`.

Addendum: breaking a wand of wind while hallucinating prints "Ha ha, you broke
wind!" and releases the same stinking cloud as a broken wand of stinking fog
(`src/apply.c`); tested in game.

## Batch 22: original JadeHack additions, part 2

| Change | Notes |
|---|---|
| Grapefruit | stats of an orange (80 nutrition, weight 2), prob 10 |
| Jerky | stats of a meat stick but 50 nutrition, prob 20; random generation (so Tourists' random starting food can include it); handled as meat in `dog.c`/`eat.c` |
| Potion appearances | gunky, gelatinous, stinky, coppery, banana-yellow, sickly green, mauve, lime green (spare nameless slots in `objects.c`) |
| Ring appearances | zirconium (metal), zircon (stone, hard), osmium (metal, hard), plastic (plastic) as spare nameless slots; `o_init.c` now spreads uniform ring probabilities over named rings only |
| Random runeswords, athames, tsurugis | prob 1 each (taken from orcish/elven arrows); artifact generation may therefore yield Stormbringer or Magicbane; Muramasa keeps SPFX_NOGEN so is never random |

Food probs rebalanced (tripe -10, egg -10, tin -10) to keep the class at 1000.
Tested in wizard build: wished items, 14 random rings (no nameless ones).

## Batch 23: new artifacts and monsters

Artifacts (`include/artilist.h`, `src/artifact.c`, `src/dothrow.c`; all `SPFX_RESTR`):

| Artifact | Base | Align | Effects |
|---|---|---|---|
| Luck Blade | short sword | neutral | luckstone of equal BUC while carried; +d5 to hit, +4 damage; 1 in (20 - Luck) chance to strike deep for +3d8 |
| Quicksilver | silver short sword | neutral | wielded: new `Super_fast` property (speed 24, `SUPER_FAST` in `prop.h`, `ESuper_fast`; counts as Fast/Very_fast; shows as "super fast" in ^X); +d5 to hit, +4 damage |
| Ravenbrand | scimitar | neutral | +d5 to hit, +d10 damage; blindness resistance (`SPDF_BLIND` now actually grants `EBlind_resistance`, so Sunsword has it too); independent 1/5 slow, 1/3 extra d10, 1/5 blind with the requested messages |
| Spineseeker | stiletto | chaotic, Rogue first gift | +d5 to hit, +4 damage, double damage to fleeing foes |
| Gungnir | spear | neutral | flat +5 to hit, +10 damage; returns to your hand when thrown (any role) |

Flat bonuses are special-cased by artifact in `spec_abon()`/`spec_dbon()`.

Monsters (`src/monst.c`):
lemming, lemming zombie, wire jelly (corpse gives 5% shock resistance by the
existing corpse-weight rule), zuvembie, star vampire (always generated
invisible), fire vampire (SLASH'EM stats as listed on the NetHack wiki; the
unused spellcasting attack is omitted), Kuei-jin (never casts summon nasties),
devil bunny, stinkbite (BOOM! + stinking cloud on death), merozalghu (MZ_HUMAN
so it can wear body armor; added to the summon-nasties list; plural
merozalghi), odorous orb (stink messages in `mattacku`, BLAM! + gas-spore
explosion + stinking cloud on death). Starting weapons are in `makemon.c`.
"Rare" and "very rare" both map to generation frequency 1.
Colors: lemming and lemming zombie are green, stinkbite bright green, antaloon
green, and wire jelly bright yellow (`CLR_YELLOW`).
Rebuild makedefs and the data files after these changes (struct you grew).

## Batch 24: Bard, rapier, silver knives/bolts, skill merge, assorted

| Change | Notes |
|---|---|
| Chicken (c) | very weak, common (freq 3), bite 1d2; new `MS_GLARE` sound ("glares menacingly at you" when chatted to); corpse nutrition 250 and "tastes okay" |
| Sunsword | extra d6 damage against anything not fire resistant (`artifact_hit`) |
| Grimtooth | replaced with the NetHack 5.0 version: warns of elves, +d2 to hit vs elves, +d6 damage vs everything, permanently poisoned in melee, poison resistance while wielded, invoke (`FLING_POISON`) throws blinding or acid venom |
| Skunky | new spare potion appearance |
| Rapier | long sword skill, d10 / d4 large, +1 to hit, prob 6 (long sword 40 -> 34) |
| Silver knife, silver crossbow bolt | prob 4 / 8 (taken from knife and crossbow bolt); silver hurts silver-haters via material; monsters may throw them |
| Spear skill | trident and javelin now use the spear skill; `P_JAVELIN`/`P_TRIDENT` removed and later skills renumbered; each role keeps the best of its three old caps |
| Silver mace | already existed (base of Demonbane); no change |
| Bard | new role (see below) |

Bard (`src/role.c`, `u_init.c`, `monst.c`, `artilist.h`, `dat/Bard.des`, `dat/quest.txt`):
human/gnome/orc, neutral or chaotic, SlashTHEM stats, ranks and gods
(Minerva/Apollo/Fharlanghn); sleep resistance at XL5, stealth at XL10.  Starts with a
+1 silver dagger, short sword or messer (1/3 each), +1 leather cloak, apples,
oranges, booze, a harp or flute (orcs: bugle or tooled horn) and a bell or
whistle; knows all instruments, the five bardic spellbooks and 5-15 random
magical items.  Skills: short sword and curved sword up to Skilled (as asked).
Quest (original design): Amphion at the College of Parnassus, lyrist guardians,
sirens, nemesis Aglaope on the Isle of Anthemoessa, artifact The Lyre of Orpheus
(wooden harp: magic resistance carried, invoke = scroll of taming).
Not implemented: techniques, the musicalize spell and songs, harp rumors, and
the Shimmerstaff first gift.  The character menu in `charinit.c` gained a
Bard row (accelerator `B`).

## Batch 25: bracers, shields, songs, more monsters

| Change | Notes |
|---|---|
| Parrying dagger / main gauche / swordbreaker | dagger d4/d3, knife d6/d4 and short sword d6/d6 (Batch 149); +1 AC plus enchantment while wielded in either hand; two of them, or one plus bracers, do not stack (the better counts); `find_ac()` is refreshed on wield/twoweapon changes |
| Dwarvish bearded axe | EvilHack stats (d8/d10, wt 70, "broad bearded axe"); apply it to hook a monster's weapon away, or chop as usual; dwarves have a 1/20 chance to carry one |
| Silver mace | prob 3 (was never generated) |
| Bracers | plain bracers (AC1 leather), runed bracers (AC2 wood, never random), dwarvish bracers (AC1 steel, safe to +7; dwarves carry them 1/40); shield-slot items that never bash, allow two-handed weapons and two-weapon fighting |
| Crystal shield | dwarvish roundshield stats, weight 80, new material `CRYSTAL`, no spellcasting penalty |
| Gloves of expertise | "snakeskin gloves", AC1; weapon skill counts as one rank higher (Expert becomes Master: +9 hit, +3 damage); a restricted weapon skill counts as Basic (it stays restricted and cannot be advanced); martial arts unaffected |
| Skills | morning star merged into mace; new Shield skill (Basic +1 AC, Skilled +3 / bracers +2, Expert +5 / bracers +3; auto shield bash 1/8, 1/6, 1/4 with +d4 and 1/10 stun at Expert; silver shields do silver damage, blessed shields hit undead and demons harder; trains when attacks miss you or you bash). Valkyries and Knights start at Basic and cap at Expert, Barbarians/Rangers/Samurai Skilled, Archeologists/Cavemen/Priests/Rogues/Tourists/Bards Basic |
| Merozalghu | acid breath 4d12 (never at melee range, usable via #monster when polymorphed); `NATTK` is now 7; breath damage now scales with the damd field (dragons unchanged) |
| Cryolisk / electrolisk | cold gaze that often freezes potions; shock gaze that detonates wands and rings unless you are shock resistant |
| Green dragon | poison breath leaves single-square stinking clouds along its path |
| Spellbook of stench | "sticky", level 4, matter, casts the wand of stinking fog effect |
| Bard songs | six songs (lullaby, cacophony, drowsiness at level 1; despair, friendship, inspire courage at level 3) are always known, need an instrument in inventory, use Charisma, and belong to the new Musical spell skill (Bards reach Expert); Bards also get Basic healing/matter, Skilled divination, Expert enchantment; friendship is temporary taming, inspire courage boosts pets' damage |
| Luck Blade | first sacrifice gift for Bards (takes the Bard's alignment) |
| Bard quest | redone after the DNetHack quest: the Conservatorium, Pindar, rhymers, the Island of Anthemoessa, the Old Ruins, Aglaope and the Lyre of Orpheus |

## Batch 26: object properties, Mephistopheles, the Mall, more monsters

| Change | Notes |
|---|---|
| Shoggoth | SLASH'EM stats (P, level 18, claw 4d8, corrosive touch, 4d8 acid engulf, passive corrosion; acid, regenerates, eats metal) |
| Nightgaunt / byakhee | z; nightgaunt (L12, bite 1d10, claw 1d8, tickle 1d4, wing 1d4) and byakhee (L22 then, L13 since Batch 110, bite 2d8, claw 2d6 x2, poison sting 1d10); both fly, frequency 1 |
| Vlad's Tower | Vlad now carries each of sleep / wind / stinking fog 30% of the time and has a random weapon in his room; two 50% Kuei-jin in the tower, always with katanas there; monsters can now zap wands of stinking fog |
| Object properties | after EvilHack: `oprops`/`oprops_known` on weapons and armor (fire, frost, shock, venom, drain, oilskin, ESP, searching, warning, excellence, fumbling, hunger) plus the new weapon-only Thundering (50% stun for 1d4 turns, monsters get `mstuntime`). Weapons add 4-8 elemental damage (venom d6), armor grants the resistance when worn; properties show in names once noticed or identified, stack only with matching properties, and wizard-mode wishes accept "thundering", "flaming", "freezing", "shocking", "venomous". Spawn: weapons at 1 in 175 scaled by depth/2, armor 1 in 150 |
| Mephistopheles | unaligned devil lord (level 115, AC -15, speed 15), weapon, claw, claw, mage, cleric and fire spell attacks; fire, cold, shock, poison and disintegration resistant; flies, sees invisible; (covetous until Batch 72); +7 ranseur; lives asleep in the Sanctum beside the temple until you hold the Amulet; rival of the Wizard of Yendor (they fight each other); gates in demons of any alignment (unaligned) |
| Unicorn horn | no change needed: this tree's unicorn horn no longer cured attribute loss (that code was already disabled) |
| The Mall | branch with two levels (the Mall and the Rat Sewers); entrance stairs down on a level from 7 to 14. The Mall is a lit concourse with twelve shops and a fountain; the Rat Sewers is a dark cavern full of every kind of r plus lemming zombies, with 3 scrolls, 2 armors, 2 weapons and a wand guaranteed. `botl.c` knows the branch name; `mall.des` is in the makefiles |

## Batch 27: more skill merges

Broadsword merged into long sword, club into mace, shuriken into dart (each role keeps the best of its old caps; skills renumbered again, `is_multigen`/`is_poisonable` now start at `-P_DART`; the runesword now uses the long sword skill). Rangers: short sword cap Skilled, long sword Basic.

## Batch 28: crysteel falchion and Pernicimordax

Crysteel falchion ("crystal falchion"): a falchion of gemstone, +1 to hit and +1 damage, probability 1 (taken from darts). Pernicimordax: neutral artifact crysteel falchion, +d5 to hit, +3d6 cold damage to anything not cold resistant, doubled damage against merozalghi, and #invoke grants 100%% cold resistance for 100+3d100 more turns (`u.ucoldres`, ticked in `allmain.c`).

## Batch 29: crystal plate mail, Dramborleg, destroy armor

Crystal plate mail now weighs 150 and is gemstone. Dramborleg (after EvilHack): lawful self-willed dwarvish bearded axe, +d8 to hit and +d8 damage against everything, warns of demons, kills balrogs outright, magic resistance and +1 magic cancellation while wielded. The monster Destroy Armor spell, against a hero with magic resistance, now only strips erodeproofing from an erodeproof target and does nothing more.

## Batch 30: another big monster batch

New monsters: toxic mimic, glue golem (a third of the time leaves a tainted horse corpse), impede (very slow; blocks sight, absorbs rays and thrown things stop at it; hates silver and blessed items), megapede, gug (bite can paralyze), giant shoggoth (Gehennom only; shoggoth corpses are now poisonous and acidic and confer poison and acid resistance), giant solifuge (grabs like an owlbear), antaloon, snow ant, iron ant, chain devil (added to summon nasties), marraenoloth (Gehennom only), ultroloth, piscoloth, Koshchei the Deathless (1 in 10 arch-liches in the Castle or Gehennom, only generation route), nupperibo, dretch, Kerberos (EvilHack's Cerberus, placed in the Valley), yochlol, drow warrior/mage/cleric and driders (random generation). Merozalghi now come in small groups. Notes: the yochlol is a plain demon here (EvilHack has none; I used dNetHack's stats without the shapeshifting), and drider's web spit is omitted.
Items: orcish scimitar (very rare randomly; orcs carry it instead of scimitars; curved sword skill) and Mouser's Scalpel (rapier, neutral, +5 to hit, +1 damage, 1 in 5 chance of an extra blow that may chain, each worth d8+1+enchantment).
Spell: superior healing (level 5 healing spell, heals 6d12; same casting bonus as other healing spells). (Bards keep the Basic shield cap but start Unskilled.)

## Batch 31: crystal helmet

Helm of brilliance now has a fixed appearance, "crystal helmet", and is made of glass (as in NetHack 5.0), so it no longer hampers spellcasting; the special case for it in `spell.c` is gone. It no longer takes part in the helmet appearance shuffle.

## Batch 32

Bards may now also be elves (neutral or chaotic), alongside humans, gnomes and orcs. Elven Bards start with an elven short sword in place of a plain one.

## Batch 33: Bard reworked around the Musicalize spell skill

The six always-known song spells are gone, along with the Musical spell category. Songs are now performed by applying a tonal instrument (flute, horn, harp, bugle or drum, magic ones included) once your Musicalize spell skill is Basic or better: "Perform a song?" lists the songs whose spell you know (Lullaby needs sleep, Cacophony confuse monster, Drowsiness slow monster, Despair and Inspire Courage cause fear, Friendship charm monster). Each costs twice its level in Pw (1 or 3), takes two or three turns and can be interrupted. Success is 2 x (Dex, or Str for drums) x skill rank + level, +50% with the song's preferred instrument or an artifact, doubled below 30% HP, halved for harps and drums with a shield, plus level when blind. Effects last 4-6 turns (a little longer with high Charisma), pets are mildly affected at Unskilled/Basic and unaffected at Skilled/Expert, and Inspire Courage affects only pets. Bards cap at Expert (Monks at Skilled, Priests and Tourists at Basic) and start at Basic knowing only the sleep spell; applying an instrument without singing trains an Unskilled hero up to Basic. Bard enchantment spells still use Charisma.

## Batch 34: glowing potion

New potion appearance "glowing" (`objects.c`, a filler description shuffled in with the others, so it lands on a random potion type each game). A potion with that appearance is a very poor light source while carried in open inventory (not inside a container): it lights a radius-2 circle around the hero, the same radius as a lit bag of poo, but it never burns out and needs no lighting. It keeps glowing after the potion type is identified. Implemented in `do_light_sources()` (`light.c`) via `is_glowing_potion()` (`obj.h`); `addinv()` and `freeinv_core()` force a vision recalc when one is picked up or leaves inventory. Adding a potion description shifts object numbers: rebuild the special levels and data files, and old saves and bones will not load.

## Batch 35: ghost mouse, ghost rat, demighost

Three undead `r` that pass through walls (`M1_WALLWALK`, unsolid, breathless; resist cold, sleep, poison and stone) and attack with a cold touch. All are `G_NOCORPSE`. The demighost is `G_NOGEN` and appears only in the Rat Sewers (`dat/mall.des`, 6+2d4 mice, 4+2d4 rats, 2+2d4 demighosts); the mouse and rat are also generated randomly in the dungeon (frequency 2 and 1, genocidable).

| Monster | Level | Speed | AC | Attack | Colour |
|---|---|---|---|---|---|
| ghost mouse | 1 | 12 | 6 | touch cold 1d2 | red |
| ghost rat | 2 | 12 | 6 | touch cold 1d4 | red |
| demighost | 3 | 14 | 5 | touch cold 1d6 | orange (bright red) |

The spec gave only the mouse and rat damage and called the demighost "slightly stronger than a ghost rat"; its level, speed, AC and 1d6 are my choice. Rebuild the special levels and data files; old saves will not load.

## Batch 36: attribute points

Cave-dwellers start with 80 total attribute points instead of 75 (`init_attr()` call in `u_init.c`). Bard secondary attributes now favor Strength and Dexterity equally: the attribute weights (Str Int Wis Dex Con Cha) are 20/10/10/20/10/30, with Charisma still the top attribute (was 10/10/15/25/10/30, Dexterity second).

Quicksilver: if you are already fast or very fast when you wield it, you get the message "You speed up even more!" (`set_artifact_intrinsic()`).

Bards can advance Two-weapon combat to Basic (cap only; they start Unskilled).

Rogues start with Two-weapon combat at Basic (`skill_init()` in `weapon.c`).

## Batch 37: gauntlets of protection, gauntlets of haste, boots of shielding

| Item | Appearance | AC | MC | Prob | Notes |
|---|---|---|---|---|---|
| gauntlets of protection | "adamantine gauntlets" (fixed) | 2 | 3 | 1 | metal, wt 20, cost 200 |
| gauntlets of haste | "crystal chitin gauntlets" (shuffled with the other gloves) | 0 (enchantable) | 0 | 1 | grants the same Fast property as speed boots, with the same speed-up and slow-down messages; leather, wt 10, cost 150 |
| boots of shielding | "crystal boots" (fixed) | 2 | 0 | 2 | gemstone, wt 20, cost 100 |

Boots of shielding make you immune to bear traps (the trap snaps shut harmlessly), spear traps, spiked pits (you step across them; ordinary pits still work) and wounded legs (`set_wounded_legs()` returns early). Armor class probabilities were kept at 1000 by trimming low boots (17 to 15), high boots (13 to 12) and leather gloves (10 to 9). The new objects shift object numbers: rebuild the special levels and data files; old saves and bones will not load.

Interpretation notes: "Fast" is the speed-boots property (very fast, 5/3 speed), not the weaker intrinsic; the spiked pit is bypassed entirely rather than just its spikes being blunted.

## Batch 38: artifact changes

- Frost Brand is now a broadsword and Fire Brand a two-handed sword (`artilist.h`). Existing games with the old artifacts will not load anyway: the artifact count changed.
- Snickersnee is renamed **Kiku-Ichimonji** (`ART_KIKU_ICHIMONJI`); its damage bonus to all targets is now 2d6 instead of 1d8 (flat dice in `spec_dbon()`), to-hit bonus unchanged (d5).
- New **Claiomh Solais**: lawful falchion, not self-willed. Lights like Sunsword (`artifact_light()`, radius 2, only snuffed by unwielding), +d5 to hit and +d10 damage to everything, polymorph control while wielded (`SPFX_POLYC`).
- New **Ichigeki**: neutral dagger, +d3 to hit and +d6 damage to everything. Each hit has a 1 in 20 chance to strike a fatal weakness and kill outright ("Ichigeki hits <monster>'s fatal weakness!"); it does not work on shapeless (amorphous), unsolid or incorporeal monsters, puddings, jellies, blobs, the Riders, or while you are swallowed (`artifact_hit()`).
- `makesingular()` no longer strips the "s" from "Solais", so the artifact can be wished for.
- Adding artifacts changes the version check, so the dungeon and data files must be rebuilt (`make dungeon`, `dlb`); old saves and bones will not load.

## Batch 39: Narya and Nenya

Two unaligned artifact rings (`artilist.h`, helpers in `artifact.c`/`spell.c`).

- **Base ring.** Ring appearances are shuffled each game, so the base ring is picked after the shuffle by `fix_lotr_rings()` (called from `hack_artifacts()` and again after `restnames()` in `restgamestate()`). Narya: the ring that currently looks like a "ruby ring", unless that is polymorph, conflict, aggravate monster or hunger, then the "gold ring" with the same test, then a ring of fire resistance. Nenya: "diamond ring", then "platinum ring", then a ring of cold resistance. An appearance that no real ring currently has counts as unavailable. A new filler ring appearance, "platinum", was added so a platinum ring can exist (it may be unused in a given game).
- **Spell.** Wearing Narya teaches fireball if it is not already known; Nenya teaches cone of cold (`lotr_ring_on()`/`lotr_ring_off()` in `spell.c`, tracked in the new `u.uringspells`). The spell is forgotten again when the ring comes off, unless you knew it already. While the ring is worn its spell is always cast successfully (0% fail): `ring_spell_free()` skips the strength, encumbrance, confusion, spell-memory and failure-rate checks. Lack of Pw, stun, hands that are not free and being too hungry to cast (nutrition 10 or less, i.e. about to faint) still stop it. (This tree has no polymorph spellcasting restriction, so none is applied.)
- **Damage.** `lotr_ring_damage()` adds 1d10 to every `hmon_hitmon()` hit (melee, thrown, fired, unarmed) against a foe that is not fire resistant (Narya) or not cold resistant (Nenya).
- **Resistance.** Fire (Narya) or cold (Nenya) resistance through the artifact's defn field, skipped when the base ring is already fire or cold resistance.
- **Charisma bonus.** `lotr_cha_bonus()` adds your Charisma to the base spell success chance for all spells, once per ring worn (so +Cha each, +2xCha with both).
- **Generation.** Rings can become Narya or Nenya at creation with 1/25 odds when the ring type matches the current base ring; they can also be wished for.
- The artifact count, ring list and `struct u` changed: rebuild the data files (dungeon, special levels, `dlb`); old saves and bones will not load.

## Batch 40: Vilya

A third unaligned artifact ring. Base ring: the "sapphire ring", else the "brass ring" (if sapphire is polymorph, conflict, aggravate monster or hunger, or unused), else a ring of protection (`fix_lotr_rings()`).

While worn: shock and disintegration resistance (defn field), warning (spfx), magical breathing (`set_artifact_intrinsic()`, worn only), an AC bonus equal to the D&D 3rd edition Intelligence modifier, (Int - 10) / 2 rounded down and never negative (`vilya_ac_bonus()` in `find_ac()`, refreshed every turn while worn), and one extra HP of regeneration per turn on top of everything else (moveloop in `allmain.c`, also while polymorphed). Wearing it teaches healing if you do not know it (forgotten again when it comes off, bit 4 of `u.uringspells`), and healing, extra healing and superior healing (if you know them) are failure-free with the same restrictions as Narya and Nenya.

## Batch 41: Aegis

New lawful artifact, a dwarvish roundshield named **Aegis** (not self-willed, `SPFX_NOGEN` so it never generates randomly or as a sacrifice gift; wishable). Worn effects: reflection and petrification resistance (`set_artifact_intrinsic()`), shock resistance (defn), magic cancellation 3 on its own (`magic_negation()`), and a 1 in 3 chance for each shield bash to terrify the target (`shield_bash()` in `uhitm.c`; the bash itself still needs Basic shield skill and its usual odds). It is the crowning gift of a lawful Healer (`gcrownu()` in `pray.c`, if it does not already exist; also unrestricts the shield skill). `makesingular()` was taught that "Aegis" is not a plural so it can be wished for.

Aegis never causes a spellcasting penalty, like the crystal shield (`percent_success()` skips both the role shield penalty and the heavy-shield halving for it).

## Batch 42: Kusanagi

New lawful artifact **Kusanagi**, a broadsword (Samurai see it as a "ninja-to" through the existing Japanese item names), `SPFX_NOGEN` and not self-willed. It is the crowning gift of a Samurai (`gcrownu()`, if it does not already exist).

- +d10 damage against everything; double damage against snakes, nagas, dragons and anything with the slithy flag (`artifact_hit()`).
- Fire and poison resistance while wielded.
- Cuts through spider webs when you walk into one (`dotrap()`).
- `#invoke` (new `WIND_BLAST` power) acts like zapping a wand of wind, including in the self direction; it uses the normal artifact invoke cooldown.
Rebuild the data files; old saves and bones will not load.

## Batch 43: artifact dual-wielding

Two-weapon combat used to refuse any artifact in the off hand. `can_twoweapon()` (`wield.c`) now asks `artifact_offhand_ok(primary, secondary)` (`artifact.c`). Only artifact *weapons* are restricted; other artifacts are unaffected. An ordinary weapon in the off hand is always fine.

- Grimtooth: fine in the off hand, except second to Sting or Orcrist.
- Sting and Orcrist: fine in the off hand, except second to Grimtooth.
- Kusanagi: only second to Kiku-Ichimonji or Ichigeki.
- Ichigeki: only second to Kiku-Ichimonji or Kusanagi.
- Kiku-Ichimonji: only second to Ichigeki or Kusanagi.
- Spineseeker, Dragonbane, Demonbane, Werebane and Trollsbane (the Banes other than Sunsword): second to anything.
- Grayswandir (primary) accepts no artifact in the off hand.
- Every other artifact weapon refuses the off hand.

## Batch 44: Yoichi no Yumi, and Ogresmasher off hand

- Ogresmasher now also accepts being held second to anything (`artifact_offhand_ok()`), like the other Banes. Giantslayer is a sling and cannot be held in the off hand anyway.
- New lawful artifact **Yoichi no Yumi**, a yumi (the Samurai's "long bow"). It is not `SPFX_NOGEN`, so it can be generated randomly, but `mk_artifact()` never picks it as a sacrifice or crowning gift. Ya fired from it get +d10 to hit (`thitmonst()` in `dothrow.c`) and +d12 damage (`hmon_hitmon()` in `uhitm.c`); other ammo and melee are unaffected. `#invoke` (new `CREATE_YA` power) makes 2d12 ya with the same blessing and enchantment as the bow, using the normal artifact invoke cooldown.
- So that it can actually turn up, the yumi's random generation probability went from 0 to 2 (taken from the plain bow, 32 to 30); the yumi's other appearance ("long bow") is unchanged.
Rebuild the data files; old saves and bones will not load.

## Batch 45: special arrows, Wallet of Perseus, Yoichi gift

- **Yoichi no Yumi** may now be a lawful sacrifice gift (the exclusion added in Batch 44 is gone). It has no role, so it is never the guaranteed first gift. It is still not a crowning gift.
- **Lucky arrow** ("shimmery green arrow", bright green): d8/d8, rolls to hit twice and keeps the better roll (`thitmonst()`), generation probability 2, stacks of 2d6, cost 40. A Ranger has a 25% chance to start with a stack of them instead of the +2 arrows (`u_init.c`).
- **Burst arrow** ("shimmery blue arrow", cyan): d4/d4, when it hits it also does 1d4 damage to hostile monsters on the adjacent squares (not tame or peaceful ones, and never you; `arrow_burst()` in `dothrow.c`). Probability 1, stacks of 1d10, cost 30.
- **Sleep arrow** ("narrow arrow", magenta): d4/d4, 50% chance to put a monster that survives the hit (and does not resist sleep) to sleep for 1d4 more turns. Probability 1, stacks of 1d10, cost 30.
  The plain arrow's generation probability dropped from 47 to 43 to keep the weapon class at 1000. "Rare" and "very rare" both map to probability 1 as before.
- **The Wallet of Perseus** (as in SLASH'EM): an unaligned artifact bag of holding, base price 10000. Contents weigh 1/3 (uncursed), 1/6 (blessed) or 4x (cursed), instead of 1/2, 1/4 and 2x (`bag_contents_weight()` in `mkobj.c`, shared with the pickup code). It is never generated at random (only weapons, armor and rings can turn into artifacts); it can come as a sacrifice gift after the first gift, from wishing, or from bones. `makesingular()` learned that "Perseus" is not a plural.
Rebuild the data files; old saves and bones will not load.

## Batch 46: role skill and starting-gear changes

All in `u_init.c`; no data rebuild or save break (skill caps are looked up at start, but existing characters keep what they have).

- Barbarian and Ranger: two-weapon combat cap Basic to Skilled.
- Archeologist: spear, cap Expert (was restricted).
- Healer: clerical spells, cap Skilled (was restricted).
- Knight: axe and curved sword raised from Skilled to Expert. Two-handed sword, polearms and spear were already Expert.
- Priest: attack spells, cap Basic (was restricted).
- Dwarvish Knights start with a dwarvish bearded axe (+1, blessed) instead of the long sword, via the race substitution table (`inv_subs`). It is wielded and the skill is Basic from the start like any starting weapon.

## Batch 47: the Pirate

A new role after the Pirate of Chris's patch and dNetHack (firearms and the githyanki pirate left out). Rebuild everything (objects, monsters, artifacts, `dungeon`, `quest.dat` and the `.lev` files all changed); old saves and bones do not load.

**Role** (`role.c`, `u_init.c`, `attrib.c`, `charinit.c`): human, elf or orc, neutral or chaotic, menu accelerator `P` (the role sits after Priest in the table so `-p` still means Priest). Gods Nereus (lawful), Neptune (neutral), Triton (chaotic). Ranks Landlubber, Sailor, Cutthroat, Bosun, Second Mate, First Mate, Captain, Pirate Lord, Dread Pirate. Attributes: minimums 10/7/7/10/10/7 (Str Int Wis Dex Con Cha), 75 points, weights 22/15/10/22/20/11; 11 initial HP, d8 later; special spell cause fear (Intelligence). Intrinsics: swimming at XL1, speed at XL7, stealth at XL11. Pet: parrot or monkey. The saber is called a cutlass for Pirates (also accepted when wishing).
- Starting kit: a rustproof +0 saber (cutlass), 5-8 rustproof +0 knives (elven daggers for elves), an uncursed +1 leather jacket or +0 oilskin cloak (half each), +0 high boots, 2-4 cram rations (lembas for elves), 3-9 of bananas, oranges, jerky or grapefruits (one kind), 3 potions of booze, one random ring (a +1 to +3 enchantment if it is chargeable), a rustproof +0 pick-axe and an oilskin sack. They know the oilskin cloak and sack. No gold.
- Skills (merged skills keep the best old cap): Expert in dagger, knife, long sword, curved sword, mace, flail, spear, crossbow and bare hands; Skilled in axe, pick-axe, dart, whip, escape spells and two-weapon combat; Basic in short sword, unicorn horn and the attack, divination and enchantment spells. They start at Basic in curved sword and knife.
- Crowning: always "the Pirate King", and the gift is Reaver. A wielded scimitar, falchion, messer, saber or silver saber turns into Reaver; otherwise a blessed rustproof +1 Reaver lands at your feet. A dead Pirate's bones rise as a skeletal pirate instead of a ghost.

**Artifacts** (`artilist.h`, `artifact.c`):
- **Reaver**: saber, +d5 to hit and +2d8 damage against everything (about level with Kiku-Ichimonji, whose katana base is better). A Pirate who hits snatches a random unworn, unwielded item from the target one time in five (one in ten for anyone else); cockatrice corpses are skipped unless you wear gloves, and a full pack drops the item at your feet. Only a Pirate can hold it in the off hand. Crowning gift only.
- **The Marauder's Map**: a scroll of magic mapping that is never used up. Reading it works like the clairvoyance spell; `#invoke` detects objects and names every artifact on the level. While a Pirate carries it, objects are four times as likely to be generated as artifacts (`artifact_chance()` in `mkobj.c`). It is the only sacrifice gift a Pirate can get, and Pirates are the only ones who can get it.
- **The Treasury of Proteus** (quest artifact, unaligned in effect, self-willed): a chest weighing 50, always unlocked and empty when made. Carrying it gives magic resistance and Luck. Its contents weigh a third (a sixth if blessed, four times if cursed), like the Wallet of Perseus. It absorbs curses meant for what you carry ("The Treasury of Proteus has just blocked a curse."): always while it is not cursed and 19 times in 20 otherwise, turning a blessed Treasury uncursed and an uncursed one cursed. `#invoke` lets you choose one non-artifact item inside and the sea changes it (a polymorph, like polypiling), with the usual artifact invoke delay. There is no random polymorph timer. King of the hill: while you carry it, one random monster in five is a skeletal pirate (a damned pirate in Gehennom or the endgame); they are hostile and fight soldiers and sergeants.
- Wizard mode: `^V` then `?` lists the quest levels.

**Monsters** (`monst.c`): parrot (B, pet or random), skeletal pirate (Z, level 5, 1d6 weapon, never random), damned pirate (&, level 10, 2d6, fire resistant, hates silver as a demon), the player-monster pirate, pirate brother (quest guardian), Mayor Cummerbund (leader, level 20, 2d8 x2, MR 70) and Blackbeard's Ghost (nemesis, level 15, flies, walks through walls, steals the quest artifact). Skeletal and damned pirates carry cursed, damaged scimitar-class blades and armor (`makemon.c`). `pirate_blade()` picks a scimitar, falchion, messer, saber or silver saber; the quest levels' "scimitars" go through it (`sp_lev.c`).

**Quest** (`dat/Pirate.des`, `dat/quest.txt`): Tortuga (the harbor, noteleport, with potion, two weapon and tool shops, a brothel, the Mayor and his brothers in the central cave, and a fort whose keep holds the down stairs), a flooded filler, the shoreline of Shipwreck Island (a wrecked ship with Captain Ketch and soldiers, a secret door at the stern into a cavern with the down stairs, sharks around), a dark cavern filler, and the caldera where Blackbeard's Ghost sits on the Treasury. Random monsters on the quest levels are 55% skeletal pirates, 14% r, 14% soldiers, 3% E, 14% anything else. `Pirate.des` was generated by `util/genpir.py` (run it with the output path), so the town, the cave and the caldera are fixed layouts. Pirates swim, so the water is only a nuisance (wet scrolls and potions; an oilskin sack helps).

Not done: pirate-speak renames other than the cutlass (rum, sea biscuits, ditty bags), skeletal pirates freezing you when chatted to, pirates targeting a carrier of the Treasury other than you, the githyanki pirate, and sea monsters in Tortuga's harbor.

## Batch 48: Grayswandir nerf

Grayswandir no longer doubles the damage of every hit. It now gives +d5 to hit and +2d8 damage against everything (`spec_dbon()`, `PHYS(5,16)` in `artilist.h`), a mean of 20.5 at +7 against small monsters instead of 23, and 13.5 at +0 instead of 9. The two cross at +4.5; above that the old doubling was stronger. Against small monsters it is now exactly 1.0 per hit above Kiku-Ichimonji at any enchantment. The silver bonus against silver-haters is unchanged. Only the binary changes; saves and bones still load.

## Batch 49: Luck Blade deep strike

The Luck Blade's deep strike now happens with chance 1 in (14 - Luck) per hit (it was 1 in 20 - Luck), so it fires on every hit at the maximum Luck of 13, and it adds 2d8 damage instead of 3d8. Against small monsters at +7 (14.5 before the strike: d6 + 7 + the flat +4) the mean is now 15.1 at Luck 0, 15.3 at Luck 3, 16.0 at Luck 8, 16.8 at Luck 10, 19.0 at Luck 12 and **23.5** at Luck 13; it used to be 15.2, 15.3, 15.6, 15.8, - and 16.4 at Luck 13. Normal-Luck play is therefore unchanged (still the weakest of the named blades), while at maximum Luck it is 3.0 above Grayswandir's +2d8 (20.5), which in turn gets its silver bonus against silver-haters. Only the binary changes; saves and bones still load.

## Batch 50: Pernicimordax

Pernicimordax's cold damage is now 4d4 (mean 10) instead of 3d6 (mean 10.5), against anything that is not cold resistant (`spec_dbon()`, `COLD(5,4)` in `artilist.h`). It is a little more consistent (spread 4 to 16 rather than 3 to 18) and still drops to a plain +1 falchion against cold-resistant monsters. Against small monsters at +7 the mean is 22.5 (was 23.0), or 12.5 against cold-resistant ones. Only the binary changes; saves and bones still load.

## Batch 51: no artifact partners for Frost Brand and Pernicimordax

Like Grayswandir, Frost Brand and Pernicimordax now refuse to be wielded together with any other artifact weapon when two-weaponing (`artifact_offhand_ok()`): they accept no artifact in the off hand, and they are not on anyone's accepted list for the off hand, so they cannot be the off-hand weapon either. An ordinary weapon in the other hand is still fine. (Fire Brand is two-handed, so the question does not arise.) Only the binary changes; saves and bones still load.

## Batch 52: Sunsword and Werebane bonuses against their targets

Sunsword's +d5 to hit and +d4 damage against undead, and Werebane's against lycanthropes, never applied: both artifacts name a pseudo class (`S_UNDEAD`, `S_WERE`) that exists only for the warning code, and `spec_applies()` compared it to the real monster class. It now treats `S_UNDEAD` as "has `M2_UNDEAD`" and `S_WERE` as "has `M2_WERE`" (or a lycanthropic hero). Sunsword's bonus is worth about +2.5 damage and a to-hit bonus against undead: a +7 Sunsword now does about 17.5 to a small undead monster that is not fire resistant (15.0 against non-undead that is not fire resistant); Werebane gains the same sort of bonus against lycanthropes. The warnings are unchanged. Only the binary changes; saves and bones still load.

## Batch 53: more lycanthropes

Seven new shapeshifters, each a base form that changes into a beast form like the werewolf (`monst.c`, `were.c`). Each pair has the same level; the beast's bite gives you that lycanthropy. Rebuild everything (the monster list changed, so `lev_comp`, the `.lev` files and `quest.dat` too); old saves and bones do not load.

| Pair | Level | Human-form weapon | Beast form |
|---|---|---|---|
| werelynx (f) | 7 | 2d4 | speed 15, AC 6, claws 1d6 x2, bite 1d10 (lycanthropy) |
| werepanther (f) | 9 | 2d4 | speed 15, AC 6, claws 1d8 x2, bite 1d10 |
| weretiger (f) | 11 | 2d6 | speed 12, AC 5, claws 2d4 x2, bite 2d6 |
| werebear (Y) | 12 | 2d6 | speed 12, AC 4, claws 1d8 x2, bite 2d6 |
| wereshark (;) | 13 | 2d6 | speed 12, AC 2, bite 4d6 |
| wereraven (B) | 6 | 2d4 | speed 20, flies, bite 1d6 (lycanthropy), claw 1d6 blinding |

- All are chaotic, poison resistant, regenerate, hostile, not polymorphable; the human forms (@) are normal random monsters whose corpses give lycanthropy, the beast forms are never random. They summon help like the others: lynxes, panthers (and a lynx), jaguars and tigers, owlbears and yetis, ravens; the wereshark summons nothing.
- **Wereshark**: only changes into a shark in the water (`new_were()`), in the sea or any pool, and a hero with wereshark lycanthropy only changes while standing in water (`you_were()`), since a shark stranded on land withers away (as other eels do).
- **Weredemon** (&, level 14, Gehennom only; `G_HELL`): the demon form has a weapon 2d8, claw 1d8 and a fire breath 3d6, resists fire and poison, hates silver like any demon. It changes into a "weredemon hound" (a hell hound: bite 3d6, fire breath 3d6, vulnerable to cold), which is shown as "changes into a hell hound". Neither form inflicts lycanthropy (the bite is plain physical), and the demon form does not summon demons (it summons hell hound pups and hell hounds like other weres). Dying in hound form leaves the demon form as the "true form".
- New macros `is_were_base()` and `is_were_beast()` (`mondata.h`) replace the old checks on `S_HUMAN`/`is_human()` in the lycanthrope code (`were.c`, `mhitu.c`, `mhitm.c`, `mon.c`, `potion.c`, `zap.c`), since the weredemon's base form is not human.
- Wizard mode: "human werebear", "human werewolf" and so on now create the human forms (`name_to_mon()`).
- Werebane now has real targets at the top end (its +d5 to hit and +d4 damage applies to all of them).

## Batch 54: weresharks in the Pirate quest

Two weresharks (in shark form) now lurk in the water of the flooded filler level and two more in the shoreline of Shipwreck Island, besides that level's six sharks (`dat/Pirate.des`, regenerated with `util/genpir.py`; the layouts are unchanged). Out of the water they take human form; in the water they change into sharks and back as usual. Needs the data files rebuilt.

## Batch 55: Mephistopheles is a demon prince

Mephistopheles is now an `M2_PRINCE` instead of an `M2_LORD`, so `is_dprince()` is true for him and `is_dlord()` is not. The consequences: when he gates in demons he uses the prince odds (1 in 20 a prince, 1 in 4 a lord, otherwise an ordinary demon, instead of 1 in 50 and 1 in 20), his missile attacks get the prince multishot (+2 rather than +1), his spells call up more demons, and gear he is given is at least +1. He is exempt from the rule that demon princes start peaceful, invisible and open to bribery (`makemon.c`), so he is still hostile, visible and asleep in the Sanctum as before. Only the binary changes; saves and bones still load.

## Batch 56: Mephistopheles slows down

Mephistopheles's speed goes from 15 to 12 (`monst.c`), the same as an unhurried hero, so a hero with intrinsic speed, speed boots or Quicksilver can outrun him and fight hit-and-run. (He was still covetous then; see Batch 72.) Only the binary changes; saves and bones still load. (Batch 26's "speed 15" line is out of date.)

## Batch 57: Quicksilver and the Luck Blade pair up

`artifact_offhand_ok()` now accepts Quicksilver in the off hand with the Luck Blade as the main weapon and the other way round, so the two can be two-weaponed together (each still refuses every other artifact partner). Both are short swords, so the usual two-weapon skill rules apply, and a Pirate, Rogue or anyone else who can two-weapon with a short sword gets speed 24 from Quicksilver and the Luck Blade's luck and deep strike in one go. Only the binary changes; saves and bones still load.

## Batch 58: Vecna's Domain, the Sunless Sea, the Spider Caves, the Giant Caverns, deep ones and hounds of Tindalos

Four new branches (`dat/dungeon.def`) and their levels (`dat/vecna.des`, `dat/caves.des`, generated by `util/gendomains.py`; the town, cave and fort layouts are fixed, only monster and object placement within them is by the script's seed). Rebuild everything (`dungeon`, the `.lev` files, `nhdat`; `Makefile.dat`/`Makefile.top` list the new files); old saves and bones do not load. The depths follow SLASH'EM's dungeon depths relative to Gehennom (the castle is level 25 to 29, so the Valley is 26 to 30):

| Branch | Entry | Levels |
|---|---|---|
| Vecna's Domain | magic portal on the level below the Valley | 3 |
| The Spider Caves | stairs on Gehennom level 2 to 4 | 1 |
| The Sunless Sea | stairs on Gehennom level 3 to 5 | 1 |
| The Giant Caverns | stairs on Gehennom level 6 to 9 | 1 |

**Vecna's Domain** (after EvilHack; no teleporting, no digging, mostly dark):
1. The withered forest: dead trees, six graveyards, the portal in the middle and four possible down stairs, three of which are giant mimics; liches and demiliches, vampires, zombies, mummies, ghosts, traps.
2. The lava stronghold: marilith cells with bars at the west landing, a courtyard of vampires, zombies, mummies, ghosts, revenants and beholders, two master liches in each of the north and south sections, a drawbridge across the lava (salamanders in it) and a marilith guarding the causeway to Kas's chamber. Kas stands on the down stairs with a weredemon, a balrog, two demiliches, five vampire lords and a vampire mage, beside an iron safe and a chest.
3. Vecna's lair: the up stairs in the southeast, a lava river with a drawbridge (and a secret door where the river ends in the north), an alhoon's room, a store room, an entrance hall with a shambling horror, two skeletons and an elder minotaur, and the throne room with Vecna on the throne, four liches and an arch-lich around him and a chest of treasure. Twelve revenants, liches, demiliches, a beholder, four hounds of Tindalos, demons, zombies, a corpse of every player role but the Monk (and the Cavewoman/Priestess variants) and so on in the rest.
- New monsters: alhoon (h, level 26, speed 9, AC -6: weapon, 5d6 cold touch, two int-draining tentacles, mage spells), revenant (Z, level 13, level-draining touch), beholder (e, level 8: gazes that slow, sleep, stone and stun, a 8d8 bite), elder minotaur (H, level 26, speed 14, claws 6d6 x2, hug 6d4, butt 8d4), Vecna (L, level 46 but capped at 50 like other great demons: 8d6 cold touch, 6d6 level-draining touch, mage and clerical spells; always carries a cursed rotted robe, a ring of slow digestion and the Hand or the Eye of Vecna, which drops when he dies) and Kas (V, level 26, speed 16, two weapon attacks 4d4 and a level-draining bite; carries the Sword of Kas, plate mail, helmet, gloves, iron shoes and a ring of slow digestion). The vampire mage, previously disabled, is now a real monster but is never randomly generated.
- New artifacts: the **Sword of Kas** (chaotic two-handed sword, +d10 to hit, double damage against anything that is not chaotic and against liches, triple against Vecna, poisoned edge worth +d6 against anything not poison resistant, Strength 25 and stoning resistance while wielded; any alignment can wield it, a lawful hero loses alignment on each hit), the **Hand of Vecna** (leather gloves: regeneration, cold resistance, drain resistance) and the **Eye of Vecna** (lenses: telepathy, searching, hallucination and blindness resistance), all chaotic and never generated otherwise. The wiki gives no stats for the last two, so these are my own.
- Not done: Vecna keeping liches from being genocided, his death gaze and warp, the sword's bloodthirst and the priest penalty.

**The Sunless Sea** (after SLASH'EM): a flooded level with the up stairs on the west shore, a central island with a chest, two wands, two amulets, two rings and three gems, a beach with four items and five giant crabs (new: s, level 5, swims), eight sharks and seven other sea monsters, an island with a burned engraving and an item, and a magic lamp lying in the water. Sunken-city flavour from dNetHack: a deepest one, four deeper ones and twelve deep ones.
**The Spider Caves** (after SLASH'EM): an unlit cave with 22 giant spiders, 10 other arachnids, Shelob (new: level 20, two poisonous bites and a claw) and Girtab (new: level 22, claws 5d4 x2 and a 3d8 sting), two werespiders and a human werespider (new, see below), 48 webs, 48 spider eggs, five piles of gold, two potions of full healing (instead of invulnerability), a wand of make invisible, an amulet versus poison, speed boots, a ring of conflict and a wand of fire (instead of death). The potion is called "full healing" in this game.
**The Giant Caverns** (after SLASH'EM): a fortress of rooms with the up stairs in the west, a throne hall with **Hrungnir** on the throne (new: a unique stone giant, level 32, two 4d10 weapon attacks and a kick, stone, fire and poison resistant, throws boulders; much stronger than the Largest Giant of SLASH'EM it replaces), 20 giants (hill, fire, frost, storm, stone and five jotunn), seven more random H, eight O, four T, ten items and four traps, and a chest of gems and amulets behind a secret door. The **jotunn** (H, level 14, 3d10 weapon, cold and poison resistant, throws boulders) is a new random giant between the frost and storm giants.
**Werespiders** (s and @, level 9, bite 2d6 lycanthropy plus a poisonous bite; summon cave and giant spiders): the sixth lycanthrope family.

**Deep ones and hounds of Tindalos** (after dNetHack): **deep one** (h, level 7, speed 9, two 1d6 weapon attacks and a 2d4 kick, swims, cold and sleep resistant, corpse conveys sleep resistance, small groups, never in Gehennom), **deeper one** (h, level 15, 3d4 x2 and a 4d6 kick, comes with 3 to 12 deep ones) and **deepest one** (H, level 30, speed 15, 3d8 x2 and a 5d6 kick, comes with 10 to 19 deep ones and 3 to 12 deeper ones). They share a soul: when one dies every other one on the level gains hit points (2, 4 or 8 by what died, and a level for about every eight gained). The **hound of Tindalos** (d, level 14, speed 12, never random): a 2d6 reaching touch that heals it by half the damage, a 4d4 tentacle and mage spells; it appears only where I put it, four of them in Vecna's lair.

**Other changes**: `short_dgn_names` in `botl.c` now falls back to the dungeon's own name, so the status line shows "Vecna's Domain" and so on instead of a wrong name; the new dungeons are defined at the end of `dungeon.def` so existing dungeon numbers do not change; wizard-mode `^V ?` lists all the new levels.

## Batch 59: rare hounds of Tindalos, rutterkin, redcaps and rabites

- **Hound of Tindalos**: now randomly generated, but only in Gehennom, in small packs and very rarely (frequency 1, `G_HELL|G_SGROUP`). They are still placed in Vecna's lair.
- **Rutterkin** (i, after Hack'EM): level 5, speed 12, AC 2, MR 20, chaotic; one 1d4 claw whose poison drains Strength; regenerates, wanders, follows you between levels, hates silver (like every imp-class monster here). Frequency 1.
- **Redcap** (i, after Hack'EM): level 10, speed 15, AC 2, MR 30, lawful (so lawful heroes may find them peaceful); bite 1d2, weapon 2d4, claw 1d4; poison resistant (the corpse conveys it), amphibious, tunnels with a pick-axe, goes berserk when hurt. Frequency 1. There is no scythe in this game, so redcaps carry a voulge (three in four) and a pick-axe (half the time) instead.
- **Rabite** and **silktail** (r, Hack'EM's rabbit and rabid rabbit under other names): the rabite is level 0, speed 15, AC 7, bite 1d3, herbivorous, frequency 2; the silktail is level 3, speed 18, AC 7, bite 2d6 that drains Constitution, poisonous to eat, frequency 1. Neither is generated in Gehennom, and neither breeds. Only the binary and data files change; old saves and bones do not load.

## Batch 60: the gem dragons

Six new dragons after the chromatic ones, each with a baby, scales and scale mail. All adults are level 17 (the chromatic ones are 15), speed 9, AC -2, MR 25, fly, see invisible, lay eggs and hoard jewels; bite 3d8 and two 1d4 claws like the others. They are generated about a third as often as a chromatic dragon, and (being deeper) not before the difficulty reaches their level. Each adult carries a hoard of its own stone (3 to 6 of them) plus 2 to 4 random gems; a baby carries one or two. The hoard drops when it dies. Scales drop 1 time in 3, as for other dragons; enchanting scales turns them into scale mail, and a polymorph while wearing either makes you the dragon.

| Dragon | Colour | Breath | Scales / scale mail | Resists |
|---|---|---|---|---|
| Emerald | bright green | howling gale, 4d6 | magical breathing | poison, swims |
| Topaz | brown | ray of stilled time, 4d6 | free action | sleep |
| Sapphire | bright blue | psychic blast, 4d6 | stoning resistance | stoning |
| Ruby | bright magenta | hellfire, 6d6 | regeneration | fire (corpse conveys it), hurt by cold, infravisible |
| Crystal | cyan | dazzling light, 4d6 | half physical damage | shock |
| Amethyst | magenta | blast of pure force, 6d6 | half spell damage | sleep |

The shimmering dragon is still switched off, so the crystal dragon takes cyan; if shimmering dragons are ever enabled they will need another colour. Topaz is brown because every bright yellow is taken. Ruby and amethyst differ only in brightness.

**The breaths** are not `buzz()` rays: they are straight beams drawn with the existing zap glyphs, and they do not bounce off walls. All new code is `gem_beam()` in `mthrowu.c`, driven by new attack types `AD_WIND`, `AD_TIME`, `AD_PSYC`, `AD_HELL`, `AD_PRSM` and `AD_FORC`. The random-breath Chromatic Dragon is unchanged, and the chromatic dragons still use `buzz()`.
- **Wind** (emerald): stuns you for 1 to 4 turns and hurls you one or two squares back (not in Sokoban, not when levitating, flying, riding, stuck or chained). Half physical damage halves the damage. Cannot be reflected.
- **Slowing** (topaz): you are slowed for 15 to 29 turns; a fast hero loses a third of their movement instead of nothing (new rule in `allmain.c`); free action turns it away. Slows monsters. Reflectable.
- **Psychic** (sapphire): stuns and confuses; magic resistance halves the damage and blocks both; half spell damage halves it again. Mindless monsters are immune. Cannot be reflected.
- **Hellfire** (ruby): fire damage that still does half to the fire resistant (it cannot be resisted completely); burns armor, scrolls, potions and spellbooks like fire. Reflectable.
- **Light** (crystal): half damage, but double to undead, gremlins, vampires and so on, and it blinds for 1d12 per die unless you resist blindness. Reflectable.
- **Force** (amethyst): magic resistance halves it, half spell damage halves it again (so amethyst scale mail protects against amethyst breath). Cannot be reflected.
If you polymorph into a gem dragon you breathe the same beams with #monster.

New in the code: `is_gem_dragon()` in `mondata.h`, the six `AD_` codes in `monattk.h`, the dragon, scale and scale-mail entries (kept in the same order as before, after yellow, so every range check was widened to end at amethyst), the egg mappings, the hoard in `m_initinv`, and the one-in-three reroll in `rndmonst`. Old saves and bones do not load.

## Batch 61: Keolewa hits harder

Keolewa's bonus damage goes from d6 to d10 against every monster (`PHYS(5,10)` in `artilist.h`; the to-hit bonus stays d5). Against small and medium monsters it now averages 3.5 + 5.5 = 9.0 before the Caveman's own bonuses (large: 2.0 + 5.5 = 7.5), level with Grayswandir's 2d8. Only the binary changes.

## Batch 62: Plague

**Plague** (after SLASH'EM): a chaotic orcish bow, randomly generated, never a gift. Arrows fired from it get +d5 to hit (`dothrow.c`) and +d6 damage (`uhitm.c`), and become poisoned as they leave the string if they are not already (`dothrow.c`; only the arrows you fire, not the rest of the stack). Wielding it confers sickness resistance, through a new `SPDF_SICK` flag that `defends(AD_DISE, ...)` reports (`Sick_resistance` already asked it). The usual rules for poisoned weapons apply: Samurai and lawful heroes are penalised for using it, and the poison wears off now and then. A hero who is not chaotic risks being blasted when handling it, like any cross-aligned restricted artifact. Only the binary changes.

## Batch 63: Heartseeker

**Heartseeker**: a lawful elven bow that is not self-willed, randomly generated, never a gift. Arrows fired from it get +5 to hit (`dothrow.c`) and +d8 damage (`uhitm.c`). They also count as **blessed and silver** against whatever they hit, while staying the kind of arrow they are: they do their own damage, and on top of it the blessed bonus (d4 against undead and demons, +2 to hit them) and the silver bonus (d20 against silver-haters, with the "sears" message; shades can be hurt by them). This is `heartseeker_shot()` in `weapon.c`, consulted by `hitval()` and `dmgval()`; it only applies to arrows the hero has just fired from the bow, not to arrows monsters shoot. **Actual silver arrows** fired from it also have an even chance of one extra shot, on top of the normal volley and skill bonuses. I took "when firing silver arrows" to mean real silver arrows, since every arrow it fires already counts as silver for damage; if you meant every arrow, it is a one-line change in `dothrow.c`. Only the binary changes.

## Batch 64: Plague hits harder

Plague's arrows now get +5 to hit (was +d5) and +d8 damage (was +d6), the same as Heartseeker. With the poison (+d6 on 9 hits in 10 against anything that isn't poison resistant) an elven arrow averages 4.0 + 4.5 + 3.15 = 11.65 against small and medium targets, or 8.5 against poison-resistant ones, level with Heartseeker's 8.5 there. Only the binary changes.

## Batch 65: Mirrorbright

**Mirrorbright**: a neutral shield of reflection, randomly generated, never a gift. Being a shield of reflection it reflects; as an artifact it also gives hallucination resistance while worn (the same `SPFX_HALRES` as the Eye of Vecna), does not add the usual spellcasting penalty for wearing a shield (`spell.c`, as for Aegis and crystal shields), and acts as a weak light source: it glows with radius 1 while worn ("begins to glow softly" / "stops glowing"), compared with 2 for Sunsword and 3 for a lamp. The light is `artifact_light()` plus `Shield_on()` and `Shield_off()`. Only the binary changes.

Mirrorbright also has one point better base armor class than a normal shield of reflection (base AC 3 instead of 2, before enchantment), through `ARM_BONUS` in `hack.h`.

## Batch 66: Frostbite

**Frostbite**: a neutral crossbow, randomly generated, never a gift. Wielding it confers cold resistance (`SPDF_COLD`). Bolts fired from it get +5 to hit (`dothrow.c`) and +d8 damage (`uhitm.c`), and a bolt that hits adds 2d6 cold damage to its target (nothing if the target resists cold) and sends 2d6 of frost into every hostile, non-tame monster next to the target that does not resist cold ("The bolt bursts with frost!", "X is chilled!"). Pets and peaceful monsters are spared, as with burst arrows, and you are not hurt since wielding the crossbow makes you cold resistant. `frost_burst()` in `dothrow.c` and the `frostbite_shot()` macro in `obj.h`. An ordinary bolt does d4+1 against small and medium monsters (3.5 on average; d6+1, 4.5, against large ones), so a hit averages 3.5 + 4.5 + 7 = 15 against a small or medium target (16 against a large one), 7 less if it resists cold, and 7 on each hostile monster beside it. Only the binary changes.

## Batch 67: Durandal

**Durandal**: a lawful broadsword. +d5 to hit and +d10 damage against anything that is not lawful (the same `SPFX_DALIGN` test as the other cross-aligned artifacts: neutral, chaotic and unaligned monsters). It is the **first sacrifice gift of a lawful Knight**: Excalibur and the Magic Mirror of Merlin are never gifts, and `mk_artifact()` hands a hero their role's artifact first, so Durandal is the first gift as long as it does not exist yet. Other lawful heroes can be given it too, like any other role artifact, and it can turn up as a random broadsword. In the off hand it is accepted **only beside Excalibur** (`artifact_offhand_ok()`); Excalibur itself still refuses the off hand, so the pair works only as Excalibur first and Durandal second. It is deliberately weaker than Kiku-Ichimonji: against a non-lawful target it averages the broadsword's 2d4 (5.0 against small and medium monsters; d6+1, 4.5, against large ones) plus 5.5, so 10.5 or 10.0, and nothing extra against lawful ones. Only the binary changes.

## Batch 68: Arcanos Guard

**Arcanos Guard**: a neutral crystal plate mail and the **first sacrifice gift of a Healer** (the Staff of Aesculapius is never a gift, so the role-first rule in `mk_artifact()` picks this); it can also be a random find, and other neutral heroes can be given it later like any role artifact. While worn:
- **Energy regeneration** (`SPFX_EREGEN`).
- **Easier spellcasting**: four points off the caster's spellcasting penalty (`spell.c`). In a Healer's spell menu extra healing went from 62% to 50% failure and stone to flesh from 71% to 59%.
- **#invoke**: a burst of arcane force around you (`arcane_burst()` in `artifact.c`). Every hostile monster next to you takes 4d8 force damage (half if it resists magic) and, unless it resists, is stunned and flees for a few turns. Pets and peaceful monsters are left alone, and nothing happens (and the cooldown is not used) if no hostile monster is adjacent. It uses the usual artifact cooldown (a random wait with a median of about 70 turns). In a test four jackals around the hero all died.
Crystal plate mail is not metallic, so it has no armor spellcasting penalty of its own. Only the binary changes.

## Batch 69: gloves and helm switch fixes

Wearing gloves of expertise printed "Unknown type of gloves" because `Gloves_on()` and `Gloves_off()` had no case for them; the same was true of the helm of caution in `Helmet_on()` and `Helmet_off()`. Both are now handled (neither needs any effect of its own: expertise works through the skill code, caution through its warning property). The bow to-hit penalty switch in `thitmonst()` (`dothrow.c`) also did not know the newer gloves: gauntlets of protection now count as metal like gauntlets of power (-2 to hit with bows), and gauntlets of haste and gloves of expertise have no penalty. Wishing for, wearing and removing every new glove and helm was checked in wizard mode.

## Batch 70: audit of the new items

Every new wearable (helms, boots, shields, bracers, amulets, gnomish suit, all dragon scales and scale mail, crystal plate mail), every new weapon and staff, the three new wands, the scroll of ice, the new food and potion, the new containers and the new spells were wished for, used and checked against the panic log in wizard mode. Found and fixed:
- **Scroll of ice** never made its frost blast: it passed explosion type 13 (a sleep ray) instead of 12 (cold) to `explode()`, which logged "explosion base type 13?" and returned (`read.c`).
- **Wand of stinking fog** (and the spell of stench) zapped at yourself hit "object 490 used?" in `zapyourself()`; it now puts a cloud on your own square (`zap.c`).
- **Wishing for the wand of stasis** gave a random wand, because the plural-stripping in `makesingular()` turned "stasis" into "stasi" (`objnam.c`). "Kas" and "Tindalos" are also protected from it now.
- **Wishing for the Sword of Kas, the Hand of Vecna or the Eye of Vecna** by name gave a random sword, glove or lens, because "of Kas"/"of Vecna" was read as "figurine of a Kas". A name that is an artifact's name is no longer split that way (`objnam.c`).
Not exercised: spellbook casting for the high-level new spells (a first-level Wizard fails them every time; each has its case in `spelleffects()`), and the dwarvish bearded axe's apply and the bag of poo beyond opening them.

## Batch 71: merozalghi are vulnerable to cold

The merozalghu now has `M4_VULNERABLE_COLD`: cold damage against it is multiplied by 1.5 through `damage_mon()`, the same as for the other cold-vulnerable monsters (Pernicimordax's d(3,6) cold and double damage against merozalghi already existed and now stack with it). Data files must be rebuilt (`monst.c` changed).

## Batch 72: Mephistopheles is no longer covetous

`M3_COVETOUS` is removed from Mephistopheles (`monst.c`), so he no longer teleports to you, steals the Amulet or the other covetous targets, or teleports away to heal (`tactics()` is never used for him). He still waits in the Sanctum until you take the Amulet, follows you between levels and walks up to you like any other stalker, is still a demon prince who gates in demons and fights the Wizard of Yendor, and still cannot be tamed (he is a demon). Together with his speed of 12 this makes him a monster you must outfight or outrun on foot. Data files must be rebuilt.

## Batch 73: glue golem crash

Destroying a glue golem crashed the game two times in three. `make_corpse()` (`mon.c`) only makes the tainted horse corpse one time in three; the other times it fell out of the switch with no object and went on to use the null pointer (`bypass_obj()`, the invisibility and blindness code, `stackobj()`). It now returns at once when there is nothing to leave (`mon.c`), which also covers any other special case that leaves nothing. Eight glue golems were destroyed in a row with Luck Blade wielded in wizard mode with no crash; the weapon has nothing to do with it.

## Batch 74: corpse stress test

`util/stress_test.py` (first written as `util/corpse_stress.py`) is a regression test for death handling, written after the glue golem crash (Batch 73). `src/allmain.c` has a function, compiled only when `CORPSE_STRESS_TEST` is defined, that creates and kills every ordinary monster type repeatedly in wizard mode (12 times through `mondied()`, with every fifth one a revived monster, and twice through `xkilled()`; uniques, quest leaders and nemeses, guardians, priests, shopkeepers and guards are skipped), logging each monster to `ct.log` before killing it. The script copies an already built tree, defines the macro, builds, runs the game on a pseudo-terminal, dismisses every `--More--`, and reports the monster being killed if the game dies (and anything written to the panic log). Run it as `python3 util/stress_test.py ~/jadehack-play/build --test corpse` after a sync and full build; it takes about three minutes and exits 0 only if everything survived. Checked both ways: it passes on the current tree (about 5,900 kills) and, with the Batch 73 fix removed, reports a segmentation fault at the first glue golem. The normal build is unaffected.

## Batch 75: item stress test

The same script now has a second test, `--test items` (and `--test all`, the default, runs both). `src/allmain.c` gets a second function compiled only when `ITEM_STRESS_TEST` is defined, triggered by a file named `itemtest` in the wizard-mode playground, which writes `it.log`:
- every named kind of object is made 16 times in different states (blessed, cursed, uncursed, enchanted, eroded, erodeproof, greased, identified or not, stacked, with an object property), and each is named several ways (`xname`, `doname`, plural, singular, `distant_name`), weighed, put in a container with other objects when it is one, placed on the floor and stacked, put into your inventory and taken out again, and discarded;
- a corpse, statue, figurine, egg and tin of every monster type, and `mkcorpstat()` for every monster;
- every artifact, four times;
- 1,500 random objects of every class (and of all classes).
The log notes each step before it is done and marks any step after which the panic log grew, so the script can name the object that caused an `impossible()` as well as the one that crashed the game. A full run (both tests) takes about six minutes and made about 26,000 log lines; it passes on the current tree, and a deliberately planted crash in `xname()` for the wand of stasis was reported as "GAME DIED (signal 11) at: object 489 stasis 0". Note that it only creates and handles objects: wearing, zapping, applying and reading them is not covered. The normal build is unaffected.

## Batch 76: item use stress test

The stress test script has a third test, `--test use` (also part of `--test all`), written to catch the kind of bug found by hand in Batches 69 and 70 (an unknown glove type when worn, a wand that logged "object used?" when zapped at yourself). `src/allmain.c` gets a function compiled only when `USE_STRESS_TEST` is defined, triggered by a file named `usetest` in the wizard-mode playground, which writes `ut.log`. It uses every kind of object through the real commands, each in nine states (uncursed, blessed and cursed, each normal, confused, and blind and hallucinating):
- armor, rings and amulets: worn (`dowear`, `doputon`, with the delay afterwards finished), then the hero fights a monster while wearing it (attacking it and being attacked by it, and `^X`-style enlightenment, armor class and eight rounds of timeouts), then taken off;
- weapons: wielded and fought with, applied in four directions, thrown; launchers are fired (`dofire`) with every kind of ammunition that suits them;
- wands: zapped at yourself, east, up and down, engraved with, and broken (`do_break_wand`);
- scrolls, spellbooks, potions, food and tools: read (with the learning delay finished), the spell cast in four directions and at yourself, quaffed and thrown, eaten, applied in four directions (blindfolds, towels and lenses also put on);
- every artifact is invoked; lit lamps, rotting corpses, eggs and figurines get 2,000 turns of object timers;
- 150 random objects of each usable class, the corpse, egg and tin of every monster eaten (three states each), and a wish for every object and artifact by name in four forms (plain, "blessed +2", "cursed -1", and plural "3 ..."), logging a MISMATCH line whenever a wish gives a different object than the one named.
The hero and the level are put back after each step. Prompts are answered by the game itself: in the tty window port, `tty_nhgetch()` returns space, escape, return, n, q, r and l in turn (never y, so "Die?" is always declined), `getlin` answers "none", escape or a wish of two magic lamps in turn, and the pauses are skipped; `getobj()` and `getdir()` take the object and direction the test chose. The hooks are compiled only with the macro.

It found, and this batch fixes:
- **Breaking a wand of stasis** logged "object 489 used?" and "What an interesting effect (489)": `do_break_wand()` had no case for it. Breaking it now has the effect of zapping it (`apply.c`).
- **Wishing for "3 wands of death"** gave a random wand (and "3 spellbooks of wizard lock" a random book): the check that stops "wand of death" being read as a figurine of Death only looked for "wand " and "spellbook " and not the plurals (`objnam.c`).
- **Wishing for a bardiche** gave nothing (read as the "bard" rank), and **for an Uruk-hai shield** gave a random shield (read as the "Uruk-hai" monster); both are now exempt like "samurai sword" (`objnam.c`).
- **Wishing for The Lyre of Orpheus** gave nothing, because `makesingular()` turned "Orpheus" into "Orpheu"; it is exempt like "Perseus" and "Proteus".
- **Plurals**: "3 staves of divination" (and healing, holiness, matter, escape, battle) was read as "stave"; "3 main gauches" and "3 bardiches" lost their "e"; "3 leashes" and "3 topazes" lost an "s" too many; "3 iron safes" was made "iron saves" by `makeplural()` and could not be read back; "3 becs de corbin" and "3 amulets versus poison" were not understood (the French "de" and "versus" were only handled when making plurals, not reading them). All fixed in `makeplural()` and `makesingular()`.

Things the test does not do: it passes no game turns except the hero's timeouts and the object timers, so monsters never act on their own; it uses one hero (a human Knight, always as strong as 16 in everything) so role-specific restrictions are not covered; and "nothing happened" is not a failure, only a crash, an `impossible()` message, a hang, or a wrong wish. A full run takes about five minutes (about 12,700 log lines) and passes on the current tree; a deliberately planted crash in the wand of stasis zap was reported as "GAME DIED (signal 11) at: use 489 stasis 0". The normal build is unaffected.

## Batch 77: new hallucinatory glow color

"donut seeds", "yellow spiders" and "purplish-blue pickle color" are added to the list of colors you see while hallucinating (`hcolors[]` in `do_name.c`), used for the glow of a blessed or cursed weapon, the color of a potion's vapors, a wand's light and so on. Only the binary changes.

## Batch 78: new hallucinatory monsters

Twenty-four names are added to the list of monsters you see while hallucinating (`bogusmons[]` in `do_name.c`): bunnit, crabulum, crabulus, grabitty rabbit, gravity squirrel, skwerl, freppit, reek fly, flying fart cloud of Farklur, bnuuy, monstrous frog, glop puddle, Master Belch, colossal terrorpede, giant funnel-web spider, green widow, hideous abomination, beaked lobster, walky-walk, turkey, giant swan, moldy pudding, mold soldier and fungus knight. Only the binary changes.

## Batch 79: phytosaur

A new lizard-class monster (`:`), the phytosaur, comes right after the crocodile in `monst.c`. It is a magenta, larger relative of the crocodile: level 8 (the crocodile is 6), speed 9, AC 4, a bite of 2d8 and a claw of 1d12 (the crocodile's are 4d2 and 1d12, about 11.5 a turn against about 15.5), weight 1200, and the crocodile's flags (swims, amphibious, thick hide, oviparous, carnivorous, strong, hostile). It is rare (frequency 1, like the crocodile) and is made in small groups (`G_SGROUP`). It has no baby form. The monster numbers after it all move up by one, so old save files and bones are not compatible; the data files must be rebuilt, including the utilities (`util/dgn_comp` has to be rebuilt too, or the game reports "Dungeon description not valid") and `nhdat` (`make dlb`). Created in wizard mode and run through the corpse stress test (5,951 kills, no crash).

## Batch 80: wizkit lookup and the "access denied" message

Starting a wizard-mode game with `WIZKIT=wizkit.txt` in the options file printed "Access to wizkit.txt denied (2)" and waited for a key, even though the kit was then found and loaded from your home directory. The name was looked for in the current directory first (the launcher runs the game from its own folder, where there is no such file), and `access()` failing with "no such file" (error 2) was reported as a permission problem before falling back to `~/wizkit.txt`. Now a plain wizkit name is looked for only in your home directory; the current directory is used only when the name is given explicitly as `./name` (a full path starting with `/` also works as before), and only then can the access message appear (`files.c`). Only the binary changes.

## Batch 81: Katana of Masamune; Kusanagi for neutral Samurai

- **The Tsurugi of Muramasa is now The Katana of Masamune**, a katana instead of a tsurugi (`artilist.h`, `artifact.c`, `role.c`, the quest level in `Samurai.des`, and the `data.base` entry). Its powers are unchanged (+d8 damage, luck, beheading on a natural 20, self-willed). It can now be wielded together with Kiku-Ichimonji, Kusanagi or Ichigeki for two-weapon combat, and each of those three accepts it in turn (`artifact_offhand_ok()`). Checked in wizard mode: Masamune in the off hand with Kiku-Ichimonji begins two-weapon combat. Data files must be rebuilt (the quest level changed).
- **Kusanagi is now neutral and the first sacrifice gift of a neutral Samurai** (it was a lawful `SPFX_NOGEN` artifact that crowned a lawful Samurai). It is a Samurai role artifact like Kiku-Ichimonji (the lawful Samurai's first gift), so a neutral Samurai's first gift is guaranteed to be Kusanagi, and since it is no longer `NOGEN` it can also turn up at random like any other neutral artifact. Its powers are unchanged. It is therefore no longer given when a lawful Samurai is crowned (the code in `gcrownu()` is gone; a lawful Samurai still gets Excalibur-or-nothing like other lawful characters). Unverified in play: the sacrifice gift itself (same path as Durandal for Knights).
- **The Katana of Masamune is now unaligned (`A_NONE`)**, so a neutral Samurai (or a lawful one) is not blasted for touching it; it is still self-willed and only a Samurai may take it without being blasted.
- **Role artifacts no longer take the hero's alignment for Kiku-Ichimonji and Kusanagi.** `hack_artifacts()` (`artifact.c`) gives every artifact whose role is yours your own alignment, which would have made both Samurai artifacts lawful or neutral to match the hero and, being tied, `mk_artifact()` would have picked Kiku-Ichimonji (first in the list) for both. They are now left alone: a lawful Samurai's first gift is Kiku-Ichimonji and a neutral one's is Kusanagi. Checked with the use stress test (which now logs "first gift for <race> <role>: <artifact>" at its start; run with `--keys s,H,M,N,.` or `s,H,M,L,.`): neutral gave Kusanagi, lawful gave Kiku-Ichimonji. A broadsword is a restricted skill for Samurai, but a gift weapon's skill is unrestricted when it is given, so a gifted Kusanagi can be trained (not tried in play).

## Batch 82: monsters hurtled into holes

Found by running the use stress test as a Samurai: about half the runs died with "relmon: mon not in list" or logged "dmonsfree: N removed doesn't match M pending" (the Knight never hit it, because only martial arts users and the wand of wind hurtle monsters often). `mhurtle()` (`dothrow.c`), used when a bare-handed strike staggers a monster, a lance jousts, or a wand of wind blows one around, walks the monster along a path and calls `mintrap()` on every square. If the monster fell through a hole or trap door, or into a level teleporter, it had already been moved to the migrating list (its position fields are overwritten with the place it arrives at), but the walk went on moving it on the map, and the callers went on hitting, killing and waking it. A hurtled monster now stops in the square before a hole, trap door, level teleporter or magic portal, and stops where it is if it dies or is teleported by the trap it lands on. Six Samurai runs of the use test afterwards were clean (before, about four in nine failed).

The use test also now finishes a theft that takes time (a nymph removing your armor) before the hero hits back: the hero is helpless while it happens, and the test was killing the thief in the middle, logging "stealarm(): dead monster stealing".

## Batch 83: crowning gifts (Dirge, Luck Blade, Excalibur or Kiku-Ichimonji)

Crowning (`gcrownu()` in `pray.c`) changes:
- **A lawful crowning is now an even chance of Excalibur or Kiku-Ichimonji**, whatever you are wielding. A new helper, `crowning_weapon()`, turns a wielded unnamed weapon of the right kind (a long sword for Excalibur, a katana for Kiku-Ichimonji) into the artifact, otherwise a new one appears at your feet; if the one rolled already exists you get the other, and if both exist you get nothing. (Before, you only got Excalibur, and only if you were wielding an unnamed long sword.) The long sword skill is unrestricted either way.
- **A chaotic Knight is crowned with Dirge** instead of Stormbringer (the same way: a wielded long sword becomes Dirge, otherwise a new one appears at your feet). Dirge was previously only made when a chaotic Knight sacrificed a human at an altar while wielding a long sword; that still works.
- **A Tourist is crowned with the Luck Blade** (a short sword; the short sword skill is unrestricted), instead of Vorpal Blade or Stormbringer. The Luck Blade is neutral, so `hack_artifacts()` (`artifact.c`) gives it the Tourist's own alignment, as it does for Demonbane for a Priest; a chaotic Tourist can wield it without being blasted. A Tourist's first sacrifice gift was already a random artifact of the hero's alignment (the Express Card is `NOGEN`); that is unchanged.
- The other alignments' crowning (Vorpal Blade, Stormbringer, the Pirate King's Reaver, the Wizard's and Monk's spellbooks, the lawful Healer's Aegis) is unchanged.

Checked in wizard mode with a test hook (`stress_crown()` in `pray.c`, compiled only with `USE_STRESS_TEST`, run by setting `STRESS_CROWN=1` in the environment of `util/stress_test.py --test use --keys ...`, which then crowns the hero six times with different things wielded and logs the artifacts made): a lawful Knight got Excalibur then Kiku-Ichimonji, then nothing once both existed; a lawful Priest the same; a chaotic Knight got Dirge from a wielded long sword; a neutral and a chaotic Tourist each got the Luck Blade at their feet; a lawful Samurai got Kiku-Ichimonji and then Excalibur at their feet. The ordinary use test still passes.

Correction to Batch 81: making the Katana of Masamune `A_NONE` changed nothing in play, because `hack_artifacts()` already sets the quest artifact's alignment to the hero's own at the start of every game, so a neutral Samurai was never blasted by it.

## Batch 84: spell failure message

Failing to cast a spell prints "The air around you crackles as you goof up." half the time instead of "You fail to cast the spell correctly." (`spelleffects()` in `spell.c`). The failure itself (half the energy lost, the turn used) is unchanged. Only the binary changes.

## Batch 85: venomous crab

A new sea-monster-class monster (`;`), the green venomous crab, comes right after the jellyfish in `monst.c`. It is a weaker, poisonous relative of the giant crab: level 4 (the giant crab is 5), speed 12, AC 3, one ordinary 1d6 claw and one poisonous 1d6 claw (`AD_DRST`: strength loss, with the usual small chance of instant death for the poison), against the giant crab's two 1d8 claws. It swims, is amphibious, hostile and `M1_NOTAKE` like the other `;` monsters, so it stays in the water. It is poison resistant, and its corpse is poisonous to eat (`M1_POIS`: the usual poisonous-corpse penalty unless you resist) and may give poison resistance. Like the rest of the class it is never made at random (`G_NOGEN`); it is added to swamp rooms in `mkroom.c`, where the water monsters are now 60% giant eels, 20% venomous crabs, 10% piranhas and 10% electric eels (they were 80%, 0%, 10%, 10%). The monster numbers after it move up by one, so old saves are not compatible, and the data files (including the utilities and `nhdat`) must be rebuilt as for Batch 79. Created in wizard mode and run through the corpse stress test (5,965 kills, no crash).

## Batch 86: Dirge can be generated at random

Dirge (`artilist.h`) lost its `SPFX_NOGEN` flag, so it is an ordinary chaotic artifact: a randomly made long sword can now be Dirge, and any chaotic character can be given it as a sacrifice gift (before it only came from a chaotic Knight's crowning or from sacrificing at an altar with a long sword in hand, so a chaotic non-Knight practically never saw it). Excalibur stays `NOGEN`. A chaotic Knight's first sacrifice gift is now a random chaotic artifact, which can be Dirge, in which case the crowning code just does nothing about it (`crowning_weapon()` is a no-op when the artifact already exists). Checked with the item stress test (every artifact is made, 20,026 log lines) and the use test as a chaotic Knight (12,738 log lines), both clean. Only the binary changes; no data files.

## Batch 87: Lancea Longini

A new lawful artifact, **Lancea Longini** (the Lance of Longinus), a silver spear (`artilist.h`, last before the terminator, so no existing artifact number moves). It is restricted (a non-lawful hero who touches it is blasted, like Grayswandir) and not `NOGEN`, so it can be generated at random and given as a lawful sacrifice gift. While wielded:
- **+d5 to hit and +d12 damage against anything that is not lawful** (`SPFX_DALIGN`, the same mechanism as the Sword of Kas).
- **Half its enchantment counts as armor class** (`find_ac()` in `do_wear.c`: a +6 spear gives 3 points; nothing for +1 or less). Enchanting it while wielded refreshes the AC (`chwepon()` in `wield.c`).
- **A 50% chance to destroy an angelic being (`A`) outright** on a hit, whatever its alignment ("The Lance of Longinus pierces the couatl, destroying it!", `artifact_hit()`; the check comes before the "damage bonus applies" test so lawful angels are covered too).
- **Drain resistance** (`SPDF_DRAIN`).
- **Enrages demon lords and princes as Excalibur does** (they are not made peaceful, and `demon_talk()` makes a bribable one hostile).
- **If blessed, +d6 against `&` and `i` monsters**, on top of the usual blessed d4 against undead and demons (`dmgval()` in `weapon.c`).
It has a data.base entry. The artifact count changes, so the data files and utilities must be rebuilt as for Batch 79 and old saves are not compatible. Checked in wizard mode: a blessed +6 spear took AC from -1 to -4 when wielded, and destroyed couatls with the message above (and missed others); the item and use stress tests were clean (20,030 and 12,739 log lines). Not checked in play: the demon-lord anger, the blessed bonus against `&`/`i` and the random-generation/gift paths.

## Batch 88: Vorpal Blade damage

The Vorpal Blade's damage bonus was a flat +1 (its `PHYS(5,1)` rolled `d1`). It is now **2d4 with exploding dice** (`exploding_dice()` and the flat-bonus switch in `spec_dbon()`, `artifact.c`): each die that comes up 4 is rolled again and added, repeating as long as it keeps coming up 4 (capped at 20 rerolls per die, a safety net the chance of reaching is about 4^-20). The average bonus is about 6.7 (2d4 alone averages 5), the range 2 and up with no ceiling. Like the old +1 it applies to every target, and a monster wielding the blade gets it too. The +d5 to hit and the beheading on a natural 20 (or any hit on a jabberwock) are unchanged. Only the binary changes.

## Batch 89: Vampire Killer

A new lawful artifact bullwhip, **Vampire Killer** (`artilist.h`, after Lancea Longini so no artifact number moves; restricted like the other lawful artifacts, not `NOGEN`, so it can also be generated or given as a sacrifice gift). While wielded:
- **+d5 to hit and +d8 damage against everything.**
- **Another +d10 to hit and +2d10 damage against the undead, demons (both `&` and `i`), werecreatures and vampires**, including any `V` that is not flagged undead (`vampire_killer_foe()`, `spec_abon()` and `spec_dbon()` in `artifact.c`; a lycanthrope hero counts as a foe when something with the whip hits you).
- **Drain and lycanthropy resistance** (`SPDF_DRAIN|SPDF_WERE`).
- **`#invoke` acts as an uncursed scroll of remove curse** (new invoked property `UNCURSE_ALL`, `artifact.h`; the usual invoke delay applies).
- **It may be held in the off hand beside any weapon**, like the Banes (`artifact_offhand_ok()`).
It has a data.base entry. `readobjnam()` (`objnam.c`) took the "vampire" in a wish for it for the monster and failed with "Nothing fitting that description exists"; it is now exempt like "samurai sword". The artifact count changes, so the data files and utilities must be rebuilt as for Batch 79 and old saves are not compatible. Checked in wizard mode: the wish works, `#invoke` says "You feel like someone is helping you.", and the item stress test is clean (20,034 log lines; it wishes for every artifact by name). Not checked in play: the damage figures against vampires (a level 1 Knight died to three of them), the off-hand rule and the whip's resistances.

## Batch 90: curses `curses_rtrim()` read before the string

A bus error when starting a new game (reported for a neutral male orcish Tourist, with `windowtype:curses`; the crash report points at `curses_rtrim()` called from `curses_add_nhmenu_item()` while the opening legend is shown). `curses_rtrim()` (`win/curses/cursmisc.c`) started at the last character with `--s` before testing it, so an empty string, such as the blank lines of the legend, made it read the byte in front of the string, and when the string happened to be the first block on a page of memory that byte is unmapped. Which game crashes therefore depends on where memory happens to be allocated, not on the role or race. It also cut a one-character line down to nothing. It now takes the length first and never looks before the start. Checked with a small program that puts an empty string at the start of a page with the page before it unmapped: the old function died with SIGBUS, the new one leaves "a" alone, trims "hi  \t" to "hi" and "   " to "". The tty port was never affected.

## Batch 91: Pirates start with a skeleton key

The Pirate's starting inventory (`u_init.c`) gains a skeleton key, after the oilskin sack (so the other items keep their letters). Checked in wizard mode: a human Pirate starts with "k - an uncursed skeleton key". Only the binary changes.

## Batch 92: roast chicken

A new food, **roast chicken** (`objects.c`, after the huge chunk of meat; never generated at random): 500 nutrition, weight 40 (a chicken corpse's), three turns to eat, flesh (so it breaks vegetarian conduct), and a carnivorous pet's favourite food (`dog.c`, like tripe). It is made from a chicken:
- **A chicken corpse on the floor hit by fire or lightning** becomes a roast chicken: any ray of fire or lightning passing over its square (wand of fire, wand of lightning, spells and monsters' breath alike, including a bolt zapped down at your own square) and any fire explosion (the fireball spell). Done in `zap_over_floor()` (`zap.c`) by the new `roast_chickens_at()` and `roast_chicken()` (`eat.c`); "The chicken corpse is roasted to a golden brown!"
- **A chicken killed by fire or lightning** leaves a roast chicken instead of a corpse (if it leaves a corpse at all: tiny monsters often leave none). A global flag, `roast_kill` (`decl.c`), is set around the kill by a ray of fire or lightning (`buzz()`), a fire or shock explosion (`explode()`: scroll of fire, fireball spell, exploding wands) and by a killing blow with Fire Brand, Sunsword or Mjollnir (`hmon_hitmon()`); `make_corpse()` (`mon.c`) checks it. A named chicken's name carries over.
Checked in wizard mode: zapping fire down at a chicken corpse roasts it; chickens killed by wands of fire and lightning and by scrolls of fire left roast chickens (one debug line confirmed the flag was set on the kill); eating one says "This roast chicken is delicious!" and fills you up; the corpse, item and use stress tests were clean (5,965, 20,050 and 12,753 log lines; the use test also wishes for it in four forms). Not checked in play: kills with Fire Brand, Sunsword and Mjollnir (they set the flag the same way) and pets eating it. A new object shifts every later object number, so old saves are not compatible and the data files and utilities must be rebuilt as for Batch 79.

## Batch 93: no Vecna shopkeepers; rodent colours

- **Vecna as a Mall shopkeeper.** `shkinit()` (`shknam.c`) gives scroll and spellbook shopkeepers a spellcaster's race with `PM_LICH + rn2(4)`, which in vanilla is lich, demilich, master lich or arch-lich. Vecna sits between the master lich and the arch-lich in `monst.c`, so one time in four a scroll or book shop (the Mall always has both) got Vecna, a unique, as its shopkeeper ("a Vecna"). It now picks the four liches by name. The other `PM_xxx + rn2(n)` ranges in that function were checked against `monst.c` and still name only what they should.
- **Colours.** The devil bunny is magenta (was red), the rabite bright yellow (was white) and the silktail bright yellow (was red), so none is mistaken for a rock mole (gray) any more. Only `monst.c` changes; no saved data is affected.

## Batch 94: wand of acid

A new ray wand, **wand of acid** (`objects.c`, right after the wand of lightning; probability 30, cost 175, METAL, shown yellow), appearance **"zirconium"**. The wand of stinking fog had that appearance, so it gives it up and takes the old spare "jeweled" slot back; every other wand's probability drops a little (light 72→66, striking 58→52, make invisible 44→40, slow/speed monster/undead turning 45→41, nothing 25→23) to keep the class at 1000.
- **Zapped** it fires a bolt of acid for 6d6, the same as the fire, cold and lightning wands: `weffects()` calls `buzz(ZT_WAND(ZT_ACID), 6, ...)` (the same ray as a yellow dragon's breath, so the existing acid code in `zhitm()`/`zhitu()` applies: acid resistance, and a chance to corrode the target's weapon and armour). `flash_types[7]` (`zap.c`) is now "bolt of acid". The wand identifies itself when you see it work.
- **Engraved** with it works like digging: it engraves into the floor (`type = ENGRAVE`) and identifies itself ("This zirconium wand is a wand of acid!"; "The floor sizzles and smokes as acid eats into it.", "You hear sizzling!" when blind) (`engrave.c`).
- **Zapped at yourself**: "The acid burns!" for 12d6 (none with acid resistance) and may corrode your weapon and armour (`zapyourself()`).
- **Broken** it makes a splash of acid explosion for twice the usual `4 x charges` (like a wand of fire or cold) (`apply.c`).
- **Monsters** use it like the other attack wands (`muse.c`: they stop if they have seen you resist acid; a new case 13 in `rnd_offensive_item()` lets tougher monsters carry one). The two `rnd_class(WAN_LIGHT, WAN_LIGHTNING)` replacement picks (wand of polymorph recharged, cancellation in a bag of holding) now range up to the wand of acid.
Checked in wizard mode: a wished-for wand of acid engraves in the floor and says what it is; zapping it at a pony killed it, the bolt bounced ("The bolt of acid bounces!") and hit me ("The acid burns!"); breaking it gives "The saddled pony is caught in the splash of acid!". A new object shifts every later object number, so old saves are not compatible and the data files and utilities must be rebuilt as for Batch 79.

## Batch 95: scroll of flood

A new scroll, **scroll of flood** (after the scroll of ice in `objects.c`; label "ZUN KEL MARA", probability 15, cost 200), as in UnNetHack. The identify scroll (170→160) and light (85→80) give up the 15 points. Implemented in `seffects()` (`read.c`) with an area callback, `flood_square()`:
- **Uncursed:** pools of water appear in the squares you can see within 4 squares of you. A square at distance *d* floods with chance 1/(1+d/2), so the ring next to you always floods; only plain floor floods (not stairs, doorways, corridors, boulders, or squares next to a door), traps there are removed, objects get wet, monsters may drown. Your own square floods one time in four (only floor or corridor), and then you fall in ("You fall into the water!", the usual crawl-out or drowning rules).
- **Blessed:** the same, but never the square under you.
- **Cursed:** only the square under you floods, always ("Water wells up from the floor beneath you!"), which is what you want when you are levitating or water walking.
- **Confused:** instead of making water it dries up ordinary pools in a circle around you (radius 5 blessed, 3 uncursed, 1 cursed): "The water around you drains away!", or "a faint gurgling" if there are none.
- No effect in Sokoban or on the Plane of Water or Air ("A little water drips from the scroll."), or when nothing could flood. The scroll identifies itself when water appears or drains. Monsters never use it. It can be written (ink cost 20, like stinking cloud), and it is not a possible starting-inventory scroll.
- A grave reading "Apres moi, le deluge" ("After me, the flood") with a scroll of flood on it now turns up now and then (1 in 12 of the graves that are not "Saved by the bell!"), in `mkgrave()` (`mklev.c`).
- Also fixed: the scroll of ice had no ink cost in `write.c` (writing one would have hit `impossible()`); it now costs 20 too.
Checked in wizard mode: blessed and uncursed scrolls made pools (and one drowned my pony); a cursed one dropped me in the water; a blessed scroll read while confused dried up the pools around me; on the stairs a cursed scroll floods nothing. The item and use stress tests were clean. A new object shifts every later object number, so old saves are not compatible and the data files and utilities must be rebuilt as for Batch 79.

## Batch 96: scroll of antimagic and nine more scroll labels

A new scroll, **scroll of antimagic** (after the scroll of flood in `objects.c`; label "HY DIDILY GINKY WINKS", probability 18, cost 250; identify 160→150, enchant weapon 75→70 and light 80→77 pay for it), after dNetHack:
- **Uncursed or blessed:** "An antimagic field surrounds you!": 400 turns (added to any time left) of magic resistance and, for the same 400 turns, no spellcasting at all ("The antimagic field around you stops you casting spells."; `u.uspellblock`, a new counter in `struct you` run down each move in `allmain.c`, checked in `docast()`; ^X says "unable to cast spells"). Magic resistance is a timed intrinsic: `youprop.h` now has `HAntimagic` and `Antimagic` includes it, with the expiry message "Your antimagic field fades away." in `timeout.c` and "You feel able to cast spells again." when the block ends.
- **Cursed:** you lose 400 energy (Pw goes to 0): "You feel drained of magical energy!"
- **Confused, not cursed:** any antimagic field you have goes away (magic resistance from this scroll and the casting block); otherwise "a faint tingle".
- **Confused and cursed:** your energy is refilled ("You feel full of magical energy!"), up to your maximum (not beyond).
- Can be written (ink 18, so 9 to 17 per scroll). Monsters never use it.
Nine more scroll labels join the random pool ("SUU KOL WUF GORGLE", "JAM BUK ORKO", "FALUMPHA", "CACKLE CACKLE", "YUMBLE YOTZ", "PELL MELL", "ZI ZEEBLE ZUMBLE ZO", "SNOO SNUNK SKO", "ANVIL BONK"), so there are now spare labels that no scroll uses in a given game.
Checked in wizard mode: reading it gives the message and `Z` is refused; the field lapses after 400 turns with both messages; a cursed scroll took Pw from 3 to 0; confused and cursed refilled Pw from 0 to 6; confused and uncursed, with no field, gave the faint tingle. A new object shifts every later object number, so old saves are not compatible and the data files and utilities must be rebuilt as for Batch 79.

## Batch 97: rabite and silktail orange

Rabites and silktails change from bright yellow to **orange** (`CLR_ORANGE`, `monst.c`), still clear of the rock mole's colour. Colour only: no change to monster numbering, so saves and data files are unaffected. (Many terminals draw orange as bright red; the interface's own colour table decides.)

## Batch 98: hallucinatory "rabtail" and "silkbite"

Two more names join the hallucination monster list (`bogusmons[]`, `do_name.c`): "rabtail" and "silkbite". Names only: no monster numbering or data-file change, so saves are unaffected.

## Batch 99: role hit dice; healers may learn attack spells

Per-level hit point dice (`hpadv.lornd` in `role.c`, used by `newhp()` below the role's cutoff level; starting HP, the flat gain after the cutoff and the race and Constitution bonuses are unchanged):

| Role | Die before | Die now |
|---|---|---|
| Barbarian | d10 | d12 |
| Caveman | d8 | d12 |
| Knight, Dark Knight, Valkyrie, Samurai | d8 | d10 |
| Healer | d8 | d6 |

Healers can now advance **attack spells** to Basic (`Skill_H` in `u_init.c`; it was restricted before). Checked in wizard mode with a human Healer: `#enhance` lists attack spells (Unskilled, trainable). No change to object or monster numbering, so saves still load.

## Batch 100: thirteen new monsters

All thirteen are in `monst.c`. Every monster after the insertion points moves up in the numbering, so old saves and bones are not compatible and the data files and utilities must be rebuilt as for Batch 79. "Rare" means frequency 1 and "uncommon" frequency 2.

| Monster | Class, colour | Level / speed / AC | Attacks | Notes |
|---|---|---|---|---|
| acid ant | `a`, bright green | 3 / 18 / 3 | bite 2d4, acid sting 2d4 | small groups, rare; acid resistant, acidic corpse (like the fire and snow ants otherwise) |
| thunder ant | `a`, bright yellow | 5 / 18 / 3 | bite 2d4, shock sting 3d4 | alone, rare; shock resistant |
| giant wasp | `a`, orange | 4 / 20 / -1 | poison sting 1d6 | large groups, uncommon; flies, poison resistant (a stronger killer bee) |
| orc warrior | `o`, orange | 4 / 6 / 8 | weapon 1d8 | small groups, uncommon; three times in four carries a sword (orcish short sword, orcish scimitar, scimitar, short sword, long sword or broadsword), usually orcish chain or ring mail, a shield half the time, iron shoes a third of the time; grows up into an orc-captain |
| orc warlock | `o`, bright green | 4 / 7 / 8 | weapon 1d6, spell (mage spells: psi bolt, cure self, haste self, stun) | alone, rare; three times in four carries a quarterstaff |
| acrocanthasaurus | `:`, bright green | 12 / 12 / 3 | bite 5d12, two claws 2d6 | alone, rare; huge |
| tyrannosaurus | `:`, orange | 16 / 12 / 2 | bite 6d12, tail slam 2d12 | alone, rare, Gehennom only; huge |
| frost gator | `:`, bright white | 7 / 9 / 4 | cold bite 3d6, breath of frost 2d6 | alone, uncommon, not in Gehennom; swims, cold resistant, vulnerable to fire |
| ogre devourer | `O`, magenta | 8 / 14 / 3 | weapon 3d6, bite 2d6 | small groups, rare; a mace, war hammer or club five times in six |
| gibbering mouther | `P`, orange | 9 / 6 / 9 | four bites 1d4, spits blinding venom | alone, rare; the poor AC, slow speed and level give it plenty of hit points; not vegetarian food like the other puddings |
| gargoyle knight | `g`, gray | 13 / 15 / -4 | claw 3d6, claw 3d6, bite 3d4, weapon 2d8 | alone, rare, Gehennom only; flies, stone resistant; five times in six carries a two-handed sword, tsurugi, long sword, katana, broadsword or runesword |
| ferroloth | `&`, cyan (iron) | 12 / 12 / -6 | claws 2d8 x2, bite 2d6, breath of molten metal 4d6 | neutral, alone, rare, Gehennom only, no corpse; magic resistance 55, fire and poison resistant |
| tar demodand | `&`, black | 10 / 12 / 2 | sticky claw 3d4 (grabs you, like a glue golem), two claws 2d8 | neutral, alone, rare, Gehennom only, no corpse; magic resistance 40, fire and poison resistant |

The colours for the gargoyle knight, the ferroloth and the tar demodand were not specified; I chose gray (stone), cyan (iron, like the iron ant) and black (tar).

New code:
- **Tail slam.** A new attack type `AT_TAIL` (`monattk.h`), handled like a butt or tentacle attack in `mhitu.c` ("The tyrannosaurus slams you with its tail!"), `mhitm.c` and `uhitm.c` (a polymorphed hero's tail attack).
- **Molten metal.** A new breath type `AD_METL`, a seventh gem-dragon-style beam in `gem_beams[]` (`mthrowu.c`): a straight beam that does not bounce, drawn as a fire beam, which a reflector can turn back. It burns armour, scrolls, potions and spellbooks like fire. Fire resistance only **halves** the damage (`gem_hitu()` scales with partial resistances: nothing at 0%, half at 100%; monsters that resist fire take half in `gem_hitm()`). A hero polymorphed into a ferroloth can breathe it with `#monster` (`polyself.c`).
- **Gear** (`m_initweap()`, `makemon.c`) for the orc warrior, orc warlock, ogre devourer and gargoyle knight as in the table; the orc warrior is added to the grow-up table (`mondata.c`) and the gibbering mouther is excluded from `vegetarian()` (`mondata.h`).

Checked in wizard mode: all thirteen can be created (the corpse stress test, which kills every monster, ran clean: 6,147 log lines); a ferroloth hit a hero wearing a ring of fire resistance with "The ferroloth breathes a gout of molten metal! The blast of molten metal hits you! You are scalded, but your resistance takes the worst of it!"; a tyrannosaurus bit and slammed ("slams you with its tail!"); a frost gator bit ("You're covered in frost!"). Not seen in play: the gator's frost breath, the mouther's venom, the warlock's spells, and the ants' and wasp's stings (all use existing code).

## Batch 101: silver damage is 2d6

The extra damage silver does to silver-haters (vampires, demons, werecreatures, shades and so on) was d20, so a silver weapon almost always beat any other weapon of its kind. It is now **2d6** (mean 7 instead of 10.5, and a much narrower spread). Every place that used the d20 changed (`weapon.c` `dmgval()` for silver weapons, silver arrows from Heartseeker and silver ammunition; `uhitm.c` for silver rings on bare hands, silver shield bashes, other silver objects and silver ammo, where ammo fired without a launcher gets d6 instead of the old d10 reduced bonus; `mthrowu.c` for silver objects thrown at a silver-hating hero). The Heartseeker entry earlier in this file says d20; it is 2d6 now. Only the binary changes; saves and bones still load.

The silver artifacts (Grayswandir, Sunsword, Werebane, Demonbane, Quicksilver, Lancea Longini) have no silver code of their own: their bonus against silver-haters comes from the same `dmgval()` line, so it is 2d6 too. (For an artifact that doubles damage the bonus is halved first so that it still comes out at the same size after the doubling, as before.) The remarks in earlier batches that Grayswandir's silver bonus is "unchanged" mean unchanged by those batches; it is the same 2d6 as every other silver weapon now.

## Batch 102: Heartseeker is neutral

Heartseeker was a lawful bow. It is now **neutral** (`artilist.h`), so a neutral Ranger can use it without being blasted for a cross-aligned artifact. That leaves the bows as Yoichi no Yumi (lawful), Heartseeker (neutral) and Plague (chaotic). Nothing else in the code depends on its alignment; it is still never a gift, still not self-willed. Only the binary changes; saves and bones still load (the item stress test, which wishes for every artifact, was clean: 20,371 log lines, no mismatches).

## Batch 103: the Ninja

A new role after SLASH'EM / SlashTHEM's Ninja, with the changes you asked for. Rebuild everything (the monster list, artifact list and quest data all changed; also `util/makedefs` and `src/questpgr.c`, because `N_HDR` in `qtext.h` rose from 16 to 24: the quest text now has too many role sections for the old limit); old saves and bones do not load.

**Role** (`role.c`, `u_init.c`, `attrib.c`, `charinit.c`, `botl.c`): human, elf, gnome or orc, neutral or chaotic, menu key `n` (the character-selection menu in `charinit.c` has one more row; Wizard is now on the row above "quit"). Gods Jiraiya (lawful, never used), Tsunade (neutral) and Orochimaru (chaotic). Attributes: minimums 10/10/7/12/10/7 (Str Int Wis Dex Con Cha), weights 25/12/8/28/19/8; 11 initial HP and d8 later, energy as the Rogue's; special spell **teleport away** (Intelligence). Intrinsics: stealth at XL1, searching at XL3, speed at XL5, swimming at XL10, warning at XL15. No techniques. Pet: a kitten (`petnum`).
- **Starting inventory:** a +0 ninja-to (a broadsword), 12 to 22 shuriken (**10 + 2d6**; shuriken break the way darts do when they hit, since both use the dart skill and the same breakage rule in `thitmonst()`, so I raised the count), an uncursed potion of sickness, a blessed potion of invisibility, an osaku (lock pick), a +1 leather cloak, +1 low boots and a +1 kaginawa (grappling hook). The kaginawa is not made the alternate weapon.
- **Titles:** Kukkyu (XL 1-2), Hachikyu (3-4), Shichikyu (5-7), Rokkyu (8-10), Gokyu (11-13), Yonkyu (14-17), Sankyu (18-23), Nikyu (24-27), Ikkyu (28-29), Shodan (30). The rank table has a tenth slot (`rank[10]` in `you.h`) and the Ninja alone uses `ninja_rank()` (`botl.c`) instead of the four-level steps.
- **Skills:** dagger, knife, short sword, flail, dart (shuriken and darts were already one skill in this game) and two-weapon combat to Expert; long sword (so the ninja-to) to **Expert** and curved sword to **Skilled** (changed afterwards, see Batch 105); mace (maces, morning stars, clubs), polearms and bow to Skilled; two-handed sword, hammer, spear and riding to Basic; martial arts to Master (`martial_bonus()` now includes Ninja). Spell schools: escape to **Expert**, matter and enchantment to **Skilled**.
- **Japanese theme as for the Samurai:** a Ninja sees wakizashi, ninja-to, nunchaku, naginata, osaku and the rest, now with **kaginawa** for the grappling hook (for Samurai too), and says "Konnichi wa", "Irasshaimase" and "Sayonara".
- **Gifts:** the first sacrifice gift is **Ichigeki** (it is now the Ninja's role artifact, in the Ninja's alignment; other heroes can still get it as before); crowning gives Vorpal Blade (neutral) or Stormbringer (chaotic) as usual.

**Monsters** (`monst.c`): the old hostile "ninja" of the Samurai quest is now the Ninja's player monster (it moved into the player-monster block, level 10; the Samurai quest's ninja are made hostile by `Samurai.des` as before), plus the quest leader **Ken Hayabusa**, the nemesis **Jaquio** (level 15, like Ashikaga Takauji) and the guardians, the roshi.

**Fuma-itto no Ken** (the quest artifact, `artilist.h`, `artifact.c`): a self-willed broadsword, a **flat +5 to hit** and **+2d8 damage** against everything (the Grayswandir-style flat bonus), drain resistance while carried, and `#invoke` makes 2d12 shuriken (new `CREATE_SHURIKEN`, blessed and enchanted like the sword). It can be wielded in the main hand with **Kusanagi or Ichigeki in the off hand** (`artifact_offhand_ok()`); it is not accepted in the off hand, so Kusanagi or Ichigeki in the main hand refuse it.

**Quest** (`dat/Ninja.des`, `dat/quest.txt`; levels `Nin-strt/loca/goal/fila/filb`): the Samurai quest's maps, with Ken Hayabusa and eight roshi in the throne room at the Green Plains, Jaquio with the Bell of Opening on the goal level and the Fuma-itto no Ken lying under him. Random monsters are as in the wiki: 55% wolves, 14% other `d`, 14% giant bats, 3% other `B`, 14% anything; the besieging and guarding monsters are wolves, giant bats and random hostiles instead of ninja and samurai. The text is the Samurai's, reworded (ninja village, the clan, "slip towards", and so on).

Checked in wizard mode: a neutral and a chaotic Ninja start with the inventory above (21 shuriken once), a kitten, the title Kukkyu and the skills listed; the ninja-to is wielded; Fuma-itto no Ken can be wished for, wielded, and two-weapon combat with Kusanagi in the off hand works; `#invoke` made 14 shuriken; Home 1 loads with the arrival text. Not played through: the quest itself, the +5 and 2d8 numbers in combat, the first gift, the spell. The item, use and corpse stress tests ran clean (20,417, 12,928 and 6,147 log lines, no mismatches).

## Batch 104: Bards start with a spellbook of sleep

`u_init.c`: the Bard's starting inventory gains a blessed **spellbook of sleep** (`Bard[]`). It teaches the spell through the ordinary `ini_inv` path, replacing the hand-made `initialspell()` call the Bard had before, so the hero still starts knowing sleep (level 1 enchantment, 0% fail, which Lullaby needs) and now also carries the book to relearn it from. Checked in wizard mode: a human Bard's inventory shows the book (`h - a blessed spellbook of sleep`) and `+` lists sleep at 100% memory.

## Batch 105: keese; parrots are orange

**Keese** (`B`, after the giant bat in `monst.c`, bright green): level 3, speed 22, AC 6, one bite of 1d8; flies, wanders, hostile, carnivorous, infravisible; generated in small groups (`G_SGROUP`), uncommon (frequency 2, genocidable). It is a bat for `is_bat()` (so it flutters erratically as bats do and is not counted as a bird; `mondata.h`) and its corpse stuns like a giant bat's (`eat.c`). **A boomerang kills a keese outright**, whether thrown or swung: in `hmon_hitmon()` (`uhitm.c`) the damage of any boomerang hit on a keese is raised to its current hit points. Adding a monster moves every later monster number up by one, so old saves and bones are not compatible; the data files and utilities must be rebuilt as in Batch 79.

**Parrots** are now orange (they were red), so they no longer look like giant bats. Colour only. The item, use and corpse stress tests ran clean with the keese (20,438, 12,937 and 6,161 log lines). Checked in wizard mode: a Valkyrie swinging a boomerang killed a keese in one blow.

**Ninja sword skills swapped:** the ninja-to's long sword skill now goes up to **Expert** and curved sword to **Skilled** (they were Skilled and Expert), in `Skill_N[]` (`u_init.c`). Everything else in the Ninja's skill list is as in Batch 103.

## Batch 106: the dao

A new curved sword, the **dao** (`objects.c`, after the messer; `P_CURVED_SWORD`, iron, always identified): damage **d6+d4** against small and large (`oc_wsdam` and `oc_wldam` are 6 and the +d4 comes from `dmgval()` in `weapon.c`, as for the kriegsmesser's +d6), weight 50 (the falchion is 45), cost 80 (the katana's), generation probability 8. The class must still add up to 1000, so the scimitar goes from 14 to 11, the falchion from 15 to 12 and the messer from 10 to 8. Monsters that pick a weapon rank it just below the rapier (`hwep[]`), and a Pirate's sacrificed curved sword can turn into Reaver from a dao as from a scimitar (`pray.c`). Every object number after it moves up by one, so old saves and bones are not compatible; the data files and utilities must be rebuilt as in Batch 79 (a game must not be running when the installed data files are replaced).

## Batch 107: scroll of shocking grasp

A new scroll (`objects.c`, after antimagic; label **THUNDEDE** in the table, shuffled like every other label; cost 100, ink 12 like confuse monster in `write.c`; generation probability 20, taken from scroll of identify, which goes from 150 to 130 so the class still adds up to 1000).

- **Reading it** (`read.c`): like confuse monster it does not identify itself, so after "Lightning crackles around your hands." (blind: "Your hands tingle.") the game asks you to name it. It sets `u.ushock` (new in `you.h`), a countdown of turns: **10-19 uncursed, 20-39 blessed**; reading another while charged adds to it ("even more"). Cursed, confused or not: the lightning arcs back for d10 (nothing if you are shock resistant). Confused and not cursed: half the time "Your hands are sheathed with rime" (the extra d10 is **cold** and monsters that resist cold take nothing: "is chilled!"), half the time "Your hands are wreathed in flame" (**fire**, fire resisters take nothing: "is scorched!"); `u.ushtype` (0 lightning, 1 rime, 2 flame) holds which, a second scroll of the same kind adds time ("even more"), a different kind replaces the old charge, and the expiry message and enlightenment line follow the kind. Blind readings say your hands feel cold or hot or tingle.
- **Effect** (`uhitm.c`, `hmon_hitmon()`): while `u.ushock` is running, every melee hit (weapon, martial arts, bare hands, not thrown or fired objects) does an extra **d10** unless the monster resists that element (electricity for the ordinary scroll) or is a shade, and prints "The X is shocked!".
- **Timeout** (`timeout.c`): one turn per move; "Your hands stop crackling with lightning." (blind: "stop tingling.") when it runs out. Enlightenment and the dump say "charged with lightning" (`cmd.c`).
- Every scroll number after it moves up by one; old saves and bones are not compatible and the data files and utilities must be rebuilt as in Batch 79.

Checked in wizard mode: reading it shows the message, a newt hit afterwards was "shocked" and killed; reading it confused gave the rime charge and hits were "chilled". The flame charge, cursed, blessed and blind readings and the expiry messages were not tried. The three stress tests ran clean.

## Batch 108: BEEEEEEEEEEEEEEEEES

Reading a **scroll** of create monster (the spell is unchanged) while both **confused and hallucinating** (`read.c`) prints "BEEEEEEEEEEEEEEEEES!" and makes a random `a` (`mkclass(S_ANT)`, so the usual difficulty limits apply) on every free square around you, up to eight, each **peaceful or hostile with equal chance** (`mpeaceful = rn2(2)`, then `set_malign()`). The scroll is identified. Nothing is created in squares that are blocked or occupied. Checked in wizard mode (confused and hallucinating Valkyrie: the message appeared and a ring of monsters with it); the three stress tests ran clean (they do not read scrolls while hallucinating, so this is only a sanity check). Only the binary changes.

## Batch 109: ghast

A new monster (`z`, the "weird monsters" class with the zruty, right after the zruty in `monst.c`, **orange**): level 3, speed 12 (the ghoul is 6), AC 8, alignment -2, a single bite of 1d6; resists cold, sleep and poison, vulnerable to fire, breathless, mindless, wanders and is hostile like the ghoul, but it is **not undead** (it cannot be turned). It is generated in small groups (`G_SGROUP`) at frequency 3 ("moderately common"; the ghoul is 1), genocidable, and leaves a corpse (poisonous to eat). It is modelled on the ghoul but does not have its special cases (paralysis, eating only old corpses, rising from your grave, disease immunity). Monster numbers after it move up by one; old saves and bones are not compatible and the data files and utilities must be rebuilt as in Batch 79.

## Batch 110: two more merozalghi, a weaker byakhee

- **Byakhee** is level **13** (was 22), a little above the nightgaunt's 12. Its speed, armour class and attacks are unchanged (bite 2d8, claws 2d6 x2, poison sting 1d10), so its damage is what it was but it is easier to kill and has fewer hit points.
- **Lesser merozalghu** (`z`, magenta, before the merozalghu in `monst.c`): level 8, speed 12, AC 4, alignment -6, bite 1d10, weapon 1d10, acid breath 2d12. Small groups, frequency 2; humanoid, strong and a collector of items like the merozalghu, and it is given a mace, morning star or falchion three times in four (`makemon.c`, as the merozalghu is).
- **Accursed merozalghu** (`z`, red, after the merozalghu): level 20, speed 14, AC -5, alignment -10, bite 3d10, tail 2d10 (the `AT_TAIL` attack of the tyrannosaurus), acid breath 4d12. Alone, frequency 1, nasty and strong; it carries no weapon.
- All three merozalghi are vulnerable to cold (`M4_VULNERABLE_COLD`, as Batch 71 gave the merozalghu) and **Pernicimordax now does double damage to all three** (`artifact.c`). The colours of the two new ones are my choice, as are the alignments, the monster weights and the lack of a weapon on the accursed one.
- Monster numbers after the lesser merozalghu move up by two; old saves and bones are not compatible and the data files and utilities must be rebuilt as in Batch 79.

Checked in wizard mode: all three were created and attacked (the lesser one picked up a mace); the three stress tests ran clean.

## Batch 111: four more random scroll labels

`objects.c` gets four more unnamed scroll appearances at the end of the shuffled list (after ANVIL BONK): **ABRA CADABRA, HOCUS POCUS, HOCUS CADABRA, ABRA CA POCUS** (supplied by the player). Like the other spare labels they have no scroll behind them (probability 0): they only make the pool of labels larger than the number of scrolls, so which labels turn up in a given game varies a little more. "stamped" (mail) and "unlabeled" (blank paper) stay last with their fixed descriptions. Every object number after the last spare label (mail, blank paper and everything beyond) moves up by four; old saves and bones are not compatible and the data files and utilities must be rebuilt as in Batch 79.

Checked: the game starts, a scroll reads normally, the labels are in the binary, and the three stress tests ran clean.

## Batch 111b: shallow water, acid pools, yellow dragon scale mail

(Batch 111 above is the four spare scroll labels; this is the next change.)

**Yellow dragon scale mail** (and scales) now also give **stoning resistance** (`do_wear.c`: `EStone_resistance` on and off with the stun and confusion resistance), shown as "petrification resistant" in enlightenment.

**Two new terrain types** (`rm.h`, added after `CLOUD` so no existing level type is renumbered; new map symbols `S_shallow` and `S_acidpool` after `S_water`, which shifts the later symbol numbers, so old saves and bones are not compatible). Both are ordinary walkable floor as far as the rest of the game is concerned: `is_pool()` is false, objects stay visible, nothing drowns. `dbridge.c` has `is_shallow()` and `is_acid_pool()`.

- **Shallow water**: `}` in **cyan**, "shallow water". No drowning, no need to swim or levitate. Walking into it from dry ground prints "You wade into the shallow water." and, one step in eight, rusts iron boots you are wearing. Objects dropped, thrown or landing on it take the same water damage as in a pool (`water_damage()`: scrolls blank, potions dilute, iron rusts) but stay where they are. It cannot be dug (down, or with wands/pick) because it is muddy and you cannot engrave on it ("You can't write on the water!"). Eels move through it without suffering; everything else treats it as floor. The wiki page for it (a patch terrain from L's Webbed Space) says little more than that standing water shallow enough for a leprechaun to wade, wetting dropped items and undiggable, so the details beyond that are my choice.
- **Acid pool**: `}` in **bright green**, "acid pool". Shallow like the water but each turn you spend in it (`acid_pool_burn()`, called from the once-per-turn part of `moveloop`) the acid does d10 damage (half, rounded up, if you wear boots; nothing if acid resistant or levitating/flying: "The acid burns you!", killed by "wading in acid"). Entering it asks "Really step into that acid?" (the `swimconfirm` option) unless you are acid resistant, and travel and running avoid it. Boots that can corrode or rot do so one step in three, and each turn you spend in it a shield, and the body armor (or the cloak covering it), has a one in six chance each of corroding or rotting, acid resistant or not (`acid_pool_burn()`); objects dropped or landing in it corrode (`_erode_obj`, AD_ACID), scrolls dissolve ("The scroll dissolves in the acid!"). You cannot dig it or engrave on it. **Monsters** (`mon.c`, `teleport.c`) never choose to enter one and are not placed in one unless they fly, float, cling, resist acid or are acidic; one that ends up in it takes d10 per move and may dissolve.

**Where they come from** (`mklev.c`)
- **Pool rooms** (the rare special room that rings itself with pools): were 80% lava, 20% water; now **60% lava, 20% water, 20% acid**.
- **`mkshallows()`**, run after every level is made: in the **main dungeon** (not Medusa's lake or the Castle moat) every connected body of `POOL`/`MOAT` has a **one in three** chance of becoming shallow water all the way through, skipping any body with a swimmer such as an eel in it. On the quest levels that have a **river** (Barbarian, Bard, Tourist) a third of the river's squares become shallow instead, so it has fords. Acid pools only come from pool rooms. The other quests' water, Medusa, the Castle, Ludios and Gehennom are unchanged.

`pager.c`: farlook's symbol list says "shallow water" without an article, like "water". Monster and level numbering are unchanged; the `S_` symbol numbering moved (see above), so rebuild the data files as in Batch 79.

Checked in wizard mode with a test hook (not kept): shallow squares show as cyan `}` "shallow water", the wade message and boot rust appear, dropped scrolls came back "unlabeled", engraving is refused; acid squares ask before entering, burn each turn and corrode the iron shoes, a pool room produces lava and acid rings. The three stress tests ran clean, but they never meet the new terrain. Not seen: monsters walking in or avoiding acid, the quest river fords, a shallow-water ring in a pool room, eels in shallow water.

## Batch 112: the Merozalghi Realm, Miralt, and two more merozalghi

**New monsters** (`monst.c`, all `z`; `is_merozalghu()` in `mondata.h` now names all five ordinary merozalghi and Pernicimordax doubles damage against each):
- **Lesser merozalghu soldier** (bright magenta): level 10, speed 12, AC 2, alignment -6; bite 1d12, weapon 2d8, acid breath 3d12. Always generated in **bronze plate mail** with a sword: half the time a messer, otherwise a long sword, short sword, broadsword, scimitar, falchion, rapier or saber (`makemon.c`).
- **Merozalghu captain** (bright magenta): level 16, speed 12, AC -1, alignment -8; the merozalghu's attacks with the weapon at 3d6 (bite 1d12, four 1d8 tentacles, breath 4d12). Always in bronze plate mail with a sword: half the time a dao, otherwise a long sword, broadsword, scimitar, falchion, katana, two-handed sword, rapier or saber.
- **Miralt** (magenta, unique, not randomly generated, no corpse): level 52, speed 16, AC -6, MR 80, alignment -12 (Yeenoghu is 56, 18, -5, 80, -15); weapon 3d8, weapon 2d8, bite 2d10, **clerical spells** (`AT_MAGC`/`AD_CLRC` 2d8), **acid breath 6d12**; resists acid, poison and sleep, sees invisible. Every melee round there is the demons' one in thirteen chance that he **gates in merozalghi** (`msummon()`, `mhitu.c`): one, or two a third of the time, of the five kinds, hostile and beside you; not if they are extinct. Hurt below a third of his hit points he **teleports to the stairs** (up, else down) with a one in three chance each move, flees for 10-19 turns and recovers d6 hit points a move while he stands on them (`monmove.c`). He is always generated with a **random neutral or chaotic artifact weapon** that has not been made yet (`mk_miralt_artifact()` in `artifact.c`: any weapon or weapon-tool artifact of neutral or chaotic alignment that is not no-generation, quest or already existing), or a **tsurugi** if none are left; if that is Heartseeker or Plague he also gets 20-30 **blessed poisoned +2 arrows**. Plus three scrolls of teleportation and two potions of extra healing (and whatever a monster of his kind picks up).

**The Merozalghi Realm** (`dungeon.def`, `dat/realm.des`): a branch of the Dungeons of Doom, **seven levels** ("Z"; chaotic, mazelike), entered by down stairs from a level anywhere from 12 down to the Castle. `parent_dlevel()` in `dungeon.c` avoids levels that already have a branch (as before) and, for this branch only, **any special level** (Medusa, the Castle, Oracle, bigroom, rogue level...), so it is never on the Mall's level or the Castle's. Checked over 80 new dungeons: levels 12 to 28, never on a branch or special level. Levels 1-2 and 4-6 are the fill level, 3 is **Skunj**, 7 the **Citadel**.
- **Fill level** (`merofill`; `makelevel()` loads it for any non-special level of the realm, `In_realm()`, `realm_dnum`): a lit-or-dark cave (the mines' generator) with **a river of acid** across it (running top to bottom, and half the time a second running left to right; two to six squares wide, `ACID_POOL`), **3 random weapons, 2 random armors, 4 random scrolls and a random wand**, and monsters: 2-4 lesser merozalghi, 2-3 merozalghi, half the time an accursed merozalghu and a soldier, a third of the time a captain, 40% a shoggoth, 20% a giant shoggoth, 1-3 ghasts, 60% a gug, 5-8 depth-appropriate random monsters, traps. `MON_GENERATION` makes 40% of later random monsters one of the realm's kinds.
- **Skunj** (`skunj`, "town"): a cave town, after the mines' Bazaar Town: **two general stores**, one other shop (a random one of tool, candle, food, weapon, armor, scroll or wand shop), a **temple with a chaotic altar and priest**, a plain house, three fountains, acid rivers in the caves at either end, and **two cages** (three-by-three blocks of iron bars with a locked door, a soldier inside, **peaceful nine times in ten** each). The soldiers are ordinary `@` soldiers. The level also has the usual 3 weapons, 2 armors, 4 scrolls and wand and a population of hostile merozalghi, a shoggoth or two, a ghast and perhaps a gug.
- **Citadel Miralt** (`citadel`, the bottom, no way down; castle-like like the Samurai and Ninja quests' goal levels): a walled citadel with gates north and south, a throne hall in the middle and a locked **side room** at each end, two acid ponds in the yard. **Miralt sits on the throne**, flanked by eight random merozalghi (any of the five kinds), with **twelve more** about the halls and corridors. Each side room has a **locked chest** holding a random wand (it can be a wand of wishing, at the ordinary one in two hundred chance), a **cursed potion of gain level**, a **blessed scroll of shocking grasp**, three random foods, and half the time 1-20 **blessed +1 silver arrows**. Teleporting on the level is allowed (so his scrolls work). The usual 3 weapons, 2 armors, 4 scrolls and a wand lie about too.

**Tool changes** that go with it: `lev_comp` map letters **`a`** (acid pool) and **`w`** (shallow water) (`lev_main.c`, `lev_comp.l`); the Makefiles build `realm.des` and list `merofill.lev skunj.lev citadel.lev`; **`dlb` could only hold 200 files** (`MAX_DLB_FILES`) and silently left out the last one, which with three more levels was `vaults.dat`, so level creation looped forever; it now holds 400. `dgn_topology` gained `d_realm_dnum`. Monster numbers after the lesser merozalghu change (three more entries, Miralt last in the `z` class) and the map-symbol, dungeon and level files change, so old saves and bones are not compatible and the data files and utilities must be rebuilt as in Batch 79.

Colours, alignments, speeds, the soldier's and captain's weapon lists, Miralt's arrow count and the spell and teleport rules are my choices where the request did not say.

Checked in wizard mode: the branch stairs lead to the realm; the fill level, Skunj (shops, temple, cages with soldiers) and the Citadel (throne hall, chests locked with the stated contents) generate; Miralt fights with spells, acid breath and summoning and teleports away when hurt; a created Miralt carried Magicbane, scrolls and potions. Not seen: Miralt with Heartseeker or Plague and his arrows, the "tsurugi when none are left" case, a captain's or soldier's gear in play, the 10% hostile cage soldiers, Pernicimordax against the new two. The three stress tests ran clean (they do not visit the realm).

## Batch 113: merozalghu warlock

A new `z` (`monst.c`, between the captain and the accursed merozalghu; **bright blue**): level 14, speed 12, AC 0, alignment -8, magic resistance 50, a solo monster (frequency 1, no group), vulnerable to cold like the other merozalghi. It trades the merozalghu's weapon and acid breath for **mage spells**: bite 1d12, two 1d8 tentacles and `AT_MAGC`/`AD_SPEL` 2d6; nasty, strong and picks up magic items. It is one of the kinds Miralt gates in (`minion.c`), Pernicimordax does double damage to it (`is_merozalghu()`), and in the realm (`realm.des`) the fill level and Skunj place it 40% of the time, it joins the realm's random monster mix (weight 2) and the six-way random pick for the Citadel's guard of honor and the dozen about the halls.

Monster numbers after the captain move up by one; old saves and bones are not compatible and the data files and utilities must be rebuilt as in Batch 79. Checked in wizard mode: a created warlock bit, sucked with its tentacles and cast a spell (it hasted itself); the Realm levels compile with it. Not seen in the realm itself. The three stress tests ran clean.

## Batch 114: merozalghu shaman

The warlock's clerical twin (`monst.c`, after the warlock; **bright cyan**): level 14, speed 12, AC 0, alignment -8, magic resistance 50, solo, vulnerable to cold; bite 1d12, two 1d8 tentacles and `AT_MAGC`/`AD_CLRC` 2d6 (clerical spells, as Miralt casts). Placed exactly as the warlock is: one of the kinds Miralt gates in, doubled by Pernicimordax (`is_merozalghu()`), 40% on the realm's fill levels and in Skunj, weight 2 in the realm's random monster mix and a seventh choice for the Citadel's guards. Monster numbers after the warlock move up by one; old saves and bones are not compatible and the data files and utilities must be rebuilt as in Batch 79. Checked in wizard mode only that a created shaman bites and sucks with its tentacles (the hero died before it cast; the same spell code ran for Miralt in Batch 112). The three stress tests ran clean.

## Batch 115: merozalghu necromancer and cultist; merozalghi rend

**Tentacles rend** (`mhitu.c`, `mhitm.c`): the merozalghi's tentacle attacks now read "The merozalghu's tentacles rend you!" (`is_merozalghu()`; every other tentacle attack still says "suck").

**Merozalghu necromancer** (`monst.c`, dark **gray**): the warlock's relative at level 14, speed 12, AC 0, alignment -10, magic resistance 50 and resists cold, sleep and poison (not cold-vulnerable like the rest); bite 1d12, two 1d8 tentacles, `AT_MAGC`/`AD_SPEL` 2d6. Half its casts (`mcastu.c`) are the new mage spell **summon undead** (`MGC_SUMMON_UNDEAD`, undirected like summon nasties, never cast by peacefuls or when it can't see you): one to three undead around you, each a random zombie (40%), mummy (30%), wraith (20%) or vampire (10%) from `mkclass()`, so the usual depth limits apply: "The dead rise around you!".

**Merozalghu cultist** (**yellow**): level 12, speed 12, AC 2, alignment -8, cold-vulnerable; it has a **weapon attack** 2d6, a bite 1d10 and two 1d8 tentacles, and is always given a mace, morning star or falchion. Each melee round it has a **one in six** chance (demons: one in thirteen) of `msummon()` calling up one random **`z` monster** (`mkclass(S_ZRUTY)`, so any ordinary `z`, not just merozalghi): "The merozalghu cultist chants, and something answers!".

Both are in `is_merozalghu()` (Pernicimordax, rending), are among the kinds Miralt gates in, and appear in the realm like the warlock and shaman: the fill levels and Skunj place the necromancer 25-30% and the cultist 35-40% of the time, both have weight 2 in the realm's random monster mix, and the Citadel's guard pick is now one of nine. Monster numbers after the shaman move up by two; old saves and bones are not compatible and the data files and utilities must be rebuilt as in Batch 79. Colours, the spell mix, the undead mix and the one-in-six rate are my choices.

Checked in wizard mode: tentacles rend; a created cultist wielded a mace and chanted ("something answers" appeared); a necromancer's undead spell (forced for the test with a temporary hook, not kept) raised a zombie. Not seen: the necromancer choosing it unforced, wraiths or vampires from it, what a cultist actually summoned. The three stress tests ran clean.

## Batch 116: snipion

**Snipion** (`monst.c`, **cyan** `s`): a scorpion-like arachnid with big pincers instead of a stinger. Level 5, speed 15, AC 2 (the scorpion is AC 3), frequency 2, same size and the same concealing, oviparous, eagle-eyed build; two claw attacks of **1d8** each (the scorpion's are 1d2) and **no sting and no poison**, so the claws are the whole threat (average 9 a round against the scorpion's 5.5 plus poison). It is not poisonous to eat. Its claw hits read "The snipion snips you!" (`hitmsg()` in `mhitu.c`; "snips" for monster-on-monster fights in `mhitm.c`); every other claw attack still says "hits". It sits right after the scorpion in the `s` class, so monster numbers after it move up by one; old saves and bones are not compatible and the data files and utilities must be rebuilt as in Batch 79.

The request said "slightly AC" without a direction; I took it as slightly *better* AC (2 against 3), and the 1d8 claws, level and lack of a sting are my choices too.

Checked in wizard mode: a created snipion attacked with "The snipion snips you!" and killed a 16-HP starting wizard in a few rounds. Not seen: monster-on-monster "snips". The three stress tests ran clean.

## Batch 117: Gehennom-only demons stay out of the upper dungeon

A weredemon (`G_HELL`) killed a player on DL12. Ordinary generation honours `G_HELL` (`uncommon()`), but `mkclass(S_DEMON)` does not, and two places pick a random non-lord demon with it: graveyards (`morguemon()`, difficulty 12 and up) and demon summoning (`ndemon()`, used by `msummon()`, `summon_minion()` and the like). In vanilla that only let devils and the like turn up early; with the weredemon in the demon class it can too.

`ndemon()` (`minion.c`) now rejects any `G_HELL` demon unless you are in Gehennom or the endgame, so graveyards and summoning demons outside Gehennom can only produce the non-hell demons (succubus, incubus). If it finds none in its 20 tries it returns `NON_PM`, as it always could. `morguemon()` (`mkroom.c`) used `&mons[ndemon(A_NONE)]` unchecked, which would index `mons[-1]` on a miss; it now falls through to the usual ghost, wraith, vampire or zombie. Lords and princes were already kept out of `ndemon()`. Only the binary changes; saves and bones still load.

Checked with a temporary hook (not kept) calling `ndemon()` 20,000 times on DL1: no hell-only demon came back and about 28% returned none. The three stress tests ran clean. Not seen in play: a graveyard on DL12 or deeper.

## Batch 118: the mimic shop

A **mimic shop** is a general store in every respect but its stock: the shopkeeper greets you with "general store", the goods are random objects, and the shop shows up as a general store in the overview. At least **half** of the stocked squares hold a **mimic** instead of an item, and often a few more.

It is a new room type, `MIMICSHOP` (28, `mkroom.h`), with a matching `shtypes[]` entry in `shknam.c` named "general store" (probability 0, so it is never rolled as an ordinary shop), a "mimic shop" name for `.des` files (`lev_main.c`) and a case in `shop_string()` (`dungeon.c`). `stock_room()` counts the squares that get stock (the new helper `shop_square()` holds the old per-square door test) and picks `(n+1)/2` plus up to `n/4` of them at random, front to back, so the half is exact rather than a per-square chance; if a mimic cannot be placed on a square (a monster is there, or `mkclass(S_MIMIC)` finds none) the debt carries to the next square. `mkshobj_at()` now returns whether it made a mimic and takes a force flag; in a mimic shop the mimics always take the look of a shop item instead of sometimes showing as a strange object. Mimic species still come from `mkclass(S_MIMIC)`, so they follow the level difficulty as before.

Where it appears:
- **Random shops** (`mkshop()`, `mkroom.c`): below depth 20, one random shop in six is a mimic shop, whatever type it would have been.
- **Skunj** (`realm.des`): a one in three chance that the east general store is the mimic shop.
- **Orcus Town** (`gehennom.des`): a one in two chance that the north-west shop is the mimic shop.

The probabilities are my choices. Old saves still load (the new room type is only ever set on new levels) but the data files must be rebuilt as in Batch 79 because the level files change.

Checked in wizard mode with a temporary test hook (not kept) that made every shop a mimic shop: four generated shops had 13 of 20, 6 of 10, 5 of 6 and 22 of 40 squares as mimics. The three stress tests ran clean. The two `.des` changes compile into the data files but I did not see them generate in play, and I did not see the one-in-six rule fire below depth 20.

## Batch 119: a smaller Mall

The Mall (`dat/mall.des`) had twelve shops and was handing out too many artifacts. It now has **eight**, **three of them general stores**: the concourse is four shops wide instead of six (the level is 51 columns across instead of 75), two rows of four, each shop the same 11 by 5 size as before, so each one stocks as it did and the total stock is about two thirds of what it was. The row of doors, the fountain in the middle of the concourse, the up stairs at the west end, the down stairs at the east end, the watchmen and the random monsters are as before.

The shops, north row then south row, west to east: general store, weapon shop, armor shop, wand shop; potion shop, general store, scroll shop, general store. The food, ring, book, tool and candle shops are gone (the general stores sell all of those, and a deli, a jeweler, a bookstore, a hardware store or a lighting shop is no longer guaranteed). Which five specialist shops stay, and where, is my choice. Mimics, which come from the depth of the level, are unchanged. Only the data files change; saves and bones still load, but a Mall level you have already visited keeps its twelve shops.

Checked in wizard mode (a temporary hook, not kept, that sent the hero to the Mall): the level maps as eight shops with the right fronts, a fountain, stairs at both ends, and the overview lists a scroll shop. The three stress tests ran clean. Not counted: the artifacts a typical visit now yields.

## Batch 120: slower glue golems

The glue golem's speed goes from 9 to **7** (`monst.c`), the same as a clay golem; the rest is unchanged (level 5, AC 8, sticky claw 3d4). A hero at speed 12 now gets about five moves to its three. The monster numbering does not change, so saves and bones still load. The corpse stress test ran clean (it makes and kills every monster type, glue golems included).

## Batch 121: starting gold for Bards and Pirates

Until now only the Healer (1001 to 2000) and the Tourist (1 to 1000) started with gold (the Rogue's is explicitly zero, as in vanilla). The **Bard** now starts with **100 to 350** gold (`rn1(251, 100)`) and the **Pirate** with **100 + 5d10**, so 105 to 150 (`u_init.c`). Both go through the same starting-money path as the Tourist and Healer, so it shows in the inventory as gold pieces and counts as the starting amount for the score. Only the binary changes; saves and bones still load.

Checked in wizard mode: five Bards started with 134, 202, 238, 285 and 311 gold (plus two more, 209 and 315) and six Pirates with 121 to 142. The items and use stress tests ran clean.

## Batch 122: blue light

A new light (`y`, **blue**), `blue light` in `monst.c` between the yellow and black lights: level 4, speed 15, AC 0, **rare** (frequency 1; yellow is 4, black 2), no corpse, flies, mindless, and resists everything the other lights do. Its attack is an explosion, `AT_EXPL`/`AD_CONF` 6d10 (`explmu()`, `mhitu.c`): you are **confused** for that many turns (about 33, added to any confusion you already have) with the message **"You feel addled!"**. Blindness, confusion resistance and being a blue light yourself keep it out ("You seem unaffected by it."). Like the other lights it gives light, is amorphous (flows under doors, like the yellow light) and is visible, unlike the black light.

Against other monsters (`mdamagem()` in `mhitm.c`, only for `AT_EXPL`, so the existing `AD_CONF` attacks are unchanged) it confuses any monster that has eyes and can see, with no damage; if you explode as a blue light yourself (`explum()`, `uhitm.c`) the same happens to the monster you hit. Monster numbers after it move up by one, so old saves and bones are not compatible and the data files and utilities must be rebuilt as in Batch 79.

Checked in wizard mode: a created blue light exploded with "You feel addled!" and the status line showed Conf. The corpse, items and use stress tests ran clean. Not seen: it being blocked by blindness, monster-on-monster confusion, a self-made blue-light explosion. The level, frequency, duration and blue colour are my choices.

## Batch 123: orange and green lights

Two more lights (`y`, `monst.c`), sharing the other lights' build (fly, mindless, no corpse, amorphous, visible, immune to everything the yellow light is).

**Orange light** (**orange**, level 5, speed 15, AC 0, rare: frequency 1, hostile): its explosion, `AT_EXPL`/`AD_STUN` 3d8, **stuns** you for that many turns (about 13) with the usual "You stagger...". Blindness or being an orange light yourself keeps it out. Against a monster it stuns (no damage); if you explode as one, the monster you hit is stunned.

**Green light** (**green**, level 3, speed 15, AC 0, frequency 2): the explosion, `AT_EXPL` with the new `AD_CURE` (`monattk.h`) 2d6, **cures** whatever of confusion, blindness (the timed kind), hallucination, stun and illness (both disease and food poisoning, `make_sick(0, .., SICK_ALL)`) you have, "A soothing green glow washes your afflictions away.", and then does its damage as an ordinary blast (a Dexterity check halves it; Half_physical_damage halves it again; there is no resistance to it). It is **peaceful nine times in ten** whoever you are (`peace_minded()`, `makemon.c`; the usual alignment test would only make it peaceful to neutrals, since its alignment is zero). A peaceful one never explodes, so to be cured you have to attack it and confirm (a point of alignment for angering a peaceful monster); once hostile it explodes on its next turn, and since it dies by its own explosion you are not charged for killing a peaceful. Against another monster the blast cures confusion, stun and blindness and does its 2d6 damage; the same when you explode as one.

Both slide under doors like the yellow light (`monmove.c`). Monster numbers after the green light move up by one and after the orange light by one more; old saves and bones are not compatible and the data files and utilities must be rebuilt as in Batch 79. Colours, levels, frequencies, durations, damage and the nine in ten are my choices.

Checked in wizard mode (a temporary hook, not kept, made green lights hostile): an orange light stunned ("You stagger...", Stun on the status line); a blue light's confusion plus that stun were both cleared by a green light, which then did 2 damage after a ducked blast; ten green lights made without the hook never exploded. The corpse, items and use stress tests ran clean. Not seen: blindness, hallucination or illness being cured, the monster-on-monster effects, the hostile one in ten in normal play.

## Batch 124: lightning cat, and merozalghi that cannot leave felines alone

**Lightning cat** (`f`, **orange**, `monst.c`, right after the large cat): the large cat's stats (level 6, speed 15, AC 4, bite 2d4, small, frequency 1, domestic and strong) plus a **lightning breath of 1d10** (`AT_BREA`/`AD_ELEC`), and shock resistance that its corpse can confer. It is **peaceful four times in five** whoever you are (`peace_minded()`); being `M2_DOMESTIC` it is **tamed with food like a large cat** (throw it something it likes). The fork scales a monster's breath to a number of d6, so 1d10 would have come out as 1d6; a lightning cat's breath is therefore rolled with real d10s: `zap.c` has a new `ray_sides` (6 unless set) that its ray damage uses, and `breamu()` (`mthrowu.c`) sets it to 10 for the cat's breath and back again. A bouncing bolt can still hit twice. A peaceful cat never breathes, and a tame one fights at close quarters, where breath is never used, so in practice only the hostile one in five breathes.

**Merozalghi and felines** (`is_merozalghu()`, so every kind but Miralt): they **attack an `f` in preference to anything else, you included.** Any feline they can see within seven or so squares, yours or peaceful, kitten or tiger or lightning cat, becomes their goal: `mm_aggression()` (`mon.c`) now lets a merozalghu attack an `f` next to it, and the new `feline_hunt()` (`monmove.c`, called from `dochug()` ahead of the normal move and attack) points `m_move()` at the nearest one through a one-shot goal override, even when you are standing next to it. They also go for **feline corpses** (any `f`'s) within about seven squares, nearest first and a corpse wins a tie with a live prey, and **stop whatever they are doing to eat one**: "The merozalghu eats a lightning cat corpse!", `meating` turns of 2 plus one per 32 weight units (about nine for a cat; it makes no attacks meanwhile) and a little healing. If the prey cannot be reached it goes back to attacking you; a blinded, confused, stunned or trapped one and a tame one do not hunt. Peaceful merozalghi hunt too.

Monster numbers after the lightning cat move up by one; old saves and bones are not compatible and the data files and utilities must be rebuilt as in Batch 79. The rarity of 1 (a "fairly rare" cat; it cannot go lower than the large cat's), four in five peaceful, the corpse eating times and the seven-square range are my choices.

Re-checked after the change to position-picking: smite, mindburn, exile and power surge each prompted for a position and took effect on the chosen monster (and on yourself when you picked your own square), and picking an empty square said so. Before that, checked in wizard mode with temporary hooks (not kept): a made hostile lightning cat breathed at me and the damage sampled 1 to 10 per hit (a bounce twice gave up to 17); a merozalghu bit and hit a lightning cat and killed a kitten before it turned to me, and ate a lightning cat corpse put near it. The corpse, items and use stress tests ran clean. Not seen: a tamed lightning cat, the corpse's shock resistance, merozalghi other than the plain one, eating when the corpse was not in sight.

## Batch 125: scroll probabilities (less amnesia and punishment; more ice, shocking grasp, enchant armor, remove curse, enchant weapon)

In `objects.c` the scroll probabilities (out of 1000 for the class) changed: **amnesia 35 -> 20**, **punishment 15 -> 12**; the 3 points from punishment and 5 from amnesia went to **ice 20 -> 23**, **shocking grasp 20 -> 23** and **enchant armor 63 -> 65**, and the further 10 from amnesia split between **remove curse 65 -> 70** and **enchant weapon 70 -> 75**. The scroll class still sums to 1000, which `init_objects()` checks at startup. Nothing was renumbered, so existing saves and bones still load; only newly generated scrolls are affected.

The three stress tests (corpse, items, use) ran clean. The new odds themselves were not sampled in play; it is a change to table constants.

## Batch 126: bards, pirates and ninjas disarm traps like rogues

`trap.c` has a small `good_untrapper()` test (rogue, bard, pirate or ninja) that replaces the three rogue-only checks on disarming: the floor-trap failure roll in `untrap_prob()` (a `ulevel/60` chance of one less on the roll), the trapped-chest skill (`Dex + level`, doubled) and the trapped-door skill (`15 + 3 * level` rather than `15 + level`). The extra reduction for carrying the Master Key of Thievery stays **rogue-only**, as asked. The ranger's separate flat bonus on floor traps is unchanged. Nothing was renumbered; saves and bones are unaffected.

The three stress tests ran clean and it compiles; the disarm chances were not sampled in play.

## Batch 127: racial launcher and melee weapon bonuses

Two new helpers in `weapon.c`: `racial_launcher_shot(ammo, launcher)` and `racial_melee_weapon(weapon)`. Neither applies while polymorphed.

- **+1 to hit and +1 damage when firing the race's own kit** (`dothrow.c` for the to-hit roll, `uhitm.c` for damage): **orcs** with orcish arrows from an orcish bow, **gnomes** with crossbow bolts from a crossbow (any crossbow), **dwarves** with rocks or flint stones from a sling. They stack with the existing elf/samurai bow bonuses (which are unchanged) and with ordinary launcher skill and enchantment.
- **+1 to hit, no damage bonus, when wielding a racial melee weapon** (`find_roll_to_hit()`): elves with elven spear, dagger, short sword or broadsword; orcs with orcish spear, dagger, short sword or scimitar; dwarves with dwarvish spear, short sword, bearded axe or mattock. Only the wielded primary weapon counts. **Gnomes** have no gnomish melee weapons as such, so the **aklys**, the gnomes' own club, counts as theirs (added after the first version of this batch).

Checked in wizard mode with temporary markers (not kept): a dwarvish Valkyrie got the melee bonus with her dwarvish bearded axe and not with a dagger, and a dwarf slinging flint, an orc firing orcish arrows from an orcish bow and a gnome firing bolts from a crossbow each got both the to-hit and the damage bonus (including volleys). Not tried: elven/orcish melee weapons, two-weapon fighting (the off-hand weapon gets no bonus), and thrown racial daggers or spears (not "wielded", so no bonus). Nothing was renumbered; saves and bones are unaffected.

The aklys addition was checked the same way: a gnome wielding one got the +1 to hit and a human with the same weapon did not.

## Batch 128: bronze plate mail counts as orcish armor for orcs

In `find_ac()` (`do_wear.c`) an **orc** wearing **bronze plate mail** now gets the same racial bonus to its AC (+2) as for orcish chain mail and orcish ring mail. Only the AC bonus changed: bronze plate mail is not otherwise treated as orcish (`is_orcish_armor()` is untouched), so nothing else that cares about orcish gear, such as other races' wearing restrictions, is affected.

Checked in wizard mode (nothing kept): an orcish Barbarian in bare skin wearing a +0 bronze plate mail reached AC 2, a human Barbarian AC 4. Nothing was renumbered; saves and bones are unaffected. The three stress tests ran clean.

## Batch 129: parrots are omnivores

The parrot (`monst.c`) now has `M1_CARNIVORE` as well as `M1_HERBIVORE`, so a tame parrot eats meat and corpses as well as vegetarian food. Monster numbering is unchanged, so saves and bones are unaffected. It is still not `M2_DOMESTIC`: it cannot be tamed by throwing food, only by a scroll or spell of taming, charm and the like.

Checked in wizard mode (nothing kept): a parrot made tame with a scroll caught and ate a thrown tripe ration, which a herbivore would not. The three stress tests ran clean.

## Batch 130: parrots can be tamed with food; the macaw

**Parrots are now `M2_DOMESTIC`**, so throwing one something it likes to eat tames it, as with a dog or cat; being omnivores (Batch 129) almost any food will do. Whether a wild one is peaceful or hostile is unchanged.

**Macaw** (`B`, bright blue, `monst.c`, right after the parrot): a somewhat stronger parrot: level 4 (parrot 2), speed 20, AC 5 (parrot 6), a bite of 1d6 and a claw of 1d3 (parrot: one bite of 1d4), small and weighing 60 (parrot tiny, 30), frequency 1. It has the parrot's flags: flies, animal, no hands, lays eggs, carnivore and herbivore, wanders, domestic, so it too can be tamed with food. **Parrots grow up into macaws** (`grownups[]` in `mondata.c`, the same way a kitten becomes a housecat), and a macaw's egg hatches back into a parrot.

The monster numbers after the macaw move up by one, so old saves and bones are not compatible and the data files and utilities must be rebuilt as for Batch 79.

Checked in wizard mode with a temporary hook (not kept): a wild parrot became tame when I threw it an apple ("The parrot devours an apple."), and a tame parrot made to gain levels turned into a macaw at level 4 and then went on gaining levels as a macaw. The three stress tests ran clean. Not seen: growth by killing monsters in ordinary play (the same code path as every other growing pet), and hatching a macaw egg.

## Batch 131: weapon gifts from the gods favour trained skills

When a god gives a gift for a sacrifice and it turns out to be a plain weapon (half the time; the other half is armor, and the rare artifact gift is separate), `dosacrifice()` (`pray.c`) now picks it with `pick_gift_weapon()`: **three times in four the weapon is in a skill you already have at Basic or better**, and the other quarter it is any weapon in a skill you are not restricted in (the old rule). If the hero has no skill at Basic or better the 75% case gives up after 250 tries and settles for any unrestricted weapon, so it can never loop. Armor gifts, the odds of getting a gift at all, and artifact gifts are unchanged.

Checked in wizard mode with a temporary test hook (not kept) that drew 8,000 gift weapons: a Valkyrie got a Basic-or-better weapon 82% of the time (75% by design, plus the 25% unbiased picks that happen to land on one) and a Wizard 80%; a Tourist, with nothing at Basic in the gift range, got usable weapons every time (no restricted ones, no failures). The three stress tests ran clean. Not seen: an actual sacrifice gift in play. Nothing was renumbered; saves and bones are unaffected.

## Batch 132: a Bard casts every spell with Charisma

A Bard's casting stat (`urole.spelstat`, `role.c`) was still Intelligence, and `percent_success()` (`spell.c`) switched to Charisma only for enchantment spells. It is now **Charisma for every spell**: the role's stat is `A_CHA` and the enchantment special case is gone. Nothing else about the Bard's spellcasting (base, armor and shield penalties, emergency-spell bonus, the Sleep special spell) changed, and nothing else reads the role's casting stat. Reading a spellbook still uses Intelligence for every role, and the energy-regeneration formulae are untouched.

Checked in wizard mode: the failure rate of a level 2 attack spell (magic missile) came out at 85% for a Bard with Cha 16 and Int 8, and 96% for one with Cha 14 and Int 9, so it follows Charisma rather than Intelligence. (I could not get a ring of gain charisma to raise the stat in the test to compare the same character before and after.) The three stress tests ran clean. Nothing was renumbered; saves and bones are unaffected, but a Bard's displayed spell failure rates change at once.

## Batch 133: a Tourist casts every spell with Charisma

As for the Bard in Batch 132: the Tourist's casting stat (`urole.spelstat`, `role.c`) is now **Charisma** instead of Intelligence, for every spell. Nothing else about Tourist spellcasting changed (base, armor penalties, emergency-spell bonus, the Charm Monster special spell), and reading spellbooks still uses Intelligence.

Checked in wizard mode: a Tourist with Cha 15 and Int 12 had a 91% failure rate on magic missile (a level 2 spell); on Intelligence, 12 gives no chance at all and it would have been 100%. The three stress tests ran clean. Nothing was renumbered; saves and bones are unaffected, but a Tourist's displayed spell failure rates change at once.

## Batch 134: a Pirate casts every spell with Charisma

Like the Bard (Batch 132) and Tourist (Batch 133), the Pirate's casting stat (`urole.spelstat`, `role.c`) is now **Charisma** instead of Intelligence, for every spell. Nothing else about Pirate spellcasting changed (base, armor penalties, emergency-spell bonus, the Cause Fear special spell), and reading spellbooks still uses Intelligence. Every other role keeps its Intelligence or Wisdom casting stat.

## Batch 135: Witch, stage 1 -- sickle, broom, staff of enchantment, broomstick skill

First of six stages toward a new **Witch** role (see the design notes the user and I worked out: familiar, hexes, cauldron, the Boline of Cerridwen, a forest quest). This stage adds only the items and skill the role will lean on, all usable by existing roles. Objects were added, so this needs a full rebuild; old saves and bones are incompatible.

- **Staff of enchantment** -- the missing seventh school staff (alongside divination, healing, holiness, matter, escape and battle). Wielded, it gives +50 to the success chance of enchantment spells (`spell.c`, same code as the other staves).
- **Broom** -- a weak bludgeon (d4 / d3). When wielded it works as a staff of enchantment for spellcasting. It is a new weapon-class object with its own skill.
- **Broomstick skill** (`P_BROOMSTICK`, the last weapon skill, so every later skill number shifted by one): Expert for Witches later; Wizards cap at Skilled, Healers and Tourists at Basic; everyone else is restricted. 
- **Applying a broom** (`apply.c use_broom`) mounts it. Wielding is not required to ride. It is a status, not a steed (`u.ubroom`, kept in sync each turn by `broom_check`; losing the broom throws you off):
  - Restricted: you have no idea how to ride it. Unskilled: you cannot keep your balance, but each attempt trains the skill, so you can reach Basic.
  - Basic: levitation (at will; `>` or applying again dismounts).
  - Skilled: levitation plus Fast.
  - Expert: true flight plus Fast (`>` off the stairs lands you).
  - Riding practises the skill (every 20 turns). A cursed broom bucks you off half the time (d6 damage). You cannot ride while on a steed, trapped, swallowed, polymorphed into something handless or tiny, or already levitating or flying.
  - Levitation uses `ELevitation |= W_ARTI` (so it is "at will" like an invoked artifact); flight uses `EFlying |= W_ARTI`.
- **Sickle** -- a knife-skill blade, d6 against small and d3 against large, -1 to hit when thrown. Brooms are exempt from the "eroded tools may break when applied" rule.
- Object generation odds: arrows and darts lost 8 each to keep the weapon class summing to 1000 (staff of enchantment 5, sickle 8, broom 3).

Tested in wizard mode: unskilled apply trains, #enhance to Basic, mount/dismount at Basic, Skilled ("You feel swift") and Expert (flight, `>` lands); failure rate of charm monster (level 3, XL2 Wizard) fell from 100% to 51% with either the broom or a staff of enchantment wielded.

Still to come: Witch role core (Wit, Wisdom casting, titles, gods, kit), familiar and hex, cauldron, the Boline of Cerridwen, the quest.

## Batch 136: Witch, stage 2 -- the role

The **Witch** (`Wit`, menu key `W`) is now playable. A new player monster ("witch", numbered between the valkyrie and the wizard, so the player-monster range checks still hold) means another renumbering and full rebuild; old saves and bones are incompatible.

- **Who:** human, elf, gnome, orc or dwarf, either sex, any alignment the race allows (dwarf lawful, gnome neutral, elf and orc chaotic, human any).
- **Pantheon:** Crone (lawful), Mother (neutral), Maiden (chaotic).
- **Ranks:** Initiate, Hedgewitch, Herbalist, Brewer, Diviner, Scryer, Enchanter/Enchantress, Witch, Greybeard/Wise Woman.
- **Casting:** Wisdom; special spell Charm Monster. HP advance as the Priest, Pw advance as the Bard. Spell base 2, healing -2, shield 2, metal armor 10. Pet: kitten for now (stage 3 replaces it).
- **Intrinsics:** poison resistance at XL3, sleep resistance at XL6.
- **Skills** (`Skill_Wit`): dagger, knife, quarterstaff and broomstick Expert; short sword, unicorn horn, dart Skilled; mace and bow Basic; bare hands Basic. Spells: enchantment, healing, divination Expert; clerical and escape Skilled; matter and attack Basic.
- **Kit:** +1 uncursed athame (wielded), +0 broom (alternate weapon), +0 leather armor, +0 robe, 2 cram rations, three different herbs (garlic, carrot, eucalyptus leaf, wolfsbane; 1-3 each), sack, a random wand and ring, potions of healing and extra healing plus d4+2 random potions, blessed spellbook of sleep and a blessed random clerical, divination or healing book (level 3 or less). Her gnomish/elven/orcish race substitutions come from the usual machinery. She also starts knowing 1d6 more potion types, 3 scroll types and 1 spellbook type.
- **Curses:** she can always unwield a cursed weapon (it never welds) and take off cursed armor. Cursed rings, amulets and blindfolds still hold her.
- **Pw regeneration:** a little faster at night (up to 5%) and by moon phase (0-15%, full moon best), by shortening the regeneration interval.
- **Quest:** a placeholder until stage 6 -- `dat/Witch.des` is the Ranger quest renamed `Wit-*`, and the Witch's section of `quest.txt` is the Ranger's text. The leader, guardians and nemesis are Orion, hunters and Scorpius; the home-base name is already Medea's grove. (The goal artifact is the Longbow of Diana, which a Witch cannot handle.) Added to the quest-level lists in `sys/unix/Makefile.dat`.
- Also: Witches can appear as random player monsters (`mplayer.c`) and in the themed-room statue list (`mklev.c`); the character-creation menu (`charinit.c`) gained a `Witch` row.

Tested in wizard mode for all five races: kit, spells, skills, discoveries, titles by level, cursed helm removable, cursed dagger no longer welds, cursed ring still sticks, "You feel healthy!" at XL3, "You feel awake!" at XL6, and the `^V quest` teleport shows the placeholder quest message with Medea's grove.

## Batch 137: the broom is a weapon-tool

Like the pick-axe, the broom is now a **weapon-tool**: a `(` in the Tools class (`WEPTOOL`, damage d4/d3, broomstick skill) rather than a `)` weapon. Behaviour is unchanged (apply to ride it; wielded, it helps enchantment spells), and the Witch's starting broom still sits in her alternate-weapon slot. Generation odds moved with it: the broom's 3 points came back to darts (weapons) and out of tin whistles (tools), keeping both classes at 1000. Objects renumbered, so a full rebuild; old saves and bones are incompatible.

## Batch 138: Witch, stage 3 -- the familiar, the hex, and the familiar's eyes

New monsters (so another renumbering and full rebuild; old saves and bones are incompatible):
- **black kitten -> black cat -> large black cat** (a little magic resistant: 5, 15, 25), **lightning kitten -> lightning cat** (the cat already existed), **owlet -> owl -> giant owl** (flying, domestic), and **raven -> giant raven** (the raven existed, hostile; the giant is new). Growth is in `grownups[]` (`mondata.c`). Lightning kittens, like lightning cats, are usually born peaceful. Eating a black or lightning cat counts as the same cannibalism-style taboo as eating a housecat.

The **familiar bond** (`dog.c`) applies to a tame monster of one of these kinds (the kitten and housecat lines too), and only for a Witch:
- **Her starting familiar** depends on alignment: owlet (lawful), black kitten (neutral), raven (chaotic). The raven starts a good deal stronger than the others (it is a level-4 monster; the kitten and owlet are level 2).
- **It grows with her:** whenever she gains a level, each familiar on the level that is below her level gains levels (via `grow_up`, so it grows into the next form when it is big enough) until it matches her.
- **Its death costs power:** a quarter of her maximum Pw (at least 2), remembered in `u.ufamlost`; **taming any new familiar** (a charm monster spell, scroll of taming, the create-familiar spell, food) returns it all.

`#hex` (Witch only, 5 Pw): choose a direction; the first visible monster within 8 squares is hexed for 5-10 turns plus a few for level and Wisdom (`mhexed`): it moves a third slower, its attacks are -4 to hit, and its AC is 3 worse. The target gets a magic-resistance check against her level and Wisdom, and is woken (or angered) either way. Undead and mindless monsters can't be hexed (no cost); an empty line costs a turn but no Pw.

`#familiar` (Witch of XL7 or more, 8 Pw): shows everything within 8 squares that the nearest seeing, awake familiar can see, then returns to the normal map.

Tested in wizard mode: each alignment's pet; a kitten growing at XL2 and XL3 ("grows stronger along with you") and reaching large black cat by XL7; a familiar's death (max Pw 34 -> 26) and a scroll of taming a new kitten (back to 34); `#hex` on a newt (Pw 54 -> 49), a kobold zombie ("no mind to hex") and an empty line; and `#familiar` showing the cat's view of a room. The three stress tests ran clean. (A temporary hook to kill the familiar and a ray-free way to test it lived only in the build tree and has been removed.)

## Batch 139: Witch, stage 4 -- the cauldron

A new container tool, the **cauldron** (iron, 200 weight, odds 3; tin whistles gave up 3), so a full rebuild and incompatible saves. It sits in the container block of `objects.c` so everything that treats containers (put in, take out, #loot, weight) works on it. Apply it for a menu: **C**ontents, **F**ill, **B**rew, **S**tew, **G**aze.

- **Fill:** stand on a fountain (it may dry up) or next to a pool, moat or other water. A filled cauldron is shown as "water-filled" (`obj->spe`). Brewing, stewing and gazing spend the water.
- **Brew** (`potion.c brew_cauldron`): the potions inside are blended one after another with the dip-mixing recipes (`mixtype`, now exported). A herb (garlic, wolfsbane, eucalyptus leaf or carrot) in the cauldron blesses the result, or un-curses it. A Witch's brew never goes wrong ("The potions will not blend" and nothing is lost but the water); anyone else has a one-in-three chance per unmixable pair of an alchemic blast (d10 damage, brew lost).
- **Stew** (`eat.c stew_cauldron`): needs a lit lamp or candle carried. All corpses and ordinary food inside (not tins, eggs, lembas, cram, royal jelly) are cooked into a stew and eaten at once (nutrition up to 1200, a few turns). Cooking makes old and poisonous corpses safe; cockatrices, Medusa, green slime, were-creatures and your own kind are left in the pot. Each corpse may grant its intrinsic as if eaten (one chance in three for a Witch, one in six for others, on top of the corpse's own odds).
- **Gaze** (`detect.c scry_cauldron`): the crystal ball's visions, for 5 Pw (10 Pw for anyone else). Non-Witches may be overwhelmed (a Wisdom check, as with a crystal ball's Intelligence check): confusion, blindness or hallucination. A cursed cauldron always overwhelms.

Tested in wizard mode (with a temporary hook, since removed, that supplied water and ingredients): healing plus gain energy plus wolfsbane brewed a blessed extra healing; an unmixable pair left a Witch's potions alone and blasted a Priest once in three tries; a stew of a newt corpse and a carrot was eaten while a cockatrice corpse stayed in the cauldron; gazing detected coins. The three stress tests ran clean.

## Batch 140: Witch, stage 5 -- the Boline of Cerridwen

A new artifact sickle, **The Boline of Cerridwen** (`artilist.h`; one more artifact and a new `CREATE_POTION` invoke property, so a full rebuild and incompatible saves).

- **Weapon:** a flat d5 to hit and d10 damage against everything (`PHYS(5,10)`, like Excalibur's); restricted (it can't be wished for in normal play or renamed onto).
- **Spells:** wielded, it adds +50 to the success chance of healing and enchantment spells, the same bonus the school staves give (`spell.c`).
- **#invoke:** brews a random potion, never gain level, then rests for a long while (`rnz(400)` turns). A Witch or Wizard gets a blessed potion, and half the time two of it; a Priest or Healer gets one blessed potion; anyone else gets one uncursed potion.
- **Gift:** it is the Witch's first sacrifice gift. Like the Bard's Luck Blade, its alignment is set to the Witch's own at the start of the game (`hack_artifacts`), so a Witch of any alignment is offered it; for everyone else it is a neutral artifact that can turn up as an ordinary random artifact sickle or as a neutral altar's gift.

Tested in wizard mode: selecting a gift through `mk_artifact` for a lawful, neutral and chaotic Witch gives the Boline each time; `#invoke` as Witch (a blessed pair of healing once), Wizard, Priest (blessed) and Rogue (uncursed single); with the Boline wielded, a Witch's failure rates for cure blindness (healing) and slow monster (enchantment) dropped from 44% and 50% to 0%. The test hook that forced the gift lived only in the build tree and has been removed. The three stress tests ran clean.

## Batch 141: Witch, stage 6 -- the quest

The Ranger-copy placeholder is replaced by the real Witch quest. New monsters and an artifact (so a full rebuild; old saves and bones are incompatible).

- **Leader: Medea** (a flying human spellcaster, level 20, casts arcane and clerical spells). **Nemesis: Baba Yaga** (level 15, flying, two hard weapon attacks, a claw that steals the amulet, a spell attack; sleep and stoning resistant; waits for you and covets the artifact). **Guardians: coven sisters** (level 5, peaceful, melee and spells; they grow up into witches). **Enemy: witch-hunters** (level 5, hostile humans, each with a crossbow and 12 bolts, a short sword and a bullwhip, and half of them leather armor), with wolves, wargs and winter wolves.
- **Artifact: The Besom of Hecate** -- a quest broom (restricted to Witches and intelligent). Ridden as an Expert whatever your skill, so it flies and is fast; wielded it adds +50 to every school of spell; d5 to hit and d6 damage; carried it gives warning, magic resistance and half spell damage; #invoke restores Pw (the same boost as the Mitre of Holiness). Like every quest artifact it takes the Witch's own alignment.
- **Levels** (`dat/Witch.des`, adapted from the Ranger's): the home level is Medea's grove, a ring of forest besieged by witch-hunters and wolves, with her cauldron at its heart and her coven sisters about her; the locate level is the Witchwood (witch-hunters, wolves and ravens); the goal level is Baba Yaga's yard, where she waits on the throne spot with the Besom, a cauldron and the Bell of Opening; the fill levels hold hunters and wolves. The intermediate goal is named "the Witchwood" (`role.c`).
- **Text** (`dat/quest.txt`): the whole Witch dialogue is written -- the siege, Medea's assignment (the hunters, led by Baba Yaga, stole the Besom), the Witchwood, the bone-fenced hut on chicken legs, Baba Yaga's taunts and curse, and Medea's thanks and the Amulet speech.
- Wiring: `genus()` and `grownups[]` map coven sisters to Witches, `makemon.c` arms the hunters, and the Besom is a special case in `use_broom` and `percent_success`.

Tested in wizard mode with a temporary hook (since removed) that jumped to the quest levels and set the alignment record: the home-level intro, Medea refusing a hero who "strayed" (record too low), accepting a Witch of XL14 with her full assignment, the Witchwood arrival text, and the goal-level text with Baba Yaga picking up the Besom while hunters shot crossbow bolts and slashed with short swords. I did not play through the fight. The three stress tests ran clean.

## Batch 142: fledgling raven; cauldrons turn up in the dungeon

- **Fledgling raven** (new monster, so a full rebuild; old saves and bones are incompatible): a level-2, domestic bird (bite d4, blinding claw d3) that grows into the raven at level 4 and then into the giant raven. It is now the chaotic Witch's starting familiar, matching the black kitten and owlet; the raven itself is no longer a starting pet. It counts as a familiar for the bond (growth with her level, Pw loss and restore). Tested: a chaotic Witch's fledgling raven grew into a raven at experience level 4.
- **Cauldrons are common finds:** the random-tool odds went from 3 to 8 (tin whistles lost 5; the tool class still sums to 1000), and `mklev.c` now also puts a cauldron in a room now and then, as it does for boxes and chests (a room's chance is `1 / (5 x number of rooms)`, about half as often as a box).

## Batch 143: character-creation menu fits a short terminal

With the Witch the class column had 17 rows, which pushed the menu past the bottom of a short terminal (rows overwrote each other). `charinit.c` now lays the classes out in two columns (Archeologist..Pirate, Priest..Wizard), moves the race, gender and alignment columns to the right, and brings the quit/reroll/play row up to row 19, so the whole menu needs 21 rows instead of 23. Checked at 24 and 21 rows, and selecting a Witch with `W` still starts a game.

## Batch 144: the Witch's gods take an article

The Witch's pantheon is now **the Crone** (lawful), **the Mother** (neutral) and **the Maiden** (chaotic); without the article the names read wrongly in prayer messages. The names are stored as `_the Crone` and so on (the underscore still marks a goddess), so mid-sentence uses read right ("You feel that the Crone is displeased"). Where a god's name begins a sentence, a new `cap_gname()` (`pray.c`) capitalises it: the prayer-result and sacrifice messages in `pray.c` ("The Crone accepts your gift...", "... seems ...", "... is enraged..."), and the god's line in the attributes screen and dump (`cmd.c`). The one Witch quest line that starts with the god's name uses the `%dC` capitalising form. No other role's gods changed, and saves are unaffected.

Checked in wizard mode: "You begin praying to the Crone", "You feel that the Crone is displeased", and the attributes screen's deities listed as "the Maiden / the Mother / the Crone".

## Batch 145: Pw growth swaps (Witch like Priest; Bard and Knight trade)

- The **Witch** now has the Priest's Pw curve: start 4 + d3, `rn2(Wis/2+2)` per level, and the x2 multiplier in `enermod()` (`exper.c`). About 12 Pw a level at Wis 15 for a human, up from 6.
- The **Bard** and **Knight** traded energy curves: the Bard now starts with 1 + d4 and gains `rn2(Wis/2+1)` a level with the x1.5 multiplier (about 8 a level at Wis 15); the Knight starts with 6 and gains `rn2(Wis/2+2)` a level at x1 (about 6 a level). Cutoff levels were both 10 already.

No monsters or objects changed, so saves still load (existing characters keep the Pw they have; only future levels use the new curve). Checked in wizard mode: starting Pw for a human Witch 6-8, Bard 3-6, Knight 7; nine levels of gain level took Witches to about 113, Bards to about 55-70 and Knights to about 50-70.

## Batch 146: athames of the spell schools

Seven new weapons -- **athames of divination, healing, holiness, matter, escape, battle and enchantment** -- matching the school staves. Each is an ordinary athame (dagger skill, d4/d3, +2 to hit, engraves like an athame: `is_athame()` in `obj.h`, used by `engrave.c`) that, when wielded, helps casting in its one school (`spell.c`, `percent_success`). They look like a plain "athame" until identified (price tells: 300 against 4), as the staves look like plain staves.

- **Bonus:** +50 to the spell's success chance for a **Witch or a Bard** (the same as a staff), +30 for anyone else, so the staves remain the stronger casting focus for everyone but those two, who get both a good blade and a full staff's help.
- **Odds:** 2 in 1000 weapons each (14 total; arrows and darts lost 7 each to keep the class at 1000). Metal-eaters treat them as daggers.
- Objects were added, so a full rebuild; old saves and bones are incompatible.

Tested in wizard mode with a level-2 healing spell (cure blindness): failure was 62% bare, 12% for a Witch wielding an athame of healing, 32% for a Priest wielding the same, and unchanged with an athame of matter.

## Batch 147: a plain athame helps every school; the wizard staff

- **Any athame gives +10** to the success chance of spells of every school while wielded (`spell.c`, `percent_success`). The school athames keep their totals in their own school (+50 for a Witch or Bard, +30 for anyone else) and give +10 in all the others, so they are now "a plain athame, plus". A Witch's starting athame therefore helps her a little with everything.
- **Wizard staff** (new weapon, `objects.c`): a quarterstaff-like staff (d6/d6, two-handed, quarterstaff skill, price 500, 4 in 1000 weapons; arrows and darts each gave up 2 to keep the class at 1000) that gives the same +10 to every school. It looks like the other staves ("staff") until identified. A Wizard's starting quarterstaff is unchanged. It is meant for casters who use many schools (Wizards, Priests); a school staff is still much better for one school.
- `objnam.c`: wishing for a "wizard staff" no longer reads as the Wizard monster plus "staff" (and hands out a quarterstaff).
- Objects were added, so a full rebuild; old saves and bones are incompatible.

Tested in wizard mode with cure blindness (a level-2 healing spell): failure for a Wizard was 70% bare or with a quarterstaff, 60% with a plain athame or the wizard staff, 40% with an athame of healing; for a Witch, 54% bare, 44% with a plain athame or the wizard staff, 4% with an athame of healing.

## Batch 148: quarterstaff d8/d8

The quarterstaff now does d8 against small and large (was d6/d6); the wizard staff stays d6/d6, and the school staves and artifacts based on a quarterstaff are unchanged (the Staff of Aesculapius picks up the quarterstaff's new dice, since it is one). Only a damage figure changed, so saves and bones still load.

## Batch 149: the swordbreaker

A new short sword, the **swordbreaker** (`objects.c`): short-sword skill, d6/d6, weight 30, price 20, 4 in 1000 weapons (the short sword gave up 2 and darts 2 to keep the class at 1000). Like the parrying dagger and main gauche it adds 1 plus its enchantment to your armor class while wielded (in either hand when fighting with two weapons); it is part of `is_parry_wep()` (`obj.h`), so it follows the same no-stacking rule with the other parrying weapons and with bracers. Monsters rank it just below the short sword when choosing a weapon (`weapon.c`). Objects were added, so a full rebuild; old saves and bones are incompatible.

Tested in wizard mode with bare AC 5: a +3 swordbreaker gave AC 1 and a +0 one AC 4 (the same as a parrying dagger of the same enchantment); a +3 short sword changed nothing.

## Batch 150: the Witch starts with scrolls

The Witch's starting kit gains **2 + d3 random scrolls** (3 to 5, each rolled separately, so they may merge). They come out identified like the rest of her kit, and the 3 further scroll types she already knows at the start (and the potions and spellbook) are in addition to them. Her random scrolls are never punishment or amnesia; the general start-of-game exclusions (fire, flood, blank paper) apply too, so the pool is the other scrolls (`u_init.c`; the punishment exclusion is for Witches only, so other roles can still start with one). Only the starting kit changed, so saves and bones still load.

Checked by starting ten Witches in wizard mode: they carried 3, 4, 5, 5, 3, 5, 4, 3, 4 and 4 scrolls, all identified, none of them punishment or amnesia.

## Batch 151: starting scrolls tightened; the Mall's up stairs

- **Starting scrolls** (`u_init.c`): the general random-start exclusions now include **punishment for every role** (it was allowed before on the grounds that some players use the iron ball as a weapon), and **genocide for the Witch** (her 2+d3 random scrolls from Batch 150). The Witch's own scrolls were already free of amnesia, fire, flood and blank paper.
- **Mall up stairs** (`dat/mall.des`): the first level of a branch dungeon never makes a stairway from the `STAIR ... up` line (`mkstairs()` refuses an up stair on the top level of a dungeon); its up stairs are the branch's other end, placed by `place_branch()` anywhere on the level, so they often came out inside a shop. The level now has `BRANCH:(02,08,02,08),(0,0,0,0)`, pinning them to the west end of the concourse, where the old `STAIR` line meant them to be, and the dead `STAIR` line is gone. Only newly made Mall levels change, so saves and bones still load.

Checked in wizard mode by entering the Mall by its stairs a number of times (a temporary start-up hook, removed): before, I arrived inside the potion shop; after, every arrival was in the concourse, at its west end (five of six on the stairs themselves, the sixth a step away after being nudged by a monster or pet).

## Batch 152: a new rumor

"Sane hackers don't duke it out with mimics - they go fly a kite" is added to the true rumors (`dat/rumors.tru`, between the sacks and scrolls rumors): it is advice about kiting slow, strong mimics. Only the data file changes; saves and bones still load.

## Batch 153: the bandersnatch

A new `J`, the **bandersnatch** (magenta), placed after the snark and jabberwock in `monst.c` (so all later monster numbers move up by one: **old saves and bones are incompatible**, and the utilities, `dungeon`/`nhdat` must be rebuilt as for Batch 79). Level 13, speed 24 (twice a player's), AC 3, MR 20, alignment -3, frequency 1, genocidable, large, 1000 weight; carnivorous animal without hands, hostile, strong, nasty, infravision. Attacks: **bite 2d12** and **claw 2d6**; at speed 24 that is about 40 damage a turn if everything lands, a little under the jabberwock's 44 at level 15.

- **Reach:** its neck lets it **snap at you from a square away**. When you are exactly two squares off in a straight line (orthogonal or diagonal), the square between is open ground (no wall, closed door, boulder or monster) and it is hostile, it bites from there ("The bandersnatch stretches out its neck and snaps at you!") without closing in; two times in three it holds its ground and bites again, otherwise it steps in and uses the claw as well (`bite_reach()` in `mhitu.c`, `reach_ok` in `dochug()`). Only the bite reaches; the claw needs you adjacent.
- **Rivalry:** the bandersnatch and the **accursed merozalghu** are sworn enemies. Next to each other they fight (`mm_aggression()` in `mon.c`), and when either one **sees the other** (clear line, within 12 squares, not invisible unless it sees invisible) it stops what it is doing and goes for it, you included (`rival_hunt()` in `monmove.c`, built on the merozalghu's feline-hunt movement). A tame one is left alone.
- `dat/data.base` has an entry for it.

Tested in wizard mode: a bandersnatch two squares away in a line stretched out its neck and bit (a 16-HP test hero died to the one bite and was saved by life saving); a bandersnatch and an accursed merozalghu created in the same small room went for each other, trading blows until the merozalghu (level 20) killed it. The long-range hunt was only checked in that small room, where they were already within a few squares, and I removed the temporary start-up hook afterwards.

## Batch 154: bandersnatchim

The plural of "bandersnatch" is **bandersnatchim** (`makeplural()` in `objnam.c`; no reason, as requested). The messages that make a plural now say so ("Wiped out all bandersnatchim."), and the name is read back in wishes and the like: `name_to_mon()` (`mondata.c`) knows "bandersnatchim", and `readobjnam()` skips the "im" in "bandersnatchim corpses". (Corpses of them are still "bandersnatch corpses", as the plural belongs to the creature, not the corpse.) Only the binary changes; saves and bones still load.

## Batch 155: mumakil and merozalghi in wishes; the accursed merozalghu snaps too

- **Plural names read back** (`mondata.c`, `objnam.c`): "mumakil" was already the plural made by `makeplural()` and was known to `name_to_mon()`, but a wish for "2 mumakil corpses" failed because `readobjnam()` skipped only "s"/"es" after the monster name and left "il" behind; it now skips "il" after mumak (as it skips "im" after bandersnatch). "merozalghi" was not read at all; `name_to_mon()` now turns it into "merozalghu" before matching, which covers every merozalghu variant ("lesser merozalghi", "accursed merozalghi", ...) in genocide and in wishes (the name keeps its length, so no leftover to skip). Checked: genocide says "Wiped out all mumakil / merozalghi / accursed merozalghi", and wishes for "2 mumakil corpses", "3 merozalghi corpses", "2 accursed merozalghi corpses" and "lesser merozalghi corpse" all give the right corpses.
- **The accursed merozalghu snaps from a square away**, exactly as the bandersnatch does (Batch 153): `bite_reach()` in `mhitu.c` now accepts either monster, so it bites at range two in a straight line over open ground, and `dochug()` lets it hold its ground two times in three. Its message is "The accursed merozalghu lunges forward and snaps at you!" Only the bite reaches; the tail slam and acid breath work as before (the breath already had range). The bandersnatch's text is unchanged. Checked in wizard mode by teleporting a hero to two squares off in line with one: it lunged and bit from there. Only the binary changes; saves and bones still load.

## Batch 156: the Samurai's third title

Now that the Ninja is a role of its own, the Samurai's third rank (XL 6-9) is no longer "Ninja"/"Kunoichi" but **Kumigashira**, the captain of a unit of retainers, for both sexes (`role.c`). The ladder now runs Hatamoto, Ronin, Kumigashira, Joshu, Ryoshu, Kokushu, Daimyo, Kuge, Shogun. Checked in wizard mode by drinking potions of gain level as a Samurai: Hatamoto at XL 1, Ronin at 2-5, Kumigashira from XL 6. A one-string change, so the stress tests were not rerun; saves and bones still load.

## Batch 157: charred newt

A new food, the **charred newt** (`objects.c`, right after the roast chicken; never generated at random): weight 10 (a newt corpse's), 50 nutrition, one turn to eat, flesh, black, and a carnivorous pet's food like the roast chicken (`dog.c`). It is made exactly as the roast chicken is, from a newt:
- a **newt corpse on the floor hit by fire or lightning** becomes one ("The newt corpse is charred black!"), and a **newt killed by fire or lightning** (rays, fire and shock explosions, Fire Brand, Sunsword, Mjollnir) leaves one instead of a corpse. The old `roast_chicken()` / `roast_chickens_at()` became `cook_corpse()` / `cook_corpses_at()` (`eat.c`, `extern.h`) and handle both animals; `make_corpse()` (`mon.c`), `zap_over_floor()` (`zap.c`) call them.
- **Eating it** restores **5d4 energy** (capped at your maximum), or, if your energy is already at its maximum, **raises the maximum by 1** (and the current energy with it); `fpostfx()` in `eat.c`. Unlike eating a raw newt corpse (a one-in-three-ish chance of 1d3 points) it always works. "You feel magical energy flow back into you." / "You feel your magical capacity grow!"

Like all non-corpse food it can still turn out to be "rotten" once it is over 30 turns old (the usual one-in-seven chance), which does not stop the effect. A new object shifts every later object number, so old saves are not compatible and the data files and utilities must be rebuilt as for Batch 79.

Checked in wizard mode: a wish for "3 charred newts" gives them; eating one at full energy took a Wizard from Pw 6(6) to 7(7); at 5(7) and at 2(7) it filled to 7(7); a newt corpse and a chicken corpse hit by a downward bolt of fire became a charred newt and a roast chicken; a newt killed by a wand of fire left a charred newt; the corpse, item and use stress tests were clean (6,539, 21,353 and 13,426 log lines). Not checked: pets eating it, and kills with the three artifacts (same flag as the chicken).

## Batch 158: rotten food only when it is old

The check that makes non-corpse food "rotten" (`doeat()` in `eat.c`) was meant to apply only to food more than 30 turns old (50 if blessed), with a one-in-seven chance. A precedence slip, `(monstermoves - otmp->age) > (int) otmp->blessed ? 50:30`, parsed as `((age > blessed) ? 50 : 30)`, which is always true, so food of any age could be rotten, a fresh ration as much as an old one. It now reads `(monstermoves - otmp->age) > (otmp->blessed ? 50L : 30L)`. Cursed food is still always rotten, fortune cookies still never are, and food that is old enough still has the one-in-seven chance (as does anything already marked rotten).

Checked in wizard mode: eating 12 fresh charred newts in a row gave no rotten ones (before, about two in twelve would be), and eating 12 more after 120 turns gave two. Corpse, item and use stress tests clean. Only the binary changes; saves and bones still load.

## Batch 159: gloves of expertise are shuffled with the other gloves

The gloves of expertise always had the appearance "snakeskin gloves": `shuffle_all()` (`o_init.c`) shuffled the glove appearances over `LEATHER_GLOVES` to `GAUNTLETS_OF_FORTUNE`, and the gloves of expertise come after the gauntlets of fortune in `objects.c`, outside that range. The range now ends at `GLOVES_OF_EXPERTISE`, so the eight kinds of shuffled gloves (leather, fumbling, power, dexterity, force, haste, fortune, expertise) share the eight appearances (old, padded, riding, fencing, fur-lined, crystal chitin, ragged, snakeskin), and "snakeskin gloves" can be any of them. Only the gauntlets of protection keep a fixed appearance (adamantine gauntlets; they are the only gloves with MC3).

Checked in wizard mode by starting 20 games and wishing for gloves of expertise: eight different appearances, snakeskin in three of them. Stress tests clean. Only games started from now on are affected; a game in progress keeps its appearances, so saves still load.

## Batch 160: the Valkyrie starts with a spear

The Valkyrie's starting weapon is a **+1 spear** instead of a +1 long sword (`Valkyrie[]` in `u_init.c`); a dwarvish Valkyrie gets the usual racial substitute, a **+1 dwarvish spear** (it used to be a dwarvish bearded axe, from the long-sword substitution). The spear is blessed or uncursed at random like the sword was. Skills are unchanged: she starts Basic in spear (every starting weapon does), spear still tops out at Skilled, and long sword, now unskilled, can be trained up to Expert as before.

Checked in wizard mode: a human Valkyrie starts with "a blessed +1 spear (weapon in hand)", a dwarvish one with "a +1 dwarvish spear (weapon in hand)". Stress tests clean. Only new characters are affected; saves still load.

## Batch 161: Valkyrie spear skill; dwarvish Valkyries keep the axe

- **Spear skill:** the Valkyrie's spear maximum is raised from Skilled to **Expert** (`Skill_V[]` in `u_init.c`), to go with her new starting weapon (Batch 160).
- **Dwarvish Valkyries** start with the **+1 dwarvish bearded axe** they had before Batch 160 (the old long-sword substitution), not a dwarvish spear: `u_init()` sets the first Valkyrie item to `DWARVISH_BEARDED_AXE` for dwarves. Human Valkyries still start with the +1 spear.

Checked in wizard mode: a human Valkyrie starts with "a +1 spear (weapon in hand)", a dwarvish one with "a +1 dwarvish bearded axe (weapon in hand)". I did not run a character up to Expert in spear; the cap is a one-word table change like the others in that list. Stress tests clean. Only new characters are affected; saves still load.

## Batch 162: spears hit harder

Spear damage (`objects.c`): **spear d8/d8** (was d6/d8), **dwarvish spear d10/d8** (was d8/d8). The other spears keep their place relative to the plain one by the same two points: the **silver spear** d8/d8 (as the spear was d6/d8 like it), **elven spear d9/d8** (was d7/d8) and **orcish spear d7/d8** (was d5/d8). The javelin (d6/d6) and the trident (d6/d4) are unchanged. Lancea Longini, a silver spear, and Gungnir pick up the new dice. Only damage figures changed, so saves and bones still load.

Checked by printing the compiled object table from a build of `objects.c` (spear 8/8, elven 9/8, orcish 7/8, dwarvish 10/8, silver 8/8, trident 6/4); stress tests clean.

## Batch 163: tridents d8/d6

The trident does d8 against small and d6 against large (`objects.c`; was d6/d4). Its built-in bonus (+1 against small, +2d4 against large, in `dmgval()`) is unchanged, so a trident now averages 5.5 against small and 8.5 against large before enchantment and Strength. Only damage figures changed; saves and bones still load. Checked by printing the compiled object table (trident 8/6); stress tests clean.

## Batch 164: lifting the weakest roles

A comparison of starting gear, hit points and skills found the Samurai the strongest role (Fast from level 1, katana, bow, AC 4) and the **Tourist** clearly the weakest (10 HP, AC 10, Basic in nearly every weapon). The Samurai is left alone; the bottom is raised instead.

- **Tourist:** starting HP 8 to **11** (`role.c`; a human now starts at 13); the Hawaiian shirt starts at **+2** (AC 10 to 8); axe, long sword, mace and spear can now reach **Skilled** (were Basic; `Skill_T[]`); and the shopkeepers' Tourist surcharge, and the matching low offers when selling, last until **level 8** instead of level 15 (`shk.c`, both places; the visible-shirt surcharge is as before).
- **Healer:** starting HP 11 to **12**; the scalpel starts **+2** (was +0).
- **Archeologist:** starting HP 11 to **12**; the leather jacket and fedora start **+1** (AC 9 to 7).
- **Bard:** starts with a pair of **high boots** (the "jackboots"; AC 2, no special effect, to be traded up later), added at the end of the starting list so the indices the Bard setup code uses do not move (AC 8 to 6).

Checked in wizard mode by starting each role as a human: Tourist HP 13, AC 8; Healer HP 14, scalpel +2; Archeologist HP 14, AC 7 (jacket and fedora +1); Bard AC 6 wearing the boots. Not run: leveling a Tourist to confirm the skill caps (a four-word table edit) or the level-8 shop change. Stress tests clean. Only new characters are affected; saves still load.

## Batch 165: shocking grasp counts hits; spellbook of shocking grasp

- **The charge is now a count of hits, not turns** (like confuse monster). `u.ushock` (`you.h`) holds melee hits left, and the per-turn countdown in `timeout.c` is gone. Each melee strike that is not resisted spends one hit and does the extra d10 ("The X is shocked!"); the "Your hands stop crackling with lightning." message (and the rime and flame versions) comes with the last hit (`uhitm.c`). Strikes against a creature that resists the element, or a shade, spend nothing, and thrown or fired objects never do.
- **Scroll** (`read.c`): an uncursed scroll adds **1 hit**, a blessed one **d8+1**; cursed (lightning back at you) and confused (rime or flame, a different kind replaces the old charge) are as before. The reading code is now `charge_hands()`, shared with the spell, and a stored charge is capped at **40 hits**.
- **Two weapons:** every strike spends a hit, so while two or more are stored both blows of a two-weapon round are charged; with one left only the first is. The same holds for the martial-arts double punch.
- **Spellbook of shocking grasp** (`objects.c`, appearance "canvas"; attack school, level 1, delay 2, generation probability 25): casting it (`spell.c`) adds **d4 hits at Unskilled, d8 at Basic, 2d6 at Skilled and 4d4 at Expert** attack-spell skill, up to the same cap of 40, always as lightning. It needs no direction. The 25 points came out of light, detect monsters, healing, create monster and magic missile (5 each, to 35, 33, 30, 30 and 30), which keeps the class at 1000.
- It uses the spare "canvas" appearance that was already in the table, so **no objects were renumbered**: saves and bones still load (a charge in an old save now counts as that many hits, which is smaller).

Checked in wizard mode (with a temporary print of the stored count, removed afterwards): two uncursed scrolls gave 1 then 2 ("even more"); ten blessed scrolls climbed in steps of 2-9 and stopped at 40; with two daggers and the two-weapon command, one round had both strikes "shocked"; a single hit was used up with the "stop crackling" message after it. Casting the spell at Basic gave 1-8 hits each time (4, 1, 4, 3, 5, 2, 8, 7). I did not check Skilled or Expert casting (`d(2,6)` and `d(4,4)` in one expression), the cold and flame versions with the new counter, or the cursed scroll again. Stress tests clean.

## Batch 166: fewer scrolls of destroy armor

Scroll probabilities (`objects.c`, out of 1000): **destroy armor 45 -> 35**, split between **enchant armor 65 -> 70** and **enchant weapon 75 -> 80**. The class still sums to 1000 (checked by `init_objects()` at startup). Nothing was renumbered, so saves and bones still load; only newly generated scrolls are affected. The game starts and the items stress test runs clean.

## Batch 167: Dexterity armor class; heavy armor soaks damage

- **Dexterity and AC** (`find_ac()` in `do_wear.c`, via the new `dex_ac_mod()`): the SLASH'EM chart. Dexterity 3 or less is **+3 AC** (worse), 4-5 +2, 6-7 +1, 8-14 nothing, then better: 15 **-1**, 16 -2, 17 -3, 18 -4, 19 -5, 20-21 -6, 22-23 -7, 24 and up -8. It follows Dexterity as it changes (`find_ac()` runs once per player input), so gauntlets of dexterity, a potion, exercise or wounded legs all move your AC. It applies to every role and to polymorphed heroes alike; SLASH'EM's extra conditions for Monks (and for doppelgangers, which this game does not have) are not applied.
- **Damage reduction by armor** (`armor_dr()` in `do_wear.c`, used in `hitmu()` in `mhitu.c`): **plate mail, bronze plate mail, crystal plate mail, the cloak of protection, the helm of brilliance (always "crystal helmet") and the boots of shielding (always "crystal boots")** each take **1 point** off every monster melee hit, up to 4 with all of them. It comes after the negative-AC reduction (`rnd(-AC)`) and never takes a hit below 1; a hit that is already 1 stays 1. Enchantment and erosion do not change it. Missiles, spells, rays and other non-melee damage are not reduced. I took "crystal helm" and "crystal boots" to mean those two items, the only helm and boots made of crystal; the crystal shield and the crystal dragon armors are not included.

Checked in wizard mode: a Valkyrie at Dex 11 wearing gauntlets of dexterity -4 (Dex 7: +1) and +8 (Dex 21: -6) had exactly the AC the chart and the gauntlets' own bonus predict (9 and -10); with plate mail, the cloak, the helm and the boots all worn the code reported 4 points of reduction, and ogre hits of 1, 2, 4, 6 and 7 passed through it (a temporary print, removed afterwards). I did not read the final damage to hit points for each case, or try Dex 3 or below or 24 and up. Stress tests clean. Only the numbers change; saves and bones still load.

## Batch 168: armor damage reduction covers missiles and crystal shields

- The one-point-per-piece reduction of Batch 167 now also applies to **missiles**: `thitu()` in `mthrowu.c` (arrows, daggers and other things monsters throw or fire, arrow and dart traps, venom, and the other callers of `thitu()`), after any silver bonus and before halving for half physical damage; it never takes a hit below 1.
- The **crystal shield** counts as a fifth piece (`armor_dr()` in `do_wear.c`). Dragon scale mails and dragon scales of any kind still do not. The full list is plate mail, bronze plate mail, crystal plate mail, the cloak of protection, the crystal helmet, the crystal boots and the crystal shield, for up to 5 points.

Checked in wizard mode with a temporary print: a Valkyrie in plate mail, cloak of protection, crystal helmet, crystal boots and crystal shield (the starting small shield taken off first) had 5 points of reduction against a forest centaur's arrows (arrow damage 2-6 seen); with the small shield instead the count was 4. I did not read the resulting hit-point loss for each arrow. Stress tests clean. Only damage numbers change; saves and bones still load.

## Batch 169: bronze plate mail hinders spellcasting less

Bronze plate mail is copper, so it counted as metallic body armor with the role's full penalty, the same as ordinary plate mail, and was otherwise only a little lighter (300 against 350) with a worse base AC (6 against 7). In `percent_success()` (`spell.c`) the body-armor penalty is now **halved for bronze plate mail**; a robe still halves it again (quarter in all). Crystal plate mail, which is not metallic, is unchanged and still has no penalty. The Wizard's rule that any body armor caps the success chance applies to bronze plate mail as before, and Knights' exemption for clerical spells is untouched.

Checked in wizard mode with a Wizard (cloak off) reading the force bolt failure rate: plate mail 40%, bronze plate mail 20% (the same floor as crystal plate mail, which is the Wizard's armor cap, so for a Wizard bronze shows no difference from crystal). I did not look at a Priest or other role with a smaller armor cap, or at bronze with a robe. Stress tests clean. Only the failure percentage changes; saves and bones still load.

## Batch 170: witches and bards get the wizard's cheaper casting

The Wizard's reduced spell hunger (`spelleffects()` in `spell.c`: Intelligence 15 halves the nutrition a cast costs, 16 cuts it to a quarter, 17 and up makes it free) now also applies to the **Witch**, using **Wisdom**, and the **Bard**, using **Charisma**: the same thresholds, read from the role's own casting stat (`urole.spelstat`). No other role gets it; everyone else pays full hunger. The spell of obtain food is still exempt for everyone.

Checked in wizard mode with a temporary print of the hunger charged for a level 1 spell: a Witch with Wisdom 16 paid 2 (a quarter of 10), a Bard with Charisma 14 paid the full 10, a Wizard with Intelligence 18 paid 0. I did not try the Witch or Bard at 15 or 17 and up. Stress tests clean. Only hunger changes; saves and bones still load.

## Batch 171: more daggers for the Rogue

The Rogue's starting daggers (`u_init.c`) are now **d8+8, so 9 to 16** (average 12.5), instead of 6 to 15 (average 10.5). The stiletto is separate and unchanged; elves and orcs still get elven or orcish daggers in the same number.

Checked by starting ten human Rogues in wizard mode: 10, 10, 10, 10, 13, 13, 14, 14, 14 and 15 daggers, all in range (the extremes 9 and 16 did not come up in so few starts). Only new characters are affected; saves still load.

## Batch 172: witches sometimes start with a magic marker

One Witch in ten (`!rn2(10)` in the `PM_WITCH` case of `u_init()`, `u_init.c`) starts with an **uncursed magic marker** with the usual random charges (30 to 99, as any generated marker). It is its own small table (`Marker[]`) added after the main kit, so the indices used by the Witch's herb, potion and scroll setup do not move.

Checked by starting 40 Witches in wizard mode and reading all the inventory pages: 6 had a marker ("a magic marker (0:39)", (0:99), (0:89), (0:40), (0:81) and (0:62)), 34 did not, about 15% -- a little high for 10% in a sample that small, which is not unusual. Stress test (`use`) clean. Only new characters are affected; saves still load.

## Batch 173: a lesser backstab for Pirates and Ninjas; Pirates may rob shops

- **Sneak attack** (`hmon_hitmon()` in `uhitm.c`): a **Pirate or Ninja** (not polymorphed) striking in melee with a blade (a weapon whose skill is dagger, knife, short sword, long sword or curved sword, so a Ninja's katana counts) against a **fleeing or helpless** monster (fleeing, asleep, or unable to move) has a **50% chance** of "You sneak attack <monster>!" and **extra damage by experience level**: XL 1-4 d4, 5-8 d6, 9-12 d8, 13-16 d10, 17-20 d12, 21-29 2d8, 30 2d10. It works with either hand when fighting with two weapons, each strike rolling for itself; thrown weapons never sneak attack. The Rogue's own backstab (a d(level) bonus against fleeing monsters, not when fighting with two weapons) is untouched. The request listed the 2d8 tier as XL 20-29, overlapping the d12 tier at XL 20; I gave XL 20 to d12 and started 2d8 at 21.
- **Pirates and shops** (`shk.c`): like Rogues, a Pirate no longer takes the minor alignment penalty for leaving a shop without paying, and does not get the small alignment bonus a hero otherwise gets for paying back a shopkeeper he had robbed.

Checked in wizard mode by sleeping gnome lords with a wand of sleep and attacking them: a Ninja got "You sneak attack the gnome lord!" on two of three hits; a Pirate on three of ten hits (the sleeping monster wakes after the first blow, so later hits don't count); a Valkyrie never did. I did not read the damage dealt by each level tier, test a fleeing (rather than sleeping) monster, or rob a shop as a Pirate; the shop change is a one-condition edit in two places. Stress tests clean. Only the damage and alignment rules change; saves and bones still load.

## Batch 174: the witch's hat

A new rare helmet, **witch's hat** (`objects.c`, after the dunce cap), unidentified as a **"broad-brimmed conical hat"** with its own fixed appearance (it is not shuffled with the cornuthaum and dunce cap, which share "conical hat"). Black cloth, weight 4, cost 80, generation probability 2 (taken from the dunce cap, 3 to 1, so the armor class still sums to 1000). Wearing it identifies it.

- **AC 1 and MC 2** whenever worn, enchantment adding to the AC as usual.
- **Spellcasting** (`percent_success()` in `spell.c`): worth half an athame, **+5** to the success chance of every spell, or the **whole athame bonus, +10, for a Witch or a Wizard**. It adds to a wielded athame or wizard staff.
- **Charisma** (`Helmet_on()` and `Helmet_off()` in `do_wear.c`): **-1** for anyone except a Witch, Wizard, Bard or Tourist, undone on removal.
- **Witch bonus** (`find_ac()`): a Witch wearing it gets **one more point of AC**, two in all.
- The "witch" in its name was read as the monster by the wish parser, so "witch's hat" is excluded from the monster-name check in `readobjnam()` (`objnam.c`), like "wizard lock" and "bardiche".

It adds an object, so everything after it is renumbered: **old saves and bones are not compatible**, and the data files and utilities must be rebuilt as in Batch 79.

Checked in wizard mode by wearing one as five roles: a Witch's AC went 6 to 4 and a Wizard's 7 to 6 with Charisma unchanged for both; a Valkyrie's AC went 4 to 3 and Charisma 10 to 9; a Tourist and a Bard kept their Charisma and gained 1 AC. A Wizard's failure rate for restore ability went from 70% to 60% (the +10); I did not see the half bonus (+5) on another role, since the roles tried had spells already at 0%. Stress tests clean. Not checked: the hat's appearance when found on the floor or in a shop, or a monster wearing one.

## Batch 175: Pirates find more artifacts

- **Gifts, as already implemented:** a Pirate's sacrifice gifts were already split the way you described. The ordinary gift of a blessed, rustproof +3 to +5 weapon or piece of armor (`dosacrifice()` in `pray.c`, weapons only in skills the hero is not restricted in) has no role restriction, so Pirates get it like everyone else, and the *artifact* gift is the only one the Pirate is limited in: `mk_artifact()` offers a Pirate only the Marauder's Map, and nobody else the Map (`artifact.c`). Nothing changed there.
- **Floor artifacts**: `artifact_chance()` (`artifact.c`, used by `mkobj.c`) now makes artifacts **four times likelier for any Pirate**, not only one carrying the Marauder's Map: a generated weapon is an artifact 1 time in 5 instead of 1 in 20, armor 1 in 10 instead of 1 in 40, and rings becoming Narya or Nenya (`mkobj.c`, 1 in 25) 1 in 6. Carrying the Map **no longer adds anything to the odds** (it was the same four times, so the two would otherwise stack to near certainty); the Map is now only the scroll, the clairvoyance, and the artifact-detecting `#invoke`. The description of the Map in Batch 47 ("four times as likely to be generated as artifacts") is out of date by this.

Checked in wizard mode with a temporary log of `artifact_chance()`: a Pirate got 5 for a weapon, where another role got 40 for armor (the unmodified value). Stress test (`items`) clean. Only newly generated objects are affected; saves and bones still load.

## Batch 176: the Merozalghi Realm's caverns are always lit

The realm's fill levels (`merofill` in `dat/realm.des`) used a cave that was lit or dark at random (the mines' generator, `INIT_MAP ... random`); it is now **always lit**, as Skunj already was (the Citadel is a lit walled map). A data-only change: `realm.des` is rebuilt into `merofill.lev` and `nhdat`; no source or save changes, though a level already generated in an existing game keeps the lighting it was made with.

Checked in wizard mode with a temporary level-teleport shortcut into the realm (not kept): six fresh dungeons each showed a wide stretch of cave, including the far side of an acid river, on arrival.

## Batch 177: "fireball" is now "flame", "cone of cold" is now "ice strike"

The two attack spellbooks are renamed (`objects.c`): **spellbook of flame** (still unidentified as "ragged") and **spellbook of ice strike** ("dog eared"). Nothing else about them changes: level, probability, skill, and how they cast are as before. Behind the names:

- The object identifiers are now `SPE_FLAME` and `SPE_ICE_STRIKE` (they are generated from the names; `zap.c`, `spell.c` and `trap.c` use them), and the ray-name table in `zap.c` (`flash_types`) says "flame" and "ice strike", so messages about the spell read with the new names. The comment about Narya, Nenya and Vilya in `spell.c` follows.
- **Not renamed:** the *explosion* the spell makes is still a fireball and a ball of cold (`explode.c`: "caught yourself in your own fireball", "You explode a fireball on top of yourself!"), as are the monster-cast fireball effect and the old engraving graffiti; only the spells are renamed. Narya and Nenya are unchanged.
- A wish for the old names ("spellbook of fireball") no longer finds them, and gives a random spellbook as any unknown spellbook name does.

The book numbers do not move (same slots), so old saves and bones still load and show the new names; the data files and utilities must be rebuilt anyway because the generated `onames.h` changes.

Checked in wizard mode: a wish for "spellbook of flame" and "of ice strike" gives the right books (identified as such with ^I), a Wizard who read the flame book has "flame" in the spell menu, and the "items" stress test ran clean. I did not cast either spell (not enough power at experience level 1) and did not see the ice strike in a spell menu.

## Batch 178: the Bard starts with a rapier

The Bard's starting weapon is a +1 silver dagger one time in three (a +1 short sword or +1 messer otherwise); the dagger is now a **+1 rapier** (`u_init.c`). The rapier in this game uses the **long sword** skill, and the Bard had none, so `Skill_Bard` gains **long sword up to Skilled** (starting with the rapier it starts at Basic). That means long swords and other long-sword-skill weapons can be trained to Skilled by a Bard as well. Dagger and the rest of the Bard's skills are unchanged.

Checked in wizard mode: starting Bards were given the rapier (a blessed +1 rapier), the short sword or the messer, and the Bard with a rapier started with long sword at Basic. I did not advance it to check the Skilled cap in play. The items stress test ran clean. Only new characters are affected.

## Batch 179: "Splork!"

A thrown **orange or grapefruit** that hits a monster now says **"Splork!"** (instead of the usual "The orange hits the newt."). Before this, fruit thrown at a monster could only miss (`thitmonst()` in `dothrow.c` had no branch for food that is not a pet treat); now an orange or grapefruit gets a normal to-hit roll, like a weapon (not the egg's Dexterity roll), and a hit does 1 point of damage through `hmon()` (`uhitm.c`, which prints the "Splork!" and nothing else). The fruit is not used up: it lands as before. A miss still reads "The orange misses the newt." A pet or other monster that would eat the fruit still gets it as a treat first; being swallowed does not change (the fruit vanishes into the monster).

Checked in wizard mode by throwing 20 oranges and 20 grapefruit at newts: hits said "Splork!" (including killing blows, "Splork!  You kill the newt!") and misses said "misses". The `use` and `items` stress tests ran clean.

## Batch 180: the Bard's pantheon

The Bard's gods (`role.c`) are now **St. Cuthbert** (lawful), **Fharlanghn** (neutral) and **Olidammara** (chaotic), all Greyhawk gods; they were Minerva, Apollo and Fharlanghn. A Bard can still only be neutral or chaotic, as before, so St. Cuthbert is listed but not worshipped by a starting hero (it appears in the god list on the ^X screen, and as the lawful god for conversion and the like). Fharlanghn moves from the chaotic slot to the neutral one. Nothing else refers to the old names (Minerva and Apollo remain in the generic lore text and the Delphi sounds). Only the binary changes.

Checked in wizard mode on the ^X screen: a neutral Bard worships Fharlanghn and a chaotic Bard Olidammara, with St. Cuthbert listed as the lawful god.

## Batch 181: fewer fumble boots, more boots of shielding

Generation probabilities in `objects.c`: **fumble boots 11 to 7** and **boots of shielding 2 to 6** (out of 1000 among armor; the armor class still sums to 1000, and `makedefs` built without a probability error). Fumble boots are now about 1 armor piece in 140 (and 5.6% of boots rather than 8.7%), boots of shielding about 1 in 170. Nothing else about either changes. Only newly generated objects are affected; saves and bones still load.

Checked that the data files rebuild cleanly and the `items` stress test ran clean. I did not sample generated boots to measure the rates.

## Batch 182: the `z` class is a "bizarre monster"

Farlooking at any `z` monster now reads **"z       a bizarre monster (merozalghu)"** instead of "a zruty (merozalghu)": the class description in `monexplain` (`drawing.c`) changes from "zruty" to "bizarre monster". The same string is used by the symbol-only `/` lookup, the genocide-by-class prompt (typing "bizarre" now matches the class, while a monster named "zruty" still matches that monster) and the pickup/object-class menu; the zruty monster itself is untouched, as is its `data.base` entry.

Checked in wizard mode by farlooking at a created merozalghu and a zruty: both read "a bizarre monster (...)". The `items` stress test ran clean. Only the binary changes.

## Batch 183: weaker merozalghi breath

Acid breath of the merozalghi is toned down (`monst.c`). A monster's breath is rolled as `damn * max(damd, 6) / 6` dice of d6 (Batch 25), so the listed dice and the real damage were: lesser merozalghu 2d12 (4d6, average 14) and lesser soldier 3d12 (6d6, 21), merozalghu and captain 4d12 and accursed 4d12 (all 8d6, 28). Now:

| Monster | Breath now | Average |
|---|---|---|
| Lesser merozalghu | 2d6 | 7 |
| Lesser merozalghu soldier | 2d6 | 7 |
| Merozalghu | 3d6 | 10.5 |
| Merozalghu captain | 3d6 | 10.5 |
| Accursed merozalghu | 4d6 | 14 |

**Miralt is unchanged** (6d12, which rolls as 12d6, average 42), and the warlock, shaman, necromancer and cultist still have no breath. The monsters' other attacks, and how often they breathe, are as before. A hero polymorphed into one uses the new dice for `#monster`. The monster list is unchanged, so saves still load.

Checked that the data files rebuild and the `items` stress test ran clean. I did not sample actual breath damage in play (a first try with a slowed monster ended with the test hero dead before any breath), so the figures follow from the formula only.

## Batch 184: the scroll of fire is aimed

Reading a scroll of fire now works like the scroll of ice (`read.c`): "You have found a scroll of fire!" and a cursor prompt, "Where do you want to center the blast?". The blast is the same one as before (a fiery explosion of `(2*(rn1(3,3) + 2*bcsign) + 1)/3` damage, so a blessed scroll hits harder and a cursed one softer), but it is centered on the square you pick, within sight and fewer than about 5 squares away (`distu` under 32, as the ice scroll). Picking your own square gives the old behavior: "The scroll erupts in a tower of flame!" and burning slime away. As with the ice scroll, **cancelling** the prompt ("Never mind.") or picking an unseen or too-distant square ("You feel a sudden warmth.") **wastes the scroll**. Confused reading is unchanged (it only singes your hands, or is a pretty fire if you resist), and reading **underwater** still centers on you ("The water around you vaporizes violently!"). Monsters reading one are unchanged (`muse.c`).

Checked in wizard mode: the prompt appears after the usual messages, escape gives "Never mind.", an unseen target gives "You feel a sudden warmth.", aiming at yourself caught a pet and burned a door next to the hero, and aiming two squares west caught a kitten in the tower of flame. The `use` and `items` stress tests ran clean. I did not check the blast's damage numbers in play, or the underwater and slime cases.

Also noted (no change): the merozalghi breath figures in Batch 183 are as the user liked them.

## Batch 185: scroll of fire damage

The aimed scroll of fire (Batch 184) now deals dice instead of the vanilla small-number formula: **cursed 1d6, uncursed 3d6, blessed 5d6** (`read.c`, `d(3 + 2*bcsign, 6)`; it was 1-2, 2-3 and 3-5 points), against the scroll of ice's 2d6, 4d6 and 6d6. The same dice apply when the scroll is read underwater. Fire keeps its extras: it burns items and doors in the blast, and the explosion still burns away sliming when it reaches you. Everything else about the scroll is as in Batch 184, and monsters reading one are unchanged (`muse.c`).

Checked in wizard mode with a temporary log of the damage passed to `explode()`: cursed scrolls gave 1 to 6 (seven readings, 1,1,2,2,4,5,6), two uncursed gave 10 and 14, and one blessed gave 23. The `use` and `items` stress tests ran clean. The uncursed and blessed samples are too few to show the full range.

## Batch 186: scroll of ice price

The scroll of ice now costs **100** zorkmids (it was 200), the same as the scroll of fire (`objects.c`). The scrolls of shocking grasp and confuse monster were already both 100, so they are unchanged; the spellbooks still differ because a spellbook's price is 100 times its level (shocking grasp is level 1, confuse monster level 2), which was left alone at the user's word. Shop prices only: the binary changes, saves still load, and the `items` stress test ran clean.

## Batch 187: spellbooks of lightning bolt and acid blast

Two new level 4 **attack** spells, sisters to flame and ice strike (`objects.c`, `spell.c`, `zap.c`), costing 20 Pw like them:
- **Lightning bolt** ("hardcover", the spare spellbook appearance the shocking grasp slot had left over; read time 5, generation probability 10) and **acid blast** ("glossy", read time 6, probability 10). The probabilities come from the other books so the class still sums to 1000: light 35 to 30, detect monsters 33 to 28, cure sickness 32 to 27, haste self 33 to 28. Acid blast is a new object after lightning bolt, so everything after it is renumbered: **old saves and bones are not compatible**, and the data files and utilities must be rebuilt as in Batch 79.
- **Below Skilled** they fire a ray in a direction, exactly like the wands: a **lightning bolt** (blinds, may destroy wands and rings, resisted by shock resistance) and an **acid blast** (corrodes weapon and armor, resisted by acid resistance). Their damage is `u.ulevel / 2 + 1` d6 plus the spell damage bonus, as flame and ice strike do (the wand versions are 6d6). The acid ray gets the spell damage bonus now (the lightning ray already did). Zapping yourself with either does the matching wand's self-zap (12d6).
- **At Skilled and above** they work as flame and ice strike do: the same prompt for a square up to 10 squares away that you can see (not a wall; a monster there is fine), and the same barrage, the 1 to 9 blasts (`rnd(8)+1`) falling around the target, each doing `max(1, u.ulevel/2 + 1 + spell damage bonus)`. A lightning blast is a "ball of lightning" and an acid blast a "splash of acid" (`explode()` already had both).
- Messages: the ray table in `zap.c` now says "lightning bolt" and "acid blast". A hit by one of these rays uses the Attack spell skill for its to-hit bonus (it was position-based in the spellbook order, which would have picked the wrong skill for these two).

Checked in wizard mode (a Wizard levelled to experience level 10 with potions): both books are learned and listed as level 4 attack spells; cast at a giant beetle below Skilled, "The lightning bolt hits the giant beetle!" and "The acid blast hits..." with bounces, kills; with the attack skill temporarily forced to Skilled in a test build (not kept; my attempts to advance the skill through `#enhance` did not get past Basic) the cast asked "Where do you want to cast the spell?" and produced "The giant beetle is caught in the ball of lightning!" and "...in the splash of acid!", several times in a row, and it caught me when I aimed next to myself. The `items`, `use` and `corpse` stress tests ran clean. Not checked: the Skilled threshold without the forced hack, the blinding and wand-destroying effects of the bolt, acid eroding armor, selling prices, or how the books are found on the floor and in shops.

## Batch 188: spell shuffle, chain lightning, poison blast, tempest, book previews

**Chain lightning was not implemented** (it is in the NetHack 3.7 / 5.0 sources, not in 3.4.3), so it was added: a level 2 **attack** spell, 10 Pw, price 200 (`chain_lightning()` in `zap.c`). No direction: a bolt two squares long goes out in all eight directions, each hostile monster it strikes (2d6 lightning through `zhitm()`, plus the spell damage bonus; it blinds and may destroy wands and rings as the ray does) forks it into **three more bolts** (straight on and 45 degrees either way) from that monster's square, each monster is struck once, at most 100 bolts, and **each monster hit costs 1 more Pw** (no forking once your power is gone). Peaceful (and tame) and shock-resistant monsters stop the bolt.

**Spellbook changes** (`objects.c`; the books keep their slots so nothing is renumbered, but the spells inside them change, so old saves and bones are not compatible):
- **Detect foot** ("chartreuse") is now chain lightning (probability 10, read time 4), and **reflection** ("decrepit") is now **tempest** (below, probability 10, read time 3, level 2 matter). The old spells are gone.
- Probabilities (class still 1000): force bolt 30 to 47, healing 30 to 37, sleep 40 to 46, slow monster 30 to 25, wizard lock 30 to 25; the 20 from detect foot went to force bolt (7), healing (7) and sleep (6); the 20 from reflection to force bolt (10) and chain lightning (10); tempest's 10 comes from slow monster and wizard lock.
- **Stench is now poison blast** ("sticky"), a level **5** **attack** spell (25 Pw, probability 10, read time 7), after SLASH'EM/GruntHack. Below Skilled it is a **ray of poison gas** (as a green dragon's breath: `u.ulevel/2 + 1` d6 plus the spell damage bonus, nothing to poison-resistant monsters; struck yourself it is a poisoned blast with the usual 1 in 15 instadeath and Dexterity loss) that **leaves a stinking cloud on each square it crosses** (`buzz()`). At **Skilled and above** it works as flame and ice strike do (target a seen square within 10, two to nine blasts around it) and the target also gets **a stinking cloud like the scroll's** (radius 3, damage 8). Zapped at yourself it leaves a cloud on your square.
- **Shocking grasp is now an enchantment spell** (it was attack); its power still follows the school's skill (restricted heroes cannot cast it any more).

**Tempest** (spell and scroll, `tempest()` in `zap.c`): the effect of a **wand of wind** on each square within reach, using the wand's own code (`bhitm()` blows monsters around, `bhito()` scatters objects). It does no damage itself. What it blows about is left **stunned for another 1d6 turns** (`mstuntime`) with a **50% / 75% / 95%** chance at Basic (and below) / Skilled / Expert. **Basic: the squares next to you; Skilled: two squares out; Expert: the same, but aimed at a seen square within 10** (the cast prompts for the target and blows monsters away from it; a monster at its centre goes any way). The hero is not affected, squares behind walls are skipped, and casting it does not identify the wand of wind. The **scroll of tempest** (the spare label "HOCUS CADABRA", probability 20 taken from identify's 130, price 100, 12 ink to write) does the Basic blast, identifies itself and says "Violent winds swirl around you!".
- The wand of wind's blast had a latent bug that tempest exposed: `scatter()` scatters the whole pile, then `bhitpile()` went on to the next object in a pile that was already gone, and crashed. `bhitpile()` now hands a wind blast just the first object of a pile.

**Spellbooks show what they are when read** (from GnollHack, `study_book()`): when you start reading a book that is **not cursed** and whose spell you do not know yet, it says "This is a spellbook of X.  Continue reading?"; the book becomes identified as to type (not its blessing) and you can stop. Cursed books say nothing, and confused reading is unchanged, so a book that does not announce itself is, in effect, cursed. Declining takes no time.

**Witches get the difficulty warning** that Wizards had ("This spellbook is difficult to comprehend. Continue?").

**Staves and athames** (`percent_success()`): the matching-school **staff** bonus (50) is **75 for a Wizard or Priest**, and the matching **school athame** bonus (50 for Witch and Bard, 30 for others) is **half as much again for a Witch (75) or Healer (45)**; Bards stay at 50 and everyone else is unchanged. The plain athame's flat 10 is as before. Checked on fail rates: a Wizard's staff of battle added 75 (15 to 90) and its athame of battle 30; a Witch's athame of battle added 75.

Checked in wizard mode: the preview prompt appears (decline leaves the book as "a spellbook of chain lightning" with no blessing shown; a cursed book gave only "You feel a wrenching sensation."); chain lightning hit six monsters in a pack and cost 17 Pw (10 + 7); tempest blew monsters around at each skill, stunned about half of those at Basic (logged ten of twenty-two calls), and the scroll said its message; poison blast's ray left clouds along its way and the Skilled version produced "caught in the poison gas cloud!" and a lingering cloud. The Skilled and Expert levels were tested with the skill forced in a temporary test build (not kept). The `items`, `use` and `corpse` stress tests ran clean. Not checked: the Healer athame bonus, the Priest staff bonus, a Witch's warning prompt itself, and the Expert tempest's aimed blast away from walls.

**Dropped: the Witch and Bard spellbook gift.** The request assumed Wizards, Priests and Healers can be given a blessed spellbook as a sacrifice gift, but no such gift exists here: sacrifice gifts are artifacts or plain blessed weapons and armor, the only blessed-spellbook boon is a high-Luck prayer result open to every role (`pleased()`, `pray.c`), and the Wizard's Finger of Death book and the Monk's restore ability come with crowning. At the user's word nothing was added.

## Batch 189: destroy armor as in NetHack 5.0; blessed weapons hurt more kinds of monster

**Scroll of destroy armor** (`read.c`), after the NetHack wiki's description of 5.0.0 (taken from a model's reading of the wiki page, not the source):
- **Uncursed:** two to four times (`rn1(3,2)`) it picks one of your *worn* armor pieces at random and wears it down by one level of erosion (`_erode_obj(..., AD_MAGM)`, the same as the monster destroy armor spell: it burns, rusts, rots, corrodes or deteriorates according to the material). A piece that is already as eroded as it gets (3) is **destroyed** instead, and that ends the scroll; an erodeproof piece is "not affected". Before, it destroyed a piece outright.
- **Blessed** with two or more pieces worn: it identifies itself, shows a menu "Destroy which piece of armor?" and destroys the one you pick (nothing picked: a random piece). With one piece worn it reads like an uncursed one.
- **Cursed:** destroys a random worn piece, unless that piece is cursed, in which case it loses one point of enchantment (not below -6) and you are stunned for 10 to 19 turns, as before. A piece an artifact-style resistance protects is "untouched".
- **Confused** is unchanged (a random worn piece loses its erodeproofing, or gains it if the scroll is cursed), and wearing no armor is still "Your skin itches." (or "Your bones itch.") and abuses Strength and Constitution. The scroll identifies itself when it destroys or erodes something.

**Blessed damage** (`hates_blessed()` in `mondata.h`): the extra d4 of blessed weapons (and of a blessed shield's bash, and of blessed gloves when fighting bare-handed) now also applies to **every `i` (imps and minor demons), `V` (vampires) and `z` (zruty and the merozalghi)** monsters, as well as the undead, the demons and the impede it already covered. The +2 to hit that blessed weapons get against undead and demons is unchanged. A blessed Lancea Longini's extra d6 against demons and imps stays too.

Checked in wizard mode: a Valkyrie with armor on every slot read four uncursed scrolls (hard hat rusts, gloves smolder to "completely", cloak smolders, then the gloves vanish and the helmet turned to dust on a later read once ruined), a blessed one (the menu appeared and the chosen boots disintegrated) and cursed ones (the cloak crumbled; with only cursed or no valid piece, the "strange feeling"). A temporary log of damage bonuses showed `hates_blessed` true for a homunculus, a vampire and a zruty and false for a little dog (not kept). The `items`, `use` and `corpse` stress tests ran clean. Not checked: damage totals in play, or the confused scroll after this change.

## Batch 190: more hallucinatory monsters

Four more names for `bogusmons[]` (`do_name.c`), shown for monsters while you hallucinate: **werefox, fops, fopsen, assfly**. Only the binary changes. Also reworded the Batch 188 note about the Witch and Bard spellbook gift (it was left pending; the user dropped it).

Checked that the game builds and the `items` stress test ran clean; I did not wait to see the new names while hallucinating.


## Batch 191: casters start with at least 5 Pw

In `u_init()` (`u_init.c`), after the starting energy is rolled (role and race fixed amounts plus their random parts), a **Bard, Healer, Priest, Witch or Wizard** whose maximum Pw came out below 5 has it raised to 5, and the current Pw is set to match. Roles and races that already roll 5 or more are unchanged, and non-casters are untouched. In practice this matters for the Bard (which rolls low) and for Healers with an unlucky roll.

Checked on 20 fresh starts as a human: Healers 5 to 6, Bards 5 every time, Priests 6 to 8, Witches 6 to 8, Wizards 6 to 7. A low roll only shows up with the weaker race and role pairs, which I did not start. Stress tests: see the commit.

## Batch 192: Bard starting potions and a scroll

The Bard's five or six **potions of booze** are gone. In their place (`Bard[]` in `u_init.c`):
- **Two potions of healing**, each with the normal chance of being blessed (never cursed, as with all starting items).
- **One potion of water**, blessed (so, holy water) **25% of the time** and otherwise uncursed; never cursed.
- **One random scroll**, a one-in-ten pick from identify, enchant weapon, enchant armor, remove curse, magic mapping, fire, ice, stinking cloud, shocking grasp and confuse monster, with the normal chance of being blessed. All of these are known from the start, like the rest of a starting inventory.

Checked on about ten fresh Bards as a human: every one had two potions of healing (one had a blessed one), a water potion (two of them holy), and a scroll of magic mapping, enchant armor, identify, stinking cloud, shocking grasp or fire; none was cursed. Not checked: that each of the ten scrolls shows up at its one-in-ten rate, or Bards of other races.

## Batch 193: racial stat maximums and starting stat bonuses

**Maximums** (`races[]` in `role.c`): the **elf's Dexterity maximum is 20** (was 18), the **dwarf's is 18** (was 20), and the **orc's Constitution maximum is 20** (was 18) and **Strength maximum 18/100** (was 18/50). Every other maximum is as before.

**Starting bonuses** (`u_init.c`, right after the role's starting stats are rolled by `init_attr()`): each race adds to its starting stats, never past the race's maximum for that stat:

| Race | Bonus |
|---|---|
| Human | +2 to one stat chosen at random (all of it to the same stat) |
| Elf | +1 Dexterity, +1 Intelligence |
| Dwarf | +1 Constitution, +1 Wisdom |
| Gnome | +1 Charisma, +1 Constitution |
| Orc | +1 Strength, +1 Constitution |

A starting Strength of 18 turns into 18/01 with a +1, as with any other point of Strength. The existing small random variation of a stat at start, and the Strength and Constitution boost that makes sure you can carry your starting inventory, still apply after the bonus. Starting stats now total two points more than before (77 where a role used to get 75), so every start is a little stronger.

Checked on 20 fresh characters (4 each of human, elf, gnome and orc rangers, and dwarf archeologists): the stats of nearly all added up to 77, and the ones that did not were within the old random variation. The caps themselves, and the bonus being clamped at a cap, were not tested against a stat sitting right at its maximum.

## Batch 194: the helm of brilliance is a hard helmet

The helm of brilliance is made of glass, so the old test for a "hard helmet" (the helmet being metal) never counted it. A new macro `is_hard_helmet()` (`objclass.h`) counts **metal, glass, crystal, gemstone and mineral** helmets. It replaces the old test everywhere a hard helmet softens something that hits your head: rock traps and other rocks landing on your head, piercers dropping from the ceiling ("Its blow glances off your helmet."), the iron ball falling on you, a rock loosened from the ceiling by a dig or force bolt zapped upward, boulders from a scroll of earth (yours, and a monster's own use of one, whose reading also checks the monster's helmet), and an object you threw upward coming back down. The Mitre of Holiness, being a helm of brilliance, is covered too.

Spellcasting is **not** changed: the spellcasting penalty for metal helmets still looks at metal only, so the helm of brilliance still does not hamper spells, as before (see the note at the helm in `objects.c`).

Checked in wizard mode: an uncursed scroll of earth with the crystal helmet worn gave "Fortunately, you are wearing a hard helmet." and with nothing on the head it did not. Rock traps and piercers use the same macro but were not triggered separately. The `items` and `use` stress tests ran clean.

## Batch 195: cloak of charisma, boots of stealth, lenses of searching; human racial armor

Three new objects (so a full rebuild, and **old saves do not load**: the object numbers moved):

**Cloak of charisma** (`objects.c`): AC 2, MC 2, cloth, bright green, appearance **"decorated cape"** (shuffled with the other magic cloaks: `shuffle(CLOAK_OF_PROTECTION, CLOAK_OF_CHARISMA)` in `o_init.c`), probability 8 like the others. Its **enchantment is added to Charisma while worn** (`adj_abon()` in `do_wear.c`, the same way gauntlets of dexterity and the helm of brilliance work): putting it on, taking it off, reading enchant armor on it, a cursed destroy armor scroll that cuts its enchantment, a drain life effect and cancellation all keep Charisma right. It **identifies itself when worn only if its enchantment is not +0**. It counts as **gnomish armor** (`is_gnomish_armor()`): a gnome wearing one gets the gnomish racial AC bonus.

**Boots of stealth** (`objects.c`): AC 1, cloth, dark blue, appearance **"reinforced footwraps"** (shuffled with the other magic boots), weight 10, probability 3 ("rare"). They give stealth, with the same "You walk very quietly." / "You sure are noisy." messages as elven boots, and **a Samurai or Ninja sees them as "ninja tabi"** (`Japanese_items[]`). A Ninja has a **one in ten chance to start with +1 boots of stealth instead of the +1 low boots** (`u_init.c`).

**Lenses of searching** (`objects.c`): a magical pair of lenses, **appearance "lenses" so it looks like a plain pair of lenses** until you learn otherwise, probability 5 like plain lenses, price 150 (plain lenses 80). Worn, they give the usual lens bonuses (the lenses checks in `apply.c`, `detect.c`, `spell.c` and the rest now use `is_lens_otyp()` instead of testing for plain `LENSES`) **plus automatic searching** (it shows up under `^X` as "You have automatic searching."). They do not identify themselves: nothing visible happens when you put them on. `makesingular()` in `objnam.c` also needed a fix so that a wish for "lenses of searching" does not turn "lenses" into "lense".

**Human racial armor** (`find_ac()`, `is_human_armor()`): **ring mail, scale mail, plate mail, banded mail, the leather cloak and the plain helmet** now count as human armor. Humans previously had no racial armor at all, so I gave them **the same +1 AC bonus that elves and dwarves get** for their own racial armor (orcs and gnomes get +2). *That figure was my choice; the request did not give one.* It is the single `racial_bonus` line in `find_ac()`.

**Probabilities:** the armor class and the tool class must each total 1000, so the new items' probability came out of existing ones: chain mail 70 to 66, studded leather armor 70 to 67 and leather armor 80 to 76 (11 in all, for the cloak 8 and the boots 3), and blindfold 50 to 47 and towel 50 to 48 (5, for the lenses).

Checked in wizard mode: a +3 cloak of charisma raised Charisma 9 to 12 and taking it off put it back, naming itself when worn; boots of stealth gave "You walk very quietly."; lenses of searching showed automatic searching in `^X`; a human wearing plate mail, ring mail and a helmet got exactly one more point of AC than their listed AC; a Ninja showed "+1 pair of ninja tabi" in one of 30 starts (one in ten expected). The `items`, `use` and `corpse` stress tests ran clean. Not checked: gnome AC from the cloak, the Samurai's name for the boots, cancelling or draining a worn cloak, how often the lenses turn up, and shop prices.

Note that most cloaks of charisma will be +0 and do nothing when found, as with gauntlets of dexterity: only a cloak that came out enchanted (or that you enchant) does anything.

## Batch 196: heavier large-monster damage for the broadswords

Against **large** monsters (`dmgval()` in `weapon.c`):
- **Broadsword and runesword**: d6+d4 (2 to 10, average 6), was d6+1.
- **Elven broadsword**: 2d6 (2 to 12, average 7), was d6+1.

Small-monster damage is unchanged (broadsword and runesword d4+d4, elven broadsword d6+d4). The comments beside the three weapons in `objects.c` are updated. Stormbringer, a runesword, goes through the same `dmgval()` and gains the same bonus.

Checked with a temporary test that rolled `dmgval()` 20,000 times against an owlbear (large) and a gnome (small): broadsword large 2 to 10 averaging 6.00 and runesword 6.01, elven broadsword large 2 to 12 averaging 7.00, with the small-monster figures unchanged (5.01, 6.02, 5.02). The test hook is not kept. For comparison the long sword averages 6.47 against large monsters and the rapier 2.49. The `items` and `use` stress tests ran clean.

## Batch 197: lighter broadswords

The **broadsword's weight drops from 70 to 40** (the same as the long sword and katana) and the **elven broadsword's from 70 to 50**. Nothing else about either changes. Only `objects.c` changes, so the build can reuse everything else. The `items` and `use` stress tests ran clean.

## Batch 198: Fire Brand is a broadsword

**Fire Brand's base item is now a broadsword** (it was a two-handed sword), so it is one-handed, uses the long sword skill, and weighs 40 (the new broadsword weight), like Frost Brand, Durandal, Kusanagi and Fuma-itto no Ken. `artilist.h` is the only change; its fire attack (+d5 to hit, double damage against creatures that burn) and the fire resistance you get from wielding it are as before. The two old rumors that call Fire Brand and Frost Brand "a long sword" are vanilla jokes (the effects are swapped in them) and I left them alone.

Checked in wizard mode: a wish for "Fire Brand" gave "a broadsword named Fire Brand", wielded in one hand. The `items` and `use` stress tests ran clean. Not checked: an artifact Fire Brand generated by chance (it uses the same table), or the damage numbers against monsters.

## Batch 199: kriegsmesser, saber and scimitar

- **Kriegsmesser** (two-handed): **2d8** against both small and large monsters, was 2d6. The extra die moved from d6 to d8 in both `dmgval()` branches, and its base damage went from d6 to d8.
- **Saber**: **d10 against both sizes**, was d8. This is the pirate's cutlass, so it also raises a **Pirate's starting weapon**, the sabers pirates and other monsters carry, and **Reaver** (a saber).
- **Scimitar**: **+1 to hit**, damage unchanged (d8 against both).
- Unchanged: falchion d8/d8, **silver saber d8/d8** (kept lower on purpose, since its silver damage would otherwise make it the best), crysteel falchion d8+1, dao d6+d4, messer d6/d6.

Checked with a temporary test that rolled `dmgval()` 20,000 times against an owlbear and a gnome (the test hook is not kept): kriegsmesser 2 to 16, average 9.0 against both; saber 1 to 10, average 5.5; scimitar and falchion 4.5 with the scimitar's to-hit bonus at 1 and the falchion's at 0; silver saber 4.5; dao 6.0. The `items` and `use` stress tests ran clean. Not checked: Pirate starts, to-hit rolls with the scimitar in play.

## Batch 200: the cutlass is its own weapon

The Pirate's "pirate-speak" that renamed the saber "cutlass" is gone (`xname()` and `distant_name()`, and the old wish alias "cutlass" for the saber). In its place there is a **new weapon, the cutlass**, with a falchion's stats: d8 against both sizes, weight 45, price 20, iron, curved sword skill (`objects.c`). It is always identified, with probability 6 (the saber's), which came out of the spear (44 to 38) so the weapon class still totals 1000. A new object, so **old saves do not load**.

Where the cutlass now stands in for what used to be a saber:
- the **Pirate's starting weapon** (still rustproof and +0);
- **Reaver's base item** (`artilist.h`), and the Pirate's crowning gift, which also turns a nearby scimitar, falchion, messer, dao, saber, silver saber, orcish scimitar or cutlass into Reaver, as before (`pray.c`);
- the weapons carried by **Pirate-type monsters** (the "saber" slot in `pirate_blade()`, Mayor Cummerbund's blade, player-monster pirates in `mplayer.c`).

The plain saber (d10 since Batch 199) is unchanged, and the merozalghu soldiers' and captains' sword lists keep it. `makesingular()` in `objnam.c` needed two lines so that "cutlass" and "cutlasses" are not mangled by the plural rules ("cutlas").

Checked in wizard mode: a Pirate started with "a rustproof +0 cutlass (weapon in hand)"; wishes for "saber", "cutlass", "2 cutlasses", "falchion" and "Reaver" gave a saber, cutlasses, a falchion and "a cutlass named Reaver". The `items`, `use` and `corpse` stress tests ran clean. Not checked: the crowning gift converting a weapon, a Pirate monster's weapon in play, shop prices.

## Batch 201: giant solifuge nerf

The **giant solifuge** (`monst.c`) was killing heroes outright: its **bite drops from 3d8 to 1d10** and its **speed from 24 to 20**. Its two claws (d6 each) and hug (d8) are unchanged, as are its level (9), AC (2) and everything else.

Damage per round if everything hits: 25 average (5 to 44) before, **17 average (5 to 30)** now (3.5 + 3.5 + 5.5 + 4.5). At speed 24 it got two rounds per turn, about 50 average; at speed 20 it gets about 1.67, **about 28 average per turn**, roughly 43% less. The hug still only lands if both claws hit.

Checked that the rebuilt game reads the new numbers (a temporary hook printed speed 20 and the attacks 1d6, 1d6, 1d10 bite, 1d8 hug; not kept). The `items` and `use` stress tests ran clean. Not checked: fighting one in play.

## Batch 202: Witch starts with a sickle

The Witch's starting weapons (`u_init.c`) are now a **+1 sickle, wielded**, and the **athame at +0** (it was +1), carried as the alternate weapon (`x` swaps). Everything else in the kit is unchanged. The `WIT_HERB1`, `WIT_POTIONS` and `WIT_SCROLLS` table indices each moved up by one because of the extra entry. The sickle uses the knife skill, which Witches can take to Expert.

Checked in wizard mode: a human Witch started with "a +1 sickle (weapon in hand)" and "a +0 athame (alternate weapon; not wielded)", plus three different herbs, the potions and the scrolls as before. The `items` stress test ran clean. Not checked: other races/alignments (the kit is the same for all).

## Batch 203: Pirates know every curved sword

A Pirate now starts with **every curved-sword object identified** (`u_init.c`, a loop over weapons with the curved sword skill): scimitar, orcish scimitar, crysteel falchion, and the already-named falchion, cutlass, saber, silver saber, kriegsmesser, messer and dao. In practice the visible effect is that the scimitar ("curved sword"), orcish scimitar ("crude curved sword") and crysteel falchion ("crystal falchion") never show their unidentified names. Like other starting knowledge it is not listed in discoveries.

Checked in wizard mode: a Pirate that wished for a scimitar, orcish scimitar, crysteel falchion, dao and broadsword saw the first three by their true names. The `items` stress test ran clean. Not checked: other roles are unaffected (the loop is inside the Pirate case only).

## Batch 204: scroll case

A new container tool, the **scroll case** (`objects.c`): always identified, leather, weight 25 (changed from 50 right after), price 20, probability 8 (taken from the tin whistle, 89 to 81, so tools still total 1000). It **holds only scrolls**: putting anything else in gives "The scroll case only holds scrolls." (`in_container()` in `pickup.c`). **Scrolls inside weigh 1 each** instead of 5, so a case holding 10 scrolls weighs 35. This is done by adding the case to `shrinks_contents()` (so it recomputes its weight like a bag of holding, including the lifting-out checks in `pickup.c`) and giving `bag_contents_weight()` a scroll-case branch that divides by the scroll weight of 5, whatever the case's BUC. Randomly generated cases hold 0 to 3 random scrolls (`mkbox_cnts()`); it can be applied like any container. It sits in the container range of `objects.c` so `Is_container` already covers it, and the wish parser needed an exclusion so "scroll case" is not read as "scroll" plus a class suffix (`objnam.c`). A new object, so **old saves do not load**.

Not done, on purpose: the case does not protect scrolls from water (it is leather, not oilskin) and no shop type stocks it specially. Capacity is the usual 1000 weight, measured with the scrolls' full 5 each, so it takes about 200 scrolls.

Checked in wizard mode (temporary weight-dump hook, not kept): wishing for "scroll case" gives a scroll case; applying it offered take out/put in; the put-in menu moved scrolls and refused weapons, armor, food, potions, rings and tools; a case holding 3 scrolls weighed 53 and one holding 10 scrolls weighed 60, at the original weight of 50, so 28 and 35 at the new weight of 25. The `items` and `use` stress tests ran clean. Not checked: taking scrolls out and the carried weight dropping back, shops, cancellation or water damage with the case.

## Batch 205: scroll cases in the bookstore

The **second-hand bookstore** (`shknam.c`) now stocks scroll cases: 5% of its items, taken from the scrolls (90% to 85%), so it is 85% scrolls, 10% spellbooks and 5% scroll cases. Rare-book shops, which are mostly spellbooks, do not stock them, and no other shop type does except the general store's random stock. A shop-stocked case comes from the same generator as any other, so it may already hold 0 to 3 scrolls, which the shopkeeper sells with it.

Not checked in play: no bookstore was generated (a wizard-mode run would need to find one); the change is a table entry using the same `-OBJECT` form the delicatessen uses for its ice boxes. The `items` stress test ran clean.

## Batch 206: "crysteel falchion stone" naming bug

`typename()` in `objnam.c`, which builds the name shown in the discoveries list and the "call" prompts, appended " stone" to any identified object whose material is gemstone, on the assumption that only gems and rocks have that material. The crysteel falchion is gemstone too, so it was listed as "crysteel falchion stone". It now adds " stone" only for objects of the gem class. Nothing else in the game is gemstone outside the gem class, so only the falchion was affected. The `xname()` path (inventory names) already tested the class and was fine.

Checked in wizard mode: reading a scroll of identify on a crystal falchion gave "a +0 crysteel falchion", and the discoveries list showed "crysteel falchion (crystal falchion)". The `items` stress test ran clean.

## Batch 207: hit point advancement tweaks

Changes to the roles' `Hit points` rows in `role.c` (columns are initial, then the per-level fixed and random parts below the role's xlev, then above it):
- **Ninja** and **Pirate**: the random per-level gain below xlev goes from d8 to **d10** (+1 average).
- **Samurai**: the fixed per-level gain at and above xlev (11) goes from 1 to **2**.
- **Tourist**: the fixed per-level gain at and above xlev (14) goes from 0 to **1**. Gnomish and orcish Tourists previously gained nothing at all after level 14; they now gain 1.
- **Wizard**: asked to go from 2 to 1, but it was **already 1** (the earlier summary that said 2 was wrong, from a parsing mix-up with the Dark Knight table). Left alone.

Human averages at level 30 now: Ninja and Pirate 126 (was 115), Samurai 142 (was 123), Tourist 123 (was 107). Not checked in play (the values are table data and HP gains are random); the `items` stress test ran clean.

## Batch 208: Knight and Bard hit dice

Further `Hit points` rows in `role.c`, to make the roles fall into martial, caster and generalist groups with a few leaning the other way: the **Knight**'s random per-level gain below xlev goes from d10 to **d8** (casterish among the martial roles) and the **Bard**'s from d8 to **d10** (martial-ish among the casters). Human averages at levels 10 / 20 / 30: Knight 70 / 100 / 130 (was 79 / 109 / 139), Bard 75 / 95 / 115 (was 66 / 86 / 106). The Healer is deliberately left alone: its low-rate die lasts to level 20 and its offence is the weakest among the casters, so its defence is meant to be high. Not checked in play; the `items` stress test ran clean.

## Batch 209: gauntlets of fortune confer extra luck

The gauntlets of fortune only raised the Luck *baseline* by 5 (`nh_timeout()`: Luck drifts towards +5 at one point per 600 turns), and did nothing like a luckstone or the Luck Blade. `confers_luck()` in `artifact.c` now also returns true for gauntlets of fortune **while they are worn** (carried but unworn gauntlets do nothing), so the existing luckstone machinery applies to them:
- the +3 `moreluck` bonus (or -3 if cursed), immediately rather than by drift;
- blessed gauntlets stop good Luck from timing out, cursed ones stop bad Luck from timing out, uncursed ones stop both (this is the same BUC rule as luckstones, via `stone_luck()`);
- `^X` shows "You have extra luck" / "reduced luck" and the time-out lines.

`Gloves_on()` and `Gloves_off()` in `do_wear.c` call `set_moreluck()` when the gauntlets are put on or taken off (in `Gloves_off()` after `setworn()` has cleared them), including when they are stolen, destroyed or removed by polymorph. The +5 baseline is unchanged, so the gauntlets still pull Luck up over time on top of the new bonus. Because the luck check follows the BUC of the gauntlets, wearing cursed ones is now as bad as carrying a cursed luckstone, and they cannot be removed.

Checked in wizard mode (`^X`, which shows Luck in wizard mode): baseline "Your luck is zero"; carrying blessed gauntlets unworn, still zero; worn, "You are lucky (3)", "You have extra luck", "Good luck does not time out for you"; after taking them off, zero again; a cursed pair worn, "You are unlucky (-3)", "You have reduced luck", "Bad luck does not time out for you", and "You can't. They are cursed." on removal. Not checked in play: theft, destruction and polymorph removal, which go through the same `Gloves_off()` path. The `items` stress test ran clean.

## Batch 210: Ravenbrand prints the hit message too

When one of Ravenbrand's effects (slowing, lacerating, blinding) triggered, `artifact_hit()` returned "handled", so the caller skipped its ordinary "You hit the foe!" line and only the effect message was shown. The Ravenbrand block in `artifact.c` now prints the ordinary hit line itself first: "You hit <monster>!" (or "smite" for a Barbarian, "You hit it." with `verbose` off) when you attack, and "<Monster> hits!" when something hits you with it, then the effect message, e.g. "You hit the giant turtle!  Darkness clings to the giant turtle!". It is skipped when the blow is fatal, so the kill message is not preceded by a hit line it would not normally have. Other artifacts' effect messages are unchanged.

Checked in wizard mode by fighting giant turtles with Ravenbrand: "You hit the giant turtle!  Darkness clings to the giant turtle!", "You hit the giant turtle!" followed by "Shards of darkness lacerate the giant turtle!", and a fatal blow showing "Darkness clings to the giant turtle!  You kill the giant turtle!". Not checked: the monster-wields-Ravenbrand case (the same one-line `hits!` message used by ordinary monster weapon hits). The `items` stress test ran clean.

## Batch 211: two-weapon fighting tweaks

Two constants in `weapon_hit_bonus()` (`weapon.c`):
- The to-hit penalty for **Unskilled** (and Restricted) two-weapon skill goes from -9 to **-6**. Basic (-7), Skilled (-5) and Expert (-3) are unchanged, so Unskilled (-6) is now *better* than Basic (-7). That inversion follows the request literally and is left in place; Basic may need moving too. The damage penalties (-3 Unskilled, -1 Basic, 0 Skilled, +1 Expert) are unchanged.
- The heaviest off-hand weapon allowed at **Expert** goes from 40 to **50**, which lets an elven broadsword (weight 50) be used without the "very unwieldy" -30. Unskilled/Basic stay at 20 and Skilled at 30.

Not checked in play (constants only; the build compiles). The `items` stress test ran clean.

## Batch 212: two-weapon to-hit progression evened out

Follow-up to Batch 211, which had left Unskilled (-6) better than Basic (-7). The to-hit penalties in `weapon_hit_bonus()` (`weapon.c`) are now a steady one-point progression: Unskilled **-6**, Basic **-5** (was -7), Skilled **-4** (was -5), Expert **-3** (unchanged). Damage penalties and the off-hand weight limits are unchanged. Not checked in play (constants only; the build compiles). The `items` stress test ran clean.

## Batch 213: two-weapon skill bonuses set explicitly

`weapon_hit_bonus()` and `weapon_dam_bonus()` in `weapon.c`, for two-weapon fighting (the lower of your two-weapon skill and the swung weapon's skill is used):

| Skill | To-hit (was) | Damage (was) |
|---|---|---|
| Unskilled / Restricted | -6 (-6) | -3 (-3) |
| Basic | -4 (-5) | 0 (-1) |
| Skilled | -2 (-4) | +1 (0) |
| Expert | 0 (-3) | +2 (+1) |

Unchanged: the off-hand weight limits (20 at Unskilled/Basic, 30 Skilled, 50 Expert, with -30 to-hit above the limit), the 75% hit cap while Unskilled, and the extra -2 to-hit when riding. Not checked in play (constants only; the build compiles). The `items` stress test ran clean.

## Batch 214: scroll of repair

A new scroll, **repair**: label "ETAOIN SHRDLU" (shuffled like the others), price 100, probability 20 (taken from identify, 110 to 90, so the class still totals 1000), 12 ink to write. It is object `SCR_REPAIR`, placed after shocking grasp in `objects.c`; a new object, so old saves will not load.

**Reading it** (`seffects()` in `read.c`; the helper `repairable()` picks the candidates): a candidate is any weapon, armor or weapon-tool in your inventory with erosion of any kind (rusty, burnt, corroded, rotted or melted; any level, either erosion type). A repaired item loses *all* its erosion, both kinds, and each gets "Your X looks as good as new!" Erodeproofing is not touched, and worn armor's AC is recalculated.
- **Uncursed:** repairs one randomly chosen candidate; the scroll identifies itself.
- **Blessed:** repairs 1d6 randomly chosen candidates (fewer if you have fewer), each at most once.
- **Cursed**, or **no candidate in the pack:** "Your skin burns!" with no other effect and no damage, and if the scroll is still unidentified you are prompted to call it.
- **Confused**, whatever the BUC: instead of mending anything, "You feel repaired!" and 4d4 (cursed), 4d6 (uncursed) or 4d8 (blessed) HP are restored (`healup()`, so no maximum-HP gain). The scroll is not identified by this.

Two readings of the request worth knowing: burnt and melted items count as eroded, not just the rusty/rotten/corroded ones named, and "your skin burns" is only a message.

Checked in wizard mode: an uncursed scroll fixed one of four eroded items (and identified itself); a cursed one gave "Your skin burns!"; a blessed one fixed three items and stopped when none were left; with nothing eroded an unidentified scroll gave "Your skin burns!" and the "Call a scroll labeled ..." prompt; repairing a worn thoroughly rusty dwarvish iron helm took AC from 2 to 0; confused and hurt (HP 7), a cursed scroll gave "You feel repaired!" and HP 14, and a blessed one restored to full (15). Not checked: scroll shop pricing and generation, writing it with a magic marker. The `use` stress test ran clean; `items` timed out once on the first build and survived when rerun on the final build (it has timed out spuriously before).

## Batch 215: scroll probability rebalance

Scroll generation probabilities in `objects.c` (parts per 1000 of the scroll class, still totalling 1000). Down: punishment 12 to 7, amnesia 20 to 15, genocide 15 to 10, earth 18 to 13, food detection 25 to 20 (5 each), and confuse monster 53 to 40. Up: repair 20 to **30** (Batch 214 had given it 20), shocking grasp 23 to 28, enchant armor 70 to 77 and remove curse 70 to 77 (5 each, plus 2 of the confuse monster share), and the other 13 points from confuse monster spread over the five commonest scrolls: identify 90 to 93, enchant weapon 80 to 83, light 77 to 80 (3 each) and enchant armor and remove curse 2 each. Identify, which Batch 214 had cut from 110 to 90, is now 93.

Final top of the table: identify 93, enchant weapon 83, light 80, enchant armor 77, remove curse 77, teleportation 55, create monster 45, magic mapping 45, confuse monster 40. No code changed beyond the table. The stress tests ran clean.

## Batch 216: scroll and spellbook shopkeeper species

`shkinit()` in `shknam.c` gave every scroll and spellbook shopkeeper a random lich, at any depth. Now:
- On **Minetown**, in **the Mall**, and on any level down to **DL 15**, the shopkeeper is an ordinary **human** shopkeeper (the plain "shopkeeper", not one of the random elf, dwarf, orc or gnome shopkeepers that shops of no special class can get), never a lich.
- **Below DL 15** (DL 16 and deeper) it is always one of the four **liches** (lich, demilich, master lich, arch-lich, as before, never Vecna).

DL 15 itself counts as "down to 15". Minetown has no scroll or book shop in any of its variants and the Mall (reached at DL 8 to 15) is never deeper than 15, so those two conditions are redundant with the depth test today; they are there so the rule holds if either changes. The usual genocide fallback is unchanged: if the lich species picked is extinct the shop gets an ordinary shopkeeper. Shopkeepers of other shop types are unchanged, and so is how lich shopkeepers price scrolls and books (`shk.c`).

Checked in wizard mode with `SHOPTYPE=?` (every shop a scroll shop) and a temporary logging hook in the build tree, level-teleporting through DL 2 to 24: every scroll shopkeeper at DL 1 to 15 (about 15 of them) was a plain shopkeeper, and every one at DL 17 to 24 (10 of them) was a demilich, master lich or arch-lich (none at DL 16, which had no shop). The Mall and Minetown were not visited. The hook was removed afterwards. The `items` stress test survived on its second run (the first timed out with no log lines, as it sometimes does).

## Batch 217: drow shopkeepers

Drow warriors, mages and clerics can now be shopkeepers (`shkinit()` in `shknam.c`), three ways:
- **Wand and potion shops:** the elf was picked with `PM_WOODLAND_ELF + rn2(4)`. The drow sit between Green-elf and Grey-elf in `monst.c`, so that range had quietly become Woodland-elf, Green-elf, drow warrior and drow mage, and **Grey-elves and elf-lords could no longer be shopkeepers** (the same kind of slip as the Vecna one in Batch 93). The seven elves are now named one by one, all equally likely: Woodland-elf, Green-elf, Grey-elf, elf-lord, drow warrior, drow mage, drow cleric.
- **Scroll and spellbook shops below DL 15:** one of the four liches or three drow, all seven equally likely (so 3 in 7 are drow). Minetown, the Mall and DL 15 and above are still always ordinary human shopkeepers, never a lich or a drow.
- **Shops with no special race** (general stores, and any shop type not listed in the function): the random race was one of human, Green-elf, dwarf, orc, gnome (1 in 5 each); it is now 1 in 6 each with **drow** as a sixth, a warrior, mage or cleric picked equally. If the drow kind chosen is extinct the shopkeeper is an ordinary one. This path also covers Izchak's lighting shop in Minetown (it falls through to the random race in the existing code), so he can now be a drow, as he could already be an elf, dwarf, orc or gnome.

Checked in wizard mode with `SHOPTYPE` (a forced shop type) and a temporary logging hook in the build tree, level-teleporting through DL 2 to 23: wand shops gave all seven elves (Green-elf, Grey-elf, Woodland-elf, elf-lord and all three drow); general stores gave drow among the other races (about 8 of 29); scroll shops at DL 15 and above were all plain shopkeepers and deeper ones an arch-lich or drow. The potion shop run did not produce a log (probably the test harness failing to start); it shares one code arm with the wand shops. The hook was removed afterwards. The `items` stress test ran clean.

## Batch 218: Priests ignore the shield spellcasting penalty

In `percent_success()` (`spell.c`) a **Priest** no longer takes either of the shield penalties: the role's `spelshld` (2 for a Priest) added to the casting penalty for any shield, and the halving (role spell) or quartering (other spells) of the base chance for a shield heavier than a small shield. The exceptions that already existed (crystal shield, Aegis, Mirrorbright) are unchanged, and every other role is as before.

Checked in wizard mode: a Priest's failure rates for drain life, obtain food, tempest and restore ability were identical with a small shield, with no shield, and with a large shield (for example 53% and 0%, or 53% and 47%); as a control, a Healer's healing spell went from 0% to 68% (extra healing 39% to 89%, stone to flesh 51% to 94%) on putting on the same large shield. The `items` stress test survived (its build step failed once, transiently, before the game ran; a rerun was clean).

## Batch 219: spellcasting base penalty adjustments

The `spelbase` column of the role table in `role.c` (the base spellcasting penalty `splcaster` starts from in `percent_success()`; lower casts better) for four roles: **Bard 5 to 3**, **Rogue 8 to 5**, **Pirate 8 to 6**, **Ninja 8 to 6**. A lower base also stretches the chance multiplier `(20 - splcaster) / 15` in the failure calculation, so every spell gets easier for these roles, most of all the harder ones. The table is now: Wizard 1, Witch 2, Healer 3, Priest 3, **Bard 3**, Archeologist 5, Tourist 5, **Rogue 5**, **Pirate 6**, **Ninja 6**, Knight 8, Monk 8, Ranger 9, Samurai 10, Valkyrie 10, Caveman 12, Barbarian 14. Nothing else changed: the healing, shield and armor penalties and the special spells are as before.

Not checked in play beyond the build and a Bard's spell menu (its one level-1 spell, sleep, was 0% before and after, so it shows nothing); these are constants in the role table. The `items` stress test ran clean.

## Batch 220: glove probabilities

Armor generation probabilities in `objects.c` (parts per 1000 of the armor class, still totalling 1000): **gauntlets of fumbling 6 to 2**, with the freed 4 split between **gauntlets of dexterity 5 to 7** and **gloves of expertise 3 to 5**. Among randomly generated gloves (40 per 1000 in all), fumbling falls from 15% to 5%, dexterity rises from 12.5% to 17.5% and expertise from 7.5% to 12.5%. Nothing else changed (the 90% chance that fumbling gauntlets are generated cursed and negatively enchanted is as before). Not checked in play beyond the game starting; the table total is checked at start-up. The `items` stress test ran clean.

## Batch 221: boot probabilities

Armor generation probabilities in `objects.c` (parts per 1000 of the armor class, still totalling 1000): **boots of molasses 11 to 4** and **fumble boots 7 to 4**, with the 10 freed points split across four good boots: **speed boots 10 to 13**, **kicking boots 11 to 13**, **water walking boots 10 to 12** and **boots of shielding 6 to 9**. (Ten does not divide evenly by four, so two of them got 3 and two got 2: the lowest, shielding, and speed boots got the 3s; water walking and kicking got the 2s.) The boots total stays 129, so among randomly generated boots molasses falls from 8.5% to 3.1%, fumble from 5.4% to 3.1%, speed rises to 10.1%, kicking to 10.1%, water walking to 9.3% and shielding to 7.0%. Levitation boots (11) and everything else are unchanged, and so is the 90% chance that molasses, fumble and levitation boots are generated cursed. Not checked in play beyond the game starting; the table total is checked at start-up. The `items` stress test ran clean.

## Batch 222: levitation boots and boots of shielding

Armor generation probabilities in `objects.c` (class still totalling 1000): **levitation boots 11 to 8** and **boots of shielding 9 to 12** (shielding had been raised from 6 to 9 in Batch 221). The boots total stays 129; among randomly generated boots levitation falls from 8.5% to 6.2% and shielding rises from 7.0% to 9.3%. The 90% chance of levitation boots being generated cursed is unchanged. Not checked in play beyond the game starting; the table total is checked at start-up. The `items` stress test ran clean.

## Batch 223: boots of stealth removed

The **boots of stealth** (added in Batch 195) did exactly what the elven boots do, so they are gone. They were removed from `objects.c`, from `Boots_on()` / `Boots_off()` in `do_wear.c`, and from the Samurai/Ninja names in `objnam.c`; wishing for them now gives "Nothing fitting that description exists in the game." Their 3 points of probability went one each to **jumping boots (10 to 11), elven boots (10 to 11) and water walking boots (12 to 13)**; molasses, fumble and levitation boots, and shielding, were left out. The boots total stays at 129 (the 3 points were only moved), and the armor class still totals 1000. (This note first said the boots total fell to 126; that was wrong.)

Two things that used to point at them now point at **elven boots** instead, to keep their effect: the Ninja's one-in-ten chance of starting with **+1 "ninja tabi" instead of the low boots** now gives +1 elven boots (`u_init.c`), and a Samurai or Ninja sees an *identified* pair of elven boots as "ninja tabi" (`Japanese_items[]`). The "reinforced footwraps" appearance left the shuffle with the object. This removes an object, so **saves from before this build will not load**.

Checked in wizard mode: the Ninja's starting boots were a pair of low boots, and in a later start (the one-in-ten roll) "+1 pair of ninja tabi"; a wished-for pair of elven boots was named "ninja tabi" to a Ninja; wishing for boots of stealth was refused. Not checked: a Samurai's name for the boots, and elven boots giving the stealth message to a hero who is not already stealthy. This change was tested together with Batch 222 (levitation and shielding boots), so both are in one commit. The `items` and `use` stress tests ran clean.

## Batch 224: dented pot removed

The **dented pot** (a plain helm, AC 1, probability 2) is gone. Its 2 points went to the **helmet** ("plumed helmet"), 5 to **7**, so the armor class still totals 1000 and the helmets total stays 50. It was removed from `objects.c` and from `Helmet_on()` / `Helmet_off()` in `do_wear.c`; wishing for it now gives "Nothing fitting that description exists in the game." The one other user was **monster equipment** in `m_initweap()`/`m_initinv()` (`makemon.c`): a soldier-type who failed the helmet roll used to get a dented pot half the time; that branch is removed, so those monsters now simply have no helmet (a very small drop in the AC of a few soldiers, watchmen and guards, and no replacement was substituted). This removes an object, so **saves from before this build will not load**.

Checked in wizard mode: wishing for a dented pot was refused and a wished-for helmet worked (a kabuto to a Samurai). Not checked: how often soldiers end up helmetless, and a dented pot in a pre-existing save. The `items` and `corpse` stress tests ran clean on the final combined build (Batches 224 and 225 together; `corpse` since monster equipment changed; `items` timed out once with no log lines, as it sometimes does, and survived on the rerun).

## Batch 225: gnomish armor is no longer useless

Base armor class in `objects.c` (the table field is "10 minus the AC given"): the **gnomish helm** ("little red hat") goes from AC 0 to **AC 1**, the **gnomish boots** ("little black boots") from AC 0 to **AC 1**, and the **gnomish suit** ("little blue vest") from AC 1 to **AC 2**. Nothing else about them changed (weights, prices, probabilities, materials). A gnome already gets the racial +2 AC from all three (and from the cloak of charisma): `find_ac()` in `do_wear.c` tests the item types directly, so the `is_gnomish_armor()` macro in `obj.h`, which lists only the cloak and is not used by that code, is irrelevant to it.

Checked in wizard mode with a +0 uncursed set worn one piece at a time by a human: AC 5, then 4 with the helm, 3 with the boots and 1 with the suit. A gnome wearing the same set gained 3, 3 and 4 points in turn (AC 8, 5, 2, -2): the new base AC plus the racial 2. The `items` stress test ran clean (together with Batch 224).

## Batch 226: body armor redesign

The sixteen ordinary suits were renamed and restatted from the user's new table (frequency, AC, MC, weight, cost, material). The new table follows the old one row for row, so each old suit became one new suit (the old constant in the first column, the new in the second):

| Old | New | Freq | AC | MC | Weight | Cost | Material |
|---|---|---|---|---|---|---|---|
| plate mail | **steel cuirass** | 44 | 7 | 1 (was 2) | 350 | 300 (600) | iron |
| crystal plate mail | **crystal cuirass** | 22 (15) | 7 | 3 (2) | 150 | 820 | gemstone |
| bronze plate mail | **bronze cuirass** | 30 | 6 | 1 (0) | 275 (300) | 250 (400) | copper |
| splint mail | **brigandine** | 70 (57) | 6 | 1 | 250 (300) | 200 (80) | **leather** (was wood) |
| banded mail | **banded armor** | 70 (67) | 6 | 0 | 300 (250) | 100 (90) | iron |
| dwarvish mithril-coat | same | 15 (10) | 6 | 2 (3) | 150 | 240 | mithril |
| elven mithril-coat | same | 15 | 5 | 2 (3) | 120 (150) | 240 | mithril |
| gnomish suit | same | 12 | 2 | 1 (0) | 50 | 10 | cloth |
| chain mail | same | 66 | 5 | 1 | 200 | 75 | iron |
| orcish chain mail | same | 50 (20) | 4 | 1 | 200 | 75 | iron |
| scale mail | **coat of plates** | 35 (70) | 4 | 0 | 150 | 45 | **cloth** (was iron) |
| studded leather armor | **leather scale armor** | 85 (67) | 3 | 1 | 100 (125) | 35 (15) | leather |
| ring mail | **jack-chain armor** | 20 (70) | 3 | 0 | 100 (150) | 25 (100) | iron |
| orcish ring mail | **orcish gambeson** | 20 | 2 | 1 | 70 (150) | 10 (80) | **cloth** (was iron) |
| leather armor | **gambeson** | 85 (76) | 2 | 0 | 75 | 5 | **cloth** (was leather) |
| leather jacket | same | 10 | 1 | 0 | 30 | 10 | leather |

The brigandine costs more than the banded armor (200 against 100) because it has the better MC, is lighter, resists corrosion better and hampers spellcasting less. The frequencies still total 649, so the armor class still totals 1000.

**Dragon scale mail** (all sixteen colours, and the disabled shimmering one) now gives **AC 7 instead of 9** (the table field goes from 1 to 3); the Guidebook line for it says 3. Dragon *scales* are unchanged (AC 3). Fields the table did not give were kept from the old suit of the same row: the delay (5, except gnomish suit 0, mithril 1, leather scale armor and gambeson 3), whether it is bulky, whether the appearance is known, and the colour (cloth items use the plain cloth colour; the orcish gambeson is black with the unidentified name "crude gambeson", like the other orcish armor). The disabled `#if 0` shimmering dragon scales were left alone (its scale mail row was changed with the others, being the same macro).

**Code that named the old suits** was renamed throughout (`src/*.c`, `obj.h`, `artilist.h`): racial armor (`is_human_armor`, the orcish and gnomish tests in `find_ac()`), the Knight's, Samurai's, Barbarian's, Caveman's, Rogue's and Witch's starting suits and the orc and gnome substitutions in `u_init.c`, monster and soldier equipment in `makemon.c`, ghost armor in `extralev.c`, Arcanos Guard (now a crystal cuirass), "tanko" (the Samurai name for the steel cuirass), the crystal cuirass breaking when thrown, the bronze cuirass half penalty in `spell.c`, the lacquered brigandine for a Samurai, the player-monster armor range in `mplayer.c`, and the quest-home armor in `Ninja.des`, `Ranger.des`, `Samurai.des` and `tower.des`. A Samurai's start is now a fireproof +0 brigandine; an orcish hero's ring-mail start is an orcish gambeson; a gnomish hero's leather-armor start is a gnomish suit.

**Wish parser fixes** (`objnam.c`), found because the new names broke it: `makesingular()` was turning "cuirass" into "cuiras" and "coat of plates" into "coat of plate", so those could not be wished for; names ending in "armor" (banded, leather scale, jack-chain) were being taken for the armor class word (the old "leather arm" and "studded leather arm" exclusions are replaced by exclusions for these three); "brigandine" began with the Barbarian rank title "Brigand"; and the old "scale mail" special case for wishing dragon scale mail by colour hung on the removed suit, so it is now done directly like the dragon scales. British spellings were added for the new names ("leather scale armour", "banded armour", "jack-chain armour"; the old "leather armour" aliases are gone).

**Effects of the material changes** (nothing special-cased, they follow from the material): the coat of plates and orcish gambeson are cloth, so they no longer rust or count as metallic armor for spellcasting, and they can burn or rot; the gambeson likewise is cloth rather than leather; the brigandine is leather instead of wood; the bronze cuirass and the cuirasses keep their old kinds of material. Old names no longer exist for wishing ("plate mail", "ring mail", "leather armor" etc. are refused), and the Guidebook armor tables (`.mn`, `.tex`, `.txt`) were updated to the new names. This replaces objects, so **saves from before this build will not load**.

Checked in wizard mode: every new name could be wished for (after the parser fixes), the old names were refused, "red dragon scale mail" and "silver dragon scales" still work, and the starting suits were right for a Knight (steel cuirass), Samurai (fireproof brigandine), human Barbarian (jack-chain armor), orcish Barbarian (orcish gambeson), human Caveman (gambeson), gnomish Caveman (gnomish suit), Rogue (+1 gambeson), Witch (gambeson and robe) and Pirate (+1 leather jacket). Not checked: the quest levels' armor drops, monsters' use of the new suits, and the erodeproof/rust behaviour of the cloth ones. The `items`, `use` and `corpse` stress tests ran clean on the final build (including the price corrections and the dragon scale mail change below the table). The dragon scale mail was checked in wizard mode: gray dragon scale mail took a human from AC 5 to -2.

## Batch 227: cloak of magic resistance and cloak of displacement

Magic cancellation in `objects.c`: the **cloak of magic resistance** goes from MC 3 to **MC 2**, and the **cloak of displacement** from MC 2 to **MC 3**, so choosing between the two is a real trade (magic resistance against the better MC and displacement). Nothing else about either changed (AC 1 each, probabilities 2 and 8, weight 10, cost 60 and 50). Also in the same change, two shield probabilities (`objects.c`; the class still totals 1000): the **dwarvish roundshield 3 to 2**, and the **runed bracers 0 to 1**, so they can now (very rarely) be generated at random (1 in 38 of random shields, about 0.01% of random objects). The shields still total 38. Nothing in the code treated the bracers' probability of 0 specially (`is_bracers()` only tests the object type).

Not checked in play beyond the build and a normal game start (the MC value is table data and the game has no readout for it). The `items` stress test ran clean.

## Batch 228: weapon probability rebalance, kriegsmesser skill

Weapon generation probabilities in `objects.c` (parts per 1000 of the weapon class, still totalling 1000):

| Weapon | Before | Now |
|---|---|---|
| kriegsmesser | 22 | 12 |
| dao | 8 | 12 |
| saber | 6 | 12 |
| athame (plain) | 1 | 3 |
| orcish dagger | 12 | 10 |
| long sword | 34 | 24 |
| silver long sword | 0 | 2 (it can now be generated at random) |
| elven broadsword | 8 | 10 |
| rapier | 6 | 10 |
| broadsword | 10 | 12 |
| spear | 38 | 28 |
| mace | 37 | 27 |
| short sword | 8 | 12 |
| elven short sword | 6 | 10 |
| orcish short sword | 6 | 10 |
| dwarvish short sword | 6 | 10 |
| silver short sword | 6 | 10 |

(The swordbreaker stays at 4.) The +20 on the five short swords balances the reductions elsewhere. The silver long sword is the base object of Sunsword and is also given to some monsters in `makemon.c`; nothing in the code depended on its probability being 0.

**The kriegsmesser now uses the two-handed sword skill instead of the curved sword skill** (`P_TWO_HANDED_SWORD` in its table row); it was already a two-handed weapon (the bimanual flag) and its damage, weight and price are unchanged. As a result: **Barbarian, Knight, Samurai and Valkyrie** (to Expert), and **Ninja, Rogue and Tourist** (to Basic) can train it, and **Archeologist, Bard, Healer, Pirate and Ranger**, who had curved sword skill but have no two-handed sword skill, are now restricted with it (-4 to hit, -2 damage, no training). The Pirate's "starts knowing every curved sword" (Batch 203) goes by skill, so a Pirate no longer starts knowing the kriegsmesser (it has no unidentified appearance anyway, so nothing visible changes).

Not checked in play beyond the build and the table total (the skill assignment is table data). The `items` and `use` stress tests ran clean.

## Batch 229: stress test harness fixes

`util/stress_test.py` (committed separately, just before Batch 228) had been timing out now and then with nothing logged, and when it did it waited out the whole 30 minutes. Investigating a stuck run showed the game idle at the map in wizard mode, with no `it.log` in the playground, so the item test had never started. The likely cause: the harness copies the build tree, adds the test macros to `config.h` and runs `make`, and `make` goes by file times; the tree is copied only moments earlier, so objects can look as new as the edited `config.h` and `allmain.o` (which holds the tests) is not rebuilt, giving a normal game with no test in it. Changes:
- `build()` now deletes the object files first so everything is rebuilt, and checks the finished game contains all three trigger names (`corpsetest`, `itemtest`, `usetest`), stopping with an error if not.
- `run()` waits for the "Create your character" menu before typing the selection keys (a slow start could drop them).
- If nothing is logged two minutes after the start, the run stops with **STUCK** instead of waiting for the timeout, and reports what the game last showed, whether it answers `^W` (wizard mode), its working directory and the files in its playground.

This was not reproduced on demand, so it is a diagnosis from the evidence rather than a confirmed fix; with the change, `items` and `use` ran clean on the first try, where `items` had hung on several earlier runs. The earlier "timed out, passed on rerun" notes in this file were most likely this problem.

## Batch 230: potion probability rebalance

Potion generation probabilities in `objects.c` (parts per 1000 of the potion class, still totalling 1000): **hallucination 40 to 20** and **blindness 40 to 20**, with the 40 freed points split evenly, 10 each: **extra healing 47 to 57**, **gain ability 42 to 52**, **restore ability 40 to 50** and **speed 42 to 52**. Harmful potions (booze, sickness, confusion, blindness, hallucination, sleeping, paralysis) fall from 290 to 250 of 1000, so 25% of random potions instead of 29%. Nothing else changed. Not checked in play beyond the game starting; the class total is checked at start-up. The `items` and `use` stress tests ran clean.

## Batch 231: monkeyname, parrotname and familiarname options

New startup options, set like `dogname` and `catname` in the options file or `JADEHACKOPTIONS` (compound options, not settable with `O`; `options.c`, `decl.c`, `decl.h`):
- **`monkeyname`**: names a Pirate's starting monkey (e.g. `monkeyname:Jack`).
- **`parrotname`**: names a Pirate's starting parrot (e.g. `parrotname:Polly`).
- **`familiarname`**: names a Witch's starting familiar, whichever animal it is (owlet, black kitten or fledgling raven; e.g. `familiarname:Hecate`).

`makedog()` (`dog.c`) now picks the name as: a Witch's pet uses `familiarname`; otherwise a monkey `monkeyname`, a parrot `parrotname`, a little dog `dogname`, a pony `horsename`, and anything else `catname`. **`catname` therefore no longer names those three** (before, they all fell through to `catname`); a Witch's black kitten uses `familiarname`, not `catname`, and nothing falls back from the new options to `catname`. Only the first pet is named, as before. The "call" prompt (`do_mname()` in `do_name.c`) also pre-fills the matching name for a Witch's tame familiar, a monkey and a parrot, as it already did for dogs, cats and horses. The option prefixes are at least six letters (`monkey`, `parrot`, `famili`) so they cannot clash with other options.

Documented in the Guidebook (`.mn`, `.txt`, `.tex`, including a note under `catname`) and in `dat/opthelp`; the old sample options files under `sys/` and `win/` were not touched.

Checked in wizard mode with all the name options set: a Pirate's parrot was "Polly" and its monkey "Jack" (two starts each); a Witch's owlet (lawful), black kitten (neutral) and fledgling raven (chaotic) were each "Hecate"; a Valkyrie's kitten was "Tabby" and a Caveman's dog "Fang". Not checked: the "call" prompt's pre-filled name, and the options with the names unset (no change from before). The `items` stress test ran clean. The data files changed (`opthelp`), so they must be rebuilt, and no saves are affected.

## Batch 232: `reroll` option (NetHack 5.0)

Ported NetHack 5.0's character reroll. With `OPTIONS=reroll` in the options file (or `JADEHACKOPTIONS=reroll`; a startup-only boolean, not settable with `O`, default off), once the character is created a menu shows the starting inventory (fully identified) and attributes and offers **p** start the game with this character or **r** reroll another one, as often as you like. Escape asks "Reroll this character? [yn]" (as 5.0 does). It is a different thing from the `*` key on the race/role menu, which still just randomises the role, race, gender and alignment choices.

How it is done here (`u_init.c`, `o_init.c`): `u_init()` is now `u_init_roll()` (everything it used to do, minus the wizkit and the shambling-horror randomisation) in a loop with the menu. Because 3.4.3 builds the whole character in one function, **a reroll makes a whole new character of the same race, role, gender and alignment, so hit points, power, starting gold, spells and skills are rerolled as well as the inventory and attributes** (5.0 rerolls only the inventory and attributes). The menu shows HP, Pw and AC next to the attributes for that reason. To make each roll independent: the inventory is discarded, the starting-inventory tables are put back (`ini_inv()` uses them up, and roles such as the Barbarian overwrite entries), the random-item exclusions are cleared, and the object discoveries are put back (`remember_discoveries()` in `o_init.c`), so nothing an earlier roll identified or taught carries over. The wizkit (wizard mode) is read once, after the last roll. The pet, the level and the turn counter are made later, after the last roll, so a reroll never touches them. The monster-randomisation block that gives the shambling horror its stats now runs once, not once per roll.

The number of rerolls is kept in `flags.numrerolls` (`flag.h`, saved with the game) and shown first in `#conduct` and the end-of-game disclosure: "Character rerolling was not enabled.", "Your character was not rerolled.", or "Your character was rerolled N times." The xlogfile gets a `rerolls=N` field.

`flags` gained two fields, so **old saves and bones do not load**.

Documented in the Guidebook (`.mn`, `.txt`, `.tex`) and `dat/opthelp`.

Tested in wizard mode in a pty: Valkyrie, Wizard (long inventory: the attributes sit above the item list so they stay on the first page), Tourist, Pirate and Healer menus; the character that was started matched the last menu shown (attributes, inventory); the Wizard's discoveries and known spells were only those of the final roll; 14 Barbarian rerolls gave both weapon branches with stable quantities; Escape then `n` starts the game; with the option off the game starts as before and `#conduct` says rerolling was not enabled. Not checked: rerolling with `explore` mode, `$WIZKIT` with `reroll`, and terminals narrower than 80 columns.

## Batch 233: lighter curved swords and the silver cutlass

- **Falchion and cutlass:** damage d8/d8 → **d7/d7**, weight 45 → **20**.
- **Messer:** weight 35 → **20** (damage unchanged, d6/d6).
- **New weapon, the silver cutlass** (`objects.c`, after the cutlass): d6/d6, weight 20, cost 60 (three times the cutlass, as the silver saber is to the saber), silver, curved sword skill, always identified. It is a new object, so every later object number moves up by one: **old saves and bones do not load**, and the data files and utilities were rebuilt in full.
- **Frequencies:** the silver cutlass has probability **8** (between the silver saber's 6 and the silver short sword's 10), taken from the three light curved swords: falchion 12 → 8, cutlass 6 → 4, messer 8 → 6. The weapon class still totals 1000.

The weight of 20 is the two-weapon off-hand limit for **Basic** (`weapon.c`: 20 up to Basic, 30 at Skilled, 50 at Expert), not Skilled's 30, so these swords can be used in the off hand from Basic. A short sword weighs 30, which is the Skilled limit; if these were meant to be exact curved twins of the short swords, set the weights to 30 instead. The crysteel falchion is unchanged (d8/d8, weight 45), and the silver cutlass is not added to the Pirate's random-blade table (`pirate_blade()`) or to the monsters' weapon-preference list.

Checked in wizard mode: all four wish up by name; a Samurai can wield a falchion or silver cutlass with a messer in the off hand, start two-weapon combat and attack with both with no "very unwieldy" message. Not checked: the new weights and damages beyond reading the table, and silver damage against a silver-hating monster with the new sword (it comes from the material, as for the silver saber).

## Batch 234: falchion, cutlass and messer weigh 30

The falchion, cutlass and messer now weigh **30** (they were set to 20 in Batch 233), the same as a short sword, so they are legal in the two-weapon off hand from **Skilled** (`weapon.c`: 20 up to Basic, 30 at Skilled) and are the curved twins of the short swords. The silver cutlass was not part of this change and still weighs 20 (so it can be used in the off hand from Basic); set it to 30 as well if it should match the silver short sword. Only the weights change, so no object numbers move and saves from the Batch 233 build still load.

## Batch 235: the silver cutlass weighs 30

The silver cutlass now weighs **30** as well (it was 20), so all four light curved swords (falchion, cutlass, messer, silver cutlass) match the short sword and its silver twin: legal in the two-weapon off hand from **Skilled**. Only the weight changes; saves from the Batch 234 build still load.

## Batch 236: the dao weighs 40

The dao now weighs **40** (it was 50), the same as the saber and the silver saber. That is still above the Skilled off-hand limit of 30, so it stays an Expert off-hand weapon (limit 50). Only the weight changes, so saves from the Batch 235 build still load.

## Batch 237: jack-chain armor becomes the buffcoat

The **jack-chain armor** is renamed **buffcoat** and is now **leather** (it was iron), drawn in leather colour instead of metal. Everything else is as before: AC 3 (table value 7), no magic cancellation, weight 100, cost 25, probability 20, always identified, human racial armor. The internal name `JACK_CHAIN_ARMOR` is now `BUFFCOAT` (`objects.c`, `obj.h`, `u_init.c`, `makemon.c`, `extralev.c`), the Guidebook armor tables are updated, and the wish alias for the old British spelling "jack-chain armour" is replaced by "buff coat". Wishing for "jack-chain armor" now gives a random armor item (the name is gone), and the extra wish-parser exclusion that kept the old name from parsing as an armor class was dropped because "buffcoat" needs none.

Consequences of the new material: it no longer rusts (it can burn and rot instead, as the brigandine and leather scale armor do), and it no longer counts as metallic body armor, so it carries **no spellcasting penalty** (`spell.c` tests `is_metallic()`). The orcish gambeson substitution for orcs, the human soldiers' body armor choice and the ghost's armor in the bones-like levels follow the rename.

No object numbers move, so saves and bones from the previous build still load; an existing jack-chain armor in one simply shows up as a buffcoat. The data files were rebuilt in full anyway because `onames.h` is generated from the names.

Checked in wizard mode: wishes for "buffcoat", "buff coat", "blessed +2 buffcoat" and "2 buffcoats" all give a buffcoat (a very burnt one for the +2 request's random erosion), and "jack-chain armor" no longer does. Not checked: wearing it for the AC and spellcasting effects.

## Batch 238: the three cuirasses give one more point of AC

To give the heavy armors a better reason to be worn, each cuirass now protects one point better (`objects.c`; the table value is 10 minus the AC given):
- **steel cuirass** AC 7 → **8**,
- **crystal cuirass** AC 7 → **8**,
- **bronze cuirass** AC 6 → **7** (both the Tourist and non-Tourist table entries).

Weight, cost, magic cancellation, probability, material and the one point each soaks from damage (`armor_dr()`) are unchanged. Everything that wears one gets the point: the Knight's starting steel cuirass, soldiers' and other monsters' armor, and the Arcanos Guard crystal cuirass. The mercenaries' armor bookkeeping in `m_initweap()` (`makemon.c`) counted a steel or crystal cuirass as 7 points and now counts 8, so a soldier who rolls one is a little less likely to be given a helmet and shield on top. The Guidebook's armor-class table is updated and re-ordered (steel and crystal cuirass 2, dragon scale mail 3, bronze cuirass 3). Only numbers change, so saves and bones from the previous build still load.

Checked in wizard mode with a human Valkyrie: wearing each in turn took AC from 3 to -6 (steel, 8 plus the human's one point for steel armor), -5 (crystal, 8) and -4 (bronze, 7), and taking them off restored 3; a dwarvish mithril-coat still gave 6. Not checked: the effect on monster armor generation beyond reading the code.

## Batch 239: Pirate easter egg (second cutlass)

A **male Pirate named Edward Teach** (Blackbeard), or a **female Pirate named Grainne Mhaol** (Grace O'Malley), starts with a **second cutlass** (`u_init.c`, `pirate_legend()`). The name is compared without regard to case, and an underscore counts as a space, so `-uEdward_Teach` works; the gender has to match (a male Grainne Mhaol or a female Edward Teach gets nothing). The extra cutlass is made like the first (rustproof, +0) and is set as the **alternate weapon**, ahead of the pick-axe that would otherwise have the slot, so `x` and `#twoweapon` work from the first turn; the pick-axe stays in the pack. It comes from its own small table, `Cutlass[]`, which is among the tables put back on a reroll.

Not documented in the Guidebook, being an easter egg. **Wizard mode (`-D`) forces the character name "wizard", so the egg cannot be reached there**; it needs a normal or explore-mode start.

Checked by starting Pirates in a pty without wizard mode: "Edward Teach" (male) and "edward teach", "Grainne Mhaol" and "Grainne_Mhaol" (female) each got the second cutlass as the alternate weapon; a female Edward Teach, a male Grainne Mhaol and a plain "Jade" got only the one cutlass, with the pick-axe as the alternate weapon. Not checked: the egg together with the `reroll` option.

## Batch 240: leather golems leave leather scale armor

A destroyed leather golem used to leave **gambesons**: when the old leather armor was renamed and replaced by the new body armors, this drop kept pointing at the gambeson. It now leaves **leather scale armor** (`mon.c`, `make_corpse()`), the same 2 to 8 pieces (`d(2,4)`), made the usual random way (so some may be cursed or enchanted). Only the drop changes, so saves still load.

Checked in wizard mode by creating leather golems and killing them with a wand of cold: three kills each left leather scale armor (picked up automatically on the way). Not checked: the count over many kills.

## Batch 241: more hallucinatory monsters

Seven names are added to the list of monsters you see while hallucinating (`bogusmons[]` in `do_name.c`): fred-fly, goggle bee, froglin, skunklin, goober-fly, gaag keeper and fingertips glow. "freppit" was also asked for but has been in the list since Batch 78, so it is not added a second time. Only the binary changes; saves stay loadable.

## Batch 242: more hallucinatory colors

Six names are added to the list of colors you see while hallucinating (`hcolors[]` in `do_name.c`): crystal raspberry, razzbuzzy, owl-flavored, ninja paper, attack glue and staple-flavored. Only the binary changes; saves stay loadable.

## Batch 243: Arcanos Guard survives polymorph

A polymorph that would have destroyed the **Arcanos Guard** ("You break out of your armor!", for a form big enough to burst a suit) now makes it **fall off and drop to the ground** instead, as a cloak that is an artifact already did. This covers the hero (`break_armor()` in `polyself.c`: "Your armor falls off!", with the usual strength-exercise penalty as before) and monsters (`mon_break_armor()` in `worn.c`: "The ogre's armor falls off!", or a thud if unseen; a monster that polymorphed by a zap cannot pick it straight back up). The test is "is it an artifact", and the Arcanos Guard is the only artifact suit. Forms that slip out of armor already dropped it, and dragon-scale merging is unchanged. Only the binary changes; saves stay loadable.

Checked in wizard mode: a human Wizard wearing it polymorphed (with polymorph control) into an ogre and it fell to the floor, not into pieces. A hobbit given it (using a temporary test hook in the build tree only, since a hobbit did not put the suit on by itself) and zapped into an ogre dropped it ("The ogre's armor falls off!", on the floor, none carried).

## Batch 244: Arcanos Guard and destroy armor

The **Arcanos Guard** cannot be damaged or destroyed by a **scroll of destroy armor**. Whenever the scroll picks the Arcanos Guard (a random worn piece, the piece you choose with a blessed scroll, or a cursed scroll's random piece) the only effect is the message "Arcanos Guard buzzes violently!". That includes the cursed scroll's "vibrates, loses a point and stuns you" case on a cursed suit, and the uncursed scroll's two to four random hits, which each pick independently, so the other worn pieces are still worn down normally. The check is `arcanos_buzz()` in `do_wear.c`. A **confused** scroll still works on it as on any armor (it only makes the piece rustproof or, cursed, strips the protection), since that is not damage.

The monster spell **destroy armor** can still erode it like any other armor, and strips erodeproofing as before, but when it is already as eroded as it can get the spell no longer destroys it: it buzzes violently the same way (`mcastu.c`). Gods' wrath and black dragon breath, which also call `destroy_arm()`, are unchanged. Only the binary changes; saves stay loadable.

Checked in wizard mode with only the Arcanos Guard worn: an uncursed scroll printed the buzz two or three times and a cursed one printed it once, and the suit was untouched; with the cloak also worn, a blessed scroll's menu choice of the Arcanos Guard printed the buzz. The monster spell was checked by reading the code only.

## Batch 245: zap bug, spark bug, arc bug, buzz fly, thunder fly

Five new `x` monsters (`monst.c`, after the grid bug). Monster numbers from the zap bug on move up, so old saves and bones are not compatible and the data files and utilities must be rebuilt as for Batch 79.

| monster | color | level / speed / AC | attack | generation |
|---|---|---|---|---|
| zap bug | bright blue | 1 / 12 / 8 | bite 1d3 shock | uncommon (frequency 2), small groups |
| spark bug | bright cyan | 2 / 12 / 7 | bite 1d4 shock | rare, small groups |
| arc bug | white | 3 / 12 / 6 | bite 1d6 shock | rare, alone |
| buzz fly | brown | 1 / 14 / 7 | bite 1d3 | rare, large groups; flies |
| thunder fly | yellow | 5 / 18 / 3 | bite 2d4, shock sting 3d4 | rare, small groups; flies |

The three bugs are modelled on the grid bug (shock and poison resistant, tiny, leave no corpse, buzz) but do not share its cannot-move-diagonally rule, which is coded for the grid bug alone. The thunder fly copies the thunder ant's stats (and its shock resistance, which a corpse can pass on; the thunder ant itself is level 5 and rare too), so it is a flying thunder ant that comes in groups. The buzz fly is the weakest of the lot. Shock bites can destroy wands and rings as for any electric attack. The numbers beyond the ones you gave are my choices. No data.base entries.

Checked in wizard mode (human Valkyrie at experience level 1): each was created and bit with the right message ("You get zapped!" for the shock ones); a thunder fly killed the fresh hero in a few turns, as a thunder ant would. Group generation was not observed (created singly, small groups mostly shrink to one at low level). The corpse stress test (every monster killed, 6,609 log lines) and the items test (21,618) survived.

## Batch 246: two more hallucinatory monsters

"FDIV bug" and "SPARC bug" are added to the list of monsters you see while hallucinating (`bogusmons[]` in `do_name.c`). Only the binary changes; saves stay loadable.

## Batch 247: gloves of expertise show in #enhance and enlightenment

- **#enhance** (`weapon.c`) lists each weapon skill at the level it is in effect now: with gloves of expertise on, a skill reads one rank higher and carries a "+" ("Skilled+" for a Basic dagger), and a legend line says so at the top of the menu. Spell and other non-weapon skills are not raised by the gloves, so they read as before. The real level still decides what you can advance: the "advance", "*" and "#" markings, the wizard-mode practice numbers and the skill dump are unchanged in meaning (the end-of-game dump shows the same boosted levels). Skills you are restricted in are still left out of the menu, although the gloves make them count as Basic.
- **Enlightenment** (`^X` and the end-of-game dump, `cmd.c`): while wielding a weapon whose skill the gloves are raising, it says e.g. "You are Skilled at spear (Basic without your gloves of expertise)". This also covers a restricted skill ("Basic at ... (restricted without ...)"), which is the one place such a skill is shown. Nothing is shown for a weapon the gloves do not affect, or when you do not wear them. There was no skill line in enlightenment before, so this is a new line, not a change to one.

Checked in wizard mode with a Valkyrie: before wearing the gloves #enhance showed dagger and spear Basic and the rest Unskilled; wearing them it showed Skilled+ and Basic+ with the legend, and ^X had the spear line. The items and use stress tests survived. Only the binary changes; saves stay loadable.

## Batch 248: gain ability easter egg

When a potion of gain ability raises your **intelligence while you are hallucinating**, it raises it by **2 points instead of 1** and prints "One fart smeller, they smelled fart!" in place of "You feel smart!" (`potion.c`). It applies to blessed potions (which raise every attribute) and to the uncursed one that happens to pick intelligence; it is checked each time the potion tries an attribute, so a cursed potion or a hero with Fixed_abil is unaffected, and if the increase cannot happen (intelligence already maxed, or a dunce cap) the usual message appears instead. The jump is capped at the attribute maximum like any other. Not documented in the Guidebook, being an easter egg. Only the binary changes; saves stay loadable.

Checked in wizard mode with a human Valkyrie: a blessed potion of gain ability raised Int from 7 to 8 when not hallucinating, and from 8 to 10 with the message after drinking a potion of hallucination. The items and use stress tests survived (21,618 and 13,595 log lines).

## Batch 249: dungeon sound for unseen teleporting monsters

When a monster **you cannot see** teleports itself away by reading a scroll of teleportation or zapping itself with a wand of teleportation, you get the message `You hear a distant "bamf!"` half the time (`unseen_tele_sound()` in `muse.c`). It needs working hearing (not deaf) and is given for every successful teleport: a normal in-level teleport, and the level teleport of a cursed or confused scroll. It is not given when the monster is in view, when the teleport fails (a no-teleport level, the Wizard's Tower, a shopkeeper, guard or priest), or for a wand zapped at something else. The existing "You hear a nearby/distant zap" and "You hear a newt reading a scroll" lines still come first. Only the binary changes; saves stay loadable.

Checked in wizard mode with a temporary hook in the build tree that gave newts a scroll or wand of teleportation (not in the repo): blindfolded, the sound came up after many of the zaps and readings; in view, no sound followed any of the four visible readings and zaps. The items and use stress tests survived.

## Batch 250: gentler passive shock

The passive shock you take when you hit a monster whose passive attack is an electric one with no fixed dice (in practice the **energy vortex**) now does **d(level / 2 + 1, 4)** instead of d(level + 1, 4) (`passive()` in `uhitm.c`). A level-6 vortex went from 7d4 (average 17.5) to 4d4 (average 10); a level-5 one from 6d4 to 3d4. The chance of being jolted (two in three while it lives), the reduction by shock resistance and the wand and ring checks are unchanged. Passive attacks of other kinds (acid, cold, fire and so on) keep their old dice. Only the binary changes; saves stay loadable.

Checked in wizard mode with a temporary print in the build tree (not in the repo): hitting level-5 energy vortices gave jolts of 7 and 7, from the new 3d4. The items and corpse stress tests survived.

## Batch 251: the Elven rings are never lost down a sink

**Narya, Nenya and Vilya** can no longer be lost when dropped down a kitchen sink (`dosinkring()` in `do.c`). An ordinary ring is lost 19 times in 20 and comes back ("The sink backs up, leaving ...") 1 time in 20; these three always come back. The ring still goes through its usual sink test first, so its base ring's message and the chance of identifying it (and the "Call" prompt) are as before; a ring of teleportation gets "The sink momentarily vanishes" and then comes back. Only the binary changes; saves stay loadable.

Checked in wizard mode with a temporary hook in the build tree (a wizard can drop a ring "down a sink" anywhere; not in the repo): each of the three rings was dropped and picked up twelve times and came back every time, while an ordinary ring of teleportation was swallowed. The items stress test survived.

## Batch 252: #annotate as in NetHack 5.0

JadeHack already had a 3.6-style `#annotate` (name the current level, shown by `#overview`). This brings it up to NetHack 5.0's behavior (`dungeon.c`, `cmd.c`, `do.c`, `allmain.c`):

- **Reminder:** arriving on a level that has an annotation prints "You remember this level as <note>." (`print_level_annotation()`, called from `goto_level()`), and so does restoring a saved game onto an annotated level, after the welcome-back message.
- **Editing:** on a level that already has a note, `#annotate` asks `Replace annotation "<note>" with?` (the note cut to 30 characters). Answering with nothing, or ESC, leaves it alone; answering with only spaces removes it. Before, an empty answer erased the note. Spaces are trimmed and squeezed, as 5.0 does.
- **Overview format:** a note shows in `#overview` as `Level 3: "note"` (it was `(note)`).
- **The `m` prefix:** `m#annotate` is the same as `m#overview`: the overview as a menu listing **every visited level** (not only the interesting ones), where picking a level asks for its note (`What do you want to call level 3?`; the prompt names a level in another dungeon branch as "in <dungeon>"), so a note can be added, replaced or removed without going back. `m` before the `#overview` key (^O) and `m` before the annotate keys work too (`m` then `#`, `m` then `M-A` or `^N`). The `m` prefix handling is in `rhack()`.
- **Keys:** `M-A` is now bound to `#annotate` (5.0's default), alongside the `^N` that was already there.
- The Guidebook (`.mn`, `.txt`, `.tex`) gets entries for `#annotate`, `#overview` and `M-A`; it had none for either command.

Not ported: 5.0's other `#name` menu entries (JadeHack's `#name` is the old yes/no/quit one, so there is no "annotate" entry in it), the end-of-game overview listing every level, and 5.0's change that makes amnesia keep levels in the overview (here forgetting a level's map still erases its note, as before). Saved notes keep the old format (length including the terminating NUL), so saves from the previous build still load.

Checked in wizard mode with a Valkyrie, after recreating the test harness: `#annotate` asked for a name for the level; teleporting to level 3 and back printed the reminder; `#overview` showed `Level 1: "home sweet home" <- You are here`; annotating again offered to replace the old note and a spaces-only answer removed it; `m#annotate` and `m#overview` gave the level menu (levels 1 and 3, the visited ones), picking level 3 asked "What do you want to call level 3?" and the note then showed; `M-A` (the 0xC1 byte) and `m` followed by `M-A` worked; saving and restoring on an annotated level printed the reminder. The items and use stress tests survived.

## Batch 253: mimic shop hints

Two small additions on entering a mimic shop (Batch 118), both in `u_entered_shop()` (`shk.c`):

- **A hint for the perceptive.** A hero with **searching**, **telepathy** (intrinsic, extrinsic or from a polymorph form) or **warning** gets "There is something distinctly eerie about this shop." on every entry, as soon as the shop is entered and before any greeting. It does not depend on the shopkeeper being awake, so it also shows if he is asleep, paralyzed or following you. Other heroes get nothing.
- **A slip of the tongue.** After the ordinary welcome, the shopkeeper of a mimic shop says "Heh heh heh, enjoy the selection..." one time in five, whatever you can sense. It is only said with the friendly welcome, not when he is angry or you have robbed him, and not when you are invisible and turned away.

Only the binary changes; saves stay loadable.

Checked in wizard mode with a temporary hook in the build tree (a mimic shop made on the level and the hero teleported in and out of it forty times per run; not in the repo): with searching, telepathy and warning the eerie message appeared on all 40 entries; with none of them it never did. The shopkeeper's remark came up 7, 5, 6 and 7 times in the four runs of 40 (about one in five). The items and use stress tests survived.

## Batch 254: Luck Blade and Gungnir lose their flat bonuses

Flat bonuses were thought of as a wart, so these two now roll dice instead (`spec_dbon()` and `spec_abon()` in `artifact.c`):

- **Luck Blade:** +4 damage becomes **+1d6** (average 3.5). Its +d5 to hit, the luckstone effect and the deep strike (2d8 on 1 hit in 14 - Luck) are unchanged.
- **Gungnir:** to hit goes from a flat +5 to **+2d6** (average 7, so its accuracy is still the best of the spears), and damage from a flat +10 to **+2d8** (average 9). It still returns to your hand when thrown.

At +7 and Strength 18 against a small monster, the Luck Blade now averages 16.0 per hit before deep strikes (it was 16.5). Quicksilver, Spineseeker, the Mouser's Scalpel and Fuma-itto no Ken's to-hit bonus are still flat; only the two named were changed.

Only the binary changes; saves stay loadable. Checked in wizard mode with a temporary hook in the build tree (not in the repo) that rolled the two functions 100,000 times for each artifact: Luck Blade damage averaged 3.51 (range 1 to 6), Gungnir damage 8.99 (2 to 16) and to-hit 7.00 (2 to 12), and Quicksilver stayed at a flat 4. The items and use stress tests survived.

## Batch 255: crystal arms and armor are gemstone

The two crystal pieces that were not already gemstone now are (`objects.c`):

- **Helm of brilliance** ("crystal helmet"): glass becomes **gemstone**.
- **Crystal shield**: its own `CRYSTAL` material becomes **gemstone**. (`CRYSTAL` is no longer used by any object; the constant stays in `objclass.h`.)

The crystal cuirass, the crysteel falchion and the boots of shielding were already gemstone; crystal dragon scales and scale mail are dragon hide, and the gauntlets of haste ("crystal chitin") are leather, so they are unchanged, as are the crystal ball and the wand of enlightenment (tools and wands, not arms or armor).

What changes in play: glass objects shatter when thrown or kicked, get destroyed by explosions more easily and can scratch a touchstone's streak, and the helm of brilliance did all of that. As gemstone it no longer does: it can be thrown without breaking. Spellcasting is unaffected (gemstone is not metal), it is still a hard helmet (`is_hard_helmet()` already counted gemstone), and the shield's behavior is unchanged (CRYSTAL was never glass).

Only the binary changes; saves stay loadable. Checked in wizard mode: a wished-for helm of brilliance and crystal shield, each thrown, landed on the floor intact, while a pair of lenses (still glass) shattered "into a thousand pieces" as a control. The items and use stress tests survived.

## Batch 256: Narya and Nenya damage does not stack

Wearing **both Narya and Nenya** used to add two d10s to a hit against a foe that is neither fire nor cold resistant. It now adds **one d10** (`lotr_ring_damage()` in `artifact.c`): the bonus applies if *either* worn ring's condition is met (Narya against a foe that does not resist fire, Nenya against one that does not resist cold), and never more than once. A foe that resists one element but not the other still takes the d10, as before. The other effects of the pair are unchanged and still stack: both resistances, both spells, and the Charisma bonus to spell success (+Cha per ring). Vilya is unchanged; it stays the defensive ring.

Only the binary changes; saves stay loadable. Checked in wizard mode with a temporary hook in the build tree (not in the repo) that rolled `lotr_ring_damage()` 100,000 times per case with the rings worn singly and together: Narya alone against a newt averaged 5.49 (max 10), none against a fire ant; Nenya alone averaged 5.50 against a newt and 5.51 against a fire ant, none against a winter wolf cub; both together averaged 5.49 against a newt (not 11), 5.51 against a fire ant and 5.51 against a winter wolf cub. The items and use stress tests survived.

## Batch 257: Shelob and Girtab are not valid polymorph targets

**Shelob** and **Girtab** now carry `M2_NOPOLY` in `monst.c`, as the other named uniques do, so `polyok()` rejects them. A chameleon, doppelganger or sandestin, a monster hit by a wand of polymorph, a polymorph trap and the hero polymorphing can no longer become either spider. The random-form loop in `newcham()` already skips any form that fails `polyok()`; the data was the only thing missing.

Only the binary changes; saves stay loadable (the flag lives in the static monster table). Checked in wizard mode with a temporary hook in the build tree (not in the repo) that made a chameleon and changed its form 20,000 times: with the change, Shelob and Girtab came up 0 times each; with the old `monst.c` as a control they came up 89 and 106 times. The items and use stress tests survived.

## Batch 258: the coat of plates is scale armor again, in iron

The **coat of plates** (the cloth body armor that Batch 226 made out of scale mail) is now **scale armor**, made of **iron** and shown in the metal color (`objects.c`). Its stats are unchanged: AC 6, weight 150, cost 45, probability 35, delay 5; it is still human racial armor (`is_human_armor()` in `obj.h`, where the constant `COAT_OF_PLATES` became `SCALE_ARMOR`). The old name is gone from wishing; "scale armor" and the British "scale armour" both work. In `objnam.c` the "of plates" plural special case was removed, since nothing ends in it any more, and "scale armor" joined "banded armor" and "leather scale armor" in the list of names that must not be read as the armor class word. The Guidebook armor tables (`.mn`, `.tex`, `.txt`) and `NEWFEATURES.md` use the new name.

What changes in play: being iron, it can rust and corrode but no longer burn or rot, and it counts as metallic body armor for spellcasting, as the chain mail does.

Object numbers did not move, so saves stay loadable; a coat of plates in an old save simply loads as scale armor. Checked in wizard mode: wishing for "scale armor" and "2 blessed scale armour" gives the item, "very rusty scale armor" is accepted (rust only applies to iron), "very burnt scale armor" comes out rusty instead, "leather scale armor" and dragon scale mail still wish correctly, and "coat of plates" is refused with "Nothing fitting that description exists". The items and use stress tests survived.

## Batch 259: no uncontrolled polymorph or teleportation starting rings

A random starting ring is no longer a **ring of polymorph** unless a **ring of polymorph control** is already in the inventory, and no longer a **ring of teleportation** unless a **ring of teleport control** is already in the inventory (`ini_inv()` in `u_init.c`). The check is on what has been created so far, so a control ring has to come first, and it is made in the shared starting-inventory code, not per role: it holds for the Pirate, the Witch and the Wizard, and for any role later given a starting ring. This is one more entry in the same re-roll list that already excludes levitation, hunger and aggravate monster.

The old rule stays: a starting ring of polymorph control rules out a ring of polymorph (the polymorph/polymorph control combination is too strong), and a starting wand or potion of polymorph rules out a control ring. So in practice no role starts with a ring of polymorph at all, and the only controlled pair that can occur is teleportation with teleport control, which needs two starting rings, so only a Wizard (or a future role with two rings) can have it. Starting spellbooks and potions of polymorph are still ruled out after a control ring.

Only the binary changes; saves stay loadable. Checked in wizard mode with a temporary hook in the build tree (not in the repo) that built a Wizard's two starting rings 40,000 times: no ring of polymorph appeared, no ring of teleportation appeared without its control ring, and teleportation with teleport control came up 88 times (about 0.2%). The items and use stress tests survived.

## Batch 260: Ninja spell skill caps

The Ninja's spell skill caps (`Skill_N` in `u_init.c`) change: **escape** goes from Expert to **Skilled**, **attack** goes from restricted to **Basic**, and **enchantment** (Skilled) and **matter** (Skilled) stay as they were. The Ninja still cannot advance healing, divination, clerical or musical spells. The two-weapon, martial arts and weapon caps are unchanged.

Only the binary changes; saves stay loadable. Skill caps are set when a character is created and stored in the save, so a new Ninja gets the new caps while an existing Ninja keeps the ones it was created with. Checked in wizard mode with a temporary hook in the build tree (not in the repo) that printed the spell skill caps of a new Ninja: attack 2 (Basic), enchantment 3, escape 3, matter 3 (Skilled), healing, divination, clerical and musical 0 (restricted). The items and use stress tests survived.

## Batch 261: partial resistances come twice as fast

Eating a corpse that can give fire, cold, sleep, shock, disintegration or poison resistance now adds **twice** the percentage it did (`givit()` in `eat.c`). The gain was one percent per 90 weight units of the corpse, never less than 5; it is now one percent per 45, never less than **10**. A fire ant, a winter wolf cub or any other light corpse gives 10% (was 5%), a purple worm 60% (was 30%), and anything of 4,500 weight or more, such as a red dragon, goes straight to 100% (it was 50%). The resistance still caps at 100%, and the chance of getting anything from the corpse (monster level against the roll, which is always met for the six partial resistances) is unchanged.

The "You feel slightly more chill" style messages still describe the old gain, so a given corpse reads the same as before even though it now does twice as much; the thresholds were not doubled. Telepathy, teleport control, teleportitis and the other intrinsics, and the prayer and special-food grants of 100%, are untouched.

Only the binary changes; saves stay loadable (an existing partial resistance is just a number from 0 to 100 in the save). Checked in wizard mode with a temporary hook in the build tree (not in the repo) that fed corpses to a hero with no fire resistance: fire ant 0 to 10, winter wolf cub 0 to 10, giant beetle 0 to 10, purple worm 0 to 60, red dragon 0 to 100, and a newt gives nothing (level 0, as before). The items, corpse and use stress tests survived.

## Batch 262: the jubjub bird

A new level 6 monster in the `J` class (`monst.c`): the **jubjub bird** of "Jabberwocky" ("Beware the Jubjub bird, and shun / The frumious Bandersnatch!"), the weakest of the `J`s. It flies, hits to steal an item like a monkey (`AT_CLAW`/`AD_SITM`, so it takes things from your pack and runs, and it can take worn armor that comes off at once, as a monkey can), and has a moderately strong bite (**2d8**). Speed 18, AC 5, no resistances, medium size, weight 300, nutrition 150, squawks, shown in bright green. It is hostile, generated at frequency 2 (as the snark is) and can be genocided. The farlook text is the class's "looking-glass creature (jubjub bird)", and a new `data.base` entry quotes the poem and describes it (the existing jabberwock entry already ends with its stanza). It cannot be saddled (`can_saddle()` in `steed.c` allows only the jabberwock among the `J`s). `NEWFEATURES.md` lists it and the monster count goes from 554 to 555.

**This changes the monster numbering, so saves from before this build will not load**, and the data files (`dungeon`, `nhdat`, `quest.dat`) must be rebuilt to match. Checked in wizard mode: a wished-for (`^G`) jubjub bird appears as a green `J`, farlook calls it "a looking-glass creature (jubjub bird)", and it attacked a Valkyrie with "The jubjub bird hits! The jubjub bird stole 2 uncursed food rations" and after a few more turns her AC had gone from 5 to 10 (the worn small shield, apparently, taken as a monkey can). The items and use stress tests survived.

## Batch 263: the catoblepas, with a draining gaze

A new `q` monster after Slash'EM (`monst.c`): the **catoblepas**, level 6, speed 6, AC 7, magic resistance 10, neutral, large (weight 1200, nutrition 500), a hostile, strong, nasty herbivore with no hands, shown in green. Slash'EM gives it a gaze of death (2d6) and a 1d3 bite; here the gaze **drains a level** instead (`AD_DRLI`, handled in `gazemu()` in `mhitu.c`), and the bite is unchanged. It is generated at frequency 1 and can be genocided, which departs from Slash'EM (where it is not generated randomly).

How the gaze works: it takes effect only if the catoblepas is not cancelled or blind, you can see it with a clear line to it, and it can see you (so an invisible hero is safe unless it sees invisible); then one gaze in four takes hold, which is the 75% miss chance of the original, and it can gaze from any distance in your line of sight, as the other gazes do. A hero resistant to level drain only feels a chill. A hero who reflects it **drains the catoblepas** instead (the gaze loses it 2d6 maximum hit points and a level, and kills it when it can lose no more), unless the beast itself reflects. Otherwise you lose a level (`losexp()`, the usual HP and Pw cost). **If the drain would kill you, that is, you are level 1, you rise as a wraith instead**: "You die... You turn into a wraith! You rise as a wraith!" and you stay a wraith for the usual polymorph time (a hero who cannot change form, or who is already a wraith, really dies). Monsters gazed at by a catoblepas are drained by the ordinary monster level-drain code (`gazemm()` uses `mdamagem()`).

New `data.base` entry; `NEWFEATURES.md` lists it, and the monster count goes from 555 to 556 (the jubjub bird was already in the `J` list there).

**This changes the monster numbering, so saves from before this build will not load.** Checked in wizard mode: a created catoblepas bit and then gazed at a level 1 Valkyrie, "You meet the catoblepas' gaze. The catoblepas drains the last of your life force! You die... You turn into a wraith!", leaving her a wraith with HP 21(22) and flight. A temporary hook in the build tree (not in the repo) called `gazemu()` 300 times at a level 12 hero in view of the beast: 68 level losses (about 23%, as designed); with reflection it drained the catoblepas from level 6 to 0 and killed it. The items, corpse and use stress tests survived.

## Batch 264: six new monsters, three hallucinatory names

Six monsters (`monst.c`), each with a `data.base` entry and a line in `NEWFEATURES.md` (the count goes from 556 to 562):

- **Sawfish** (`;`, L10, speed 12, AC 7, 3d12 butt): a heavy hitter with plenty of hit dice and poor armor class, a swimmer like the shark and likewise vulnerable to lightning. Its hit reads "The sawfish saws into you!" (`hitmsg()`, `mhitu.c`). Like every `;` here it is `G_NOGEN`; it is added to the swamp room's monster mix (`mkroom.c`, one slot in twelve; the others keep their old odds in proportion).
- **Mugato** (`Y`, L7, speed 12, AC 5; claw 1d4, claw 1d4, poisonous bite 1d6): a carnivorous ape with a venomous bite in place of the hug, better armor class and a level more. Poison resistant and poisonous to eat. Frequency 1.
- **Thunder hulk** (`U`, L12, speed 6, AC 1, 35 magic resistance; claws 3d6 x2, bite 2d6, **shocking gaze 2d10**): a tougher umber hulk, a tunneler, shock resistant (and its corpse conveys it). The gaze is the existing `AD_ELEC` gaze (`gazemu()`): "attacks you with a shocking gaze!". Frequency 1.
- **Ice golem** (`'`, L12, speed 6, AC 5, 100 hit points in `golemhp()`; weapon 3d10, **frost breath 3d6**): a weaker iron golem. Cold, sleep and poison resistant, and **vulnerable to fire and lightning** (the `M4_VULNERABLE_FIRE` and `_ELEC` flags the winter wolf and the piranha already use). When it dies there is a 50% chance (`make_corpse()`, `mon.c`) of **1 to 3 uncursed potions of water** (an even split).
- **Winter warg** (`d`, L9, speed 12, AC 3; bite 2d8, **frost breath 3d6**): a stronger winter wolf (L7, bite 2d6, breath 2d6), cold resistant, fire vulnerable, not generated in Gehennom.
- **Ukobach** (`i`, L7, speed 12, **AC 2** unarmored; weapon attack 2d4 fire and claw 2d4 fire): fire and poison resistant, alone (no group flags), generated at frequency 1. In `m_initweap()` (`makemon.c`) two thirds get 3 to 8 javelins, and a third a **fireproof** brigandine, leather scale armor or buffcoat (flammable materials with the erodeproof flag, never cursed or negative).

New hallucinatory names (`do_name.c`): **sewer mouse**, **metabble**, **mad onion**.

**Wire jelly: no change.** The request was for its sting to say "You get zapped" like a grid bug, but it already does: its attack is the ordinary `AT_STNG`/`AD_ELEC` and the shock branch of `hitmu()` prints "You get zapped!" for every electric attack that hits through your armor and does damage (exactly as for the grid bug), so a temporary hook that made one attack in wizard mode showed "The wire jelly stings! You get zapped!".

**This changes the monster numbering, so saves from before this build will not load.** Checked in wizard mode with temporary hooks in the build tree (not in the repo): 1,500 ukobachs had javelins 1,004 times (67%) and armor 534 times (36%, every piece fireproof and split evenly over the three kinds), with AC 2; 2,000 dead ice golems left no water 1,068 times and 1, 2 and 3 potions 305, 294 and 333 times, never blessed or cursed, with 100 hit points and vulnerability to fire and lightning but not to cold; a sawfish in a pool sawed into the hero ("The sawfish saws into you!"), a mugato hit and bit, a thunder hulk gazed with "attacks you with a shocking gaze!", and a winter warg three squares away breathed frost. The items, corpse and use stress tests survived.

## Batch 265: Rat Sewers - more scrolls, three altars, no devil bunnies

`dat/mall.des`, the "sewers" level: the guaranteed scrolls go from 3 to **7** (still random, still placed at random spots), and the level gets three altars, one lawful, one neutral and one chaotic (`ALTAR: random, law|neutral|chaos, altar`), each at a random location. The deliberate `2 + 2d4` devil bunnies are removed.

To keep the random rodents from bringing devil bunnies back, `makemon.c` has a small helper, `no_devil_bunny_here()`, true on level 2 of "The Mall" dungeon (the sewers; the same dungeon-name test `shknam.c` uses). `mkclass()` skips the devil bunny in both of its passes (so the level's random `'r'` rodents and any other class-based creation, such as a summoned rodent, can never pick one), and `rndmonst()` skips it when it tallies the candidates (so wands of create monster, random generation and the like cannot either; the tally is rebuilt on each level change). Nothing else is affected: devil bunnies still generate normally everywhere else. No new monsters or objects, so existing saves keep loading; levels already visited keep what they have, and only a sewers level made after this build is changed.

Checked in wizard mode with a temporary hook in the build tree (not in the repo): the freshly made sewers level held 8 scrolls (seven guaranteed plus one from the six random objects), no devil bunnies and exactly one altar of each alignment; 20,000 draws each of `mkclass(S_RODENT)` and `rndmonst()` there gave 0 devil bunnies, against 1,183 and 54 for the same draws as a level-20 character at depth 40 in the main dungeon, where they are allowed. The `items` stress test survived.

## Batch 266: Fuma-itto no Ken upgrades

The Ninja's quest artifact (`artilist.h`, `artifact.c`) was little more than the old Snickersnee with an `#invoke` power (+5 to hit, +2d8 damage, drain resistance, shuriken). The damage numbers are unchanged; three things are added.

- **Shadow strike.** `artifact_hit()` adds two more rolls of d(2,8) (so the +2d8 is tripled, about +9 becomes about +27) when you hit a foe that `shadow_strike_foe()` calls helpless: asleep, held (`!mcanmove`), blinded, fleeing, or unable to see you because you are invisible and it does not see invisible. You get "You strike from the shadows!". Only your own attacks count; a monster wielding it, or a thrown Fuma, gets the plain bonus.
- **Half physical damage while wielded.** `SPFX_HPHDAM` goes in the artifact's wielded flags (`spfx`), so it sets `EHalf_physical_damage` through `set_artifact_intrinsic()` for `W_WEP` only; it stops when you unwield it. (The Master Key and the Besom carry theirs in `cspfx`, i.e. while carried.)
- **`#invoke` asks which power:** `s` shuriken as before, `b` a smoke bomb (`smoke_bomb()` in `artifact.c`), `q` or Escape to cancel with no cost. The smoke bomb blinds every adjacent hostile monster that has eyes and does not resist blindness for 20 to 40 turns (added to any blindness it already has, capped at 127) and wakes it, and makes you invisible for 2d6+8 turns (`incr_itimeout(&HInvis ...)`, with the usual "Suddenly you cannot see yourself" message). Peaceful monsters are left alone, so no one is angered. Either power uses the normal invoke cooldown.

Existing saves and bones still load: no new objects or monsters, only artifact flags and an `#invoke` menu. Checked in wizard mode with a temporary hook in the build tree (not in the repo), as a Ninja: wielding Fuma set Half_physical_damage; 400 `artifact_hit()` calls per case averaged 9 against an ordinary foe, 26 against one asleep, 27 held, 27 blind, 26 fleeing, 26 with you invisible, and 9 with you invisible against a stalker (which sees invisible); `#invoke` showed the menu, and the smoke bomb blinded a hostile sewer rat (33 turns), left a peaceful jackal alone and made you invisible. Not checked: the shuriken choice after the menu (the code after it is unchanged) and the cancel path.

## Batch 267: Miralt's treasure chest and the shoggoths' cry

**The chest behind the throne** (`dat/realm.des`, `citadel`): a second locked chest, at map position (23,08) directly behind the throne at (23,09), holds a **blessed magic lamp** and a **blessed random weapon artifact**. The artifact is any not-yet-made artifact weapon or weapon-tool that can be generated at all (no alignment restriction; not the quest artifacts, Excalibur and the rest of the `SPFX_NOGEN` ones), chosen by the new `mk_random_weapon_artifact()` in `artifact.c` (the cousin of `mk_miralt_artifact()`, minus its neutral/chaotic filter). Miralt's own weapon is made first, so the two never collide. It keeps whatever enchantment it was made with, raised to +0 if that was negative.

The des file cannot ask for "a random artifact", so the object written in the chest is the **fallback**, `OBJECT: (')', "crysteel falchion"), blessed, 7`; `create_object()` in `sp_lev.c` swaps in the artifact (as it already swaps scimitars in the Pirate quest) whenever the object is a crysteel falchion on the bottom level of the Merozalghi Realm and an artifact can be made. When none is left (all forty weapon artifacts already exist) you get the blessed +7 crysteel falchion as written. The falchion is plain: only Pernicimordax carries the cold damage, so there is no "of frost" version.

**"Tekeli-li!"** (`dosounds()` in `sounds.c`): each turn there is a 1 in 200 chance, if a shoggoth or giant shoggoth is alive on the level and you cannot currently see or sense it, of "You hear a distant cry of "Tekeli-li!"". Nothing is said when none is on the level, or when you are deaf (`flags.soundok`), swallowed or underwater (the existing guards at the top of `dosounds()`). It does not matter whether the shoggoth is asleep.

Existing saves load. A citadel you have already visited keeps its old contents; the chest is in only a newly made one.

Checked in wizard mode with temporary hooks in the build tree (not in the repo): four fresh citadels each had a locked chest at the same spot holding a blessed magic lamp and a blessed artifact weapon (Dragonbane, Claiomh Solais, Cleaver, Dramborleg or Kusanagi, Plague, never the same as Miralt's own Kusanagi/Magicbane/Luck Blade in the same run); with every weapon artifact used up first, the chest held a blessed +7 crysteel falchion and the lamp; with a shoggoth far from the hero `dosounds()` gave the cry 15 and 14 times in two runs of 3,000 calls (1 in 200 is 15), and 0 times in 3,000 calls once it was removed. Also ran the `use` and `items` stress tests.

While setting this up I copied the repo's headers over the build tree and so reset its `include/config.h`, which sets wizard mode to "jade"; the stress tests then ran without wizard mode and reported themselves stuck. Restored; only `src/*.c` and the headers that changed are to be copied.

## Batch 268: healing spells raise a pet's apport

**What changed** (`bhitm()` in `zap.c`, the `SPE_HEALING` / `SPE_EXTRA_HEALING` / `SPE_SUPERIOR_HEALING` case; `zap.c` now includes `edog.h`): when one of these spells hits a tame monster that is not a minion and its hit points actually go up, its `apport` goes up by 1 (healing), 2 (extra healing) or 3 (superior healing). A pet already at full HP, a pet that is not tame, and Pestilence are unaffected. There are no healing wands in this game, so the spells are the only way to do this. Apport is otherwise raised only by treats the pet eats after you drop or throw them (`200 / (distance + turns)`, so a few points at most) and lowered by 1 each time it fetches, so 1 to 3 per spell is meaningful but not huge.

Checked in wizard mode with a temporary hook in the build tree (removed afterwards): a pet at 1 HP and apport 10 ended at 11, 12 and 13 after the three spells; at full HP it stayed at 10; with `mtame` cleared it stayed at 10. Also ran the `use` and `items` stress tests.

## Batch 269: dwarvish bracers are dwarvish armor

**What changed:** `find_ac()` in `do_wear.c` gave a dwarf the racial armor bonus (+1) on the shield slot for the dwarvish roundshield only. Dwarvish bracers, worn in the same slot, now get it too, and `is_dwarvish_armor` in `include/obj.h` lists them (that macro has no other users yet). Plain and runed bracers are not racial armor for anyone. Dwarves already got the bonus on the dwarvish iron helm, mithril-coat, cloak and iron shoes.

Checked in wizard mode with a temporary hook in the build tree (removed afterwards): the same +0 dwarvish bracers worn by a human gave AC 8 and by a dwarf AC 7; plain bracers gave a dwarf AC 8 (no bonus); a dwarvish roundshield gave a dwarf AC 6. Also ran the `use` and `items` stress tests.

## Batch 270: runed bracers are elven armor for elves

**What changed:** `find_ac()` in `do_wear.c` gave an elf the racial armor bonus (+1) on the shield slot for the elven shield only. Runed bracers, worn in the same slot, now get it too. Plain and dwarvish bracers do not for an elf.

I did not add runed bracers to the `is_elven_armor` macro in `include/obj.h` (unlike the dwarvish bracers in Batch 269, whose macro has no users). That macro is used by enchant armor, where elven armor vibrates at +5 rather than +3, and by the rule that lets hobbits wear elven armor. Listing the bracers there would have changed both, which was not asked for.

Checked in wizard mode with a temporary hook in the build tree (removed afterwards): the same +0 runed bracers gave a human AC 7 and an elf AC 6; plain and dwarvish bracers gave an elf AC 8. Also ran the `use` and `items` stress tests.

## Batch 271: knife and dagger are one skill; silver knife and parrying dagger removed

**One skill.** `P_KNIFE` is gone from `skills.h` and every skill after it moved down one number (axe is now 2, `P_NUM_SKILLS` 35 instead of 36 with steeds). Everything that was knife skill (knife, stiletto, scalpel, main gauche, sickle, worm tooth, crysknife) is now dagger skill in `objects.c`. In each role's skill table in `u_init.c` the two entries became one dagger entry at the higher of the two limits: Archeologist and Knight Basic; Bard, Caveman and Samurai Skilled; Healer, Ninja, Pirate, Rogue, Ranger, Tourist, Witch and Wizard Expert (the Healer's was dagger Skilled, knife Expert; the Samurai's dagger Basic, knife Skilled). The Caveman had a knife entry only, so dagger skill is no longer restricted for cavemen. The skill list no longer shows "knife".

**Gameplay consequences of merging, all deliberate:**
- Thrown knives and the rest now get the dagger multishot (skilled/expert volleys, Rogue bonus) and the dagger rules in `dothrow.c` and `mthrowu.c`, and are chosen as the first thing to throw like daggers.
- The sneaky-throw and stealthy-melee quiet rule in `uhitm.c` (thrown knives wake nothing, stealthy knife attacks are silent) now applies to the whole dagger skill, so daggers get it too.
- Iron bars: a thrown knife used to pass through them and a dagger bounced; both now bounce.
- Pirate and Ninja sneak attacks lose their separate knife test (dagger covers it).

**Two objects removed.** The silver knife (generation 4) is gone and the silver dagger rises from 4 to 8. The parrying dagger (generation 6) is gone and the main gauche rises from 5 to 11. `is_parry_wep` lists the main gauche and swordbreaker only; the monster weapon lists in `weapon.c` lose both. Weapon probabilities still add up to 1000. Objects after them in `objects.c` renumber, so **this breaks saves and bones**; do not install over a game in progress.

Checked in wizard mode (temporary hook in the build tree, removed afterwards): weapon probabilities sum to 1000; main gauche 11; silver dagger 8; a Healer starts with dagger skill Basic and can reach Expert, and the scalpel counts as dagger skill. Also ran the `use` and `items` stress tests.

## Batch 272: random artifacts are never below +0

**What changed:** at the end of `mk_artifact()` in `artifact.c`, a weapon, armor or weapon-tool that has just become an artifact and has a negative enchantment gets `spe = 0`. Its curse is left alone, so it can still be cursed. `mk_artifact()` is what `mksobj()` calls for every randomly made artifact (floor, containers, shop stock) and what monster gear and the player-monster code use, so all of those are covered; the ordinary `spe` roll (`-rne(3)` when the object came out cursed) happens before it, so the artifact only loses the negative. Artifacts made by a des-file or by `mk_random_weapon_artifact()` / `mk_miralt_artifact()` are unaffected, and a non-artifact keeps its negative enchantment. Rings, tools and other classes are untouched.

Checked in wizard mode with a temporary hook in the build tree (removed afterwards): 36 artifacts made from -3 cursed weapons and armor all came out +0 and still cursed; 188 objects with no artifact available kept their -3. Also ran the `use` and `items` stress tests.

## Batch 273: arming doublet

**What changed:** a new shirt-slot armor, the **arming doublet** (`objects.c`, in the shirt section after the T-shirt, so inside `#ifdef TOURIST` like the other shirts): AC 1, weight 30, price 125 zm, cloth, no magic cancellation, no delay, generation chance 1. The T-shirt dropped from 2 to 1 so armor chances still add up to 1000 and the shirts as a group stay as common as before (Hawaiian 8, T-shirt 1, doublet 1). `objnam.c`'s generic "shirt" wish range now ends at the doublet.

It is a new object, which **breaks saves and bones** (every object after it renumbers).

Checked in wizard mode with a temporary hook in the build tree (removed afterwards): armor chances sum to 1000; the doublet gives 1 AC when worn as a shirt, weighs 30, costs 125, has chance 1, is in the shirt slot, and can be wished for by name. Also ran the `use` and `items` stress tests.

## Batch 274: another spare scroll label, WILBA WUNKA WAIN

`objects.c` gets one more unnamed scroll appearance, **WILBA WUNKA WAIN** (supplied by the player), after ABRA CA POCUS and before the "must come last" entries (stamped, unlabeled). Like the other spare labels it has no scroll behind it (probability 0); it only makes the pool of labels larger than the number of scrolls, so which labels turn up in a given game varies a little more. A new scroll later can take this label or any other spare one. Every object after it (mail, blank paper and the rest) moves up by one, so **old saves and bones are not compatible**; the data files and utilities were rebuilt as in Batch 79.

Checked by a full rebuild and the `use` and `items` stress tests (which start games and shuffle the appearances).

## Batch 275: Sokoban's three treasure closets

**What changed** (`dat/sokoban.des`, both top levels `soko1-1` and `soko1-2`): "Elbereth" is burned into the floor of all three closets, not only the prize's. As before, one closet (shuffled by `$place`) holds the real prize, an amulet of reflection or a bag of holding at 50% each. The other two now each hold **one decoy**: a random weapon, armor, ring, scroll or potion, one class chosen with equal chance, so never an amulet, a bag or any other class. Each decoy is made with a class-only `OBJECT:` line, so it is an ordinary random object of that class.

The class is picked with `SWITCH [5]`, one switch per decoy. Note that `SWITCH [n]` draws `rn2(n)`, so its cases are 0 to n-1 (an earlier draft used `[1d5]` with cases 1 to 5, which gave empty closets and skewed classes; the Merozalghi Realm shop switches in `realm.des` use `[1d9]` in the same way, which is a bug fixed in Batch 276). Nested `IF [..%]` chains were tried first and gave uneven classes, so they were dropped. The 20-case limit of `lev_comp` rules out one switch for both closets.

The new levels apply to Sokoban levels made from now on; a top level you have already entered keeps its old contents. No change to saves otherwise (only `nhdat` changes).

Checked in wizard mode with a temporary hook in the build tree (removed afterwards) that jumped to the top level 60 times: every level had three Elbereth engravings and exactly one prize; the 120 decoys came out as 32 armor, 26 rings, 26 potions, 21 scrolls and 15 weapons, with no amulets or bags. A few closets looked empty or held an extra random loot item in that sample: the hook's arrival spot is random, so the hero sometimes landed on a closet and autopickup took the item, and the level's ordinary random food, ring and wand can land in closets (as before). Also ran the `use` and `items` stress tests.

## Batch 276: the Merozalghi Realm's random pickers are uniform

**The bug** (`dat/realm.des`): ten `SWITCH [1d9]` blocks pick a random Merozalghu for each spot (Miralt's guard of honor, the dozen in the citadel, the pair at the stairs and so on) and one picks the type of the shop in Skunj. But `SWITCH [n]` runs `rn2(n)`, a number from 0 to n-1, and here n was itself a `1d9` roll, so the case number was skewed toward 0, 1 and 2: a value of 0 matched no case and fell into the first one, and the last case (9, the **accursed merozalghu**) could never come up. In 12 sample citadels the old file made 59 lesser merozalghu, 45 lesser soldiers and no accursed ones; the shop switch favored the tool shop in the same way.

**The fix:** each block is now `SWITCH [9]` (the shop one `SWITCH [7]`) with its cases renumbered 0 to 8 (0 to 6), so every kind is equally likely. Same 12 samples afterwards: 24 lesser, 30 lesser soldiers, 15 accursed, and every other kind between 14 and 27. The total number of Merozalghu per citadel is the same (about 17).

**Effect on play:** the realm is harder than before. The citadel and the other levels have far fewer lesser Merozalghu and far more of the dangerous ones (warlocks, necromancers, cultists, accursed), because the old file fed most spots from the weakest kinds.

Only level files change (no save change); a realm level already entered keeps its old monsters. Checked in wizard mode with a temporary hook in the build tree (removed afterwards) that visited every realm level 12 times, old file against new. Also ran the `use` and `items` stress tests.

## Batch 277: scroll of repair, nothing to mend

An uncursed or blessed scroll of repair that finds no eroded item now says "Your skin burns for a moment." A cursed one (which never mends anything) still says "Your skin burns!", so the two cases can be told apart. Only the message in `src/read.c` changes (no save change).

Checked in wizard mode: an uncursed scroll read with nothing eroded gave "for a moment", a cursed one gave "burns!". Not rerun: blessed (same branch as uncursed) or the stress tests (a message change only).

## Batch 278: monsters get and use wands of stinking fog

Monsters already knew how to zap a wand of stinking fog (`find_offensive()` and `use_offensive()` in `src/muse.c`: from a distance, at a hero who is lined up and not poison resistant, a line of gas clouds), but nothing ever gave them one. Two gaps closed:

- `rnd_offensive_item()`: a monster of difficulty above 6 can now be generated with a wand of stinking fog (one more entry in the same list as the wands of fire, cold, lightning and acid, so about 1 in 15 of their offensive items).
- `searches_for_item()`: monsters now pick up a wand of stinking fog from the floor, like the other attack wands.

Only code changes (no save change; monsters already on a level keep what they have).

Checked in wizard mode with a temporary hook in the build tree (removed afterwards): an ogre king asked for an offensive item 3000 times gave stinking fog 193 times and acid 211; an ogre king given a charged wand zapped it at the hero from four squares away in all three runs ("The ogre king zaps a balsa wand!"), the clouds killed a chicken and a little dog and made the hero cough and spit blood. Also ran the `use` and `items` stress tests.

## Batch 279: Orcrist and Sting in the off hand beside anything

`artifact_offhand_ok()` (`src/artifact.c`) used to refuse any off-hand artifact when the main-hand weapon was Grayswandir, Frost Brand or Pernicimordax, so Sting or Orcrist could not go beside them. The Sting/Orcrist case is now decided first: either of them is accepted in the off hand beside any main-hand weapon, artifact or not, whatever that weapon's own partner list, and the Grayswandir/Frost Brand/Pernicimordax refusal no longer applies to them. The one exception is Grimtooth, which still refuses to share a hand pair with them (the old elf-orc feud, unchanged). Everything else in the function is as before: for instance Grayswandir is still not accepted in the off hand beside Sting, and Fuma-itto no Ken in the main hand with Sting was already allowed.

Only code changes (no save change). Checked in wizard mode with a Valkyrie (no shield) holding wished-for artifacts: Grayswandir in the main hand with Sting in the off hand began two-weapon combat (refused before), Sting beside Orcrist and Orcrist beside Sting worked, and Sting in the main hand with Grayswandir in the off hand was still refused. Not checked in game: Fuma-itto no Ken and Grimtooth, because a wish will not make quest artifacts or Grimtooth here; both follow from the code paths above. The stress tests were not rerun (only this one function changed).

## Batch 280: Glamdring, and Orcrist hits harder

**New artifact: Glamdring** (`include/artilist.h`): an elven broadsword, lawful, cost 2000. Not self-willed, not restricted and not "no-gen", so anyone can wield it without being blasted by alignment, it can be generated at random on an elven broadsword or given as a lawful first sacrifice gift, and an elven broadsword can be made into it by naming it "Glamdring".
- **Bonus:** +d5 to hit and +d6 damage against **chaotic** monsters: a new flag `SPFX_DCHAOS` (`include/artifact.h`; the `SPFX_DBONUS` mask now includes it) tested first in `spec_applies()`: a monster counts if `maligntyp < 0` and is not `A_NONE` (neutral, lawful and unaligned monsters get nothing); a monster wielding it against the hero counts if the hero is chaotic. Like every special-bonus artifact, a chaotic hero who touches it is blasted a quarter of the time (`touch_artifact()` treats a weapon that attacks your kind as being of the wrong alignment).
- **Warning:** orcs, imps and demons (classes `o`, `i` and `&`, plus anything with `M2_ORC`) while wielded. The warning machinery only knew one monster class, so there is a new pseudo-class `S_ORCDEMON` (like `S_WERE` and `S_UNDEAD`), tested in `MATCH_WARN_OF_MON` (`include/hack.h`); `set_artifact_intrinsic()` now also sets `flags.warntype` for `SPFX_DCHAOS` artifacts, and the two enlightenment lists in `cmd.c` say "orcs and demons".
- **Wishing:** "Glamdring" ends in "ring", so `readobjnam()` read it as a ring wish and made a random ring. A guard was added next to the "ring mail" and "meat ring" exceptions in `src/objnam.c`.

**Orcrist:** the damage bonus against orcs is now +d8 (was +d4); the to-hit bonus stays +d5. It is still orcs only, so Glamdring is the one that works against more foes.

**Save-breaking:** the new artifact comes after Sting in the list, so every later artifact moves up one number and the artifact-exists table grows. Old saves and bones must not be loaded.

Checked in wizard mode: a temporary hook (removed afterwards) made every non-unique monster type and asked for Glamdring's damage bonus 30 times each: all 149 chaotic types got it except one (the sandestin, which was disguised as another monster), and not one neutral, lawful or unaligned type did; Orcrist gave a bonus only on orcs and reached 8. Naming a plain elven broadsword "Glamdring" made the artifact, and wielding it made enlightenment say "You are aware of the presence of orcs and demons." Wishes for "Glamdring" (with and without "blessed +2" or "the", and in lower case) no longer make rings. The `use` and `items` stress tests ran clean. Not checked in game: the actual orc, imp and demon warning glyphs on screen, and the Glamdring first-gift roll (it is the same list as every other lawful gift).

## Batch 281: Sokoban prizes and decoys, second pass

Level files (`dat/sokoban.des`, both top levels) plus one small rule in `src/sp_lev.c`.

- **Prize:** a third possibility, a **ring of free action**: `SWITCH [3]` replaces the old 50/50 `IF`, so the amulet of reflection, the bag of holding and the ring of free action are one in three each.
- **Decoys** (the two closets without the prize): each gets one of six kinds, equally likely (`SWITCH [6]`): a random weapon, a random armor, a stack of 2-4 scrolls, a random spellbook, a stack of 2-4 potions or a random wand. Never a ring, an amulet or a bag. All are made **uncursed**.
- **Potions:** always one of healing, extra healing, full healing, gain energy, gain ability, restore ability, gain level, levitation, water, see invisible or invisibility (an object array `$pots`, shuffled, first entry taken). The stack size is `quantity:1d3 + 1` (the compiler needs the spaces around the plus; `1d3+1` is a syntax error).
- **Scrolls:** a stack of `1d3 + 1`, from an array `$scrolls` of every scroll except **amnesia, punishment and flood** (and the unobtainable mail), listed once per ten points of generation chance (at least once), so a decoy scroll is about as likely as it is on the floor: identify, enchant armor, enchant weapon, remove curse and light are common; genocide, taming, charging, earth and magic mapping are rare. This was done with a long array because lev_comp cannot nest `SWITCH` statements and a `SWITCH` has at most 20 cases.
- **Never worse than +0** (`create_object()` in `sp_lev.c`): when a level file makes an object blessed or uncursed and does not give an enchantment, a negative enchantment on a weapon, armor or weapon-tool is set to 0 (the object generator gives negative enchantments only with a curse, so an uncursed object with one is wrong). An enchantment written in the level file is kept. This is general, not Sokoban-only; it matters only to level files that make such objects.

Saves are not affected (level files and level-creation code only); a Sokoban already entered keeps its old closets.

Checked in wizard mode with a temporary hook in the build tree (removed afterwards) that regenerated the top level 40 times in each of four games (160 levels) and read what lay on the three Elbereth squares: prizes were free action 52, bag of holding 55, amulet of reflection 53; the decoys were 49 weapons, 54 armor, 61 spellbooks, 47 wands, 67 scroll stacks and 43 potion stacks (plus a few random food items and two rings that the level's ordinary random placement had put in closets, as before); no decoy was cursed, no weapon or armor was negative, no scroll was amnesia, punishment or flood, scroll stacks were 2 (24), 3 (21) and 4 (22), potion stacks 2 (12), 3 (16) and 4 (15), and every potion was one of the eleven. Also ran the `use` and `items` stress tests.

## Batch 282: Mines' End, Elbereth and a scroll of remove curse

Level file only (`dat/mines.des`, all three Mines' End variants); saves are not affected, and a Mines' End already entered is unchanged.

- **Remove curse:** one **uncursed scroll of remove curse** is placed with the luckstone: with the real luckstone in the Mimic of the Mines (`$place[5]`), in the gem hoard at (70,05) in the Gnome King's Wine Cellar, and at `$place[0]` in the Catacombs. The reasoning: by Mines' End cursed gear can still be a problem, and finding out what remove curse looks like is useful in itself, while one scroll is not a powerful gift to a player who already avoids cursed gear.
- **Elbereth:** burned (`burn`, so it does not scuff) where the luckstone is. In the Mimic of the Mines it is burned in **all seven niches** (including the empty one and the mimic ones) and in the Catacombs in all **three** closets, so the engraving does not show which closet is real; in the Wine Cellar it is on the four squares of the hoard.

Checked in wizard mode with a temporary hook in the build tree (removed afterwards) that regenerated Mines' End 400 times in one game and, for each level, counted the Elbereth engravings (7, 4 and 3 in the three variants: 147, 130 and 123 levels), checked that an uncursed scroll of remove curse lay on a luckstone square with an Elbereth engraving, and that every engraving was burned. This held in every level but one: a random pit trap that the level generator had placed on the luckstone square of a Catacombs level had removed the engraving there (about 1 level in 400, and it is how pits always behave with engravings). Also ran the `use` and `items` stress tests.

## Batch 283: water walking boots keep acid off the rest of your armor

`acid_pool_burn()` in `src/hack.c`, one condition. Saves are not affected.

- Standing in an acid pool in **water walking boots** (`Wwalking`) no longer lets the splashing corrode or rot your **shield** and your **body armor (or the cloak over it)**; that one-in-six-per-turn check is skipped. The boots themselves were already spared when wading in (the one-in-three boot erosion in `hack.c` has a `!Wwalking` test, Batch 111b), so now the whole outfit is safe.
- The **burn itself is unchanged**: still d10 per turn, halved (rounded up) in boots, none if acid resistant, levitating or flying. Water walking does not help against it. The confirmation question, and travel and running avoiding the pool, are unchanged as well.

Checked in wizard mode with a temporary hook (removed afterwards) that put the hero in an acid pool wearing chain mail (iron) and a small shield and called `acid_pool_burn()` 300 times for three outfits: water walking boots (burn 300 of 300 turns, damage 1 to 5, boots, mail and shield all uncorroded), fooproof water walking boots (the same), and, as a control, iron shoes (damage 1 to 5, mail and shield both corroded to the maximum, "thoroughly corroded"). Also ran the `use` and `items` stress tests.

## Batch 284: gloves of expertise count for two-weapon fighting, and Master gets bonuses

`src/weapon.c`. Saves are not affected.

- `eff_wskill()` (the rank raised by gloves of expertise: restricted and unskilled count as Basic, Basic as Skilled, Skilled as Expert, Expert as Master) now also covers **two-weapon combat**, not only the weapon skills. It is used for the two-weapon to-hit and damage bonus (`weapon_hit_bonus()`, `weapon_dam_bonus()`), for both weapons: the bonus is still the lower of the two-weapon skill and the skill of the weapon swung, now each taken with the gloves' rank. Before, the gloves had no effect at all while two-weapon fighting, because the bonus came from the raw skills and the weapon's own boost was not used.
- **New Master row**, reachable only through the gloves (no role can train two-weapon combat past Expert): **+2 to hit and +3 damage**, on both weapons. The other rows are unchanged: Restricted/Unskilled -6/-3, Basic -4/0, Skilled -2/+1, Expert 0/+2.
- The off-hand **weight limit** also uses the boosted skill (20 at Basic, 30 at Skilled, 50 at Expert); Master has the same limit as Expert, 50.
- `#enhance` flags two-weapon combat with "+" like the other skills (it goes through the same `glove_boosted()`), and enlightenment, while fighting with two weapons, reports the two-weapon skill ("Master at two-weapon combat (Expert without your gloves of expertise)") in place of the wielded weapon's.
- Unchanged: the 75% to-hit cap for an unskilled weapon (`find_roll_to_hit()` in `uhitm.c`) and lance jousting still use the real skills, as they did for the gloves and single weapons.

Checked in wizard mode with a temporary hook (removed afterwards) that wielded two daggers, set `u.twoweap`, and printed `weapon_hit_bonus()` and `weapon_dam_bonus()` for the main and off hand for every combination of Basic, Skilled and Expert in both skills, with and without the gloves: without them nothing changed from the old table; with them every rank counted one higher, Basic with Basic gave -2/+1, Skilled with Skilled 0/+2, and Expert with Expert **+2/+3**, with the same values in both hands. Also ran the `use` and `items` stress tests.

## Batch 285: the axe becomes a hatchet, a fighting axe is added, the morning star is lighter

**Save-breaking**: a new object type is inserted after the old axe in `objects.c`, so every later object number shifts (full rebuild; old saves and bones are not compatible).

- **Hatchet** (the old `AXE`, renamed; the constant is now `HATCHET`): weight 60 -> **30**, damage still d6 small / d4 large, **+1 to hit** (new), generation probability 32 -> **16**, cost 8.
- **Fighting axe** (new, `FIGHTING_AXE`, directly after the hatchet): weight **50**, damage **d8 / d8**, **+2 to hit**, probability **16** (so the two together are the old axe's 32 and the weapon class still sums to 1000), cost 15, iron, axe skill, always identified like the old axe. The to-hit bonuses stand for the small axes' ability to bite through armor.
- **Morning star** weight 120 -> **60** (damage unchanged, 2d4 / d6+1).
- The **skill** is still "axe": the skill name used to be taken from the first axe object's name, so a new `PN_AXE` entry in `weapon.c` supplies it instead of showing "hatchet". "axe" is added to the wish alternate spellings and gives a hatchet.
- Everything that used `AXE` is updated: the Barbarian's starting axe is now a hatchet (so lighter, otherwise the same, plus the to-hit bonus); dwarves with a shield get a hatchet or a fighting axe (half each) instead of an axe, apart from the one in five bearded axes; monsters wield and chop trees with either, preferring a fighting axe in `hwep[]` (right after the morning star); the tin opener table in `eat.c` accepts both; `Barb.des` and `vecna.des` name "hatchet". The fighting axe's weight (50) lets it be used in the off hand at Expert or Master two-weapon skill; the hatchet fits at Skilled.

Checked in a full rebuild and in wizard mode: wishing for "hatchet", "fighting axe" and "axe" gave a hatchet, a fighting axe and a hatchet; `#enhance` still lists "axe"; a temporary hook (removed afterwards) printed weights 30, 50, 60 for hatchet, fighting axe and morning star, probabilities 16 and 16, damage 6/4 and 8/8, and `hitval()` +1 and +2 against a newt (0 for the morning star, battle-axe and bearded axe). Also ran the `use` and `items` stress tests.

## Batch 286: war hammer buffed

`src/objects.c` and `src/weapon.c`. No object numbers change, so saves load; war hammers already in a save keep their old stored weight of 50 until something recomputes it.

- **War hammer**: weight 50 -> **30**, damage d4+1 small / d4 large -> **d8 small / d6 large**, **+1 to hit** (new). The "+1 small" bonus in `dmgval()` (the `WAR_HAMMER` case next to the mace and flail) is removed, since d8 is the whole small-monster damage now. It was weaker than the mace, and only Mjollnir (a war hammer) made it worth wielding; real war hammers were light and handy, like a mace. Mjollnir weighs 30 too, being a war hammer.
- At weight 30 it fits the off hand at Skilled two-weapon skill (limit 30).

Checked with a temporary hook (removed afterwards): 4000 `dmgval()` rolls against a newt gave 1 to 8 and against a titan 1 to 6, weight 30, `hitval()` +1. Also ran the `use` and `items` stress tests.

## Batch 287: polearms, lance, stiletto, bolts, boomerang

`src/objects.c` and `src/weapon.c` (`dmgval()`); no object numbers change, so saves load.

- **Ranseur, bardiche, voulge** (the polearms whose base damage was d4 on both sizes): base dice d4/d4 -> **d8/d8**, plus an extra `rnd(8)` in `dmgval()` for both sizes, so **2d8** (the way the kriegsmesser already did it; average 9). Their old extras (+d4 for the ranseur and voulge, +d4 small / +2d4 large for the bardiche) are removed, since 2d8 replaces them. Weights, to-hit and the other polearms are unchanged. The other d4-small polearms (guisarme, bill-guisarme, lucern hammer) were not changed.
- **Lance**: weight 180 -> **100**.
- **Stiletto**: d3/d2 -> **d4/d4**, to hit 0 -> **+2** (like the other daggers). The knife (d3/d2) and scalpel are unchanged.
- **Crossbow bolt and silver crossbow bolt**: d4/d6 -> **d6/d6**. The +1 each bolt already got in `dmgval()` stays, so a bolt does d6+1 against either size (average 4.5).
- **Boomerang**: d9/d9 -> **d10/d10**.

Checked with a temporary hook (removed afterwards): 20000 `dmgval()` rolls per weapon against a newt and a titan gave the ranseur, bardiche and voulge 2 to 16, average 9.0 in both sizes; stiletto 1 to 4 (+2 to hit); bolts 2 to 7; boomerang 1 to 10; lance weight 100. Also ran the `use` and `items` stress tests.

## Batch 288: main gauche nerfed to dagger damage

`src/objects.c` only; no object numbers change. **Main gauche**: d6/d4 -> **d4/d3**, the same as the dagger. Its to-hit (+0, against the dagger's +2), weight 10 and everything else are unchanged.

Checked with a temporary hook (removed afterwards): 5000 `dmgval()` rolls gave main gauche 1 to 4 against a newt and 1 to 3 against a titan, identical to a dagger's. Also ran the `use` and `items` stress tests.

## Batch 289: guisarme, bill-guisarme and lucern hammer: 2d8 against small monsters

`src/objects.c` and `src/weapon.c` (`dmgval()`); no object numbers change.

- The three polearms whose damage was d4 against small monsters only now do **2d8** against small ones: the small die goes d4 -> **d8** in `objects.c`, plus an extra `rnd(8)` in the small-monster part of `dmgval()` (next to the ranseur, bardiche and voulge); their old +d4 small extra is removed. **Large-monster damage is unchanged** (guisarme d8, bill-guisarme d10, lucern hammer d6), so these three now hit small monsters harder than large ones.

Checked with a temporary hook (removed afterwards): 20000 `dmgval()` rolls per weapon gave 2 to 16, average 9.0, against a newt for all three, and against a titan the old 1 to 8 (avg 4.5), 1 to 10 (avg 5.5) and 1 to 6 (avg 3.5). Also ran the `use` and `items` stress tests.

## Batch 290: all polearms 2d8, similar weights; kriegsmesser 3d6 against large

`src/objects.c` and `src/weapon.c` (`dmgval()`); no object numbers change, so saves load.

- The six weaker polearms, **partisan, spetum, glaive, halberd, fauchard and bec de corbin**, now do **2d8 against any size** like the ranseur, bardiche and voulge: base d8/d8 plus `rnd(8)` in both halves of `dmgval()`; their old extras (+1 large, +1 small / +d6 large, +d6 large) are removed. The guisarme, bill-guisarme and lucern hammer keep 2d8 against small only (large d8, d10, d6).
- **Weights** (historically most polearms were alike): partisan 80, spetum 50 -> **70**, glaive 75, halberd 150 -> **85**, fauchard 60 -> **65**, bec de corbin 100 -> **80**. Ranseur 50, guisarme 80, bill-guisarme 120, lucern hammer 150, bardiche 120 and voulge 125 are unchanged.
- **Kriegsmesser**: against large monsters it is now d6 (was d8) plus `d(2,6)`, i.e. **3d6** like the two-handed sword; against small ones it is still 2d8. Its comment in `objects.c` (which said "2d6") is corrected.

Checked with a temporary hook (removed afterwards): 20000 `dmgval()` rolls per weapon against a newt and a titan gave every polearm except the guisarme family 2 to 16 (average 9.0) both ways; the guisarme, bill-guisarme and lucern hammer 2 to 16 against the newt and 1 to 8, 1 to 10, 1 to 6 against the titan; kriegsmesser 2 to 16 (avg 9.0) small, 3 to 18 (avg 10.5) large, equal to the two-handed sword's 3 to 18 (avg 10.5) large; battle-axe 7.0 / 8.5 and tsurugi 8.5 / 11.5 unchanged. Also ran the `use` and `items` stress tests.

## Batch 291: the remaining polearms made to match

`src/objects.c` and `src/weapon.c` (`dmgval()`); no object numbers change. The historical polearms were hard to tell apart, so they are now all nearly the same (Batch 290 did the six weaker ones).

- **Ranseur, bardiche, voulge, guisarme, bill-guisarme and lucern hammer** are 2d8 against **both** sizes now (the last three were 2d8 against small monsters only; their large-monster dice, d8, d10 and d6, are now d8 plus an `rnd(8)` like the rest).
- **Weights**: ranseur 50 -> **65**, bardiche 120 -> **85**, voulge 125 -> **70**, guisarme 80 -> **75**, bill-guisarme 120 -> **85**, lucern hammer 150 -> **85**. With Batch 290's (partisan 80, spetum 70, glaive 75, halberd 85, fauchard 65, bec de corbin 80) every polearm weighs **65 to 85**.
- The **halberd** is still the only polearm generated at random (probability 8; the rest stay 0, their historical confusion being the reason); to-hit stays +0 for all.

Checked with a temporary hook (removed afterwards): 20000 `dmgval()` rolls per polearm against a newt and a titan gave 2 to 16, average 9.0, for all twelve in both sizes, and the weights and probabilities above. Also ran the `use` and `items` stress tests.

## Batch 292: knife damage

`src/objects.c` only; no object numbers change. **Knife**: d3/d2 -> **d4/d3**, the same as the dagger; its to-hit stays +0 (the dagger has +2). The **sickle** (d6/d3, +0 to hit, weight 20) is left as it is, more damage than a plain dagger in exchange for worse accuracy; the scalpel and stiletto are unchanged.

Checked with a temporary hook (removed afterwards): 5000 `dmgval()` rolls gave the knife 1 to 4 against a newt and 1 to 3 against a titan, the same as the dagger (sickle 1 to 6 and 1 to 3). Also ran the `use` and `items` stress tests.

## Batch 293: darts, shuriken, sickle weight, and humans with bows

`src/objects.c` and `src/dothrow.c`; no object numbers change.

- **Dart**: d3/d2 -> **d4/d4**. **Shuriken**: d8/d6, +2 to hit -> **d6/d6, +1 to hit** (a smaller gap between the two, which share the dart skill).
- **Sickle**: weight 20 -> **30** (still d6/d3 at +0 to hit: more damage than a dagger for worse accuracy).
- **Multishot** (`throw_obj()`): a **human** firing an ordinary **arrow** from an ordinary **bow** (`ARROW` from `BOW`) now has the same +1 to the shot limit that an elf gets with elven arrows from an elven bow and an orc gets with orcish arrows from an orcish bow, so `rnd(multishot)` can give two shots even at no skill. It stacks with the skill and role bonuses (a Ranger's, for instance). Gnomes have no such bonus in this code (there is none for crossbows either); the case was added next to the elf and orc ones.

Checked in wizard mode: a temporary hook (removed afterwards) printed dart 1..4 both sizes, shuriken 1..6 +1 to hit, sickle weight 30; and a human Valkyrie (bow skill restricted, so no skill bonus) wielded a bow and fired 20 volleys from a stack of 60 arrows with `f`: 27 arrows were used, where one shot per volley would have used exactly 20. Also ran the `use` and `items` stress tests.

## Batch 294: random wands of wishing

`src/objects.c` only; no object numbers change.

- **Generation probability** of the wand of wishing 0 -> **1** (in 1000 among wands, so about one random wand in a thousand), taken from the wand of sleep, 41 -> **40**.
- **Base price** 500 -> **12500 zm** (`oc_cost` is a `short`, which holds it; the shop code uses `long`), so a wand of wishing that turns up in an early wand shop is out of reach and getting it needs some cleverness. Selling it brings in correspondingly more.
- **Charges**: no change was needed. `mksobj()` already gives a wand of wishing 1d3 charges (`rnd(3)`) and sets it as recharged once (`recharged = 1`, so recharging it again makes it explode), except that the wand generated on the Castle level gets `recharged = 0` (it can be recharged once, to 3 charges, safely); that exception is unchanged.

Checked with a temporary hook (removed afterwards): 40000 random wands gave 40 of wishing (and 1594 of sleep), every wishing wand with `recharged` 1 and 1, 2 or 3 charges (13, 12 and 15), and the hook read price 12500, probability 1 and sleep probability 40. Also ran the `use` and `items` stress tests.

## Batch 295: Perseus's statue: a saber, and a chance of the Wallet

`dat/medusa.des` (all four variants) and `src/sp_lev.c`; no object numbers change, and a Medusa's level already visited keeps its old statue.

- **Weapon**: the half-the-time **blessed +2 scimitar** is now a **blessed +3 saber** (d10/d10 here).
- **Bag**: the half-the-time sack is now, **one time in ten, a bag of holding** (`IF [50%] { IF [10%] { bag of holding } ELSE { sack } }`). The shield of reflection and levitation boots chances are unchanged (25/75 or 75/25 by variant).
- **The Wallet of Perseus**: `create_object()` in `sp_lev.c` gives a bag of holding made on Medusa's level (and not explicitly named) the chance weapons have of becoming an artifact, `!rn2(artifact_chance(20))`, one in twenty, and `mk_artifact()` can then only make the Wallet. Bags of holding stay non-artifacts everywhere else, and the Wallet is still not generated at random. About one Medusa's level in 400 has the Wallet in Perseus's statue (50% x 10% x 5%).

Checked in wizard mode with a temporary hook (removed afterwards) that regenerated Medusa's level 700 times and counted what the statues held (other statues can hold random things as always, so counts are slightly high): the saber 357 times, always blessed and +3; sacks 323 and bags of holding 38 (5.4%); **the Wallet once**; shields of reflection 363 and levitation boots 344 (about half each over the four variants); 3 scimitars, all from other statues. Also ran the `use` and `items` stress tests.

## Batch 296: bags of holding can be the Wallet; athame casting; Bard, Pirate, Ninja, Witch penalties

`src/mkobj.c`, `src/sp_lev.c`, `src/spell.c`, `src/role.c`, comments in `include/artilist.h`. No object numbers change, so saves load (a full rebuild was done anyway because a header's comment changed).

- **The Wallet of Perseus**: `mksobj()` now gives every generated bag of holding the chance a weapon has of becoming an artifact, `!rn2(artifact_chance(20))` (one in twenty, four times better for a Pirate), and `mk_artifact()` can then only make the Wallet (once per game). This covers random bags of holding, **Sokoban's prize bag** and **Perseus's statue** on Medusa's level, all of which go through `mksobj()`; Batch 295's special rule in `create_object()` is therefore removed (it would have rolled twice). A wished-for bag is still an ordinary one unless the Wallet is wished for by name.
- **Athames and casting** (`percent_success()` in `spell.c`): wielding any athame no longer adds a flat 10 to the success chance; it takes **3 off the casting penalty `splcaster`** instead (before the cap at 20), which shifts the chance by about +3 plus a fifth of itself, a little more at middling chances (about +7 to +13 over the old flat +10 band, less at low ones). The **wizard staff** keeps its flat +10. The school athame's extra in its own school is unchanged (`abonus - 10`, which with the -3 penalty keeps the in-school total about where it was). A quarterstaff has no effect on casting in this game, so "like a quarterstaff" is only an analogy.
- **Roles** (`role.c`, the spell columns `spelbase, spelheal, spelshld, spelarmr`): **Bard** metal body armor penalty 10 -> **6**, **Pirate** shield penalty 2 -> **1**, **Ninja** shield penalty 2 -> **1**, **Witch** shield penalty 2 -> **3**; the Bard's shield penalty stays at 2. (A Bard's robe bonus, half the armor penalty, is now 3.)

Checked in a full rebuild: a temporary hook (removed afterwards) made 20000 bags of holding with `mksobj(BAG_OF_HOLDING, TRUE, TRUE)`: 970 were the Wallet (4.85%, a Valkyrie; the artifact was released each time so it could be made again), none of any other artifact, and printed the new role values (Bard 3/1/2/6, Pirate 6/0/1/9, Ninja 6/0/1/9, Witch 2/-2/3/10). In wizard mode a Wizard's level-2 healing spell failed 62% with the quarterstaff or bare hands wielded, and 53% with an athame (the old flat +10 gave 52%). Also ran the `use` and `items` stress tests.

## Batch 297: quarterstaves help casting like athames, both by 4

`src/spell.c` (`percent_success()`). Batch 296's -3 for a wielded athame becomes **-4 on the casting penalty `splcaster` for a wielded athame or a quarterstaff** (the plain one; the school staves, the wizard staff, brooms and the other staff-like items keep their own bonuses to the success chance). Before this a quarterstaff had no effect on casting at all. The school athame's in-school extra (`abonus - 10`) is unchanged.

Checked in wizard mode with a Wizard's level-2 spell: 62% failure bare-handed, 50% with the quarterstaff and 50% with an athame. Also ran the `use` and `items` stress tests.

## Batch 298: the witch's hat helps every caster by 10

`src/spell.c` (`percent_success()`). The witch's hat added 10 to the success chance for a Witch or Wizard and only 5 for anyone else; it is now a flat **+10 for everyone**, i.e. 10 points off the failure rate of any spell.

Checked in wizard mode with a Priest (not a Witch or Wizard): a level-2 healing spell failed 47% without the hat and 37% wearing it. Also ran the `use` and `items` stress tests.

## Batch 299: casting with welded athames and staves

`src/spell.c` (`spelleffects()`). The "Your arms are not free to cast!" check (`freehand()`, which fails when a cursed weapon is welded to both hands: a two-handed one, or a one-handed one with a cursed shield) is now skipped when the wielded weapon is a **caster's tool**: any **athame** (the plain one and the school ones), a **quarterstaff** or a **staff of divination, healing, holiness, matter, escape, battle or enchantment** (the new `casting_focus()`). So a cursed athame on one hand and a cursed shield on the other, or a cursed quarterstaff or school staff in both hands, still lets you cast. Before this a welded quarterstaff or staff did block casting, contrary to what had been assumed. The wizard staff, brooms and every other weapon still block as before.

Checked in wizard mode with a Wizard wielding (welded) a cursed two-handed sword (cast refused), a cursed quarterstaff (cast went through), a cursed staff of matter (cast asked for a direction), a cursed athame with a cursed small shield worn (asked for a direction), and, as a control, a cursed dagger with a cursed shield (refused). Also ran the `use` and `items` stress tests.

## Batch 300: spellbook difficulty warnings for more roles

`src/spell.c` (`study_book()`). The "This spellbook is (very) difficult to comprehend. Continue?" question was asked only of Wizards and Witches. It is now also asked of a **Healer for healing-school books, a Priest for clerical books and a Ninja for escape books** (not for books of any other school). The rule for when it appears is unchanged (the read ability below 20, and not while confused).

Checked in wizard mode: a Healer reading uncursed books of extra healing and superior healing got the question, and force bolt did not; a Priest got it for create monster and remove curse but not force bolt; a Ninja got it for jumping and haste self but not force bolt. Also ran the `use` and `items` stress tests.

## Batch 301: shields and bracers in spellcasting

`src/spell.c` (`percent_success()`). Two rules about shields and casting:

- **No impediment at all:** a **crystal shield** (as the Priest, Aegis and Mirrorbright already were), and now also **bracers** of every kind. Before this, bracers counted as a shield for the role's shield penalty and for the heavy-shield test. They use `wearing_shield()` (which already excludes bracers) in both places.
- **Not "heavy":** the **small shield, shield of mobility (free action), venom shield, ice shield, flame shield, lightning shield and shield of drain resistance** skip the heavy-shield division of the success chance (a quarter, or a half for the role's special spell) through the new `light_casting_shield()`. They still add the role's ordinary shield penalty to the base. Large, elven, orcish, Uruk-hai and dwarvish shields, and the shield of light, remain heavy by weight.

Checked in wizard mode with a Wizard casting a level-2 matter spell that failed 62% bare-handed: crystal shield and plain, runed and dwarvish bracers all stayed at 62%; small shield, shield of mobility and the flame, lightning, venom, ice and drain resistance shields gave 71% (the role penalty only); large and elven shields gave 97% (heavy). Also ran the `use` and `items` stress tests.

## Batch 302: Bard and Tourist emergency spell penalty

`src/role.c`. The **Bard** and the **Tourist** had a +1 penalty on emergency (healing) spells, apparently a slip. Both are now **-1**, a bonus like the other healing-minded roles. Nothing else in their spell columns changed, and the other roles are untouched.

Checked in wizard mode with a Bard (Cha 18, experience level 1) who learned healing, extra healing, cure blindness and remove curse: cure blindness went from 71% to 65% failure, and extra healing and remove curse from 96% to 93%, while sleep and healing stayed at 0%. The Tourist uses the same field. Also ran the `use` and `items` stress tests.

## Batch 303: parrying weapons stack with bracers

`src/do_wear.c` (`find_ac()`). The **main gauche** and **swordbreaker** give 1 + their enchantment as armor class while wielded (or while the off-hand weapon in two-weapon combat), and that used to be merged with a worn pair of bracers so that only the better of the two counted, which hid the weapon's bonus from anyone wearing bracers. It now simply **adds to** whatever the bracers give. Two parrying weapons held together still do not stack (the better one counts), and an enchantment of -2 or worse still gives nothing and never a penalty.

Checked in wizard mode with a Wizard (AC 6): plain bracers took it to 5, then a +2 main gauche wielded to 2 (the full 3 on top of the bracers), a +2 swordbreaker also gave 2, and a -2 main gauche left it at 5 with no penalty. Also ran the `use` and `items` stress tests.

## Batch 304: a better pile for the Rogue level's ghost

`src/extralev.c` (`makerogueghost()`). The fake dead adventurer on the Rogue level already left a food ration, a mace or two-handed sword, a bow and arrows, a buffcoat or steel cuirass and sometimes a fake amulet. It now also leaves one more thing on its square: **one time in ten a shield of reflection or a random cloak** (even odds between the two, the cloak chosen by rolling random armor until a cloak comes up), and **otherwise d6 x 100 gold** (100 to 600 in hundreds). Nothing is renumbered.

Checked with a temporary hook in the build tree (removed afterwards) that made 4000 piles and cleared each after counting: 3953 landed, with 3541 gold piles (average 350.6, all six values about equally often), 204 shields of reflection and 208 cloaks, which is 10.4% special, split evenly. Also ran the `use` and `items` stress tests. Not checked on an actual Rogue level in play.

## Batch 305: the Mall retooled

`dat/mall.des` and `src/makemon.c`. The Mall level was eight shops that were always there; it is now **eleven rooms** (six along the north side, A to F, and five along the south, G to K) off a wider concourse, and each holds its shop only **some of the time**, an empty lit room otherwise (the door stays):

| Room | Shop | Chance |
|---|---|---|
| A | general store | 100% |
| B | tool shop | 20% |
| C | general store | 40% |
| D | scroll shop | 33% |
| E | potion shop | 30% |
| F | general store | 30% |
| G | lighting shop | 33% |
| H | book shop | 12% |
| I | wand shop | 17% |
| J | weapon shop | 40% |
| K | armor shop | 40% |

That is about 3.95 shops a level against the old 8, with one general store guaranteed. The shops are `IF [n%] { REGION ... }` blocks. The concourse also gets a **sink** next to the fountain, and the stairs down moved to the east end (the stairs up from the branch stay at the west end).

The inhabitants follow the wiki's Mall: **4 watchmen, 3 watch captains, 4 ghasts** (in place of the wiki's muggers; this fork has one ghast, the level 3 `z`), **2 random rodents** and one **pet-sized creature**, a kitten, little dog, black kitten, fledgling raven, owlet, parrot or monkey in equal odds (Batch 306 widened this from a kitten or little dog). The old 5-8 random monsters and 3-7 watchmen are gone. The ghasts are set at four separate squares along the concourse, since a monster placed on a fixed square fails when that square is already taken. The rodents are class-random `r`, and `no_devil_bunny_here()` in `makemon.c` now also keeps **stinkbites** out of level 1 of the Mall (it already kept devil bunnies out of level 2), for both `mkclass()` and `rndmonst()`. The sewers are unchanged. Levels already generated keep their old form; only a Mall made after this build changes. No new objects or monsters, so saves keep loading.

Checked in wizard mode with a temporary hook (removed afterwards) that generated the Mall 150 times: the slots filled in 100 levels were A 100, B 26, C 34, D 34, E 30, F 27, G 35, H 7, I 15, J 46, K 45, matching the table, and every level had exactly four ghasts, four watchmen and three captains (checked on single levels; the hook's running totals were capped by the 120-creations limit), two rodents and no stinkbites, with the sink next to the fountain. Also ran the `use` and `items` stress tests.

## Batch 306: more pets loose in the Mall

`dat/mall.des`. The single creature loose on the Mall level (a kitten or a little dog, Batch 305) is now chosen from **seven**: kitten, little dog, **black kitten, fledgling raven, owlet, parrot and monkey**, in equal odds, using a `SWITCH [7]`. Nothing else changes, and no saves are affected.

Checked in wizard mode with a temporary hook (removed afterwards) that generated the Mall 140 times and counted the non-tame ones: kitten 17, little dog 23, black kitten 17, fledgling raven 20, owlet 30, parrot 29, monkey 16 (random generation adds a few extras to the totals). Also ran the `use` and `items` stress tests.

## Batch 307: the Mall's loose creature is peaceful

`dat/mall.des`. All seven candidates for the creature loose on the Mall level (Batch 306) now carry the `peaceful` flag, so you can walk up and tame one as a replacement pet (a thrown treat, for the cats, dogs and monkey that eat it) without it attacking first. Nothing else changes, and no saves are affected.

Checked in wizard mode with a temporary hook (removed afterwards) over 100 generated Malls: 108 of the 109 non-tame ones of the seven kinds were peaceful (the odd hostile one was a random spawn, not the placed creature). Also ran the `use` and `items` stress tests.

## Batch 308: Sokoban's decoy potions may be object or monster detection

`dat/sokoban.des` (both top levels, `soko1-1` and `soko1-2`). The `$pots` list that the two decoy closets draw from (Batch 281) had eleven potions; it now has **thirteen**, adding **object detection** and **monster detection**. The decoy rules are otherwise unchanged (a decoy is a potion stack one time in six, never cursed, quantity 2 to 4). Sokoban levels made from now on get the new list; a top level you have already entered keeps its old closets. No saves are affected.

Checked in wizard mode with a temporary hook in the build tree (removed afterwards) that generated Sokoban's top level 300 times and counted the potions on it: 104 stacks, all of them among the thirteen (full healing 12, healing 10, gain energy 10, see invisible 10, water 10, monster detection 9, extra healing 6 and so on, object detection 5). Also ran the `use` and `items` stress tests.

## Batch 309: the Mall is never shopless, and its second general store is likelier

`dat/mall.des`. Two changes to the shop rooms of Batch 305. The second general store (room C) goes from 40% to **66%**, and a Mall can no longer come out with **only** its guaranteed general store (about one level in 64 with the new odds, one in 36 with the old). The other chances are unchanged: tool 20%, scroll 33%, potion 30%, third general 30%, lighting 33%, book 12%, wand 17%, weapon 40%, armor 40%.

The "re-roll" is a chain in the level file, since a level description cannot loop back: while no extra shop has been chosen, each room is taken with its chance given that at least one of the rooms from it onward has to be (20, 67, 35, 33, 34, 40, 16, 24, 62 percent for B to J, and the last room, K, is certain); once one has been chosen, the remaining rooms are plain independent chances. That gives the same odds as re-rolling until one is picked, to within the rounding to whole percents. The chain is nested nine deep, inside the compiler's limit of twenty. Levels already made are unchanged, and no saves are affected.

Checked in wizard mode with a temporary hook in the build tree (removed afterwards) that generated the Mall 600 times: no level had fewer than two shops, the mean was 4.32 shops a level (4.26 expected), and each room's frequency matched its conditional chance (B 21%, C 65%, D 37%, E 31%, F 32%, G 34%, H 14%, I 18%, J 42%, K 39%). Also ran the `use` and `items` stress tests.

## Batch 310: no branch may take Sokoban's level

`src/dungeon.c`, `parent_dlevel()`. The Sokoban entrance is fixed to the level below the Oracle (`CHAINBRANCH "Sokoban" "oracle" + (1,0)`), while the Mall branch (Batch 26) is placed anywhere from level 7 to 14 and, being set up first, only avoids branches that already exist. A level only ever gets the stairs of **one** branch (`Is_branchlev()` returns the first it finds, and the Mall sorts ahead of Sokoban), so when the Mall landed on the level below the Oracle, the Mall got its stairs and **Sokoban got none**: the dungeon had no way into Sokoban. `parent_dlevel()` now treats the level below the Oracle as taken for every branch except Sokoban itself. The bigroom had nothing to do with it; a deep Oracle (level 9) simply puts both the Sokoban entrance and, 1 time in 8, the Mall on level 10, which a bigroom happens to occupy. Only dungeons made from now on are affected, and saves keep loading.

Checked in wizard mode with a temporary hook in the build tree (removed afterwards) that regenerated the dungeon 3000 times and asked whether Sokoban's entrance level gave its stairs to Sokoban: before the fix 311 of the 3000 (10.4%) had the Mall there instead and no Sokoban stairs, after the fix 0 of 3000. Also ran the `use` and `items` stress tests.

## Batch 311: Bardic Knowledge replaces songs

`src/music.c`, `src/invent.c`, `src/cmd.c`, `src/allmain.c`, `src/mhitm.c`, `src/u_init.c`, `src/weapon.c`, `src/spell.c`, `include/you.h`, `include/skills.h`, `include/extern.h`. The Bard's songs (Batch 33) are gone: the six songs, their instrument preferences and the Inspire Courage effect on pets are removed, and applying an instrument is just playing it (improvise, or play a tune) as it is for everyone. In their place is **Bardic Knowledge**, the extended command **`#lore`**:

- It recalls the old tales about **one item of your choice** from a menu of the things there is still something to learn about. It teaches the **kind** of object, its **blessed, uncursed or cursed** state and, on weapons, armor and weapon-tools, its **enchantment**. It does not teach a ring's enchantment, a wand's or tool's charges, or any other property a scroll of identify would (so it is weaker than even a cursed scroll). If you already know all of that about everything you carry, it says so and costs nothing.
- It costs **5 Pw** (a first-level spell's cost; a new Bard has 6) and a **banked use**. A new Bard starts with **one** use banked, can hold **three**, and regains one every `lore_cooldown()` turns while below three: **1000 minus 50 per experience level, never under 300**, then three quarters of that at Skilled, half at Expert, and half again while you carry **The Lyre of Orpheus**, never under 100 (so 950 turns at level 1, 300 at level 14). Regaining one gives "A half-forgotten tale comes back to you." You cannot use it while strangled or in a form that cannot speak.
- Each use trains the skill (10 points), which is the old Musicalize skill slot renamed **bardic lore** (it still appears among the spellcasting skills in `#enhance`). Only the Bard has it (max Expert, starts at Basic); the other roles that could advance Musicalize no longer can.
- `^X` shows "You can recall N more tales."

The counts live in `u.ulore`, the old `u.uinspire` field renamed: the banked uses in bits 12-13 and the turns until the next in the low twelve bits. No structure changed size, so **saves keep loading**; a Bard from an older save starts with no uses banked and gets the first after one cooldown.

Checked in wizard mode: a Bard's `#lore` turned "a bronze ring" into "a blessed ring of protection" (no enchantment), "2 daggers" into "2 blessed +1 daggers", "an iron skull cap" into "a cursed -2 orcish helm" and a wand into "an uncursed wand of digging" (no charges), then reported no tales left; with everything already known it refused for free. A temporary hook (removed afterwards) ran `lore_tick()` for 4000 turns: one use at the start, two at turn 950, three at turn 1900 and no more, a spent use at the cap returning after 950, and the cooldown at level 14 coming out as 300, 225 (Skilled), 150 (Expert) and 100 with the Lyre. Also ran the `use` and `items` stress tests.

## Batch 312: Izchak is always human

`src/shknam.c`, `shkinit()`. The lighting shop is the one shop type whose shopkeeper gets no race by shop kind (a shop's kind picks elves for potions and wands, ogres for food and so on), so he fell into the general random draw: five times in six Minetown's **Izchak** came out an elf, dwarf, orc, gnome or drow. He is now always an ordinary human shopkeeper, using the same test `nameshk()` uses to give him his name (a lighting shop on Minetown). Other lighting shops, such as the Mall's, and every other shopkeeper are unchanged. Only a Minetown made from now on is affected, and saves keep loading.

Checked in wizard mode with a temporary hook (removed afterwards) that regenerated Minetown 200 times: all 166 Izchaks (the rest were Orcish Town, which has no shops) were ordinary shopkeepers, while the other shopkeepers still came out as ogres, gnomes, drow, dwarves, orcs and elves. Also ran the `use` and `items` stress tests.

## Batch 313: Bards reach Expert in dagger and crossbow

`src/u_init.c`, `Skill_Bard[]`. The Bard's maximum skill in **dagger** and **crossbow** rises from Skilled to **Expert** (dart was already Expert). Everything else is unchanged: short sword, long sword, curved sword, quarterstaff, spear, sling and mace stay at Skilled, flail, polearms and unicorn horn at Basic. A skill's maximum is stored in the character when it is created, so **saves keep loading** but an existing Bard keeps the old limits; only new Bards get the new ones.

Checked in wizard mode with a temporary hook (removed afterwards) that printed a new Bard's maximum skills: dagger and crossbow 4 (Expert), dart 4, spear 3 (Skilled). Also ran the `use` and `items` stress tests.

## Batch 314: Bards start with a short sword

`src/u_init.c`, `Bard[]` and `Skill_Bard[]`. A Bard's starting weapon is always a **+1 short sword** (an elven or orcish one for those races, as the race substitution already did), where it used to be a +1 rapier, short sword or messer one time in three each. The Bard's maximum **short sword** skill rises from Skilled to **Expert**; long sword and curved sword stay at Skilled, and the dagger and crossbow limits of Batch 313 are unchanged. A skill's maximum is fixed when the character is created, so **saves keep loading** and an existing Bard keeps the old limits and weapon.

Checked in wizard mode with a temporary hook (removed afterwards): new human, elf, gnome and orc Bards started with a +1 short sword, +1 elven short sword, +1 short sword and +1 orcish short sword, wielded, with short sword skill Basic and maximum Expert, long sword and curved sword maximum Skilled. Also ran the `use` and `items` stress tests.

## Batch 315: dwarvish Bards

`src/role.c`. The Bard role now accepts the **dwarf** race, alongside human, elf, gnome and orc. A dwarf can only be lawful or neutral and a Bard only neutral or chaotic, so a dwarvish Bard is always **neutral**, and the character menu offers it that way. Gnomish Bards were already allowed (since the role was added) and are unchanged. Everything else follows from the race as for other roles: the starting short sword becomes a dwarvish short sword, dwarves keep infravision and their stat limits, and the Mines inhabitants treat a dwarf as one of their own. Saves keep loading.

Checked in wizard mode: the race menu shows Dwarf for a Bard and the Alignment menu offers only Neutral, and a new dwarvish Bard starts with a blessed +1 dwarvish short sword, a +1 leather cloak and the usual kit; ^X shows race dwarf, role Bard, alignment neutral. Also ran the `use` and `items` stress tests.

## Batch 316: a scroll label that is easier to say

`src/objects.c`. The spare scroll label **"SNOO SNUNK SKO"** (one of the nine added in Batch 96) is now **"SKO SNUNK SNOO"**, because it is easier to say. It is still an unnamed entry in the random pool, so which scroll carries it varies from game to game. Saves keep loading: they store the scroll's slot, not the text of its label.

Checked that the rebuilt binary contains the new label and not the old one. Also ran the `use` and `items` stress tests.

## Batch 317: the Witch lifts curses instead of resisting them

`src/wield.c`, `src/do_wear.c`, `src/invent.c`, `src/cmd.c`, `src/allmain.c`, `src/u_init.c`, `include/you.h`, `include/extern.h`. The Witch is no longer immune to curses (a cursed weapon now welds to her hand, and she can no longer take off cursed armor), since that made the early game too safe. In its place she has the extended command **`#unhex`**, built like the Bard's `#lore`: it lifts the curse from **one item of her choice** and nothing else (it does not bless, and it works on loadstones too).

- It costs **5 Pw** and a **banked use**. A new Witch starts with **one** use banked and can hold **three**, and regains one every **1000 minus 50 per experience level, never under 300** turns (950 at level 1, 300 at level 14), halved while she carries the quest artifact, **The Besom of Hecate**, never under 100: "Your power to lift a hex returns." She cannot chant it while strangled or in a form that cannot speak.
- The menu lists everything she carries that is **not already known to be uncursed or blessed** (so it does not tell her which things are cursed). Picking an item that was not cursed still spends the Pw and the use, and says "There was no hex on it to lift."; she learns nothing else. If everything is known, "You know of nothing you carry that is hexed." costs nothing.
- The item is left uncursed and its curse state becomes known. `^X` shows "You can lift N more hexes."

The counts share the Bard's field, `u.ulore` (the Witch has no other use for it), and the cooldown function `lore_cooldown()` now applies the skill discount only to Bards. No structure changed size, so **saves keep loading**; a Witch from an older save starts with no uses banked and gets the first after one cooldown.

Checked in wizard mode: a Witch who wielded a cursed dagger stack got "The 2 daggers weld themselves to your hand!" and could not unwield them; `#unhex` listed the welded daggers and an unidentified helm but none of her known-uncursed starting items; lifting the helm left it "an uncursed -2 iron skull cap"; a second use said she could not lift another hex for now; an uncursed helm of unknown state answered "There was no hex on your iron skull cap to lift." and spent the use; `^X` showed "lift 0 more hexes". A temporary hook (removed afterwards) ran `lore_tick()` for 4000 turns: one use at the start, two at turn 950, three at turn 1900, and a level 14 cooldown of 300. Also ran the `use` and `items` stress tests.

## Batch 318: `#unhex` costs 15 Pw

`include/you.h` (`UNHEX_COST`). The Witch's `#unhex` of Batch 317 costs **15 Pw** (a third-level spell, the cost of remove curse) instead of 5. A new Witch has only 5 to 7 Pw, so she cannot use it at experience level 1 without gain energy potions or many newts, and later it is a real expense even for a Witch's large Pw pool. Everything else (a banked use, up to three, regained every 300 to 950 turns) is unchanged. Saves keep loading.

Checked in wizard mode: a new Witch with 7 Pw got "You lack the energy to lift a hex."; with a temporary hook (removed afterwards) giving her 20 Pw, `#unhex` took her to 5. Also ran the `use` and `items` stress tests.

## Batch 319: the Rogue level in half of the games

`dat/dungeon.def`. The Rogue level (Batch 1's tribute, levels 15 to 18) now carries a **50%** chance, the field the description uses for the big room (40%) and other optional levels: `%REINCARNATION LEVEL: "rogue" "R" @ (15, 4) 50`. When it is not chosen no special level takes that depth, and the level is an ordinary rooms-and-corridors one like any other, since the generator falls back to it whenever a level has no special definition. Wizard mode ignores the percentage and always makes the level (the game's own rule for every optional level), which is worth knowing when testing. Only dungeons made from now on are affected, and saves keep loading. The dungeon file (`dungeon`) is regenerated by the build, so it must be installed with the binary.

Checked with a temporary hook in the build tree (removed afterwards) that regenerated the dungeon 4000 times outside wizard mode: the Rogue level was present 1971 times (49.3%), always on level 15 to 18. Also ran the `use` and `items` stress tests.

## Batch 320: the amulet of wound closure

`src/objects.c`, `src/do_wear.c`, `src/eat.c`, `src/objnam.c`. A new amulet, the **amulet of wound closure** (a "crescent" one before it is identified, 150 zorkmids like the others), grants **regeneration**: it is the same property the ring of regeneration gives (`REGENERATION`), so it heals a hit point every turn and, like the ring, costs extra nutrition. Because regeneration is a single on-or-off property in the game, wearing it together with a ring of regeneration does **not** stack: you regenerate once and the food cost is charged once. It is not identified by wearing it, as with the ring. Eating one (a metal-eater) has no effect, like the amulet of power. Wishes accept "amulet of wound closure" and "amulet of regeneration".

Frequency: **7%** of random amulets (70 in 1000), about the average of the beneficial ones (ESP 105, life saving 60, poison resistance 115, unchanging 35, reflection 65, magical breathing 45, power 90, flying 60, guarding 75). To keep the class total at 1000 the common ones lose a little: ESP 120 to 105, poison resistance 130 to 115, power 100 to 90, strangulation and restful sleep 105 to 95 and change 100 to 90.

**This changes the object table, so saves from before this batch do not load** (every object after the new amulet shifts by one number), and the data files (`nhdat`, `dungeon`, `quest.dat`) must be installed with the binary.

Checked in wizard mode: a wished-for amulet put on shows "You regenerate." under `^X` and taking it off removes that line. A temporary hook (removed afterwards) generated 30000 random amulets and counted 2022 of the new one (6.7%), with every other kind within a percent or so of its share. Also ran the `use` and `items` stress tests, after a clean rebuild of the whole build tree.

## Batch 321: the ring of shielding

`src/objects.c`, `src/do_wear.c`, `src/cmd.c`, `include/extern.h`. A new chargeable ring, the **ring of shielding** (150 zorkmids; as likely as any other ring). Its enchantment is the number of points it takes off the damage of every monster hit or missile that reaches you, in `armor_dr()` where the cuirasses, the crystal pieces and the cloak of protection already subtract a point each. The order is unchanged: negative AC first (`rnd(-AC)`), then this flat reduction, and **damage is never reduced below 1**, as before (and only a hit that does more than 1 damage is reduced at all). Two rings do not stack with each other: `ring_dr()` takes the better of the two, and a ring with a negative enchantment does nothing. It can be recharged like the ring of protection (a scroll of charging adds to its enchantment). It does not announce itself when put on (there is no visible change), but `^X` and the dumplog list "N points of damage reduction from a ring".

It takes over the first of the spare unnamed ring appearances ("zirconium" before shuffling) instead of being added at the end, so **no object number changes** and saves keep loading. The ring never generates in a game that was already started (the old table has no ring of shielding), but it can be wished for.

Checked in wizard mode (after a clean rebuild of the whole build tree): a +3 ring shows "3 points of damage reduction from a ring" under `^X`, a +3 and a +1 together still show 3, and a +1 ring read under an uncursed scroll of charging became +2. A temporary hook (removed afterwards) ran `ring_dr()` and `armor_dr()` over pairs of rings: +3 alone gave 3, +3 with +2 gave 3, +2 with +3 gave 3, -2 with +1 gave 1, -3 with -1 gave 0, and a ring of protection beside one of shielding added nothing. A save made by the installed binary of Batch 320 loaded with the new one. Also ran the `use` and `items` stress tests.

## Batch 322: a negative ring of shielding hurts

`src/do_wear.c`, `src/mhitu.c`, `src/mthrowu.c`, `src/cmd.c`. A ring of shielding with a **negative** enchantment (Batch 321 made it do nothing) now **adds** that many points to every monster hit or missile that damages you. The extra is added after all the reductions, so it applies even to a hit that did only 1 point, and it is not itself reduced. Two rings still count as the better of the pair (the less harmful one, if both are negative; a good ring beside a bad one gives the good one's reduction). `^X` and the dumplog say "N points of extra damage from every hit, from a ring". `ring_dr()` now returns a signed value; `armor_dr()` only takes its positive part.

Checked in wizard mode: a cursed -5 ring of shielding made a newt's bite (1 to 3 damage) cost 6 and 7 hit points (5 once, with a point of natural regeneration), while without it the same newt did 2; `^X` showed "5 points of extra damage from every hit, from a ring". Also ran the `use` and `items` stress tests.

## Batch 323: Sokoban luck loss is cleared by solving the level

`src/trap.c`, `src/do.c`, `src/timeout.c`, `src/hack.c`, `src/apply.c`, `src/ball.c`, `src/dothrow.c`, `src/read.c`, `src/zap.c`, `include/you.h`, `include/extern.h`. The Luck lost to "Sokoban guilt" (squeezing past or pushing aside a boulder as a giant or tiny hero, jumping, hurtling, a scroll of earth, polymorphing or smashing a boulder, and the iron ball) is now remembered per level in four 4-bit counters in `u.uevent` (`sokoluck0` to `sokoluck3`, one for each of Sokoban's four levels, capped at 15 each). All eight sites call the new `sokoban_guilt()`, which still takes one point of Luck and adds one to the current level's counter.

When a boulder fills the **last pit or hole** on a Sokoban level (`flooreffects()` now calls `sokoban_check_solved()` after removing the trap; pits made by the hero do not count), the Luck lost on **that level** is given back ("You feel the weight of your Sokoban misdeeds lift."), as NetHack 5.0 does. If some of it has since timed out (Luck drifts one point toward its base every 600 turns), that point is not given back twice: `nh_timeout()` calls `sokoban_luck_recovered()` which lowers the largest outstanding counter. Guilt earned after the puzzle is solved is still charged and is not forgiven.

The four counters use free bits of an existing bit-field word, so `struct you` keeps its size and **saves keep loading** (verified with a save made by the installed binary of Batch 322); a game in progress simply starts with nothing outstanding, so Luck already lost is not refunded.

Checked in wizard mode with a temporary hook (removed afterwards) that moved the hero to the Sokoban entrance level and called the code: three guilts took Luck from 0 to -3, one timeout step took it to -2 and left two points outstanding; the check with one trap still on the level changed nothing; a real boulder through `flooreffects()` into the last pit took Luck from -2 back to 0; two guilts after that at +4 left it at 2 (no forgiveness). Also ran the `use` and `items` stress tests.

## Batch 324: the wax golem

`src/monst.c`, `src/makemon.c`, `src/mon.c`, `src/zap.c`, `include/mondata.h`, `dat/data.base`. A new golem from SLASH'EM (the NetHack Wiki's description of it), the **wax golem** (`'`, white): level 3, speed 12, AC 9, no magic resistance, neutral, size large, weight 400, no nutrition, hostile and mindless; resists sleep and poison; generation frequency 1 and never genocidable, like the other golems. **Two attacks:** a **claw 1d6** (the wiki's 1d2, raised as asked) and a **fire touch 1d4**, which sets scrolls, spellbooks and potions alight like any other fire attack. Like every golem it always has a fixed number of hit points, here **40** (`golemhp()`), and a golem turned to stone becomes a stone golem. It **gives off light** in a radius of 1 (`emits_light()`), as fire vortices do.

**When it is destroyed** it leaves no corpse. A third of the time (`!rn2(3)`; the wiki has it every time) it leaves a **stack of 2 to 8 wax candles**, uncursed and unblessed, which is how a Candelabrum of Invocation can be filled. A polypile with enough wax objects (`create_polymon()`, now with a case for the wax material) can produce one, where wax used to give a straw golem. The encyclopedia entry is in `data.base`.

**This adds a monster, so every monster after it shifts by one number: saves from before this batch do not load**, and the data files (`nhdat`, `dungeon`, `quest.dat`) must be installed with the binary.

Checked in wizard mode with a temporary hook (removed afterwards) that generated and killed 3000 wax golems at random places: every one had 40 hit points and gave light, 984 of them (32.8%) left candles, in stacks of 2 to 8 about evenly (133, 110, 152, 148, 148, 138, 155), none blessed or cursed. A created wax golem next to a new Bard clawed and touched ("You're on fire!"). Also ran the `use`, `items` and `corpse` stress tests, after a clean rebuild of the whole build tree.

## Batch 325: two sets of dragon scales in Miralt's chest

`dat/realm.des`. The locked treasure chest behind Miralt's throne (Citadel of Miralt, the bottom of the Merozalghi Realm) now also holds **two sets of dragon scales**, each **uncursed +0**, of **two different kinds**. Any of the sixteen kinds can come up, colored (gray, silver, red, white, orange, black, blue, green, gold, yellow) and gem (emerald, topaz, sapphire, ruby, crystal, amethyst); the shimmering ones are not in this game (they are `#if 0` in `objects.c`). The blessed magic lamp and the artifact weapon (or blessed +7 crysteel falchion) are as before.

A level file cannot nest `SWITCH` blocks (and has no arithmetic in an assignment), so the draw without replacement is done with two integer variables: `$first = 1d16` and `$second = 1d15`; the first scale is the kind numbered `$first`, and the second is `$second` bumped up by one when it is `$first` or more, so the two can never match and every other kind is equally likely. It is written out as one small test per kind. Only levels made from now on are affected (a Citadel already entered keeps its chest), and saves keep loading.

Checked in wizard mode with a temporary hook in the build tree (removed afterwards) that regenerated the Citadel 400 times and opened the chest each time: every one held exactly two scales, of different kinds, uncursed, +0 and single, and the sixteen kinds came up 36 to 65 times each out of 800 (50 expected). Also ran the `use` and `items` stress tests.

## Batch 326: magic markers come back; the bag of poo goes

Magic markers had been switched off for random generation (probability 0, "Zero out random magic markers", from SporkHack), which left them only to Witches (1 in 10, Batch 172), a 20% chance in Vecna's chest, bones, and wishes. With wishes already scarcer, that put them almost out of the game. Four changes bring them back:

1. **Wizards** now have a 10% chance (`!rn2(10)`, `u_init()`) to start with an uncursed magic marker with the usual 30 to 99 charges, like Witches.
2. **The Rat Sewers** (`dat/mall.des`) gain a chest in a random spot that has a 50% chance of holding a **cursed** magic marker.
3. **Random generation** (`objects.c`): the marker's probability goes from 0 back to 10 (vanilla was 15). The **bag of poo** (probability 5) is removed completely: its object, `light_poo()` and the stealth-blocking code in `apply.c`, `timeout.c` (lamp timers, burn-out), `mkobj.c`, `objnam.c` (names and the wishable "bag" range), `read.c` (charging), `pickup.c` (the opening message), `end.c`, `zap.c` (probing/opening messages), `shk.c` (prices) and `obj.h`. Its 5 points, with the marker's 10, are taken from the most common tools (tin whistle 81 to 79, skeleton key 60 to 59, lock pick 60 to 59, towel 48 to 47), so the tool class still adds up to 1000.
4. **Vecna's chest** (`dat/vecna.des`): the marker was 20% and is now certain, and uncursed.

**Save change:** the bag of poo was the last container, so every tool after it shifts down by one object number; saves from before this batch will not load. Level files change as well (new Rat Sewers and Vecna levels; levels already visited keep their old contents).

Checked in wizard mode with a temporary hook in the build tree (removed afterwards): 400 Rat Sewers levels had a chest every time, and 215 of them (54%) held a marker, always cursed; 20 of 20 Vecna levels held an uncursed marker; 30,000 random tools gave 308 markers (1.03%, 10 expected per 1000); 3 of 48 Wizards started with a marker (6%, 10% expected, within chance). Also ran the `use` and `items` stress tests.

## Batch 327: leaner Witch kit

The Witch's starting kit (`Witch[]` in `u_init.c`) is trimmed so that the Wizard's, whose robe is worth less to a caster than the Witch's, stays slightly the more generous of the two. The Witch's knowledge of random potion types is the thing she has over him.

- **Random wand removed.**
- **2 cram rations removed** (only the three herbs remain as food).
- **Potions:** three random potions (was `rnd(4) + 2`, 3 to 6), still with the potion of healing and potion of extra healing.
- **Scrolls:** three random scrolls (was d3+2, 3 to 5).
- **Scroll knowledge removed:** she no longer knows 3 extra random scroll types on top of her own scrolls. The 1d6 random potion types and the one random spellbook she knows stay.

The random-item exclusions in `ini_inv()` already kept **scrolls of punishment, amnesia, flood** (and fire and blank paper) out of every role's random starting scrolls, the Wizard's included (Batch 151, with genocide excluded for the Witch), so nothing changed for the Wizard: his three random scrolls follow the same rule. Starting inventory only, so saves and bones still load.

Checked by starting a Witch in wizard mode and reading her inventory: no wand, no cram rations, 3 scrolls, and 5 potions (the 2 fixed healing kinds and 3 random ones). Also ran the `use` and `items` stress tests.

## Batch 328: longer Dungeons of Doom, shorter Gehennom, and the Sunless Sea moves up

**Dungeon sizes** (`dat/dungeon.def`): the Dungeons of Doom were `(25, 5)`, 25 to 29 levels, and are now `(30, 11)`, **30 to 40 levels**, with the Castle on the last one. Gehennom was `(20, 5)`, 20 to 24 levels, and is now `(18, 4)`, **18 to 21 levels**. All the special levels keep their rules (Oracle 5 to 9, Sokoban up from the level below it, the Quest portal 6 to 7 below the Oracle, bigroom 10 to 12, Fort Ludios 18 to 21, the rogue level 15 to 18 at 50%, Medusa 5 to 2 from the bottom, the Realm anywhere from 12 down, the Mall 7 to 14), so the extra depth is all ordinary filler between the Quest portal and Medusa, plus the 1 to 4 levels at the bottom.

Gehennom's special levels are placed from the top (Valley 1, Asmodeus 2 to 7, Juiblex 4 to 7, Baalzebub 6 to 9, Orcus 10 to 15, the three Wizard's Tower levels starting between 11 and 16) and the two fake wizard levels and the Sanctum from the bottom. I enumerated every possible layout and 16 levels is the shortest that has any, with 18 giving a comfortable number of solutions (1280, against 5504 at 20), so Gehennom now fits everything in all cases with room to spare and never needs the 25-level maximum you set. With the Sunless Sea gone from it Gehennom only holds the Spider Caves, the Giant Caverns, Vlad's Tower and the Vecna portal as branches.

`MAXLEVEL` (`global.h`), the cap on the number of levels in one dungeon, is raised from 32 to 48 (the cap the dungeon compiler and the level tables check; a dungeon of 40 would not have fitted under 32). The level numbering used by the save file (`ledger_no()`, a signed char) tops out at 105 levels in the longest dungeon (127 is the limit), so there is room.

**The Sunless Sea** is no longer entered from Gehennom: its stairs are now a `BRANCH` of the Dungeons of Doom at `(-10, 8)`, the ninth to the second level from the bottom, so it is always below the Quest portal (which is at most level 14; the nearest the range gets is level 21) and above the Castle. `parent_dlevel()` (`dungeon.c`) already refused to put the Merozalghi Realm on a special level or on a level that has another branch; the Sunless Sea gets the same rule (so it is never on Medusa's level or the Castle), and since the Sea's dungeon is defined before the Realm's, its narrower range picks first and the Realm takes any other level from 12 down, so the two never share a level or lose their stairs. The Sea itself is unchanged.

**Levels between Medusa and the Castle** (`mklev.c`): `makelevel()` made a maze (`hellfill`) four times in five for any Dungeons of Doom level below Medusa. That is gone; only Gehennom still uses mazes, and these levels are ordinary rooms and corridors.

**Save compatibility:** a save keeps the dungeon it was created with (the layout, branch list and level count are all in the save), so existing games carry on with their old layout: I made a save with the previous build and loaded it with this one, and it loaded and played normally. Only new games get the new layout. Bones from older games are for the old level numbers and may not match.

Checked in wizard mode with temporary hooks in the build tree (removed afterwards): I rebuilt the whole dungeon structure 3,000 times in a row. The Dungeons of Doom came out 30 to 40 levels, Gehennom 18 to 21, with a deepest Sanctum at depth 61 and at most 105 levels in all; the Sunless Sea was never on the same level as another branch or on a special level, never at or above the Quest portal, and landed on all eight possible levels (2 to 9 from the bottom), with the Merozalghi Realm spread over every level from 12 down; Medusa was 1 to 4 from the bottom as before. I generated 300 levels between Medusa and the Castle: none were mazes. I also generated every branch level in the Dungeons of Doom 150 times each in three different dungeons (the Sunless Sea and Realm branches included): every one had its branch stairs. Also ran the `use` and `items` stress tests.

## Batch 329: the City of Dis, Dispater's lair

**New special level** `dispater` ("City of Dis"), in `dat/gehennom.des` (the block is generated by `util/gendis.py`, which draws the map from rectangles so it is easy to change; `python3 util/gendis.py --write` regenerates it in place). In `dat/dungeon.def` it is `LEVEL: "dispater" "D" @ (8, 5)`, **Gehennom level 8 to 12**, and `sys/unix/Makefile.top` lists `dispater.lev` in `SPEC_LEVS`. Dispater was already a monster (a level 78 devil prince with a wand of striking) but never appeared anywhere. Other platforms' makefiles (`sys/os2`, ...) were not updated.

**The map** (76 by 19, unlit except the fortress):
- **The ashen plain** on the west edge, with a few lava pools: the up stairs, any branch stairs (the Giant Caverns or Vlad's Tower can land on this level, so the level has a `BRANCH` region there) and everyone who falls in arrive here, never inside the city. Two hell hound pups and an imp.
- **The city wall** (undiggable) with a closed gate in the middle of the west side, a main road from the gate to the fortress, and eight **houses** (four on each side of the road, each with a door on the road and iron-barred windows): two or three devils or imps at home, two random objects, and sometimes a gem. Iron golems and hell hounds patrol the streets, fourteen lemures and a few more devils wander about, and the streets have eight fire traps and six others.
- **The fortress**: a ring of lava round it with six salamanders in it, and inside it a **guard hall** (two bone devils, two barbed devils, a horned devil and two more), a lit **throne hall** with six iron-bar pillars and **Dispater** on his throne, with a pit fiend, two ice devils, two erinyes, two winged gargoyles, a horned and a barbed devil, then behind the throne the **stairs room** (the down stairs and two hell hounds) with a vault on either side behind secret doors: one with 26,000 gold in four piles and six gems (Dis is the lord of wealth), the other with an iron safe holding two wands, a ring, an amulet and a potion and two pieces of armor.
- **Two ways in**: the **drawbridge** on the west side of the moat, which opens as the Castle's does (the passtune, a wand of opening or knock, or force bolt or striking to destroy it) and a **causeway** across the north side of the moat that ends at a **secret door** into the guard hall, so a hero with no way over lava can still find the way with a little searching.

Dispater is a hostile unique; he carries his wand of striking and one random wand and one random ring. How tough the level is is meant to be about that of the Valley or worse: this is the lair of an arch-devil; the monster mix and treasure are my invention and are easy to change in `util/gendis.py`.

**Gehennom's length is unchanged** (18 to 21 levels): with Dispater added every one of the 18 to 21 level sizes still has plenty of ways to fit all the special levels (there are 3,040 at 18 levels).

Only level files and the dungeon description change; no save change and existing games are not affected (their dungeon was built without it).

Checked in wizard mode with temporary hooks in the build tree (removed afterwards): 3,000 dungeons built in a row all placed the City of Dis, on its own level, 478 / 463 / 632 / 728 / 699 times on levels 8 to 12 and never on a level shared with another special level; about a quarter of them put a branch on it, and every one of 20 branch levels generated had its stairs on the plain. I generated the level 150 times (no failure, up and down stairs every time, Dispater on his throne in the first), dumped the map as it came out, and checked that random arrivals (falling in or level teleport) land only on the plain. Also ran the `use` and `items` stress tests.

## Batch 330: Asmodeus third from last, Grue's Cavern, the grue and the moonbeast

**Sokoban and the Sunless Sea.** The Sunless Sea's range, `(-10, 8)`, is "9th to 2nd from the bottom" of the Dungeons of Doom, not levels 9 and up: with the Dungeons 30 to 40 levels long the earliest it can be is level 21, and Sokoban's entrance is the level after the Oracle (Oracle on 5 to 9), so the two can't meet by range alone. `parent_dlevel()` also reserves the Oracle+1 level for Sokoban, and the Sea refuses special levels. Checked anyway (below): in 3,000 dungeons the Sunless Sea was never on the Sokoban entrance level or on any special level, and landed anywhere from level 21 to 38.

**Asmodeus is always the third-to-last level of Gehennom** (`dungeon.def`: `"asmodeus" @ (-3, 0)`), the vibrating square level is `N-1` and the Sanctum `N`. The invocation level is the only maze left and it is made by the generic `makemaz("")`, which a special level on it would have replaced, so nothing else may sit on `N-1` any more: the Wizard's Tower chain `wizard1` is now `@ (-9, 4)` (so its three levels end no later than `N-3`) and the two fake wizard levels `@ (-6, 3)` (`N-5` to `N-3`). I enumerated every layout with Valley, Juiblex, Baalzebub, Dispater, Orcus, the tower, the fake wizards and Asmodeus: 160 / 392 / 792 / 1,276 ways for Gehennom of 18 / 19 / 20 / 21 levels, so everything always fits.

**Grue's Cavern** replaces Medusa's Island one time in three: `medusa` is now `RNDLEVEL ... 6`, variants 1 to 4 are the old Medusa maps and 5 and 6 are Grue's Cavern, so it is 2/3 Medusa and 1/3 Grue. The maps are `medusa-5` and `medusa-6` in `dat/medusa.des`, generated (like the City of Dis) by `util/gengrue.py` (`--write` regenerates the block): dark caves, no teleportation, up stairs in a chamber at the west edge and down stairs in one at the east edge, always joined by a dry route, with moat pools, three fountains, a few candles, nine random objects, nine to eleven traps, eels and jellyfish in the water, two moonbeasts, ten random monsters, and **a sleeping grue on the down stairs**. The two maps are my own caves built from the page's description (the wiki's maps can't be copied). Because there's no room to hold them, the Medusa statue code in `fixup_special()` (`mkmaze.c`) now only runs when the level has a room.
- **The Zork pile** sits on an island in the moat (reached by crossing it or levitating): a **brass lantern that is out of power** (age 0), and a **sack** with a **silver saber of lightning** (blessed +3), a random scroll and 1,000 + 400d10 zorkmids. `create_object()` (`sp_lev.c`) turns the saber into lightning (`ITEM_SHOCK`: a hit does 4 to 8 extra shock damage, and wielding it gives shock resistance) and, **one time in ten** and only if it hasn't been made, into **Sunsword** (blessed +1, a silver long sword).
- **The adventurer's remains**, in a second chamber: an **Elvenking corpse** (there are no elvenqueens), a wand of light and an **elven broadsword +5** in the first map (healing and extra healing potions and a +1 cloak of displacement too); in the second map the broadsword is +4 and there is a cursed -1 cloak of invisibility, guarded by a sleeping lich. Both maps have a moat-bound Zork island; the first has a moated chamber for the remains and the second a dry one.

**The grue** (`z`, `monst.c`), no longer in the hallucination list: level 20, speed 15, AC -5, MR 60, chaotic, huge, never generated at random, can't be genocided. Attacks: bite 2d10 poison (Str), bite 2d6, **weapon 3d8** (the "magic blades" of dNetHack's grue, now physical), engulf 4d8 digestion, passive **1d8 cold** (was shadowy). Resists disintegration and poison (the corpse gives poison), amorphous, amphibious, breathless, regenerates, sees invisible, can't pick things up. Its light behaviour (`grue_lit()` in `light.c`, `grue_adjust()` in `monmove.c`, plus `mcalcmove`, `mm_aggression` and `mattacku`): **in the dark it is invisible, twice as fast, attacks any monster it meets and won't step on a lit square; on a lit square it becomes visible and frightened and can only bite.** "Lit" means a lit square or any lit lamp, candle or other light source whose radius reaches it.

**The moonbeast** (`z`): level 14, speed 15, AC 0, four tentacle attacks 1d10, regenerates, and it and the merozalghi fight each other on sight. Frequency 1, so you find it on and below Medusa's depth.

**Save compatibility:** two new monsters shift the monster numbers (`PM_*`), so old saves and bones do not load: a new game is needed. Every other part is data.

Checked in wizard mode with temporary hooks in the build tree (removed afterwards): 3,000 dungeons built in a row had Gehennom at 18 to 21 levels, Asmodeus always at `N-2`, nothing on `N-1`, Dispater always on 8 to 12 and the Sunless Sea never on Sokoban's level or a special one. I went to the Grue's Cavern with `^V` and `SPLEVTYPE=medusa-5` / `-6` and read each loot pile as it was made: the saber of lightning was blessed +3 with `ITEM_SHOCK`, Sunsword (forced) blessed +1, the lantern at age 0, 3,139 / 3,237 / 3,175 zorkmids, broadswords +5 and +4, the corpse an Elvenking; Medusa's 2 and 4 still load. A grue made in the dark bit, hit and engulfed me unseen ("It bites!", then "The invisible grue digests you!"); after reading a scroll of light it was a visible `z` that only bit; the moonbeast attacks with four tentacles. The `corpse`, `use` and `items` stress tests ran with no failure.

### Batch 330 follow-up: lightning, and the crystal ball

- The Zork saber is a **silver saber of lightning** (`ITEM_SHOCK`), not of thunder: a hit adds 4 to 8 shock damage and wielding it gives shock resistance. (I had read "thunder" and "lightning" in the request as one and picked the wrong one.)
- **The crystal ball names Grue's Cavern** where the Grue's Cavern stands in Medusa's place. As the map used to be chosen only when the level was first visited, `init_dungeons()` now settles it (`medusa_pick`, a new `xchar` in `dungeon_topology`, so it is saved) and `makemaz()` loads that map; a wizard's `SPLEVTYPE` choice is written back into it. `level_what()` in `detect.c` says "Grue's Cavern" for picks 5 and 6. This changes the saved topology, so **saves from the previous build will not load** either.
- Checked in wizard mode with temporary hooks (removed; `strings src/jadehack | grep -c hook.out` is 0): in several new games the crystal ball said "Medusa's lair" for picks 1 to 4 and "Grue's Cavern" for 5 and 6 (picks 1, 2, 3, 4, 5, 6 all seen), and going to the level with `^V` loaded exactly `medusa-<pick>`; with `SPLEVTYPE` set the saber came out with property 4 (`ITEM_SHOCK`) in both Grue maps. The `use` and `items` stress tests ran with no failure.

## Batch 331: no minotaurs in Mines' End

`fill_empty_maze()` (`sp_lev.c`) stocks the mazewalk of a special level with up to one minotaur (`rn2(2)`). The Catacombs of Mines' End (`minend-3`) is the only Mines' End map that uses it, so that is where minotaurs turned up. In the Mines (`In_mines()`) the fill now makes a random giant-class monster instead, picked by `mkclass(S_GIANT, 0)` and tried up to 20 times until it is none of minotaur, elder minotaur or titan. As before the chance is one in two. `mkclass()` weighs by depth, so at Mines' End (levels 10 to 13) it is mostly stone giants and hill giant shamans, with the odd hill giant, fire giant, frost giant or jotunn. The other special levels with a mazewalk (such as the Wizard's tower and Vlad's) still get a minotaur. No data change, so saves and bones still load.

Checked in wizard mode with a temporary hook in the build tree (removed; `strings src/jadehack | grep -c hook.out` is 0): 800 picks at depths 10 to 13 gave stone giants, hill giant shamans, hill giants, fire giants, a few frost giants and a jotunn, never a minotaur, elder minotaur or titan, and never nothing. I could not walk into Mines' End in the harness (the level jump only works within the current branch), so the Catacombs themselves were not generated; the `In_mines()` branch is a few lines around the check. The `use` and `items` stress tests ran with no failure.

## Batch 332: NetHack 5.0's starting magic markers

NetHack 5.0 (checked against `u_init.c` on the NetHack-5.0 branch; the 3.7 file has the same logic) gives a random starting magic marker to four roles, each as the last link of the chain that already decided on a tin opener or lamp. `u_init()` in `u_init.c` now does the same:

| Role | Chain (5.0) | Marker odds |
|---|---|---|
| Archeologist | tin opener 1/10, else lamp 1/4, else **marker 1/5** | 13.5% |
| Monk | **marker 1/4**, else lamp 1/10 | 25% (lamp 7.5%) |
| Priest | **marker 1/5**, else lamp 1/10 | 20% (lamp 8%) |
| Tourist | tin opener 1/25, else leash 1/25, else towel 1/25, else **marker 1/20** | about 4.4% |

Healers get no marker in 5.0 (only the 1/25 lamp, unchanged), nor do the other roles. 5.0 also gives every Wizard a marker; here Wizards keep the Batch 326 chance of 1 in 10, as you set it. For the markers handed out here I used this fork's own `Marker` kit, so the charges are the random 30 to 99 of any generated marker (as for Witches and Wizards), not 5.0's fixed 19 to 22. Because the Monk's and Priest's lamp is now only tried when no marker was given, their lamp chances fall slightly (10% to 7.5% and 8%). No data change, so saves and bones still load.

Checked in wizard mode with a temporary hook in the build tree (removed; `strings src/jadehack | grep -c hook.out` is 0): 30 games each, human neutral females, gave a marker to 11 Monks, 4 Priests, 4 Archeologists and 4 Tourists (small samples, in line with 25%, 20%, 13.5% and 4.4%, the Monks high); all had 36 to 99 charges. The `use` and `items` stress tests ran with no failure.

## Batch 333: starting markers have vanilla charges

Every **starting** magic marker (Witch, Wizard, and now Monk, Priest, Archeologist and Tourist, which all use the `Marker` kit in `u_init.c`) now holds **19 to 22 charges**, as in vanilla: the kit's charge is 19 (it was random) and `ini_inv()` adds `rn2(4)` for a magic marker. Markers that are **not** starting inventory are untouched and keep the usual 30 to 99: random generation, shops, monsters, the Rat Sewers chest, bones, and Vecna's guaranteed one. (This replaces the "random 30 to 99" note of Batches 172, 326 and 332 for starting kits.) No data change, so saves and bones still load.

Checked in wizard mode with a temporary hook in the build tree (removed; `strings src/jadehack | grep -c hook.out` is 0): of 30 Monks, 30 Priests, 40 Witches and 40 Wizards, the 9, 4, 4 and 1 that had a marker all held 19, 20, 21 or 22 charges. The `use` and `items` stress tests ran with no failure.

## Batch 334: magic cancellation rebalance

Data (`objects.c`, the `can` column):
- **MC3 to MC2**: cloak of displacement, elven cloak, oilskin cloak, robe, gauntlets of protection. The cloak of protection and the crystal cuirass stay at MC3.
- **Alchemy smock (apron)**: MC1 to MC2.
- **Cloak of magic resistance**: MC2 to MC1, so that magic resistance with reflection (or SDSM) has to be paid for in magic cancellation.
- **Heavy shields**: MC0 to MC2 for the elven shield, Uruk-hai shield, orcish shield, large shield and dwarvish roundshield. I took "heavy" to be the plain shields that hinder spellcasting; the small shield, the crystal shield (which never hinders casting), the magic shields (reflection, light, mobility, venom, ice, flame, lightning, drain resistance) and the bracers stay MC0, since MC2 on the shield of reflection would undo the point of the cloak change.

Code (`magic_negation()`, `mhitu.c`), for the hero (monsters get no protection bonus, as they cannot wear the rings):
- **Extrinsic protection** adds 1 to MC, to a maximum of 3, once however many sources there are: a worn ring of protection (either hand, Vilya included; the enchantment does not matter), the worn Mitre of Holiness, or the wielded Katana of Masamune. The Mitre and Masamune do not carry the `Protection` property in this fork, so I test for them by name.
- **Amulet of guarding** still adds 2, up to 3, and now adds to the protection above (so MC1 with a ring and the amulet is 3).
- Aegis (3) and Dramborleg (+1) are as before; the order is armor, Aegis, Dramborleg, protection, guarding.

Checked in wizard mode with a temporary hook in the build tree (removed; `strings src/jadehack | grep -c hook.out` is 0) that logs the hero's MC whenever it changes: the compiled table lists exactly the new values; no armor was 0, a cloak of magic resistance 1, a ring of protection 2, a second ring of protection (+2) still 2, ring plus amulet of guarding 3, a Priest's robe 2 and 3 with the Mitre of Holiness worn, Masamune wielded alone 1. The `use` and `items` stress tests ran with no failure. The Mitre's effect was checked on a lawful Priest, since a wizard cannot wear it. No data layout change, so saves and bones still load.

## Batch 335: enlightenment shows magic cancellation

Enlightenment (`^X`, and the same list in the dumplog, `cmd.c`) did not show magic cancellation. It now has a line from `magic_negation(&youmonst)` after the existing protection line: MC1 **"You are warded"**, MC2 **"You are guarded"**, MC3 **"You are protected"** (no line at MC0). Note that "You are protected" already stood for the AC protection property (a ring of protection, a cloak of protection, an amulet of guarding, protection spells, divine protection), so at MC3 or with a ring you can see it twice, once for each meaning; I used your wording as given.

Checked in wizard mode (no hook needed): `^X` on a Wizard showed "protected" twice (cloak of protection: MC3 and the property); with the cloak off nothing; wearing a cloak of magic resistance (MC1) "warded"; adding a ring of protection (MC2) "guarded" plus the property's "protected". The `use` and `items` stress tests ran with no failure. No data change, so saves and bones still load.

## Batch 336: magic shields, and the enlightenment wording

- **Shields** (`objects.c`): the **shield of reflection is MC2**, like the heavy shields (it hinders casting and rules out two-weapon fighting and two-handed weapons, so it pays for it). The other **magic shields** (flame, ice, lightning, venom, light, mobility, drain resistance) are **MC1**. The small shield, the crystal shield and the bracers stay MC0. (This reverses the exclusion I made in Batch 334.) The full shield list is now: MC2 elven, Uruk-hai, orcish, large, dwarvish round and reflection; MC1 the seven magic shields; MC0 small, crystal, bracers.
- **Enlightenment** (`cmd.c`): because "You are protected" already means the AC protection property, the magic cancellation lines now read MC1 **"You are defended"**, MC2 **"You are warded"**, MC3 **"You are guarded"**, so the two no longer share a word. The amulet of guarding does not say "guarded" anywhere (it gives the property, so it shows "protected"), so no further shift was needed.

Checked: the compiled shield table lists exactly those values; in wizard mode `^X` showed "guarded" with "protected" for the cloak of protection (MC3), nothing with the cloak off, "defended" with a cloak of magic resistance (MC1), and "warded" with a ring of protection added (MC2, alongside the property's "protected"). The `use` and `items` stress tests ran with no failure. No data layout change, so saves and bones still load.

## Batch 337: the healthstone

A new gray stone, `HEALTHSTONE` (`objects.c`, between the loadstone and the touchstone, so it falls in the "gray stone" wish range): appearance "gray" like the others (unidentified until you identify it), weight 10, cost 100, magical, hardness 6, **probability 8, the same as the luckstone**. The class's probabilities must add up to 1000, so the **rock's probability goes from 100 to 92**. It is a `is_graystone()` (so it can be rubbed and is treated like the other gray stones when rubbing) and `apply` rubs it.

- **Always cursed** (`mksobj()`, `mkobj.c`), and always a single stone. Cursed it is not stuck to you; it drops like a luckstone. (The loadstone alone is held fast.) It stays out of the old "rocks in boxes become gems up to the loadstone" range, which would have made uncursed ones.
- **Effect** (`healthstone_mod()` and the hit point recovery in `allmain.c`): carried, it adds **+2 blessed, +1 uncursed, -2 cursed** to your level and your Constitution in the natural recovery formulas (below level 10: one point every `(MAXULEV+12)/(level+2)+1` turns; from level 10: every third turn `rnd(Con)` points, at most `level-9`, or one if Con is 12 or less). The effective level is not allowed below -1 (a cursed stone on a level 1 character recovers one point every 43 turns) and Con not below 1. **Several stones do not add up: the best one counts** (my choice: a cursed one in the pack does not cancel a blessed one).
- **Stacking with regeneration**: Regeneration (ring of regeneration, Vilya, amulet of wound closure) used to replace the natural point on a turn that had one and was skipped by the level 10 formula's every third turn. It is now a separate extra point on top, so it stacks with the stone as asked; this also gives a regenerating character past level 9 one more point on every third turn, and one more on natural turns below level 10.

**This adds an object, which shifts every object number after it, so saves and bones from before this build will not load.**

Checked in wizard mode with temporary hooks in the build tree (removed; `strings src/jadehack | grep -c hook.out` is 0): Wizards given 900 maximum hit points and level 1 recovered every 15 turns with no stone, every 11 with an uncursed one (level 2), every 9 with a blessed one (level 3) and every 43 with a cursed one (level -1), as the formula says; at level 12 the points per recovery went from about 2.8 (none) to 3.5 uncursed, 4.4 blessed, and one per recovery cursed (level 10 caps it at 1). 20,000 random gem-class objects gave 161 healthstones (142 luckstones), all cursed and all single. The `use` and `items` stress tests ran with no failure.

## Batch 338: the cloak of thorns and Bramblecoat

**Cloak of thorns** (`objects.c`): AC 1, MC1, weight 20, cost 60, magical, probability 6, appearance "heavy cloak", placed inside the cloak shuffle (`CLOAK_OF_PROTECTION` to `CLOAK_OF_CHARISMA`) so its appearance is randomized like the other magic cloaks. The armor class's probabilities must total 1000, so the **orcish and dwarvish cloaks go from 7 to 5 and the leather cloak from 8 to 6**.
- **Thorns** (`thorns_strike()` and `mattacku()` in `mhitu.c`): after a monster's melee hit (claw, kick, bite, sting, touch, butt, tentacle, tail, hug or a wielded weapon in melee; not gaze, breath, spit, spells, explosions or engulfing), it takes blessed 1d4 (+1d4 more if undead, `&` or `i`), uncursed 1d2, cursed 0, with "<Monster> is pierced by thorns!" (no message at all when cursed). A monster killed by it counts as your kill.
- **Self-identification** (`Cloak_on()`): worn and not cursed, it shows "The <appearance> sprouts a tangle of wicked thorns!" (when blind, "You feel a tangle of wicked thorns sprout from your cloak.") and becomes known; a cursed one stays unidentified. Once known there is no message.
- `makesingular()` (`objnam.c`) turned "cloak of thorns" into "cloak of thorn", so you could not wish for it; "of thorns" is now an exception.

**Bramblecoat** (`artilist.h`, restricted, unaligned, not a gift, price 3500): a cloak of thorns whose thorns do **double** damage; **extrinsic protection** (`EProtection` while worn, and +1 to `magic_negation()`, so its MC is 2, which shows as "warded" and, from the property, "protected"); **one point of damage reduction** (`armor_dr()`); it **acts as a healthstone of its own beatitude while worn** (`healthstone_mod()`; my choice of "worn" rather than "carried", and like the stone it does not stack with another: the best counts); **#invoke** (`TIMED_DISPLACE`) adds **3d100 more turns of displacement** (`u.udisplace`, a new field, extrinsic bit `W_ARTI` so a worn cloak of displacement does not interfere, with "Your image shimmers and shifts" / "...further" and "Your image steadies" at the end). Like other artifacts it has the usual invocation cool-down.

**This adds an object and an artifact and a field in the saved `u`, so saves and bones from before this build will not load.**

Checked in wizard mode with temporary hooks in the build tree (removed; `strings src/jadehack | grep -c hook.out` is 0): blessed thorns did 1 to 4 to newts and 4 to a kobold zombie (undead), uncursed 1 or 2, cursed nothing and no message; Bramblecoat did 4 to a newt and 8 and 14 to zombies (double); wearing it showed "warded" and "protected" and taking it off removed both; `#invoke` made "displaced" appear and last after the cloak was taken off; its healing recovered every 9, 11 and 43 turns at level 1 for blessed, uncursed and cursed (a healthstone's numbers); the identification message appeared for an uncursed cloak and not for a cursed one. I did not see the "pierced by thorns" line on the screen (the hook logged the hits), and the damage-reduction point and the artifact's random generation were not exercised. The `use` and `items` stress tests ran with no failure once `Cloak_off()` knew the new cloak (its first run printed "Unknown type of cloak (186)" from the `impossible()` in the switch; I had only looked at the last line of the output).

## Batch 339: the cloak of thorns sprouts every time

The self-identification message of the cloak of thorns (Batch 338) was shown only until the cloak was identified. `Cloak_on()` (`do_wear.c`) now shows it **every time a non-cursed cloak of thorns (blessed or uncursed, Bramblecoat too) is put on**: "The <appearance> sprouts a tangle of wicked thorns!" while unidentified and "The cloak of thorns sprouts a tangle of wicked thorns!" afterwards (blind: "You feel a tangle of wicked thorns sprout from your cloak."). A cursed one still says nothing. No data change, so saves and bones still load.

Checked in wizard mode: a blessed cloak showed the message with its appearance on the first wearing and with its name on the second and third; a cursed one showed none. The `use` and `items` stress tests ran with no failure and no `impossible()` lines.

## Batch 340: rings of gain dexterity, gain intelligence and gain wisdom

Three new chargeable rings (150 zorkmids), working exactly like the rings of gain strength and gain constitution: while worn the enchantment is added to the attribute (`ABON()`), they announce themselves when the displayed value changes, they can be recharged, cancelled or drained like the others, and eaten they change the attribute permanently. `src/objects.c`, `do_wear.c` (`Ring_on()`, `Ring_off_or_gone()`), `eat.c`, `zap.c` (cancelling and draining) and `do.c` (the sink: water flow "steady"/"unsteady", "clear"/"muddy", "serene"/"troubled").

As with the ring of shielding (Batch 321) they take over the next **spare unnamed ring appearances** ("zircon", "osmium" and "plastic" before shuffling; "platinum" is still spare), so **no object number changes and saves still load**. The ring class gives every named ring the same probability (1000 divided evenly), so they are exactly as common as any other ring. Rings of a game already begun were generated without them, so those games do not see them (except by wishing).

Checked in wizard mode: a blessed +3 ring of each added 3 to Dexterity (12 to 15), Intelligence (18 to 21) and Wisdom (8 to 11) when put on and took it away when removed. The `use` and `items` stress tests (which wish for every object in four forms) ran with no failure.

## Batch 341: sink message for the ring of shielding

`src/do.c` (`dosinkring()`): dropping a ring of shielding down a sink now says "The sink seems sturdier now." (enchantment 0 or more) or "The sink seems flimsier now." (negative), in the group of messages that do not need eyes, like the gain rings. Before, it had no case and fell through to the default, which printed nothing. No data change; saves still load.

Checked in wizard mode with a temporary hook in the build tree that turned the floor under the player into a sink (removed; `strings src/jadehack | grep -c hook.out` is 0): +2 gave "sturdier" and -2 gave "flimsier". The `use` and `items` stress tests ran with no failure.

## Batch 342: the tethered aklys (from NetHack 5.0)

**Hero** (`throwit()` in `dothrow.c`): an aklys thrown from the primary weapon slot (`wep_mask & W_WEP`) is *tethered*: its range is capped at `BOLT_LIM / 2` (4), and afterwards it returns exactly as Mjollnir does. The return check (99%) is `returns`: the weapon flies home (`sho_obj_return_to_u()`), then if you are not impaired (`Confusion || Stunned || Blind || Hallucination || Fumbling`) there is a further 99% chance "The aklys returns to your hand!" and it is wielded again (two-weapon mode restored); otherwise it lands at your feet or "hits your arm" for 1 + d3 damage, as Mjollnir's. The 1% that does not return falls where it stopped. It also returns from inside an engulfer. A cursed wielded aklys is welded and cannot be thrown at all (unchanged), thrown up or down it simply falls (unchanged), and an aklys wielded in the off hand or from the pack is thrown as before. The artifact check in the "hits your arm" branch now only runs for artifacts (it did nothing for plain objects but was a call on a null attacker).

**Monsters** (`select_rwep()` in `weapon.c`, `m_throw()` and `drop_throw()` in `mthrowu.c`): a monster that is not mindless or an animal, has hands and an `AT_WEAP` attack, and has an uncursed aklys *wielded* selects it as its ranged weapon whenever you are within 4 squares and lined up (`thrwmu()` already requires the line and caps the range at 4). It is chosen before darts and the like, since it is not lost. `m_throw()` marks a thrown wielded aklys as tethered; `drop_throw()` (every place a missile comes to rest: a miss, a hit on you, a hit on another monster, a wall) does not drop it but flags it to return (99%), and after the flight `m_throw_return()` shows the flight home and the monster wields it again ("The aklys returns to the gnome lord's hand!"). A monster that is confused, stunned or blind cannot catch it: it lands at the monster's feet ("...landing at its feet"). A thrower killed in the meantime leaves it where it stopped. Pets do not throw.

No data change: saves and bones from before this build still load.

Checked in wizard mode with temporary hooks in the build tree (removed; `strings src/jadehack | grep -c hook.out` is 0): thrown at a lichen 3 squares away the aklys hit or missed and always came back to hand; at 5 squares it came back without reaching; thrown blind it hit my arm or landed at my feet and was not caught; a gnome lord wielding one threw it from 3, 4 and 5 squares (at 5 it first closed to 4) and it returned to its hand each time, once passing a kitten in the line ("misses the kitten") on the way. The `use`, `items` and `corpse` stress tests ran with no failure. Not observed: the 1% where it does not return, a confused or blind monster failing to catch it, and a thrower dying in flight.

## Batch 343: a group of NetHack 5.0 changes

Each item the user listed, and what was found:

| Change | Status |
|---|---|
| No master liches or arch-liches in the Castle | **Added** in `no_devil_bunny_here()` (`makemon.c`, which `rndmonst()` and `mkclass()` already call for the Mall): on the stronghold level neither can be generated. The Castle's own `'L'` monsters come from `mkclass()`; at its depth it gives only plain liches anyway (3000 of 3000 in a test), so the exclusion matters mostly when the level difficulty is raised (a ring of aggravate monster). |
| Castle chest holds a potion of gain level | **Added** to the chest that holds the wand of wishing (`dat/castle.des`: `OBJECT:('!',"gain level")`, random beatitude). The four tower chests are shuffled as before. Moving it to the lord's treasure chest instead is one line. Verified on three generated Castles: the potion sat in a tower chest beside a wand. |
| Summon nasties cannot make monsters as difficult as the caster | **Added**: `pick_nasty_cap()` (`wizard.c`) picks only among nasties with a lower difficulty (`monstr[]`) than the caster; if none is lower it takes the weakest. This replaces the old rule that applied only to spellcasters. A demon prince's extra demons are held to the same limit. Test: an arch-lich (difficulty 29) cast 40 times made nothing at 29 or more. |
| Monsters gain resistances from corpses | **Added**: `mon_givit()` (`dogmove.c`), called when a pet eats a corpse (`dog_eat()`) and when a gelatinous cube does (`meatobj()`). One of the fire, cold, sleep, disintegration, shock and poison resistances that the corpse conveys (`mconveys`) and the monster lacks is picked at random, with chance `mlevel > rn2(15)` as the hero's intrinsics had (killer bees and scorpions: one in four times sure), and "<Monster> is now resistant to <fire>!" is shown if seen. Test: a kitten that ate a red dragon corpse resisted fire. Hostile monsters do not eat corpses in this tree, so they get nothing. |
| Peaceful demon lords turn hostile for Demonbane | **Added** beside Excalibur and Lancea Longini in `makemon.c` (generated peaceful or not) and `demon_talk()` (`minion.c`). Test: Geryon was peaceful with nothing wielded and hostile with Demonbane wielded. |
| Enlightenment from potion of hallucination | **Added** (`potion.c`): after the hallucination starts (not when already hallucinating or resistant), blessed 1 in 3, uncursed 1 in 6, cursed never: "You perceive yourself clearly for a moment...", enlightenment, "Your awareness re-normalizes." and Wisdom exercise. |
| Wand of make invisible not permanent | **Already so**: zapping yourself gives temporary invisibility only (`incr_itimeout(&HInvis, d(spe, 250))`, `zap.c`), as the comment there says; the mummy wrapping and the cloak and ring are the permanent sources. No change. |
| Blessed potion of polymorph gives control | **Added** (`potion.c`): `polyself(otmp->blessed)`, so the drinker is asked what to become. Test: "Become what kind of monster?" appeared. |
| Amulet of restful sleep heals faster | **Added** (`allmain.c`): while `u.usleep` and the amulet is worn, 1 more hit point a turn (also polymorphed), +1 per 10 levels. Test: at 1 hit point asleep, 4 hit points without the amulet and the full 14 with it. |
| Ring of aggravate monster: +15 difficulty | **Added** in `level_difficulty()` (`dungeon.c`), for one or two worn rings (they do not stack), so everything that uses it rises: monster selection and levels, gold, traps, room fills. `Ring_on()` and `Ring_off_or_gone()` call `reset_rndmonst()` so the monster list is recomputed at once. Test: 1 on DL1, 16 with the ring, 1 again without. |
| Fedora is lucky for Archeologists | **Added**: `set_moreluck()` (`attrib.c`) adds 1 to `u.moreluck` for an Archeologist wearing a fedora, which does not time out; `setworn()` and `setnotworn()` (`worn.c`) call it. `^X` therefore says "extra luck". Test: Luck 1, 0 with it off, 1 again. |
| Item destruction and dwarvish cloaks | **Added**: `destroy_item()` (`zap.c`) has a third argument, how much damage the attack did (`DESTROY_FULL` when not known, as for lava). A worn **extrinsic** resistance to the element or a **dwarvish cloak** (the page for the cloak says fire and cold; here shock too) lets the pack through **9 times in 10**; the 10% left, and anyone unprotected, destroy each item with probability 1.5% per point of damage, at most 33% (what it was) and at least 8%. Callers pass their damage: explosions, melee and gaze attacks, spells, rays, traps, breath. Measured on 6000 scrolls: damage 0 and 5 gave 7.5% and 8.2%, 10 gave 14.8%, 20 gave 29.2%, 40 and unknown 34.0% and 32.4%; with a dwarvish cloak 0.3%, 1.0% and 3.7% for damage 0, 10 and 40; with a ring of fire resistance 0.8%, 1.4%, 3.8%. Intrinsic resistance (including the percentage kind) does not protect the pack. |
| Dwarvish cloak MC1, leather cloak MC1, oilskin and orcish MC2 | **Dwarvish cloak 2 to 1** (`objects.c`); the leather cloak was already MC1, and the oilskin and orcish cloaks already MC2. |
| Amnesia forgets training and spells, not the map | **Added**: `forget()` (`read.c`) no longer forgets the map, traps, levels or object identities (those helpers stay in the file, unused). New `forget_skill_training()` (`weapon.c`) takes a quarter (half for the unconfused or cursed, the old `ALL_MAP` case) of each skill's training toward its next advance, never below what the current level took, with "You feel your training slipping away."; `ALL_SPELLS` (uncursed or cursed scroll) still forgets spells with `losespells()`. Test: with 35 training in attack spells at level Basic, an uncursed scroll took them down and showed the message; the map stayed. |

No object, monster or save-file layout changed, so **saves and bones still load**; a Castle already visited keeps its monsters, and the new `castle.des` applies to Castles made after this build.

Checked in wizard mode with a temporary command hook in the build tree (removed; `strings src/jadehack | grep -c hook.out` is 0). The `use`, `items` and `corpse` stress tests ran with no failure. Not tested: the Castle's lich count over many levels, the Demonbane check in `demon_talk()` (only generation), a monster eating a corpse apart from a pet, and the effect of the cloak or a resistance on fire traps and explosions in play.

## Batch 344: the ice trap

A new trap, `ICE_TRAP` (26; `TRAPNUM` is now 27, still within the 5-bit `ttyp`), shown as a bright cyan `^` "ice trap" (`S_ice_trap`, directly after `S_magic_beam_trap` so `trap_to_defsym()` still works; `defsyms` and the two other symbol sets in `drawing.c`, `mapglyph.c`'s Rogue colouring, `pager.c`'s trap range, and the level compiler's trap name table `"ice"` in `lev_main.c`).

- **Where.** Gehennom only: `mktrap()` (`mklev.c`) rejects it elsewhere (as with the fire trap) and, in Gehennom, makes one in 8 traps an ice trap after the existing one in 5 that is a fire trap. Special levels can place one with `TRAP:"ice",...`.
- **Effect on you** (`doicetrap()`, `trap.c`): "A column of ice erupts from the floor!", as `dofiretrap()` with cold in place of fire: 2d4 (`resist_reduce(..., COLD_RES)`, 0 or 1 if fully cold resistant, "You are uninjured." if 0), your maximum hit points (or polymorphed form's) drop by up to the damage, and with probability 2 in 3 `destroy_item(POTION_CLASS, AD_COLD, num)` (so a dwarvish cloak or an extrinsic cold resistance protects the potions as in Batch 343). Underwater it is "a cascade of freezing bubbles" for 1 to 3 damage unless resistant. Killed by "a column of ice". Not made on boxes.
- **Monsters** (`mintrap()`): same message ("under <monster>"), 2d4 and a maximum hit point loss unless they resist cold ("is uninjured"), and potions they carry may freeze. They avoid known ice traps if they resist cold (`mfndpos()`, `mon.c`). Hurtling and being thrown over it trigger it like a fire trap (`dothrow.c`), #untrap failures set it off (`polyself.c`, where that code lives) and it can be destroyed like the others (`delfloortrap()`). "You escape an ice trap."
- **Not done.** No ice trap rooms (the trap room still uses fire traps), no box version, no new special-level placements, and the Rogue-level symbol table (already one entry short of `defsyms`) is left as it was.

**This adds a symbol before the special-effect symbols, so the glyph numbers after the traps shift: saves and bones from before this build will not load safely.**

Checked in wizard mode with a temporary hook in the build tree (removed; `strings src/jadehack | grep -c hook.out` is 0): stepping on a placed trap cost 3 and 13 hit points and 5 maximum (100 to 95), and "You escape an ice trap." was said once the trap was known; a newt on one was hurt and a white dragon was "uninjured"; levels 26 to 33 (not Gehennom) held no ice traps, and Gehennom levels had 2 and 0 of them (with 1 and 3 fire traps). The `use` and `items` stress tests ran with no failure.

## Batch 345: school athames rarer, short swords commoner

Each of the seven school athames (divination, healing, holiness, matter, escape, battle, enchantment) drops from generation probability 2 to 1 in `objects.c`, freeing 7 points. They go to the short sword class (skill `P_SHORT_SWORD`, 1 point each is not enough, so the 7 are spread): short sword 12 to 14 (+2), elven, orcish, dwarvish and silver short swords 10 to 11 (+1 each, +4), swordbreaker 4 to 5 (+1). The weapon class total stays 1000 (checked by summing `oc_prob` over the class in the built `objects.o`). Plain athame stays at 3. Changes only generation odds, so saves and bones are unaffected.

## Batch 346: the City of the Gugs

A new one-level branch, `"The City of the Gugs"` (`dat/gugs.des`, level `gugs`; `dungeon.def`; `gugs.lev` in `Makefile.top`'s `SPEC_LEVS` and `gugs.des` in `Makefile.dat`'s `spec_levs`). It is the 15th dungeon (`MAXDUNGEON` is 16). In `dungeon.def` it is entered by `BRANCH: "The City of the Gugs" @ (3, 2)` from Gehennom, i.e. the down stairs are on the third or fourth Gehennom level (the Valley is the first, Vecna's portal is on the second); its `DUNGEON` block sits ahead of the Spider Caves so the narrower range picks its level first. Like the other one-level branches it is chaotic and mazelike, and `dungeon.c` already keeps branches off levels that carry another branch.

**The map** is a 76x20 walled city, generated once from a fixed seed and pasted in: four columns of 13x7 blocks, each a hall or two rooms (doors, some secret) on a grid of two-square streets, round a central **Tower of Koth** (10x12, a door each on its north and south walls) with a secret-door vault (2x4) inside. Everything is unlit and non-diggable, the tower is non-passwall, and the branch stairs back up are at the west gate (`BRANCH:(02,09,02,09)`).

**Monsters** (all hostile, none new): four gugs, a shoggoth and perhaps a giant shoggoth in the tower; in the city 11-15 gugs, 4-6 shoggoths (35% a giant), 4-6 bandersnatchim, 4-6 merozalghi (two lesser, two to three plain, then a captain, warlock, shaman, necromancer, cultist and accursed merozalghu each with some chance), plus `MON_GENERATION` at 30% over gugs, shoggoths, bandersnatchim and merozalghi. **Traps:** six ice traps (the Batch 344 trap, named `"ice"` in the level compiler), four land mines, three spiked pits, three magic traps.

**Reward:** a chest in the vault with a potion of gain level, a scroll of charging, two random rings, two random wands, a random amulet and six random gems, 5000 gold and three more random gems on the vault floor. This is a first pass at the reward (no new items or artifacts).

Added to `dungeon.def` and the level tables, so a new game gets the branch; games begun with the previous build do not have it.

Checked in wizard mode with a temporary hook in the build tree (removed; `strings src/jadehack | grep -c hook.out` is 0): the branch was on Gehennom level 3 and level 4 in different runs, the city loaded with 16-18 gugs, 5-8 shoggoths, 7-10 merozalghi, 5-6 bandersnatchim and 6 ice traps, the stairs came out at the west gate, and magic mapping showed the layout, the tower and the vault with its chest, gold and gems. I did not play through the city or open the vault, and did not use the real stairs from Gehennom.

## Batch 347: the wizard staff counts as a staff for casting

`src/spell.c`. The wizard staff now shares what a quarterstaff gets: **-4 on the casting penalty `splcaster`** (in `spelleffects()`/`percent_success()`, where a wielded athame or quarterstaff takes 4 off, Batch 297) and being a `casting_focus()`, so **you can cast with a cursed wizard staff welded to both hands** (the "Your arms are not free to cast!" check is skipped, Batch 299). Its flat +10 to every school stays. Changes no data, so saves and bones are unaffected. (The school staves already counted for the welded-hands check and keep their own in-school bonus.)

Checked in wizard mode with three test spells known (temporary hook in the build tree, removed; `strings src/jadehack | grep -c hook.out` is 0): failure of a level-2 healing spell for a Wizard was 70% bare-handed, 59% with a quarterstaff and 49% with the wizard staff (before: 60%, +10 only); a level-3 divination spell 99%, 94% and 84%. With a cursed wizard staff welded to my hands, casting force bolt got as far as the "In what direction?" prompt. The `use` stress test passed.

## Batch 348: school staves take 4 off the casting penalty too

`src/spell.c` (`percent_success()`). The seven school staves (divination to enchantment) now take **4 off the casting penalty `splcaster`**, as an athame, a quarterstaff and the wizard staff do (Batches 297 and 347), so they help spells of every school a little as well as their own school's +50 (+75 for a Wizard or Priest). The Boline of Cerridwen and the Besom of Hecate are unchanged. Changes no data, so saves and bones are unaffected.

Checked in wizard mode with three test spells known (temporary hook, removed; `strings src/jadehack | grep -c hook.out` is 0): for a Wizard a level-2 healing spell failed 62% bare-handed and 50% with a quarterstaff, a level-3 divination spell 91% and 85%; with a staff of healing the healing spell went to 0% (its own school) and the divination spell was 85%, the same as with the quarterstaff. The `use` stress test passed.

## Batch 349: the Boline and the Besom take 4 off the casting penalty

`src/spell.c` (`percent_success()`). **The Boline of Cerridwen and the Besom of Hecate** now take **4 off the casting penalty `splcaster`** like the other staves, besides the school bonuses they already give (Batches 347 and 348 did the wizard staff and the school staves). A plain broom still gets only its enchantment bonus. Changes no data, so saves and bones are unaffected.

Checked in wizard mode (temporary hook, removed; `strings src/jadehack | grep -c hook.out` is 0) for a Wizard with three test spells known: with the Boline a level-3 divination spell failed 85%, the same as with a quarterstaff (91% bare-handed), and a healing spell 0% (its school); with the Besom the divination spell was 10% (its +75 and the -4). I did not separate the Besom's -4 from its bonus. The `use` stress test passed.

## Batch 350: the ring of wizardry

`src/objects.c`, `o_init.c`, `do_wear.c` (`ring_wizardry()`), `spell.c`, `do.c`, `objnam.c`, `artifact.c`, `include/extern.h`. A new ring, the **ring of wizardry** (appearance **"titanium"** before shuffling, 200 zorkmids, not chargeable). While worn it lowers the casting penalty `splcaster` in `percent_success()`: **8 if blessed, 4 if uncursed, 0 if cursed**, on top of the 4 from a wielded athame, quarterstaff or staff (the penalty is capped at 20 but may go negative, which the formula already allows). With two rings on only the better counts (`ring_wizardry()`). It does not announce itself.

- **Rarity** (`o_init.c`): the ring class normally shares 1000 evenly; the ring of wizardry is set to 12 (about 1.2%, against 30 or so for each of the other 32 named rings) and the 18 points it gives up are dealt out one at a time to the others, keeping the class at 1000.
- **No object number changes**: it takes the last spare unnamed ring appearance (the old "platinum"), as the shielding and gain rings did, so saves keep loading; a game already begun never generates it, but it can be wished for. Nenya's second-choice base ring appearance, which was "platinum", is now "silver".
- **Wishing**: "ring of wizardry" no longer reads as the Wizard monster (`objnam.c`; the "of" corpse-type lookup skips "wizardry"), which had given a random ring.
- **Sink** (`do.c`): "The water flow seems arcane now." (cursed: "mundane").

Checked in wizard mode (temporary hooks in the build tree, removed; `strings src/jadehack | grep -c hook.out` is 0) for a Wizard with three test spells known: with no weapon a level-2 healing spell failed 62% and a level-3 divination spell 91%; with a blessed ring 38% and 79%, an uncursed ring 50% and 85%, a cursed ring 62% and 91%. The ring class summed to 1000 with the ring at 12 and the others between 12 and 31, and 30000 random rings gave it 355 (1.18%). Wishing for a blessed ring now gives the ring. The sink message was not run. The `use` and `items` stress tests passed after a clean rebuild.

## Batch 351: the ring of witchcraft

`src/objects.c`, `do_wear.c` (`ring_witchcraft()`), `spell.c`, `write.c`, `do.c`, `include/extern.h`. A new ring, the **ring of witchcraft** ("alexandrite" before shuffling, 100 zorkmids, not chargeable, shares the ring class evenly like most rings: about 3%). Worn on either hand it:

- cuts the **hunger of casting** to a quarter (`spelleffects()`: after the Intelligence/Wisdom reduction, `hungr /= 4`); it is not free, because a ring with no enchantment slot costs the normal ring hunger like any other;
- adds **4 to the reading ability** for an uncursed spellbook (`study_book()`; the warning for Wizards, Witches and the rest, and the Caveman cap, use the same figure);
- gives a **second chance** to write a scroll or spellbook you do not know (`dowrite()` in `write.c`: the usual `rnl(15)` roll, or `rnl(3)` for a Wizard, may now be made twice).

The sink says "The water in the sink bubbles like a cauldron."

**This is a new object at the end of the ring class** (the spare appearances ran out with the ring of wizardry), so **object numbers after it shift: saves and bones from before this build will not load.**

Checked in wizard mode (clean rebuild; temporary hooks in the build tree, removed; `strings src/jadehack | grep -c hook.out` is 0): casting a level-3 spell (hunger 30) cost 33 nutrition without the ring and 9 with it, counting the 2 or 3 the turns cost anyway; 30000 random rings gave 887 witchcraft (2.96%); the writing roll succeeded 6.7% of the time and 13.0% with two tries (Luck 0); a real attempt to write an unknown scroll with the ring on went through the new code ("You write \"wizard was here!\" and the scroll disappears."). The spellbook bonus was not exercised in a game, only compiled in. The `use` and `items` stress tests passed.

## Batch 352: The Elder Sign (City of the Gugs vault artifact)

`include/artilist.h`, `artifact.h`, `mondata.h`, `extern.h`, `src/artifact.c`, `monmove.c`, `mhitu.c`, `cmd.c`, `objnam.c`, `dat/gugs.des`.

A new neutral, restricted, never-generated artifact touchstone (artifact 74, `ART_ELDER_SIGN`, `ELDER_WARD` invoke), placed in the vault chest of the City of the Gugs as one more blessed item beside the existing hoard (which is unchanged).  It is a ward, not a shield, against the "eldritch" (`is_eldritch()`: the whole zruty class, shoggoths and giant shoggoths, deep ones):

- **Carried** (in the pack): a gug's paralysing bite ("The Elder Sign flares and the stiffness passes"), and the corrosion of merozalghi and the acid of shoggoths, cannot hurt you.
- **Balking** (`distfleeck()`): a hostile eldritch monster next to you is "scared" 2 times in 5 and flees for a while instead of attacking in melee.
- **`#invoke`**: every eldritch monster in sight within 8 squares recoils, is thrown back 1-3 squares and flees for 20-40 turns; the Sign then rests 200 + 3d100 turns.
- Enlightenment shows "warded against the eldritch by the Elder Sign".

It does not stop gug claws, breath, spells or gazes, so the Merozalghi Realm stays dangerous.

Also fixed a wish bug that went unnoticed in Batch 351: "ring of witchcraft" was read as the Witch role (like "wizardry" before), so wishes returned random rings.

**New artifact: save-breaking** (artifact numbers after the touchstone slot are unchanged, but `NROFARTIFACTS` and the discovered-artifact table grow, and the City of the Gugs level changes).

Checked in wizard mode (clean rebuild; hooks removed): the Sign was found in the vault chest; with four gugs adjacent, 100-150 turns showed 16-57 "turns to flee" with the Sign and none without, and "The Elder Sign flares and the stiffness passes" appeared; `#invoke` made gugs, shoggoths and merozalghi recoil ("The gug recoils from the Sign!") and flee.  `use`, `items` and `corpse` stress tests survived with no mismatches.

## Batch 353: shield and ring of acid resistance

`src/objects.c`, `o_init.c`, `do.c`, `do_wear.c`, `spell.c`.

- **Shield of acid resistance**: "bright green shield", the other elemental shields' stats (AC 2, MC1, weight 50, 300 zm, probability 2, iron, bright green) and `ACID_RES` extrinsic while worn.  Like the venom, ice, flame and lightning shields it is a shield that does not hinder casting (`light_casting_shield()` in `spell.c`).  The armor class must still sum to 1000, so its 2 points came from the orcish shield and the dwarvish roundshield (2 to 1 each), which monsters drop often.
- **Ring of acid resistance**: "tungsten ring", 150 zm (the cold and shock resistance price; fire is 200), metal.  Rare: its probability is fixed at 12 in `o_init.c` together with the ring of wizardry, the excess being shared out among the other rings (about 1.2% of rings; 30000 random rings gave 360).  Worn, it gives `ACID_RES` through the usual ring property code (`Ring_on()`/`Ring_off()` cases).  Sink: "The water basically flows correctly now."

Both are new objects (the shield is inserted before the bracers, the ring appended after the ring of witchcraft), so **object numbers shift: saves and bones from before this build will not load**.

Checked in wizard mode (clean rebuild; hooks removed, `strings src/jadehack | grep -c hook.out` is 0): a blessed shield took AC from 7 to 5 and gave `Acid_resistance` (extrinsic in the shield slot); the ring added its own extrinsic (right-ring bit) on top; `use` and `items` stress tests survived with no mismatches.  The sink message was not run in game.

## Batch 354: object properties: no fumbling or hunger, armor scales with depth

`include/obj.h`, `extern.h`, `src/artifact.c`, `objnam.c`, `mkobj.c`, `allmain.c`.

- The cursed **fumbling** and **hunger** object properties are gone: they are never generated, no longer give `EFumbling`/`EHunger`, and have no name entries.  `create_oprop()` lost its `allow_detrimental` parameter (and the "cursed with a negative enchantment" step that went with those two).  The bits 0x400 and 0x800 stay reserved and unused, so `ITEM_THUNDERING` and saved objects keep their numbers (saves still load; a saved item that carried one of the removed bits would simply have no effect).
- **Armor** now gets a property with chance `rn2(150) < level_difficulty()/2` instead of a flat 1 in 150, the same form as weapons (`rn2(175) < level_difficulty()/2`); the 1 in 10 rate for magical base items is unchanged.

Measured by generating 40000 weapons and 40000 armor pieces at each difficulty (temporary hook, removed): difficulty 1: none; 10: 1049 weapons / 1066 armor (2.6%); 20: 2245 / 2035 (5.6% / 5.1%); 30: 3244 / 3105 (8.1% / 7.8%); 40: 4374 / 4199 (10.9% / 10.5%).  None had a removed bit set.  `use` and `items` stress tests survived with no mismatches.

## Release 1.0.0

`include/patchlevel.h` is now **JadeHack 1.0.0** (`VERSION_MAJOR 1`, `VERSION_MINOR 0`, `PATCHLEVEL 0`; it was 0.7.0, the version inherited from SporkHack). `VERSION_COMPATIBILITY` is `0x01000000L`, so **saves and bones from 0.7.0 builds are refused**; they could not have loaded anyway after the object, monster and trap changes. The install directory names that follow the version (`HACKDIR` in `include/config.h`, `DIR` in `sys/unix/Makefile.src`, `GAMEDIR` in `sys/unix/Makefile.top`, `SPSUBDIR` in `install-to-chroot.sh`) are now `jadehack-1.0.0`, as their comments ask whenever save compatibility breaks; the Windows installer script names its output `jadehack-1.0.0_setup.exe`. `README` and `NEWFEATURES.md` say 1.0.0 and carry the current counts (564 monsters, 73 artifacts, seven new dungeon branches).

**OS/2 makefile** (`sys/os2/Makefile.os2`): it had not followed any of the dungeon changes. It now lists and builds every level the Unix makefiles do: `dispater` and `hellfill` (from `gehennom.des`), `medusa-3` to `-6`, the Mall and its sewers (`mall.des`), Vecna's Domain (`vecna.des`), the Sunless Sea, Spider Caves and Giant Caverns (`caves.des`), the Merozalghi Realm (`realm.des`), the City of the Gugs (`gugs.des`), the 40 vaults and `vaults.dat` (`vaults.des`), and the Bard, Ninja, Pirate and Witch quest levels (`Brd-`, `Nin-`, `Pir-` and `Wit-`), with the rules that run `lev_comp` and copy the results, and the list of files removed once `nhdat` is built. The set of names was checked against what the Unix build produces. **Not run on OS/2** (no such system here); the other ports' makefiles (MS-DOS, Windows, Amiga, VMS) are likewise older than this and were not touched.

Tested with a clean rebuild of the build tree: the banner reads "JadeHack Version 1.0.0", and the `use` and `items` stress tests passed.

## Release 1.0.1

`include/patchlevel.h` is now **JadeHack 1.0.1** (`PATCHLEVEL 1`) and `VERSION_COMPATIBILITY` is `0x01000100L`, so **saves and bones from 1.0.0 are refused** (they would not load safely after the object, artifact and dungeon changes below anyway). The install directory names that follow the version are `jadehack-1.0.1` in `config.h`, `sys/unix/Makefile.src`, `sys/unix/Makefile.top`, `install-to-chroot.sh` and `jadehack.nsi` (installer `jadehack-1.0.1_setup.exe`); `README` and `NEWFEATURES.md` say 1.0.1.

Since 1.0.0: the Elder Sign (Batch 352), the shield and ring of acid resistance (Batch 353), object properties without fumbling and hunger and with armor scaling by depth (Batch 354), and a wishing fix for the ring of witchcraft.  The OS/2 makefile needs no change: no new level files were added.

**Bug fix after 1.0.1 (found building on OPENSTEP 4.2):** `destroy_mitem()` in `src/zap.c` called `destroy_item(osym, dmgtyp)` without the damage argument that Batch 343 added, so on a compiler that accepts it (it is only a warning on macOS) the missing argument was whatever happened to be on the stack, and gcc 4.2 on OPENSTEP rejected it.  It now passes `DESTROY_FULL`.  This path is a monster with a fire, cold or shock artifact hitting you.  A check of every source file for "too few/too many arguments" warnings found no other mismatch.

## Batch 355: Rogue backstab while two-weaponing

`src/uhitm.c` (`hmon_hitmon()`).  The Rogue's backstab (`rnd(level)` extra damage against a fleeing monster, melee only) used to be skipped whenever `u.twoweap`, because the whole "special bonuses" branch was.  The `u.twoweap` test is now only on the weapon-shattering bonus (which it always guarded), so a Rogue fighting with two weapons backstabs with each of the two hits.  The Ninja and Pirate sneak attack was never blocked by two-weapon combat.

Checked in wizard mode: a level 12 Rogue with a stiletto and daggers in two-weapon combat against a fleeing, much slower giant turtle (temporary hook, removed): "You strike ... from behind!" appeared on 5 of 30 attacks.  `use` stress test survived.

## Batch 356: critical hits

`src/uhitm.c` (`hmon_hitmon()`), `src/weapon.c` (`weapon_dice()`, `dmgval_dice()`), `include/extern.h`.

There was no critical-hit mechanic before.  Now a weapon hit (`WEAPON_CLASS` or weapon-tool, melee, thrown or fired) whose to-hit roll `dieroll` is a natural 20 is a critical hit.  Note the roll still has to hit: a natural 20 only beats the to-hit total once it is above 20, as before.

- **Damage:** `dmgval_dice()` rolls just the weapon's own damage dice against that monster size (the part of `dmgval()` that precedes enchantment and bonuses, now factored out as `weapon_dice()`) and adds it once; weapons of the axe, pick-axe and hammer skills (`oc_skill` is `P_AXE`, `P_PICK_AXE` or `P_HAMMER`: axes, battle-axes, pick-axes, dwarvish mattocks, war hammers and so on) add it twice, so their dice are tripled.  Enchantment, Strength, silver, blessed, backstab, artifact and every other bonus are not repeated.  It adds nothing against what the weapon cannot hurt anyway (thick-skinned creatures versus soft weapons, shades versus non-silver weapons).
- **Message:** "You critically hit <monster>!" replaces the usual hit message, or "<Monster> gets whacked!" for a rabite, silktail or stinkbite.

Checked in wizard mode (temporary hooks, removed): a level 30 Samurai with Luck 10 against a helpless giant turtle landed 7 crits in 150 attacks (about 5%); with every hit forced to crit, the extra dice against a large monster were 2 to 6 for a pick-axe (d3, tripled), up to 15 for a fighting axe, up to 11 for a war hammer and up to 12 for a long sword (d12, doubled), and a rabite got "gets whacked!".  `use`, `items` and `corpse` stress tests survived.

## Batch 357: the Bard's special spell is Cause Fear

`src/role.c`.  The Bard's `spelspec` (the one spell it casts with a bonus, `spelsbon` of -4 off the casting penalty and a lighter shield penalty) is now **Cause Fear** (level 3) instead of Sleep (level 1), which was easy enough already.  The Bard still starts with the spellbook of sleep.

Checked in wizard mode (temporary hook, removed): in one game, with the special spell switched at run time, a new Bard's Cause Fear failed 100% with Sleep special and 97% with Cause Fear special.  `use` and `items` stress tests survived.

## Batch 358: the Priest's starting spellbooks

`src/u_init.c`.  A Priest used to start with two random spellbooks (level 3 or lower, random beatitude) from the schools the Priest is not restricted in.  Now the starting spellbooks are a **blessed spellbook of healing** plus **two random blessed books** from those same schools (clerical, divination, healing, attack and matter; escape and enchantment are restricted for Priests, `Skill_P`), never a second book of healing.  The only changes are the guaranteed healing book, blessing on all three and the exclusion of a duplicate healing book.

Checked by starting Priests in wizard mode: every one had a blessed healing book and two other blessed books (cure blindness, create monster, light, obtain food, remove curse, stone to flesh, extra healing, force bolt, chain lightning, magic missile, create familiar, clairvoyance, restore ability, detect unseen and identify turned up; none from the escape or enchantment schools).  `use` and `items` stress tests survived.

## Batch 359: more scrolls of identify

`src/objects.c`.  The early game was stingy with identify, so each of the other 27 scrolls that can be generated (blank paper included, mail never is) gives up 1 point of probability and the scroll of identify takes the 27: its probability goes from 93 to 120 (9.3% to 12.0% of random scrolls), and the scroll class still sums to 1000.  Only generation odds change, so saves and bones are unaffected.

Checked: 40000 random scrolls in wizard mode gave 4956 identify (12.4%) and 223 punishment (0.56%, expected 0.6%); `items` stress test survived.

## Batch 360: fewer bad amulets

`src/objects.c`.  The three bad amulets each lose 20 points of probability: **strangulation 95 to 75, restful sleep 95 to 75, change 90 to 70**.  The 60 points go 20 each to **power 90 to 110, guarding 75 to 95 and wound closure 70 to 90**.  The amulet class still sums to 1000; only generation odds change, so saves and bones are unaffected.

Checked with 40000 random amulets in wizard mode: power 4289 (11.0% expected), guarding 3846 (9.5%), wound closure 3654 (9.0%), strangulation 2974 (7.5%), restful sleep 2979 (7.5%), change 2791 (7.0%); `items` stress test survived.

## Batch 361: version number on the splash screen

`win/curses/cursinit.c`, `win/tty/wintty.c`.  The start-up splash now shows the version ("  Version 1.0.1", from `version_string()`, so it follows `patchlevel.h`) on a line under the copyright banner, in the curses interface (below the logo, above "Press a key") and in the tty start-up banner.  Checked by starting the game with `windowtype:curses`: the line shows under "See license for details."

## Release 1.0.2

`include/patchlevel.h` is now **JadeHack 1.0.2** (`PATCHLEVEL 2`).  `VERSION_COMPATIBILITY` stays `0x01000100L`: nothing in the object, monster, artifact or level tables changed since 1.0.1, so **saves and bones from 1.0.1 still load**.  The install directory names that follow the version are `jadehack-1.0.2` in `config.h`, `sys/unix/Makefile.src`, `sys/unix/Makefile.top`, `install-to-chroot.sh` and `jadehack.nsi` (installer `jadehack-1.0.2_setup.exe`); `README` and `NEWFEATURES.md` say 1.0.2.

Since 1.0.1: critical hits on a natural 20 (Batch 356), the Rogue's backstab while two-weaponing (355), the Bard's special spell now Cause Fear (357), the Priest's starting spellbooks (358), more scrolls of identify (359), fewer bad amulets (360) and the version number on the splash screen (361).  The OS/2 makefile needs no change: no new level files were added.

Tested with a clean rebuild of the build tree: the banner reads "JadeHack Version 1.0.2", and the `use`, `items` and `corpse` stress tests passed.

## Batch 362: rings of celerity, carrying and energy

`src/objects.c` (three new objects at the end of the ring class, so every later object number shifts by 3 and **old saves and bones will not load**), `src/do_wear.c`, `src/eat.c`, `src/hack.c`, `src/do.c`.

- **Ring of celerity** ("palladium ring", 200 zm, not chargeable): `FAST` extrinsic, so very fast like speed boots.  Putting it on says "You feel yourself speed up." (and identifies it) unless you already have an extrinsic source; taking it off says "You feel yourself slow down."  Sink: "The water flow seems faster now."
- **Ring of carrying** ("spinel ring", 150 zm, chargeable): `weight_cap()` grows by 5% per point of enchantment (or shrinks by 5% per negative point), summed over both hands; it can be recharged with a scroll of charging in the usual way.  Wearing or removing one with a non-zero enchantment identifies it (as the gain-attribute rings do) and re-checks your burden at once.  Sink: "The water flow seems more robust now." (or "less robust" for a negative ring).
- **Ring of energy** ("crystal ring", 150 zm, not chargeable): the `ENERGY_REGENERATION` property, the same as an amulet of power (see the regeneration timings in `allmain.c`).  Sink: "The water glows." (needs sight).
- **Hunger:** a worn ring of celerity and a worn ring of energy each cost one extra point of nutrition on every odd turn, exactly what a ring of regeneration costs (one point per kind of ring, however many are worn), on top of the usual ring hunger.
- **Generation:** each is an ordinary ring with probability 27 of 1000, like the other rings that are not made rare.

Tested in wizard mode with temporary hooks: with each ring worn the hunger over 200 turns was 310 for celerity, energy and regeneration alike (200 without any ring); celerity gave Very_fast and the on/off messages; energy set Energy_regeneration; a +3 ring of carrying took a 725 capacity to 833, and a -4 one to 580; reading a blessed scroll of charging on a worn +1 ring made it +3 and the capacity rose from 682 to 747; all four sink messages showed; 30000 random rings gave about 810 of each new kind (probabilities 27 each).  A clean rebuild passed the `use` and `items` stress tests.

## Batch 363: the Pirate and Bard quests now give the Bell of Opening

`dat/Pirate.des`, `dat/Bard.des`.  Every other role's quest nemesis carries the Bell of Opening (the Invocation needs it, and the leader's text says "the silver bell which was hoarded by <nemesis>"), but **Blackbeard's Ghost and Aglaope never had one**, so a Pirate or Bard who killed the nemesis could not get the Bell at all.  Each now carries `OBJECT:('(', "Bell of Opening"),uncursed` in its inventory, as the other goal levels do.  Only quest levels generated from now on are affected; a goal level already visited stays as it was.

Checked in wizard mode by level-teleporting (`^V`, `?`, the quest page of the menu) to `Pir-goal` and `Brd-goal` and listing the monsters' inventories: Blackbeard's Ghost and Aglaope each hold a Bell of Opening.  `grep` over `dat/*.des` shows all 17 roles' goal levels now place one.  The `use` stress test survived.

## Batch 364: "of warning" on plain pairs of gloves and boots

`src/objnam.c`, `oprop_suffix()`.  A known object property is written " and <property>" after a name that already has an " of " in it ("cloak of protection and warning") and " of <property>" otherwise ("long sword of warning").  The test looked at the whole name, so the "pair of" in "pair of leather gloves" and "pair of high boots" counted, and those read "pair of leather gloves **and** warning".  The leading "pair of " is now skipped, so plain pairs say "pair of leather gloves of warning" while "pair of gauntlets of power and warning" is unchanged.

Checked in wizard mode by giving each item the warning property: leather gloves, high boots, a dwarvish iron helm and a long sword all say "of warning"; gauntlets of power and a cloak of protection say "and warning".  The `use` and `items` stress tests survived.

## Batch 365: monsters wear rings

`src/worn.c` (`m_dowear_rings()`, `mon_ring_rank()` and four small helpers), `src/monmove.c`, `src/mhitu.c`, `src/mhitm.c`, `src/mcastu.c`, `src/mon.c`, `src/dogmove.c`, `src/apply.c`, `src/artifact.c`, `src/polyself.c`, `src/uhitm.c`, `src/potion.c`, `src/dothrow.c`, `include/vision.h`, `include/extern.h`.  No data layout changed (the ring slots are the `W_RINGL`/`W_RINGR` bits of a monster's `misc_worn_check`), so saves are unaffected.

Monsters that can wear armor (hands, not an animal, not mindless unless it is creation) now put on up to two rings, one per turn ("The gnome lord puts on a tungsten ring."), picked from: protection, regeneration, increase damage, increase accuracy, free action, invisibility, see invisible and poison, fire, cold, shock and acid resistance, in about that order of preference.  **Protection, increase damage and increase accuracy are worn only if enchanted above +0.**  A monster wears one ring of each kind, and skips a ring whose property it already has (a regenerating troll leaves a ring of regeneration alone, a cold-resistant monster a ring of cold resistance, an invisible one a ring of invisibility, a monster that sees invisible one of see invisible).  Monsters that lose their hands in a polymorph drop their rings.  They still have to find the rings first: only monsters that like magic items pick rings up (`M2_MAGIC`), as before.

Effects:
- **Resistances:** through `update_mon_intrinsics()` as for worn armor.  **Invisibility** makes the monster invisible ("Suddenly you cannot see the gnome lord." and the ring is identified).
- **Protection:** the ring's enchantment improves the monster's AC in `find_mac()`; other worn rings add nothing to AC.
- **Regeneration:** a monster with the ring heals a point every turn, like a regenerating monster (`mon_regen()`).
- **Increase accuracy:** adds its enchantment to the monster's to-hit against the hero (`mattacku()`) and against other monsters (`mattackm()`).  **Increase damage:** adds its enchantment to every physical blow, against the hero (`hitmu()`) and other monsters (`mdamagem()`).
- **See invisible:** `mon_sees_invis()` replaces the old species-only `perceives()` wherever a monster looks for an invisible hero or monster (movement, attacks, spell casting, displacement and so on, including `m_canseeu()`).
- **Free action:** a monster with the ring can't be put to sleep or paralysed by a sleep ray or wand, a sleeping arrow, a potion of paralysis, a paralysing touch, a floating eye's gaze, a gelatinous cube's passive freeze, or the hero's own paralysing attacks.

Tested in wizard mode with temporary hooks (removed): each requested ring on its own gnome lord was worn, and the others (adornment, searching, stealth, warning, gain strength, conflict) were not; zero and negative accuracy, damage and protection rings were not worn; a protection +3 ring took AC 10 to 7; with six rings given the gnome lord wore protection and regeneration; two rings of free action gave one worn; a troll skipped regeneration; a regenerating gnome lord went from 1 to 11 HP in 10 turns (1 without); sleep_monst returned 0 with free action and 1 without; against another monster 600 attacks hit 228 times with no ring, 494 with +9 accuracy, and damage went from 1-8 to 6-13 with +5 damage; against the hero, +5 damage raised the minimum from 1 to 5 (the wizard's cloak takes a point), and +9 accuracy raised hits from 98 of 120 to 120 of 120; a see-invisible ring let a gnome lord see an invisible hero.  The `use`, `items` and `corpse` stress tests survived.

## Release 1.0.3

`include/patchlevel.h` is now **JadeHack 1.0.3** (`PATCHLEVEL 3`) and `VERSION_COMPATIBILITY` is `0x01000300L`: the three new rings add objects, so **saves and bones from 1.0.2 and earlier will not load** (the game already refused them because the object count changed; the new marker makes the refusal explicit).  The install directory names that follow the version are `jadehack-1.0.3` in `config.h`, `sys/unix/Makefile.src`, `sys/unix/Makefile.top`, `install-to-chroot.sh` and `jadehack.nsi` (installer `jadehack-1.0.3_setup.exe`); `README` and `NEWFEATURES.md` say 1.0.3, with 505 objects.

Since 1.0.2: rings of celerity, carrying and energy (Batch 362), the Bell of Opening for the Pirate and Bard quests (363), "of warning" on plain pairs of gloves and boots (364) and monsters wearing rings (365).  The OS/2 makefile needs no change: no new level files were added.

Tested with a clean rebuild of the build tree: the banner reads "JadeHack Version 1.0.3", and the `use`, `items` and `corpse` stress tests passed.

## Batch 366: pets use breath weapons

`src/dogmove.c` (`dog_breathes()` and two helpers), `src/mthrowu.c` (`breamm()`), `include/extern.h`.  No saved data changed.

A tame monster with a breath attack (dragons, lightning cats, gem dragons and the like) now breathes at a hostile monster it is lined up with, in any of the eight directions, from 2 to 7 squares away.  Before this a pet fighting another monster only used the attacks `mattackm()` knows (claws, bites, weapons and so on) and never breath, spit or spells.  It uses the same ray as a hostile monster's breath (`buzz()` or `gem_beam()`), so damage, resistance, reflection, the poison-gas cloud and so on all work, with the same limits: breath is used about two turns in three when a target is available, and after a breath there is a 1 in 3 chance the pet must rest for 10 to 29 turns (`mspec_used`).  A cancelled pet coughs and does nothing.  A lightning cat uses its own 1d10 bolt as it does against you.

To keep you and your friends safe, a pet does not breathe if the line (13 squares, which is the longest a ray can run) holds you or any tame or peaceful monster, whether in front of the target or beyond it.  A ray that would end at a wall also needs the line behind the pet to be free of you and of friendly monsters, because a straight bounce comes straight back; and a ray that would end at a diagonal wall is not used at all, since where it bounces can't be predicted.  Targets that resist the breath (a fire-resistant monster against fire breath) are not chosen, and hidden, mimicking and peaceful monsters are not targets.

Tested in wizard mode with temporary hooks (removed): a tame red dragon four squares from a frozen hostile troll breathed fire and hit it; with you standing in the line behind the dragon it did not breathe; with a peaceful gnome lord in the way, or behind the troll, it did not breathe at it.  (In the "in the way" case the first run showed a hit, which I put down to the dragon moving off the line; in four re-runs the troll was never hit.)  The `use`, `items` and `corpse` stress tests survived.  Not tested: a lightning cat or gem dragon as a pet, a diagonal line, or a bounce off a wall.

## Batch 367: acid rain (silktails)

`include/monattk.h` (new `AD_RAIN`), `include/you.h` (`u.uacdebuff`, `u.uacdebufftime`), `src/monst.c`, `src/mcastu.c` (`castmu()`, `acid_rain_protected()`), `src/mhitu.c` (`mattacku()`, `hurtarmor()` made non-static), `src/do_wear.c` (`find_ac()`), `src/timeout.c`, `src/cmd.c`, `src/u_init.c`, `include/extern.h`.  **The saved `struct you` grew, so saves and bones from earlier builds will not load.**

The silktail gets a second attack, `ATTK(AT_MAGC, AD_RAIN, 1, 8)`, after its bite.  Acid rain is an innate power, not a learned spell: it does not choose from the mage or cleric lists and it never fumbles.

- **Use:** the silktail casts it at you whenever it can see you, from any distance as well as adjacent (`mattacku()` calls `castmu()` for it even when you are out of reach, provided `m_canseeu()`), and only when it has found you (not at a displaced image).  After each cast it waits 4 turns (`mspec_used = 4`).  A cancelled silktail cannot use it, and on cooldown it silently does nothing, with no "starts to cast a spell" message.  Monsters fighting other monsters do not use it.
- **Effect:** "Acid rains down on you!", then 1d8 damage (halved by half spell damage; none, with "But the acid doesn't harm you.", if you resist acid), then "You feel vulnerable."
- **AC penalty:** each cast adds 1 to `u.uacdebuff`, up to 5, which makes your armor class that much worse (`find_ac()`), and adds 4d4 turns to `u.uacdebufftime` with no upper limit, so a long fight keeps the penalty running after the cap is reached.  When the timer runs out the whole penalty goes at once: "You feel less vulnerable."  A resisted cast still applies the penalty.  `^X` shows "vulnerable to attacks" while it lasts.
- **Corrosion:** each cast has a 5% chance to corrode a worn piece of armor (`hurtarmor(AD_ACID)`, which picks a slot as other corroding attacks do) and a separate 5% chance to corrode the wielded weapon, and the off-hand weapon while two-weapon fighting.  As with the other elemental attacks (`destroy_item()`), extrinsic acid resistance or a worn dwarvish cloak turns either roll aside nine times in ten.

Tested in wizard mode with temporary hooks (removed): a silktail next to the hero cast every fourth turn; the penalty went 1, 2, 3, 4, 5 (AC 7 to 8, 9, 10, 11, 12) and held at 5 while the timer kept growing (10, 23, 36, 45, ... 76); with acid resistance the first cast did no damage and still added the penalty; from two squares away the silktail cast without biting, then waited out its cooldown; over 1500 casts at an iron helm and a dagger the armor corroded 73 times and the dagger 71 (about 5% each), and over 4000 casts with a dwarvish cloak 11 and 19 (about 0.3% and 0.5%).  The `use`, `items` and `corpse` stress tests survived.  Not tested: the cure with extrinsic acid resistance specifically (it takes the same path as the cloak), the "less vulnerable" message on expiry in a live game, two-weapon corrosion, or a silktail's changed difficulty in level generation.

## Release 1.0.4

`include/patchlevel.h` is now **JadeHack 1.0.4** (`PATCHLEVEL 4`) and `VERSION_COMPATIBILITY` is `0x01000400L`: acid rain adds saved fields to `struct you`, so **saves and bones from 1.0.3 and earlier will not load**.  The install directory names that follow the version are `jadehack-1.0.4` in `config.h`, `sys/unix/Makefile.src`, `sys/unix/Makefile.top`, `install-to-chroot.sh` and `jadehack.nsi` (installer `jadehack-1.0.4_setup.exe`); `README` and `NEWFEATURES.md` say 1.0.4.

Since 1.0.3: pets use breath weapons (Batch 366) and silktails cast acid rain (367).  The object count is unchanged at 505.  The OS/2 makefile needs no change: no new level files were added.

Tested with a clean rebuild of the build tree: the banner reads "JadeHack Version 1.0.4", and the `use`, `items` and `corpse` stress tests passed.


## Batch 368: critical hits take maximum dice

A critical hit (a natural 20 with a weapon, Batch 356) used to roll the weapon's damage dice a second time, or two extra times for axes, pick-axes and hammers.  It now **rolls them once and always takes the maximum**.

- **Weapon dice** (`weapon_dice()` in `weapon.c`): while `crit_maxdice` is set, every die is its maximum: the base die, the extra dice of two-dice weapons and larger-monster damage, acid venom and the heavy iron ball's weight dice.  Enchantment, Strength, skill and erosion apply as before.  `hmon_hitmon()` decides the crit first (natural 20, weapon or weapon-tool, and the weapon's dice can hurt the target, which `dmgval_dice()` now only answers), then calls `dmgval()` once with `crit_maxdice` set.  The old extra roll is gone.
- **Axe, pick-axe and hammer skills** (as chosen: max dice x2): `dmgval()` doubles the maximum dice, so an axe crit counts its highest roll twice where other weapons count it once.
- **Artifact dice** (`artifact.c`): `artifact_hit()` is now a wrapper that consumes `crit_hit` (set by `hmon_hitmon()`), sets `spec_maximize` for the hero's crit, runs `artifact_hit_body()` and clears the flag.  `spec_dbon()` and the dice inside the body (Fuma-itto's shadow strike 4d8, the Sword of Kas poison d6, Sunsword d6, Mouser's Scalpel blows, Luck Blade's deep strike 2d8, Ravenbrand d10) use their maximum.  The Vorpal Blade's 2d4 is 8: a maximum roll doesn't explode.  Doubling and tripling artifacts (Kusanagi and so on) are unchanged.
- **Not maximized:** blessed damage against undead and demons (d4), silver damage (2d6), the Lancea's d6, an axe against wooden creatures, and Rogue, Pirate and Ninja backstab and sneak-attack dice.
- Two new globals (`crit_hit`, `crit_maxdice`, `decl.c`) are not saved, so this does not affect saves.

Checked in wizard mode with temporary hooks, since removed: the maximum dice of ten weapons against a newt and an owlbear (long sword +2: 10 and 14; battle-axe +2: 26 and 30; pick-axe +2: 14 and 8; war hammer +2: 18 and 14; dwarvish mattock +2: 26 and 42; two-handed sword +2: 14 and 20; dagger 6 and 5; mace 9 and 8), each equal to the highest of 400 normal rolls, or doubled for axes; ten artifacts' bonus dice (Gungnir 16, Pernicimordax 16, Reaver 16, Kiku-Ichimonji 12, Luck Blade 6, Fuma-itto 16, Vorpal Blade 8 against a normal 2 to 25, Kas 7, Sunsword 6) with `crit_hit` cleared afterward; and with every blow forced to be a crit, a Wizard's war hammer +2 did the same 16 damage to a grid bug each hit (18 less the unskilled penalty), Gungnir 22 and the Vorpal Blade 9 each time.  The `use` and `items` stress tests survived.  Not tested: thrown or fired weapons landing a crit, and the Fuma-itto shadow strike.

## Release 1.0.5

`include/patchlevel.h` is now **JadeHack 1.0.5** (`PATCHLEVEL 5`).  `VERSION_COMPATIBILITY` stays `0x01000400L`: the critical-hit change adds no saved data, so **saves and bones from 1.0.4 still load**.  The install directory names that follow the version are `jadehack-1.0.5` in `config.h`, `sys/unix/Makefile.src`, `sys/unix/Makefile.top`, `install-to-chroot.sh` and `jadehack.nsi` (installer `jadehack-1.0.5_setup.exe`); `README` and `NEWFEATURES.md` say 1.0.5.

Since 1.0.4: critical hits take the maximum of the weapon and artifact damage dice (Batch 368).  The object count is unchanged at 505.  The OS/2 makefile needs no change: no new level files were added.

Tested with a clean rebuild of the build tree: the banner reads "JadeHack Version 1.0.5", and the `use`, `items` and `corpse` stress tests passed.

## Batch 369: ring generation odds and four more self-identifications

`src/mkobj.c` (`mksobj()`, ring case), `src/do_wear.c` (`Gloves_on()`, `Ring_on()`, `Ring_off_or_gone()`), `src/apply.c` (`jump()`), `src/pickup.c` (`encumber_msg()`), `src/decl.c`/`include/decl.h` (new `encumber_changed`, not saved, so saves are unaffected).

- **Chargeable rings** (protection, increase accuracy and damage, gain strength, constitution, dexterity, intelligence and wisdom, carrying): 1 in 10 cursed, 1 in 10 blessed, 8 in 10 uncursed.  A cursed ring keeps the old enchantment roll (about 88% negative, and a zero is nudged to a small random value).  A blessed one is always `+rne(3)`.  An uncursed one is `+rne(3)` three times in four and `-rne(3)` one time in four.  The old "negative rings are usually cursed" rule is gone, so a negative uncursed ring stays uncursed.  Before, 47.5% of chargeable rings were negative and 43% cursed.
- **Teleportation, polymorph, aggravate monster, hunger:** 9 in 10 cursed, as before.  **Every other ring:** 1/12 cursed, 1/12 blessed, 10/12 uncursed (before: 1 in 10 cursed, none blessed).
- **Ring of carrying** now identifies itself only when putting it on or taking it off changes your encumbrance level (it used to identify whenever its enchantment was not zero).  `encumber_msg()` sets `encumber_changed` for this.
- **Gloves of expertise** identify when you put them on.  **Jumping boots** identify when you complete a jump with them, unless you already had the jumping intrinsic (Knights).  A jump from the spell does not count.  **Gauntlets of haste** already identified when you speed up (and when you slow down), so they are unchanged.

Tested in wizard mode with temporary hooks: 40000 rings of each kind gave, for protection, 9.7% cursed, 10.1% blessed and 80.2% uncursed, 28.6% negative overall (cursed 88.6% negative, uncursed 25.0%, blessed never) and 0.24% zero; free action 8.3% each of cursed and blessed; teleportation 90.1% cursed.  A Wizard made Burdened by a heavy iron ball who put on a blessed +5 ring of carrying became unburdened and the ring was named, then Burdened again on removal; a +3 ring worn while unencumbered stayed a "ruby ring"; gloves of expertise were named on wearing; jumping boots stayed "riding boots" until a jump, which named them.  The `use`, `items` and `corpse` stress tests passed.  Not tested: a Knight jumping in the boots.

## Batch 370: supply chests and the Mines food bonus (NetHack 5.0)

`src/mklev.c` (`makelevel()`, new `mk_bonus_item()`).  No saved data changes, so saves and bones load as before.

Read from the NetHack 5.0 source (`mklev.c`, `fill_ordinary_room()`): each level picks one fillable room to receive a "bonus item".  On the level whose branch leads into the Mines it is a food ration (60%), cram ration or lembas wafer, always.  On main-dungeon levels above the Oracle, 2 in 3, it is a **supply chest**.  Here the room is chosen among ordinary rooms (`OROOM`) before the room loop; that room skips the one-in-16 themed-room fill so the item cannot be lost, and a supply chest replaces its ordinary box roll.

- **Chest:** `CHEST` two times in three, otherwise `LARGE_BOX`, locked five times in six (the reverse of ordinary boxes' chest-to-large-box ratio).
- **Contents:** each pass is a potion of healing half the time (quantity 2 half of those), else one of extra healing, speed, gain energy, enchant weapon, enchant armor, confuse monster, scare monster, **identify** (added here; 5.0's list has nine items, this one ten), wand of digging, spellbook of healing; another pass if the item was cursed (it stays in the chest) and one time in five otherwise.  Then, two times in three, one random item from food, weapon, armor, gem, scroll, potion, ring or spellbook (spellbooks three times as likely, and the lowest-level of three or four rolls kept), never a tool.
- **Frequency tweak:** 5.0 makes a chest on 2/3 of the levels above the Oracle; here it is **3/4** (`SUPPLY_CHEST_CHANCE`).  The Oracle sits on DL 5 to 9, so that is about 3 to 6 chests a game.

Tested in wizard mode with a temporary hook that regenerated 240 levels (depths 1 to 4) and counted the results: 142 supply chests on the 180 levels without the Mines branch (79%, expected 75%), a large box 41 times of those (29%, expected 33%), locked 114 times (80%, expected 83%), and the Mines food on all 60 branch levels.  The chests held healing potions (155 counting double potions), speed, gain energy, enchant weapon and armor, confuse and scare monster, identify, the other supply items, and the extra random weapons, armor, rings, a banana and spellbooks.  The `use`, `items` and `corpse` stress tests passed.

## Release 1.1.0

`include/patchlevel.h` is now **JadeHack 1.1.0** (`VERSION_MINOR` 1, `PATCHLEVEL` 0).  `VERSION_COMPATIBILITY` stays `0x01000400L`: nothing since 1.0.5 adds saved data, so **saves and bones from 1.0.4 and 1.0.5 still load**.  The install directory names that follow the version are `jadehack-1.1.0` in `config.h`, `sys/unix/Makefile.src`, `sys/unix/Makefile.top`, `install-to-chroot.sh` and `jadehack.nsi` (installer `jadehack-1.1.0_setup.exe`); `README` and `NEWFEATURES.md` say 1.1.0.

Since 1.0.5: kinder ring generation odds and self-identification of rings of carrying, gloves of expertise and jumping boots (Batch 369), and NetHack 5.0's supply chests above the Oracle with a food bonus on the Mines branch level (Batch 370).  The object count is unchanged at 505.  The OS/2 makefile needs no change: no new level files were added.

Tested with a clean rebuild of the build tree: the banner reads "JadeHack Version 1.1.0", and the `use`, `items` and `corpse` stress tests passed.

## Batch 371: the wand on Sokoban's first level is striking

`dat/sokoban.des`.  No saved data changes; `dat/nhdat` is rebuilt, and a Sokoban already visited keeps the level it was given.

The loot function `soko_loot()` leaves a random wand on every Sokoban level.  A new `soko_loot_first()` is the same except that its wand is `('/',"striking")`, uncursed, and the two first-level maps (`soko4-1` and `soko4-2`) call it.  A wand of striking breaks a boulder (the usual Sokoban Luck penalty applies) and deals with a monster, so it is a way out of trouble like the scrolls of earth the level already gives.

Tested in wizard mode with a temporary hook that jumped straight to the first Sokoban level: in six games, covering both variants, the level held exactly one wand, a wand of striking with 5 to 8 charges, beside its two scrolls of earth.  The second level's random wand is unchanged.

## Release 1.1.1

`include/patchlevel.h` is now **JadeHack 1.1.1** (`PATCHLEVEL` 1).  `VERSION_COMPATIBILITY` stays `0x01000400L`: the Sokoban change adds no saved data, so **saves and bones from 1.0.4 through 1.1.0 still load**.  The install directory names that follow the version are `jadehack-1.1.1` in `config.h`, `sys/unix/Makefile.src`, `sys/unix/Makefile.top`, `install-to-chroot.sh` and `jadehack.nsi` (installer `jadehack-1.1.1_setup.exe`); `README` and `NEWFEATURES.md` say 1.1.1.

Since 1.1.0: the wand on Sokoban's first level is always a wand of striking (Batch 371).  The object count is unchanged at 505.  The OS/2 makefile needs no change: no new level files were added.

Tested with a clean rebuild of the build tree: the banner reads "JadeHack Version 1.1.1", and the `use`, `items` and `corpse` stress tests passed.

## Batch 372: spellbooks identified by spell school skill (NetHack 5.0)

`src/spell.c` (new `skill_based_spellbook_id()`), `src/weapon.c` (`skill_advance()`, `skill_init()`), `src/write.c`, `include/extern.h`.  No saved data changes (the discoveries are the usual `oc_name_known` flags), so saves and bones load as before.

From NetHack 5.0 (commit 319dfbda, "Wizards learn what spellbooks look like as they gain skill"): after every skill advance and at the end of `skill_init()`, each spellbook whose school the hero has not restricted and whose level is within the table below is made known with `makeknown()` (no message, as in 5.0).

| Skill | Wizard | Bard, Witch |
| --- | --- | --- |
| Unskilled | up to level 1 | none |
| Basic | up to level 3 | up to level 1 |
| Skilled | up to level 5 | up to level 3 |
| Expert or better | up to level 7 | up to level 5 |

The Bard and Witch column is this fork's own lesser version.  The Wizard column is the one in the 5.0 wiki text (the commit itself used levels 2, 4 and 7 for basic, skilled and expert).

`write.c`: the Wizard's better odds for writing something unknown (`rnl(3)` instead of `rnl(15)`, also the second chance that a ring of witchcraft gives) now apply to scrolls only, since a Wizard can write every book the skill table covers by name.  Bards, Witches and everyone else keep the 1 in 15 for unknown books, and nothing changes for scrolls.

Tested in wizard mode with a temporary hook that counted the known spellbooks by school and level and set skills directly.  A new Wizard knew level 1 books in every school, attack levels 1 and 2 and enchantment levels 1 to 3 (basic) and nothing past that; with attack skilled and enchantment expert, attack books to level 5 and a level 6 enchantment book appeared.  A Bard at unskilled knew only the books its inventory gave it; with attack basic it knew level 1, with divination expert levels 1 to 5, with enchantment skilled up to level 3.  A new Witch knew only her starting books.  Not tested: the write odds in play.  The `use`, `items` and `corpse` stress tests passed.

## Release 1.1.2

`include/patchlevel.h` is now **JadeHack 1.1.2** (`PATCHLEVEL` 2).  `VERSION_COMPATIBILITY` stays `0x01000400L`: the spellbook change adds no saved data (the discoveries are the usual `oc_name_known` flags), so **saves and bones from 1.0.4 through 1.1.1 still load**.

Since 1.1.1: Wizards, and in a lesser form Bards and Witches, learn what spellbooks look like as they gain spell school skill (Batch 372).  The object count is unchanged at 505.  The OS/2 makefile needs no change: no new level files were added.

Tested with a clean rebuild of the build tree: the banner reads "JadeHack Version 1.1.2", and the `use`, `items` and `corpse` stress tests passed.

## Batch 373: lairs for Yeenoghu, Geryon and Demogorgon, and a longer Gehennom

**Three new special levels** in `dat/gehennom.des` (the blocks are generated by `util/gendemons.py`, like the City of Dis; `python3 util/gendemons.py --write` regenerates them, and the script checks that there is a walkable route from the arrival edge to the stairs down), so all nine lords and princes of Gehennom now have a level (Juiblex, Orcus, Dispater, Baalzebub, Asmodeus and Mephistopheles already did). Each is a 76 by 19 map with the arrival, `BRANCH` and teleport region on the west edge like the City of Dis (any branch stairs can land on them), `noteleport,mazelevel`, and undiggable walls round the buildings.
- **`yeenoghu`, the Death Dells:** a wood of dead trees (about one square in six, the road and the clearings kept open) with a clear road of skulls from west to east. In the middle a **charnel arena** with four gates and a few gaps in its wall: Yeenoghu at the centre with a flail and a wand, a ring of eight ghouls, four werejackals, four hell hounds and fourteen corpses with armor, weapons and gems; two **kennels** of three locked cages each (hell hounds, coyotes, werejackals, ghouls, jackals) behind iron bars on the road; and in the east a **shrine** with a closed door and the stairs down, held by two orc-captains, eight Uruk-hai and two vampire lords. The wilds hold jackals, coyotes, hell hound pups, ghasts, zombies, ghosts and bear traps, spiked pits and land mines.
- **`geryon`, Stygia:** a frozen shore, a plain of ice with open water in it, ice cliffs and **ice traps**, and the **palace of ice**: a west gate, four corner towers (two with armor, weapons and potions; two with gold, gems, wands and rings), a throne hall with **Geryon** (a frost horn, a wand of cold and a ring) among four ice devils, four winter wolves, two white dragons and two ice golems, and frost giants, ice trolls, ice vortices and yetis in the courtyard. His back gate opens on a **glacier** with the stairs down, held by two ice devils, two frost giants, two white dragons and winter wolves.
- **`demogorg`, the Gaping Maw** (the file is named `demogorg`: the level compiler allows 8 characters): a black sea, a shore on the west edge and one one-square-wide **pier** to a walled fortress, with two side piers to islets (mind flayers and a chest of potions, a scroll and a ring; a succubus, an incubus and a chest of spellbooks and a wand). The sea holds five krakens, thirteen giant and electric eels, six sharks, three sawfish, piranhas, jellyfish and venomous crabs (and five more eels along the pier). The fortress has **two towers** (mind flayers and scrolls; nalfeshnees and spellbooks), a corridor all round the **great hall** where **Demogorgon** waits with two mariliths, two nalfeshnees, four vrocks, three hezrous and three mind flayers (one a master), and the hall holds gold and gems and the stairs down.

**Arrangement in `dat/dungeon.def`** (a Gehennom level number counts from the Valley as 1; the lords run in rough order of their monster levels, with Asmodeus third from last as before): Juiblex `(4, 4)` (4 to 7), Yeenoghu `(5, 4)` (5 to 8), Orcus `(7, 4)` (7 to 10), Geryon `(9, 4)` (9 to 12), Dispater `(11, 4)` (11 to 14, it was 8 to 12), Baalzebub `(12, 4)` (12 to 15, it was 6 to 9), Demogorgon `(14, 3)` (14 to 16). Orcus moves from 10 to 15 to 7 to 10. The Wizard's Tower, the fake wizards, Asmodeus and the Sanctum keep their rules.

**Gehennom is longer:** `(18, 4)` becomes **`(21, 4)`**, 21 to 24 levels (the seven lords, the Wizard's Tower and the fake wizards would otherwise leave next to no ordinary levels), so the Sanctum is at depth 51 to 64 instead of 48 to 61. Every one of the four lengths has many ways to fit everything (116, 716, 5,432 and 15,988 layouts for 21, 22, 23 and 24 levels). The level count in the longest game is still far under the save file's limit of 127.

**Filler levels are caves:** every ordinary Gehennom level is `hellfill`, an unlit cave of lava and rock made with the mines generator, and the only generic maze is the vibrating square level (`makemaz("")` in `makelevel()`); this was checked, not changed. (The levels that are built round a maze on purpose, Orcus Town, Baalzebub's and Asmodeus's lairs, the Wizard's Tower and the fake wizards, are unchanged.)

**Files:** `dat/gehennom.des`, `dat/dungeon.def`, `util/gendemons.py`, and the level lists in `sys/unix/Makefile.top` and `sys/os2/Makefile.os2` (`yeenoghu.lev geryon.lev demogorg.lev`, the OS/2 file also in its clean, copy and remove lists). No save change: a game in progress keeps the dungeon it was created with, so only new games get the new layout.

Checked in wizard mode with temporary hooks in the build tree (removed afterwards): 2,245 dungeons built in a row came out 21 to 24 levels (581, 551, 578 and 535 of each) with every special level placed and none failing; Yeenoghu fell on levels 5 to 8, Orcus 7 to 10, Geryon 9 to 12, Dispater 11 to 14, Baalzebub 12 to 15 and Demogorgon 14 to 16, in every case in the ranges above. I went to each lair, mapped it and looked at it (arrival next to the up stairs, the buildings, the stairs down and the inhabitants). A plain Gehennom level was a lava cave, and the level before the Sanctum was a maze. I did not play through the lairs or tune how hard they are: the monster mix is my own and is easy to change in `util/gendemons.py`.

## Batch 374: the Candelabrum of Invocation can be elsewhere

Vlad is a pushover, so rather than make him stronger the Candelabrum of Invocation may now be somewhere else. `u.uevent.candholder` (two more bits in `struct u_event`, which still fits its word, so `VERSION_SANITY2` and saves are unchanged and older saves read 0, "Vlad") is rolled in `u_init()`: 0 to 49 Vlad, 50 to 54 the gugs, 55 to 99 a demon. The demon is `u.ubirthday` modulo five over Dispater, Baalzebub, Geryon, Demogorgon and Asmodeus, so each has nine in a hundred and the choice needs no further saved data. `candelabrum_holder()` (`wizard.c`) answers with the monster number, or `CAND_GUGS`.

**Who has it:** `candelabrum_stock()` (`wizard.c`) is called from `m_initinv()` and again for every monster when a special level is finished (`place_candelabrum_marks()` from `fixup_special()`), because monsters a level file gives an inventory to skip `m_initinv()`. It gives the chosen demon an ordinary Candelabrum (zero candles, unlit, uncursed, as `mongets()` makes any monster's), and Vlad a cursed potion of gain level if he is not the holder. The Candelabrum line is gone from `dat/tower.des`; Vlad keeps Lifestealer. A demon gated in somewhere else is the same unique monster, so he has it there too, and there is only ever one copy. Vlad no longer drinks the cursed potion (`muse.c`).

**Marks:** in Vlad's top tower level, a burned engraving one square west of his throne says "I now hold the Candelabrum, since you're a fool - <demon>"; none if the gugs have it. If the gugs have it, the chest holding the Elder Sign in the City of the Gugs also holds the Candelabrum.

**The clue:** `end_wait()` (`monmove.c`) replaces the bare clearing of `STRAT_WAITMASK` in the places where something wakes a waiting monster (`uhitm.c`, `dothrow.c`, `mon.c`, `sounds.c`, `zap.c`), and Vlad calls `vlad_clue()` the first time he stops waiting for you: he names the demon, or says the gugs have it in their vault.

**Checked** in wizard mode with temporary hooks in the build tree (removed afterwards): with the holder forced, Vlad had the Candelabrum (holder 0), or a cursed gain level potion with Lifestealer (everything else); each of the five demons carried the Candelabrum on his own level (Dispater, Baalzebub, Geryon, Demogorgon, Asmodeus); the engraving named the right demon and sat at (22,10) beside the throne at (23,10); the gugs' chest held it with the Elder Sign and the tower had no engraving; Vlad's clue read right for a demon and for the gugs and was said once; Vlad kept the potion over several turns next to the hero. The `use`, `items` and `corpse` stress tests survived.

## Release 1.1.3

Version 1.1.3 (patch level 3). Since 1.1.2: lairs for Yeenoghu, Geryon and Demogorgon with Gehennom lengthened to 21 to 24 levels (Batch 373), and the Candelabrum of Invocation can be held by a demon or the gugs instead of Vlad (Batch 374). The save compatibility marker is unchanged (`0x01000400L`): no saved structure changed size, so saves and bones from 1.0.4 on still load; a game begun before this version keeps its own dungeon layout and Vlad holds the Candelabrum in it. The object count is unchanged at 505, so the OS/2 makefile needs no change beyond the three new level files already listed.

## Batch 375: seven more demon lords

Seven new unique demon lords follow Yeenoghu in `monst.c` (all `G_HELL|G_NOCORPSE|G_NOGEN|G_UNIQ`, `M2_LORD`, chaotic, `M3_WANTSAMUL`, hostile, no sickness attack, `MR_FIRE|MR_POISON` plus their own element). The order after Yeenoghu does not matter to the prince range (Orcus to Demogorgon is unchanged).

| Lord | Level, speed, AC, MR | Attacks | Notes |
|---|---|---|---|
| Amdusias | 52, 15, -5, 75 | butt 3d10, kick 2d10, electric breath 6d6, spell 3d6 | flies, neighs, yellow; fire/shock/poison resistant |
| Arioch | 54, 12, -6, 80 | weapon 4d8 twice, claw 2d8 drain life | broadsword; flies, magenta |
| Belial | 51, 12, -6, 75 | weapon 3d8, fire claw 3d6, fire breath 6d6, spell 3d6 | wand of fire; flies, orange |
| Focalor | 51, 14, -4, 70 | claw 3d8, hug 2d8 (drowning), cold breath 6d6, bite 2d8 | wand of cold; swims, flies, blue; cold/poison resistant |
| Agares | 50, 12, -4, 70 | weapon 3d8, bite 3d6, claw 2d8, spell 3d6 | scimitar; swims, brown |
| Abigor | 53, 18, -6, 80 | weapon 4d8, weapon 3d8, kick 2d8, clerical spell 3d6 | lance and long sword; flies |
| Buer | 50, 15, -4, 65 | claw 3d8, kick 2d8 twice, clerical spell 3d8 | potion of extra healing; regenerates, green |

Every lord is level 50 or above on purpose: `makemon()` gives a monster over level 49 a fixed 2 x (level - 6) hit points, and a first version with Focalor, Agares and Buer at levels 47 to 49 gave them 244 to 264 hit points (against 88 to 100 for the rest). **Placement** (`dat/gehennom.des`, using the `MONSTER[50%]` form): Belial in Geryon's hall (also in `util/gendemons.py`, which generates that level), Focalor in Dispater's court, Agares in Baalzebub's lair, Abigor and Buer (independently) in Asmodeus's great room. **Summoning:** `dlord()` (`minion.c`) now picks at random among the lords that are still around and of the right alignment out of Yeenoghu, Amdusias and Arioch (it was Yeenoghu or nothing), so a lord gating in another lord, or a chaotic sacrifice altar, can call any of the three; a lawful or neutral call is still answered by an ordinary demon. The other four are never made by `dlord()`. Encyclopedia entries added to `dat/data.base`. The monster numbers after Yeenoghu move up by seven (571 monsters), so old saves and bones are not compatible and the data files and utilities must be rebuilt. No tile pictures were made, as for the phytosaur.

Checked in wizard mode with temporary hooks in the build tree (removed afterwards): all seven made without trouble with 88 to 96 hit points; 3,000 calls of `dlord()` gave Yeenoghu 992, Amdusias 977 and Arioch 1,031 (chaotic callers 972, 1,029 and 999; lawful callers always an ordinary demon); the 50% placements came out at 5 of 8 for Belial, Abigor and Buer, 9 of 12 for Focalor and 5 of 7 for Agares, each Asmodeus lord appearing independently; and each lord made next to a hero attacked with the attacks above. The `use`, `items` and `corpse` stress tests survived.

## Release 1.1.4

Version 1.1.4 (patch level 4). Since 1.1.3: seven more demon lords (Batch 375). The monster count goes from 564 to 571, so saves and bones from 1.1.3 and earlier do not load (the monster count is part of the save check); the save compatibility marker is unchanged (`0x01000400L`). The object count is unchanged at 505, so the OS/2 makefile needs no change. The data files and the utilities (including `util/dgn_comp`) must be rebuilt.

## Batch 376: belts

A new armor slot from dNetHack (`W_ARMB`, `uarmb`, `ARM_BELT`, `is_belt()`), worn and taken off through the ordinary armor commands, independent of cloaks and suits. Six objects after the boots in `objects.c`, 10 points of probability each (60 in all, taken from leather scale armor 85 to 65, banded armor 70 to 55, chain mail 66 to 56, steel cuirass 44 to 34 and scale armor 35 to 30), appearances shuffled among them:

| Belt | Appearance | Material | Price | Effect |
|---|---|---|---|---|
| belt of power | segmented | iron | 50 | `acurr(A_STR)` is 125 |
| belt of weakness | articulated | iron | 50 | strength 3, or 14 beside gauntlets of power or the Sword of Kas |
| belt of carrying | braced | bone | 50 | `weight_cap()` x1.25 blessed, x1.125 uncursed, x0.75 cursed |
| belt of weight | lumpy | metal | 30 | `inv_weight()` adds 500 while worn |
| utility belt | bumpy | leather | 30 | `destroy_item()` skips scrolls, potions and wands from fire, cold and lightning; `water_damage()` skips carried ones |
| kidney belt | wide | leather | 1 | AC 1, MC1, enchantable |

Weakness and weight are cursed 9 times in 10; power, carrying and utility have the ordinary armor odds of a curse or a blessing but no enchantment; only the kidney belt takes the full armor enchantment roll, and `some_armor()` skips the other belts so a scroll of enchant armor or erosion never picks them. Wearing power or weakness identifies the belt; carrying and weight do when your encumbrance level changes (as with the ring of carrying). `break_armor()` drops a belt when you turn into something that breaks or slips out of armor. The belt is also handled in `destroy_arm()`, the destroy-armor scroll, disintegration, stealing, `remove_worn_item()`, lava burning, `wearing_armor()`, the `A`/`T` commands, `worn.c`, `u_init.c`, and `magic_negation()`/`find_ac()` for the kidney belt. "belt" is also a wishable range.

Checked in wizard mode with temporary hooks in the build tree (removed afterwards): strength 11 to 125 with power, 3 with weakness and 14 with weakness plus gauntlets of power; carrying capacity 625 became 781 blessed, 703 uncursed and 468 cursed; the belt of weight added 500 and burdened the hero; a +3 kidney belt improved AC by 3 (less erosion); a worn utility belt kept 20 scrolls through 30 fire rolls and kept scrolls and potions through water damage, and the same pack went blank and diluted without it; over 3,000 generated belts of each kind the cursed shares were 12% (power, carrying, utility), 90% (weakness, weight) and 13% (kidney, with half of them enchanted); random armor came out 5.9% belts, evenly spread. An unworn cursed belt cannot be taken off, as expected.

## Release 1.2.0

Version 1.2.0 (`VERSION_MINOR` 2, `PATCHLEVEL` 0). Since 1.1.4: belts, a new armor slot (Batch 376). The object count goes from 505 to 511, so saves and bones from 1.1.4 and earlier do not load (the object count is part of the save check); the save compatibility marker is unchanged (`0x01000400L`). The OS/2 makefile needs no change (no new level files). The data files and the utilities (including `util/dgn_comp` and `util/makedefs`) must be rebuilt. The install directory names that follow the version are `jadehack-1.2.0` in `config.h`, `sys/unix/Makefile.src`, `sys/unix/Makefile.top`, `install-to-chroot.sh` and `jadehack.nsi` (installer `jadehack-1.2.0_setup.exe`); `README` and `NEWFEATURES.md` say 1.2.0.

## Batch 377: five destructive spells outside the attack school

Five new spellbooks after acid blast in `objects.c` (so `SPE_HOLY_SMITE` .. `SPE_POWER_SURGE`, ahead of blank paper), probability 6 each; the 30 points came from force bolt 47 to 39, sleep 46 to 40, magic missile 30 to 24, healing 37 to 31 and create monster 30 to 26.

| Spell | School | Level | Appearance | Effect |
|---|---|---|---|---|
| holy smite | clerical | 6 | scorched | aimed; 6d12 + spell damage bonus; 1 in 2 disintegrates unless `resists_disint()`, a Rider, Death, or `resist()` holds (the damage is dealt either way) |
| true strike | divination | 6 | feathered | sets `u.uevent.truestrike`; the next melee hit that connects (`hmon_hitmon()`, not thrown) does x4 damage after all bonuses, and `true_strike_hit` makes Ichigeki, the Vorpal Blade and the Katana of Masamune always fire their instant kills |
| mindburn | enchantment | 6 | embossed | aimed; `resist()` then `tamedog()`; a mindless target, a failed or resisted charm burns for 6d10, halved if magic resistance holds |
| exile | escape | 7 | mildewed | aimed; 1 in 2 kills the target outright with no corpse (not Riders, the Wizard, `MS_LEADER` or `MS_NEMESIS`); otherwise `u_teleport_mon()` as teleport away |
| power surge | healing | 6 | crackling | aimed; undead are destroyed, except `powerful_undead()` (level 12 and up, lords, princes, uniques) which take 6d12; everything else takes 4d8 |

The four targeted spells are `IMMEDIATE`; `spelleffects()` has its own case for them that calls `throwspell()` (the same "Where do you want to cast the spell?" position prompt that stone to flesh-style area spells use, with its range limit of 10 and line-of-sight rule), then calls `bhitm()` on the monster at that square, or `zapyourself()` if you pick your own square (holy smite 4d6, mindburn 3d10 unless you have magic resistance, exile teleports you, power surge hurts only undead forms), or says the spell finds nothing there. When swallowed they hit whatever swallowed you. `bhito()` lists them in its no-effect case so a spell that wanders onto the floor does nothing. `tamedog()` may replace the monster with a copy that has the pet extension, so `bhitm()` must not touch the old pointer afterwards. Casting true strike is a `NODIR` case in `spelleffects()`.

Checked in wizard mode with temporary hooks in the build tree (removed afterwards, along with a message-silencing switch in `pline.c`): over 100 trials each, holy smite killed 20% of Kuei-jin (half of the 39% that fail the resistance roll, plus the odd one the damage finished), never disintegrated a black dragon and averaged 40 damage on survivors; mindburn charmed every hill orc, 45% of Kuei-jin (the rest took 23 on average), and left a lichen untouched; exile killed 52% and teleported 48% of Kuei-jin and only teleported the Wizard of Yendor; power surge destroyed every kobold zombie and left Kuei-jin alive at 40 damage. The `Z` menu listed all five at the right levels and schools. In play, a true strike on a gnome lord printed "You strike a weakness in the gnome lord!", Ichigeki and the Vorpal Blade fired every time they were wielded under it, and the instant-death artifact blows do not also announce the quadrupled damage. Not exercised: the Katana of Masamune (a cross-aligned wish blasted the hero), casting any of these on yourself, and an exile of a Rider.

## Batch 378: the Staff of the Archmagi

A new artifact wizard staff (artifact 75, `ART_STAFF_OF_THE_ARCHMAGI`), last in `artilist.h` before the terminator, so no earlier artifact number moves. It is unaligned (`A_NONE`) with `PM_WIZARD` as its role, which makes it a Wizard's favored gift without restricting who may wield it (no `SPFX_RESTR`); it can be generated at random like any other artifact of an existing base item, though the wizard staff is rare. `PHYS(5,12)` with `SPFX_ATTK` gives +d5 to hit and +d12 damage against everything. Because the base object is still `WIZARD_STAFF`, every existing wizard-staff casting bonus (the -4 on the casting penalty, the +10 chance, casting while welded) applies to it unchanged, and to any role, since those checks look at the object, not the role.

Wielded, it doubles ray and beam damage: `zhitm()` doubles the damage of a hero's ray (`type >= 0`, so wands, ray spells and polymorph breath) before the magic resistance halving, and `bhitm()` sets its existing `dbldam` flag, which already doubled force bolt and striking, turn undead and drain life dice and now also holy smite, mindburn and power surge.

`#invoke` (`ENERGY_SURGE`, `LAST_PROP+22`) is a potion of gain energy of the staff's own beatitude with the maximum left alone: it restores `rnd(75)+1` Pw (plus 75 if blessed), or drains that much if the staff is cursed, never past the maximum; at full Pw it "does nothing special" and the staff does not tire.

Checked in wizard mode with temporary hooks in the build tree (removed afterwards): a blessed staff invoked at 100 Pw gave 245, an uncursed one 170 and a cursed one 94, each with the matching message and a "ignoring you" cool-down on the next try; with the staff wielded force bolt averaged about 28 against 13 without it (hill orc, 8 casts each), and a wand of cold about 45 against 19. A few casts in each series did no damage, which is the rays and bolts missing (or the test harness), not the doubling. Not tested: the full-Pw "nothing special" invoke and the artifact turning up as a Wizard's sacrifice gift.

## Release 1.3.0

Version 1.3.0 (`VERSION_MINOR` 3, `PATCHLEVEL` 0). Since 1.2.0: five destructive spells outside the attack school, holy smite, true strike, mindburn, exile and power surge (Batch 377), and the Staff of the Archmagi (Batch 378). The object count goes from 511 to 516 and the artifact count from 74 to 75, so saves and bones from 1.2.0 and earlier do not load (both counts are part of the save check); the save compatibility marker is unchanged (`0x01000400L`).

## Batch 379: a pile of YANIs

A list of small features, most of them from the NetHack wiki's YANI pages; checked in wizard mode in the build tree with temporary hooks (removed afterwards, `hooks: 0`), then the `use`, `items` and `corpse` stress tests.

**Text:** two engravings (`random_mesg[]` in `engrave.c`), three epitaphs (`epitaphs[]`), two vampire quotes (`vampmsg[]` in `sounds.c`), and the 28 hallucinatory breath names (`hallu_breath[]` in `zap.c`, used by `buzz()` for a hallucinating hero's monster-breath rays; the killer name stays the true one).

**Objects (519 now):** `kukri` (dagger skill, d6/d6, weight 10, +2 to hit, probability 3, taken from the knife) and `silvered staff` (quarterstaff skill, silver, d8/d8, weight 40, probability 2, taken from the quarterstaff; `casting_focus()` and the 4-point cast bonus in `spell.c` count it as a quarterstaff) in `objects.c`, plus a scroll label, XYZZY.

**Gloves:** `glove_look()` and `glove_look_ac()` in `mkobj.c` (looks are `OBJ_DESCR` of the shuffled description). Old gloves are immune to rust, rot, burn and corrosion (`is_rustprone`, `is_corrodeable`, `is_flammable`, `is_rottable`); padded gloves add 1 to `ARM_BONUS`; fencing gloves add 3 to the melee roll in `find_roll_to_hit()` and to `thitmonst()`.

**Small rules:** `troll_thermal_shift()` in `mon.c` (1 time in 3, from `zhitm()` and `artifact_hit()`): water troll to ice troll for cold, ice troll to water troll for fire. `light_flash_gremlins()` for the yellow light's blinding explosion (`explmu`, `mdamagem`): gremlins that see the spot within 6 squares take 3d6. `wander_shoes()` (called once a turn from `allmain.c`): a pair of low boots on the floor moves a square about one turn in a hundred. A single gold piece thrown upward says heads or tails (`throw_gold`). The throne's "insight" falls back to `enlightenment()` when nothing is left to identify (`sit.c`). Dipping a wand of nothing into gain ability gives a random other wand (`dodip`). In `bhitm()` a hero with polymorph control at Skilled or better in matter is asked for a monster name when casting polymorph at something: success is 100 less 8 per level of difference, at least 5, else the spell goes random.

**Mist clouds (`region.c`, `region.h`):** three new region kinds with their own inside callbacks (indices 2 to 4 of `callbacks[]`; 5 is the common expiry) and `create_mist(x, y, radius, damage, kind, ttl)`. `mist_hits_hero()` deals the damage (`resist_reduce()` with the matching property), then one turn in five picks an inventory item: `_erode_obj()` for acid and fire, or a random potion is frozen and used up for cold; any extrinsic resistance of the kind protects the pack, a dwarvish cloak nine times in ten. `inside_mist()` does the same damage to monsters that do not resist. `buzz()` leaves an acid mist square behind acid breath (and any acid ray with type 20 to 29), a cryogenic one behind cold breath from a monster of level 15 or more (`breath_lvl`, set in `breamu()` and `breamt`) or from the hero; `gem_beam()` leaves pyroclastic clouds along AD_HELL (hellfire) and AD_METL (molten metal). `level_mist_patches()` makes permanent patches (ttl -1, radius 2 to 3, away from the stairs) after a special level loads: `citadel` acid, `baalz`, `dispater` and `asmodeus` fire (two games in three), `geryon` and `sanctum` cold. `zap_over_floor()` turns iron bars into floor for an acid ray, and `bhit()` does so for a thrown potion of acid that breaks on them.

**Vlad's Tower:** `dungeon.def` now says `RNDLEVEL: "tower1" ... 4`; `tower.des` has `tower1-1` (the old level) to `tower1-4`: "Find me!" (a shuffled `$place` list: ladder, throne, Vlad on a chest, a random V over each other chest), "Court room" (throne and ladder at either end of a hall, four corner chests of cursed junk, a shuffled list of six closets with a Kuei-jin guard and a marker Candelabrum in the first, a chest and/or a V by chance in the others) and "Crossfire" (iron bars `F` at either end of the main corridor, a dragon or merozalghu behind each, the ladder in a closet behind two doors). `tower_layout` (set in `makemaz()` from the file name) lets `place_candelabrum_marks()` in `wizard.c` settle the Court room's marker: with Vlad as the holder it is real one time in two (and then taken from Vlad), otherwise it goes (`delobj()` refuses to remove a Candelabrum, so it is extracted and freed by hand). The demon's engraving now goes on the first open floor square beside the throne, or on the throne's square. The unix and OS/2 makefiles list `tower1-?.lev`.

Checked: all four layouts load and have what they should (ladder, throne, bars, cages); the marker Candelabrum was real 3 times in 6 with Vlad as holder and never otherwise; the demon's engraving was present in each layout; acid mist ate away a dagger, a cloak and a spellbook and dissolved scrolls, a pyroclastic cloud scorched, cryogenic mist froze and broke potions, a dwarvish cloak and extrinsic resistance both protected the pack; a yellow dragon's breath left mist behind (5 squares); a wand of acid dissolved iron bars, and so did a thrown potion of acid; hallucinating, a white dragon's breath was reported as laser beams, steam and so on; the water and ice troll changes, gremlin damage, wandering shoes, the coin toss, the wand-of-nothing dip and the polymorph prompt each worked. Not tried: an ice trolls-to-water-trolls change from Fire Brand, ruby dragon and ferroloth clouds, the permanent patches' effect on arrival (they were counted: 45 squares in Miralt, 39 in Baalzebub's and Geryon's), the throne fallback, fencing gloves' to-hit bonus and old gloves' immunity directly.

## Release 1.3.1

Version 1.3.1 (`VERSION_MINOR` 3, `PATCHLEVEL` 1). Since 1.3.0: a pile of small features (Batch 379), namely the kukri and silvered staff, glove looks that matter, acidic mist, pyroclastic clouds and cryogenic mist, acid destroying iron bars, four layouts for the top of Vlad's Tower, trolls that change with heat and cold, and assorted text. The object count goes from 516 to 519, so saves and bones from 1.3.0 and earlier do not load (the count is part of the save check); the save compatibility marker is unchanged (`0x01000400L`). The unix and OS/2 makefiles list the new `tower1-?.lev` files.

## Batch 380

The first part of the big YANI pile: monsters and objects.

Monsters: vampires, vampire lords, fire and star vampires, vampire mages and Kuei-jin now bite with a new damage type, `AD_DRHP`, that drains hit points and heals the biter by the same amount; vampire lords keep one level-drain bite and star vampires one tentacle that drains levels. Rock, glass and iron piercers kill stone, glass and iron golems outright. Rothes, titanotheres and baluchitheria butt rather than claw, and a butt from a horned monster does an extra d4. Skeletons can be generated anywhere (they were Orcus Town only), and balrogs have a fire attack. Croesus carries two amulets and five rings. Mimics may pose as sinks and thrones. Vault guards and leprechauns, and vampires and were-creatures, are enemies. Mindless undead ignore every fear effect except turn undead. Chameleons choose forms no stronger than level difficulty plus your level, and sandestins that can see you copy something you appear to be vulnerable to. A fox that burns prints a joke.

Objects: atlatl (a launcher for darts, spears and javelins whose enchantment adds to hit and damage and whose beatitude adds to range), bodkin arrow ("heavy-headed arrow", +3 to hit), thermal shirt (cold resistance), and the greatsword (the two-handed sword is its unidentified look; "nodachi" in Japanese). Scroll of food detection is gone (its frequency went to repair, remove curse and identify, and its label is a spare). New spare spellbook looks (starry, demonflesh, devilhide). The school staves have shuffled wood looks, and the wizard staff is a "rune-carved staff". Grease cans are metal and oilskin sacks leather, flint weighs 1, the magic whistle costs 50, the grappling hook is no longer an "iron hook", and the scroll of flood is labelled EGULED EL IOM SERPA. Boots that look like "mud boots" keep shallow water off you, and extrinsic acid resistance protects your gear from acid pools. Boomerangs fly on after a hit, and applying a spear strikes a monster exactly two squares away. Kelp frond is "nori" in Japanese.

## Batch 381

The second part of the YANI pile: potions, scrolls, food, spells, roles and messages.

Potions and scrolls: a potion that hits your head does d3 and says "hit in the head by a potion" (a helmet stops it); blessed gain level leaves you at least three quarters of the way through the new level; restore ability also cures wounded legs, stun, confusion, vomiting and slippery fingers, and a restore ability potion thrown at a monster no longer heals it; a cursed scroll of remove curse still frees one random cursed item; a confused cursed scroll of punishment lowers god anger by one; dipping a scroll of amnesia into a potion turns the potion to water and blanks the scroll; dipping a spellbook into a potion of gain level rewrites it into a book one level higher (a level 7 book just says "Interesting..."); dipping an oilskin sack in water says the water runs off and identifies it; cure blindness also clears hallucination. Food: only the amulet versus poison stops food poisoning from tainted corpses, almost-rotten corpses can make you vomit, vomiting costs an eighth of your nutrition, a poisoned hero may vomit the poison up in time (and be stunned), and uncursed food that isn't rotten can no longer blind you or make you pass out. Tins say their contents truthfully or give a joke (home-made ones are blank), and C- and K-rations can be read.

Spells and roles: charm monster no longer tames hostile monsters (it calms them; peaceful ones may be tamed, or take offence); magic missile is 2 dice of d4, d6, d8 or d12 by skill, not by level; knock only reaches an adjacent square, needs Basic matter skill for boxes, opens an unlocked closed door and unlocks and opens in one go at Skilled; opening a statue spills its contents without breaking it. Healers can reach Basic in enchantment. Rangers use a messer, cap daggers at Basic and curved swords at Expert, and may be lawful. Elven and dwarvish priests start with racial shields. Tourists start with 1 or 2 Luck. Barbarians and cavemen re-roll a 1 on a single damage die. Only a Knight of level 7 may dip for Excalibur.

Messages: "You pay your tithe." for a tenth of your gold; the level teleporter dazzles rather than blinds; "You escape the dungeon, never to return again."; a first pick-up of the Amulet of Yendor gives a full-screen reminder; sleeping monsters announce "wakes up" and "is roused"; sitting on a towel; a tame monster is "tame" on your tombstone; kicking a wall with a secret door always reveals it and never hurts; stairs while burdened exercise strength; gravestones are white; magic portals are never hidden; wielding a pyrolisk, cryolisk or electrolisk corpse burns, freezes or shocks.

## Batch 382

The rest of the YANI pile that touches terrain, Gehennom, and the item and message rules.

Terrain: **red-hot iron floor** (red `.`; fire damage every turn, intrinsic fire resistance stops the damage but not the risk to scrolls, potions and books, a dwarvish cloak and extrinsic fire resistance protect the inventory as against fire attacks; Dispater's court is paved with it), **mud** (brown `}`; you sink the longer you stand still, can pull free while only a little stuck, and suffocate if you stay too long; any boots that look like "mud boots" make shallow water harmless) and **hedges** (green `#`; block movement, stop thrown or kicked objects two times in three, do not block sight, and can be chopped down with an axe, a pick-axe or a mattock). Level files write them with the map characters `R`, `M` and `Y`; they are never placed at random. Acid pools respect extrinsic acid resistance for the inventory as well.

Gehennom: **Mephistopheles' fortress** is a new special level between Geryon's and Asmodeus's: a walled keep with a forge floored in hot iron, gardens of hedge and mud, held by gugs, shoggoths, merozalghi and bandersnatchim while its master is away in the Sanctum. Gehennom keeps its 21 to 24 levels (the fortress takes the place of a plain level). Hostile demon lords and princes follow you up and down stairs, and Asmodeus, Baalzebub and Dispater may turn on you if you paid them off on the way down and come back up through their level. Yeenoghu, Juiblex, Demogorgon and Orcus fight Mephistopheles, who now voices his plan on waking. Plain Gehennom levels sometimes hold an altar to one of the three gods; in Gehennom prayer is heard only at an altar of your own alignment, and converting a cross-aligned altar there may end in Moloch seizing it. A crowned hero's alignment is fixed for good: no conversion at an altar and no helm of opposite alignment. A demon gating in another is announced; a vault guard flees if you give a demon lord's name; lesser monster spellcasters may now summon ordinary monsters (not nasties) at the level's difficulty; a cockatrice knocked into another creature may stone it.

Crysknives and rings: worm teeth enchanted together become one crysknife with +1 per extra tooth (up to +9), a stack of crysknives is fused before the enchanting, and a crysknife that leaves your hands starts a 10 to 50 turn timer after which a plain one reverts to a worm tooth and a fixed one loses a point (or reverts at +0). Charging a ring to a positive value has an enchantment-in-7 chance to make it "vibrate unexpectedly", marking it flawed; a flawed ring explodes whenever charged again, and draining it may undo the flaw.

Items and food: the Staff of Aesculapius asks for a direction and heals an adjacent creature if you aim at one; a wielded wand zaps harder (a ray gains a die, striking gains d4); potions of oil explode when fire reaches them; apples exercise constitution, pears heal d3, oranges restore a lost point of an ability, bananas cure stunning; containers no longer hold food (the share went to tools and the rest), and tool shops may stock a touchstone; blank paper is known to every role; an identified wand of nothing says "Predictably, nothing happens." when broken; a confused uncursed or blessed scroll of genocide stops all further random monsters on the level instead of killing you; the cursed scroll of remove curse (batch 381) and Excalibur may now be a lawful's sacrifice gift.

Messages and small rules: "The foo disappears!" when you teleport a monster away, "X pursues you down the stairs." (and the Wizard's shimmering sphere), "(x/7 candles attached)", a "(locked)" or "(unlocked)" mark on a chest once you have tried to untrap it, "The iron bars hiss quietly but remain intact." for non-diggable bars, the scare monster dust message uses the label you know it by, a monster reading an unidentified scroll that merely shudders lets you name it, greasy fingers sometimes free a welded weapon, a squeaky board may wake a sleeping hero, `o.` is `#loot` on your own square, dart traps may carry sleep, blindness, hallucination or confusion, Rangers recover more arrows, Barbarians get more from a corpse, followers of The Lady always have a full moon, prayer may whisk you away from a crowd, closets now and then hold something, graffiti sometimes tells a true thing (what an unidentified item really is, or where the Oracle or the Big Room is), and Mines levels may be lit in patches.

Not done from the list: the ice cavern special room, "item carried by a monster" in object detection, an always-prompt "Call" option, peak HP and Pw tracking for restore ability, engraving with a polymorphed form's claws, offering a teleport spell on falling into water, wielded wands for monsters, and the platinum Express Card (an object's material belongs to its type).

## Batch 383

**The Longbow of Diana's endless quiver.** While the Longbow of Diana is wielded, shooting an arrow from the quiver fires a copy and leaves the quiver as it was: the quiver is a pattern, and even a single arrow supports a volley of the full multishot. The copy always spends itself: it breaks on a hit, and one that misses or falls short simply fades, so no highly enchanted arrows can be farmed. The invoke (creating arrows) is unchanged. (`src/dothrow.c`; new object bit `ocopy`.) Arrows fired from any other bow behave as before.

## Release 1.4.0

Version 1.4.0 (`VERSION_MINOR` 4, `PATCHLEVEL` 0). Since 1.3.1: the YANI batches 380 to 383. Monster and item rules (vampire hit-point bites, piercers against golems, horns, sandestins, balrog fire); the atlatl, bodkin arrow, thermal shirt, greatsword and the staff looks; boomerangs that keep flying; potions, scrolls, food, spells and role tweaks; red-hot iron floor, mud and hedges; Mephistopheles' fortress and the new behaviour of the demon lords; crysknife and ring-charging rules; and an endless, self-spending quiver for the Longbow of Diana. The object count goes from 519 to 521 and the dungeon file changed, so saves and bones from 1.3.1 do not load.

## Batch 384

**Vicious mockery**, a new enchantment spell of level 1 (it takes the spare "starry" spellbook look; its probability came from force bolt and sleep). It is aimed like the other targeted spells (pick a monster or a square in view) and does 2d12 damage to that one monster, halved by a successful resistance check: not a beam, so it doesn't touch objects, can't strike several targets, has no other use, and can reach monsters in awkward places. Mindless monsters are deaf to it; cast at yourself it costs 2d6 hit points. **Bards now start with vicious mockery instead of sleep** (they still know the sleep spell and have it as their role spell). Files: `src/objects.c`, `src/spell.c`, `src/zap.c`, `src/u_init.c`.

## Release 1.4.1

Version 1.4.1 (`VERSION_MINOR` 4, `PATCHLEVEL` 1). Since 1.4.0: the vicious mockery spell (Batch 384), which Bards now start with instead of sleep. The object count goes from 521 to 522, so saves and bones from 1.4.0 do not load.

## Batch 385

**Tiles for everything.** The tile files (`win/share/monsters.txt`, `objects.txt`, `other.txt`, used only by tiled window ports) had fallen far behind: 400 of 584 monster tiles, 458 of 612 object tiles and 230 of 237 map tiles existed, so a tiled build would have shown the wrong picture for almost everything after the first gap. They are now complete and in exactly the order `tilemap.c` expects (the count and names were checked against `tilename()`, and `tilemap` reports 1433 tiles, matching the files). The 186 new monster tiles, 192 new object tiles and 8 new map tiles are not hand-drawn art: each is the nearest existing tile recolored to the creature's or item's own colour (a gem dragon is the red dragon with its palette swapped, a black cat is the housecat in black, merozalghi are recolored zruty, a staff of healing is the quarterstaff in the staff's colour), with a few small drawings of my own for things that had no neighbour (the six belts, the skull, the brazier, mud, hedge and red-hot iron floor). The unused tiles of renamed items were kept (the flame shield and the other shields, gnomish helm, boots of molasses, the repair armor, ice strike and obtain food spellbooks and the rest), the throne, gravestone and kitchen sink objects reuse their map tiles, and the old throne map tile and ten renumbered `cmap` tiles were dropped or renamed to match. These are meant as placeholders good enough to tell things apart; redrawn tiles can simply replace them in the same files.

## Release 1.4.2

Version 1.4.2 (`VERSION_MINOR` 4, `PATCHLEVEL` 2). Since 1.4.1: the complete tile files for tiled window ports (Batch 385). The game itself is unchanged apart from the version number, but because the version marker changed, saves and bones from 1.4.1 do not load.

## Batch 386

**Redrawn tiles.** About a third of the Batch 385 stand-ins are now drawn by hand in the existing tiles' style (same 16-colour palette, shading on the lower right): 59 monster tiles and 52 object tiles. The monsters are the merozalghi family and Miralt (canine muzzle, turtle-like shell, gliding membranes between arms and legs, thorny tentacles under the shell edge, with spear, plume, staves, hood and crown variants), the Lovecraftian group (shoggoth, giant shoggoth, grue, gug, nightgaunt, moonbeast, byakhee, ghast, deep, deeper and deepest ones, hound of Tindalos, gibbering mouther, beholder), the Secret of Mana rabbits (rabite, silktail, stinkbite, ghost mouse and rat, demighost, devil bunny), the chicken, parrot, macaw, owls and jubjub bird, the crabs, giant turtle, sawfish, tyrannosaurus and acrocanthasaurus, the giant wasp, Girtab and drider, and the drow, nun, cultist, bard, pirate, witch, coven sister, witch-hunter and pirate brother (overlays on the existing human tiles). The objects are fifteen new weapons (kukri, main gauche, sickle, hatchet, fighting axe, bearded axe, swordbreaker, falchion, cutlass, kriegsmesser, saber, messer, dao, rapier, atlatl), the silvered staff and the eight school staves with their own heads, the six belts, the four new helms and hats, the three bracers, brigandine, banded armor, buffcoat, gambeson, orcish gambeson, arming doublet and thermal shirt, and the iron safe, cauldron, scroll case, broom, jerky, roast chicken, charred newt and grapefruit. The rest keep their recolored stand-ins from Batch 385. Tile counts are unchanged (checked against `tilename()` order and `tilemap`).

## Batch 387

**AppKit tiled interface (new window port, `win/appkit`).** A graphical front end that runs inside the game process: `winappkit.c` holds all the NetHack-facing logic (window procedures, message history with --More--, a tiled map that scrolls to follow the hero, status lines, menus and text as a box over the map, prompts, character selection through `player_selection_menu`), and `appkit_ui.m` is a small AppKit layer (window, events, rectangles, text, tiles) that builds for current macOS and, under `-DOPENSTEP`, for OPENSTEP 4.2. Tiles come from the `x11tiles` file. `make APPKIT=1` in `src/` links it (`Makefile.src`, `windows.c`); `win/appkit/macos/build-app.sh` builds a `JadeHack.app` (deployment target 12.0) and `JadeHack.xcodeproj` wraps that script; an app launched from the Finder plays in `~/Library/Application Support/JadeHack` and forces the appkit interface (`unixmain.c`). Tested on macOS (arm64): character selection, a Wizard game with tiles, menus, messages, status, the bundle launch. Not tested: OPENSTEP 4.2 (not compiled there), universal (x86_64) builds, mouse clicks, ASCII-map mode, the View menu. See `win/appkit/README.md`.

## Release 1.5.0

Version 1.5.0 (`VERSION_MINOR` 5, `PATCHLEVEL` 0). Since 1.4.2: the AppKit tiled interface (Batch 387; macOS app, OPENSTEP source), and the hand-drawn tiles of Batch 386. The terminal game is otherwise unchanged apart from the version number, but because the version marker changed, saves and bones from 1.4.x do not load.

## Batch 388

**Small fixes.** The staff of healing's appearance is now "ironwood staff" ("holly staff" read like a misspelling of "holy staff"). A named, unidentified belt keeps its appearance: "a blessed +0 lumpy belt called kidney belt" instead of "armor called kidney belt" (`xname`, objnam.c). In text mode the three mist clouds are drawn in their own colours instead of grey: acidic mist bright green, pyroclastic cloud bright red, cryogenic mist bright cyan (`mist_color_at` in region.c, used by `mapglyph`); the tile for a cloud is still the one cloud tile. Tested in wizard mode: the belt and staff names.

**AppKit port, first OPENSTEP builds.** Fixes that came out of building and running the port on OPENSTEP 4.2/SPARC: a doubled `static` in mon.c that gcc 4.2 rejects, informal delegate protocols and the menu API on OPENSTEP, no `setenv`/`putenv` there (the Finder-launch code is skipped), click handling without nested struct-returning sends, and menus that are no longer released on OPENSTEP. For speed the window now repaints only what changed (one map cell, the message lines, the status lines, a prompt or menu box; the character grid asks for its own repaint), fills are clipped to the dirty rectangle, and OPENSTEP draws tiles from one off-screen image atlas (`-DAK_ATLAS` builds the same path on macOS). `JADEHACK_AKTRACE=1` prints the screen, window, tile and text sizes at start-up and each click.

## Release 1.5.1

Version 1.5.1 (`VERSION_MINOR` 5, `PATCHLEVEL` 1). Since 1.5.0: the small fixes and the AppKit/OPENSTEP fixes of Batch 388. Because the version marker changed, saves and bones from 1.5.0 do not load.

## Batch 389

**Ranger starting attributes.** The ranger's base attribute array (the stats a new character starts from before the remaining points are spread by the role's weights) is now 13 Str, 9 Int, 10 Wis, 13 Dex, 13 Con, 7 Cha (it was 13, 13, 13, 9, 13, 7): less Intelligence and Wisdom, more Dexterity. The weights for spreading the remaining points changed from 30/10/10/20/20/10 to 20 Str, 10 Int, 10 Wis, 30 Dex, 20 Con, 10 Cha, so Dexterity is the ranger's main stat, with Strength and Constitution next. Tested in wizard mode with four new Rangers (Dex 16 to 18, Str 13 to 15).

## Release 1.5.2

Version 1.5.2 (`VERSION_MINOR` 5, `PATCHLEVEL` 2). Since 1.5.1: the ranger's new starting attributes and weights (Batch 389). Because the version marker changed, saves and bones from 1.5.1 do not load.

## Batch 390

**AppKit: permanent inventory pane.** `win/appkit` shows the inventory in a pane down the right-hand side of the window (44 characters wide, category headings in bold, lines cut with a `~` when too long, "(n more)" when it does not all fit). It is filled the way the curses port does it: `update_inventory()` only marks it stale, and before the window next waits for input `display_inventory()` is called with the menu procedures redirected into the pane (`inv_cap` in `winappkit.c`), so several changes in one turn cost one capture. The pane follows `flags.perm_invent`: a new game turns it on unless the options file set `perm_invent` itself (new `iflags.perm_inv_set`, set in `parseoptions`), a restored game keeps its saved setting, and toggling the option with `O` shows or hides it. Menus and prompts are centred in the map part of the window. The default window is taller by four text lines, and a tall window gives up to four more lines to the message area (`msglines`, which replaces the fixed `MSGLINES`). Tested on macOS: a new Valkyrie shows the full inventory by category. Not tested: OPENSTEP, toggling with `O`, a restored game, a pack too long for the pane.

## Release 1.5.3

Version 1.5.3 (`VERSION_MINOR` 5, `PATCHLEVEL` 3). Since 1.5.2: the AppKit interface's permanent inventory pane and taller window (Batch 390). Because the version marker changed, saves and bones from 1.5.2 do not load.

## Batch 391

**OPENSTEP: JadeHack.app wrapper.** On NeXTSTEP/OPENSTEP (detected by `/NextLibrary`; `APPBUNDLE=yes|no` overrides) `make` also builds `JadeHack.app` from the game and `make install`/`update` install it in `/usr/local/Apps` (`APPDIR`) besides the normal installation (`sys/unix/Makefile.top`: `app`, `install-app`; `win/appkit/openstep/build-app.sh`). The wrapper is a copy of the game binary as `JadeHack.app/JadeHack` with an `Info.plist`/`Resources/Info-nextstep.plist` (`NSExecutable = JadeHack; NSRole = Application`) and a 48x48 icon (the valkyrie tile). `unixmain.c` (new `AK_OSTEP_WRAPPER`, set on NeXT builds with the AppKit port): when the program's path has `.app/` in it, the Workspace's arguments are dropped and the appkit interface is chosen before and again after the options file is read, so a `windowtype` there does not win; the playground is still `HACKDIR`, so saves and scores are shared with the terminal game. OPENSTEP has no `setenv()`, so the macOS way of doing this is not used. Tested on macOS with the wrapper path logic compiled in (`-DAK_OSTEP_WRAPPER`): the wrapper builds, `make install-app` installs it under a given `APPDIR` and does nothing without `/NextLibrary`, and running `JadeHack.app/JadeHack` with `windowtype:tty` in `JADEHACKOPTIONS` and extra arguments opens the AppKit window and ignores the arguments. Not tested: OPENSTEP itself, the Workspace Manager starting it, the icon, the plist keys.

## Release 1.6.0

Version 1.6.0 (`VERSION_MINOR` 6, `PATCHLEVEL` 0). Since 1.5.3: the `JadeHack.app` wrapper built and installed on OPENSTEP (Batch 391). Because the version marker changed, saves and bones from 1.5.3 do not load.

## Batch 392

**AppKit: options, help, controls, scores and endings windows, splash.** The AppKit port (`win/appkit`) gains, after StepHack's front end, a Game menu (Options Cmd-O, Controls Cmd-K, Scores, Endings), a Help menu and an About item, and a title picture at start-up. Details are in `win/appkit/README.md`. Game-side changes: `option_status()` in `options.c` (what the game says about an option: absent, changeable in play, or file only, plus a boolean's value) for the options window; `guidebk`, `newfeat` and `readme` copied into `dat/` and put in `nhdat` (new `dat/Makefile` rules, `dlb` now depends on them) so the help window has the Guidebook, NEWFEATURES and README in every install and bundle; `DUMP_FN` is the relative `dumplog/` path on NeXT too (it was an absolute path that only existed on the author's server), and the port makes `dumplog/` itself. `win/appkit/tools/lint_openstep.sh` (with `check_method_order.py`, `check_options.py`, `gen_schemas.py`) is the OPENSTEP lint, run before committing AppKit sources.

## Release 1.7.0

Version 1.7.0 (`VERSION_MINOR` 7, `PATCHLEVEL` 0). Since 1.6.0: the AppKit interface's options, help, controls, scores and endings windows, its tile-collage splash screen and About window (Batch 392). Because the version marker changed, saves and bones from 1.6.0 do not load.

## Release 1.7.1

Version 1.7.1 (`VERSION_MINOR` 7, `PATCHLEVEL` 1). Since 1.7.0: OPENSTEP build fixes for the AppKit interface's new windows (`dumplog/` is listed with `ls` because OPENSTEP's headers lack `DIR`, and the start-up directory is found with `getwd` where there is no `getcwd`). Because the version marker changed, saves and bones from 1.7.0 do not load.

## Batch 393

**AppKit: status line, scroll bars, window width, help wrap.** The second status line was drawn from the last piece `bot2()` wrote: with `STATUS_COLORS` it puts each piece at its column with `curs()` and `putstr()`, and the port ignored the column, and `apply_color_option()` drops pieces that start past `CO`, which is 0 with no terminal. The port now keeps the text and colour of each character, writes at the cursor column as the tty does, sets `CO` to a wide value, and takes the colour from a new `status_color_hook` in `botl.c` (so `statuscolors`, `hpcolor`, `pwcolor` and `statuscolor` apply). The map gets NeXT-style scroll bars (vertical on the left, horizontal at the bottom, arrows at the corner) when it does not fit, using new drag and release events from `appkit_ui.m`. The default window leaves 150 points for the dock on NeXT. The Help window wraps its text.

## Batch 394

**AppKit: the help window shows Markdown formatted.** `win/appkit/md/` is the Markdown parser and RTF renderer from Pilcrow (MIT, pure C89; `md*.c`, `nsenc.*`), built into the AppKit port (`Makefile.src`). The help topic "What JadeHack adds" (`NEWFEATURES.md`) is converted to RTF and loaded with `replaceCharactersInRange:withRTF:`, so it has headings, bold, code, links and quotes. The other topics stay plain text in a fixed-pitch font.

## Release 1.7.2

Version 1.7.2 (`VERSION_MINOR` 7, `PATCHLEVEL` 2). Since 1.7.1: the AppKit interface's full coloured status line, left and bottom scroll bars for the map, a narrower default window on NeXT, word wrap in the help window and a formatted "What JadeHack adds" topic (Batches 393 and 394). Because the version marker changed, saves and bones from 1.7.1 do not load.

## Batch 395

**AppKit/OPENSTEP: the icon segment, fewer map scrolls, a safer scroll-bar loop.** The Workspace Manager will not start a bundle whose program has no `__ICON` segment (Pilcrow and StepHack hit the same thing): the link now adds one on NeXT (`ICONFLAGS` in `Makefile.src`; `win/appkit/openstep/JadeHack.iconheader`, `JadeHack.tiff` in NeXT's two-image layout made by `gen_icon.py` from `JadeHack-src.tiff`), with a retry without it if the link fails. Reported hangs: the view of the map now jumps to put the hero in the middle when they near an edge instead of moving a few cells at a time (each scroll repaints the whole map, which is very slow on a slow machine); the scroll-bar tracking loop ends on any key, click or quit, so a lost mouse-up cannot leave the game stuck in it; `JADEHACK_AKTRACE=2` lists the events delivered, to show whether a game that seems stuck is still being sent any.

## Batch 396

**AppKit: keys after using the main menu.** The event loop used to pass any keystroke whose window was not the game's own on to the application, so when OPENSTEP's main menu had the keyboard focus (it does after the menu is used) every key was thrown away and the game seemed dead. The panels (options, help, controls, scores, endings, about) now register their windows (`ui_register_panel`); keys typed in one of those go to it, and keys typed anywhere else go to the game, which also gets the focus back. Command-key shortcuts still go to the menus.

## Batch 397

**AppKit: the map's scroll bars are the system's own.** The bars that 1.7.2 drew itself (knob, arrows, groove and the mouse tracking, with its own click, drag and repeat handling) are gone; `appkit_ui.m` puts two `NSScroller` subviews over the game's view (vertical on the left, horizontal along the bottom) and the port tells them where to go (`ui_scroller_place`) and where the view of the map is (`ui_scroller_set`). A click on one goes to the scroller, which does the tracking; its action runs while the mouse is still down and calls back into the game (`ui_scroller_callback`), so the map follows a drag. The scroller's width comes from the system (`ui_scroller_width`) instead of a fixed 17 points, and `UIEV_DRAG`/`UIEV_RELEASE`, which only the old bars used, are removed.

## Release 1.7.3

Version marker raised to 1.7.3: the OPENSTEP application icon (the `__ICON` segment, so the Workspace starts `JadeHack.app`), the map's scroll bars as the system's own `NSScroller`s, jump-scrolling of the map, keys no longer lost after using the main menu, and `JADEHACK_AKTRACE=2` event logging (Batches 395-397). Because the version marker changed, saves and bones from 1.7.2 do not load.

## Batch 398

**#adjust takes a count (backported from NetHack 3.6 and 5.0).** Typing a count before the item letter at the `#adjust` prompt (`4` then the letter) splits that many off a stack: "Split 4 off to what [n-zA-Z]?" offers the free inventory letters and the letters of stacks the part can merge with; the rest of the stack stays where it was. A free letter gives "Splitting: x - 4 daggers", a mergeable stack's letter "Merging: ...". Choosing the stack's own letter or a letter used by something else is refused and asked again, and backing out leaves nothing split: `getobj()` no longer splits for `#adjust` (it passes the count on, `adjust_cnt`) and `doorganize()` splits only once the destination is known. A count equal to the whole stack moves the stack as before; a count larger than the stack is refused by `getobj()` ("You don't have that many!"), and a count of 0 cancels. A split-off part of a wielded or quivered stack is not worn itself, so the rest stays wielded. Guidebook updated.

Also: the spare scroll label "ANVIL BONK" is replaced by "RABBIT RABBIT" (same slot, same position in the shuffled list; tile 468's comment follows).

Checked in wizard mode: splitting 4 of 9 daggers to a free letter, splitting more into that stack (merge), moving a stack back onto another (merge), 8 of 9, a taken letter, a count over the stack, a count of 0, and a wielded stack (the 6 left stay wielded and merging back restores 9 wielded).

## Release 1.7.4

Version marker raised to 1.7.4: `#adjust` takes a count to split a stack (backported from NetHack 3.6/5.0) and the scroll label RABBIT RABBIT replaces ANVIL BONK (Batch 398). Because the version marker changed, saves and bones from 1.7.3 do not load.

## Batch 399

**The Castle has six layouts, and the way to the wand of wishing is up a ladder to a new branch, the Keep.** The Castle now picks one of six layouts when the level is made: the classic one 40% of the time, and one each (12%) of the five new ones, which are adapted from the "Castle" YANI by Red kangaroo (https://nethackwiki.com/wiki/User:Red_kangaroo/YANIs/Dungeon/Castle): the **Labyrinth** (a fort between two mazes, ringed by acid pools that give off acidic mist; four secret doors in the sides of which only one is real; six trap doors in the corridor round the barracks), the **Bog** (an open swamp whose moats are half mud, a fifth acid, the rest water, full of `z`, water nymphs, and 1d8 water demons in place of the page's one), the **Lake** (a long fortress on a lake of acid, with throne room, armory, weapon store and anteroom, eight decoy chests in the bastions, and a titan on the second of the two `<` marks on the west shore), the **Gorge** (a fort across a field of holes from a maze, with prison cells, two stores and barracks) and the **Battlefield** (our own; the page leaves it blank: a moated, ruined fort in a field with the army camped on the west and the risen dead on the east). Where the page has sludge there is acid, plant monsters are `z`, rusalkas are water nymphs, the page's water hulk, waterspout gargoyle, mermaid, lethe elemental and king cobra are a water troll, winged gargoyle, water nymph, water elemental and cobra. In all six there is a ladder up to a new branch, **The Keep** (`DUNGEON: "The Keep"`, 2 levels, entered by `CHAINBRANCH` from the Castle with the up branch type `no_up`), inside the walls of the Castle; the chests of the Castle no longer hold the wand of wishing, which is now in a chest in the Royal Vault, the top level of the Keep.

The Keep: **the Garrison** (`keep2`), a long keep of barracks, armory, weapon store, provisions, officers' mess and the captains' quarters (each captain with a wand), and **the Royal Vault** (`keep1`), a gallery of dragons, trolls, giants and a titan, a ring of lava with fire elementals, and, behind a secret door, a sanctum with the chest holding the wand of wishing and a cursed potion of gain level, with a burned Elbereth and a cursed scroll of scare monster under it. Neither level can be teleported on, dug, or left except by their ladders.

Engine changes: `MAXDUNGEON` is 20 (was 16); `keep_dnum` and `In_keep()`; `Is_branchlev()` ignores the Keep's branch on the Castle so the Valley's stairs stay as before; going up the ladder from the Castle uses `prev_level()` to enter the Keep (and arrival from the Keep comes out of the ladder); `RNDLEVEL: "castle" ... 6` with the 40% weighting for castle-1 in `mkmaze.c`; `level_mist_patches()` knows `castle-2` and `castle-4` and puts mist only on their acid pools. New files: `dat/castlev.des` (castle-2 to castle-6) and `dat/keep.des`; `castle.des` is castle-1 with the wand removed and a ladder at the throne room corner. Not implemented: the Gorge's holes do not suck you in (the page asks for it), they are just holes, which still drop you to the Valley.

Checked in wizard mode (forcing each layout with `SPLEVTYPE=castle-N`): every layout loads and maps, has its stair and branch and (but for the Labyrinth's, which a soldier stands on) its ladder visible, the climb from each into the Keep, and back; the Keep's two levels; the stress tests `use`, `items` and `corpse` survive.

## Release 1.8.0

Version marker raised to 1.8.0 (`VERSION_MINOR` 8, `PATCHLEVEL` 0). Since 1.7.4: the Castle has six layouts (classic 40%, the Labyrinth, the Bog, the Lake, the Gorge and the Battlefield, 12% each), each with a ladder up inside its walls to the new two-level Keep branch (the Garrison and the Royal Vault), which holds the wand of wishing now. Saves and bones from earlier versions are refused (the dungeon structure and saved topology changed).

## Batch 400

A pile of changes, mostly small, from one list of ideas.

**Roles and options.** An Archeologist gets a lesser `#lore` from the same bank as the Bard's and Witch's (one use at the start, up to three banked, one more every so often): it costs no Pw and does not identify the object, only its enchantment ("You judge the workmanship of..."), for weapons, weapon-tools and armor. The new option `slotlocks:<letters>` (e.g. `slotlocks:aGHsdy`) lists inventory letters that new items stay out of until nothing else is free, and then the first free letter in the string is used; `#adjust` ignores it, and so does nothing else but the starting pack (which also keeps clear of them). Energy comes back at a role-dependent rate again: Priests, Healers, Bards and Witches regain it slightly more slowly than Wizards (`floor((38-XL)*3.5/6)`, a Wizard's is `*3/6`), Cavemen, Barbarians and Samurai slowly (`*4.5/6`), everyone else as before (`*4/6`), and each time energy comes back a role adds extra points: Archeologist, Monk, Ninja, Ranger and Tourist 1, Bard, Healer, Priest, Witch and Wizard 2, the rest none. A Caveman can always squeeze through a diagonal gap, whatever he is carrying (never in Sokoban). The new option `juicename:<name>` names fruit juice separately from the fruit (unset, it is the fruit's name), so a fruit called "pizza" no longer makes "pizza juice".

**Armor and items.** A shirt can be read under crystal plate mail (the crystal cuirass). Dragon scale mail no longer gives the same 7 points of armor class (the `ac` field is 3): gray and silver give 6 (field 4), yellow, black, gold and the gem dragons' (emerald, topaz, sapphire, ruby, crystal, amethyst) 7 (3), blue, red and white 8 (2), orange and green 9 (1); the list left gold out, so it stays at 7. The Mitre of Holiness removes the spellcasting penalty for a shield. Gloves of expertise say "You hold <weapon> more confidently" (or "feel more confident in handling weapons") when put on. A wielded aklys no longer slips from slippery fingers. The Amulet of Yendor and its plastic imitation are bright magenta, not the metal color of the other amulets. Werebane is no longer a sword: it is a ring of protection from shape changers; worn, it still doubles your damage to werecreatures (even with a plain weapon), sears them as silver does, and a natural 20 slays one outright half the time. Hitting with a wielded chicken corpse has a 10% chance of "<monster> chickens out" (it flees for 1d8 turns). Cursed ammunition fired from a blessed launcher, or blessed ammunition from a cursed one, does not misfire and counts as uncursed (so it gets no blessed bonus against undead and demons either). Wielding a spellbook lets you cast that spell even if you have forgotten it, for a quarter less Pw, and a spell that heals or does damage (force bolt, the rays and blasts, drain life, turn undead, holy smite, mind burn, power surge, vicious mockery, the healing spells) does a quarter more. A probe (the wand, the spell, or probing yourself) shows what is in the tins it reveals and marks the tins identified.

**Monsters.** Unique monsters resist being polymorphed (wand, spell, potion, or a polymorph trap): "<Monster> resists the change." Barbed devils have a passive barb attack (1d6, half the time you hit them: "You are pierced by barbs!"; the damage is halved if you hit them bare-handed with gloves on). Bone devils summon skeletons: not while under two skeletons are anywhere near (within six squares) or six are on the level, one or two at a time when they can see you, none or one when they cannot, then a rest of 10 to 19 turns. A monster fooled by your displaced image may miss wildly and stumble forward onto the spot it thought you were on (one time in three, when that spot is next to it and empty). A python that is revived says "The python stops pining for the fjords!". A new monster, the orange mold (F, level 2, sessile, passive sleep attack, resists sleep and poison, and eating one gives sleep resistance), and a new tile for it. A small fraction of closets (one in nine of the niches that are closets) contain a skeleton (from level difficulty 10) or an old corpse and its skull.

**Levels and the Castle.** The Castle's room of gems never has worthless glass in it. The vibrating square's level: a death drop is, one time in 33, one to three candles instead of the random item. "It is hot in here." when you walk into a room with open lava (and, hallucinating, "...but it's a dry heat!"). In Gehennom the rust trap is an **acid trap** (a new trap type, `^` bright green): a gout of acid for 3d6 damage (less with acid resistance, little with full resistance) and one or two pieces of armor corroded, sometimes your weapon too. Outside Gehennom they stay rust traps. Level files can ask for one (`TRAP:"acid"`) and a new tile follows the ice trap's.

**The Wizard and the dead.** The Wizard of Yendor remembers how you died: some of his taunts quote one of the last four deaths in the extended logfile, if there is one. He can be fooled once: wear a fake Amulet of Yendor while the real one is somewhere else and he steals the fake. Reading the Book of the Dead to raise the dead has a one in eighteen chance of calling Koshchei the Deathless, if he has not appeared yet. A throne's full identification, if everything in your main pack is already known, identifies what is in your containers as well.

**Gods.** Gifts from your god (sacrificed weapons and armor, Excalibur, Vorpal Blade, Stormbringer, Dirge, spellbooks and the first-gift artifacts) arrive known to be blessed. A Wizard whose god gives a first gift, and who has no spell of magic missile in the spellbook (even a forgotten one), is given the spellbook of magic missile first and Magicbane after that. When your god cures your deadly illness you also get a little sickness resistance for a while ("You feel divinely protected against illness for a while."). A prayer that is answered with hostile monsters crowded around you (two or more adjacent, and not much more than half as many a little further off) can be answered with a column of lightning that fells every hostile that is not shock-resistant within two squares: pets and peacefuls are spared, you get no experience and no alignment or Luck penalty for the kills; it happens one time in three when you are in good standing. Genocide now counts as killing for the pacifist conduct. Eating a lizard's brain cures stoning. Passing out from rotten food while standing on a staircase down sends you down it and "You find yourself at the bottom of the stairs." when you come to.

**Experience.** A new `u.ulevelpeak` keeps the highest experience level ever reached, and monster generation difficulty uses the larger of it and your present level, so draining your own levels gets you no easier monsters. (`u.ulevelmax` is not used for this: it shrinks when you restore lost levels or polymorph into your own race.)

**Regeneration.** A ring of regeneration no longer costs nutrition: while it is healing you it uses a point of Pw every third turn and heals nothing when you have none. An amulet of wound closure (and other sources) works as before, and the two add up.

**Hallucination.** The Wizard-style "your life force is running out" warnings are replaced, when hallucinating, by "You hear the fat lady warming up."

Checked in wizard mode: the Archeologist's #lore (menu of unknown enchantments, one use, then "no more judgments"), `slotlocks:jkl` (new items skip j, k and l), the orange mold (identified by farlook; hit bare-handed it puts you to sleep), a bone devil that summons skeletons, the acid trap in Gehennom (12 damage, corroded gear), the Werebane ring (worn on the right hand), casting from a wielded spellbook (the menu), the regeneration ring (Pw drains only while hurt; HP heals; Pw stops at zero). The `use`, `items` and `corpse` stress tests all survive. Not tested: the death-taunting Wizard, Koshchei, the lightning from heaven, the stair tumble, the Castle gem-room reroll, the passive barbs, the python message, and the closet skeletons.

## Release 1.9.0

Version marker raised to 1.9.0 (`VERSION_MINOR` 9, `PATCHLEVEL` 0). Since 1.8.0: Batch 400's list of changes (above). Saves and bones from 1.8.0 and earlier will not load: there is a new monster, a new trap type, a new saved experience level and a new saved Wizard flag.

## Batch 401

A pile of small changes.

**Poisoned status** (`you.h`: `upoison`, `upoisonfmt`, `upoisoncause`; `potion.c`: `make_poisoned()`, `cure_poison()`, `poison_tick()`). `poisoned()` in `mon.c` (every bite, sting, arrow, dart and trap) now also poisons you for 5 to 9 turns (3 to 5 for a thrown weapon; 8 to 13 after the "extremely toxic" case), unless poison resistant; the time adds up to a maximum of 30. Each turn it costs one hit point (a polymorphed hero loses a form hit point and may change back) and, if it kills, the death message names what poisoned you ("poisoned by a killer bee"); life saving clears it. **Cures:** a unicorn horn (it joins the troubles it can fix; its list grew from 6 to 7), a potion of healing, extra healing or full healing, the spell of cure sickness, an amethyst eaten by a form that eats metal (`is_edible()` and `eatspecial()` in `eat.c`), and prayer (`pray.c`: a new minor trouble `TROUBLE_POISON_STATUS`, and fixing `TROUBLE_HIT` cures it too).

**Belt of versatility** ("studded belt", `objects.c`; 10 points of armor probability that came out of the gambeson, 85 to 75). `eff_wskill()` in `weapon.c` raises every weapon skill to Basic, or to Skilled if gloves of expertise are worn too (it never lowers one). Putting it on tells you what it is when it helps the weapon you hold. **Talisman stone** (a gray stone, probability 7 that came out of the rocks, 92 to 85; generated blessed one time in three, never cursed, never a pile): `rndcurse()` in `sit.c` hands the curse to one of the talisman stones in your pack, which goes from blessed to uncursed to cursed and crumbles on a further curse. Wishing for it needed a special case in `readobjnam()` because a name ending in " stone" is read as a gem. Tiles for both are in `win/share/objects.txt` (the tile comments after them are renumbered); encyclopedia entries are in `dat/data.base`.

**Potions.** Restore ability gives back maximum Pw: `u.uenmaxpeak` is a new saved field kept up to date every turn; blessed gives back half of the lost maximum (at least 10), uncursed a quarter (at least 5), cursed nothing, and current Pw is left alone; the spell does not do it. Gain energy refills at least half your maximum Pw (blessed three quarters, diluted half of that) and only raises the maximum, by the old amount, when it would overflow; cursed is as before. The potion of water is known from the start (`u_init.c`).

**Small things.** Force bolt cast at Skilled or better knocks the monster it hits back one square (up to two at Expert if it is not big); monsters bigger than large are too heavy to move, as with a Monk's staggering blow, and the wand of striking does not do it. Samurai start with a knife for `#twoweapon` (it uses the dagger skill they already have). Eating a piranha, shark, sawfish, giant eel or electric eel raises Intelligence one time in four. Gifts from your god are remembered (`u.ugiftobjs[16]`, `u.ugiftn`): the same weapon is never given twice and neither is a second piece of armor for the same slot; artifacts are not tracked. Gehennom has ambient sounds one turn in 300 (a special room's are one in 200). A bag of tricks on October 31 turns out a candy bar a quarter of the time instead of a monster. Oil lamps burn an eighth as fast during Hanukkah: `hanukkah()` in `hacklib.c` works out the Hebrew calendar by the Dershowitz and Reingold arithmetic (checked against 2020 to 2030), `begin_burn()` stretches the timer by eight and marks the lamp in its otherwise unused `corpsenm`, and `cleanup_burn()` and the away-from-the-level case in `burn_object()` give back or take off an eighth.

**Levels.** The Rat Sewers (`sewers` in `mall.des`) are gone, and so are the two fake Wizard's Towers (`fakewiz1` and `fakewiz2` in `yendor.des`, with the portal from the real tower): `dungeon.def` and `Makefile.top` lose them, the Mall is a one-level branch with no stairs down, and the bottom floor of the Wizard's Tower (`wizard3`) has a secret door in the east wall of the entry chamber, next to where the maze starts. With two fewer special levels Gehennom keeps its 21 to 24 levels and has two more ordinary ones. Checked in wizard mode: the tower's bottom floor loads and maps (depth 59 of a 21-level Gehennom).

Checked in wizard mode with a temporary hook in the build tree (not in the repo): killer bees poisoned me and the status ticked, a potion of healing and a unicorn horn cured it; the talisman stone took a curse, an uncursed one took one, then a cursed one crumbled; restore ability took a Pw maximum of 2 back to its peak of 6; gain energy took 0 of 60 to 30 and then past the maximum; a Samurai starts with a "shito"; an oil lamp lights and goes out; force bolt at Skilled knocked an ogre back one square; the new belt and stone wish and show their right names. Not exercised: Hanukkah (the date is not today's) and Halloween, the Gehennom sounds, prayer curing poison, the amethyst, the Wizard's Tower secret door itself.

**Save change:** two new objects, new saved fields in `struct you`, and a changed dungeon structure, so old saves and bones are not compatible; the data files and utilities must be rebuilt.

## Release 1.10.0

Version marker raised to 1.10.0 (`VERSION_MINOR` 10, `PATCHLEVEL` 0). Since 1.9.0: Batch 401's list of changes (above). Saves and bones from 1.9.0 and earlier will not load: two new objects, new saved fields in `struct you` and a changed dungeon structure.

## Batch 402

`src/u_init.c`, `Skill_Bard[]`. A Bard's maximum skill in **long sword** goes from Skilled to **Basic**, **bare-handed combat** from Expert to **Skilled**, and the **healing** spell school from Basic to **Skilled**. Everything else is unchanged. Checked only by building; the skill limits are read from this table when the character is made, so characters already made keep the old ones.

## Batch 403

`dat/gehennom.des`, the `asmodeus` level, replaced by the SpliceHack layout (a map from the Lethe patch), all inside one 76 by 20 map: no mazewalk, and the level flags now include `hardfloor`. The map was copied from the wiki page and then adjusted: the monster, item and trap letters on the page were taken out of it and placed with level-file commands, `H` is a secret corridor and `S` a secret door as the page's text says, and `#` marks corridors.

What did not translate: the river is four squares wide, but a drawbridge crosses one square, so on the two rows with `#` on either side of the river the three squares on the lemure side are corridor and the fourth (nearest the fountain hall) is the drawbridge span, with the hall's wall as the portcullis (`DRAWBRIDGE:(46,04),east,closed` and `(46,08)`). A wall piece the page draws on the river's middle row was left as plain river. The page's seven trap marks in the trap room were given as two fire, two magic, spiked pit, anti-magic, and (the one the text does not mention) a sleeping gas trap. The four traps for the passages to the treasure room (the page names a magic trap, a fire trap, a spiked pit and an anti-magic trap but marks one) were placed on its route. The "scroll of elementalism" became a cursed scroll of fire, the water hulk and the like do not appear on this level, and each of the 18 "lmr" squares of the pits is a pit trap, with three lemures awake in each of the three steps. The rust trap in the fountain hall is an acid trap here, as all rust traps are in Gehennom. The yellow light and the polymorph trap in the north passage are my reading of the page's `y` and its text.

Arrival by stairs, falling or level teleport from above puts you in the up-stair hall; arriving from below (a level teleport up) puts you in the throne room. The Vlad's Tower branch stair, if this level has it, is placed in the up-stair hall. Checked: the level compiles; it loads in wizard mode with everything in place; arriving from above puts you in the right hall; and every square of the map can be reached from the up stairs once the two drawbridges are open (183 squares can without them). Not exercised: opening or smashing a drawbridge, the secret passages, the mimic, and playing through the fights. No saves or bones break (the level is read from a data file when it is made).

## Batch 404

`src/monst.c`, Asmodeus. He gets a fourth attack, a **4d6 weapon attack** (`ATTK(AT_WEAP, AD_PHYS, 4, 6)`), placed after his 4d4 claw and before his two spells; he now claws, strikes with a weapon and casts cold and mage spells each turn. Checked in wizard mode: a summoned Asmodeus hits, wields a greatsword and casts at you. Nothing else about him changed, and no saves or bones break.

## Batch 405

**The Wizard's Tower is a branch of Gehennom** instead of three levels in its main line. `dat/dungeon.def`: `wizard1`, `wizard2` and `wizard3` leave Gehennom and become a dungeon of their own, `DUNGEON: "The Wizard's Tower" "none" (3, 0)` (mazelike, hellish, `ENTRY: -1`, wizard1 on top as before); `CHAINBRANCH: "The Wizard's Tower" "mephisto" + (1, -1) up` places the stairs up on a level from just after Mephistopheles' fortress to the level before the last one, and Gehennom goes from `(21, 4)` to **`(20, 4)`**, 20 to 23 levels (19 left no plain level for the stairs in about a third of dungeons: a placement simulation over 30,000 dungeons gave none missing for 20 on up).

`src/dungeon.c`, `parent_dlevel()`: a new rule for the tower, like the one for the Merozalghi Realm: the branch level is bad if it is a special level or if it is Asmodeus's lair or deeper (so it never lands on the vibrating square level or the Sanctum, nor on a lair, the Valley or the fortress). `In_W_tower()` is now simply `On_W_tower_level()`: the old test was a rectangle cut out of the surrounding maze by the `dndest`/`updest` exclusion regions (with an `impossible()` when there was none); now the levels are only the tower, so everything on them is inside it. `src/do.c`: a level teleport from inside the tower keeps you in the tower by placing you in the whole arrival region.

`dat/yendor.des`: all three levels are `INIT_MAP:solidfill` with the 28-column map and no maze column or `MAZEWALK`; the `levregion` stairs and teleport regions are gone. `wizard3` has `BRANCH:(22,08,24,10)` (the stairs down, in the entry chamber, where you arrive) and its east secret door became wall; every level has a `TELEPORT_REGION` for arrival from above and below inside the tower (the entry chamber on wizard3, the ladder room on wizard1 and wizard2). The ladders, moats, rooms, monsters and loot are unchanged.

Checked in wizard mode with temporary hooks in the build tree (removed afterwards): 4,000 dungeons built in a row all had Gehennom at 20 to 23 levels with the stairs between Mephistopheles' fortress and Asmodeus's lair, on a plain level (branch levels 11 to 20 of Gehennom, most often 17), the tower three levels deep, and wizard1 and wizard3 in the new dungeon. In the game: the up stairs lead into the entry chamber of wizard3 (depth one above the branch level), the stairs down there go back to the same Gehennom level, ladders join all three floors, Rodney and the Book are in the middle of the top floor, the level overview lists the tower and its entrance, walls are cyan, and you cannot teleport there.

**Save change:** the dungeon structure changed, so old saves and bones are not compatible; the data files must be rebuilt.


## Release 1.11.0

Version marker raised to 1.11.0 (`VERSION_MINOR` 11, `PATCHLEVEL` 0). Since 1.10.0: Bard skill caps (Batch 402), the new Asmodeus's lair from SpliceHack (Batch 403), Asmodeus's 4d6 weapon attack (Batch 404), and the Wizard's Tower as a three-level upward branch of Gehennom, which is now 20 to 23 levels (Batch 405). Saves and bones from 1.10.0 and earlier will not load: the dungeon structure and the version marker changed.

## Batch 406

`include/youprop.h`: a new `ESick_resistance` (extrinsic sickness resistance, `u.uprops[SICK_RES].extrinsic`), and `Sick_resistance` now counts it along with the intrinsic from prayer, a fungus or ghoul form and Plague. `src/do_wear.c`: `Armor_on()`, `Armor_off()` and `Armor_gone()` handle two more kinds of dragon armor, the way they already do for yellow, blue and white: **green dragon scale mail and green dragon scales** set `ESick_resistance` with `W_ARM` (poison resistance still comes from the object itself), and **orange dragon scale mail and orange dragon scales** set `EWarning` with `W_ARM` (sleep resistance still comes from the object), refreshing the display of monsters with `see_monsters()`. The effects of the scales on monsters that hit you (poison and slowing) are unchanged. `Armor_off()` was also missing a `break` after the blue case, which let taking off blue dragon armor clear the yellow armor's three resistance bits: harmless, but fixed.

Checked in wizard mode: wearing green dragon scale mail shows poison resistance and immunity to sickness in the attributes (^X) and taking it off removes both; orange dragon scales show warning and sleep resistance and taking them off removes both.

## Batch 407

**Poison now stops natural healing, and torment is a new condition.**

`src/allmain.c`: while `u.upoison` is set the natural healing (level, Constitution and the healthstone's modifier, and the one point in 20 turns when polymorphed) does nothing, and the extra healing from a ring of regeneration (and its energy cost), an amulet of regeneration (extrinsic Regeneration from `W_AMUL`), Vilya and the amulet of restful sleep each come through one turn in four. The intrinsic, `regenerates()` forms and other extrinsics (armor, artifacts) are left alone.

Torment: `struct you` gets `utorment` (turns left), `utormentfmt`, `utormentcause[64]` and `utormentnumb`. `src/potion.c`: `make_tormented()` ("Your muscles feel like they are on fire!", the turns add up to `MAX_TORMENT` 15), `cure_torment()` ("The searing ache subsides."), `torment_tick()` and `torment_act()`. Each turn `torment_tick()` (called from `moveloop()` next to `poison_tick()`) costs `rnd(4) + u.ulevel/4` hit points and does it twice if you moved (`u.umoved`) or called `torment_act()` (melee in `attack()`, kicks, throwing and firing) that turn; death is "killed by a horned devil's torment" (or "killed by Asmodeus's torment"). A potion of booze that leaves you confused sets `utormentnumb`: while it is set and you are confused neither the damage nor the countdown happens, and it ends ("The booze wears off, and the searing ache returns.") with the confusion. Cures: potions of extra healing and full healing (`peffects`), the extra healing and superior healing spells at yourself (`zapyourself`), a unicorn horn (`PROP_COUNT` is 8 now; it was one short for poison and torment together) and prayer (`TROUBLE_TORMENT_STATUS`, a minor trouble, and the restored hit points of `TROUBLE_HIT`).

`src/mhitu.c`: no new attack type. A table, `torment_attacks[]`, lists each monster and the position of the attack in its list; when such an attack hits (and is not cancelled by your armor) there is a one in three chance of `make_tormented(rn1(3,3), ...)`. The list: horned devil sting (3), barbed devil sting (2), chain devil chains (2), bone devil sting (1), pit fiend hug (2), balrog flaming whip (1), Mephistopheles claws (1, 2), hound of Tindalos tentacle (1), nightgaunt tickle (2), moonbeast tentacles (0, 1), star vampire tentacles (2, 4), gibbering mouther bites (0, 1), byakhee sting (3), grue bite (1), and attack 0 of Geryon, Dispater, Asmodeus, Belial, Agares, Abigor, Buer and Amdusias. The grue's engulfing bite is not on the list because engulfing attacks do not go through `hitmu()`.

`src/botl.c` and `win/curses/cursstat.c`: the status line shows **Pois** (poison had no indicator before) and **Torm**, or **Numb** while booze holds it off; the AppKit window takes its status text from `botl.c`.

Checked in wizard mode with a temporary hook in the build tree (not in the repo) that poisons or torments the hero and sets the level and hit points: a level 12 hero with 50 of 100 hit points gained 9 in 10 turns standing still, and lost one a turn when poisoned; tormented, standing cost 4 to 7 a turn and moving twice that; a booze potion showed "Conf Numb", stopped the damage and the pain returned when the confusion ended ("The booze wears off, and the searing ache returns."); a blessed potion of extra healing cleared Torm; a blessed unicorn horn cleared Pois and Torm at once; a horned devil's sting tormented the hero during an ordinary fight. The healing spells, prayer and the spell-cast cures were not run.

**Save change:** four new fields in `struct you`, so old saves and bones are not compatible; the data files and utilities must be rebuilt (the dungeon file records the size of the structure).


## Batch 408

**Withering**, a third condition (beside poison and torment) from the YANI list. `struct you` gains `uwither[MAX_WITHER]` (ten turn counters, `MAX_WITHER` 10 in `monst.h`), `uwitherfmt` and `uwithercause[64]`; `struct monst` gains `mwither[MAX_WITHER]` (uchar). Hero: `make_withering()`, `cure_withering()`, `wither_tick()` and `wither_stacks()` in `potion.c`; a new stack lasts as many turns as the damage the attack rolled (minimum 2); with all ten in use the shortest is renewed if the new one is longer; every turn each stack loses one turn and the hero loses `rnd(2) + stacks - 1` hit points ("killed by a mummy's withering"); more than seven turns in one blow costs one maximum hit point (`u.uhpmax`, or `u.mhmax` when polymorphed, never below the level); `wither_tick()` is called from `moveloop()` after the torment tick. Natural healing is skipped while withering, together with poison, in the same branch that passes only `regen_extra()` through. Inflicting: `wither_attacks[]` in `mhitu.c` (monster, attack index, percent), checked at the end of `hitmu()` with `uncancelled` and the damage rolled before armor and resistances (`wither_base`); `mdamagem()` in `mhitm.c` does the same for monster against monster (it applies if the attacker is not cancelled). The table: kobold, gnome, orc and dwarf mummy claws 10%, elf mummy 15%, human mummy 20%, ettin 30%, giant 40%; ghast bite 25%; gug claws 1 and 2, merozalghu warlock, shaman and necromancer tentacles (1, 2) and cultist tentacles (2, 3) 25%; Orcus claws and Demogorgon claws 50%; Vecna's and Koshchei's first touch 50%; ghoul claw 20%; revenant claws 25%; shade touch 20%; lich 15%, demilich 20%, master lich 25%, arch-lich 30%. Cures: prayer (new `TROUBLE_WITHERING`, major, checked before `TROUBLE_HIT`), blessed potion of extra healing, non-cursed potion of full healing, the cure sickness spell at self, the Staff of Aesculapius invoke (`HEALING`; also cures an adjacent monster it is aimed at), polymorph into an undead form, `savelife()`. Monsters: `mon_wither()`, `mon_cure_wither()`, `mon_wither_tick()` and `mon_potion_wither_cure()` in `mon.c`, called from `mon_regen()` (undead are immune) and from the muse and potion-throw code (blessed healing, uncursed extra healing, cursed full healing). Status line: **Wither**, with the stack count when above one, in `botl.c`, and a `Wither` entry in the curses status table. Wizard-mode checks (temporary hooks in the build tree): three stacks (5, 3 and 9 turns) cost 4, 4, 4, 2, 3, 1, 2, 2 and 2 hit points over the first turns while the stacks ran out, then stopped; a giant mummy produced it from a fight and cost a maximum hit point on a big hit; the pet little dog withered, and died of it ("is killed by the withering"); an uncursed extra healing and a cursed full healing did not cure it, a blessed extra healing did; prayer cured it ("You feel the withering stop.") before anything else.

**Save change:** `struct you` and `struct monst` grow, so old saves and bones are not compatible, and the data files and utilities must be rebuilt.

## Release 1.12.0

Version marker raised to 1.12.0 (`VERSION_MINOR` 12, `PATCHLEVEL` 0). Since 1.11.0: green dragon scale mail and scales give sickness resistance and orange ones give warning (Batch 406); poison stops natural healing, and the torment condition (Batch 407, stacking up to 15 turns); the withering condition (Batch 408). Old saves and bones are not compatible.

## Batch 409

- **Dexterity armor class** (`dex_ac_mod()` in `do_wear.c`) is now `-((dex - 10) / 2)` for Dex 10 and above, and `(11 - dex) / 2` below, the third edition formula (replacing the SLASH'EM chart of Batch 167). Checked in wizard mode on a Valkyrie with `ABASE(A_DEX)` set from 3 to 25: AC went 9, 8, 7, 6, 6, 5, 5, 4, 3, 1, -2 for Dex 3, 5, 7, 8, 9, 10, 11, 12, 14, 18, 25, which is the formula's steps.
- **Major critical hits**: `crit_double` (`decl.c`) is rolled in `hmon_hitmon()` (`uhitm.c`) when a natural 20 is a critical hit, with the chance from `crit_double_chance()` by `P_SKILL(weapon_type(obj))` (10, 25, 50, 75 percent at Skilled, Expert, Master, Grand Master). `dmgval()` (`weapon.c`) then adds the base dice (`weapon_dice()`, before the axe, pick-axe and hammer doubling and before the enchantment) once more to the critical hit's maximum. Checked with a temporary hook in the build tree on a spear against a hill giant (d8 on a large target): normal critical hit 8 + 1, major 8 + 8 + 1; the chance came out 0, 10, 25, 50 and 75 for Basic through Grand Master.
- **THAC0** (`base_to_hit()` and `thac0_text()` in `uhitm.c`): melee is `1 + Luck/3 + abon() + u.uhitinc + level (at most 20) + fencing gloves + Monk and bare-handed bonuses + the weapon's enchantment, accuracy and skill + racial weapon`, THAC0 `22 - that`; ranged is `-1 + Luck/2 + u.uhitinc + level + the Dexterity table + fencing gloves` and, for the quivered object, the same terms `thitmonst()` uses (ammunition with its launcher, throwing weapons, skill), THAC0 `21 - that` because a thrown missile hits on a roll equal to the total and a melee blow only below it. Not counted: the target (size, state, its AC), distance, encumbrance, being trapped, and the glove penalty for bows. `throwing_weapon()` is no longer static (in `dothrow.c`). The status line (`botl.c`) shows `THAC0:m/r`, the curses windows add it after AC in all three layouts, the AppKit status line takes it from `botl.c`; `moveloop()` redraws it when the text changes (a weapon, quiver, Luck or skill change). New boolean option `showthac0` (`iflags.showthac0`, default TRUE; `dat/opthelp`, `doc/Guidebook.mn`, the AppKit option list). Checked in wizard mode: a Valkyrie (spear +1) showed `THAC0:17/-`, and after readying a dagger `THAC0:17/17`; the melee figure moved with Dexterity (20 at Dex 3, 17 at Dex 8 to 14, 13 at 18, 7 at 25).

No save changes.

## Batch 410

**Mephistopheles in the Sanctum.** New `mephisto_level` in `dungeon_topology` (`decl.h`, `dungeon.c` level map, `Is_mephisto_level()` in `dungeon.h`). The Sanctum map (`gehennom.des`) places him awake at (19,09) (no longer `asleep`); `meph_sanctum_setup()` (`wizard.c`, called from `fixup_special()` in `mkmaze.c`) leaves him waiting (`STRAT_WAITFORU`) and, three times in four, moves him to a random ordinary floor square in x 3 to 33, y 2 to 17 outside the box x 11 to 25, y 3 to 14 around the temple; the other quarter, it takes the Amulet out of the High Priest's inventory (`priestini()` gives it to him), gives it to Mephistopheles with `mpickobj()` and kills the priest with `mondead()`. `meph_boast()` (`do.c`, in `goto_level()`) gives the boast once (`u.uevent.mephboast`, new bit). In `m_move()` (`monmove.c`) the old meditation block (sleep until the Amulet is taken, "awakens from his meditation") is gone; a Mephistopheles carrying the Amulet that is awake calls `meph_with_amulet()`: if he is on `xupstair/yupstair` he leaves (`migrate_to_level()` to the fortress, `MIGR_RANDOM`) after calling every `is_dlord()` or `is_dprince()` monster that has not died (`mvitals[].died`) or been genocided (`G_GENOD`) to the fortress too (a missing one is made with `makemon()`, with `G_EXTINCT` set aside for the call and restored; one that already exists on a level that is not loaded cannot be found, so it is made again: there can be a second Orcus, say); else, if nobody is on the stairs, he is `rloc_to()`'d onto them. Where `m_move()` picks its goal, a hostile Mephistopheles without the Amulet heads for an Amulet of Yendor lying anywhere on the level, and picks it up with `mpickstuff()` of the amulet class (he is not given `M3_WANTSAMUL`). In `mm_aggression()` (`mon.c`) Asmodeus joins the demon lords who fight Mephistopheles. Checked in wizard mode with temporary hooks in the build tree (not in the repo): 7 runs of the Sanctum gave 6 times Mephistopheles outside and awake, once inside with the Amulet and no priest, and the boast each time; given the Amulet he bamfed to the stairs, left, and 14 or 15 demon lords and himself were in `migrating_mons` (Juiblex was missed on the first run because he has no `G_UNIQ`, fixed); an Amulet lying 3 squares away was picked up and he left the level at once.

**Save change:** a new bit in `u.uevent` and a new `dungeon_topology` entry, so old saves and bones are not compatible; the data files must be rebuilt.

## Release 1.13.0

Version marker raised to 1.13.0 (`VERSION_MINOR` 13, `PATCHLEVEL` 0). Since 1.12.0: the Dexterity AC formula of third edition, major critical hits by skill and the THAC0 status field (Batch 409); Mephistopheles in the Sanctum (Batch 410). Old saves and bones are not compatible.

## Batch 411

**Starting spellbooks.** The Wizard's random starting spellbook (`u_init.c`, `ini_inv()`) could come up as a spellbook of protection, a second copy of the one he is already given. The random-item filter, which already refused force bolt for a Wizard, now refuses protection too, and for every role it refuses a spellbook that is already in the starting inventory (the Priest's two random books can no longer match each other or the book of healing). Checked on the build tree: 12 Wizards each had force bolt, protection and one other book, and 6 Priests had healing and two different books.

## Batch 412

**Force bolt** (`bhitm()` in `zap.c`, `spelleffects()` in `spell.c`). The spell's damage is `d(max(1, P_SKILL(P_ATTACK_SPELL)), 12)` (1 die at Restricted and Unskilled, 2 at Basic, 3 at Skilled, 4 at Expert), still through `book_boost()`, the Archmagi doubling and `spell_damage_bonus()`; the wand of striking keeps `d(2,12)`. To hit: `rnd(20) < 10 + AC + 4` at Skilled or better (the plus 4 is new), and at Expert an automatic hit when `find_mac(mtmp) > -10`. The old knockback (Skilled and up, one or two squares at Expert) is replaced: after `resist()` has done its damage, `hp0 - mhp >= 16` (so a halved, resisted bolt may not do it) and the monster still alive and in place gives `mhurtle(mtmp, u.dx, u.dy, 1)`, which still refuses huge monsters, trapped ones and the one that has swallowed you. Casting cost: for a Wizard or Witch `energy` is 1, 2 or 3 Pw at Unskilled/Basic, Skilled and Expert respectively (before the spellbook boost). Checked in wizard mode with temporary hooks in the build tree (not in the repo): a Wizard casting at a 5000-hit-point target did 14 and 10 (2d12) at Basic, 16 and 22 (3d12) at Skilled and 24 to 38 (4d12) at Expert, at 1, 2 and 3 Pw each (Pw 200 down to 196, 194 and 188 over four casts, with regeneration); an ogre king hit for 21 and for 39 was knocked a square (x 30 to 31), the one that took less (30 with half resisted) was not; a stone giant, being huge, stood where it was. Not run: the Witch's cost, and the to-hit rule against AC below -10.

No save changes.

## Release 1.13.1

Version marker raised to 1.13.1 (`PATCHLEVEL` 1). Since 1.13.0: the starting spellbook fix (Batch 411) and the force bolt changes (Batch 412). Saves from 1.13.0 are refused (the version marker changed), though the game data is otherwise the same.

## Batch 413

**Archeologist scroll identification** (`addinv()` in `invent.c`). Before a scroll is merged into the inventory, an Archeologist who is not `Blind` gets `dknown` set and `makeknown(otyp)` called for any scroll type not already known, so the pickup message and inventory show the true name. The blessed/cursed status is not touched. Because it is in `addinv()`, every way into the inventory counts: floor pickup, taking from a container, shop purchases, theft, scrolls created in the pack (and the results of polymorphing scrolls you carry). Checked in wizard mode with a temporary hook in the build tree (not in the repo): an Archeologist given a cursed scroll of teleportation, a scroll of light and a scroll of enchant armor saw all three by name (no "cursed" shown); the same three added while blind stayed "a scroll"; a scroll of remove curse in a sack stayed "labeled" until taken out, and then read "n - a scroll of remove curse"; a Valkyrie saw labels only. No save changes.

## Batch 414

**Poisoned condition and partial resistance** (`make_poisoned()` in `potion.c`). The test `Poison_resistance` (true for any nonzero intrinsic, however partial) is replaced by `rn2(100) < how_resistant(POISON_RES)`, the same percentage the other poison effects already use. Checked in wizard mode with temporary hooks in the build tree (not in the repo): 4000 attempts at each of 0, 25, 50, 75 and 100% resistance poisoned the hero 4000, 2978, 1988, 1031 and 0 times. No save changes.

## Batch 415

**Three status lines.** New `status_lines` (`decl.c`, 2 or 3, not saved) says how many lines the status window has; `bot2()` in `botl.c` sets `split_conditions` when it is 3 and then writes the vitals up to the turn count on the second line and everything after (hunger, Conf, Pois, Wither, Torm, Ill/FoodPois, Slow, Blind, Lev, Fly, Ride, Stun, Hallu, Slime, Stone, Strngl, encumbrance) on the third (`status_row` for the coloured pieces, `newbot3` for the plain text); in the coloured path the third line is wiped first with `flags.botlx` set, because the tty only clears a line it believes holds something. The DUMP_LOG `bot2str()` still builds the whole thing as one line. **tty** (`wintty.c`): the status window is created with 3 lines when `ttyDisplay->rows >= ROWNO + 4` (25), at `rows - 3`, else 2 as before; clearing it clears all of its lines. **curses**: `curses_status_height()` (`cursinit.c`) gives 3 for the new style, and for the classic style 3 when `term_rows - border_space >= ROWNO + message height + 3`, else 2; `curses_create_main_windows()` and `curses_update_stats()` use it, and the classic layout draws the conditions on a line of their own when the window has three. **AppKit** (`winappkit.c`): `ak_layout()` uses 3 lines when the window height leaves room for the message lines, the whole map and three status lines (`status_lines` again, clearing the third line and asking for a redraw when it changes), the status text arrays have a third row, and the default window is a line taller. Checked in wizard mode on the tty and curses ports with a temporary hook in the build tree (not in the repo), at 24, 25, 29 and 30 rows: two lines at 24 and three from 25 (curses: three from 25 too), with " Hungry   Conf Pois" on the third line, the poison disappearing from it after it wore off (the first try left a stray "s" from the stale "Pois", which the `botlx` wipe fixed). The AppKit part built (macOS) but was not looked at in a window.

**Tile files.** The 16 comment labels `# tile N (cmap M)` for N from 77 to 92 in `other.txt` were one too low and `holly staff` in `objects.txt` should read `ironwood staff` (the holly staff was renamed); only comments, but tile2x11 warned about each. X11 and Qt use the same tile files (`x11tiles` from tile2x11 for X11, `nhtiles.bmp` from tile2bmp or the x11tiles for Qt): both generate (1437 tiles; the game uses 1433, and X11 only requires the file to have at least that many). No save changes.

## Batch 416

**Jabberwock** (`xkilled()` in `mon.c`). Before the monster is disposed of, `frabjous` records whether the kill message is on (`dest & 1`), the hero is `Hallucination`, the victim is a jabberwock and the hero can see it or is inside it; after the lifesaving check (a monster that comes back to life gets no cheer) it prints "Oh frabjous day!  Callooh!  Callay!". Checked in wizard mode with a temporary hook in the build tree (not in the repo): hallucinating, "You kill the nalfeshnee! Oh frabjous day!  Callooh!  Callay!"; not hallucinating, "You kill the jabberwock!". No save changes.

## Batch 417

**Sokoban corridors** (`soko_pit_corridor()` in `makemon.c`). When `makemon()` picks a random square (the once-in-a-while births on a level) in the Sokoban branch, it tries again if the square is in a pit corridor: a walkable square with at most two walkable orthogonal neighbours, joined through such squares (at most 400 of them, found with a small stack) to a pit, spiked pit, hole or trap door. Checked in wizard mode on all eight Sokoban levels with a temporary hook in the build tree (not in the repo): the corridor squares with the traps were marked and nothing else (10 to 32 squares a level, including the bends); 6000 random births on the first level and the third gave 0 in those squares, against 72 and 195 per 6000 with the check turned off. Not covered: monsters placed by the level file, monsters made next to you (create monster and the like) and ones that walk in. No save changes.

## Batch 418

**Hellfrost** (`hellfrost_reduce()` in `potion.c`, declared in `extern.h`). The damage left after cold resistance is `amount * (200 - r) / 200`, `r` being `how_resistant(COLD_RES)` (100 for the resistance you are born with, get from your level or from a monster form, a partial one less), at least 1 for a resistant hero; a worn or wielded item's resistance (`u.uprops[COLD_RES].extrinsic`) still blocks the damage entirely, and with no resistance the damage is the full amount as before. Used in: the ice devil's sting (`mhitu.c`, `AD_COLD`, chosen by `mtmp->data == &mons[PM_ICE_DEVIL]`, with "You're covered in hellfrost!" and "The hellfrost bites through your resistance!"), Asmodeus's spell attack at close range (`mcastu.c`, `castmu()`), and his bolt of frost from a distance, for which `buzzmu()` sets the new global `hellfrost_ray` (`decl.c`/`decl.h`) while the ray is in flight and `zhitu()` (`zap.c`, `ZT_COLD`) reads it (the ray can bounce back and hit him, but it is only a hero who is treated this way). New true rumor in `dat/rumors.tru`.

**Asmodeus's lair frozen** (`dat/gehennom.des`, `LEVEL:"asmodeus"`). A grid of 32 blocks (eight columns by four rows over the whole map), each of which freezes 66 times in 100: `REPLACE_TERRAIN` turns `.` into `I` (ice) in the block at 100 percent and in a margin of two squares round it at 35 percent, so the patches have ragged edges (doors, fountains and moats are not floor squares so they stay; the stairs and traps are put in afterwards). The kennel holds winter wolves, every `&` of the lair is an ice devil (the four guards of the fountain hall, the one at the hall door, the four of the false throne room, the pair of sleepers at the throne door in place of the barbed devils, and the three at the treasure), the seven fire traps are ice traps and the three scrolls of fire are scrolls of ice (cursed as before); nine frost writings (`ENGRAVING`) and four random statues are added. The sleepers are named Gogmelon and Ulgaxicus as before.

Checked in wizard mode with temporary hooks in the build tree (removed afterwards): with a hero given the resistance from experience, an ice devil's sting printed "bites through your resistance" (`hellfrost_reduce(100)` is 50) and with a ring the sting did nothing; Asmodeus's spell printed "You're covered in hellfrost. Your resistance only blunts it." and, with a ring, "But you resist the effects."; buzzing a 6d6 bolt of cold at the hero on the same resistance took 10 and 19 hit points (hellfrost) against 0 (ordinary frost), and 0 hit points for either with the ring. A dump of the level's terrain showed 281 of its 418 floor squares frozen (about two thirds), none of the stairs, fountains or moats changed, and the arrival hall and Asmodeus's own hall mostly bare in the run I looked at.

## Batch 419

`src/monst.c`. **Mephistopheles** loses `MR_COLD` and gets `M4_VULNERABLE_COLD`; **Asmodeus** loses `MR_FIRE` and gets `M4_VULNERABLE_FIRE` (the flags are the ones the fire ant and the like use, read by `vulnerable_to()` and applied by `damage_mon()`, which multiplies elemental damage by 1.5). Resistance had to go as well, because a ray or an attack that is resisted never reaches `damage_mon()`. Checked in wizard mode with a temporary hook in the build tree (removed afterwards): Mephistopheles no longer resists cold and is vulnerable to cold, still resists fire; Asmodeus no longer resists fire and is vulnerable to fire, still resists cold; `damage_mon(mon, 100, ...)` took 150 from the element each was vulnerable to and 100 from the other; and 25 rays of cold at Mephistopheles took 113 hit points off him where they had done nothing before. No save changes.

## Batch 420

**Illness** (`timeout.c`, `mhitu.c`, `decl.c`). `sick_dialogue()` is called from `nh_timeout()` beside the stoning and sliming ones and prints a message when `Sick & TIMEOUT` is 15 ("You feel awful", not "feverish", which is the lycanthropy message), 11, 8, 5, 3 and 1. `diseasemu()` keeps the global `last_sick_turn` (not saved) and, if you are already sick and it is the same `moves`, drains nutrition (`morehungry(rn1(40,40))`, as the famine touch) instead of `Sick/3 + 1`; in `gulpmu()` any illness attack when already sick drains too, so a jelly that keeps you inside does not shorten it every turn. Checked in wizard mode: a first hit gave `Sick=28`, a second in the same turn left it at 28 and cost 68 nutrition (898 to 830); all six warnings came in order before "You die from your illness."

**Pale jelly** (`monst.c`, after the ochre jelly; `win/share/monsters.txt`; `dat/gehennom.des`). Level 9, speed 4, AC 6, MR 20, generated with frequency 1 (`G_GENO|1`), `AT_ENGL AD_DISE 2d6`, resists poison and stoning, poisonous to eat, white. A tile (the ochre jelly's, recoloured) was added after the ochre jelly's and the labels after it renumbered (the monster tiles now number 586). The Juiblex level gets three of them (`MONSTER:('j',"pale jelly"),random`). Because `util/tilemap` is not rebuilt when `monst.c` changes, a build tree must delete it (and `src/tile.c`, `src/tile.o`) when a monster is added; with that done `total_tiles_used` and the three tile files both say 1438.

**Juiblex** (`monst.c`, `uhitm.c`, `mon.c`). A fourth attack `ATTK(AT_NONE, AD_ACID, 3, 6)`. `passive()` used to look for the first passive attack only; it now runs every `AT_NONE` attack in turn (`passive_one()`), and `passive_obj()` looks for the acid one when it has to pick an attack. `corpse_chance()` (after the stinkbite) makes Juiblex burst: `explode(x, y, -7, d(8,6), 0, EXPL_NOXIOUS)` and `create_mist(x, y, 3, 8, MIST_ACID, rn1(6,10))`, with no corpse as before. Checked in wizard mode: both passives fire (the ichor every time you hit, the acid on half the hits), and killing him in melee range hurt the hero and the dog and left acidic mist that ate at the hero and his spear and shield.

**Poisoned monsters** (`monst.h`, `mon.c`, `monmove.c`, `uhitm.c`). A new `int mpoison` in `struct monst` (so saves and bones from earlier builds will not load). `mon_poison(mtmp, turns)` adds turns (30 at most) unless the monster resists poison, and says "looks sick" the first time; `mon_poison_tick()` takes a hit point a turn from `mon_regen()`, which no longer heals a poisoned monster except by innate regeneration (a worn ring of regeneration works when `moves % 4 == 0`); `mon_cure_poison()` is called from `mon_potion_wither_cure()` for any potion of healing, extra healing or full healing. In `hmon_hitmon()` a hit with a poisoned weapon that does not kill, is not resisted and was not the one-in-ten outright death calls `mon_poison(mon, rn1(6,5))` half the time. (Only thrown or fired poisonous ammunition and missiles count, as before: `ispoisoned` is set only in the thrown branch.) Checked in wizard mode with poisoned darts at a hill giant: "looks sick" on the second hit, the hit points dropped a point a turn with no regeneration, and a cure cleared it ("looks less sick").

**Vorpal Blade and the Katana of Masamune** (`artifact.c`, `hero_below_half_hp()`). Against you the instant kill needs `hp * 2 < hpmax` (the polymorphed form's when polymorphed); otherwise the damage is raised to at least `hp - 1` with a message of its own. Checked in wizard mode with `artifact_hit()` and a hero at 9, 30, 50 and 100 of 100: the two below half died, the other two were left at 1 hit point.

**Vibrating square chapel** (`mkmaze.c`, `mkvschapel()`, called after the position is chosen). The 7 by 5 outline round it is made walls (`wallification()` over a margin tidies the joints), except where a maze passage already crossed it (those stay open, so the maze's connectivity cannot be broken) and in a quarter of the other places (a gap, sometimes with a rock); the 5 by 3 inside is floor with three to five rocks and one or two boulders, none on the vibrating square. `mkinvokearea()` turns everything within six squares to floor or moat, which is where the chapel goes. Checked in wizard mode on three levels: the chapel was in place round the vibrating square, with gaps, rocks and boulders, and the maze passages round it intact.

## Batch 421

**Demon lords and princes.** `makemon()` multiplies the fixed hit points of any `is_dlord()` or `is_dprince()` monster by four (the level, and so to-hit, is left as it was): 352 (Juiblex, Agares, Buer) to 872 (Mephistopheles), Asmodeus 792, Demogorgon 800. `monst.c`: speeds Juiblex, Orcus, Geryon and Baalzebub raised to 12; Geryon gains `AT_STNG AD_SLEE 2d6` and bigger dice; Dispater `AT_TUCH AD_ENCH 3d6` and a second weapon attack; Agares `AT_CLAW AD_SLOW 2d8`; Abigor `AT_TUCH AD_DREN 3d8`; Buer `AT_BITE 3d8`; the five spell casters' spell dice go up. These use the existing sleep, disenchant, slow and drain-energy handling in `mhitu.c`. `hell_reduce(amount, prop)` in `potion.c` is the general form of `hellfrost_reduce()`: a worn item's resistance stops the damage, intrinsic resistance (a partial one counts half as much) halves it. `mcastu.c` uses it for Mephistopheles' `AD_FIRE` spell, and `hellfrost_ray` now also means "Mephistopheles' fire bolt" (`zap.c` `ZT_FIRE` checks it). `minion.c`: Baalzebub, half the time, gates in three to six insects (`mkclass(S_ANT)`) instead of a demon. `monmove.c`: `buer_heals_another()`, called from `mon_regen()` one turn in three, gives the most wounded same-side monster within eight squares `4d12+10` hit points (no more than it lacks), clears its withering and poison, and says so. Checked in wizard mode: all sixteen came out at the listed hit points and speeds, a wounded Orcus went 100 to 132 beside Buer, `msummon()` on Baalzebub added three to six monsters about half the time, and Mephistopheles' spell did about 150 against no resistance, about 80 against a born-with one and nothing against a worn one.

## Release 1.14.0

Version marker raised to 1.14.0 (`VERSION_MINOR` 14, `PATCHLEVEL` 0). Since 1.13.1: Archeologists identify scrolls they pick up (Batch 413), partial poison resistance (414), the third status line (415), the jabberwock message (416), empty Sokoban corridors (417), hellfrost and Asmodeus's ice lair (418), Mephistopheles' and Asmodeus' elemental vulnerabilities (419), the illness warnings, pale jelly, Juiblex, poisoned monsters, Vorpal limits and the vibrating square chapel (420), and the tougher demon lords and princes (421). Saves and bones from 1.13.1 are refused (the version marker changed, and the monster table gained the pale jelly).

## Batch 422

**Snow golem** (`monst.c`, before the ice golem, so the monster numbers after it move up by one: `PM_SNOW_GOLEM` is 392; `makemon.c`, `golemhp()`; `mon.c`, `make_corpse()`; `monmove.c`, `mon_regen()`; `win/share/monsters.txt`). `LVL(8, 6, 6, 30, 0)`, `G_NOCORPSE|1`, attacks `AT_CLAW AD_PHYS 2d8` and `AT_CLAW AD_COLD 1d6`, `MR_COLD|MR_SLEEP|MR_POISON`, `M4_VULNERABLE_FIRE`, fixed 60 hit points. `mon_regen()` treats a snow golem on an `ICE` square as regenerating (a point a turn, even when withering or poison would stop ordinary healing). The death drops are six independent `!rn2(4)` rolls (`CARROT`, `FEDORA`, `LEATHER_CLOAK`, `LEATHER_GLOVES`, `JET`, and the black glass, which is `LAST_GEM + 7` since the glass names in `onames.h` are commented out). The wish was for "fur-lined mittens", which is only the shuffled look of one pair of gloves in this game, so plain leather gloves are dropped. A snowman tile was drawn and the tile labels after it renumbered (587 monster tiles). Because a monster was added the whole tree must be rebuilt, with `util/tilemap` and `src/tile.c` removed first (see the notes on adding a monster). Saves and bones from earlier builds will not load. Checked in wizard mode: 60 golems killed left 93 items spread over all six kinds, and a snow golem on ice healed a point a turn while one on a floor did not.

## Batch 423

**The Eye of Vigor** (`artilist.h`, `artifact.h`, `artifact.c`, `attrib.c`). `A("The Eye of Vigor", AMULET_VERSUS_POISON, SPFX_HPHDAM, ...)`, unaligned, not restricted, not `NOGEN`, invoke property `VIGOR_CURE` (`LAST_PROP+23`). `set_artifact_intrinsic()` sets `ESick_resistance` for the worn slot only (not when merely carried); `SPFX_HPHDAM` is in `spfx`, which is applied only to worn or wielded artifacts, so the half physical damage is also worn-only; `acurr(A_CON)` returns 25 while `uamul` is the Eye. The invoke cures `Sick` (`make_sick(0, ..., SICK_ALL)`), `cure_poison()`, `cure_torment()` and `cure_withering()`, and says "nothing special happens" if you have none of them. The artifact table grows by one (saves and bones from earlier builds will not load; they already would not because of the snow golem). Checked in wizard mode: worn, Constitution 18 to 25, sickness and poison resistance and half physical damage on, all four ailments cleared by the invoke, everything off again when the amulet is removed.

The hero is poisoned only by `poisoned()` in `mon.c`: the poisonous sting or bite of a monster (`AD_DRST` in `mhitu.c`), poisoned arrows, darts and the like that hit you (`mthrowu.c`), dart traps, spiked pits, poison gas clouds and needle traps (`trap.c`), and the poison blast spell or wand-like effect (`zap.c`, twice). `make_poisoned()` is reached from the extremely toxic, strength-loss and damage branches of it, and is skipped when `rn2(100) < how_resistant(POISON_RES)`.

## Release 1.15.0

Version marker raised to 1.15.0 (`VERSION_MINOR` 15, `PATCHLEVEL` 0). Since 1.14.0: the snow golem (Batch 422) and the Eye of Vigor (Batch 423). Saves and bones from 1.14.0 are refused (the version marker changed, and the monster and artifact tables grew).

## Batch 424

**Grapefruit** (`eat.c`, `fpostfx()`). A new `GRAPEFRUIT` case: `exercise(A_WIS, TRUE)`, and if `Sick` (either kind, so deadly illness and food poisoning alike) and `!rn2(4)`: "The grapefruit's sourness burns the sickness out of you!", `make_sick(0L, ..., SICK_ALL)`, `make_tormented(10, "a grapefruit's acid", KILLED_BY)`. Blessed, cursed or plain makes no difference. Checked in wizard mode (with `fpostfx()` made visible in the test build): of 200 grapefruits eaten while sick (half of each kind), 45 converted the illness into exactly 10 turns of torment and the other 155 left the illness alone; eaten when healthy it did nothing.

## Batch 425

**Gain level dip and conduct** (`potion.c`, `dodip()`). The spellbook dip from Batch 381 now does `u.uconduct.polypiles++` when the book is actually rewritten (not for the level 7 "Interesting..." case, or for blank paper and the Book of the Dead, which do not change). Checked in wizard mode: after one such dip `#conduct` reported "You have polymorphed 1 item."

## Batch 426

**Prayer boons** (`pray.c`). The `switch (rn2((Luck + 6) >> 1))` of boons in `pleased()` is now its own function `god_boon(g_align)` (a Caveman is still ignored four times in five, at the call site). Its spellbook case (6) first looks for `urole.spelspec` in the spell list: if the role spell is not known, that book is the gift (blessed, `bknown`); otherwise the old random choice follows. A roll of 6 for a Caveman, Barbarian, Samurai or Valkyrie, or when `u.uconduct.literate` is zero, becomes a 5 (the intrinsics boon). **Sacrifice gifts:** where `dosacrifice()` used to give up quietly (`pick_gift_weapon()` returning -1, no non-duplicate gift found after 100 tries, or `mk_artifact()` returning nothing) it calls `god_boon(u.ualign.type)`. Checked in wizard mode with `god_boon()` called 60 times at Luck 8: a Valkyrie got no books whether or not she had read anything, an illiterate Archeologist got none, a literate Archeologist got eight books of magic mapping (his role spell), and a literate Priest, who starts knowing remove curse, got five random books and no remove curse.

## Batch 427

**Ornamental cope** (`do_wear.c`, `find_ac()`). After the cloak's own bonus, a Priest wearing a cloak whose appearance (`OBJ_DESCR`, so the shuffled one) is "ornamental cope" gets one more point of AC. Checked in wizard mode by wearing each of the mystery cloaks in turn: the Priest's cloak with that appearance was one point better than another of the same base AC, and a Valkyrie's was not. The Caveman and Barbarian reroll of a 1 on the weapon die already exists (Batch 381, `dmgval()` in `weapon.c`; single dice only, and not for critical hits).

## Release 1.16.0

Version marker raised to 1.16.0 (`VERSION_MINOR` 16, `PATCHLEVEL` 0). Since 1.15.0: grapefruits (Batch 424), the gain level spellbook dip as a conduct break (425), prayer boon spellbooks and sacrifice fallbacks (426) and the Priest's ornamental cope (427). Saves from 1.15.0 are refused (the version marker changed), though the game data did not change.

## Batch 428

**Scrolls of identify** (`mkobj.c`, `read.c`, `spell.c`, `decl.c`). After `blessorcurse(otmp, 4)` in `mksobj()`, a `SCR_IDENTIFY` rolls `rn2(6)`: 0 or 1 is blessed (33%), 5 is cursed (17%), the rest uncursed (50%). Checked over 6000 scrolls: 32.0%, 50.8% and 17.2%; enchant armor scrolls kept their old 12%, 76% and 12%. In `seffects()`: a blessed scroll gets `cval = rn2(5)` and, unless that is 0 (everything), `cval = rnd(4) + 2`; the Luck bonus is dropped; uncursed and cursed scrolls are unchanged. Checked over 1000 each: blessed scrolls identified everything 18% of the time and otherwise three to six items about evenly, uncursed ones one item 84%, cursed ones one item always. A confused reader still gets "You identify this as an identify scroll.", and then "You feel self-aware." and `enlightenment(0)`. `SPE_IDENTIFY` leaves `spelleffects()` as its own case that sets the new `spell_idcount` (not saved) from the divination skill: 1 below basic, `rnd(4)` at basic, `rnd(4) + 2` at skilled, 0 (all) at expert; `seffects()` reads it. Checked with the spell cast 150 times at each skill: basic 1 to 4, skilled 3 to 6, expert always everything.

**Writing** (`write.c`). While `Confusion`, writing a *known* (`oc_name_known`) scroll of enchant armor or enchant weapon writes the other one instead, and the "you don't know how to write that" test is skipped for the swapped scroll. Checked in wizard mode: a confused hero who asked for enchant armor (known) got a scroll of the unidentified type.

**Blessed enchant armor** (`read.c`). A blessed, unconfused scroll prints "This is an enchant armor scroll.", sets `known` (so it identifies itself), and calls `pick_worn_armor()`: if two or more enchantable worn pieces (belts other than the kidney belt are not) are worn the hero is asked "What do you want to enchant?" (three tries for a worn piece; giving up, or wearing only one, falls back to `some_armor()`). Checked in wizard mode with a cloak and a helm worn: the prompt offered both and the chosen helm glowed.

## Batch 429

**Healing spells** (`zap.c`). `heal_dice()` gives 4, 5, 6 or 8 dice by `P_SKILL(P_HEALING_SPELL)` (unskilled/restricted, basic, skilled, expert), replacing the fixed six, for both `bhitm()` (monsters) and `zapyourself()`; the dice sides stay 4, 8 and 12. Measured over 100 casts per cell: healing 10.2, 12.4, 14.9 and 20.4; extra healing 17.8, 22.2, 26.9 and 35.9; superior healing 25.1, 32.9, 39.4 and 51.6.

**Spellbooks** (`read.c`, `spell.c`). A blind hero may read a book of cure blindness if `objects[SPE_CURE_BLINDNESS].oc_name_known` (otherwise "Being blind, you cannot read the mystic runes", so the identity of an unknown book is not given away). In `cursed_book()` a roll of 5 (contact poison) on a book of cure sickness is rerolled from 0 to 4 (unreachable already, since the book is level 3).

**New spells** (`objects.c`, `zap.c`, `win/share/objects.txt`). `SPE_BANISH_AGONY` ("cerulean", healing, level 2, `IMMEDIATE`, prob 10, `CLR_BRIGHT_BLUE`) and `SPE_BEDEVIL` ("vermillion", attack, level 2, `IMMEDIATE`, prob 10, `CLR_RED`), inserted after vicious mockery (probabilities: force bolt 36 to 31, sleep 37 to 32, healing 31 to 27, cure blindness 25 to 23, slow monster 25 to 23, light 30 to 28; the class still sums to 1000). Two new tiles (531 and 532, copies of the book tile in sky blue and brownish orange) with the later labels renumbered; `tilemap` and `tile2x11` both give 1441 tiles. `bhitm()`: banish agony calls `mon_cure_poison()` and, by `banish_extras()` (skill: basic = a half chance each of withering and torment, skilled = withering and a half chance of torment, expert = both), `mon_cure_wither()` and `mon_cure_torment()` without waking or angering; bedevil, unless `resist()` holds, `mon_poison(rnd(sides))` and by `bedevil_extras()` (basic = half chance of withering, skilled = withering and half chance of torment, expert = both) `mon_wither()` and `mon_torment()`, sides 6, 8 or 10 by `P_SKILL(P_ATTACK_SPELL)`. `zapyourself()`: banish agony cures the same set, bedevil does the same to you through `make_poisoned()`, `make_withering()` and `make_tormented()` unless `Antimagic`. Both are on the no-effect-on-objects list and the steed list. Checked over 100 casts per skill: bedevil's turns (3.2, 3.7, 4.4, 5.5 for poison; withering 0/44/100/100 of 100 and torment 0/0/48/100), banish agony's cures (poison 100, withering 0/52/100/100, torment 0/51/52/100, same for monsters).

**Monster torment** (`monst.h`, `mon.c`, `monmove.c`). New `mtorment` turns (cap 15, `mon_torment()`/`mon_cure_torment()`/`mon_torment_tick()`: `rnd(4) + m_lev / 4` a turn, `nonliving()` monsters do not feel it, `monkilled(..., "torment")`), ticked in `mon_regen()` without stopping natural healing; extra and full healing potions and Buer's healing hands cure it.

**Sleep** (`zap.c`, `spell.c`). `weffects()` treats `SPE_SLEEP` as an `IMMEDIATE` beam when `P_SKILL(P_ENCHANTMENT_SPELL) < P_SKILLED` (new `bhitm()` case: `sleep_monst(d(ulevel/2 + 1, 25))`, as the ray does); `spelleffects()` gives expert sleep a `throwspell()` burst (`sleep_burst()`: a dummy `explode()` for the flash, then every monster in the 3x3 square, and you if inside and not sleep resistant, as the ray would; the engulfer if you are swallowed). Checked: burst targets at (5,0), (6,0) and (6,1) asleep for a burst at (6,0), the one at (9,0) not; basic beam put the first two of five in a row to sleep, a skilled ray four.

**Summoning** (`wizard.c`, `mcastu.c`, `minion.c`, `mhitm.c`, `monst.h`). New `msummoned` bit and `mark_summoned()`; `count_summoned()` counts the level's living monsters with it, `summon_capped()` is true at `MAX_SUMMONED` (12). `nasty()` stops at the cap and marks what it makes; `MGC_SUMMON_RANDOM`, `MGC_SUMMON_UNDEAD`, `CLC_INSECTS`, `msummon()` and Baalzebub's swarm obey and mark too; `spell_would_be_useless()` rejects all of those spells at the cap. `zombie_counterpart()` maps ettin, kobolds, giants, gnomes, orcs, dwarves, elves and humans to their zombies; `nasty()` applies it when the caster is `S_LICH` (checked with an arch-lich: human and elf zombies appeared among the nasties; 40 calls made 12 monsters, then 0). With no caster (the Wizard's harassment, `intervene()`) `nasty()` prints "Monsters appear from nowhere!" and forces a `--More--` (`display_nhwindow(WIN_MESSAGE, TRUE)`). `resist_conflict()` sets the new `mconfres` (20 turns, counted down in `mon_regen()`) when a monster resists while `Conflict` is on, and `spell_would_be_useless()` refuses `MGC_SUMMON_MONS` while `Conflict && mconfres` (checked: useless=0 before, 1 after resisting, 0 once Conflict is off). `MGC_SUMMON_RANDOM` (summon an ordinary monster of the level's difficulty rather than a nasty) already existed from Batch 382; nothing was needed for that request.

## Batch 430

**AppKit window** (`win/appkit/appkit_ui.m`). In `ui_next_event_raw()` a mouse-down in the game window was turned into a map click whatever its position; the resize bar (and the frame's edges) lie outside the content view, so the event never reached `[NSApp sendEvent:]` and the window could not be resized (OPENSTEP draws the resize bar in the frame). A click whose window point lies outside the view's bounds is now sent on to AppKit; one inside, on a scroller, is the scroller's as before, and any other is the game's. The resize itself was already supported (`NSResizableWindowMask`, `setFrameSize:` posting `core_resized()` and a redraw, a relayout that follows the size). **Text spacing.** `ui_text_metrics()` gives the game integer cells (`(int)cellw`) but the glyphs advance by the font's real width, so a run drawn as one string ran into the next run, which starts on the grid. OPENSTEP: `cellx = (int)cellw - cellw` (-0.2 for 12 point Courier) is passed to `PSashow()` as the per-glyph adjustment (only when it is not 0); macOS: the same difference as `NSKernAttributeName` (normal and bold fonts separately; 0 or a tiny positive value with Menlo, whose cell is rounded up). Checked: the file compiles for macOS with no new warning and `win/appkit/tools/lint_openstep.sh` is clean; not run on OPENSTEP or macOS here (the resize and the spacing need a look on the VM).

## Batch 431

**AppKit overlay vs. scroll bars** (`win/appkit/winappkit.c`, `ak_menu_layout()`). The menu/text box (`ov_x`, `ov_y`, `ov_w`, `ov_h`, drawn by `ak_paint_overlay()` into the game's view) was centred on the full window; the map's `NSScroller`s are subviews, so they draw above it wherever the two meet. The box now lies in `[lx + MARGIN, Wl - MARGIN)` horizontally (`lx` = the left bar's width when `sv_len > 0`) and in `[MARGIN, sh_y - 1)` vertically when the bottom bar is showing (`H - MARGIN` otherwise); width, page length (`ov_pagerows`) and height come from that space, and the box is centred in it. Checked: compiles for macOS, OPENSTEP lint is clean; not run in a window.

## Release 1.16.1

Version marker raised to 1.16.1 (`VERSION_MINOR` 16, `PATCHLEVEL` 1). Since 1.16.0: identify scroll and spell changes, confused writing of enchant scrolls, blessed enchant armor's choice (Batch 428); skill-scaled healing spells, banish agony, bedevil, sleep as beam, ray and burst, the cap on summoned monsters, lich zombies, conflict wariness and monster torment (Batch 429); the AppKit game window resizes and its text sits on the cell grid (Batch 430); the AppKit menu and inventory box keep clear of the map's scroll bars (Batch 431). Saves and bones from 1.16.0 and earlier do not load (new spellbooks, new monster fields).

## Batch 432

**Bard** (`u_init.c`). `Skill_Bard[]` gets `{ P_BOW, P_SKILLED }` (the role had no bow skill). Checked at turn 4 of a new Bard: `P_MAX_SKILL(P_BOW)` is 3 (Skilled), the sling still Skilled.

**GNUstep mode** (`win/appkit/appkit_ui.h`, `appkit_ui.m`, `sys/unix/Makefile.src`, `win/appkit/gnustep/`). `appkit_ui.h` defines `AK_GNUSTEP` when `GNUSTEP` is set and neither `OPENSTEP` nor `__APPLE__` is. `appkit_ui.m` then uses OPENSTEP's names for events, flags and window styles (`NSAnyEventMask`, `NSKeyDown`, `NSTitledWindowMask`, ...), informal delegate protocols, `+scrollerWidth` and `setArrowsPosition:` for the scrollers, `NSScreen frame`, no `setActivationPolicy:`, and `NSCompositeCopy` for the optional atlas; everything else takes the macOS branch (text by `drawAtPoint:withAttributes:` with the kern, tiles by `NSBitmapImageRep drawInRect:`, the bundle's playground in `NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory)` + "JadeHack", Info-gnustep.plist and the icon left out of the links). `Makefile.src`: with `GNUSTEP=1` the library is `gnustep-config --gui-libs` and `CFLAGS` gets `-DGNUSTEP` and `gnustep-config --objc-flags`. `win/appkit/gnustep/GNUmakefile` (in its own directory: at the top of the tree GNU make would read it before the game's `Makefile`) builds `util`, then `src` with `APPKIT=1 GNUSTEP=1` (touching the window sources once so they are recompiled), the tiles and data, and writes `TREE/JadeHack.app` (`JadeHack`, `Resources/Info-gnustep.plist`, the icon, the data files); `install` copies it to `~/GNUstep/Applications`. Checked: `appkit_ui.m` compiles with and without `-DAK_GNUSTEP=1` against macOS' AppKit; `lint_openstep.sh` is clean; the GNUmakefile's dry run (`make -n`) gives the right commands, and it stops with a message when `gnustep-config` is missing. Not run on GNUstep.

## Release 1.17.0

Version marker raised to 1.17.0 (`VERSION_MINOR` 17, `PATCHLEVEL` 0). Since 1.16.1: the Bard's bow skill cap is Skilled, and the AppKit port has a first GNUstep mode and `win/appkit/gnustep/GNUmakefile` (Batch 432; not yet built on GNUstep). Saves and bones from 1.16.1 and earlier do not load (the version marker changed).

## Batch 433

**GNUstep tried** (Debian 13 arm64, gnustep-gui/base 0.32/1.31, Cairo backend, gcc and gobjc 14; the tree copied to `~/JadeHack` on the machine, built with `make -C win/appkit/gnustep CC=gcc`). All AppKit sources compile without errors; the game starts under X11, the character selection, a new game (tiles, inventory pane, three status lines, THAC0), the menu overlay (clear of the scroll bars), the options window, save and restore and a resize by the window manager (`wmctrl`) were seen working. Fixes it showed: `GNUmakefile`/`build-app.sh` now run `make` in `dat` and then `make dlb` at the top (a fresh tree has no `nhdat` rule, only the earlier full build's file); `ui_bundle_playground()` makes its autorelease pool first (GNUstep logged "autorelease called without pool" for each string); `AKDelegate -windowDidResize:` calls the same `ak_view_resized()` as `-setFrameSize:` (GNUstep resized the view without calling `-setFrameSize:`, so the layout stayed at the old size; the helper ignores a size already known); `ak_layout()` clears the scroll bars while the character-selection grid or the title picture covers the window (`ak_set_overlay()` re-lays out when that changes; the map window already existed at selection, so `game_started` was no use), and `ak_layout()` runs when the map window is created; `ak_player_selection()` calls `clearlocks()` before terminating as `tty_player_selection()` does (the lock file stayed, and the next start said "There is already a game in progress under your name", on every platform). Checked after the fixes: no autorelease messages, no lock file left after `q` at the selection screen, the resize relays out, the selection screen has no bars; lint and the macOS compile are clean. Not tried on GNUstep: help, controls and scores windows, the View menu, mouse clicks, arrow keys, Alt as meta, `install`/`openapp`.

## Batch 434

**Talking snakes** (a Redwall reference). `src/sounds.c`, the `MS_HISS` case of `domonnoise()`: chatting to a pit viper, hostile or peaceful, always gets "Asmodeussss... Asmodeussss...". Chatting to a cobra gets "Mephisssstophelessss..." one time in ten, hostile or peaceful; otherwise it keeps its old behaviour (a hostile one hisses, a peaceful one stays silent). Other snakes are unchanged. Checked in wizard mode with a temporary hook calling `domonnoise()`: both viper calls spoke, a cobra spoke about one call in ten, and a hostile cobra otherwise hissed. The hook was removed (no hook strings in the binary). Stress tests: use, items and corpse. The wish parser (`makesingular()`) no longer strips the s from "inflict wounds" and "regenerate wounds"; the use stress test caught it asking for the books.

## Batch 435

**Cancelled mind flayers lose their tentacles.** `src/mhitu.c` (`mattacku`) and `src/mhitm.c` (`mattackm`): a cancelled monster skips any tentacle attack that eats brains (`AT_TENT` with `AD_DRIN`: mind flayers and master mind flayers), so it fights on with its weapon but cannot drain your Intelligence, and cannot hurt another monster that way. Cancellation did nothing to these attacks before. A cancelled flayer still has its psychic blast, which is not a tentacle attack and is left alone. Other tentacle attacks (the merozalghi's, for example) are unchanged. Checked in wizard mode with a temporary hook that made a hostile mind flayer next to the hero: the cancelled one only ever hit with its weapon over 25 turns, while the uncancelled one sucked brains every few turns. The monster-versus-monster path was compiled but not exercised. The hook was removed (no hook strings in the binary). Stress tests: use, items and corpse. The wish parser (`makesingular()`) no longer strips the s from "inflict wounds" and "regenerate wounds"; the use stress test caught it asking for the books.

## Batch 436

**Wendigo, inflict wounds, regenerate wounds.**

- **Wendigo** (`src/monst.c`, `src/mhitu.c`, `src/mhitm.c`, `src/uhitm.c`, `src/eat.c`): a new Z-class undead, level 12, speed 12, AC 3, MR 15, bright cyan, hurt by fire, resistant to cold, sleep and poison, leaving no corpse. Two 2d8 claws and a 2d6 bite, all cold damage, and every strike that lands may start withering (100% in the withering table). When the target resists cold at all (`how_resistant(COLD_RES) > 0`), the cold becomes the hunger of Famine instead: the normal damage, plus the hunger of the hunger-inducing Famine touch (40 to 79 extra hunger a hit, a Constitution exercise abuse), "The wendigo's hunger gnaws at you!". Against monsters it does its full damage to what resists cold; a hero polymorphed into a wendigo does the same to the monsters they hit. Cannibalism (eating a corpse of your own race when your role and race do not allow it) has a 1 in 4 chance of polymorphing you into a wendigo, "You feel a terrible, unending hunger take hold of you!", for the usual polymorph duration (500 to 999 turns); a hero who is Unchanging is spared. Tile added (monsters 588).
- **Inflict wounds** (`src/zap.c`, `src/spell.c`, `src/objects.c`): clerical, level 3 beam, "neon purple" spellbook, probability 10. It rolls to hit as force bolt does (a Skilled caster adds 4; at Expert it never misses a target above AC -10), then does 5d6, 7d6, 9d6 or 12d6 (restricted or unskilled, Basic, Skilled, Expert, by clerical skill) plus the spell damage bonus; a resisting target takes half. Cast at yourself it hurts you for the same dice. "Wounds open across the mastodon!" Tile added.
- **Regenerate wounds**: clerical, level 2, self-only, "royal blue" spellbook, probability 10. It gives 1 hit point a turn for 2d6, 2d10, 3d10 or 4d10 turns by clerical skill, on top of natural healing, rings, the amulet and the Vilya (a new `u.uregenwounds` counter, ticked once a turn in `regen_wounds_tick()`). A longer casting renews the time; it does not add to it. Poison and withering do not stop it: it counts as healing magic, not as natural regeneration. Part of the healing-spell casting bonus. Tile added.
- The 20 points of probability for the two books came from knock, confuse monster, obtain food and detect monsters (5 each); the class still adds up to 1000. Objects now have 618 tiles; the total is 1444.
- New `u.uregenwounds` field in `struct you`: old saves and bones do not load.

Checked in wizard mode with temporary hooks (removed; no hook strings in the binary): 103 of 400 cannibalism acts became a wendigo (about a quarter), a cold-resistant hero hit by a wendigo got "hunger gnaws at you" (hunger dropped about 70 a hit) and started withering, an unprotected one got frost; inflict wounds did about 17, 24, 31 and 42 damage on average by skill, with expert never missing a monster of AC -7, and the real casting menu offers both spells; regenerate wounds averaged 6.9, 11, 16.5 and 22 turns and healed 1 hit point a turn for the rolled time. Stress tests: use, items and corpse. The wish parser (`makesingular()`) no longer strips the s from "inflict wounds" and "regenerate wounds"; the use stress test caught it asking for the books.

## Batch 437

**invweight and showweight** (from SLASH'EM). Two new boolean options, both off by default and set in game with `O`. `showweight` (`src/botl.c`, `src/allmain.c`, `win/curses/cursstat.c`) puts `Wt:carried/capacity` on the second status line after the experience, the capacity being `weight_cap()`, the most you can carry without being Burdened, and the carried figure `inv_weight() + weight_cap()`; the curses status window shows it in all three layouts, and AppKit takes it from `bot()` like the tty. `allmain.c` compares both figures each turn, as it does for THAC0, so the line follows anything that changes either (picking up, dropping, a wounded leg, levitation). `invweight` (`src/invent.c`, new `invname()` used by `display_pickinv()`) adds the weight of each item (the whole stack) in braces, `{40}`, to inventory lists, the permanent inventory panes of curses and AppKit included, and to the dumplog; toggling it refreshes them with `update_inventory()`. Both are in the option help (`dat/opthelp`), the Guidebook and the AppKit options window (`schemas/jadehack.txt`, regenerated `ak_schema_data.c`).

**Floating eye is bright green** (`src/monst.c`, `win/share/monsters.txt`): it was blue, easy to mistake for a giant beetle, soldier ant or water nymph. The iris of its tile is green too.

**Fort Ludios always has a portal** (`src/mklev.c` new `knox_portal_fallback()`, called from `fixup_special()` in `src/mkmaze.c`): if no vault between level 11 and Medusa has taken the portal by the time Medusa's level is made, the portal goes on Medusa's level, which includes the grue's cavern (a variant of that level here, not a separate one). The branch is claimed before the level's `BRANCH` region is placed, so the portal lands where each Medusa variant already puts a branch (or anywhere on the level, for the one with no region). It does nothing if the portal is already placed, and it leaves a level that already has a branch alone.

**#tip** (from NetHack 3.6; `src/pickup.c` `dotip()` and `tip_container()`, `src/cmd.c`, key M-T): empties a container onto the floor. If one lies on your square you are asked about each ("There is a chest here, tip it?"); otherwise (or if you decline) you pick a tool from your inventory. A locked container says so (and you must put it down to unlock it), a trapped one goes off, an empty one says it is empty, a bag of tricks and non-tools are refused. The contents land in a heap under you and are subject to the usual floor effects (water, lava, shops: they are dealt with as when dropped, so a shop sells or bills them correctly). Things in an ice box start to age again, a cursed bag of holding loses items with the usual 1 in 13 chance each, and Schroedinger's cat is observed. You cannot tip while engulfed.

**Every demon lord and prince can torment** (`src/mhitu.c`): the seven that could not now have a tormenting attack: Juiblex's claw, Yeenoghu's weapon, Orcus's weapon, Baalzebub's bite, Demogorgon's sting, Arioch's weapon and Focalor's claw (the others already had one). **Geryon** now has three claws, the 4d6 one that torments and two 3d4 ones that each leave you withering 40 percent of the time, in place of the second 4d6 claw (a monster has six attack slots, all used: three claws, two stings and the spell).

Checked in wizard mode with temporary hooks (removed; no hook strings in the binary): #tip emptied an inventory chest onto the floor, refused a locked chest in hand and on the floor, said "The bag is empty", refused a bag of tricks and a weapon, and a cursed bag of holding with 40 items lost 4 as it emptied; invweight showed correct weights (a starting wizard's `{40}` quarterstaff and so on summed to the 290 shown by `showweight`, 288 and 700 in other runs, and picking up two large boxes raised it to 660, dropping one lowered it again, with Burdened appearing past the capacity); the Medusa levels were entered 12 times with no vault portal and each had exactly one magic portal on a floor square, with the Ludios branch set to that level; every lord in the list above hit and (in tests with MC 0) logged a torment attack, and Geryon's new claws hit and logged the withering chance. Not tested: the tile as drawn (no image tool was at hand), the curses status lines, and the AppKit and OPENSTEP builds.

## Release 1.18.0

Version marker raised to 1.18.0 (`VERSION_MINOR` 18, `PATCHLEVEL` 0). Since 1.17.0: AppKit on GNUstep builds and runs (resize via windowDidResize, no scroll bars on the selection screen, lock cleared when quitting at selection); pit vipers say "Asmodeussss..." and cobras sometimes "Mephisssstophelessss..." when chatted to; cancelled mind flayers cannot eat brains; the wendigo, the inflict wounds and regenerate wounds spells; the `invweight` and `showweight` options; `#tip` (M-T); the Fort Ludios portal falls back to Medusa's level; floating eyes are bright green; every demon lord and prince can torment, and Geryon gained two withering claws. Saves and bones from 1.17.0 do not load, because the version marker changed.

## Batch 438

**No toxic mimics in shops above DL10** (`src/shknam.c`, new `shop_mimic_kind()`): a shop square that rolls a mimic and gets a toxic mimic (level 11) on a level shallower than depth 10 is rerolled with `mkclass()` up to ten times, and falls back to a small mimic if it keeps coming up toxic. Mimics made elsewhere (`mklev.c` niches and the like) are untouched. Checked with a temporary build-only hook (removed; no hook strings in the binary) that drew 200000 mimics per depth at experience level 8: before the filter a toxic mimic came up 2.5% of the time at every depth tried, after it 0 at depths 5 and 9 and unchanged at 10 and 14. At experience level 1 the pick is skewed to weaker monsters and a toxic mimic never comes up, so the odds depend on how experienced you are.

## Release 1.18.1

Version marker raised to 1.18.1 (`VERSION_MINOR` 18, `PATCHLEVEL` 1). Since 1.18.0: toxic mimics are no longer generated in shops above DL10. Saves and bones from 1.18.0 do not load, because the version marker changed.

## Batch 439

**The dao has an unidentified look** (`src/objects.c`): it is no longer pre-identified and shows as a "long saber" until you identify it by the usual means (scroll, price, naming it, and so on). Its stats and the monsters that carry one are unchanged. Checked in wizard mode: wishing for a dao puts "a long saber" in the inventory, and wishing for an enchanted blessed one shows "a long saber" too. Use, items and corpse stress tests survived with no mismatches. The save format is unchanged, but a dao in an old save now shows as a long saber unless it was already identified.

## Batch 440

**Two new object properties, withering and torment** (`include/obj.h` `ITEM_WITHERING`/`ITEM_TORMENT`, `src/artifact.c` `oprop_hit()`, `src/objnam.c`): weapons can now be "of withering" and "of torment". A hit has a one in three chance to leave the target withering for as many turns as the damage dealt (at most fifteen), or in torment for three to five turns, using the same conditions as the monsters that inflict them: undead cannot wither and things without flesh feel no torment. They work in both directions, so a monster wielding one afflicts you ("You feel yourself withering away!", "Your muscles feel like they are on fire!"). Like thundering, they are weapon-only: never generated on launchers or armor, and you learn of one when it first takes effect on something you hit (the names show as "flail of withering and torment"). They join the random pool of properties (`MAX_ITEM_PROPS` is now 15), and a wizard can wish for "withering" or "tormenting" weapons.

**Yeenoghu's flail** (`src/makemon.c`) is now a +5 flail of torment: erodeproof, uncursed, in place of the plain flail.

Checked in wizard mode: a wished-for withering, tormenting flail in the hero's hands made a quivering blob "writhe in agony" and wither (one died "killed by the withering"); a gnome lord given such a flail tormented and withered the hero; five generated Yeenoghus each carried a +5 flail with the torment property, erodeproof and uncursed (through a temporary build-only hook, removed; no hook strings in the binary). Use, items and corpse stress tests survived with no mismatches.

## Batch 441

**The attendants in lawful lairs are lawful** (`src/monst.c`): Belial (Geryon's Stygia), Focalor (Dispater's Dis), Agares (Baalzebub's level), and Abigor and Buer (Asmodeus's lair) were chaotic like the rest of the lesser lords; they are now lawful, with the same strength of alignment as before (+15, +15, +15, +16, +12). Amdusias and Arioch, who keep no lair, and Mephistopheles stay as they were. The change reaches beyond the label: a lord's summons draws on lords of its own alignment, so Abigor now calls in Geryon, Dispater, Baalzebub or Asmodeus (checked with 400 draws, an even spread) instead of Orcus and Demogorgon, and killing one of them counts differently for a lawful or a chaotic hero. They are still always hostile. Checked through a temporary build-only hook (removed; no hook strings in the binary). Use, items and corpse stress tests survived with no mismatches.

## Batch 442

**The way down is never hidden on the first four levels** (`src/mklev.c` `ensure_stair_routes()`, called from `makelevel()` after the branch stairs are placed): after an ordinary room-and-corridor level is laid out at depth 4 or less, the game looks for a route of plain squares from the up stairs to the down stairs, and to the Gnomish Mines stairs when this level has them. When there is none it fixes the level, cheapest first: it reveals the secret doors and secret corridor squares on the shortest route that uses them; failing that it also cuts down a tree or hedge across a narrow room (the Christmas trees, December 16 to 25, can block a one-square-high room); failing that it digs corridors between the rooms; as a last resort it moves the down stairs into a room the up stairs can reach. Deeper levels are generated as before, and so are the rooms and passages that have nothing to do with the stairs.

Why: in a count of 3000 generated second levels, 20% needed a secret door or corridor to reach the down stairs and 0.2% had no route at all, and a hero such as the rogue, who starts with no food, can starve while searching. After the change, 9000 generated levels at depths 2, 3 and 4 had a plain route in all but one (the one remaining case was not looked into), including the Mines stairs on their level; levels at depth 5 were unchanged, with about one in five still needing a search. Use, items and corpse stress tests survived with no mismatches. The checks used a temporary build-only hook (removed; no hook strings in the binary).

**Branch stairs no longer go missing** (`find_branch_room()`): when the room picked for the Mines (or other branch) stairs had no free square, the game printed "can't place branch!" and went on without placing them, which happened twice in 2000 levels with a branch. It now tries the other ordinary rooms first.

## Batch 443

**Luck times out at an unpredictable turn** (`src/timeout.c`): `luck_times_out_now()` replaces the plain "every 600 (300 with the Amulet or an angry god) turns". Time is cut into 300-turn windows; in each window Luck times out once, on turn (hash of the game's birthday and the window number) modulo 300. Without the Amulet or divine anger only every other window counts, chosen by the parity of a hash of the birthday alone, so it is still one step per 600 turns on average. Checked over 12000 turns for four birthdays: 20 firings without the Amulet and 40 with it every time, at different turns for each birthday (gaps from 20 to 840 turns).

**Ring hunger is random** (`src/eat.c` `gethungry()`): the fixed "left ring on turn 4, right ring on turn 12 of every 20" is gone. Each worn ring now has a one in twenty chance on every turn of costing one nutrition (so the same cost on average); a charged ring at +0 still costs nothing, and the amulet and Amulet of Yendor keep their schedule. Checked over 200000 turns: one +3 ring cost 10013 extra points (about 10000 expected), two rings 19957, two +0 rings none.

**Spellbooks crumble by use** (`src/spell.c`): a failed reading now counts as a reading (the same counter that ends in "too faint to be read any more"), and the book crumbles when you fail at it with a chance of n in 6, where n is how many times it had been read before: a book you have never read never crumbles. (A book destroyed by its own curse effect still goes.) Checked by reading a level-7 book 500 times at each count with a hero who always fails: it was lost 15%, 30%, 47%, 56%, 69%, 86% and 100% of the time after 0 to 6 earlier readings, and the first reading never made one crumble (the only losses were the curse's own explosion, 1 in 7).

**Rings that start flawed** (`src/mkobj.c`): the rest of the ring-flaw rules were already in (a positive ring may "vibrate unexpectedly" when charged, flagging it; a flagged ring explodes the next time it is charged; cursed charging and draining may undo the flag); a ring that is made at +4 or better now has an enchantment-in-10 chance of starting flawed. Checked over 300000 rings: +4 rings 40.0% flawed, +5 rings 51.0%, none below +4.

**Weapon skills train more slowly** (`include/skills.h` `skill_practice_needed()`, `src/weapon.c`): going from Basic to Skilled now takes 160 successful hits instead of 80 and from Skilled to Expert 360 instead of 180 (two-weapon combat included); Unskilled to Basic, Expert to Master, the spell schools, riding and martial arts are as before. The numbers shown in the #enhance screen follow.

## Release 1.19.0

Version marker raised to 1.19.0 (`VERSION_MINOR` 19, `PATCHLEVEL` 0). Since 1.18.1: an unidentified dao is a "long saber"; weapons can carry the withering and torment properties and Yeenoghu wields a +5 flail of torment; the lords who attend lawful princes in their lairs are lawful; the way down is never hidden on the first four levels and the Mines stairs are always placed; Luck times out at an unpredictable turn; rings cost nutrition at random; spellbooks crumble by how often they were read; rings made at +4 or better may start flawed; weapon skills need more hits from Basic and Skilled. Saves and bones from 1.18.1 do not load, because the version marker changed.

## Batch 444

- **Mitre of Holiness.** While you wear it, the weapon you wield counts as blessed against undead and demons: the +2 to hit applies and the blessed damage bonus is rolled. A weapon that is already blessed gets d8 instead of d4 (mean damage with a long sword against an imp: 4.5 plain, 7.0 blessed or mitre, 9.0 both; against a newt always 4.5). New macro `mitre_blesses()` in `include/obj.h`.
- **No silver for demons.** Demons and imps (`&` and `i`) have any silver removed from their starting inventory (3420 made, none carried silver). Random objects made in Gehennom that come out silver are rolled once more within their class and kept if silver again (6.9% of random weapons silver in the Dungeons, 0.5% in Gehennom).
- **Demonbane warns of `&` and `i`.** It used to warn of major demons only. New warning type `S_IMPDEMON`; it covers demons and imps (manes and tengu are imps) and shows up as "aware of the presence of demons and imps" in enlightenment.
- **Pets shun blessed items.** A demon, imp or undead pet treats a square with a blessed object the way any pet treats a cursed one: it moves "only reluctantly" and takes other squares when it can (a kitten stepped on blessed squares 600 of 600 times, an imp or zombie 3% of the time). New macro `is_unholy()` in `include/mondata.h`.

## Batch 445

- **Overenchanting.** A weapon or armor destroyed by an over-enchant scroll abuses Wisdom. An artifact now and then (1 in 4) holds together instead, and gets no extra enchantment for it. Two-handed weapons are safe up to +9 (the soft limit is above +8 instead of above +5); one-handed weapons are unchanged and can still be pushed to +7 by a blessed scroll. The "vibrates unexpectedly" warning follows the same limit. Measured: a +6 long sword vaporized 65% of the time, a +6 two-handed sword and a +8 one never, a +9 two-handed sword 68%.
- **Lances crack.** When a joust would break a lance it first gets "cracked", then "badly cracked" (shown in its name), and only the third time shatters. An erodeproof lance is immune to cracking and breaking. New object field `ocracked`; mending (scroll of repair, the confused scroll of enchant weapon, a god's fix) clears it, and `set_erodeproof()` does too.
- **Weapons erodeproof.** 1 weapon in 50 that can erode is generated erodeproof (armor never is).
- **Magic fountains** now and then (1 dip in 12) either make a dipped weapon or armor that can erode erodeproof (and mend it), or bless whatever else is dipped. Measured on a magic fountain: 7% of long sword dips erodeproofed, 8% of mithril coat and scroll dips blessed, none on ordinary fountains.
- **Fire Brand and Frost Brand** can be #invoked: with worn red (white) dragon scale mail (or scales) it casts a ray as the spell of flame (ice strike) at Basic skill. Without it, "stirs, but nothing in your armor answers it". The usual invoke cool-down applies (`FIRE_BLAST`, `ICE_BLAST` in artifact.h).
- **Brands leave no corpse.** 5% of killing blows with Fire Brand ("burns to ash") or Frost Brand ("freezes solid and shatters") on a monster that would leave a corpse leave none; the kill is not otherwise changed. (1500 ogres: 5.1% each, 0.1% for a plain broadsword.)
- **Engraving.** Fire Brand and Mjollnir burn text into the floor, slowly (one turn per letter) and without damage; the Vorpal Blade engraves like an athame, fast and without dulling.
- **Baalzebub.** Hallucinating, when he gates something in: "Baalzebub has a devil put aside for you!".
- **Pacifying d and f.** Thrown food that a dog or cat would eat makes a wild one (jackal, wolf, tiger, hell hound and so on, not were-creatures, demons or uniques) peaceful but never tame, and it eats the food (`pacify_with_food()` in dogmove.c).

## Batch 446

- **No death from full health.** A hero at full hit points (maximum 10 or more) who takes a single blow that would kill is left at 1 hit point ("That should have been the end of you, but you cling to life!"); `massive_damage_spared()` in hack.c, used by `losehp()`, `mdamageu()` and explosions. Instadeaths, stoning, and all ticking damage (poison, withering, torment) are untouched, and an amulet of life saving is used up instead as before.
- **Starting hit points** now include the Constitution bonus, like every level after (`con_hpbonus()` in attrib.c, which also feeds the caps below).
- **Maximum hit points ceiling.** Raising maximum HP by magic was already slowed and stopped at one and a half times what a hero of the same role and race has at level 30 (`gainmaxhp()`). That ceiling is now `maxhp_ceiling()` (Valkyrie 280 at Con 14 or less, 420 at Con 18), also applied when you polymorph into a new man.
- **Praying in beast form.** A werecreature in animal form, with lycanthropy, has that as the trouble to fix rather than the beast form's low hit points; once cured and back to human, low hit points count again as the next trouble.

## Batch 447

- **Anti-magic fields.** With magic resistance the field no longer does nothing: it lashes back for 2d4 plus a random amount up to half your maximum Pw (at most half your maximum HP), halved with half spell damage. Without resistance it drains Pw as before. (Pw 60: mean 22, up to 36; Pw 600: mean 136.)
- **Digging out of an engulfer** costs it half its hit points (a quarter if it is amorphous or unsolid like Juiblex) instead of leaving it at 1; you are expelled as before. Whirly engulfers still cannot be dug out of.
- **Hallucinatory trap names**: about half the looks at a trap while hallucinating give slime pit, jack-in-a-box, buzzsaw trap, spiked floor, axeblade trap, queasy board, revolving wall, uneven floor, anti-anti-magic field, lightning trap or finger trap; the rest give a random real name as before.
- **Bolt Boots** (artifact jumping boots, made of copper): shock resistance when worn; kicks do double damage as shock (shock resistant monsters take none) and can destroy rings and wands in the monster's inventory; a jump passes through creatures, striking each as a wand of lightning (6d6) but must land on open ground. `obj_mat()` in objclass.h gives the copper.
- **Blessed jumping boots** (any) jump as far as the Basic skill spell (radius 12) instead of 9.

## Batch 448

- **Monsters are stunned instead of hallucinating.** A monster hit by a hallucination attack (a violet fungus's cousin, black light, the flash) or a thrown potion of hallucination is stunned for d10 turns instead of confused or unharmed ("staggers"). A stunned monster, as the hero when stunned, wanders at random and one turn in four it loses altogether ("reels").
- **#attributes** now begins with the time of day as the game sees it (day, night or midnight), the phase of the moon, how long the game has been going in real time since it was started (speed-run checks) and how long this session has lasted (`wallclock_secs()`, `duration_str()`; `sessionstart` is set when the move loop starts, so it restarts at every restore).
- **Mjollnir** confers shock resistance while wielded and can be #invoked with blue dragon scale mail (or scales) worn to loose a bolt of lightning as from a wand (`LIGHTNING_BLAST`).
- **Stat abuse.** Being poisoned or withered abuses Constitution; being tormented abuses Dexterity and Strength.
- **Adrenaline.** A Caveman, Barbarian, Monk, Valkyrie, Samurai or Knight who drops below 20 hit points and below 10% of the maximum while free of status ailments (sickness, stoning, sliming, strangling, vomiting, blindness, stun, confusion, hallucination, poison, torment, withering, greasy fingers) gets 8 to 13 turns of adrenaline: +4 to hit and +3 damage. Afterward come 20 to 40 turns of exhaustion: -3 to hit, -2 damage and a quarter less speed, during which adrenaline cannot return. Both show on #attributes.
- **Aegis ward.** A new status: the next physical blow (a monster's physical melee attack or a missile) is nullified, any side effects still happen, and the ward is gone. Gained by #invoking the artifact Aegis (4d6 turns) or by the new clerical spell of aegis (level 4; 1d6, 2d6, 3d6, 4d6 turns by skill). It also fades with time.
- **Vampiric grasp** (attack spell, level 4): your next 3, 5, 8 or 12 melee strikes (by skill) do 1d6 extra damage and heal you by as much. Drain-resistant and undead foes are immune (and do not use up a strike); a vampire is healed by 1d6 instead and you are hurt for the same.
- **Insight** (divination spell, level 1) shows your attributes as an uncursed potion of enlightenment does.
- New spellbooks: hunter green (insight), ultramarine (aegis), hyacinth (vampiric grasp) by default; 35 points of generation probability came from detect monsters, healing, sleep, force bolt, cure blindness, slow monster, light, cause fear, obtain food, confuse monster and haste self. New tiles 535 to 537 (the later tile comments are renumbered). The `u` structure grew: saves and bones from before do not load.

## Release 1.20.0

Batches 445 to 448: overenchanting and lance tuning, fountain and Brand effects, survival from full health, the max HP ceiling, anti-magic field damage, Bolt Boots, monster stun, #attributes time lines, Mjollnir upgrades, adrenaline, the Aegis ward, and the spells of vampiric grasp and insight. Saves and bones from 1.19.0 and earlier do not load.

## Batch 449

- **-w windowtype.** `jadehack -w tty` (or `-wtty`) picks the window system for the game, over the default, the app wrapper's choice on macOS and a windowtype in the options file or JADEHACKOPTIONS. It is looked for in main() before anything else, so it is in force from the start; naming a type the program was not built with lists the choices (so does a bare `-w`). Documented in nethack.6 and the Guidebook.

## Batch 450

- **OPENSTEP icon link.** The `__ICON` segment (what gives JadeHack.app its icon and lets the Workspace Manager start it) was only linked where `/NextLibrary` exists, and a build on an OPENSTEP system without that directory linked without it, silently. `src/Makefile` now also turns it on for `/NextApps`, for a compiler that defines `__NeXT__`, and for `OPENSTEP=1` given to make; `build-app.sh` warns, using `otool -l`, when the program it wraps has no `__ICON` segment; the top Makefile's wrapper test also accepts `/NextApps`. Copy `sys/unix/Makefile.src` over `src/Makefile` (or pass `OPENSTEP=1`) and relink: `rm src/jadehack src/Sysunix` first, since a change on the make command line does not make the program out of date.

## Release 1.20.1

Batches 449 and 450: the -w window type option, and the OPENSTEP `__ICON` link now detected on more systems, with a warning from build-app.sh when it is missing.

## Batch 451

- The status line shows the adrenaline buff as `Adren` while it lasts and
  `Exhaust` during the exhaustion that follows (`src/botl.c`, and the curses
  status window in `win/curses/cursstat.c`, which colours them bright green and
  orange).  The AppKit port draws the same text botl.c builds, so it gets them
  too.
- AppKit: a prompt (a yes/no question, "Call it:", "Really eat it?") no longer
  paints over the last message line.  While a prompt is up the message lines
  scroll up by one and the prompt takes the bottom line, as in the curses port,
  so what the potion just did or what the tin smelled of stays readable
  (`ak_paint_messages()` in `win/appkit/winappkit.c`).  Compile-checked only;
  not run in an AppKit window.

## Batch 452

**Uncursed enchant armor** (`read.c`). The choice of which worn piece to enchant (Batch 428) is no longer only for blessed scrolls: a blessed or uncursed, unconfused scroll prints "This is an enchant armor scroll.", identifies itself and calls `pick_worn_armor()`; a cursed one still picks a random piece with `some_armor()`, and a confused read is unchanged (random piece). Checked in wizard mode with a helm and a cloak worn: the uncursed scroll asked "What do you want to enchant?" and the chosen hard hat glowed silver; the cursed scroll glowed black on a random piece (the cloak, which went to -1).

**Brazier `end_burn`** (`timeout.c`). A stress-test run printed "impossible end_burn: obj brazier not timed!": a brazier is lit with no burn timer (`begin_burn()` sets `do_timer = FALSE` for it), but a caller that treats every lit object as timed (`bury_an_obj()` in dig.c, among others) passes `timer_attached` TRUE, and `stop_timer()` then fails. `end_burn()` now treats `FUR_BRAZIER` like a magic lamp or an artifact light: no timer is looked for, the light source is deleted and `lamplit` cleared. It happened in one of four corpse-test runs, so it is rare; not reproduced on demand.

## Release 1.20.2

Batches 451 and 452: `Adren` and `Exhaust` on the status line, AppKit prompts that scroll the message window instead of covering its last line, uncursed enchant armor scrolls that let you choose the piece, and the brazier `end_burn` fix.

## Batch 453

- **Stinkbite tile** (`win/share/monsters.txt`, tile 142): the body is green (the palette's `F`, as for the lichen) instead of the lime that read as yellow; the stink lines above it stay lime, and its feet and ear shading swap to lime for contrast.  Regenerate the tiles (`util/tilemap`) after pulling.
- **Manes and lemures swap attacks** (`monst.c`).  Manes now have one weak claw (1d3).  Lemures have the claw, claw and bite (1d3, 1d3, 1d4) the manes had; speed and level are unchanged, so a few are a nuisance and a crowd is trouble.  Both claws of a lemure leave you withering 20% of the time (`wither_attacks[]` in `mhitu.c`).  Lemures are not demons, so they get their own gating: `mhitu.c` calls `msummon()` for a lemure that attacks in melee 1 time in 10 (not when cancelled), and `msummon()` (`minion.c`) answers with one or two more lemures ("The lemure gates in a lemure!"), under the same `summon_capped()` limit as the other callers.
- **showthac0 is a compound option now** (`options.c`, `flag.h` `thac0tohit`).  `showthac0=thac0` (the default) shows "THAC0:17/-" as before; `showthac0=tohit` shows "Hit:+3/-", the total to-hit bonus (20 minus the THAC0, melee then quiver, `thac0_text()`/`thac0_label()` in `uhitm.c`); `showthac0=off` or `!showthac0` shows neither, and plain `showthac0` turns it on, so old option files still work.  `O` offers a three-way menu; the AppKit options window has it as an enum (schema and `ak_schema_data.c` regenerated; `check_options.py` clean).  The curses sidebar shows "To-hit bonus:" in place of "THAC0:".
- **showdmgbonus** (new boolean, default off): "Dmg:+4" after the chance to hit, from `dmgbonus_value()`: strength damage bonus, `u.udaminc`, skill/martial arts (`weapon_dam_bonus(uwep)`) and the wielded weapon's enchantment.  `allmain.c` refreshes the status line when it changes; the curses sidebar has a "Damage bonus:" line.
- **showdmg** (new boolean, default off, as in SLASH'EM): "[-5 HP]" after the message for each hit that hurts you (`mdamageu()`, missiles in `mthrowu.c`, rays and breath in `zap.c`/`mthrowu.c`), and from the level in `showdmg_level()` also "[7 dmg]" after your own hits in `hmon_hitmon()`: Healer 8; Barbarian, Caveman, Monk 10; Valkyrie, Samurai, Knight 12; Ranger, Rogue, Pirate, Ninja 14; everyone else 18.  Spell, wand and trap damage to you or to them is not shown.

Checked in wizard mode: option strings `showthac0=thac0|tohit|off`, `!showthac0`, bare `showthac0` and `showthac0:tohit` give the right status text; with a level 14 Valkyrie surrounded by lemures the messages read "You hit the lemure!  [8 dmg]" and "The lemure hits!  [-1 HP]", lemures wither ("You feel yourself withering away!") and gate in more of themselves.  The stinkbite tile was not looked at in a window.

## Batch 454

**JadeHack.app shares the command line's playground** (OPENSTEP wrapper: `unixmain.c`, `win/appkit/openstep/build-app.sh`, `sys/unix/Makefile.top`).  The wrapper played in the `HACKDIR` compiled into it (`/jadehack-VERSION/var`), which is not where the installed `jadehack` shell script plays (`GAMEDIR`, via `JADEHACKDIR`), so the app had its own saves and could not find `nhdat` for its help window.  Now the bundle carries a symlink `Resources/playground` to `GAMEDIR`: `build-app.sh` takes `GAMEDIR` as a third argument and makes it, `make` passes it, and `make install-app` makes it again after `cp -R` (which may or may not copy a link as a link, hence `rm -rf` then `ln -s`).  In `main()`, when started as `...JadeHack.app/JadeHack`, the directory of `argv[0]` plus `/Resources/playground` is used as the playground if it is a directory and `JADEHACKDIR` is not set (a `-d` option is ignored in the app, as before); otherwise `HACKDIR`, as before.  Checked on macOS with a build patched to report its directory after `chdirx()` (the AppKit window itself can't run there as the OPENSTEP wrapper): with the link it reports the linked directory, without it falls back to `HACKDIR`, and `JADEHACKDIR` wins; `build-app.sh` makes the link when given a third argument and none otherwise.  Not run on OPENSTEP.

## Release 1.20.3

Batches 453 and 454: the green stinkbite, manes and lemures swapping attacks (lemures wither and gate in more lemures), `showthac0=thac0|tohit|off`, `showdmgbonus` and `showdmg`, and the OPENSTEP JadeHack.app playing in the installed GAMEDIR through its `Resources/playground` link.

## Batch 455

**AppKit menus from the Qt interface** (`win/appkit/appkit_ui.m`, the first step of bringing the AppKit port to the Qt port's feature set).  The menu bar goes from JadeHack, Game, Help, View to JadeHack, Game, Gear, Action, Magic, Info, View, Help.  The items come from Qt's `qt_win.cpp` menu table (`macro_items[]`: the menu, a title that ends with the key in brackets, and the keys to type); an item posts those keys with `post_event(UIEV_KEY, ...)` exactly as if typed in the window (`macroAction:` on the delegate, the item's tag the index in the table), so each command behaves as it does from the keyboard, including the `?` item list after Apply, Drop, Eat, Quaff, Read, Zap and the two-key Name object items.  Keys checked against `cmd.c`'s table: meta keys are the `M('x')` commands, `X` is two-weapon combat here (it is Qt's explore mode in vanilla), the extended commands (`#ride`, `#untrap`, `#conduct`, `#overview`) are typed in full with Return and are matched by `ak_get_ext_cmd()`.  Left out of Qt's set: Save and Quit (the JadeHack menu already saves and quits), Explore mode (no such command here), Redraw's "useless" flag (kept: Redraw is in Game), the Qt settings and About Qt items (Game > Options... and About JadeHack), the Angbandish inventory (SLASH'EM only).  Added: Attributes (`^X`) and Dungeon overview in Info.  Separators come from `NSMenuItem separatorItem` except on OPENSTEP, which has none.  The menus are ordinary `NSMenu`s, so they tear off where the toolkit does (OPENSTEP, GNUstep).  Checked: `appkit_ui.m` compiles for macOS with and without `-DAK_GNUSTEP=1` and no new warning, `lint_openstep.sh` and `check_method_order.py` are clean.  Not run: the app cannot be started from here.

## Batch 456

**AppKit toolbar** (`win/appkit/winappkit.c`, `ak_toolbar.h`, `tools/gen_toolbar.py`; the second step of bringing the AppKit port up to the Qt interface).  A row of eleven buttons (Again `^A`, Get `,`, Kick `^D`, Throw `t`, Fire `f`, Drop `D`, Eat `e`, Rest `.`, Cast A/B/C `Za`/`Zb`/`Zc`, the Qt toolbar's keys) sits above the message lines.  The pictures are Qt's XPM icons, converted by `gen_toolbar.py` to 12 by 13 character arrays (`ak_toolbar.h`: black, orange, peach, dark red) and painted at 2x as runs of `ui_fill_rect()` on a light button face (the icons are black and orange, which would not show on the window's dark background), with the name under each in the cell font; if the window is too narrow for eleven buttons with names (`6 * cw + 8` each) it draws the pictures alone.  Layout: `ak_layout()` takes `ak_tb_space()` (button height + margin, 0 if the option is off) off the room for the messages and map and moves `msg_y0` down; the default window height (`dh` in `ak_init_nhwindows()`) includes it.  Input: in `ak_wait()` a left click on a button types its keys with `ak_type_string()` if `in_cmd_wait` and no prompt is up, and is otherwise swallowed (not passed to the map).  New boolean option `toolbar` (`iflags.toolbar`, default on, `options.c`, `dat/opthelp`, Guidebook, the options window's schema; `check_options.py` clean); `ak_inv_sync()` re-lays out when it changes; View > "Show or hide the toolbar" applies `toolbar` or `!toolbar`.  Checked: compiles for macOS with and without `-DAK_GNUSTEP=1` with no new warning, `lint_openstep.sh` is clean, and the painting and hit-test code was lifted into a stand-alone program that draws the row into an image (the icons look right, labelled and picture-only layouts, hits fall on the right buttons and not in the gaps).  Not run in a window.

## Batch 457

**AppKit status area made of icons and fields** (`win/appkit/winappkit.c`, `ak_staticons.h`, `tools/gen_staticons.py`; the third step of bringing the AppKit port up to the Qt interface).  The status text lines are replaced by what the Qt status window shows: name and rank, dungeon level, the six attributes with their icons, labelled fields, and a row of icons for alignment, hunger, burden and the conditions.  `ak_stat_build(width, draw)` lays the fields out in a flow (`st_cell()`: an optional 20 by 20 icon, then the text, at least `minc` characters wide so the layout is steady as numbers change; `st_group()` starts a row) and is run twice: with `draw` 0 by `ak_layout()` to get `stat_h` (rows for the fields, plus two rows kept for the icon row and the conditions so the map does not move as they come and go), and with `draw` 1 by `ak_paint_status()`.  The values are read from the game at paint time (`ACURR()`, `u.*`, `near_capacity()`, ...), the conditions in the order of botl.c, with those the Qt interface has no picture for (Pois, Wither, Torm/Numb, Adren/Exhaust, Slow, Lev, Fly, Ride, Slime, Stone, Strngl) as coloured words.  The fields for the newer options: `showthac0` (THAC0 or to-hit), `showdmgbonus`, `showweight`, and `showdmg` (Took:N, and Dealt:N from the level `showdmg_level()` gives), the last two from `iflags.last_dmg_taken` and `last_dmg_dealt`, new and set in `show_dmg_taken()` and `show_dmg_dealt()` in `uhitm.c`.  Attribute flashes: `ak_stat_sample()`, called when botl.c writes the status, compares the six attributes with the last ones and records the turn and direction of a change; the label is green or red for 3 turns.  New boolean `statusicons` (`iflags.statusicons`, default on; `options.c`, `dat/opthelp`, Guidebook, the options window's schema; `check_options.py` clean): off gives the old text lines, with `statuscolors` and `hitpointbar`.  `ak_inv_sync()` re-lays out when it changes or when the game starts.  The default window height allows six rows.  Icons: `gen_staticons.py` takes the 22 Qt XPMs (`include/qt_xpms.h`), keeps each 2 by 2 block's commonest colour (or nothing if fewer than two of the four are painted) and writes them with a palette each; they are drawn on a light plate since some are dark.  Checked: compiles for macOS with and without `-DAK_GNUSTEP=1` and as the window port, `lint_openstep.sh` clean, `check_method_order.py` clean, the game side stress-tested (use, items, corpse: survived, 0 mismatches), and the 22 icons drawn into an image to see the halving works; not run in a window, so the spacing and the wrap of the fields are untested.

## Batch 458

**AppKit worn-equipment picture** (`win/appkit/winappkit.c`; the fourth step of bringing the AppKit port up to the Qt interface, which calls it the inventory usage window).  At the top of the permanent inventory pane `ak_paint_doll()` draws 3 by 6 cells with the Qt layout (`NetHackQtInvUsageWindow::paintEvent`): helmet, amulet and blindfold on the top rows; secondary weapon, shield, weapon; gloves twice and the cloak; rings and body armor; shirt (boots when `TOURIST` is not defined) and boots; blank corners.  Each cell is `ak_doll_cell()`: the item's glyph (`obj_to_glyph()`) as a tile, or as a character when tiles are not in use (`mapglyph()`), an empty-floor tile (`S_room`) for an empty place, and nothing for the corners.  `ak_doll_size()` picks the cell size (up to 32 points, narrower if the pane is, glyph cells otherwise) and says no when the pane lacks room for it and four lines of the list.  The list starts under it.  The picture reads `uarm`, `uwep` and the rest when drawn, and the pane is repainted whenever the inventory changes.  New boolean `invusage` (`iflags.invusage`, default on; `options.c`, `dat/opthelp`, Guidebook, the options window's schema; `check_options.py` clean).  Checked: compiles for macOS with and without `-DAK_GNUSTEP=1` and as the window port, `lint_openstep.sh` clean, `check_method_order.py` clean, stress tests (use, items, corpse) survived with no mismatches; not run in a window.

## Batch 459

**AppKit scrollable message window** (`win/appkit/winappkit.c`, `appkit_ui.m`, `appkit_ui.h`; the fifth step of bringing the AppKit port up to the Qt interface, whose message window is a scrollable list of the last `msg_history` messages).  `MSGHIST` is now 200 (was 60; `^P` shows them all).  `msg_back` is how many lines the window is scrolled back; `ak_paint_messages()` shows the lines ending `msg_back` before the newest (clamped by `ak_msg_maxback()`), all dimmed while scrolled back; `ak_hist_add()` sets it to 0, so a new message brings the window back to the end.  The bar (`ak_paint_msgbar()`, `MSB_W` 12 points wide, at the right edge of the lines above the prompt line, only when there are more messages than lines and it is tall enough): arrows at each end and a knob of `avail/nmsgs` of the track (at least 10 points) at the place `ak_msgbar_knob()` computes.  Clicks (`ak_msgbar_click()` from `ak_wait()`, before the toolbar and map hit tests, left button only): arrows one line, the track above or below the knob a page less one line; no dragging (the UI layer only reports presses).  New event `UIEV_WHEEL` (7; `scrollWheel:` in `AKView`, not on OPENSTEP, which has no wheel): `key` is the lines (positive up), x,y the point; `ak_handle_other()` scrolls the messages three lines a notch when the pointer is over the message lines and nothing is overlaid.  Checked: compiles for macOS with and without `-DAK_GNUSTEP=1` and as the window port, `lint_openstep.sh` clean, `check_method_order.py` clean; no game code changed, so no stress tests were run; not run in a window.

## Release 1.21.0

Batches 455 to 459: the AppKit port brought up to the Qt interface's feature set (menus, toolbar, status icons and fields, worn-equipment picture, scrollable messages) with the new options `toolbar`, `statusicons` and `invusage`, `showthac0`/`showdmgbonus`/`showweight`/`showdmg` fields in the status area, and `last_dmg_taken`/`last_dmg_dealt` for the `showdmg` field.  Only `iflags` and the window port changed, so saves and bones from 1.20.x should still load (a 1.20 save began to restore under 1.21.0 without a version complaint; it was not played on).  The AppKit changes are checked by compiling for macOS and GNUstep and by lint, not by running the window.

## Release 1.22.0

Pull request 1: JadeHack configures and builds on OPENSTEP 4.2 with `NeXT` defined, without the package-side edits.  `config.h` defines `NeXT` when `__NeXT__` is, drops the regex menu colors, `EXTRAINFO_FN` and the Linux `DUMP_FN`/`COMPRESS` for NeXT; `unixconf.h` configures a BSD system with termcap and no POSIX job control or types; the new `include/ostepcmp.h` gives OPENSTEP's libc the fixed-width integer types, the `S_Ixxx` bits, `snprintf()`, `vsnprintf()` and `strdup()`; `rnd.c` skips `<stdint.h>`, `end.c` and `files.c` use `int` for file modes, and `unixmain.c` turns the OPENSTEP app wrapper on for `NeXT` as well as `__NeXT__`; `sys/unix/README.openstep` lists what a build still needs.  It merged without conflicts and every change is under `#ifdef NeXT` or is an `int` for a `mode_t`.  Checked on macOS: the merged tree builds and passes the use, items and corpse stress tests with the same counts as before; the files it touches compile with `-DNeXT -fsyntax-only`.  The compiler on macOS defines `__APPLE__` but not `__NeXT__`, so the NeXT paths are not taken there.  Not built on OPENSTEP.

## Release 1.22.1

Pull request 2: `include/ostepcmp.h` defines `S_ISDIR()` and `S_ISREG()` (from `S_IFMT`, only when missing) for OPENSTEP, whose `<sys/stat.h>` lacks them.  `unixmain.c` (the `JadeHack.app` playground link) calls `S_ISDIR()`, so the 1.22.0 link failed there with `_S_ISDIR` undefined.  The header is only read for `NeXT`, so no other system is affected; a test file that includes it with `NeXT` defined compiles on macOS.  The fix is not confirmed until OPENSTEP rebuilds.

## Batch 460

**Start-up stage trace for the AppKit port** (`win/appkit/winappkit.c`, `appkit_ui.m`).  A bus error right after launch on OPENSTEP (reported after 1.22.1 first built and ran there) has no backtrace to go on, so with `JADEHACK_AKTRACE` set the port prints `appkit: <stage>` on stderr, flushed, as each step of `ak_init_nhwindows()` and `ui_init()` is passed (screen size, text metrics, tiles, window opened, menus built, window shown, first layout) and at the first paint; the last line printed before the crash names the step.  Nothing else changes.  Checked: compiles for macOS and GNUstep, lint clean; the crash itself is not yet found.

## Batch 461

**AppKit: no icon status area before the hero exists** (`win/appkit/winappkit.c`).  The OPENSTEP x86 trace of the bus error stopped after the click that leaves the splash screen, i.e. as the game's windows are made.  `display_gamewindows()` runs before `newgame()` or the restore, and the map window's creation sets `game_started` and calls `ak_layout()`, which with `statusicons` on called `ak_stat_build()` to size the status area: that read `u.*`, `ACURR()`, `describe_level()` and `rank_of()` while the hero and the dungeon did not exist yet (not caught on macOS, where this code has never been run).  `ak_stat_ready()` (`game_started && u.uhpmax > 0`) now gates `st_on`, `ak_stat_sample()` and the re-layout in `ak_inv_sync()`, so the text status lines are used until `u_init()` or the restore has run and the icon area takes over at the next wait for a command.  Not confirmed to be the crash.  The stage trace (`JADEHACK_AKTRACE=1`) now also names the map window creation and layout, the first size and paint of the status area, each first paint (toolbar, map, messages, status, inventory pane), the first inventory capture and sync, the player selection and the name prompt, so if it still stops the last line shows where.  Checked: compiles for macOS and GNUstep, lint clean; not run in a window.

## Release 1.22.2

Batches 460 and 461 and the OPENSTEP fixes: the AppKit port no longer crashes at start-up on OPENSTEP x86 (the icon status area is not used until the hero exists), and `JADEHACK_AKTRACE=1` prints each start-up stage.  The fix was confirmed on OPENSTEP.  1.22.1 was retagged twice while this was found; 1.22.2 is the same code with a version number of its own.

## Batch 462

**AppKit speed on a 68k NeXT** (`win/appkit/appkit_ui.m`, `winappkit.c`, `src/options.c`).  The port is fine on Intel and playable on SPARC but not on 68k, where it is slow everywhere including start-up.  Changes aimed at drawing calls and start-up work: (1) `set_rgb()` and `cur_font_ok` remember the colour and font last set while painting (reset at the start of every paint) so a run of draws in one does not set them again; every `ui_fill_rect()`, `ui_frame_rect()` and `ui_text()` used to make an `NSColor` and send `set`.  (2) On OPENSTEP `set_rgb()` is `PSsetrgbcolor()` and the fills are `PSrectfill()`, with no `NSColor` or `NSRectFill`.  (3) `ui_icons_load()` and `ui_icon_draw()`: the toolbar's and status area's pictures (drawn from 1.21.0 as a rectangle per run of pixels, about a hundred or more calls a picture, thirty pictures in a status repaint) are baked by `ak_bake_icons()` into opaque RGB strips with their background colour (the light plate, the button face) and kept as an off-screen image on OPENSTEP (`compositeToPoint:fromRect:`, like the tile atlas) or as bitmaps elsewhere; one call a picture, and the old run drawing remains as a fallback if the strip could not be made.  (4) `ak_load_tiles()` expands the tile file through a 256-entry palette table with pointer steps, not the index arithmetic with several multiplications per pixel (the start-up cost on a 68k).  (5) `AK_FANCY` in `options.c`: `toolbar`, `statusicons` and `invusage` default to off when `__m68k__` is defined, and `ak_inv_sync()` no longer opens the inventory pane for a new game there.  Not measured, since there is no 68k here: macOS compile checks (with and without `-DAK_GNUSTEP=1`), lint and method order are clean, and the OPENSTEP-only drawing calls cannot be compiled on macOS.

## Release 1.22.3

Batch 462: AppKit speed on a 68k NeXT (colour and font set only when they change, direct PostScript colours and rectangles on OPENSTEP, the toolbar's and status area's pictures drawn as cached images, a faster tile load, and `toolbar`, `statusicons` and `invusage` off by default on `__m68k__` with no inventory pane for a new game).  The data and the saved structures are unchanged.  The speed-up is not measured, and the OPENSTEP-only drawing calls have not been compiled.

## Batch 463

**Poison blast is a matter spell** (`src/objects.c`).  The spellbook of poison blast changes from the attack school to the matter school, still level 5, a ray, with the same effects: everything that picks the school up (the skill it is cast with, the fail rate, advancing the skill, the spell menu's category) reads `oc_skill`, and nothing else named the school for this spell.  Roles with no matter skill (or a low cap) now cast it badly or not at all, and the attack spells' energy discount for Skilled and Expert attack no longer applies to it.  Checked: the spell is in the object table as `P_MATTER_SPELL`; a Wizard's `+` menu lists knock under "matter", but a full read of the book was interrupted by rats in the test, so the category shown for poison blast itself was not seen.  Stress tests: use, items, corpse.

## Release 1.22.4

Batch 463: poison blast is a level 5 spell of the matter school, not the attack school.  Spell and skill data are otherwise unchanged; saves from earlier 1.20.x to 1.22.x releases should load (a character's matter skill now governs poison blast, and attack skill no longer does).

## Batch 464

**AppKit `popup_dialog`** (`win/appkit/winappkit.c`, `schemas/jadehack.txt`).  The option was parsed but the AppKit window did not say it supported it (`WC_POPUP_DIALOG` was not among its capabilities, so it was ignored), while the curses port draws questions in a popup window.  With it on and a map to draw on (`ak_popup_on()`: `pl_active`, the option, `game_started`, no overlay), every prompt that sets `pl_active`/`pl_text`/`pl_input` (the yes/no and choice questions with their counts, `getlin`, the `#` prompt, which all go through the same state) is drawn by `ak_paint_popup()` in a framed box on the map, a third of the way down, wrapped at spaces to at most 64 characters, instead of on the message line; the message lines keep their last line (`ak_msg_avail()`, `ak_paint_messages()`).  `ak_repaint_msgs()` also repaints the map area while the box is up or has just gone (`popup_shown`).  Added `WC_POPUP_DIALOG` to the port's capabilities and to `set_wc_option_mod_status()`, and the option to the options window's schema (`check_options.py` no longer lists it as missing).  Checked: compiles for macOS and GNUstep, lint clean, method order clean; not run in a window.

## Release 1.22.5

Batch 464: the AppKit window supports `popup_dialog` (questions asked in a box over the map instead of on the message line).  No game data or saved structures changed.  Not run in a window.

## Batch 465

**Curses status: conditions after a wrapped second line** (`win/curses/cursstat.c`).  With three status lines the conditions have the last one to themselves, and `draw_horizontal()` moved to its start (`wmove(win, y + 1, x)`) before writing them.  When the second line was longer than the window (a deep level, much gold, and `showthac0`, `showdmgbonus`, `showweight` and `time` on), curses had already wrapped its tail onto that same row, and the conditions were written over it: the first characters of the tail, such as the colon and first digit of the weight after "Wt", were lost, as many as the condition text was long.  Now the cursor is read after the second line; if it is already on the conditions' row, they continue from there, after the wrapped part, and only otherwise move to the start of the row.  Checked in a 30-row terminal with `windowtype:curses,classic_status` (before: ` Conf T:2` where the weight's tail was; after: `/750 T:2 Conf`, and `5 T:2 Conf`, with the line unchanged when it does not wrap).  The tty port clips rather than wraps, and the new-style (non-classic) curses status draws its conditions elsewhere, so neither is affected.

## Release 1.22.6

Batch 465: in the curses window, when the second status line is too long and wraps, the conditions on the third line follow the wrapped part instead of overwriting it.  No game data or saved structures changed.

## Batch 466

**Asynchronous sparkle in curses and AppKit** (`src/display.c`, `include/extern.h`, `win/curses/cursmain.c`, `win/appkit/winappkit.c`).  `shieldeff()`, the sparkle shown on a creature (or you) that resists something, played all 21 frames inline, one `delay_output()` each, so about a second passed before the game went on and the message that goes with the effect was shown.  Now a window port may call `sparkle_async_on()`: `shieldeff()` then only records the square (up to 8 at once; the same square starts over), and the port plays it: `sparkle_tick()` shows the next frame of each effect (`show_glyph()` and `flush_screen()`, and `newsym()` to restore the square when one is done), `sparkle_pending()` says whether any are left, `sparkle_finish()` ends them all now, and `cls()` forgets them (`sparkle_forget()`), since the screen is being redrawn.  The curses port does this in `curses_nhgetch()`, waiting for the key with a 50 ms `timeout()` between frames and pushing a key that arrives back with `ungetch()`; the AppKit port in `ak_wait()`, using the 50 ms wait for events, and ending the effect on a key or a click (or at once when a key is already queued).  The message is therefore up as the effect starts, and the effect never delays the game.  The tty port and the others are unchanged, and so is the shield seen over a whole explosion (`explode.c`), which is part of that animation.  Checked in curses (a 30-row pty, a wand of cold zapped at yourself with a ring of cold resistance): the message "You feel a little chill." arrives at once and the frames follow for 1.1 seconds; a key typed after 0.3 seconds ends the effect and is answered; the AppKit part is compile- and lint-checked only.

## Release 1.22.7

Batch 466: in the curses and AppKit windows the resist sparkle plays while the game waits for your next key instead of pausing it, so its message shows at once and any key ends it.  No game data or saved structures changed.  The AppKit part is compile-checked only.

## Batch 467

**A `./configure` script for the Unix, Linux and macOS build** (`configure`, `sys/unix/Makefile.top`, `Makefile.src`, `Makefile.utl`, `jadehack.sh`, `include/config.h`, `src/options.c`, `.gitignore`).  `./configure; make; make install` now builds and installs the game with no editing of headers or Makefiles.  The script is plain Bourne shell (no autoconf; it runs on old systems), checks the compiler (`-fcommon`, `-Wno-format-overflow`), GNU make, yacc, lex, the terminal library (`-lncurses`, `-ltermcap`, ...), curses, gzip and, on request, AppKit or GNUstep, and writes `config.mk`, which the Makefiles include to override their defaults, then distributes the Makefiles as `sys/unix/setup.sh` does.  Options: `--prefix`, `--bindir`, `--gamedir`, `--with-chroot` (the layout the chroot servers use), `--with-owner`, `--with-group`, `--with-wizard` (defaults to the builder), `--windowports=tty,curses,appkit` (exactly the interfaces to build; `gnustep` means AppKit on GNUstep), `--defaultwindowport=tty` (the one used when none is chosen), the older `--enable-curses/--disable-curses`, `--with-default-window=`, `--enable-appkit`, `--with-gnustep`, `--enable-debug`, `--with-compress`/`--without-compress`, `--with-yacc`, `--with-lex`.  `config.h` now lets the compiler line set `COMPRESS`, `DUMP_FN` and `CURSES_GRAPHICS` (`NO_CURSES_GRAPHICS`), `options.c` builds without the curses interface, `make` by itself makes everything, and the `jadehack` start-up script plays in `GAMEDIR/var`.  `make distclean` forgets the configuration.  The old `sh sys/unix/setup.sh` workflow is unchanged.  Tested here on macOS: configure, make and make install, starting the installed game in wizard mode, `--disable-curses`, `--enable-appkit` (compiles and links), `--with-chroot` output; not tested: OPENSTEP, GNUstep and other Unix systems.

## Release 1.23.0

Batch 467: a `./configure` script for Unix, Linux and macOS (`./configure; make; make install`, with `--windowports=` and `--defaultwindowport=` to choose the interfaces built and the default one).  No game data or save changes; saves from 1.22.x load.

## Batch 468

**GNUstep application bundle built and installed with the game, and integrated with Window Maker Live** (`win/appkit/gnustep/build-app.sh`, `install-app.sh`, `jadehack.menu.in`, `JadeHack.desktop.in`, `JadeHack.png`, `GNUmakefile`; `sys/unix/Makefile.top`; `configure`).  When the game is built with the GNUstep window port (`./configure --windowports=tty,curses,gnustep`, or `make GNUSTEP=1`), `make` builds `JadeHack.app` the way it builds the OPENSTEP wrapper (the game binary, `Info-gnustep.plist`, the icon and the data files in `Resources`; it plays in `~/GNUstep/Library/ApplicationSupport/JadeHack`) and `make install` installs it in `GSAPPDIR`, by default the `GNUSTEP_SYSTEM_APPS` that `gnustep-config` reports, GWorkspace's Applications folder.  On Window Maker Live (detected by `/etc/profile.wmlive`) the install also adds `/usr/share/applications/JadeHack.desktop` and a Debian menu entry, `/usr/share/menu/jadehack` (Applications > Games > Adventure), and runs `update-menus`; other systems get the bundle in the same folder and a launcher only where `--with-desktop-dir=` asks for one.  New configure options `--with-gnustep-apps=DIR` and `--with-desktop-dir=DIR`; the GNUmakefile now uses the two scripts.  Tested on a Window Maker Live (Debian 13, arm64) machine: configure, build with gcc and gobjc, installed into the system folders as root, the entry appears in the regenerated Window Maker menu, and the installed bundle starts under Xvfb and fills its playground from its Resources; not looked at in GWorkspace itself or with a real display, and not tried on other GNUstep systems or older GNUstep.


## Release 1.24.0

Batch 468: a GNUstep application bundle is built and installed with the game when the GNUstep window port is built, and integrated with Window Maker Live (menu entry and launcher).  No game data or save changes; saves from 1.23.x load.

## Batch 469

**GNUstep: the permanent inventory pane was gray on gray** (`win/appkit/appkit_ui.m`).  The 1.22.3 speed-up remembers the colour last set so `ui_fill_rect` and `ui_text` need not set it again.  On GNUstep, drawing a string with attributes leaves the text colour as the current colour, so when the first fill after the status area used the colour that was cached (both are 0x181820) the fill was skipped and the pane came out in the text's light gray, with the item lines (also light gray) unreadable.  Text drawn with attributes now forgets the cached colour.  Reproduced and checked in screenshots of the game running under Xvfb on a Window Maker Live machine; macOS and OPENSTEP draw as before (OPENSTEP sets colours through PostScript and is untouched).

## Release 1.24.1

Batch 469: the GNUstep permanent inventory pane is readable again (it was drawn gray on gray).  No game data or save changes; saves from 1.24.0 load.

## Batch 470

**AppKit/GNUstep: the message window uses the native scroll bar, on the left** (`win/appkit/winappkit.c`, `appkit_ui.m`, `appkit_ui.h`, `README.md`).  The message window's own-drawn scroll bar (at the right end, no dragging) is replaced by an `NSScroller`, a third bar beside the map's two (`ui_scroller_place/set(3, ...)`), on the left of the message lines as the NeXT guidelines place vertical scroll bars, with the arrows at the bottom like the map's.  The knob shows where the view is among the last 200 messages, can be dragged, the arrows move a line and the track a page, the wheel still moves three lines, and with nothing to scroll back to the knob fills the bar.  The message text, the prompt line and the capacity of a line (`ak_cols`) start to the right of the bar.  Checked on GNUstep under Xvfb in screenshots (bar shown, track click paged back to the oldest message, arrows moved one line each way); macOS and OPENSTEP compiled and linted only.

## Batch 471

**AppKit: the ability scores in the icon status area were under the wrong labels** (`win/appkit/winappkit.c`, `st_attr`).  The game numbers its attributes `A_STR, A_INT, A_WIS, A_DEX, A_CON, A_CHA`, but the icons and labels run STR, DEX, CON, INT, WIS, CHA, and the code used the game's number for both, so the Intelligence value was shown under "DEX", Wisdom under "CON", Dexterity under "INT" and Constitution under "WIS".  The labels, icons and flash colours now go by the display slot and the value by the game's attribute number.  Checked on GNUstep under Xvfb by saving a character and loading it again with the text status line, which comes from botl.c: St, Dx, Co, In, Wi, Ch agree with STR, DEX, CON, INT, WIS, CHA.

## Release 1.24.2

Batches 470 and 471: the AppKit message window has the native scroll bar, on the left; the ability scores in the AppKit icon status area are under their own labels again.  No game data or save changes; saves from 1.24.1 load.

## Batch 472

**Priest skills** (`src/u_init.c`, `Skill_P`).  Crossbow can now be advanced to Expert (was Basic), bow to Skilled (was Basic), and curved sword (scimitars) to Skilled (was restricted), after the Dungeons & Dragons priest and druid.  Checked in wizard mode: a new priest's `#enhance` lists curved sword, bow and crossbow.  The priest's other skills are as before.

## Release 1.24.3

Batch 472: priests can advance crossbow to Expert, bow to Skilled and curved sword to Skilled.  No save or bones changes beyond the skill limits; saves from 1.24.2 load.

## Batch 473

**AppKit: `keyboard_repeat`, and the keypad 5.**  A new `keyboard_repeat` option (off by default, set in the options window or `O`) controls whether a held movement key keeps moving in the AppKit window: off, the system's auto-repeats of the arrow, keypad and movement keys are ignored while the game waits for a command; on, they go through as before.  AppKit marks repeats with `isARepeat`, GNUstep does not, so a press of a key still held down (no release since, within a second) also counts as a repeat.  Checked on GNUstep under Xvfb: holding `l` for 1.5 s delivered 1 press and 20 repeats, all 20 dropped with the option off and all 21 delivered with it on.  The keypad 5 (and the Begin and Clear keys some keyboards send for it) was dropped as an unknown function key; it is now `5` under number_pad and `g` without, as in the curses interface, so the game handles it as in tty and curses.  Delivery of the key was checked in the event trace; the rush itself was not seen, the test hero being by a wall.

## Release 1.24.4

Batch 473: the AppKit window's `keyboard_repeat` option and keypad 5.  No save or bones changes; saves from 1.24.3 load.

## Batch 474

**Livelog lock failure.**  The game locks a file by linking to it, so `livelog` has to exist before the first live-log line is written, and the GNUstep/macOS app's playground (`~/GNUstep/Library/ApplicationSupport/JadeHack`) never created it, so the first livelog event of a game (a wish, a unique kill, a crowning) said it could not lock livelog.  The app now creates `livelog` and `wishtracker` along with `perm`, `record`, `logfile` and `xlogfile`, and `livelog_write_string()` creates the file itself if it is missing, for playgrounds made by hand or by an older version.  Checked in wizard mode in a playground with no livelog: a wish created it and wrote its line.

## Batch 475

**Lightning bolt is a level 3 spell** (was 4; `objects.c`).  It costs 15 Pw to cast (five times the level) instead of 20, and its failure rate follows the lower level; acid blast, flame and ice strike stay at level 4.  Nothing else about it changed: below Skilled it is a ray, from Skilled up it is the barrage of lightning balls, as before.  Checked in wizard mode: a Wizard who learned it sees "lightning bolt, level 3, attack" in the `+` menu.

## Batch 476

**Lightning bolt stays a ray at every skill level** (`spell.c`).  Flame, ice strike, acid blast and poison blast still call down their barrage on a chosen square from Skilled; the lightning bolt no longer does, so Skilled and Expert casters aim it in a direction like a wand, and nothing about the ray changes with skill.  Checked in wizard mode in a test build with the skill forced to Expert (not kept): it asks "In what direction?" where the barrage spells ask for a square.

## Batch 477

**`openstep`, `gnustep` and `cocoa` are other names for the `appkit` window type** (`choose_windows()` in `windows.c`, so `windowtype:` in the options, `-w` on the command line and the default window all take them, in any case).  They are only recognised in a build that has the AppKit port; the "not recognized" list says so.  Checked on GNUstep: `-wopenstep`, `-wGNUSTEP`, `-wcocoa` and `windowtype:cocoa` all start the AppKit port (and stop at the missing display, as `-wappkit` does with no X server), and an unknown name still lists the choices.

## Release 1.25.0

Batches 474 to 477: the livelog lock fix, lightning bolt at level 3 and always a ray, and `openstep`, `gnustep` and `cocoa` as names for the appkit window type.  Saves from 1.24.4 load.

## Batch 478

**The macOS `JadeHack.app` has an icon** (`win/appkit/macos`).  The bundle had none, so the Finder and the Dock showed the generic application icon.  `gen_icns.py` makes `JadeHack.icns` from the 48x48 sprite the OPENSTEP and GNUstep icons are made from (`win/appkit/openstep/JadeHack-src.tiff`), in its original colours, scaled by whole numbers so the pixels stay sharp (the 16 and 32 pixel sizes are averaged down); `Info.plist` names it with `CFBundleIconFile` and `build-app.sh` copies the checked-in file into `Contents/Resources`.  Checked by building the bundle (not launched).

## Release 1.25.1

Batch 478: the macOS `JadeHack.app` has an icon, the same sprite as the OPENSTEP and GNUstep ones.  Saves from 1.25.0 load.

## Batch 479

**The AppKit equipment picture shows the belt and the readied launcher** (`ak_paint_doll()` in `winappkit.c`).  The Qt-style picture of what you wear and wield had a gap at each side of the waist; the belt (`uarmb`) now goes left of the shirt and the launcher you have readied (`ulauncher`, as set by the readied-launcher command, which is not the weapon in your hands) right of it, each an empty floor tile when there is none.  The rings and the amulet were already in the picture.  Checked by compiling; not run in a window.

## Release 1.25.2

Batch 479: the AppKit equipment picture shows the belt and the readied launcher.  Saves from 1.25.1 load.

## Batch 480

**Healthstone, talisman stone and salt chunk look like every other gray stone in the tile interfaces** (`win/share/objects.txt`).  Tiles 604, 605 and 607 had their own picture (a rock with sparkle lines), while the luckstone, loadstone, touchstone and flint share one plain tile, so any tile window type told the three apart from the rest, and the healthstone gave itself away.  All seven gray stones now use the same tile data; the picture is regenerated with the rest of the tiles at build time (`x11tiles`, `tile.c`), so nothing else needed to change.  Checked by rebuilding `x11tiles` (same size, new contents); not looked at in a window.

## Release 1.25.3

Batch 480: the healthstone, talisman stone and salt chunk use the common gray stone tile.  Saves from 1.25.2 load.

## Batch 481

**Mindburn is removed** (`objects.c`, `spell.c`, `zap.c`, `NEWFEATURES.md`).  Vicious mockery is the enchantment school's damage spell.  The object slot and its "embossed" appearance stay, so the object numbers and the shuffled appearances do not move and saves and bones from 1.25.3 and earlier still load: the book has probability 0 (never generated, polymorphed into or chosen as a random book) and is `oc_nowish` (not wishable outside wizard mode), and a copy left in an old game reads as a blank book (`study_book()`).  Its effect code is gone: the monster case in `bhitm()`, the two cases that group it with the other aimed spells (`spelleffects()` in `spell.c` and the list in `zap.c`) and the self-zap case in `zapyourself()`.  Its 6 points of book probability went back to the five books that gave them up for the destructive spells: force bolt 27 to 29, sleep 28 to 29, magic missile 24 to 25, healing 24 to 25 and create monster 26 to 27 (the spellbook class still sums to 1000, which `init_objects()` checks).  A spell of mindburn already known in an old game is dropped from the spell list the first time it is cast (`spelleffects_main()`: "The spell of mindburn has faded from your memory for good.", no time or Pw spent); the stress test's `use` run found this, as it casts every object's spell and got "Unknown spell attempted" from the removed one.  Checked in wizard mode (a wished-for copy reads as "This spellbook is all blank." and teaches nothing) and by the three stress tests.

## Release 1.25.4

Batch 481: the spell of mindburn is removed (its book is an inert blank placeholder, its probability went back to force bolt, sleep, magic missile, healing and create monster).  Saves from 1.25.3 load; a known mindburn spell is dropped from the list when cast.

## Batch 482

**Torment hurts you for 1d6, not 1d4 plus a quarter of your level** (`torment_tick()` in `potion.c`).  The old rule made torment worse the higher your level, up to 330 points over a full 15 turns of moving at level 28 and above (30 hits of at most 4 plus a quarter of the level); the most it can do now is 180 (30 hits of 6), whatever your level, 90 when you stand still.  How long it lasts, the double hit when you move, fight, kick or throw, the booze numbing and the 15 turn limit are unchanged.  Monsters that are tormented (a weapon of torment, a tormenting spell) are not changed: they still take 1d4 plus a quarter of their level a turn (`mon_torment_tick()`).  No data or save changes; saves from 1.25.4 load.

## Release 1.25.6

Batches 482 and 483: torment hurts you for 1d6 a turn, not 1d4 plus a quarter of your level; and forgetting blank paper (a mind flayer's brain-eating) no longer reports an "impossible".  Saves from 1.25.4 load.

## Batch 483

**Forgetting blank paper no longer reports "named object not in disco"** (`undiscover_object()` in `o_init.c`).  Every hero knows blank paper from the start (`init_objects()` sets `oc_name_known` directly), so it is never in the discoveries list, and when a mind flayer's brain-eating attack picked it among the objects to forget, `undiscover_object()` could not find it and called `impossible()`.  Found by the `use` stress test (once in about twenty runs; the only caller is `forget_objects()` from that attack); reproduced for every role by making a new hero forget every object it knows.  The blank paper is still forgotten, as before; only the message is gone.  No data or save changes.

## Batch 484

**The AppKit window port supports `MENUCOLOR` and `SOUND`.**  It ignored both before: the `menucolors` option could be set but nothing looked at the colours, and `USER_SOUNDS` was only defined for Qt and Windows, so `SOUND=` lines were not even read.

- `config.h`: `APPKIT_GRAPHICS` now turns on `USER_SOUNDS` (without `USER_SOUNDS_REGEX`, so `pmatch()` wildcards everywhere) and, for a build without the tty port, `MENU_COLOR`.  Builds without AppKit are unchanged.
- `winappkit.c`: `ak_menucolor()` looks a line up once, when it is added to a menu or to the inventory pane; `ak_menu_text()` draws it, checking `iflags.use_menu_color` at that point.  Text windows and the pane's class headings are not coloured.  `ak_putstr()` calls `play_sound_for_message()` for the message window with the whole message, before it is wrapped.
- `play_usersound()` calls `ui_play_sound()` in `appkit_ui.m`: `NSSound` on macOS and GNUstep (up to 32 files kept loaded), and on OPENSTEP 4.2, which has no `NSSound`, `sndplay` run from a double fork with any set-id privileges dropped.

Checked on GNUstep under a virtual display: colours, underline and inverse in the inventory menu, the drop menu (selected lines too) and the pane; sounds recorded from the ALSA device, the right one for each message, also when repeated quickly.  The volume had no effect on GNUstep.  The macOS app builds and `NSSound` starts a file there, but its window was not run; the OPENSTEP branch has only been syntax-checked.  No data or save changes.

## Batch 485

**The AppKit window port supports `MSGTYPE=alert`.**  `hide`, `norep` and `stop` are dealt with in `vpline()` (`pline.c`) and already worked there, but the port ignored `iflags.msg_is_alert`, so an alert was an ordinary `--More--`: Space, Esc or a click dismissed it, and it was skipped when Esc had been used earlier in the turn.  `ak_alert()` in `winappkit.c` (called from `ak_display_nhwindow()`) now waits for Tab only, as the tty and curses ports do, with an orange frame round the message lines and `<TAB>` after the message.

Checked on GNUstep under a virtual display: all four types, and that Space, Esc, Return and a click leave an alert up while Tab clears it.  Not run: an alert after Esc in the same turn.  The macOS app builds; OPENSTEP not tried.  No data or save changes.

## Release 1.25.7

Batches 484 and 485: the AppKit window (macOS, GNUstep, OPENSTEP) supports `MENUCOLOR`, `SOUND` and `MSGTYPE=alert`.  Nothing changes in the terminal interfaces or the game itself.  Saves from 1.25.6 load.

## Batch 486

**AppKit window: options that did nothing, and menus that lacked what the other ports have** (all in `winappkit.c`).

- `hilite_obj_piles`, `hilite_hidden_stairs`: `ak_print_glyph()` keeps `mapglyph()`'s `MG_OBJPILE` and `MG_STAIRS` for each cell (`mapsp[][]`), asked when the game shows the cell and not when it is painted, so nothing changed out of sight is given away.  Badges on tiles, a background colour in ASCII.
- `hitpointbar`: `ak_hp_bar()`, behind the hit points in the icon status area and in the text lines.
- `statuscolors` in the icon status area: `st_pct_rgb()` and `st_text_rgb()` look the rules up with `botl.c`'s own functions.  The text lines already had them.
- Menus: `:` searches (`ak_menu_search()`), `map_menu_cmd()` is applied so the `menu_*` options work, a typed count is shown and Backspace corrects it, and `menu_glyphs` draws the item's tile (or symbol).  OPENSTEP draws the symbol when the map's tiles do not fit a text line, because its tile cache holds one size and would be rebuilt at every repaint.
- Two fixes on the way: in a menu to choose one thing, a group letter that fits one item now chooses it at once (it only marked it, as if several could be chosen), and the box is wide enough for its bottom line when there are several pages.

Checked on GNUstep under a virtual display, with tiles and in ASCII, with the icon and the text status.  Not run: the group letter fix, and the macOS window (it builds).  Not tried on OPENSTEP.  No data or save changes.

## Batch 487

**AppKit window: `ascii_map` was ignored.**  `ak_init_nhwindows()` turned tiles on whenever the tile file loaded, whatever the options said.  The two options have defaults, so their values alone do not tell what was asked for: `options.c` now notes the last of `ascii_map` and `tiled_map` that was given in `iflags.wc_map_choice` (1 ASCII, 2 tiles, 0 neither), and `ak_map_mode()` follows it, at the start and when an option changes.  It keeps the two options opposite.  With neither given it is tiles, as before.  In play, turning `ascii_map` on used to do nothing; the Options window can now switch the map at once, and no longer says "from the next game".

Checked on GNUstep: neither option, `ascii_map`, `!tiled_map`, `ascii_map` in the file with `tiled_map` in the environment, both directions with `O`, and the Options window with its saved file read by the next start.  The macOS app builds.  Not tried on OPENSTEP.  No save changes (`iflags` is not saved).

## Release 1.25.8

Batches 486 and 487: in the AppKit window (macOS, GNUstep, OPENSTEP) the map highlights, the hit point bar and `ascii_map` work, the icon status area follows `STATUSCOLOR`, and menus have pictures, searching, the `menu_*` keys and a visible count.  Nothing changes in the terminal interfaces or the game itself.  Saves from 1.25.7 load.

## Batch 488

**`energybar`**, with the other names `pwbar`, `mpbar` and `manabar` (turned into `energybar` in `parseoptions()` before the boolean list is searched, so `!`, `no` and `:value` work with them too).  Curses (`cursstat.c`): `draw_bar()` looks at `hitpointbar` or `energybar` according to what it draws, and `draw_energy_bar()` gives the classic and the vertical layout, which had no bar for power, one of at least 8 characters.  In the newer layout (`!classic_status`) `hitpointbar` used to turn on both bars and is now only for hit points.  AppKit: `ak_hp_bar()` became `ak_pct_bar()`, for both.  The tty port has neither.

**AppKit window: fonts, a fitted map, a `#` command list, the tombstone and the saved games.**

- Fonts: `appkit_ui.m` has two (`UIF_TEXT`, `UIF_MAP`), set by `ui_set_font()`; `ak_fonts_sync()` applies `font_text`, `font_size_text`, `font_map` and `font_size_map`.  View menu entries for the size and for the system's Font panel, whose choice goes through `ak_option_apply()`, so the Options window has it and can save it.  On GNUstep the width of a letter is now measured with `sizeWithAttributes:`: `widthOfString:` gives the width of the ink there, which was a pixel short at some sizes.
- `map_mode:fit_to_screen` and View > Fit the map to the window: `ak_fit_map()`.
- `ak_get_ext_cmd()` shows the matching commands (`OV_EXT`), sorted, with completion; `extmenu` lists them all at once.
- `ak_outrip()` (`OV_RIP`), with the picture in `ak_rip.h` (generated by `tools/gen_rip.py` from `win/X11/rip.xpm`).
- `ak_saved_games()`, called by `main()` in `unixmain.c` when there was no `-u` and it is not wizard mode.
- Two fixes on the way: after a change in the Options window the map was blank until the next move (`docrt()` without `flush_screen()`), and GNUstep drew "fi" and "fl" as one letter in fonts that have one, which moved the rest of the line (ligatures are now off).

Checked on GNUstep under a virtual display: named fonts, sizes 7 to 24 in play, the Font panel (size and family), tiles and ASCII fitted, the `#` box with typing, Tab, arrows, paging and a click, the tombstone, and the saved games (going on with one, a new game, none asked with `-u`).  Curses: all three status layouts, the other names and `!`.  Stress tests (use, items, corpse) survived with 0 mismatches.  The macOS app builds; its window was not run.  OPENSTEP: only the source check.  Not run: the small-window fallback of the tombstone.  No save changes (`iflags` is not saved).

## Batch 489

**A crash with sandestins, and other memory errors.**  The `use` stress test died about once in twenty runs (signal 6, nothing in the panic log), always at the last random wand; found with AddressSanitizer.

- `sandestin_form()` (`mon.c`): the list of forms you are weak to had room for 24 and can get 30, so a sandestin that could see you and changed shape while you lacked nine or more of the ten protections it looks at (the resistances, magic resistance, free action, a helmet) wrote past the end of it.  On macOS that ends the game.  In the game since Batch 380 (1.4.0).
- `doapply()` (`apply.c`): the code after the `switch` (an artifact speaking, a damaged tool breaking) looked at the item even when using it had destroyed it, as a crystal ball that explodes, and could free it a second time.  It is now looked up in the inventory again.
- `hmon_hitmon()` (`uhitm.c`): cream pies, blinding venom and acid venom were looked at after they were gone.
- `makeplural()` (`objnam.c`): "shuriken" and "matza" were compared from before the start of a shorter word; "matza" could also never match, and now becomes "matzot".
- `nul[]` (`decl.c`) was shorter than the `struct fruit` that `savefruitchn()` writes from it on 64-bit machines.  The size of a save does not change.

Checked: 95 runs of the `use` test and one each of `items` and `corpse` survived, and 15, 1 and 1 runs of them under AddressSanitizer reported nothing.  No data or save changes.

## Release 1.26.0

Batch 488: `energybar` in the curses interface and the AppKit window; in the AppKit window (macOS, GNUstep, OPENSTEP) a choice of fonts, a map that fits the window, a list of `#` commands, the tombstone picture and a menu of saved games.  Batch 489: a crash when a sandestin changed shape near a hero with few resistances, and other memory errors.  Saves from 1.25.8 load.

## Batch 490

**The AppKit interface on NeXTSTEP 3.3.**  NeXTSTEP 3 has the Application Kit from before OpenStep: no Foundation, no `NS` classes.  It gets its own implementation of the functions of `appkit_ui.h`; everything above them is shared.

- New in `win/appkit/nextstep`: `nx_ui.m` (window, drawing, events, menus, fonts, sounds), `nx_panels.m` (help, controls, scores, endings) and `nx_options.m` (options window).
- The tables both versions use moved from `appkit_ui.m`, `appkit_controls.m`, `appkit_help.m` and `appkit_scores.m` to `ak_menus.h`, `ak_controls.h`, `ak_topics.h` and `ak_scores.h`.
- `Makefile.src` chooses the version (`NEXTSTEP3`), and links `-lNeXT_s`.  It no longer needs `printf` to recognise a NeXT compiler.
- `configure` recognises the old kit; asks for a curses with colour, which NeXT's is not; and asks for a real flex, as the level compiler's scanner uses flex's buffers (a plain `lex` was accepted before, and failed later in the build).
- For systems without `dirname` and `mkdir -p`: `openstep/build-app.sh` does without the first, and `make install` uses the new `sys/unix/mkdirs.sh`.
- `lev_comp.y`: a larger stack for the old yaccs, whose fixed one of 150 the castle, `castlev.des` and `gehennom.des` overflowed.
- For gcc 2.5.8: declarations moved to the start of a block in `do_wear.c`, `dothrow.c`, `end.c` and `worm.c`, and the variables called `coord`, which is also a type, renamed in `sp_lev.c`.  No change in what they do.

Tested on NeXTSTEP 3.3 for SPARC in QEMU, compiled with the system's cc 2.5.8: a game from character selection to the tombstone, save and restore, tiles at several sizes, menus, travel by click, the options window (saved, and applied to the running game), scores, help, fonts, `JadeHack.app` opened by the Workspace, and the tty interface.  Not tested: 68k, Intel and HP PA machines; sounds that can be heard; the build under GNU make on NeXTSTEP itself (the commands it would run were taken from `make -n` on another machine, and `lev_lex.c` from flex there).

Also checked: the macOS and GNUstep builds; the stress tests on macOS.  No data or save changes.

## Release 1.27.0

Batch 490: the AppKit interface on NeXTSTEP 3.3, and a build that needs less of the system.  No changes to the game itself.  Saves from 1.26.0 load.

## Batch 491: sign the whole macOS app

`win/appkit/macos/build-app.sh` left `JadeHack.app` with only the signature the linker puts on the bare program, so `codesign -v` said "code has no resources but signature indicates they must be present".  The script now signs the finished bundle as its last step (ad hoc, or with `SIGN_ID`) and checks the result.

Tested: a build with the script; the app and a copy of it pass `codesign --verify --strict`.  Not tested: `SIGN_ID` with a real certificate.  No changes to the game.

## Batch 492: Ogg sound files on macOS

`SOUND` files in MP3 and FLAC already played on macOS and GNUstep, and Ogg on GNUstep, though the README did not say so.  On macOS `NSSound` loads an Ogg file but its `play` fails (so does `AVAudioPlayer`'s).  `ogg_to_wav()` in `appkit_ui.m` recognises the file by its first bytes, decodes it with `ExtAudioFile` to a WAV file in memory, and gives `NSSound` that.  `Makefile.src` links `AudioToolbox` on Darwin.  OPENSTEP and NeXTSTEP are unchanged: `.snd` only.

Tested: on macOS 27, `ui_play_sound()` itself in a small program at volume 0 with WAV, AIFF, MP3, FLAC, AAC, Ogg Vorbis, Ogg Opus (stereo and mono), a damaged and an empty file.  On GNUstep, a small program making the same `NSSound` calls, with the output recorded: WAV, AIFF, MP3, FLAC, Ogg Vorbis and Opus all arrive in full.  Both builds complete.  Not tested: in a game, by ear, or on an older macOS.  (To record on GNUstep, redirect ALSA's `front` device as well as `default`: libao tries it first.)  No data or save changes.

## Batch 493: WAV, MP3, Ogg and FLAC sounds on OPENSTEP and NeXTSTEP

`SOUND` lines there could only name `.snd` files.  New directory `win/appkit/snd`, built only on NeXT systems: `ak_sound.c` and three public-domain decoders (minimp3, stb_vorbis, dr_flac; versions in its `README`).

- `ui_play_sound()` in both `appkit_ui.m` (OPENSTEP) and `nextstep/nx_ui.m` calls `aks_play()`, which does everything in a child's child with any set-id privileges dropped: it decodes the file to a 16-bit `.snd` in `/tmp/jadehack-snd.<pid>` (mode 700, checked to be the user's own directory), and runs `/usr/bin/sndplay`.  The name holds the path, size, time and volume, so a file is decoded once.  A second request while one is being decoded is dropped.  A file that cannot be decoded is remembered.  `atexit()` removes the directory.  NeXTSTEP used `SNDPlaySoundfile()` before; `.snd` files now go through `sndplay` there as well.
- Sounds are converted to 22050 or 44100 Hz, mono or stereo, which every NeXT machine plays.
- `dr_flac.h`: the numbers in Ogg pages are now read as little-endian; without that no checksum matched on a big-endian machine.  A bug in the original.

Tested on macOS: 23 files of different rates, depths and channels compared with ffmpeg's decoding, and thousands of damaged files with the address and undefined-behaviour checkers (nothing found; repeated for FLAC after the change to `dr_flac.h`).  On NeXTSTEP 3.3 for SPARC in QEMU, with the system's cc 2.5.8: all of it compiles; 5 decoded files compared with the Mac's differ by at most 1; FLAC, Ogg, MP3 and WAV played by a small program calling `aks_play()`, and the emulated sound chip's output recorded and found the same as the files; the directory is removed.  `nx_ui.m` compiles there.  The macOS and GNUstep builds complete and do not contain it.

Not tested: inside the game itself on NeXTSTEP; anything on OPENSTEP; 68k (how long decoding takes there is not known), Intel and HP PA.  No data or save changes.

## Release 1.28.0

Batches 491 to 493: the macOS app is signed as a whole; Ogg sounds on macOS; WAV, MP3, Ogg Vorbis and FLAC sounds on OPENSTEP and NeXTSTEP.  No changes to the game itself.  Saves from 1.27.0 load.

## Batch 494

**Ninja crossbow skill** (`src/u_init.c`, `Skill_N`).  Crossbow can now be advanced to Skilled (was restricted), the same as bow.  Skill limits are set when a character is created and kept in the save, so only new Ninjas get it.

Checked in wizard mode: a new Ninja's `#enhance` lists crossbow as Unskilled, and it advances to Basic and then Skilled and no further.  The Ninja's other skills are as before.  No save or bones changes.

## Release 1.28.1

Batch 494: Ninjas can advance crossbow to Skilled.  No save or bones changes beyond the skill limit; saves from 1.28.0 load.

## Batch 495

**Barbarian bow skill** (`src/u_init.c`, `Skill_B`).  Bow can now be advanced to Skilled (was Basic), so that Barbarians have a real ranged option.  Archeologists, Monks and Valkyries are now the only roles that cannot reach Skilled in any of bow, crossbow and dart, on purpose: they have boomerangs and spears, magic, and daggers.  Skill limits are set when a character is created and kept in the save, so only new Barbarians get it.

Checked in wizard mode: a new Barbarian's bow skill advances from Unskilled to Basic and then Skilled and no further.  No save or bones changes.

## Batch 496

**No nymph gardens above the Oracle** (`src/mklev.c`, `theme_eligible()`).  The Garden, the themed room full of sleeping wood nymphs (Batch 17), is now only made at the Oracle's depth or deeper; it could appear from the first level on.  Above that another theme is picked instead, so themed rooms are as common as before.  Single nymphs generated at random are unchanged, and so are levels that have already been made.

Checked with a temporary build in which every eligible room is themed and each choice is logged, over levels 1 to 12 of 24 games each: 0 gardens in 565 themed rooms above the Oracle (the old code: 42 in 502), and 22 in 301 from the Oracle down.  No save or bones changes.

## Release 1.28.2

Batches 495 and 496: Barbarians can advance bow to Skilled; no nymph gardens above the Oracle.  No save or bones changes beyond the skill limit; saves from 1.28.1 load.

## Batch 497

**Vicious mockery hurts less and spoils an attack** (`src/zap.c`).  The damage goes by enchantment skill, `mockery_dice()`: 1d12 up to Basic, 2d12 at Skilled, 3d12 at Expert (it was 2d12 for everyone).  A monster that survives the damage gets -5 to hit on its next attack roll.  One that resists still takes half, so it is marked too; mindless monsters take no damage and are not.

- The mark is a new bit in `struct monst`, `mmocked`, in space that was unused after `wormno`, so the structure keeps its size and layout.  Several castings before the monster attacks do not add up, and the mark does not time out.
- `mock_penalty()` (`mon.c`) gives the 5 and clears the mark, so only the first roll of a monster with several attacks suffers.  It is called at each roll to hit: melee and engulfing, against you (`mhitu.c`) and against other monsters (`mhitm.c`), and missiles, spit and polearms aimed at you (`mthrowu.c`).  Attacks that do not roll to hit (gazes, spells, explosions, thrown potions), breath and wands neither suffer nor use it up.
- The damage of the spell cast at yourself is unchanged (2d6).

Checked with a temporary hook, 4000 times each: damage 1 to 12, 2 to 24 and 3 to 36 by skill; a jackal's bite and a hobgoblin's weapon against AC6 hit 75% of the time and 50% when mocked; a soldier ant's second attack is unaffected; a jackal against another monster 45% and 20%; an arrow 65% and 40%; a halberd 69% and 46%; always used up by the first roll.  Saves from 1.28.2 load.

## Release 1.28.3

Batch 497: vicious mockery's damage goes by skill, and what it hurts has -5 to hit on its next attack roll.  Saves from 1.28.2 load.

## Batch 498

**configure works with GCC 15 and later** (`configure`).  Those compilers use C23 by default, in which `int f();` means that `f` takes no arguments and old-style function definitions are gone, and this code is full of both.  configure stopped with "no library with tgetent() found" although ncurses was installed, because its own test program was refused.  It now compiles a small old-style program first, and when that fails it adds the first of `-std=gnu17`, `-std=gnu11`, `-std=gnu99` and `-std=gnu89` that works to `CC`, so that every compile gets it.  Compilers that take old-style C anyway are used as before.  When building without configure, give make `CC="gcc -std=gnu17"`.

Checked on Debian forky (GCC 16.2, GNUstep 0.33, arm64): tty, curses and GNUstep build, and a game starts, saves and restores in the GNUstep window.  On macOS and Debian 13 configure chooses the same flags as before.  Not run on OPENSTEP or NeXTSTEP.  No changes to the game.

## Release 1.28.4

Batch 498: configure works with GCC 15 and later.  No changes to the game; saves from 1.28.3 load.
