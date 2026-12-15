# JadeHack 1.11.0: what is new

JadeHack is SporkHack (itself a NetHack 3.4.3 variant) with a large amount of
material ported from NetHack 5.0 and other variants (SLASH'EM, SlashTHEM,
EvilHack, dNetHack, Hack'EM, UnNetHack, GnollHack) plus original additions.
This file summarizes what is new compared with the last SporkHack commit
(`901f793`).  It is a map, not a spoiler sheet: numbers are the ones in the
source at the time of writing, and `PORTING-5.0.md` has the full design notes
for every change ("Batch N" below refers to its sections).

Counts against the SporkHack baseline: monsters 404 to 571 (about 167 new),
artifacts 38 to 75, objects 428 to 522 (counts as of 1.5.0), seven new dungeon branches, and four new
roles (Bard, Pirate, Ninja, Witch) with their quests.

**Save compatibility:** the monster, object and artifact tables changed many
times, so saves and bones from SporkHack or from older JadeHack builds do not
load.

Contents: [Roles](#roles) | [Dungeon](#dungeon-branches-and-levels) |
[Monsters](#monsters) | [Artifacts](#artifacts) | [Weapons](#weapons) |
[Armor](#armor) | [Other items](#other-items) | [Spells](#spells-and-spellbooks) |
[Rules and balance](#rules-and-balance-changes) |
[Interface](#interface-commands-and-options) |
[Easter eggs and flavor](#easter-eggs-and-flavor)

---

## Roles

Four new roles, selectable on the character menu (which now lays out its
classes in two columns so it fits a short terminal).

| Role | Key | Races / alignments | Notes |
|---|---|---|---|
| **Bard** (Batch 24, 25, 33, 104, 132, 178, 180, 311, 313, 314, 315) | `B` | human, elf, dwarf (neutral only), gnome, orc; neutral or chaotic | Casts every spell with Charisma. Starts with a +1 short sword, spellbook of sleep, an instrument (Cause Fear is its special spell, Batch 357), 100-350 gold. **Bardic Knowledge**: `#lore` (5 Pw, up to 3 uses banked, one regained every 300-950 turns depending on level and skill) teaches the kind, blessed/uncursed/cursed state and, on weapons and armor, the enchantment of one item, and trains the **Bardic lore** skill. Can reach Expert in short sword, dagger, crossbow and dart. Gods St. Cuthbert / Fharlanghn / Olidammara. Quest: the Conservatorium, Pindar, rhymers, the Island of Anthemoessa, nemesis **Aglaope**, artifact **The Lyre of Orpheus**. First gift: **Luck Blade**. |
| **Pirate** (Batch 47, 91, 121, 134, 173, 175, 200, 203, 239) | `P` | human, elf, orc; neutral or chaotic | Starts with a rustproof cutlass, knives and a skeleton key, with a parrot or monkey as pet. Casts with Charisma, disarms traps like a Rogue, may rob shops without alignment penalty, sneak-attacks fleeing or helpless foes, knows every curved sword, finds more artifacts. Crowned "the Pirate King" with **Reaver**. Quest: Tortuga, Shipwreck Island and a flooded level, nemesis Blackbeard's Ghost, artifact **The Treasury of Proteus**. |
| **Ninja** (Batch 103, 126, 173) | `n` | human, elf, gnome, orc; neutral or chaotic | After SlashTHEM. Starts with a ninja-to, 12-22 shuriken, potions of sickness and invisibility, an osaku and a kaginawa. Stealth, searching, speed, swimming and warning as intrinsics; martial arts to Master; spell skills capped low (attack Basic; escape, enchantment and matter Skilled); sneak attacks. Quest from Ken Hayabusa against Jaquio for **Fuma-itto no Ken**. First gift: **Ichigeki**. Japanese item names like the Samurai. |
| **Witch** (Batch 135-145, 150, 170, 172, 202, 317, 318, 327) | `W` | human, elf, gnome, orc, dwarf; any alignment the race allows | Casts with Wisdom, cheap casting like the Wizard. Starts with a sickle, athame, broom, sack, herbs, a ring, potions (healing, extra healing and three random), three random scrolls and two spellbooks; she already knows a few random potions. **`#unhex`** (15 Pw, up to 3 uses banked, one regained every 300-950 turns by level) lifts the curse from one item of her choice. A **familiar** (owlet / black kitten / fledgling raven by alignment) grows with her; its death costs Pw. Commands `#hex` and `#familiar`; a **cauldron** for brewing, stewing and scrying. Quest: Medea's grove and the Witchwood against **Baba Yaga**, artifact **The Besom of Hecate**. First gift: **The Boline of Cerridwen**. |

Existing roles were also adjusted: the Valkyrie starts with a spear (and
reaches Expert in it), Knights and Rogues get better skills and daggers, the
weakest roles (Tourist, Healer, Archeologist) were lifted, Samurai get
Kusanagi/Katana of Masamune changes, hit-point dice were retuned, and Healers
may learn attack spells (Batch 46, 99, 160-164, 171, 207, 208).
Crowning gifts now include Kiku-Ichimonji (lawful), Dirge (chaotic Knight),
the Luck Blade (Tourist) and Reaver (Pirate).

## Dungeon branches and levels

The Dungeons of Doom are 30 to 40 levels long (the Castle is on the last one) and Gehennom is 20 to 23 levels, so the Sanctum is at depth 50 to 63 (Batches 328, 373 and 405). The filler levels between Medusa and the Castle are ordinary rooms-and-corridors levels, not mazes.

Gehennom has a new special level, **the City of Dis** (Gehennom level 11 to 14): the iron city of the arch-devil **Dispater**, a walled city of devils with a lava-ringed fortress in the middle, his throne hall and treasure vaults (Batch 329).

Three more demon lords have lairs of their own, so every lord and prince of Gehennom now has one (Batch 373). They are placed roughly in order of their strength: Juiblex (Gehennom level 4 to 7), **Yeenoghu** (5 to 8), Orcus (7 to 10), **Geryon** (9 to 12), Dispater (11 to 14), Baalzebub (12 to 15), **Demogorgon** (14 to 16), then the Wizard's Tower, Asmodeus third from last and the Sanctum. **The Death Dells** are Yeenoghu's: a dead wood along a road of skulls, kennels of locked cages (hell hounds, jackals, werejackals, ghouls), a charnel arena where he waits among his ghouls, and a shrine of orcs and vampires with the stairs down. **Stygia** is Geryon's: a frozen shore, a plain of ice with holes and ice traps, and a palace of ice (towers with hoards, a throne hall) with its stairs down out on the glacier behind it. **The Gaping Maw** is Demogorgon's: a black sea full of krakens, eels and sharks, one narrow pier to the twin towers of his fortress, and his court of demons and mind flayers in the great hall in front of the stairs down.

**Mephistopheles' fortress** (Batch 382) is a new special level between Geryon's and Asmodeus's (the fortress replacing a plain level): a walled keep with a forge of **red-hot iron floor** (fire damage every turn; fire resistance, a dwarvish cloak or extrinsic fire resistance protect you and your pack as against fire), hedge gardens and **mud** (brown `}`; stand still and you sink, and may suffocate), all held by gugs, shoggoths, merozalghi and bandersnatchim since its master has gone to the Sanctum. Angry demon lords and princes follow you on the stairs, Asmodeus, Baalzebub and Dispater may turn on you if you paid them off and come back up through their level, and Yeenoghu, Juiblex, Demogorgon and Orcus fight Mephistopheles. Plain Gehennom levels sometimes have an altar, and prayer in Gehennom is heard only at an altar of your own alignment. Hedges (green `#`) can be chopped with an axe, pick-axe or mattock.

The **Longbow of Diana** (Batch 383) never runs out of arrows: while it is wielded, shooting fires a copy of the quivered arrow and leaves the quiver untouched. The copy always spends itself (it breaks on a hit and fades on a miss), so it cannot be used to farm enchanted arrows. Its `#invoke` is unchanged.

**Vicious mockery** (Batch 384) is a new level 1 enchantment spell: 2d12 damage to one monster you aim at, however oddly placed, with no beam and no effect on objects (mindless monsters are deaf to it). Bards now start with it instead of the sleep spellbook.

**Complete tile set** (Batch 385): the tile files for tiled window ports now cover every monster, object and map symbol (previously about 190 monsters, 190 objects and a few map symbols had none, and the rest were out of step). The new tiles are recolored copies of the nearest existing ones, as stand-ins for real art; the tty game is unaffected. About a third of them (Batch 386: merozalghi, the Lovecraftian monsters, many animals, new weapons, staves, belts and armor) are now hand-drawn rather than recolored.

**Seven more demon lords** roam Gehennom, about as strong as Yeenoghu and Juiblex (level 50 to 54, none with a sickness attack, all unique, chaotic and wanting the Amulet). Belial (fire) is in Geryon's palace half the time, Focalor (cold, drowns) in Dispater's court, Agares (rides a crocodile) with Baalzebub, and Abigor (knight with a lance, clerical spells) and Buer (regenerates, clerical spells) each stay with Asmodeus half the time. Amdusias (thunder) and Arioch (vengeance, drains life) are never placed on a level: they can only be called in, together with Yeenoghu, when a demon lord gates in another lord or when you sacrifice at a chaotic altar. (Batch 375)

One time in three Medusa's Island is replaced by **Grue's Cavern**, a dark cavern with the **grue** (`z`: invisible and fast in the dark, frightened and bite-only in the light) asleep on the down stairs, a Zork pile with a lantern out of power and a sack holding a saber of lightning (or one time in ten Sunsword), a scroll and a heap of gold, and the remains of an adventurer with an Elvenking corpse and an elven broadsword; the new **moonbeast** (`z`) and merozalghi are enemies. Asmodeus's lair is now always the third-to-last level of Gehennom (Batch 330).

| Branch | Where | What |
|---|---|---|
| **The Mall** | stairs down on levels 7-14 | A lit concourse with a fountain and a sink, off which open eleven rooms that each hold their shop only some of the time (a general store always, and at least one more of the general, tool, scroll, potion, lighting, book, wand, weapon and armor shops, the second general store being the likeliest at two chances in three), watched by watchmen and captains and haunted by four ghasts. The Rat Sewers beneath it were taken out again in Batch 401 (Batch 26, 119, 265, 305, 309, 326, 401). |
| **The Merozalghi Realm** | down stairs on a level between 12 and the Castle | Seven levels: acid-river caves, the cave town **Skunj** (shops, chaotic temple, cages of soldiers), and the **Citadel of Miralt** at the bottom, with a locked chest behind his throne holding a blessed magic lamp, a random weapon artifact and two different random kinds of dragon scales, colored or gem, uncursed +0 (Batch 112, 176, 267, 325). |
| **Vecna's Domain** | magic portal below the Valley | Three levels after EvilHack: a withered forest of graveyards, a lava stronghold, and Vecna's lair (Batch 58). |
| **The Spider Caves** | Gehennom, levels 2-4 | One cave level: Shelob, Girtab, giant spiders, werespiders (SLASH'EM). |
| **The Sunless Sea** | stairs down on a Dungeons of Doom level from 9 to 2 levels above the bottom (never on a special level) | A flooded level with a treasure island and giant crabs (Batch 58, 328). |
| **The Giant Caverns** | Gehennom, levels 6-9 | A giant fortress; Hrungnir sits on the throne. |
| Quest levels | per role | Full quests and text for the Bard, Pirate, Ninja and Witch. |

**The Candelabrum of Invocation is not always Vlad's.** When a game begins the Candelabrum is given to Vlad one time in two, to the gugs' vault (in the Elder Sign's chest) one time in twenty, and to one of Dispater, Baalzebub, Geryon, Demogorgon or Asmodeus nine times in a hundred each. Vlad does not have it unless it is his: he carries Lifestealer and a cursed potion of gain level instead (which he never drinks), and when he first notices you he tells you who holds it, or that the gugs do. If a demon has it, "I now hold the Candelabrum, since you're a fool - <demon>" is burned into the floor beside Vlad's throne; if the gugs have it there is no engraving. The holder is in saved games from this version on; older saves keep Vlad as the holder.

**Vlad's Tower has four layouts for its top level** (Batch 379; three of them from Red kangaroo's YANI page on the NetHack wiki), one picked when the tower is made: the classic one, **"Find me!"** (ten closets behind secret doors round a ringed corridor; the ladder down, the throne, Vlad over one chest, and a random V over each of the other seven chests), **the Court room** (a great hall with the throne at one end and the ladder at the other, four chests in its corners holding cursed junk, and six secret closets, one of them with a Kuei-jin guard and, when Vlad has the Candelabrum, a one-in-two chance that it is in that closet and not on Vlad) and **Crossfire** (a long corridor with iron bars at each end, and in the cages behind the bars a dragon or a merozalghu apiece, whose breath comes down the corridor; the ladder is in a closet behind doors). The demon's note beside the throne ("I now hold the Candelabrum, since you're a fool") goes on the nearest bit of floor, or on the throne's own square when it sits in a closet.

**Mist clouds** (Batch 379): *acidic mist*, a *pyroclastic cloud* and *cryogenic mist*. Each turn you stand in one you take damage (acid d6, fire d8, cold d6; less with the matching resistance), and one turn in five it gets at something you carry: a random item corrodes or burns, or for cold a random potion freezes and shatters, unless you have the matching resistance from any extrinsic source (all protection) or wear a dwarvish cloak (nine times in ten). Monsters take the damage unless they resist. Yellow dragons, accursed merozalghi and Miralt leave acidic mist behind their breath, ruby dragons (hellfire) and ferroloths (molten metal) leave pyroclastic clouds, and white dragons and other cold breathers of level 15 or more leave cryogenic mist; it thins out after a few turns. Permanent patches lie about the Citadel of Miralt (acid), on Baalzebub's, Dispater's and Asmodeus's levels (fire, two games in three) and on Geryon's level and in the Sanctum (cold). Acid beams (wand of acid, acid blast, yellow-dragon and merozalghu breath) and a thrown potion of acid dissolve iron bars.

Other level changes: Vlad's Tower gains Kuei-jin and better-equipped Vlad;
Mephistopheles lives in the Sanctum (Batch 26); themed rooms (ice, spider
nest, statuary, three altars, garden, ghost, trap room, and more, Batch 17);
**mimic shops** (a "general store" at least half full of mimics; heroes with searching, telepathy or warning sense something eerie, and the shopkeeper sometimes lets slip "Heh heh heh", Batch 118, 253);
acid pools and shallow water in level files; new random graves.
The top level of **Sokoban** has "Elbereth" burned into the floor of all three treasure closets, but only one holds the real prize (an amulet of reflection, a bag of holding or a ring of free action, one in three each). The other two hold a single decoy: a random weapon, armor, spellbook, wand, stack of 2-4 scrolls (never amnesia, punishment or flood) or stack of 2-4 potions (healing, extra healing, full healing, gain energy, gain ability, restore ability, gain level, levitation, water, see invisible, invisibility, object detection or monster detection), never cursed and never worse than +0, and never a ring, amulet or bag (Batch 275, 281, 308).

**Sokoban's Luck penalties are forgiven** when you solve the level they were earned on (the last pit or hole filled): the points of Luck lost to boulder-breaking, squeezing past boulders, jumping and the rest on that level come back, less any that have already timed out on their own (Batch 323).

**Mines' End** (all three variants) has "Elbereth" burned into the floor where the luckstone lies (in the Mimic of the Mines and the Catacombs, in every closet, so the engraving does not give the real one away; in the Gnome King's Wine Cellar, on the four squares of the hoard), and an **uncursed scroll of remove curse** lies with the luckstone (Batch 282). The Catacombs' filler **minotaurs are gone**: where the maze fill would put one (half the time) there is another random `H` instead, never a minotaur, elder minotaur or titan (Batch 331).

The **Rogue level's** ghost pile (the fake dead adventurer) now also holds, one time in ten, a **shield of reflection** or a random **cloak** (even odds), and otherwise **100 to 600 gold** (Batch 304). The Rogue level itself is generated in only **half** of the games (levels 15 to 18); in the others that level is an ordinary rooms-and-corridors one (Batch 319).

## Monsters

About 150 new monster types, grouped by class.  Level, speed and AC are in
parentheses where useful.

**Insects and arachnids (`a`, `x`, `s`)**
- `a`: giant wasp, antaloon, iron ant, snow ant, acid ant, thunder ant.
- `x`: **zap bug** (L1), **spark bug** (L2), **arc bug** (L3), all shocking, in small groups; **buzz fly** (L1, large groups) and **thunder fly** (L5, a flying thunder ant) (Batch 245).
- `s`: megapede, impede (blocks sight and rays), giant solifuge, drider, werespider, giant crab, snipion, Shelob, Girtab.

**Animals and birds**
- `B`: keese (L3, speed 22), parrot, macaw, fledgling raven, giant raven, owlet, owl, giant owl, wereraven. Parrots and the Witch's familiars can be tamed with food.
- `c`: chicken, cryolisk (cold gaze), electrolisk (shock gaze).
- `d`: weredemon hound, hound of Tindalos, Kerberos, **winter warg** (L9, a stronger winter wolf with a 3d6 frost breath).
- `f`: black kitten, black cat, large black cat, lightning kitten, lightning cat; werelynx, werepanther, weretiger.
- `r`: lemming, ghost mouse, ghost rat, demighost (all wall-walking cold touch), rabite, silktail, stinkbite, devil bunny.
- `:`: frost gator, phytosaur, acrocanthasaurus, tyrannosaurus. `;`: venomous crab, wereshark, **sawfish** (L10, 3d12 saw, easy to hit; found in swamps).
- `q`: **catoblepas** (L6, speed 6; from Slash'EM, but its gaze drains a level instead of killing, and a hero drained at level 1 rises as a wraith, Batch 263).
- `Y`: **mugato** (L7, a carnivorous ape with a poisonous bite and better AC).
- `J`: jubjub bird (flies, steals like a monkey, bites hard), bandersnatch (plural *bandersnatchim*).

**Lycanthropes** (Batch 53, 58): werelynx, werepanther, weretiger, werebear, wereshark, wereraven, werespider and the Gehennom-only weredemon, each with a human form and a beast form that can give you lycanthropy.

**Dragons** (Batch 60): six gem dragons with babies, scales and scale mail: **emerald** (gale, magical breathing), **topaz** (stilled time, free action), **sapphire** (psychic blast, stoning resistance), **ruby** (hellfire, regeneration), **crystal** (dazzling light, half physical damage), **amethyst** (force, half spell damage).  Their breath is new beams rather than ordinary rays.

**Eyes, lights, blobs, jellies and mimics**
- `e`: beholder, odorous orb. `y`: green light, blue light, orange light. `j`: wire jelly. `m`: toxic mimic.
- `P`: shoggoth, giant shoggoth (on a level with one you sometimes hear a distant "Tekeli-li!"), gibbering mouther. `'`: glue golem, **wax golem** (L3, 40 HP, claw 1d6 and a fire touch 1d4 that burns scrolls, spellbooks and potions; glows; a third of the time leaves 2-8 wax candles; Batch 324), **ice golem** (L12, frost breath 3d6, cold resistant but vulnerable to fire and lightning, sometimes leaves 1-3 potions of water).
- `Q`: genetic engineer (polymorphing claw).

**Humanoids, giants and orcs**
- `h`: alhoon, deep one, deeper one. `H`: jotunn, **Hrungnir**, elder minotaur, deepest one.
- `o`: orc warrior, orc warlock. `O`: ogre devourer. `@`: drow warrior, drow mage, drow cleric (drow can run shops).
- `g`: gargoyle knight. `U`: **thunder hulk** (L12, a tougher umber hulk with a 2d10 shocking gaze).

**Undead and vampires**
- `Z`: lemming zombie, zuvembie, skeletal pirate, revenant. `V`: fire vampire, Kuei-jin, star vampire (always invisible), **Kas**. `L`: **Vecna**, **Koshchei the Deathless**. `z`: ghast.

**Cosmic and "bizarre" monsters (`z`)**
nightgaunt, byakhee, gug, and the **merozalghi**: lesser merozalghu, lesser merozalghu soldier, merozalghu, merozalghu captain, merozalghu warlock, shaman, necromancer, cultist, accursed merozalghu, and the unique **Miralt** (L52, spellcaster, gates in merozalghi).  They breathe acid, rend with tentacles, are vulnerable to cold, and are treated as a family by Pernicimordax.

**Demons and imps**
- `&`: chain devil, yochlol, piscoloth, marraenoloth, ultroloth, ferroloth, tar demodand, damned pirate, weredemon, and the demon prince **Mephistopheles** (L115).
- `i`: nupperibo, dretch, rutterkin, redcap, **ukobach** (L7, AC 2, fiery attacks, appears alone, often with javelins and sometimes fireproof body armor).

**Player-monster and unique humans**
bard, pirate, witch; quest figures Pindar, Aglaope, Mayor Cummerbund, Blackbeard's Ghost, Ken Hayabusa, Jaquio, Medea, Baba Yaga, plus rhymers, pirate brothers, coven sisters and witch-hunters.

## Artifacts

Thirty-six new artifacts (38 to 74 in total).  Two were renamed:
Snickersnee became **Kiku-Ichimonji**, and the Tsurugi of Muramasa became
**The Katana of Masamune**.

Artifact weapons and armor made at random (on the floor, in containers or on monsters) are never negatively enchanted: they may still be cursed, but are never worse than +0 (Batch 272).

| Artifact | Base | Align | Highlights |
|---|---|---|---|
| Kiku-Ichimonji | katana | lawful (Samurai) | +d5 to hit, +2d6 damage; crowning gift. |
| Katana of Masamune | katana | unaligned (Samurai quest) | Self-willed, beheads, Luck. |
| Kusanagi | broadsword | neutral | +d10 damage, double against snakes, nagas and dragons; fire and poison resistance; `#invoke` blasts wind; cuts webs. |
| Ichigeki | dagger | neutral (Ninja) | +d3 to hit, +d6 damage; one hit in 20 kills outright. |
| Fuma-itto no Ken | broadsword | chaotic (Ninja quest) | +5 to hit, +2d8 damage, tripled against sleeping, held, blind, fleeing foes or foes that cannot see you; half physical damage while wielded; drain resistance; `#invoke` makes shuriken or throws a smoke bomb (blinds adjacent hostiles, briefly invisible). |
| Claiomh Solais | falchion | lawful | Light source, +d10 damage, polymorph control. |
| Durandal | broadsword | lawful (Knight) | +d5 / +d10 against non-lawful foes. |
| Luck Blade | short sword | neutral | Acts as a luckstone; +d5 to hit, +d6 damage; deep strikes. |
| Quicksilver | silver short sword | neutral | Super-fast while wielded. Pairs with the Luck Blade. |
| Ravenbrand | scimitar | neutral | Slow, lacerate, blind; blindness resistance. |
| Pernicimordax | crysteel falchion | neutral | 4d4 cold damage; doubled against merozalghi. |
| Mouser's Scalpel | rapier | neutral | Extra blows that can chain. |
| Spineseeker | stiletto | chaotic (Rogue) | Double damage to fleeing foes. |
| Gungnir | spear | neutral | +2d6 to hit and +2d8 damage; returns when thrown. |
| Lancea Longini | silver spear | lawful | +d12 against non-lawful; half its enchantment helps AC; may destroy angels. |
| Reaver | cutlass | chaotic (Pirate) | +2d8 damage; steals items. |
| Vampire Killer | bullwhip | lawful | Strong against undead, demons, werecreatures and vampires; `#invoke` uncurses. |
| Dramborleg | dwarvish bearded axe | lawful | +d8 to hit and damage, warns of demons, kills balrogs. |
| Sword of Kas | two-handed sword | chaotic | Poisoned, +d10 to hit; triple damage to Vecna. |
| Hand of Vecna / Eye of Vecna | gloves / lenses | chaotic | Vecna's relics (ESP, searching and hallucination resistance on the Eye). |
| Yoichi no Yumi | yumi | lawful | Ya fired from it are enhanced; `#invoke` makes ya. |
| Plague | orcish bow | chaotic | Poisoned arrows. |
| Heartseeker | elven bow | neutral | Arrows count as blessed and silver. |
| Frostbite | crossbow | neutral | Cold resistance; strong bolts. |
| Mirrorbright | shield of reflection | neutral | Reflection plus hallucination resistance. |
| Aegis | dwarvish roundshield | lawful | Reflection and petrification resistance. |
| Bramblecoat | cloak of thorns | unaligned | Double-strength thorns, extrinsic protection (+1 MC), one point of damage reduction, healthstone effect while worn; `#invoke` for 3d100 turns of displacement. |
| The Elder Sign | touchstone | neutral | From the vault of the City of the Gugs. While carried: gug paralysis and shoggoth/merozalghu corrosion cannot hurt you, eldritch monsters (the `z` class, shoggoths, deep ones) balk 2 times in 5, `#invoke` throws every one in sight back and makes it flee (long rest). |
| Staff of the Archmagi | wizard staff | unaligned (Wizards favor it) | Anyone may wield it: +d5 to hit and +d12 damage against everything, the usual wizard-staff casting help, and the damage of every ray and beam you zap or cast (wands, ray spells, force bolt, striking, holy smite, mindburn, power surge) is doubled while it is wielded. `#invoke` is a potion of gain energy of its own beatitude that restores missing Pw without raising the maximum (a cursed staff drains Pw instead). |
| Arcanos Guard | crystal cuirass | neutral (Healer) | Energy regeneration, easier spellcasting, `#invoke` arcane burst. Survives polymorph and destroy armor. |
| Narya / Nenya / Vilya | rings | unaligned | The Elven rings: fire, cold, and shock plus warning, with spells and Charisma bonuses.  Narya and Nenya add one d10 to hits (not stacking with each other); Vilya is the defensive ring.  Never lost down a sink. |
| The Wallet of Perseus | bag of holding | unaligned | Contents weigh a third. Any bag of holding that is generated (random, Sokoban's prize, Perseus's statue on Medusa's level) has a one in twenty chance of being it (Batch 295, 296). |
| The Marauder's Map | scroll | chaotic (Pirate) | A magic mapping scroll that is never used up. |
| The Treasury of Proteus | chest | chaotic (Pirate quest) | Magic resistance and Luck; light contents. |
| The Lyre of Orpheus | wooden harp | neutral (Bard quest) | Magic resistance; `#invoke` tames. |
| The Boline of Cerridwen | sickle | neutral (Witch) | Spell bonuses; `#invoke` brews potions. |
| The Besom of Hecate | broom | neutral (Witch quest) | Flies, boosts every spell school, restores Pw. |
| Glamdring | elven broadsword | lawful | +d5 to hit and +d6 damage against chaotic monsters (not neutrals); warns of orcs, imps and demons while wielded. Not self-willed; can be made by naming an elven broadsword "Glamdring". Orcrist now does +d8 against orcs (Batch 280). |

Existing artifacts also changed: Grayswandir, Frost Brand (now a broadsword),
Fire Brand (broadsword), Keolewa, Vorpal Blade, Sunsword, Werebane and
Grimtooth (Batch 24, 38, 48, 52, 61, 88, 198).  Artifacts can be wielded in
the off hand only with certain partners (Batch 43); Orcrist and Sting are the exception and go in the off hand beside any weapon (except Grimtooth) (Batch 279).

## Weapons

- **Curved swords:** falchion (d7), cutlass (d7), silver cutlass, saber, messer, dao (d6+d4), kriegsmesser (two-handed 2d8), orcish scimitar, crysteel falchion. The Pirate and Bard use them (Batch 20, 106, 199, 200, 233-236).
- **Daggers and knives** (one **dagger** skill covers both since Batch 271): main gauche and swordbreaker (+1 AC and enchantment while wielded; this stacks with bracers since Batch 303), rapier, **athames of divination, healing, holiness, matter, escape, battle and enchantment**, which boost one spell school (Batch 25, 146, 149). The seven school athames are now rare (generation probability 1 each, down from 2), and the points went to the short swords (Batch 345). Any athame or quarterstaff wielded takes 4 off your casting penalty, and you can still cast with your hands welded to an athame (even with a cursed shield on the other arm), a quarterstaff or a school staff (Batch 296, 297, 299).
- **Polearms, daggers, bolts:** **all twelve polearms are nearly identical**: 2d8 against any size and weight 65 to 85 (the historical polearms were hard to tell apart), with the halberd the only one generated at random; the kriegsmesser does 3d6 against large monsters like the two-handed sword; the lance weighs 100 (was 180); the stiletto is d4/d4 with +2 to hit like the other daggers (the knife and scalpel are unchanged); darts are d4/d4 and shuriken d6/d6 with +1 to hit; the sickle weighs 30; a human firing ordinary arrows from an ordinary bow gets a chance of an extra shot, like elves and orcs with their own arrows and bows; the main gauche and the knife are d4/d3 like the dagger (both still +0 to hit, the sickle d6/d3 at +0 stays as the harder-hitting, less accurate blade); crossbow bolts, silver ones too, are d6/d6 (plus the bolt's usual +1); the boomerang is d10 (Batch 287-293).
- **War hammer:** weight 30, d8 against small and d6 against large monsters, +1 to hit (it was d4+1 / d4, weight 50), so it is a handier mace and fits in the off hand from Skilled two-weapon skill (Batch 286).
- **Axes:** the plain axe is now two weapons, the **hatchet** (d6/d4, weight 30, +1 to hit) and the **fighting axe** (d8/d8, weight 50, +2 to hit), each half as common as the old axe; the skill is still called axe, and "axe" still works as a wish for a hatchet. The morning star weighs 60 (Batch 285).
- **Kukri and silvered staff** (Batch 379): the **kukri** uses the dagger skill (d6/d6, weight 10, +2 to hit, rare) and the **silvered staff** is a silver quarterstaff (d8/d8, weight 40, rare; counts as a quarterstaff for casting, so it takes the same 4 points off a spell's failure rate).
- **Other melee:** sickle, dwarvish bearded axe (hooks weapons away), broom, staff of enchantment, wizard staff; tridents, spears and quarterstaffs hit harder (Batch 135, 147, 148, 162, 163).
- **Ammunition:** lucky arrow (rolls to hit twice), burst arrow (area damage), sleep arrow, silver crossbow bolt (Batch 45).
- **Skills:** spear absorbs trident and javelin, mace absorbs club and morning star, long sword absorbs broadsword, dart absorbs shuriken; new **Shield**, **Broomstick** and **Bardic lore** skills; two-weapon combat to-hit and damage retuned (Batch 24, 27, 211-213).

## Armor

- **Body armor was renamed and rebalanced** (Batch 226, 238): plate mail is now **steel cuirass**, crystal and bronze plate mail are **crystal cuirass** and **bronze cuirass**; splint mail is **brigandine**; banded mail is **banded armor**; scale mail is **scale armor** (iron); studded leather is **leather scale armor**; ring mail is the cloth **buffcoat**; leather armor is the **gambeson**, with an **orcish gambeson**.  Cuirasses give 8/8/7 AC.
- **Dragon scale mail** gives AC 7 and there are six new gem-dragon scales and scale mails.
- **Cloak of thorns** (Batch 338; "heavy cloak" before it is shuffled, AC 1, MC1): enemies that hit its wearer in melee are "pierced by thorns": blessed 1d4 (and a further 1d4 against undead, demons `&` and imps `i`), uncursed 1d2, cursed nothing. Wearing it uncursed or blessed identifies it, and every time you put it on it announces itself ("The <cloak> sprouts a tangle of wicked thorns!"). **Bramblecoat**, its artifact: double thorn damage, extrinsic protection (+1 MC), a point of damage reduction, acts as a healthstone of its own beatitude while worn, and `#invoke` adds 3d100 turns of displacement.
- **Magic cancellation** (Batch 334): MC3 now belongs only to the cloak of protection and the crystal cuirass; the cloak of displacement, elven cloak, oilskin cloak, robe and gauntlets of protection, and the alchemy smock (up from 1) are MC2, as are the **heavy shields** (elven, Uruk-hai, orcish, large and dwarvish round); the cloak of magic resistance falls to MC1. As in NetHack 5.0 extrinsic protection (a worn ring of protection, the worn Mitre of Holiness, the wielded Katana of Masamune) adds 1 MC, up to 3, without stacking from several sources; the amulet of guarding adds its 2 on top, up to 3. **Enlightenment** (`^X` and the dump) shows it: MC1 "You are defended", MC2 "You are warded", MC3 "You are guarded" (Batch 335, reworded in Batch 336). The shield of reflection is MC2 and the other magic shields (flame, ice, lightning, venom, light, mobility, drain resistance) MC1 (Batch 336).
- **Cloaks, helms, gloves, boots, shields:** cloak of charisma, witch's hat (takes 10 points off the failure of every spell, for any role), helm of caution, helm of brilliance (now "crystal helmet", gemstone), gauntlets of haste, gauntlets of protection, **gloves of expertise** (skills count one rank higher, two-weapon combat included, where Master gives +2 to hit and +3 damage; shown in `#enhance` and enlightenment), boots of shielding (immune to bear traps, spear traps and wounded legs), crystal shield (never hinders casting), shield of drain resistance, **shield of acid resistance** (Batch 353, "bright green shield", AC 2, MC1, 50 wt, 300 zm), plain, runed and dwarvish **bracers** (never hinder casting); the small shield, shield of mobility and the venom, ice, flame, lightning and drain resistance shields do not count as heavy for casting (Batch 19, 25, 31, 37, 174, 195, 284, 298, 301).
- **Gloves** (Batch 379): the shuffled looks now matter: **old gloves** cannot rust, rot, burn or corrode, **padded gloves** give 1 more AC, and **fencing gloves** give +3 to hit with melee weapons and thrown or fired missiles.
- **Belts** (Batch 376; from dNetHack): a new armor slot, worn and removed with W and T like other armor, independent of cloaks and body armor, about 6 in 100 random armor pieces (taken from plain body armor, chiefly leather scale armor). Six kinds with shuffled appearances (segmented, articulated, braced, lumpy, bumpy, wide): **belt of power** (strength 25), **belt of weakness** (strength 3, or 14 if gauntlets of power or the Sword of Kas would have made it 25; cursed nine times in ten), **belt of carrying** (carrying capacity +25% blessed, +12.5% uncursed, -25% cursed), **belt of weight** (adds 500 to your load; cursed nine times in ten), **utility belt** (keeps scrolls, potions and wands in your open pack safe from water, fire, cold and lightning), and the **kidney belt** (AC 1, MC1, the only one that can be enchanted). Power and weakness are identified on wearing; carrying and weight when your encumbrance changes. A belt falls off a form that cannot wear armor.
- **Shirts:** the **arming doublet**, a padded cloth shirt worn under body armor (AC 1, weight 30, price 125 zm, as rare as the T-shirt) (Batch 273).
- **Magic markers:** generated at random again (probability 10 among tools, about 1 tool in 100), so they can turn up on the floor, in shops and on monsters; also 1 Wizard in 10 and 1 Witch in 10 starts with one, as do (as in NetHack 5.0) 1 Monk in 4, 1 Priest in 5, about 1 Archeologist in 7 and 1 Tourist in 23 (Batch 332), starting markers having the vanilla 19 to 22 charges (Batch 333) while found, guaranteed ones keep the usual 30 to 99, Vecna's chest always holds an uncursed one, and a chest in the Rat Sewers holds a cursed one half the time (Batch 326). The **bag of poo** was removed and its probability shared among the other tools.
- **Healthstone** (Batch 337): a new gray stone (looks like the other gray stones, as common as a luckstone), always generated cursed, though like a luckstone and unlike a loadstone it can be dropped. Carried, it adds to the level and Constitution that natural hit point recovery goes by: +2 blessed, +1 uncursed, -2 cursed. Several do not add up (the best counts), but it does add to a ring of regeneration, Vilya or an amulet of wound closure, which are separate extra recovery.
- **Amulets:** amulet of flying, amulet of guarding, **amulet of wound closure** (a crescent-shaped one in the random pool; it regenerates your hit points exactly like a ring of regeneration, burns the same extra food, and does not stack with the ring; Batch 320).
- **The City of the Gugs** (Batch 346): a one-level branch off the third or fourth level of Gehennom (the down stairs there lead to it; it is never on a special level). A dark, walled city of cyclopean blocks around the **Tower of Koth**, held by about 16 **gugs** with 4-8 **shoggoths** (sometimes a giant one), 5-7 **bandersnatchim** and a band of **merozalghi**, with ice traps, land mines, spiked pits and magic traps in the streets. Its walls cannot be dug. The Tower's inner vault (reached by a secret door) holds the gugs' hoard: a chest with a potion of gain level, a scroll of charging, two rings, two wands, an amulet and six gems, plus gold and more gems on the floor.
- **Ice trap** (Batch 344, a `^` in bright cyan, **Gehennom only**): the cold counterpart of the fire trap. "A column of ice erupts from the floor!" does 2d4 cold damage (less if you resist cold, little if you are fully resistant), wears away at your maximum hit points like a fire trap and may freeze and shatter your potions. Monsters caught in one are hurt the same way, and cold resistant ones avoid it.
- **From NetHack 5.0** (Batch 343): the **Castle** no longer makes master liches or arch-liches, and its wand-of-wishing chest also holds a potion of gain level (any beatitude); **summon nasties** never summons anything as difficult as its caster or more; monsters (pets, gelatinous cubes) that eat a corpse can gain **fire, cold, sleep, disintegration, shock or poison resistance** from it; peaceful demon princes turn hostile if you wield **Demonbane**, as with Excalibur; drinking a **potion of hallucination** sometimes gives a moment of **enlightenment** (blessed 1 in 3, uncursed 1 in 6); a **blessed potion of polymorph** lets you choose what you become; an **amulet of restful sleep** heals you much faster while you sleep (1 hit point a turn, plus 1 per 10 levels); a worn **ring of aggravate monster** raises the level difficulty by 15 (tougher monsters, more gold); an Archeologist's **fedora** is worth +1 Luck that does not time out; the **wand of make invisible** only ever gave temporary invisibility here; the **dwarvish cloak** is MC1 (leather cloaks already were) and, like an **extrinsic resistance** (worn ring, armor or artifact), protects your pack from fire, cold and shock damage nine times in ten, and otherwise **weaker attacks destroy fewer items** (up to a third of a stack for strong ones, as before); and **amnesia** no longer forgets the map, traps or what you know about objects, but makes you forget part of your **skill training** and some **spells**.
- **Aklys** (Batch 342, from NetHack 5.0): a wielded aklys can be thrown (`t`) at a range of at most 4 squares and returns to your hand (99% of the time it comes back, and 99% of those it is caught if you are not confused, stunned, blind, hallucinating or fumbling; otherwise it lands at your feet or hits your arm). Thinking monsters with hands and a weapon attack (gnome lords and kings, dwarves, orcs and so on) that wield an aklys throw it at you from up to 4 squares away in the same way.
- **Attribute rings** (Batch 340): **gain dexterity**, **gain intelligence** and **gain wisdom** join gain strength and gain constitution: chargeable, their enchantment is added to the attribute while worn, and as likely as any other ring.
- **Ring of acid resistance** (Batch 353, "tungsten ring" before shuffling, 150 zm, rare: about 1.2% of rings): acid resistance while worn; dropped in a sink, "The water basically flows correctly now."
- **Ring of witchcraft** (Batch 351, "alexandrite ring" before shuffling, 100 zm, about 3% of rings): cuts the Pw-to-hunger cost of casting by **75%** (on top of any Intelligence reduction; it still costs normal ring hunger), makes **spellbooks easier to read** (+4 to your reading ability, which also softens the "difficult to comprehend" warning) and gives a **second try** when you attempt to write a scroll or spellbook you do not know.
- **Ring of wizardry** (Batch 350, "titanium ring" before shuffling, 200 zm, rare: about 1.2% of rings, a third as common as the others): takes off the casting penalty for every spell, **8 if blessed, 4 if uncursed, nothing if cursed** (the same penalty a quarterstaff, athame or staff takes 4 from; they add together, and two rings count as the better one). It is a boon for hopeless casters and can make a Priest nearly failure-proof on easy spells. Not chargeable.
- **Rings:** **ring of shielding** (chargeable; a worn ring takes its enchantment off the damage of every melee hit or missile, on top of the damage reduction from negative AC and from plate-style armor, never below 1 point; two rings do not stack, only the better one counts; a **negative** ring instead adds that many points to every hit; Batch 321, 322).
- **Five destructive spells outside the attack school** (Batch 377): **holy smite** (clerical, level 6, aimed at the first monster in line; 6d12 damage, and half the time the target is disintegrated unless it resists disintegration or its magic resistance holds), **true strike** (divination, level 6; your next melee blow that connects strikes a weakness for four times its damage, every bonus included, and always springs the instant kills of Ichigeki, the Vorpal Blade and the Katana of Masamune), **mindburn** (enchantment, level 6; the target is charmed, and if it resists, or has no mind to charm, it takes 6d10 damage, halved by magic resistance), **exile** (escape, level 7; half the time the target is banished to nowhere and dies, otherwise it is teleported away as with the spell of teleport away; the Riders, the Wizard and quest leaders and nemeses are always only teleported), and **power surge** (healing, level 6; destroys an undead outright, but the greater undead (level 12 and up, lords and princes, uniques such as Vlad and the Kuei-jin) resist and take 6d12 damage instead, and anything else takes 4d8). Each is a spellbook of probability 6 (30 points in all, taken from force bolt, sleep, magic missile, healing and create monster). Holy smite, mindburn, exile and power surge are targeted: you pick a monster or square in view (up to 10 squares away) and the spell takes effect on whatever is there, like the other position-picked spells; picking your own square casts it on yourself.
- **Spellbooks known by skill** (Batch 372, from NetHack 5.0): Wizards learn what spellbooks look like as they train in each spell school: unskilled up to level 1, basic up to level 3, skilled up to level 5, expert up to level 7 (so a new Wizard knows every level 1 book and the attack and enchantment books up to level 3).  Bards and Witches get a lesser version: nothing at unskilled, then level 1 at basic, level 3 at skilled and level 5 at expert.  There is no message.  In exchange a Wizard no longer has the better odds when writing an *unknown* spellbook (it is the same 1 in 15 as everyone else); the bonus for unknown scrolls stays.
- **Sokoban's first level** (Batch 371): the wand there is always a wand of striking (uncursed), so a trapped boulder can be shattered, at the usual Luck penalty, and it is a way out of trouble like the two scrolls of earth.
- **Supply chests and the Mines food bonus** (Batch 370, from NetHack 5.0): on every level above the Oracle, three times in four, one ordinary room holds a **supply chest** (two thirds a chest, one third a large box, five in six locked) with an early-game survivability item: half the time a potion of healing (half of those two potions), otherwise extra healing, speed, gain energy, enchant weapon or armor, confuse monster, scare monster, **identify**, a wand of digging or a spellbook of healing; at least one uncursed item, a one-in-five chance of each further one, and two times in three one more random item (food, weapon, armor, gem, scroll, potion, ring or a low-level spellbook).  The level with the Gnomish Mines branch always has a food ration, cram ration or lembas wafer in one room.
- **Ring generation odds** (Batch 369): chargeable rings (protection, increase accuracy and damage, the gain-attribute rings, carrying) are 1 in 10 cursed (about 88% of those negative), 1 in 10 blessed (always positive) and 8 in 10 uncursed (3 in 4 positive, 1 in 4 negative), so about 29% are negative where it used to be 47.5%; teleportation, polymorph, aggravate monster and hunger stay 90% cursed; every other ring is 1/12 cursed, 1/12 blessed and 10/12 uncursed.  **Self-identification** (Batch 369): gloves of expertise when you put them on, jumping boots the first time you jump with them (not for Knights, who could already jump), a ring of carrying when it changes your encumbrance level; the gauntlets of haste already identify when you speed up.
- **Rings of celerity, carrying and energy** (Batch 362, "palladium", "spinel" and "crystal" rings): celerity gives very fast like speed boots; carrying adds 5% to your carrying capacity per point of enchantment (negative rings subtract) and can be charged (and identifies itself the moment putting it on or taking it off changes your encumbrance level); energy regenerates Pw like an amulet of power.  Celerity and energy cost extra hunger, the same as a ring of regeneration.
- **Acid rain** (Batch 367): silktails rain acid on you from a distance (1d8 damage) and each cast weakens your armor class by 1, to a limit of 5, for 4d4 more turns; the cast has a 5% chance to corrode what you wear or wield (blocked nine times in ten by extrinsic acid resistance or a dwarvish cloak).
- **Pets breathe** (Batch 366): a pet dragon, lightning cat or other breather uses its breath weapon on a hostile monster it is lined up with, unless you or a friendly monster is anywhere on the line.
- **Monsters wear rings** (Batch 365): protection, increase damage and increase accuracy (only if enchanted above +0), regeneration, invisibility, free action, see invisible, and poison, cold, fire, shock and acid resistance.  Each works for the monster as it does for you (a ring of free action stops paralysis and sleep, increase damage adds to every physical blow, and so on).  Monsters must still pick the rings up first.
- Armor now soaks damage: some pieces take a point off every melee hit (Batch 167, 168); Dexterity affects AC.

## Other items

- **Food:** jerky, grapefruit, roast chicken (a chicken killed or cooked by fire or lightning), charred newt (Batch 22, 92, 157). Old non-corpse food only rots when it really is old.
- **Tools and containers:** **cauldron** (brew, stew, scry), **scroll case** (holds scrolls only; they weigh 1 each), broom (a ridden weapon-tool), lenses of searching (Batch 139, 195, 204).
- **Scrolls:** **ice** (aimed frost blast), **flood**, **antimagic**, **shocking grasp**, **repair**; scrolls of fire are now aimed (Batch 20, 95-96, 107, 184, 214). Destroy armor works as in NetHack 5.0 and is rarer (Batch 166, 189).
- **Perseus's statue** (Medusa's level): the blessed +2 scimitar is now a blessed **+3 saber**, and when the statue holds a sack (half the time) one time in ten it is a **bag of holding**, which has a one in twenty chance of being the **Wallet of Perseus** (Batch 295).
- **Wand of wishing:** can now be generated at random, with probability 1 in 1000 among wands (taken from sleep), always (1:1d3), and with a base price of 12500 zm so a shop's one is out of an early player's reach and takes some cleverness to get (Batch 294).
- **Spellbook warnings:** besides Wizards and Witches (for every book), Healers are warned when a spellbook is too difficult for them to read for healing books, Priests for clerical books and Ninja for escape books (Batch 300).
- **Wands:** **stasis** (freezes monsters on the level), **stinking fog**, **acid** (Batch 19, 20, 94); monsters now carry and zap stinking fog too (Batch 278).
- **Critical hits** (Batch 356): a natural 20 on the to-hit roll with a weapon (melee, thrown or fired) takes the maximum of the weapon's damage dice instead of rolling them (Batch 368, which replaced the original second roll): the dice are used once, at their highest, plus enchantment and Strength as usual; an artifact's damage dice are maximized too, but not blessed or silver damage; weapons of the axe, pick-axe and hammer skills count the maximum dice twice.  "You critically hit <monster>!", or "<Monster> gets whacked!" against a rabite, silktail or stinkbite (a *Secret of Mana* reference).
- **Priest starting spellbooks** (Batch 358): a blessed spellbook of healing plus two random blessed ones from the schools a Priest is not restricted in.
- **Object properties** after EvilHack: weapons and armor may carry properties such as flaming, freezing, shocking, venomous, draining, thundering, and ESP/searching/warning/excellence (Batch 26; the cursed fumbling and hunger properties were removed in Batch 354).  Weapons and armor both get one with chance (level difficulty / 2) in 175 and in 150.
- Many extra potion, ring, scroll and spellbook appearances; potion, scroll, glove, boot and weapon generation odds were rebalanced.

## Spells and spellbooks

- Renamed: fireball is now **flame**, cone of cold is **ice strike**.
- New attack spells: **lightning bolt**, **acid blast**, **chain lightning** (forking bolts), **poison blast** (replaces stench), **shocking grasp** (charges your melee hits).
- Other new spells: **superior healing**, **tempest** (a wand-of-wind blast).
- **Healing a pet trains it:** casting healing, extra healing or superior healing at your pet raises its apport (its willingness to fetch) by 1, 2 or 3, but only if the spell actually restores some of its HP (Batch 268).
- Spellbooks that are not cursed announce themselves before you commit to reading (Batch 188). The Bard, Tourist, Pirate, Witch and Priest each have tailored casting rules.

## Rules and balance changes

- **Races** get racial launcher and melee bonuses, new stat maximums, and racial armor (humans too) (Batch 127, 193, 195); dwarvish bracers count as dwarvish armor for dwarves, and runed bracers as elven armor for elves (Batch 269, 270).
- **Shops:** mimic shops exist, drow can keep scroll and spellbook shops, and Tourists are overcharged only until level 8 (Batch 118, 164, 216, 217).
- **Combat:** bare-handed hits can double (Batch 16), blessed weapons hurt every `i`, `V` and `z` monster too (Batch 189), Sunsword and Werebane actually apply their bonuses (Batch 52), silver does 2d6 (Batch 101).
- **Monster changes:** Mephistopheles is a demon prince, slower and no longer covetous; the energy vortex's passive shock was reduced (Batch 250); glue golems, giant solifuges and merozalghi breath were toned down.
- **Small rules** (Batch 379): water trolls hit by cold (a wand, a spell or Frostbrand) may become ice trolls, and ice trolls hit by fire water trolls; the flash of an exploding yellow light hurts gremlins that can see it; walking shoes (low boots) left on the floor sometimes shuffle a square by themselves; a single gold piece thrown upward comes up heads or tails; sitting on a throne when everything you carry is already identified gives the effect of a wand of enlightenment in place of an identify; a wand of nothing dipped into a potion of gain ability becomes a random other wand; and at Skilled or better in matter, a hero with polymorph control who casts polymorph at a monster is asked what to turn it into (the chance is 100 less 8 per level of difference between the monster and the form chosen, at least 5).
- **From NetHack 5.0:** blessed teleportation gives control, curing legs, burning oil cures sliming, vomiting on an altar angers the god, ring of stealth leaves no tracks, pyrolisk eggs explode, potions break on hot ground (Batch 16).
- **Bug fixes** from NetHack 3.6.x and 5.0 (shop fixes, `mons[-1]` fixes, ray bounds, lamp messages, and more) are in Batches 1-14.

## Interface, commands and options

- **Commands:** `#vanquished`, `#genocided`, `#toggle` (flip a boolean option), `#annotate` / `M-A` (level notes as in NetHack 5.0, with the overview menu and `m#overview`), `#hex` and `#familiar` for Witches, an item-actions menu (`i`, then an item), farlook shows asleep/can't move/meditating, monster size in probing (Batch 15, 17, 18, 252).
- **Options:** `swimconfirm`, `trapconfirm`, `name:value` booleans with change feedback, **`reroll`** (reroll the whole starting character, Batch 232), and the `monkeyname`, `parrotname` and `familiarname` options (Batch 231).
- **Debug and testing:** `util/stress_test.py` runs corpse, item and item-use stress tests against a build (Batch 74-76, 229).

## Easter eggs and flavor

- **More text** (Batch 379): two new random engravings ("ERAU QSSI DLRO WEHT", the prophets on the subway walls), three new gravestone inscriptions (Casper, Cyrus and Glenn, and Sun Microsystems), two new vampire quotes, a new scroll label (**XYZZY**) and 28 more things a hallucinating hero sees a breath weapon as.

- **Hallucination:** dozens of extra monster names (for example *FDIV bug*, *SPARC bug*, *sewer mouse*, *metabble*, *mad onion*, *gaag keeper*, *bunnit*), extra colors, and a new glow color; a hallucinating gain-ability potion that raises Intelligence gives two points and "One fart smeller, they smelled fart!".
- Breaking a wand of wind while hallucinating, reading create monster while confused and hallucinating ("BEEEEEEEEEEEEEEEEES!"), "Splork!" for thrown fruit, bandersnatchim, graves reading "Apres moi, le deluge", a failed spell may say "The air around you crackles as you goof up."
- A hero hears a distant "bamf!" when an unseen monster teleports away (Batch 249).
- A male Pirate named Edward Teach, or a female one named Grainne Mhaol, starts with a second cutlass (Batch 239).
- A new true rumor about mimics (Batch 152).

**AppKit tiled interface** (Batch 387). A new graphical window port, `appkit`, in `win/appkit`: tiles, a scrolling map, a message and status area, menus drawn over the map. Builds as `JadeHack.app` for macOS 12 and later (`win/appkit/macos/build-app.sh`, or the Xcode project beside it) and, untested so far, for OPENSTEP 4.2. On OPENSTEP the build also makes a `JadeHack.app` wrapper for the Workspace Manager, installed in `/usr/local/Apps`. See `win/appkit/README.md`.

**AppKit windows** (Batch 392). Besides the game window the AppKit interface has an options window that edits `~/.jadehackrc` in place and applies changes to the running game, a help window (the Guidebook, this file, the README and the game's help files, with search), a controls palette for the extended commands and moving, scores and endings windows, and a title picture drawn from the tiles at start-up (`splash_screen`). The AppKit status line shows all of its fields in colour (`statuscolors`), and the map has left and bottom scroll bars when it does not fit.

The Castle is no longer always the same: it has six layouts (the classic one 40% of the time and five new ones, from Red kangaroo's Castle YANI plus a Battlefield of our own: the Labyrinth, the Bog, the Lake, the Gorge and the Battlefield), and the wand of wishing is no longer in the Castle's tower: every layout has a ladder up, inside the walls, to **the Keep**, a two-level branch (a garrison and then the Royal Vault, where the wand now is, in a chest in a sanctum behind a secret door).

**A pile of small changes** (Batch 400). Archeologists have a lesser `#lore` that judges the enchantment of weapons and armor; `slotlocks:<letters>` keeps new items out of the inventory letters you want to reserve; `juicename:<name>` names fruit juice separately from the fruit; energy regeneration depends on the role (Wizards fastest, then Priests, Healers, Bards and Witches, with Cavemen, Barbarians and Samurai slowest) and some roles regain extra points; Cavemen can always squeeze through a diagonal gap; dragon scale mails have their own armor classes; Werebane is a ring; gifts from your god are known to be blessed; a Wizard is first given the spellbook of magic missile; the Wizard of Yendor can be fooled by a fake Amulet once and taunts you with how you died before; praying with enemies crowding you can bring lightning from above; a wielded spellbook lets you cast a forgotten spell more cheaply and more strongly; rings of regeneration run on Pw instead of food; unique monsters resist polymorph; bone devils summon skeletons and barbed devils have a passive barb attack; the orange mold; the acid trap, which replaces the rust trap in Gehennom; and a good many one-line details (Koshchei from the Book of the Dead, the python's fjords, lizard brains against stoning, a staircase tumble when you pass out on stairs, "It is hot in here.", skeletons in closets, a stricter armor class table, and so on). See PORTING-5.0.md, Batch 400.

**More changes** (Batch 401). You can be **poisoned**: a poisonous bite, sting or missile now also leaves poison in your blood that costs a hit point a turn for several turns (it adds up, to a limit); a unicorn horn, an amethyst eaten by a rock-eating form, a potion of healing, extra healing or full healing, the spell of cure sickness, or restored hit points from a prayer cure it, and a prayer also treats being poisoned as minor trouble. The **belt of versatility** (a studded belt) treats every weapon skill as Basic, or Skilled if you also wear gloves of expertise. A **talisman stone** (a gray stone) in your pack takes a curse-items effect in your place, losing a level of blessedness, and crumbles when it was already cursed. A potion of **restore ability** gives back lost maximum Pw, a potion of **gain energy** refills at least half your Pw (three quarters if blessed) and only raises the maximum when it would overflow, force bolt cast at Skilled or better knocks its target back, fish can be brain food, and your god never gives the same weapon or kind of armor twice. Potions of water are known from the start, Samurai start with a knife, and Gehennom has its own sounds. On Hanukkah an oil lamp burns an eighth as fast, and on Halloween a bag of tricks sometimes spits out candy. The Rat Sewers and the two fake Wizard's Towers are gone: a secret door on the east side of the real tower's bottom floor lets you walk straight in. See PORTING-5.0.md, Batch 401.

**Asmodeus's lair is rebuilt** (Batch 403, from SpliceHack's version, which follows the Lethe patch's map). It is no longer a maze: you arrive in a hall in the south-east and have to find your way west to the demon prince. An outer room of fire, magic and anti-magic traps, a kennel of four hell hounds, a hall of fountains with demons and vampires, and a stepped block of pits stocked with lemures lie in between, with a river across the level that you cross by two drawbridges (open them with a wand of opening, a knock spell or the right tune, or smash them with force bolt or striking). Past the pits come a false throne room with a giant mimic posing as the stairs, a little room of two sleeping barbed devils on squeaky boards and fire traps, and finally the real throne room, where Asmodeus stands between two sleeping mariliths (Voran and Joggeruuth) and two sleeping succubi, next to a sleeping incubus on the throne. Winding secret passages lead to a treasure room with an amulet of change, a cursed ring of hunger and three piles of 500 gold, each with a demon and a cursed named gem. Abigor and Buer are still found here half the time each. The floor and the walls cannot be dug, and you cannot teleport on the level.

**The Wizard's Tower is a branch** (Batch 405). It no longer stands in a stretch of three maze levels in the main line of Gehennom. Somewhere on a plain level between Mephistopheles' fortress and Asmodeus's lair (never on a special level, and never from Asmodeus's lair on down) there is a second way up: the **up stairs to The Wizard's Tower**, a branch three levels high that is only the tower and solid rock around it. You come in by the stairs down in the entry chamber of the bottom floor; the floors are joined by ladders, as before, and Rodney and the Book of the Dead are on the top floor. The moats, the morgue, the zoo and the beehive are unchanged. Because the three floors are no longer part of the main line, Gehennom is **20 to 23 levels** (it was 21 to 24), which leaves about as many plain cave levels as before. The tower floors keep their own depth numbers above the branch level, so the monsters on them are as hard as the level they are entered from.

**Green and orange dragon armor** (Batch 406). Green dragon scale mail and green dragon scales also give **sickness resistance** (immunity to illness) while worn, on top of poison resistance, and orange dragon scale mail and orange dragon scales also give **warning** (nearby hostile monsters show as numbers) on top of sleep resistance.

