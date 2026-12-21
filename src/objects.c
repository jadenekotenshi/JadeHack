/*	SCCS Id: @(#)objects.c	3.4	2002/07/31	*/
/* Copyright (c) Mike Threepoint, 1989.				  */
/* NetHack may be freely redistributed.  See license for details. */

#ifndef OBJECTS_PASS_2_
/* first pass */
struct monst { struct monst *dummy; };	/* lint: struct obj's union */
#include "config.h"
#include "obj.h"
#include "objclass.h"
#include "prop.h"
#include "skills.h"

#else	/* !OBJECTS_PASS_2_ */
/* second pass */
#include "color.h"
#  define COLOR_FIELD(X) X,
#endif	/* !OBJECTS_PASS_2_ */


/* objects have symbols: ) [ = " ( % ! ? + / $ * ` 0 _ . */

/*
 *	Note:  OBJ() and BITS() macros are used to avoid exceeding argument
 *	limits imposed by some compilers.  The ctnr field of BITS currently
 *	does not map into struct objclass, and is ignored in the expansion.
 *	The 0 in the expansion corresponds to oc_pre_discovered, which is
 *	set at run-time during role-specific character initialization.
 */

#ifndef OBJECTS_PASS_2_
/* first pass -- object descriptive text */
# define OBJ(name,desc) name,desc
# define OBJECT(obj,bits,prp,sym,prob,dly,wt,cost,sdam,ldam,oc1,oc2,nut,color) \
	{obj}

NEARDATA struct objdescr obj_descr[] = {
#else
/* second pass -- object definitions */

# define BITS(nmkn,mrg,uskn,ctnr,mgc,chrg,uniq,nwsh,big,tuf,dir,sub,mtrl) \
	nmkn,mrg,uskn,0,mgc,chrg,uniq,nwsh,big,tuf,dir,mtrl,sub /* SCO ODT 1.1 cpp fodder */
# define OBJECT(obj,bits,prp,sym,prob,dly,wt,cost,sdam,ldam,oc1,oc2,nut,color) \
	{0, 0, (char *)0, bits, prp, sym, dly, COLOR_FIELD(color) \
	 prob, wt, cost, sdam, ldam, oc1, oc2, nut}
# ifndef lint
#  define HARDGEM(n) (n >= 8)
# else
#  define HARDGEM(n) (0)
# endif

NEARDATA struct objclass objects[] = {
#endif
/* dummy object[0] -- description [2nd arg] *must* be NULL */
	OBJECT(OBJ("strange object",(char *)0), BITS(1,0,0,0,0,0,0,0,0,0,0,P_NONE,0),
			0, ILLOBJ_CLASS, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0),

/* weapons ... */
#define WEAPON(name,app,kn,mg,bi,prob,wt,cost,sdam,ldam,hitbon,typ,sub,metal,color) \
	OBJECT( \
		OBJ(name,app), BITS(kn,mg,1,0,0,1,0,0,bi,0,typ,sub,metal), 0, \
		WEAPON_CLASS, prob, 0, \
		wt, cost, sdam, ldam, hitbon, 0, wt, color )
#define PROJECTILE(name,app,kn,prob,wt,cost,sdam,ldam,hitbon,metal,sub,color) \
	OBJECT( \
		OBJ(name,app), \
		BITS(kn,1,1,0,0,1,0,0,0,0,PIERCE,sub,metal), 0, \
		WEAPON_CLASS, prob, 0, \
		wt, cost, sdam, ldam, hitbon, 0, wt, color )
#define BOW(name,app,kn,prob,wt,cost,hitbon,metal,sub,color) \
	OBJECT( \
		OBJ(name,app), BITS(kn,0,1,0,0,1,0,0,0,0,0,sub,metal), 0, \
		WEAPON_CLASS, prob, 0, \
		wt, cost, 2, 2, hitbon, 0, wt, color )

/* Note: for weapons that don't do an even die of damage (ex. 2-7 or 3-18)
 * the extra damage is added on in weapon.c, not here! */

#define P PIERCE
#define S SLASH
#define B WHACK

/* missiles */
PROJECTILE("arrow", (char *)0,
		1, 18, 1, 2, 6, 6, 0, IRON, -P_BOW, HI_METAL),
/* a heavy, narrow head that punches through: +3 to hit */
PROJECTILE("bodkin arrow", "heavy-headed arrow",
		0,  8, 1, 4, 6, 6, 3, IRON, -P_BOW, HI_METAL),
PROJECTILE("elven arrow", "runed arrow",
		0, 19, 1, 2, 7, 6, 0, WOOD, -P_BOW, HI_WOOD),
PROJECTILE("orcish arrow", "crude arrow",
		0, 18, 1, 2, 5, 6, 0, IRON, -P_BOW, CLR_BLACK),
PROJECTILE("silver arrow", (char *)0,
		1, 15, 1, 5, 6, 6, 0, SILVER, -P_BOW, HI_SILVER),
PROJECTILE("ya", "bamboo arrow",
		0, 15, 1, 4, 7, 7, 1, METAL, -P_BOW, HI_METAL),
/* special arrows: see thitmonst() */
PROJECTILE("lucky arrow", "shimmery green arrow",
		0,  2, 1, 40, 8, 8, 0, METAL, -P_BOW, CLR_BRIGHT_GREEN),
PROJECTILE("burst arrow", "shimmery blue arrow",
		0,  1, 1, 30, 4, 4, 0, METAL, -P_BOW, CLR_CYAN),
PROJECTILE("sleep arrow", "narrow arrow",
		0,  1, 1, 30, 4, 4, 0, METAL, -P_BOW, CLR_MAGENTA),
PROJECTILE("crossbow bolt", (char *)0,
		1, 39, 1, 2, 6, 6, 0, IRON, -P_CROSSBOW, HI_METAL),
PROJECTILE("silver crossbow bolt", (char *)0,
		1, 8, 1, 4, 6, 6, 0, SILVER, -P_CROSSBOW, HI_SILVER),

WEAPON("dart", (char *)0,
	1, 1, 0, 30,  1,  2,  4,  4, 0, P,   -P_DART, IRON, HI_METAL),
WEAPON("shuriken", "throwing star",
	0, 1, 0, 30,  1,  5,  6,  6, 1, P,   -P_DART, IRON, HI_METAL),
WEAPON("boomerang", (char *)0,
	1, 1, 0, 13,  5, 20, 10, 10, 0, 0,   -P_BOOMERANG, WOOD, HI_WOOD),

/* spears */
WEAPON("spear", (char *)0,
	1, 1, 0, 28, 30,  3,  8,  8, 0, P,   P_SPEAR, IRON, HI_METAL),
WEAPON("elven spear", "runed spear",
	0, 1, 0, 10, 30,  3,  9,  8, 0, P,   P_SPEAR, WOOD, HI_WOOD),
WEAPON("orcish spear", "crude spear",
	0, 1, 0, 13, 30,  3,  7,  8, 0, P,   P_SPEAR, IRON, CLR_BLACK),
WEAPON("dwarvish spear", "stout spear",
	0, 1, 0, 12, 30,  3, 10,  8, 0, P,   P_SPEAR, IRON, HI_METAL),
WEAPON("silver spear", (char *)0,
	1, 1, 0,  6, 30, 40,  8,  8, 0, P,   P_SPEAR, SILVER, HI_SILVER),
WEAPON("javelin", "throwing spear",
	0, 1, 0, 12, 20,  3,  6,  6, 0, P,   P_SPEAR, IRON, HI_METAL),

WEAPON("trident", (char *)0,
	1, 0, 0, 10, 25,  5,  8,  6, 0, P,   P_SPEAR, IRON, HI_METAL),
						/* +1 small, +2d4 large */

/* blades */
WEAPON("dagger", (char *)0,
	1, 1, 0, 21, 10,  4,  4,  3, 2, P,   P_DAGGER, IRON, HI_METAL),
WEAPON("elven dagger", "runed dagger",
	0, 1, 0, 10, 10,  4,  5,  3, 2, P,   P_DAGGER, WOOD, HI_WOOD),
WEAPON("orcish dagger", "crude dagger",
	0, 1, 0, 10, 10,  4,  3,  3, 2, P,   P_DAGGER, IRON, CLR_BLACK),
WEAPON("silver dagger", (char *)0,
	1, 1, 0,  8, 10, 40,  4,  3, 2, P,   P_DAGGER, SILVER, HI_SILVER),
WEAPON("athame", (char *)0,
	1, 1, 0,  3, 10,  4,  4,  3, 2, S,   P_DAGGER, IRON, HI_METAL),
/* school athames: a plain athame that helps one school of spell, as the
 * school staves do (spell.c); the same "athame" until identified */
WEAPON("athame of divination", "athame", 0, 0, 0, 1, 10, 300,  4,  3, 2, S, P_DAGGER, IRON, HI_METAL),
WEAPON("athame of healing", "athame", 0, 0, 0, 1, 10, 300,  4,  3, 2, S, P_DAGGER, IRON, HI_METAL),
WEAPON("athame of holiness", "athame", 0, 0, 0, 1, 10, 300,  4,  3, 2, S, P_DAGGER, IRON, HI_METAL),
WEAPON("athame of matter", "athame", 0, 0, 0, 1, 10, 300,  4,  3, 2, S, P_DAGGER, IRON, HI_METAL),
WEAPON("athame of escape", "athame", 0, 0, 0, 1, 10, 300,  4,  3, 2, S, P_DAGGER, IRON, HI_METAL),
WEAPON("athame of battle", "athame", 0, 0, 0, 1, 10, 300,  4,  3, 2, S, P_DAGGER, IRON, HI_METAL),
WEAPON("athame of enchantment", "athame", 0, 0, 0, 1, 10, 300,  4,  3, 2, S, P_DAGGER, IRON, HI_METAL),
WEAPON("scalpel", (char *)0,
	1, 1, 0,  0,  5,  6,  3,  3, 2, S,   P_DAGGER, METAL, HI_METAL),
WEAPON("knife", (char *)0,
	1, 1, 0, 10,  5,  4,  4,  3, 0, P|S, P_DAGGER, IRON, HI_METAL),
/* a curved Gurkha blade: a dagger that cuts like a short sword */
WEAPON("kukri", (char *)0,
	1, 1, 0,  3, 10,  8,  6,  6, 2, S,   P_DAGGER, IRON, HI_METAL),
WEAPON("main gauche", (char *)0,
	1, 1, 0, 11, 10,  6,  4,  3, 0, P|S, P_DAGGER, IRON, HI_METAL),
WEAPON("stiletto", (char *)0,
	1, 1, 0,  6,  5,  4,  4,  4, 2, P|S, P_DAGGER, IRON, HI_METAL),
WEAPON("worm tooth", (char *)0,
	1, 0, 0,  0, 20,  2,  2,  2, 0, 0,   P_DAGGER, 0, CLR_WHITE),
WEAPON("crysknife", (char *)0,
	1, 0, 0,  0, 20,100, 10, 10, 3, P,   P_DAGGER, MINERAL, CLR_WHITE),
/* a curved reaping blade: -1 to hit when thrown (see thitmonst) */
WEAPON("sickle", (char *)0,
	1, 0, 0,  8, 30,  6,  6,  3, 0, S,   P_DAGGER, IRON, HI_METAL),

/* the small axes get a to-hit bonus: their heads bite through armor */
WEAPON("hatchet", (char *)0,
	1, 0, 0, 16, 30,  8,  6,  4, 1, S,   P_AXE, IRON, HI_METAL),
WEAPON("fighting axe", (char *)0,
	1, 0, 0, 16, 50, 15,  8,  8, 2, S,   P_AXE, IRON, HI_METAL),
WEAPON("dwarvish bearded axe", "broad bearded axe",
	0, 0, 0,  3, 70, 25,  8, 10, 0, S,   P_AXE, IRON, HI_METAL),
WEAPON("battle-axe", "double-headed axe",
	0, 0, 1, 12,120, 40,  8,  6, 0, S,   P_AXE, IRON, HI_METAL),
						/* "double-bitted" ? */

/* swords */
WEAPON("short sword", (char *)0,
	1, 0, 0, 14, 30, 10,  6,  8, 0, P,   P_SHORT_SWORD, IRON, HI_METAL),
WEAPON("elven short sword", "runed short sword",
	0, 0, 0, 11, 30, 10,  8,  8, 0, P,   P_SHORT_SWORD, WOOD, HI_WOOD),
WEAPON("orcish short sword", "crude short sword",
	0, 0, 0, 11, 30, 10,  5,  8, 0, P,   P_SHORT_SWORD, IRON, CLR_BLACK),
WEAPON("dwarvish short sword", "broad short sword",
	0, 0, 0, 11, 30, 10,  7,  8, 0, P,   P_SHORT_SWORD, IRON, HI_METAL),
WEAPON("silver short sword", (char *)0,
	0, 0, 0, 11, 30, 10,  6,  8, 0, P,   P_SHORT_SWORD, SILVER, HI_SILVER),
/* a parrying blade: like the main gauche, adds its enchantment to AC */
WEAPON("swordbreaker", (char *)0,
	1, 0, 0,  5, 30, 20,  6,  6, 0, P,   P_SHORT_SWORD, IRON, HI_METAL),
WEAPON("scimitar", "curved sword",
	0, 0, 0, 11, 40, 15,  8,  8, 1, S,   P_CURVED_SWORD, IRON, HI_METAL),
WEAPON("orcish scimitar", "crude curved sword",
	0, 0, 0,  1, 40, 15,  6,  8, 0, S,   P_CURVED_SWORD, IRON, CLR_BLACK),
WEAPON("silver saber", (char *)0,
	1, 0, 0,  6, 40, 75,  8,  8, 0, S,   P_CURVED_SWORD, SILVER, HI_SILVER),
/* new curved swords */
WEAPON("falchion", (char *)0,
	1, 0, 0,  8, 30, 20,  7,  7, 0, S,   P_CURVED_SWORD, IRON, HI_METAL),
/* the Pirate's sword: a falchion by another name; Reaver is one */
WEAPON("cutlass", (char *)0,
	1, 0, 0,  4, 30, 20,  7,  7, 0, S,   P_CURVED_SWORD, IRON, HI_METAL),
WEAPON("silver cutlass", (char *)0,
	1, 0, 0,  8, 30, 60,  6,  6, 0, S,   P_CURVED_SWORD, SILVER, HI_SILVER),
WEAPON("crysteel falchion", "crystal falchion",
	0, 0, 0,  1, 45,150,  8,  8, 1, S,   P_CURVED_SWORD, GEMSTONE, CLR_BRIGHT_CYAN),
WEAPON("kriegsmesser", (char *)0,
	1, 0, 1, 12,120, 45,  8,  6, 0, S,   P_TWO_HANDED_SWORD, IRON, HI_METAL),
						/* +d8 small (2d8), +2d6 large (3d6) */
WEAPON("saber", (char *)0,
	1, 0, 0, 12, 40, 25, 10, 10, 0, S,   P_CURVED_SWORD, IRON, HI_METAL),
WEAPON("messer", (char *)0,
	1, 0, 0,  6, 30,  8,  6,  6, 0, S,   P_CURVED_SWORD, IRON, HI_METAL),
WEAPON("dao", "long saber",
	0, 0, 0, 12, 40, 80,  6,  6, 0, S,   P_CURVED_SWORD, IRON, HI_METAL),
						/* +d4 small and large: d6+d4 */
WEAPON("broadsword", (char *)0,
	1, 0, 0, 12, 40, 10,  4,  6, 0, S,   P_LONG_SWORD, IRON, HI_METAL),
						/* +d4 small, +d4 large */
WEAPON("elven broadsword", "runed broadsword",
	0, 0, 0, 10, 50, 10,  6,  6, 0, S,   P_LONG_SWORD, WOOD, HI_WOOD),
						/* +d4 small, +d6 large (2d6) */
WEAPON("long sword", (char *)0,
	1, 0, 0, 24, 40, 15,  8, 12, 0, S,   P_LONG_SWORD, IRON, HI_METAL),
WEAPON("rapier", (char *)0,
	1, 0, 0, 10, 30, 20, 10,  4, 1, P,   P_LONG_SWORD, IRON, HI_METAL),
/* Base artifact for Sunsword */
WEAPON("silver long sword", (char *)0,
	1, 0, 0, 2, 40, 150,  8, 12, 0, S,   P_LONG_SWORD, SILVER, HI_SILVER),
WEAPON("greatsword", "two-handed sword",
	0, 0, 1, 22,150, 50, 12,  6, 0, S,   P_TWO_HANDED_SWORD, IRON, HI_METAL),
						/* +2d6 large */
WEAPON("katana", "samurai sword",
	0, 0, 0,  8, 40, 80, 10, 12, 1, S,   P_LONG_SWORD, IRON, HI_METAL),
/* special swords set up for artifacts */
WEAPON("tsurugi", "long samurai sword",
	0, 0, 1,  1, 60,500, 16,  8, 2, S,   P_TWO_HANDED_SWORD, METAL, HI_METAL),
						/* +2d6 large */
WEAPON("runesword", "runed broadsword",
	0, 0, 0,  1, 40,300,  4,  6, 0, S,   P_LONG_SWORD, IRON, CLR_BLACK),
						/* +d4 small, +d4 large */
						/* +5d2 +d8 from level drain */

/* polearms */
/* spear-type */
WEAPON("partisan", "vulgar polearm",
	0, 0, 1,  0, 80, 10,  8,  8, 0, P,   P_POLEARMS, IRON, HI_METAL),
						/* +d8 both (2d8) */
WEAPON("ranseur", "hilted polearm",
	0, 0, 1,  0, 65,  6,  8,  8, 0, P,   P_POLEARMS, IRON, HI_METAL),
						/* +d8 both (2d8) */
WEAPON("spetum", "forked polearm",
	0, 0, 1,  0, 70,  5,  8,  8, 0, P,   P_POLEARMS, IRON, HI_METAL),
						/* +d8 both (2d8) */
WEAPON("glaive", "single-edged polearm",
	0, 0, 1,  0, 75,  6,  8,  8, 0, S,   P_POLEARMS, IRON, HI_METAL),
						/* +d8 both (2d8) */
WEAPON("lance", (char *)0,
	1, 0, 0,  8,100, 10,  6,  8, 0, P,   P_LANCE, IRON, HI_METAL),
/* axe-type */
WEAPON("halberd", "angled poleaxe",
	0, 0, 1,  8, 85, 10,  8,  8, 0, P|S, P_POLEARMS, IRON, HI_METAL),
						/* +d8 both (2d8) */
WEAPON("bardiche", "long poleaxe",
	0, 0, 1,  0, 85,  7,  8,  8, 0, S,   P_POLEARMS, IRON, HI_METAL),
						/* +d8 both (2d8) */
WEAPON("voulge", "pole cleaver",
	0, 0, 1,  0, 70,  5,  8,  8, 0, S,   P_POLEARMS, IRON, HI_METAL),
						/* +d8 both (2d8) */
WEAPON("dwarvish mattock", "broad pick",
	0, 0, 1, 13,120, 50, 12,  8,-1, B,   P_PICK_AXE, IRON, HI_METAL),

/* curved/hooked */
WEAPON("fauchard", "pole sickle",
	0, 0, 1,  0, 65,  5,  8,  8, 0, P|S, P_POLEARMS, IRON, HI_METAL),
						/* +d8 both (2d8) */
WEAPON("guisarme", "pruning hook",
	0, 0, 1,  0, 75,  5,  8,  8, 0, S,   P_POLEARMS, IRON, HI_METAL),
						/* +d8 both (2d8) */
WEAPON("bill-guisarme", "hooked polearm",
	0, 0, 1,  0, 85,  7,  8,  8, 0, P|S, P_POLEARMS, IRON, HI_METAL),
						/* +d8 both (2d8) */
/* other */
WEAPON("lucern hammer", "pronged polearm",
	0, 0, 1,  0, 85,  7,  8,  8, 0, B|P, P_POLEARMS, IRON, HI_METAL),
						/* +d8 both (2d8) */
WEAPON("bec de corbin", "beaked polearm",
	0, 0, 1,  0, 80,  8,  8,  8, 0, B|P, P_POLEARMS, IRON, HI_METAL),
						/* +d8 both (2d8) */

/* bludgeons */
WEAPON("mace", (char *)0,
	1, 0, 0, 27, 30,  5,  6,  6, 0, B,   P_MACE, IRON, HI_METAL),
/* can't be generated ranodomly; base object for Demonbane */
WEAPON("silver mace", (char *)0,
	1, 0, 0, 3, 30,  100,  6,  6, 0, B,   P_MACE, SILVER, HI_SILVER),
						/* +1 small */

WEAPON("morning star", (char *)0,
	1, 0, 0, 15, 60, 10,  4,  6, 0, B,   P_MACE, IRON, HI_METAL),
						/* +d4 small, +1 large */
WEAPON("war hammer", (char *)0,
	1, 0, 0, 15, 30,  5,  8,  6, 1, B,   P_HAMMER, IRON, HI_METAL),
WEAPON("club", (char *)0,
	1, 0, 0, 15, 30,  3,  6,  3, 0, B,   P_MACE, WOOD, HI_WOOD),
#ifdef KOPS
WEAPON("rubber hose", (char *)0,
	1, 0, 0,  0, 20,  3,  4,  3, 0, B,   P_WHIP, PLASTIC, CLR_BROWN),
#endif
WEAPON("quarterstaff", "staff", 0, 0, 1, 13, 40,  5,  8,  8, 0, B,   P_QUARTERSTAFF, WOOD, HI_WOOD),
/* the same, but silver (and so a bane of werecreatures, vampires and demons) */
WEAPON("silvered staff", (char *)0, 1, 0, 1,  2, 40, 120,  8,  8, 0, B,   P_QUARTERSTAFF, SILVER, HI_SILVER),
/* spell school staves */
WEAPON("staff of divination", "yew staff", 0, 0, 1, 5, 40, 400,  6,  6, 0, B, P_QUARTERSTAFF, WOOD, HI_WOOD),
WEAPON("staff of healing",    "ironwood staff", 0, 0, 1, 5, 40, 400,  6,  6, 0, B, P_QUARTERSTAFF, WOOD, HI_WOOD),
WEAPON("staff of holiness",   "ebony staff", 0, 0, 1, 5, 40, 400,  6,  6, 0, B, P_QUARTERSTAFF, WOOD, HI_WOOD),
WEAPON("staff of matter",     "sycamore staff", 0, 0, 1, 5, 40, 400,  6,  6, 0, B, P_QUARTERSTAFF, WOOD, HI_WOOD),
WEAPON("staff of escape",     "redwood staff", 0, 0, 1, 5, 40, 400,  6,  6, 0, B, P_QUARTERSTAFF, WOOD, HI_WOOD),
WEAPON("staff of battle",     "oaken staff", 0, 0, 1, 5, 40, 400,  6,  6, 0, B, P_QUARTERSTAFF, WOOD, HI_WOOD),
WEAPON("staff of enchantment","maple staff", 0, 0, 1, 5, 40, 400,  6,  6, 0, B, P_QUARTERSTAFF, WOOD, HI_WOOD),
/* a staff that helps every school a little (spell.c) */
WEAPON("wizard staff",        "rune-carved staff", 0, 0, 1, 4, 40, 500,  6,  6, 0, B, P_QUARTERSTAFF, WOOD, HI_WOOD),
/* two-piece */
WEAPON("aklys", "thonged club", 0, 0, 0,  3, 15,  4,  6,  3, 0, B,   P_MACE, IRON, HI_METAL),
WEAPON("flail", (char *)0, 1, 0, 0, 20, 15,  4,  6,  4, 0, B,   P_FLAIL, IRON, HI_METAL),
						/* +1 small, +1d4 large */
/* misc */
WEAPON("bullwhip", (char *)0,
	1, 0, 0,  5, 20,  4,  2,  1, 0, 0,   P_WHIP, LEATHER, CLR_BROWN),

/* bows */
BOW("bow", (char *)0,			  1, 30, 30, 60, 0, WOOD, P_BOW, HI_WOOD),
BOW("elven bow", "runed bow",	  0, 15, 30, 60, 0, WOOD, P_BOW, HI_WOOD),
BOW("orcish bow", "crude bow",  0, 20, 30, 60, 0, WOOD, P_BOW, CLR_BLACK),
BOW("yumi", "long bow",			  0,  2, 30, 60, 0, WOOD, P_BOW, HI_WOOD),
BOW("sling", (char *)0,			  1, 10,  3, 20, 0, LEATHER, P_SLING, HI_LEATHER),
BOW("atlatl", "spear-thrower",		  0,  6, 30, 30, 0, WOOD, P_NONE, HI_WOOD),
BOW("crossbow", (char *)0,		  1, 45, 50, 40, 0, WOOD, P_CROSSBOW, HI_WOOD),

#undef P
#undef S
#undef B

#undef WEAPON
#undef PROJECTILE
#undef BOW

/* armor ... */
/* IRON denotes ferrous metals, including steel.
 * Only IRON weapons and armor can rust.
 * Only COPPER (including brass) corrodes.
 * Some creatures are vulnerable to SILVER.
 */
#define ARMOR(name,desc,kn,mgc,blk,power,prob,delay,wt,cost,ac,can,sub,metal,c) \
	OBJECT( \
		OBJ(name,desc), BITS(kn,0,1,0,mgc,1,0,0,blk,0,0,sub,metal), power, \
		ARMOR_CLASS, prob, delay, wt, cost, \
		0, 0, 10 - ac, can, wt, c )
#define HELM(name,desc,kn,mgc,power,prob,delay,wt,cost,ac,can,metal,c) \
	ARMOR(name,desc,kn,mgc,0,power,prob,delay,wt,cost,ac,can,ARM_HELM,metal,c)
#define CLOAK(name,desc,kn,mgc,power,prob,delay,wt,cost,ac,can,metal,c) \
	ARMOR(name,desc,kn,mgc,0,power,prob,delay,wt,cost,ac,can,ARM_CLOAK,metal,c)
#define SHIELD(name,desc,kn,mgc,blk,power,prob,delay,wt,cost,ac,can,metal,c) \
	ARMOR(name,desc,kn,mgc,blk,power,prob,delay,wt,cost,ac,can,ARM_SHIELD,metal,c)
#define GLOVES(name,desc,kn,mgc,power,prob,delay,wt,cost,ac,can,metal,c) \
	ARMOR(name,desc,kn,mgc,0,power,prob,delay,wt,cost,ac,can,ARM_GLOVES,metal,c)
#define BOOTS(name,desc,kn,mgc,power,prob,delay,wt,cost,ac,can,metal,c) \
	ARMOR(name,desc,kn,mgc,0,power,prob,delay,wt,cost,ac,can,ARM_BOOTS,metal,c)
#define BELT(name,desc,mgc,prob,cost,ac,can,metal) \
	ARMOR(name,desc,0,mgc,0,0,prob,0,15,cost,ac,can,ARM_BELT,metal,HI_LEATHER)

/* helmets */
HELM("elven leather helm", "leather hat",
		0, 0,  0,			5, 1,  3,   8, 9, 0, LEATHER, HI_LEATHER),
HELM("gnomish helm", "little red hat",
		0, 0,  0,			5, 1,  3,   8, 9, 0, CLOTH, CLR_RED),
HELM("orcish helm", "iron skull cap",
		0, 0,  0,			5, 1, 30,  10, 9, 0, IRON, CLR_BLACK),
HELM("dwarvish iron helm", "hard hat",
		0, 0,  0,			5, 1, 40,  20, 8, 0, IRON, HI_METAL),
HELM("fedora", (char *)0,
		1, 0,  0,			0, 0,  3,   1,10, 0, CLOTH, CLR_BROWN),
HELM("cornuthaum", "conical hat",
		0, 1,  CLAIRVOYANT, 3, 1,  4,  80,10, 2, CLOTH, CLR_BLUE),
HELM("dunce cap", "conical hat",
		0, 1,  0,			1, 1,  4,   1,10, 0, CLOTH, CLR_BLUE),
/* a rare hat with a fixed appearance: AC 1, MC2, helps spellcasting (see
 * percent_success()), costs most roles a point of Charisma and gives a
 * witch a further point of AC (see find_ac()) */
HELM("witch's hat", "broad-brimmed conical hat",
		0, 1,  0,			2, 1,  4,  80, 9, 2, CLOTH, CLR_BLACK),
/* the crystal helmet is gemstone, so it does not hamper spellcasting, and its
 * appearance is fixed (NetHack 5.0) */
HELM("helm of brilliance", "crystal helmet", 
		0, 1, 0,				3, 1, 50,  50, 9, 0, GEMSTONE, CLR_WHITE),
/* With shuffled appearances... */
HELM("helmet", "plumed helmet", 
		0, 0, 0,				7, 1, 30,  10, 9, 0, IRON, HI_METAL),
HELM("helm of opposite alignment", "crested helmet", 
		0, 1, 0,				3, 1, 50, 50, 9, 0, IRON, HI_METAL),
HELM("helm of telepathy", "visored helmet", 
		0, 1, TELEPAT,		2, 1, 50,  50, 9, 0, IRON, HI_METAL),
/* from NetHack 5.0 */
HELM("helm of caution", "engraved helmet", 
		0, 1, WARNING,		5, 1, 50,  50, 9, 0, IRON, CLR_GREEN),
HELM("helm of discovery", "viking helmet", 
		0, 1, SEARCHING,	2, 1, 50,  50, 9, 0, IRON, HI_METAL),
HELM("helm of clarity", "tinfoil hat", 
		0, 1, VISION,		2, 1, 50,  50, 9, 0, IRON, HI_SILVER),

/* suits of armor */
/*
 * There is code in polyself.c that assumes (1) and (2).
 * There is code in obj.h, objnam.c, mon.c, read.c that assumes (2).
 *
 *	(1) The dragon scale mails and the dragon scales are together.
 *	(2) That the order of the dragon scale mail and dragon scales is the
 *	    the same defined in monst.c.
 */
#define DRGN_ARMR(name,mgc,power,cost,ac,color) \
	ARMOR(name,(char *)0,1,mgc,1,power,0,5,40,cost,ac,0,ARM_SUIT,DRAGON_HIDE,color)
/* 3.4.1: dragon scale mail reclassified as "magic" since magic is
   needed to create them */
DRGN_ARMR("gray dragon scale mail",   1, ANTIMAGIC,  1200, 4, CLR_GRAY),
DRGN_ARMR("silver dragon scale mail", 1, REFLECTING, 1200, 4, DRAGON_SILVER),
#if 0	/* DEFERRED */
DRGN_ARMR("shimmering dragon scale mail", 1, DISPLACED, 1200, 3, CLR_CYAN),
#endif
DRGN_ARMR("red dragon scale mail",    1, FIRE_RES,    900, 2, CLR_RED),
DRGN_ARMR("white dragon scale mail",  1, COLD_RES,    900, 2, CLR_WHITE),
DRGN_ARMR("orange dragon scale mail", 1, SLEEP_RES,   900, 1, CLR_ORANGE),
DRGN_ARMR("black dragon scale mail",  1, DISINT_RES, 1200, 3, CLR_BLACK),
DRGN_ARMR("blue dragon scale mail",   1, SHOCK_RES,   900, 2, CLR_BLUE),
DRGN_ARMR("green dragon scale mail",  1, POISON_RES,  900, 1, CLR_GREEN),
DRGN_ARMR("gold dragon scale mail",   1, HALLUC_RES,  900, 3, HI_GOLD),	/* NetHack 5.0: hallucination resistance */
DRGN_ARMR("yellow dragon scale mail", 1, ACID_RES,    900, 3, CLR_YELLOW),
/* gem dragons: properties not otherwise available from dragon scales */
DRGN_ARMR("emerald dragon scale mail", 1, MAGICAL_BREATHING, 1000, 3, CLR_BRIGHT_GREEN),
DRGN_ARMR("topaz dragon scale mail",   1, FREE_ACTION,       1000, 3, CLR_BROWN),
DRGN_ARMR("sapphire dragon scale mail", 1, STONE_RES,        1000, 3, CLR_BRIGHT_BLUE),
DRGN_ARMR("ruby dragon scale mail",    1, REGENERATION,      1100, 3, CLR_BRIGHT_MAGENTA),
DRGN_ARMR("crystal dragon scale mail", 1, HALF_PHDAM,        1100, 3, CLR_CYAN),
DRGN_ARMR("amethyst dragon scale mail", 1, HALF_SPDAM,       1100, 3, CLR_MAGENTA),

/* For now, only dragons leave these. */
/* 3.4.1: dragon scales left classified as "non-magic"; they confer
   magical properties but are produced "naturally" */
DRGN_ARMR("gray dragon scales",   0, ANTIMAGIC,  700, 7, CLR_GRAY),
DRGN_ARMR("silver dragon scales", 0, REFLECTING, 700, 7, DRAGON_SILVER),
#if 0	/* DEFERRED */
DRGN_ARMR("shimmering dragon scales", 0, DISPLACED,  700, 7, CLR_CYAN),
#endif
DRGN_ARMR("red dragon scales",    0, FIRE_RES,   500, 7, CLR_RED),
DRGN_ARMR("white dragon scales",  0, COLD_RES,   500, 7, CLR_WHITE),
DRGN_ARMR("orange dragon scales", 0, SLEEP_RES,  500, 7, CLR_ORANGE),
DRGN_ARMR("black dragon scales",  0, DISINT_RES, 700, 7, CLR_BLACK),
DRGN_ARMR("blue dragon scales",   0, SHOCK_RES,  500, 7, CLR_BLUE),
DRGN_ARMR("green dragon scales",  0, POISON_RES, 500, 7, CLR_GREEN),
DRGN_ARMR("gold dragon scales",   0, HALLUC_RES, 500, 7, HI_GOLD),
DRGN_ARMR("yellow dragon scales", 0, ACID_RES,   500, 7, CLR_YELLOW),
DRGN_ARMR("emerald dragon scales",  0, MAGICAL_BREATHING, 600, 7, CLR_BRIGHT_GREEN),
DRGN_ARMR("topaz dragon scales",    0, FREE_ACTION,       600, 7, CLR_BROWN),
DRGN_ARMR("sapphire dragon scales", 0, STONE_RES,         600, 7, CLR_BRIGHT_BLUE),
DRGN_ARMR("ruby dragon scales",     0, REGENERATION,      700, 7, CLR_BRIGHT_MAGENTA),
DRGN_ARMR("crystal dragon scales",  0, HALF_PHDAM,        700, 7, CLR_CYAN),
DRGN_ARMR("amethyst dragon scales", 0, HALF_SPDAM,        700, 7, CLR_MAGENTA),
#undef DRGN_ARMR

ARMOR("steel cuirass", (char *)0,
	1, 0, 1, 0,	34, 5, 350, 300,  2, 1, ARM_SUIT, IRON, HI_METAL),
ARMOR("crystal cuirass", (char *)0,
	1, 0, 1, 0,	22, 5, 150, 820,  2, 3, ARM_SUIT, GEMSTONE, CLR_WHITE),
#ifdef TOURIST
ARMOR("bronze cuirass", (char *)0,
	1, 0, 1, 0,	30, 5, 275, 250,  3, 1, ARM_SUIT, COPPER, HI_COPPER),
#else
ARMOR("bronze cuirass", (char *)0,
	1, 0, 1, 0,	40, 5, 275, 250,  3, 1, ARM_SUIT, COPPER, HI_COPPER),
#endif
ARMOR("brigandine", (char *)0,
	1, 0, 1, 0,	70, 5, 250, 200,  4, 1, ARM_SUIT, LEATHER, HI_LEATHER),
ARMOR("banded armor", (char *)0,
	1, 0, 1, 0,	55, 5, 300, 100,  4, 0, ARM_SUIT, IRON, HI_METAL),
ARMOR("dwarvish mithril-coat", (char *)0,
	1, 0, 0, 0,	15, 1, 150, 240,  4, 2, ARM_SUIT, MITHRIL, HI_METAL),
ARMOR("elven mithril-coat", (char *)0,
	1, 0, 0, 0,	15, 1, 120, 240,  5, 2, ARM_SUIT, MITHRIL, HI_METAL),
ARMOR("gnomish suit", "little blue vest",
	0, 0, 0, 0,	12, 0, 50,  10,  8, 1, ARM_SUIT, CLOTH, CLR_BLUE),
ARMOR("chain mail", (char *)0,
	1, 0, 0, 0,	56, 5, 200,  75,  5, 1, ARM_SUIT, IRON, HI_METAL),
ARMOR("orcish chain mail", "crude chain mail",
	0, 0, 0, 0,	50, 5, 200,  75,  6, 1, ARM_SUIT, IRON, CLR_BLACK),
ARMOR("scale armor", (char *)0,
	1, 0, 0, 0,	30, 5, 150,  45,  6, 0, ARM_SUIT, IRON, HI_METAL),
ARMOR("leather scale armor", (char *)0,
	1, 0, 0, 0,	65, 3, 100,  35,  7, 1, ARM_SUIT, LEATHER, HI_LEATHER),
ARMOR("buffcoat", (char *)0,
	1, 0, 0, 0,	20, 5, 100,  25,  7, 0, ARM_SUIT, LEATHER, HI_LEATHER),
ARMOR("orcish gambeson", "crude gambeson",
	0, 0, 0, 0,	20, 5, 70,   10,  8, 1, ARM_SUIT, CLOTH, CLR_BLACK),
ARMOR("gambeson", (char *)0,
	1, 0, 0, 0,	75, 3, 75,    5,  8, 0, ARM_SUIT, CLOTH, HI_CLOTH),
ARMOR("leather jacket", (char *)0,
	1, 0, 0, 0,	10, 0,	30,  10,  9, 0, ARM_SUIT, LEATHER, CLR_BLACK),

#ifdef TOURIST
/* shirts */
ARMOR("Hawaiian shirt", (char *)0,
	1, 0, 0, 0,	 5, 0,	 5,   3, 10, 0, ARM_SHIRT, CLOTH, CLR_MAGENTA),
/* long underwear: extrinsic cold resistance */
ARMOR("thermal shirt", (char *)0,
	1, 1, 0, COLD_RES, 3, 0, 15, 150, 10, 0, ARM_SHIRT, CLOTH, CLR_WHITE),
ARMOR("T-shirt", (char *)0,
	1, 0, 0, 0,	 1, 0,	 5,   2, 10, 0, ARM_SHIRT, CLOTH, CLR_WHITE),
/* a quilted, padded jacket worn under armor (the T-shirt gave it a point of
   generation so the shirts as a group stay as common as before) */
ARMOR("arming doublet", (char *)0,
	1, 0, 0, 0,	 1, 0,	30, 125,  9, 0, ARM_SHIRT, CLOTH, HI_CLOTH),
#endif

/* cloaks */
/*  'cope' is not a spelling mistake... leave it be */
CLOAK("mummy wrapping", (char *)0,
		1, 0,	0,	    0, 0,  3,  2, 10, 1, CLOTH, CLR_GRAY),
CLOAK("elven cloak", "faded pall",
		0, 1,	STEALTH,    8, 0, 10, 60,  9, 2, CLOTH, CLR_BLACK),
CLOAK("orcish cloak", "coarse mantelet",
		0, 0,	0,	    5, 0, 10, 40, 10, 2, CLOTH, CLR_BLACK),
/* MC1 and, in NetHack 5.0, protects the pack from fire and cold */
CLOAK("dwarvish cloak", "hooded cloak",
		0, 0,	0,	    5, 0, 10, 50, 10, 1, CLOTH, HI_CLOTH),
CLOAK("oilskin cloak", "slippery cloak",
		0, 0,	0,	    8, 0, 10, 50,  9, 2, CLOTH, HI_CLOTH),
CLOAK("robe", (char *)0,
		1, 1,	0,	    3, 0, 15, 50,  8, 2, CLOTH, CLR_RED),
CLOAK("alchemy smock", "apron",
		0, 1,	POISON_RES, 9, 0, 10, 50,  9, 2, CLOTH, CLR_WHITE),
CLOAK("leather cloak", (char *)0,
		1, 0,	0,	    6, 0, 15, 40,  9, 1, LEATHER, CLR_BROWN),
/* With shuffled appearances... */
CLOAK("cloak of protection", "tattered cape",
		0, 1,	PROTECTION, 8, 0, 10, 50,  7, 3, CLOTH, HI_CLOTH),
CLOAK("cloak of invisibility", "opera cloak",
		0, 1,	INVIS,	   8, 0, 10, 60,  9, 2, CLOTH, CLR_BRIGHT_MAGENTA),
CLOAK("cloak of magic resistance", "ornamental cope",
		0, 1,	ANTIMAGIC,  2, 0, 10, 60,  9, 1, CLOTH, CLR_WHITE),
CLOAK("cloak of displacement", "piece of cloth",
		0, 1,	DISPLACED,  8, 0, 10, 50,  9, 2, CLOTH, HI_CLOTH),
/* enemies that hit the wearer in melee are pierced (see thorns_strike() in
   mhitu.c); it takes its probability of 6 from the plain cloaks above */
CLOAK("cloak of thorns", "heavy cloak",
		0, 1,	0,	    6, 0, 20, 60,  9, 1, CLOTH, CLR_GREEN),
/* its enchantment adds to Charisma (see adj_abon()); counts as gnomish armor */
CLOAK("cloak of charisma", "decorated cape",
		0, 1,	0,	    8, 0, 10, 60,  8, 2, CLOTH, CLR_BRIGHT_GREEN),

/* shields */
SHIELD("small shield", (char *)0,
		1, 0, 0, 0,	     3, 0, 30,	3,  9, 0, WOOD, HI_WOOD),
SHIELD("elven shield", "blue and green shield",
		0, 0, 0, 0,	     2, 0, 36,	7,  8, 2, WOOD, CLR_GREEN),
SHIELD("Uruk-hai shield", "white-handed shield",
		0, 0, 0, 0,	     2, 0, 40,	7,  9, 2, IRON, HI_METAL),
SHIELD("orcish shield", "red-eyed shield",
		0, 0, 0, 0,	     1, 0, 40,	7,  9, 2, IRON, CLR_RED),
SHIELD("large shield", (char *)0,
		1, 0, 1, 0,	     5, 0,100, 10,  8, 2, IRON, HI_METAL),
SHIELD("dwarvish roundshield", "large round shield",
		0, 0, 0, 0,	     1, 0,100, 10,  8, 2, IRON, HI_METAL),
SHIELD("crystal shield", (char *)0,
		1, 0, 0, 0,	     2, 0, 80, 10,  8, 0, GEMSTONE, CLR_BRIGHT_CYAN),
SHIELD("shield of reflection", "polished silver shield",
		0, 1, 0, REFLECTING, 2, 0, 50, 50,  8, 2, SILVER, HI_SILVER),
/* These still may change, but we can at least generate them randomly now */
SHIELD("flame shield", "dark red shield",
		0, 1, 0, FIRE_RES,	 2, 0, 50, 300, 8, 1, IRON, CLR_RED),
SHIELD("ice shield", "dark blue shield",
		0, 1, 0, COLD_RES,	 2, 0, 50, 300, 8, 1, IRON, CLR_BLUE),
SHIELD("lightning shield", "dull yellow shield",
		0, 1, 0, SHOCK_RES,	 2, 0, 50, 300, 8, 1, IRON, CLR_YELLOW),
SHIELD("venom shield", "dark green shield",
		0, 1, 0, POISON_RES,	 2, 0, 50, 300, 8, 1, IRON, CLR_GREEN),
SHIELD("shield of light", "shiny shield",
		0, 1, 0, 0,				 2, 0, 50, 300, 8, 1, IRON, CLR_YELLOW),
SHIELD("shield of mobility", "slippery shield",
		0, 1, 0, FREE_ACTION, 2, 0, 50, 300, 9, 1, IRON, HI_METAL),
/* from NetHack 5.0; the shock-resistance shield there is JadeHack's lightning shield */
SHIELD("shield of drain resistance", "dark gray shield",
		0, 1, 0, DRAIN_RES,   2, 0, 50, 300, 8, 1, IRON, CLR_BLACK),
/* JadeHack: shield of acid resistance, like the other elemental shields;
   its 2 points of probability came from the orcish shield and
   the dwarvish roundshield, which monsters drop often */
SHIELD("shield of acid resistance", "bright green shield",
		0, 1, 0, ACID_RES,	 2, 0, 50, 300, 8, 1, IRON, CLR_BRIGHT_GREEN),
/* bracers: shield-slot items that never bash, leave both hands free */
SHIELD("plain bracers", (char *)0,
		1, 0, 0, 0,	     2, 0, 10,  8,  9, 0, LEATHER, HI_LEATHER),
SHIELD("runed bracers", (char *)0,
		1, 0, 0, 0,	     1, 0, 10, 50,  8, 0, WOOD, HI_WOOD),
SHIELD("dwarvish bracers", (char *)0,
		1, 0, 0, 0,	     1, 0, 30, 40,  9, 0, IRON, HI_METAL),

/* gloves */
/* these have their color but not material shuffled, so the IRON must stay
 * CLR_BROWN (== HI_LEATHER)
 */
GLOVES("leather gloves", "old gloves",
		0, 0,  0,		   9, 1, 10,  8,  9, 0, LEATHER, HI_LEATHER),
GLOVES("gauntlets of fumbling", "padded gloves",
		0, 1,  FUMBLING,  2, 1, 10, 50,  9, 0, LEATHER, HI_LEATHER),
GLOVES("gauntlets of power", "riding gloves",
		0, 1,  0,			5, 1, 30, 50,  9, 0, IRON, CLR_BROWN),
GLOVES("gauntlets of dexterity", "fencing gloves",
		0, 1,  0,			7, 1, 10, 50,  9, 0, LEATHER, HI_LEATHER),
GLOVES("gauntlets of force", "fur-lined mittens",
		0, 1,  0,			5, 1, 10, 50,  9, 0, LEATHER, HI_LEATHER),
GLOVES("gauntlets of haste", "crystal chitin gauntlets",
		0, 1,  FAST,		1, 1, 10, 150, 10, 0, LEATHER, HI_LEATHER),
GLOVES("gauntlets of fortune", "ragged gloves",
		0, 1,  LUCKY,		5, 1, 10, 50,  9, 0, LEATHER, HI_LEATHER),
GLOVES("gloves of expertise", "snakeskin gloves",
		0, 1,  0,		5, 1, 10, 50,  9, 0, LEATHER, HI_LEATHER),
/* fixed appearance (the one pair of gloves not shuffled): protection also
 * gives MC2 */
GLOVES("gauntlets of protection", "adamantine gauntlets",
		0, 1,  0,		1, 1, 20, 200, 8, 2, METAL, HI_METAL),

/* boots */
BOOTS("low boots", "walking shoes",
		0, 0,  0,	  15, 2, 10,  8,  9, 0, LEATHER, HI_LEATHER),
BOOTS("iron shoes", "hard shoes",
		0, 0,  0,	   6, 2, 50, 16,  8, 0, IRON, HI_METAL),
BOOTS("gnomish boots", "little black boots",
		0, 0,  0,	   7, 2, 10, 16,  9, 0, LEATHER, CLR_BLACK),
BOOTS("high boots", "jackboots",
		0, 0,  0,	  12, 2, 20, 12,  8, 0, LEATHER, HI_LEATHER),
/* With shuffled appearances... */
BOOTS("speed boots", "combat boots",
		0, 1,  FAST,	  13, 2, 20, 50,  9, 0, LEATHER, HI_LEATHER),
BOOTS("boots of molasses", "thigh boots",
		0, 1,  SLOW,	   4, 2, 20, 50, 9, 0, LEATHER, CLR_BLACK),
BOOTS("water walking boots", "jungle boots",
		0, 1,  WWALKING,  13, 2, 20, 50,  9, 0, LEATHER, HI_LEATHER),
BOOTS("jumping boots", "hiking boots",
		0, 1,  JUMPING,   11, 2, 20, 50,  9, 0, LEATHER, HI_LEATHER),
BOOTS("elven boots", "mud boots",
		0, 1,  STEALTH,   11, 2, 15,  8,  9, 0, LEATHER, HI_LEATHER),
BOOTS("kicking boots", "buckled boots",
		0, 1,  0,         13, 2, 15,  8,  9, 0, IRON, CLR_BROWN),
BOOTS("fumble boots", "riding boots",
		0, 1,  FUMBLING,   4, 2, 20, 30,  9, 0, LEATHER, HI_LEATHER),
BOOTS("levitation boots", "snow boots",
		0, 1,  LEVITATION, 8, 2, 15, 30,  9, 0, LEATHER, HI_LEATHER),
/* fixed appearance: immune to bear traps, spear traps, spiked pits and
   wounded legs */
BOOTS("boots of shielding", "crystal boots",
		0, 1,  0,		12, 2, 20, 100,  8, 0, GEMSTONE, HI_GLASS),
/* belts (from dNetHack): their own slot, worn with W like any armor.  They
   take 70 points of armor probability from the plain body armors above
   (the belt of versatility's 10 came out of the gambeson).
   Only the kidney belt has an armor class or can be enchanted. */
BELT("belt of power", "segmented belt",   1, 10,  50, 10, 0, IRON),
BELT("belt of weakness", "articulated belt", 1, 10,  50, 10, 0, IRON),
BELT("belt of carrying", "braced belt",   1, 10,  50, 10, 0, BONE),
BELT("belt of weight", "lumpy belt",      1, 10,  30, 10, 0, METAL),
BELT("utility belt", "bumpy belt",        0, 10,  30, 10, 0, LEATHER),
BELT("kidney belt", "wide belt",          0, 10,   1,  9, 1, LEATHER),
BELT("belt of versatility", "studded belt", 1, 10, 100, 10, 0, LEATHER),
#undef BELT
#undef HELM
#undef CLOAK
#undef SHIELD
#undef GLOVES
#undef BOOTS
#undef ARMOR

/* rings ... */
#define RING(name,power,stone,cost,mgc,spec,mohs,metal,color) OBJECT( \
		OBJ(name,stone), \
		BITS(0,0,spec,0,mgc,spec,0,0,0,HARDGEM(mohs),0,P_NONE,metal), \
		power, RING_CLASS, 0, 0, 3, cost, 0, 0, 0, 0, 15, color )
RING("adornment", ADORNED, "wooden",        100, 1, 1, 2, WOOD, HI_WOOD),
RING("gain strength", 0, "granite",         150, 1, 1, 7, MINERAL, HI_MINERAL),
RING("gain constitution", 0, "opal",        150, 1, 1, 7, MINERAL,  HI_MINERAL),
RING("increase accuracy", 0, "clay",        150, 1, 1, 4, MINERAL, CLR_RED),
RING("increase damage", 0, "coral",         150, 1, 1, 4, MINERAL, CLR_ORANGE),
RING("protection", PROTECTION, "black onyx",100, 1, 1, 7, MINERAL, CLR_BLACK),
RING("regeneration", REGENERATION, "moonstone",
					    200, 1, 0, 6, MINERAL, HI_MINERAL),
RING("searching", SEARCHING, "tiger eye",   200, 1, 0, 6, GEMSTONE, CLR_BROWN),
RING("stealth", STEALTH, "jade",            100, 1, 0, 6, GEMSTONE, CLR_GREEN),
RING("sustain ability", FIXED_ABIL, "bronze",
					    100, 1, 0, 4, COPPER, HI_COPPER),
RING("levitation", LEVITATION, "agate",     200, 1, 0, 7, GEMSTONE, CLR_RED),
RING("hunger", HUNGER, "topaz",             100, 1, 0, 8, GEMSTONE, CLR_CYAN),
RING("aggravate monster", AGGRAVATE_MONSTER, "sapphire",
					    150, 1, 0, 9, GEMSTONE, CLR_BLUE),
RING("conflict", CONFLICT, "ruby",          300, 1, 0, 9, GEMSTONE, CLR_RED),
RING("warning", WARNING, "diamond",         100, 1, 0,10, GEMSTONE, CLR_WHITE),
RING("poison resistance", POISON_RES, "pearl",
					    150, 1, 0, 4, IRON, CLR_WHITE),
RING("fire resistance", FIRE_RES, "iron",   200, 1, 0, 5, IRON, HI_METAL),
RING("cold resistance", COLD_RES, "brass",  150, 1, 0, 4, COPPER, HI_COPPER),
RING("shock resistance", SHOCK_RES, "copper",
					    150, 1, 0, 3, COPPER, HI_COPPER),
RING("free action",     FREE_ACTION, "twisted",
					    200, 1, 0, 6, IRON, HI_METAL),
RING("slow digestion",  SLOW_DIGESTION, "steel",
					    200, 1, 0, 8, IRON, HI_METAL),
RING("teleportation", TELEPORT, "silver",   200, 1, 0, 3, SILVER, HI_SILVER),
RING("teleport control", TELEPORT_CONTROL, "gold",
					    300, 1, 0, 3, GOLD, HI_GOLD),
RING("polymorph", POLYMORPH, "ivory",       300, 1, 0, 4, BONE, CLR_WHITE),
RING("polymorph control", POLYMORPH_CONTROL, "emerald",
					    300, 1, 0, 8, GEMSTONE, CLR_BRIGHT_GREEN),
RING("invisibility", INVIS, "wire",         150, 1, 0, 5, IRON, HI_METAL),
RING("see invisible", SEE_INVIS, "engagement",
					    150, 1, 0, 5, IRON, HI_METAL),
RING("protection from shape changers", PROT_FROM_SHAPE_CHANGERS, "shiny",
					    100, 1, 0, 5, IRON, CLR_BRIGHT_CYAN),
/* JadeHack: this was the first spare appearance; taking it over does not
   renumber any object */
RING("shielding", 0, "zirconium",           150, 1, 1, 5, METAL, HI_METAL),
/* JadeHack: the next three spare appearances became the other attribute
   rings, so no object number changes here either */
RING("gain dexterity", 0, "zircon",         150, 1, 1, 8, MINERAL, CLR_WHITE),
RING("gain intelligence", 0, "osmium",      150, 1, 1, 8, METAL, HI_METAL),
RING("gain wisdom", 0, "plastic",           150, 1, 1, 5, PLASTIC, CLR_WHITE),
/* JadeHack: the last spare appearance became the ring of wizardry (its
   probability is cut in o_init.c to make it rare); no object number changes */
RING("wizardry", 0, "titanium",             200, 1, 0, 6, METAL, HI_METAL),
/* JadeHack: no spare appearance was left, so this one is a new object at the
   end of the ring class */
RING("witchcraft", 0, "alexandrite",        100, 1, 0, 8, GEMSTONE, CLR_BRIGHT_GREEN),
/* JadeHack: another new object at the end of the ring class; rare (see
   o_init.c) */
RING("acid resistance", ACID_RES, "tungsten", 150, 1, 0, 7, METAL, HI_METAL),
/* JadeHack: three more new objects at the end of the ring class: very fast
   as an extrinsic, a bigger or smaller carrying capacity (enchantable), and
   faster energy regeneration.  Celerity and energy cost extra hunger, as a
   ring of regeneration does (see gethungry() in eat.c). */
RING("celerity", FAST, "palladium",         200, 1, 0, 5, METAL, HI_METAL),
RING("carrying", 0, "spinel",               150, 1, 1, 8, GEMSTONE, CLR_RED),
RING("energy", ENERGY_REGENERATION, "crystal",
					    150, 1, 0, 7, GLASS, HI_GLASS),
#undef RING

/* amulets ... - THE Amulet comes last because it is special */
#define AMULET(name,desc,power,prob) OBJECT( \
		OBJ(name,desc), BITS(0,0,0,0,1,0,0,0,0,0,0,P_NONE,IRON), power, \
		AMULET_CLASS, prob, 0, 20, 150, 0, 0, 0, 0, 20, HI_METAL )

AMULET("amulet of ESP",           "circular",   TELEPAT,    105),
AMULET("amulet of life saving",   "spherical",  LIFESAVED,   60),
AMULET("amulet of strangulation", "oval",       STRANGLED,   75),
AMULET("amulet of restful sleep", "triangular", SLEEPING,    75),
AMULET("amulet versus poison",    "pyramidal",  POISON_RES, 115),
AMULET("amulet of change",        "square",     0,           70),
						/* POLYMORPH */
AMULET("amulet of unchanging",    "concave",    UNCHANGING,	 35),
AMULET("amulet of reflection",    "hexagonal",  REFLECTING,  65),
AMULET("amulet of magical breathing", "octagonal",      MAGICAL_BREATHING, 45),
AMULET("amulet of power",			 "spiked",		ENERGY_REGENERATION, 110),
/* from NetHack 5.0 */
AMULET("amulet of flying",		 "cubical",		FLYING,		 60),
AMULET("amulet of guarding",		 "perforated",		PROTECTION,	 95),
/* JadeHack: the ring of regeneration's effect (they do not stack) */
AMULET("amulet of wound closure",	 "crescent",		REGENERATION,	 90),
OBJECT(OBJ("cheap plastic imitation of the Amulet of Yendor",
	"Amulet of Yendor"), BITS(0,0,1,0,0,0,0,0,0,0,0,0,PLASTIC), 0,
	AMULET_CLASS, 0, 0, 20,    0, 0, 0, 0, 0,  1, CLR_BRIGHT_MAGENTA),
OBJECT(OBJ("Amulet of Yendor",	/* note: description == name */
	"Amulet of Yendor"), BITS(0,0,1,0,1,0,1,1,0,0,0,0,MITHRIL), 0,
	AMULET_CLASS, 0, 0, 20, 30000, 0, 0, 0, 0, 20, CLR_BRIGHT_MAGENTA),
#undef AMULET

/* tools ... */
/* tools with weapon characteristics come last */
#define TOOL(name,desc,kn,mrg,mgc,chg,prob,wt,cost,mat,color) \
	OBJECT( OBJ(name,desc), \
		BITS(kn,mrg,chg,0,mgc,chg,0,0,0,0,0,P_NONE,mat), \
		0, TOOL_CLASS, prob, 0, \
		wt, cost, 0, 0, 0, 0, wt, color )
#define CONTAINER(name,desc,kn,mgc,chg,prob,wt,cost,mat,color) \
	OBJECT( OBJ(name,desc), \
		BITS(kn,0,chg,1,mgc,chg,0,0,0,0,0,P_NONE,mat), \
		0, TOOL_CLASS, prob, 0, \
		wt, cost, 0, 0, 0, 0, wt, color )
#define WEPTOOL(name,desc,kn,mgc,bi,prob,wt,cost,sdam,ldam,hitbon,sub,mat,clr) \
	OBJECT( OBJ(name,desc), \
		BITS(kn,0,1,0,mgc,1,0,0,bi,0,hitbon,sub,mat), \
		0, TOOL_CLASS, prob, 0, \
		wt, cost, sdam, ldam, hitbon, 0, wt, clr )
/* containers */
CONTAINER("large box", (char *)0,       1, 0, 0,  40,350,   8, WOOD, HI_WOOD),
CONTAINER("chest", (char *)0,           1, 0, 0,  25,600,  16, WOOD, HI_WOOD),
CONTAINER("iron safe", (char *)0,       1, 0, 0,  10,900,  50, IRON, HI_METAL),
CONTAINER("ice box", (char *)0,         1, 0, 0,   5,900,  42, PLASTIC, CLR_WHITE),
/* a witch's cauldron: fill it with water, then brew, stew or scry */
CONTAINER("cauldron", (char *)0,        1, 0, 0,   8,200,  40, IRON, HI_METAL),
/* holds only scrolls, and each scroll inside weighs 1 (see weight()) */
CONTAINER("scroll case", (char *)0,     1, 0, 0,   8, 25,  20, LEATHER, HI_LEATHER),
CONTAINER("small sack", "small bag",    0, 0, 0,  30, 15,   2, CLOTH, HI_CLOTH),
CONTAINER("sack", "bag",                0, 0, 0,  20, 15,   2, CLOTH, HI_CLOTH),
CONTAINER("oilskin sack", "bag",        0, 0, 0,   5, 15, 100, LEATHER, HI_LEATHER),
CONTAINER("bag of holding", "bag",      0, 1, 0,  20, 15, 100, CLOTH, HI_CLOTH),
CONTAINER("bag of tricks", "bag",       0, 1, 1,  20, 15, 100, CLOTH, HI_CLOTH),
#undef CONTAINER

/* lock opening tools */
TOOL("skeleton key", "key",     0, 0, 0, 0,  59,  3,  10, IRON, HI_METAL),
#ifdef TOURIST
TOOL("lock pick", (char *)0,    1, 0, 0, 0,  59,  4,  20, IRON, HI_METAL),
TOOL("credit card", (char *)0,  1, 0, 0, 0,  15,  1,  10, PLASTIC, CLR_WHITE),
#else
TOOL("lock pick", (char *)0,    1, 0, 0, 0,  75,  4,  20, IRON, HI_METAL),
#endif
/* light sources */
TOOL("tallow candle", "candle", 0, 1, 0, 0,  20,  2,  10, WAX, CLR_WHITE),
TOOL("wax candle", "candle",    0, 1, 0, 0,   5,  2,  20, WAX, CLR_WHITE),
TOOL("brass lantern", (char *)0,1, 0, 0, 0,  30, 30,  12, COPPER, CLR_YELLOW),
TOOL("oil lamp", "lamp",        0, 0, 0, 0,  45, 20,  10, COPPER, CLR_YELLOW),
TOOL("magic lamp", "lamp",      0, 0, 1, 0,  15, 20,  50, COPPER, CLR_YELLOW),
/* other tools */
#ifdef TOURIST
TOOL("expensive camera", (char *)0, 1, 0, 0, 1,  20, 12, 200, PLASTIC, CLR_BLACK),
TOOL("mirror", "looking glass", 0, 0, 0, 0,  25, 13,  10, GLASS, HI_SILVER),
#else
TOOL("mirror", "looking glass", 0, 0, 0, 0,  60, 13,  10, GLASS, HI_SILVER),
#endif
TOOL("crystal ball", "glass orb", 0, 0, 1, 1,  15,150,  60, GLASS, HI_GLASS),
TOOL("lenses", (char *)0,	1, 0, 0, 0,   5,  3,  80, GLASS, HI_GLASS),
/* looks like a plain pair of lenses; the lens bonuses plus searching */
OBJECT( OBJ("lenses of searching", "lenses"), \
	BITS(0,0,0,0,1,0,0,0,0,0,0,P_NONE,GLASS), \
	SEARCHING, TOOL_CLASS, 5, 0, \
	3, 150, 0, 0, 0, 0, 3, HI_GLASS ),
TOOL("blindfold", (char *)0,    1, 0, 0, 0,  47,  2,  20, CLOTH, CLR_BLACK),
TOOL("towel", (char *)0,        1, 0, 0, 0,  47,  2,  50, CLOTH, CLR_MAGENTA),
#ifdef STEED
TOOL("saddle", (char *)0,       1, 0, 0, 0,  25,200, 150, LEATHER, HI_LEATHER),
TOOL("leash", (char *)0,        1, 0, 0, 0,  45, 12,  20, LEATHER, HI_LEATHER),
#else
TOOL("leash", (char *)0,        1, 0, 0, 0,  70, 12,  20, LEATHER, HI_LEATHER),
#endif
TOOL("stethoscope", (char *)0,  1, 0, 0, 0,  25,  4,  75, IRON, HI_METAL),
TOOL("tinning kit", (char *)0,  1, 0, 0, 1,  15,100,  30, IRON, HI_METAL),
TOOL("tin opener", (char *)0,   1, 0, 0, 0,  35,  4,  30, IRON, HI_METAL),
TOOL("can of grease", (char *)0,1, 0, 0, 1,  20, 15,  20, METAL, HI_METAL),
TOOL("figurine", (char *)0,     1, 0, 1, 0,  25, 50,  80, MINERAL, HI_MINERAL),
TOOL("magic marker", (char *)0, 1, 0, 1, 1,  10,  2,  50, PLASTIC, CLR_RED),
/* traps */
TOOL("land mine",(char *)0,     1, 0, 0, 0,   0,300, 180, IRON, CLR_RED),
TOOL("beartrap", (char *)0,     1, 0, 0, 0,   0,200,  60, IRON, HI_METAL),
/* instruments */
TOOL("tin whistle", "whistle",  0, 0, 0, 0,  79,  3,  10, METAL, HI_METAL),
TOOL("magic whistle", "whistle",0, 0, 1, 0,  30,  3,  50, METAL, HI_METAL),
/* "If tin whistles are made out of tin, what do they make foghorns out of?" */
TOOL("wooden flute", "flute",   0, 0, 0, 0,   8,  5,  12, WOOD, HI_WOOD),
TOOL("magic flute", "flute",    0, 0, 1, 1,   5,  5,  36, WOOD, HI_WOOD),
TOOL("tooled horn", "horn",     0, 0, 0, 0,   7, 18,  15, BONE, CLR_WHITE),
TOOL("frost horn", "horn",      0, 0, 1, 1,   4, 18,  50, BONE, CLR_WHITE),
TOOL("fire horn", "horn",       0, 0, 1, 1,   4, 18,  50, BONE, CLR_WHITE),
TOOL("horn of plenty", "horn",  0, 0, 1, 1,   6, 18,  50, BONE, CLR_WHITE),
TOOL("wooden harp", "harp",     0, 0, 0, 0,   6, 30,  50, WOOD, HI_WOOD),
TOOL("magic harp", "harp",      0, 0, 1, 1,   4, 30,  50, WOOD, HI_WOOD),
TOOL("bell", (char *)0,         1, 0, 0, 0,   2, 30,  50, COPPER, HI_COPPER),
TOOL("bugle", (char *)0,        1, 0, 0, 0,   4, 10,  15, COPPER, HI_COPPER),
TOOL("leather drum", "drum",    0, 0, 0, 0,   6, 25,  25, LEATHER, HI_LEATHER),
TOOL("drum of earthquake", "drum", 0, 0, 1, 1,   4, 25,  25, LEATHER, HI_LEATHER),
/* tools useful as weapons */
WEPTOOL("pick-axe", (char *)0,
	1, 0, 0, 20, 100,  50,	6,  3, WHACK,  P_PICK_AXE, IRON, HI_METAL),
/* a witch's broom: a poor weapon, but it can be ridden (apply it) and,
 * when wielded, helps enchantment spells like a staff of enchantment */
WEPTOOL("broom", (char *)0,
	1, 0, 0,  3,  30,  60,  4,  3, WHACK,  P_BROOMSTICK, WOOD, CLR_BROWN),
WEPTOOL("grappling hook", (char *)0,
	1, 0, 0,  5,  30,  50,  2,  6, WHACK,  P_FLAIL, IRON, HI_METAL),
/* 3.4.1: unicorn horn left classified as "magic" */
WEPTOOL("unicorn horn", (char *)0,
	1, 1, 1,  0,  20, 100, 12, 12, PIERCE, P_UNICORN_HORN, BONE, CLR_WHITE),

/* two special unique artifact "tools" */
OBJECT(OBJ("Candelabrum of Invocation", "candelabrum"),
		BITS(0,0,1,0,1,0,1,1,0,0,0,P_NONE,GOLD), 0,
		TOOL_CLASS, 0, 0,10, 5000, 0, 0, 0, 0, 200, HI_GOLD),
OBJECT(OBJ("Bell of Opening", "silver bell"),
		BITS(0,0,1,0,1,1,1,1,0,0,0,P_NONE,SILVER), 0,
		TOOL_CLASS, 0, 0,10, 5000, 0, 0, 0, 0, 50, HI_SILVER),
#undef TOOL
#undef WEPTOOL

/* Comestibles ... */
#define FOOD(name,prob,delay,wt,unk,tin,nutrition,color) OBJECT( \
		OBJ(name,(char *)0), BITS(1,1,unk,0,0,0,0,0,0,0,0,P_NONE,tin), 0, \
		FOOD_CLASS, prob, delay, \
		wt, nutrition/20 + 5, 0, 0, 0, 0, nutrition, color )
/* all types of food (except tins & corpses) must have a delay of at least 1. */
/* delay on corpses is computed and is weight dependant */
/* dog eats foods 0-4 but prefers tripe rations above all others */
/* fortune cookies can be read */
/* carrots improve your vision */
/* +0 tins contain monster meat */
/* +1 tins (of spinach) make you stronger (like Popeye) */
/* food CORPSE is a cadaver of some type */
/* meatballs/sticks/rings are only created from objects via stone to flesh */

/* meat */
FOOD("tripe ration",       130, 2, 10, 0, FLESH, 200, CLR_BROWN),
FOOD("corpse",               0, 1,  0, 0, FLESH,   0, CLR_BROWN),
FOOD("egg",                 75, 1,  1, 1, FLESH,  80, CLR_WHITE),
FOOD("meatball",             0, 1,  1, 0, FLESH,   5, CLR_BROWN),
FOOD("meat stick",           0, 1,  1, 0, FLESH,   5, CLR_BROWN),
FOOD("jerky",               20, 1,  1, 0, FLESH,  50, CLR_BROWN),
FOOD("huge chunk of meat",   0,20,400, 0, FLESH,2000, CLR_BROWN),
/* a chicken corpse cooked by fire or lightning; weighs what the corpse did */
FOOD("roast chicken",        0, 3, 40, 0, FLESH, 500, CLR_BROWN),
/* a newt corpse cooked the same way; weighs what the corpse did, and
   restores magical energy */
FOOD("charred newt",         0, 1, 10, 0, FLESH,  50, CLR_BLACK),
/* special case because it's not mergable */
OBJECT(OBJ("meat ring", (char *)0),
    BITS(1,0,0,0,0,0,0,0,0,0,0,0,FLESH),
    0, FOOD_CLASS, 0, 1, 5, 1, 0, 0, 0, 0, 5, CLR_BROWN),

/* fruits & veggies */
FOOD("kelp frond",           0, 1,  1, 0, VEGGY,  30, CLR_GREEN),
FOOD("eucalyptus leaf",      3, 1,  1, 0, VEGGY,  30, CLR_GREEN),
FOOD("apple",               15, 1,  2, 0, VEGGY,  50, CLR_RED),
FOOD("orange",              10, 1,  2, 0, VEGGY,  80, CLR_ORANGE),
FOOD("grapefruit",          10, 1,  2, 0, VEGGY,  80, CLR_YELLOW),
FOOD("pear",                10, 1,  2, 0, VEGGY,  50, CLR_BRIGHT_GREEN),
FOOD("melon",               10, 1,  5, 0, VEGGY, 100, CLR_BRIGHT_GREEN),
FOOD("banana",              10, 1,  2, 0, VEGGY,  80, CLR_YELLOW),
FOOD("carrot",              15, 1,  2, 0, VEGGY,  50, CLR_ORANGE),
FOOD("sprig of wolfsbane",   7, 1,  1, 0, VEGGY,  40, CLR_GREEN),
FOOD("clove of garlic",      7, 1,  1, 0, VEGGY,  40, CLR_WHITE),
FOOD("slime mold",          75, 1,  5, 0, VEGGY, 250, HI_ORGANIC),

/* people food */
FOOD("lump of royal jelly",  0, 1,  2, 0, VEGGY, 200, CLR_YELLOW),
FOOD("cream pie",           25, 1, 10, 0, VEGGY, 100, CLR_WHITE),
FOOD("candy bar",           13, 1,  2, 0, VEGGY, 100, CLR_BROWN),
FOOD("fortune cookie",      55, 1,  1, 0, VEGGY,  40, CLR_YELLOW),
FOOD("pancake",             25, 2,  2, 0, VEGGY, 200, CLR_YELLOW),
FOOD("lembas wafer",        20, 2,  5, 0, VEGGY, 800, CLR_WHITE),
FOOD("cram ration",         20, 3, 15, 0, VEGGY, 600, HI_ORGANIC),
FOOD("food ration",        380, 5, 20, 0, VEGGY, 800, HI_ORGANIC),
FOOD("K-ration",             0, 1, 10, 0, VEGGY, 400, HI_ORGANIC),
FOOD("C-ration",             0, 1, 10, 0, VEGGY, 300, HI_ORGANIC),
FOOD("tin",                 65, 0, 10, 1, METAL,   0, HI_METAL),
#undef FOOD

/* potions ... */
#define POTION(name,desc,mgc,power,prob,cost,color) OBJECT( \
		OBJ(name,desc), BITS(0,1,0,0,mgc,0,0,0,0,0,0,P_NONE,GLASS), power, \
		POTION_CLASS, prob, 0, 20, cost, 0, 0, 0, 0, 10, color )
POTION("gain ability", "ruby",          1, 0,          52, 300, CLR_RED),
POTION("restore ability", "pink",       1, 0,          50, 100, CLR_BRIGHT_MAGENTA),
POTION("confusion", "orange",           1, CONFUSION,  42, 100, CLR_ORANGE),
POTION("blindness", "yellow",           1, BLINDED,    20, 150, CLR_YELLOW),
POTION("paralysis", "emerald",          1, 0,          42, 300, CLR_BRIGHT_GREEN),
POTION("speed", "dark green",           1, FAST,       52, 200, CLR_GREEN),
POTION("levitation", "cyan",            1, LEVITATION, 42, 200, CLR_CYAN),
POTION("hallucination", "sky blue",     1, HALLUC,     20, 100, CLR_CYAN),
POTION("invisibility", "brilliant blue",1, INVIS,      40, 150, CLR_BRIGHT_BLUE),
POTION("see invisible", "magenta",      1, SEE_INVIS,  42,  50, CLR_MAGENTA),
POTION("healing", "purple-red",         1, 0,          57, 100, CLR_MAGENTA),
POTION("extra healing", "puce",         1, 0,          57, 100, CLR_RED),
POTION("gain level", "milky",           1, 0,          20, 300, CLR_WHITE),
POTION("enlightenment", "swirly",       1, 0,          20, 200, CLR_BROWN),
POTION("monster detection", "bubbly",   1, 0,          40, 150, CLR_WHITE),
POTION("object detection", "smoky",     1, 0,          42, 150, CLR_GRAY),
POTION("gain energy", "cloudy",         1, 0,          42, 150, CLR_WHITE),
POTION("sleeping",  "effervescent",     1, 0,          42, 100, CLR_GRAY),
POTION("full healing",  "black",        1, 0,          10, 200, CLR_BLACK),
POTION("polymorph", "golden",           1, 0,          10, 200, CLR_YELLOW),
POTION("booze", "brown",                0, 0,          42,  50, CLR_BROWN),
POTION("sickness", "fizzy",             0, 0,          42,  50, CLR_CYAN),
POTION("fruit juice", "dark",           0, 0,          42,  50, CLR_BLACK),
POTION("acid", "white",                 0, 0,          10, 250, CLR_WHITE),
POTION("oil", "murky",                  0, 0,          30, 250, CLR_BROWN),
POTION("salt water",	"polka-dot",	    0, 0,			  0,  50, CLR_RED),
POTION((char*)0, "greasy",              0, 0,           0, 100, CLR_BLACK),
POTION((char*)0, "slimy",               0, 0,           0, 100, CLR_BROWN),
POTION((char*)0, "chartreuse",          0, 0,           0, 100, CLR_GREEN),
POTION((char*)0, "gunky",               0, 0,           0, 100, CLR_BROWN),
POTION((char*)0, "gelatinous",          0, 0,           0, 100, CLR_WHITE),
POTION((char*)0, "stinky",              0, 0,           0, 100, CLR_GREEN),
POTION((char*)0, "coppery",             0, 0,           0, 100, CLR_BROWN),
POTION((char*)0, "banana-yellow",       0, 0,           0, 100, CLR_YELLOW),
POTION((char*)0, "sickly green",        0, 0,           0, 100, CLR_GREEN),
POTION((char*)0, "mauve",               0, 0,           0, 100, CLR_MAGENTA),
POTION((char*)0, "skunky",              0, 0,           0, 100, CLR_BLACK),
POTION((char*)0, "glowing",              0, 0,           0, 100, CLR_BRIGHT_CYAN),
POTION((char*)0, "lime green",          0, 0,           0, 100, CLR_BRIGHT_GREEN),
POTION("water", "clear",                0, 0,          92, 100, CLR_CYAN),
#undef POTION

/* scrolls ... */
#define SCROLL(name,text,mgc,prob,cost) OBJECT( \
		OBJ(name,text), BITS(0,1,0,0,mgc,0,0,0,0,0,0,P_NONE,PAPER), 0, \
		SCROLL_CLASS, prob, 0, 5, cost, 0, 0, 0, 0, 6, HI_PAPER )
	SCROLL("enchant armor",         "ZELGO MER",            1,  76,  80),
	SCROLL("destroy armor",         "JUYED AWK YACC",       1,  34, 100),
	SCROLL("confuse monster",       "NR 9",                 1,  39, 100),
	SCROLL("scare monster",         "XIXAXA XOXAXA XUXAXA", 1,  34, 100),
	SCROLL("remove curse",          "PRATYAVAYAH",          1,  82,  80),
	SCROLL("enchant weapon",        "DAIYEN FOOELS",        1,  82,  60),
	SCROLL("create monster",        "LEP GEX VEN ZEA",      1,  44, 200),
	SCROLL("taming",                "PRIRUTSENIE",          1,  14, 200),
	SCROLL("genocide",              "ELBIB YLOH",           1,   9, 300),
	SCROLL("light",                 "VERR YED HORRE",       1,  79,  50),
	SCROLL("teleportation",         "VENZAR BORGAVVE",      1,  54, 100),
	SCROLL("gold detection",        "THARR",                1,  32, 100),
	SCROLL((char *)0,                  "YUM YUM",              1,   0, 100),
	SCROLL("identify",              "KERNOD WEL",           1,  127,  20),
	SCROLL("magic mapping",         "ELAM EBOW",            1,  44, 100),
	SCROLL("amnesia",               "DUAM XNAHT",           1,  14, 200),
	SCROLL("fire",                  "ANDOVA BEGARIN",       1,  29, 100),
	SCROLL("earth",                 "KIRJE",                1,  12, 200),
	SCROLL("punishment",            "VE FORBRYDERNE",       1,   6, 300),
	SCROLL("charging",              "HACKEM MUCHE",         1,  14, 300),
	SCROLL("stinking cloud",	"VELOX NEB",            1,  14, 300),
	SCROLL("ice",			"LUKEN BOKE",           1,  22, 100),
	SCROLL("flood",			"EGULED EL IOM SERPA",         1,  14, 200),
	SCROLL("antimagic",		"HY DIDILY GINKY WINKS", 1,  17, 250),
	SCROLL("shocking grasp",	"THUNDEDE",             1,  27, 100),
	SCROLL("repair",		"ETAOIN SHRDLU",        1,  35, 100),
	SCROLL((char *)0,		"FOOBIE BLETCH",        1,   0, 100),
	SCROLL((char *)0,		"TEMOV",                1,   0, 100),
	SCROLL((char *)0,		"GARVEN DEH",           1,   0, 100),
	SCROLL((char *)0,		"READ ME",              1,   0, 100),
	SCROLL((char *)0,		"ARGLE BARGLE",         1,   0, 100),
	SCROLL((char *)0,		"HAPAX LEGOMENON",      1,   0, 100),
	SCROLL((char *)0,		"PARPENJAWEEDIE",       1,   0, 100),
	SCROLL((char *)0,		"ZALGO FHTAGN",         1,   0, 100),
	SCROLL((char *)0,		"LOREM IPSUM",          1,   0, 100),
	SCROLL((char *)0,		"SUU KOL WUF GORGLE",    1,   0, 100),
	SCROLL((char *)0,		"JAM BUK ORKO",          1,   0, 100),
	SCROLL((char *)0,		"FALUMPHA",              1,   0, 100),
	SCROLL((char *)0,		"CACKLE CACKLE",         1,   0, 100),
	SCROLL((char *)0,		"YUMBLE YOTZ",           1,   0, 100),
	SCROLL((char *)0,		"PELL MELL",             1,   0, 100),
	SCROLL((char *)0,		"ZI ZEEBLE ZUMBLE ZO",   1,   0, 100),
	SCROLL((char *)0,		"SKO SNUNK SNOO",        1,   0, 100),
	SCROLL((char *)0,		"RABBIT RABBIT",         1,   0, 100),
	SCROLL((char *)0,		"ABRA CADABRA",         1,   0, 100),
	SCROLL((char *)0,		"HOCUS POCUS",          1,   0, 100),
	SCROLL("tempest",		"HOCUS CADABRA",        1,  19, 100),
	SCROLL((char *)0,		"ABRA CA POCUS",        1,   0, 100),
	SCROLL((char *)0,		"WILBA WUNKA WAIN",     1,   0, 100),
	SCROLL((char *)0,		"XYZZY",                1,   0, 100),
	/* these must come last because they have special descriptions */
#ifdef MAIL
	SCROLL("mail",                  "stamped",          0,   0,   0),
#endif
	SCROLL("blank paper",           "unlabeled",        0,  27,  60),
#undef SCROLL

/* spellbooks ... */
#define SPELL(name,desc,sub,prob,delay,level,mgc,dir,color) OBJECT( \
		OBJ(name,desc), BITS(0,0,0,0,mgc,0,0,0,0,0,dir,sub,PAPER), 0, \
		SPBOOK_CLASS, prob, delay, \
		50, level*100, 0, 0, 0, level, 20, color )
SPELL("dig",             "parchment",   P_MATTER_SPELL,		  20,  6, 4, 1, RAY,       HI_PAPER),
SPELL("magic missile",   "vellum",      P_ATTACK_SPELL,		  25,  2, 2, 1, RAY,       HI_PAPER),
SPELL("flame",           "ragged",      P_ATTACK_SPELL,		  20,  4, 4, 1, RAY,       HI_PAPER),
SPELL("ice strike",      "dog eared",   P_ATTACK_SPELL,		  10,  7, 4, 1, RAY,       HI_PAPER),
SPELL("sleep",           "mottled",     P_ENCHANTMENT_SPELL,  29,  1, 1, 1, RAY,       HI_PAPER),
SPELL("finger of death", "stained",     P_ATTACK_SPELL,		   5, 10, 7, 1, RAY,       HI_PAPER),
SPELL("light",           "cloth",       P_DIVINATION_SPELL,	  24,  1, 1, 1, NODIR,     HI_CLOTH),
SPELL("detect monsters", "leather",     P_DIVINATION_SPELL,	  20,  1, 3, 1, NODIR,     HI_LEATHER),
SPELL("healing",         "white",       P_HEALING_SPELL,		  25,  2, 1, 1, IMMEDIATE, CLR_WHITE),
SPELL("knock",           "pink",        P_MATTER_SPELL,		  25,  1, 1, 1, IMMEDIATE, CLR_BRIGHT_MAGENTA),
SPELL("force bolt",      "red",         P_ATTACK_SPELL,		  29,  2, 1, 1, IMMEDIATE, CLR_RED),
SPELL("confuse monster", "orange",      P_ENCHANTMENT_SPELL,  22,  2, 2, 1, IMMEDIATE, CLR_ORANGE),
SPELL("cure blindness",  "yellow",      P_HEALING_SPELL,		  20,  2, 2, 1, IMMEDIATE, CLR_YELLOW),
SPELL("drain life",      "velvet",      P_ATTACK_SPELL,		  10,  2, 2, 1, IMMEDIATE, CLR_MAGENTA),
SPELL("slow monster",    "light green", P_ENCHANTMENT_SPELL,  20,  2, 2, 1, IMMEDIATE, CLR_BRIGHT_GREEN),
SPELL("wizard lock",     "dark green",  P_MATTER_SPELL,		  25,  3, 2, 1, IMMEDIATE, CLR_GREEN),
SPELL("create monster",  "turquoise",   P_CLERIC_SPELL,		  27,  3, 2, 1, NODIR,     CLR_BRIGHT_CYAN),
SPELL("obtain food",     "cyan",        P_MATTER_SPELL,  	  21,  3, 1, 1, NODIR,     CLR_CYAN),
SPELL("cause fear",      "light blue",  P_ENCHANTMENT_SPELL,  22,  3, 3, 1, NODIR,     CLR_BRIGHT_BLUE),
SPELL("clairvoyance",    "dark blue",   P_DIVINATION_SPELL,	  15,  3, 3, 1, NODIR,     CLR_BLUE),
SPELL("cure sickness",   "indigo",      P_HEALING_SPELL,		  27,  3, 3, 1, NODIR,     CLR_BLUE),
SPELL("charm monster",   "magenta",     P_ENCHANTMENT_SPELL,  20,  3, 6, 1, IMMEDIATE, CLR_MAGENTA),
SPELL("haste self",      "purple",      P_ESCAPE_SPELL,		  27,  4, 3, 1, NODIR,     CLR_MAGENTA),
SPELL("detect unseen",   "violet",      P_DIVINATION_SPELL,	  20,  4, 2, 1, NODIR,     CLR_MAGENTA),
SPELL("levitation",      "tan",         P_ESCAPE_SPELL,		  20,  4, 4, 1, NODIR,     CLR_BROWN),
SPELL("superior healing", "gilded",     P_HEALING_SPELL,		   5,  7, 5, 1, IMMEDIATE, CLR_BRIGHT_GREEN),
SPELL("extra healing",   "plaid",       P_HEALING_SPELL,		  22,  5, 3, 1, IMMEDIATE, CLR_GREEN),
SPELL("restore ability", "light brown", P_HEALING_SPELL,		  25,  5, 2, 1, NODIR,     CLR_BROWN),
SPELL("invisibility",    "dark brown",  P_ESCAPE_SPELL,		  20,  5, 2, 1, NODIR,     CLR_BROWN),
SPELL("detect treasure", "gray",        P_DIVINATION_SPELL,	  20,  5, 4, 1, NODIR,     CLR_GRAY),
SPELL("remove curse",    "wrinkled",    P_CLERIC_SPELL,		  25,  5, 3, 1, NODIR,     HI_PAPER),
SPELL("magic mapping",   "dusty",       P_DIVINATION_SPELL,	  18,  7, 5, 1, NODIR,     HI_PAPER),
SPELL("identify",        "bronze",      P_DIVINATION_SPELL,	  20,  6, 3, 1, NODIR,     HI_COPPER),
SPELL("turn undead",     "copper",      P_CLERIC_SPELL,		  11,  8, 6, 1, IMMEDIATE, HI_COPPER),
SPELL("polymorph creature", "silver",   P_MATTER_SPELL,		  10,  8, 6, 1, IMMEDIATE, HI_SILVER),
SPELL("teleport away",   "gold",        P_ESCAPE_SPELL,		  15,  6, 6, 1, IMMEDIATE, HI_GOLD),
SPELL("create familiar", "glittering",  P_CLERIC_SPELL,		  10,  7, 3, 1, NODIR,     CLR_WHITE),
SPELL("cancellation",    "shining",     P_MATTER_SPELL,		  15,  8, 7, 1, IMMEDIATE, CLR_WHITE),
SPELL("protection",	    "dull",        P_CLERIC_SPELL,		  13,  3, 1, 1, NODIR,     HI_PAPER),
SPELL("jumping",			 "thin",        P_ESCAPE_SPELL,		  15,  3, 2, 1, IMMEDIATE, HI_PAPER),
SPELL("stone to flesh",	 "thick",       P_HEALING_SPELL,		  15,  1, 3, 1, IMMEDIATE, HI_PAPER),
SPELL("chain lightning",	 "chartreuse",	 P_ATTACK_SPELL,		  10,  4, 2, 1, NODIR,     CLR_GREEN),
SPELL("tempest",		 "decrepit",    P_MATTER_SPELL,		  10,  3, 2, 1, NODIR,     CLR_BROWN),
SPELL("repair armor",	 "paperback",   P_MATTER_SPELL,		  15,  6, 3, 1, IMMEDIATE, HI_PAPER),
SPELL("poison blast",	 "sticky",      P_MATTER_SPELL,		  10,  7, 5, 1, RAY,       CLR_GREEN),
SPELL("shocking grasp",	 "canvas",      P_ENCHANTMENT_SPELL,		  25,  2, 1, 1, NODIR,     CLR_BROWN),
SPELL("lightning bolt",	 "hardcover",   P_ATTACK_SPELL,		  10,  5, 3, 1, RAY,       CLR_BROWN),
SPELL("acid blast",		 "glossy",      P_ATTACK_SPELL,		  10,  6, 4, 1, RAY,       HI_PAPER),
/* level 6 and 7 destructive spells outside the attack school; their 30
   points of probability came from force bolt, sleep, magic missile, healing
   and create monster (mindburn's 6 went back, see below) */
SPELL("holy smite",		 "scorched",    P_CLERIC_SPELL,		   6,  8, 6, 1, IMMEDIATE, CLR_YELLOW),
SPELL("true strike",		 "feathered",   P_DIVINATION_SPELL,	   6,  7, 6, 1, NODIR,     CLR_WHITE),
/* mindburn was removed (vicious mockery is the enchantment school's damage
   spell).  Its slot and its appearance stay so that the object numbers and
   the shuffled appearances do not move and old saves still load: it is never
   generated (probability 0, its 6 went back to force bolt, sleep, magic
   missile, healing and create monster) and cannot be wished for, and a
   copy from an old game is a blank book (see study_book() in spell.c). */
OBJECT(OBJ("mindburn", "embossed"),
       BITS(0,0,0,0,1,0,0,1,0,0,IMMEDIATE,P_ENCHANTMENT_SPELL,PAPER), 0,
       SPBOOK_CLASS, 0, 7, 50, 600, 0, 0, 0, 6, 20, CLR_MAGENTA),
SPELL("exile",			 "mildewed",    P_ESCAPE_SPELL,		   6,  9, 7, 1, IMMEDIATE, CLR_BLACK),
SPELL("power surge",		 "crackling",   P_HEALING_SPELL,		   6,  7, 6, 1, IMMEDIATE, CLR_BRIGHT_GREEN),
/* three spare appearances: no spellbook has them, so they only dilute the
   looks that the real books can get */
SPELL("vicious mockery",	 "starry",      P_ENCHANTMENT_SPELL,	   6,  1, 1, 1, IMMEDIATE, CLR_BLUE),
/* banish agony and bedevil: 20 points of probability from force bolt, sleep,
   healing, cure blindness, slow monster and light */
SPELL("banish agony",	 "cerulean",    P_HEALING_SPELL,	  10,  3, 2, 1, IMMEDIATE, CLR_BRIGHT_BLUE),
SPELL("bedevil",		 "vermillion",  P_ATTACK_SPELL,		  10,  3, 2, 1, IMMEDIATE, CLR_RED),
/* inflict wounds and regenerate wounds: 20 points of probability from knock,
   confuse monster, obtain food and detect monsters */
SPELL("inflict wounds",	 "neon purple", P_CLERIC_SPELL,	  10,  3, 3, 1, IMMEDIATE, CLR_BRIGHT_MAGENTA),
SPELL("regenerate wounds", "royal blue", P_CLERIC_SPELL,	  10,  2, 2, 1, NODIR,     CLR_BLUE),
/* insight, aegis and vampiric grasp: 35 points of probability from detect
   monsters, healing, sleep, force bolt, cure blindness, slow monster, light,
   cause fear, obtain food, confuse monster and haste self */
SPELL("insight",		 "hunter green", P_DIVINATION_SPELL,	  15,  1, 1, 1, NODIR,     CLR_GREEN),
SPELL("aegis",			 "ultramarine", P_CLERIC_SPELL,		  10,  4, 4, 1, NODIR,     CLR_BLUE),
SPELL("vampiric grasp",	 "hyacinth",    P_ATTACK_SPELL,		  10,  4, 4, 1, NODIR,     CLR_MAGENTA),
SPELL((char *)0,		 "demonflesh",  P_NONE,			   0,  0, 1, 1, NODIR,     CLR_RED),
SPELL((char *)0,		 "devilhide",   P_NONE,			   0,  0, 1, 1, NODIR,     CLR_BROWN),
/* blank spellbook must come last because it retains its description */
SPELL("blank paper",     "plain",       P_NONE,					  18,  0, 0, 0, 0,         HI_PAPER),
/* a special, one of a kind, spellbook */
OBJECT(OBJ("Book of the Dead", "papyrus"), BITS(0,0,1,0,1,0,1,1,0,0,0,P_NONE,PAPER), 0,
	SPBOOK_CLASS, 0, 0,20, 10000, 0, 0, 0, 7, 20, HI_PAPER),
#undef SPELL

/* wands ... */
#define WAND(name,typ,prob,cost,mgc,dir,metal,color) OBJECT( \
		OBJ(name,typ), BITS(0,0,1,0,mgc,1,0,0,0,0,dir,P_NONE,metal), 0, \
		WAND_CLASS, prob, 0, 7, cost, 0, 0, 0, 0, 30, color )
WAND("light",          "glass",    66, 100, 1, NODIR,     GLASS,    HI_GLASS),
WAND("secret door detection", "balsa",
				   50, 150, 1, NODIR,	  WOOD,     HI_WOOD),
WAND("enlightenment",  "crystal",  15, 150, 1, NODIR,     GLASS,    HI_GLASS),
WAND("create monster", "maple",    30, 200, 1, NODIR,     WOOD,     HI_WOOD),
WAND("wishing",        "pine",      1,12500, 1, NODIR,     WOOD,     HI_WOOD),
WAND("nothing",        "oak",      23, 100, 0, IMMEDIATE, WOOD,     HI_WOOD),
WAND("striking",       "ebony",    52, 150, 1, IMMEDIATE, WOOD,     HI_WOOD),
WAND("make invisible", "marble",   40, 150, 1, IMMEDIATE, MINERAL,  HI_MINERAL),
WAND("slow monster",   "tin",      41, 150, 1, IMMEDIATE, METAL,    HI_METAL),
WAND("speed monster",  "brass",    41, 150, 1, IMMEDIATE, COPPER,   HI_COPPER),
WAND("undead turning", "copper",   41, 150, 1, IMMEDIATE, COPPER,   HI_COPPER),
WAND("polymorph",      "silver",   45, 200, 1, IMMEDIATE, SILVER,   HI_SILVER),
WAND("cancellation",   "platinum", 45, 200, 1, IMMEDIATE, PLATINUM, CLR_WHITE),
WAND("teleportation",  "iridium",  40, 200, 1, IMMEDIATE, METAL,    CLR_BRIGHT_CYAN),
WAND("opening",        "zinc",     25, 150, 1, IMMEDIATE, METAL,    HI_METAL),
WAND("locking",        "aluminum", 25, 150, 1, IMMEDIATE, METAL,    HI_METAL),
WAND("probing",        "uranium",  30, 150, 1, IMMEDIATE, METAL,    HI_METAL),
WAND("digging",        "iron",     50, 150, 1, RAY,       IRON,     HI_METAL),
WAND("magic missile",  "steel",    45, 150, 1, RAY,       IRON,     HI_METAL),
WAND("fire",           "hexagonal",35, 175, 1, RAY,       IRON,     HI_METAL),
WAND("cold",           "short",    35, 175, 1, RAY,       IRON,     HI_METAL),
WAND("sleep",          "runed",    40, 175, 1, RAY,       IRON,     HI_METAL),
WAND("death",          "long",      5, 500, 1, RAY,       IRON,     HI_METAL),
WAND("lightning",      "curved",   35, 175, 1, RAY,       IRON,     HI_METAL),
WAND("acid",           "zirconium",30, 175, 1, RAY,       METAL,    CLR_YELLOW),	/* JadeHack */
WAND("wind",           "forked",   30, 150, 1, IMMEDIATE, WOOD,     HI_WOOD),
WAND("stasis",        "spiked",   45, 150, 1, NODIR,     IRON,     CLR_RED),	/* NetHack 5.0 */
WAND("stinking fog",   "jeweled",  40, 150, 1, IMMEDIATE, METAL,    CLR_GREEN),
#undef WAND

/* coins ... - so far, gold is all there is */
#define COIN(name,prob,metal,worth) OBJECT( \
		OBJ(name,(char *)0), BITS(0,1,0,0,0,0,0,0,0,0,0,P_NONE,metal), 0, \
		COIN_CLASS, prob, 0, 1, worth, 0, 0, 0, 0, 0, HI_GOLD )
	COIN("gold piece",      1000, GOLD,1),
#undef COIN

/* gems ... - includes stones and rocks but not boulders */
#define GEM(name,desc,prob,wt,gval,nutr,mohs,glass,color) OBJECT( \
	    OBJ(name,desc), \
	    BITS(0,1,0,0,0,0,0,0,0,HARDGEM(mohs),0,-P_SLING,glass), 0, \
	    GEM_CLASS, prob, 0, 1, gval, 3, 3, 0, 0, nutr, color )
#define ROCK(name,desc,kn,prob,wt,gval,sdam,ldam,mgc,nutr,mohs,glass,color) OBJECT( \
	    OBJ(name,desc), \
	    BITS(kn,1,0,0,mgc,0,0,0,0,HARDGEM(mohs),0,-P_SLING,glass), 0, \
	    GEM_CLASS, prob, 0, wt, gval, sdam, ldam, 0, 0, nutr, color )
GEM("dilithium crystal", "white",      2,  1, 4500, 15,  5, GEMSTONE, CLR_WHITE),
GEM("diamond", "white",                3,  1, 4000, 15, 10, GEMSTONE, CLR_WHITE),
GEM("ruby", "red",                     4,  1, 3500, 15,  9, GEMSTONE, CLR_RED),
GEM("jacinth", "orange",               3,  1, 3250, 15,  9, GEMSTONE, CLR_ORANGE),
GEM("sapphire", "blue",                4,  1, 3000, 15,  9, GEMSTONE, CLR_BLUE),
GEM("black opal", "black",             3,  1, 2500, 15,  8, GEMSTONE, CLR_BLACK),
GEM("emerald", "green",                5,  1, 2500, 15,  8, GEMSTONE, CLR_GREEN),
GEM("turquoise", "green",              6,  1, 2000, 15,  6, GEMSTONE, CLR_GREEN),
GEM("citrine", "yellow",               4,  1, 1500, 15,  6, GEMSTONE, CLR_YELLOW),
GEM("aquamarine", "green",             6,  1, 1500, 15,  8, GEMSTONE, CLR_GREEN),
GEM("amber", "yellowish brown",        8,  1, 1000, 15,  2, GEMSTONE, CLR_BROWN),
GEM("topaz", "yellowish brown",       10,  1,  900, 15,  8, GEMSTONE, CLR_BROWN),
GEM("jet", "black",                    6,  1,  850, 15,  7, GEMSTONE, CLR_BLACK),
GEM("opal", "white",                  12,  1,  800, 15,  6, GEMSTONE, CLR_WHITE),
GEM("chrysoberyl", "yellow",           8,  1,  700, 15,  5, GEMSTONE, CLR_YELLOW),
GEM("garnet", "red",                  12,  1,  700, 15,  7, GEMSTONE, CLR_RED),
GEM("amethyst", "violet",             14,  1,  600, 15,  7, GEMSTONE, CLR_MAGENTA),
GEM("jasper", "red",                  15,  1,  500, 15,  7, GEMSTONE, CLR_RED),
GEM("fluorite", "violet",             15,  1,  400, 15,  4, GEMSTONE, CLR_MAGENTA),
GEM("obsidian", "black",               9,  1,  200, 15,  6, GEMSTONE, CLR_BLACK),
GEM("agate", "orange",                12,  1,  200, 15,  6, GEMSTONE, CLR_ORANGE),
GEM("jade", "green",                  10,  1,  300, 15,  6, GEMSTONE, CLR_GREEN),
GEM("worthless piece of white glass", "white",   77, 1, 0, 6, 5, GLASS, CLR_WHITE),
GEM("worthless piece of blue glass", "blue",     77, 1, 0, 6, 5, GLASS, CLR_BLUE),
GEM("worthless piece of red glass", "red",       77, 1, 0, 6, 5, GLASS, CLR_RED),
GEM("worthless piece of yellowish brown glass", "yellowish brown",
						 77, 1, 0, 6, 5, GLASS, CLR_BROWN),
GEM("worthless piece of orange glass", "orange", 76, 1, 0, 6, 5, GLASS, CLR_ORANGE),
GEM("worthless piece of yellow glass", "yellow", 77, 1, 0, 6, 5, GLASS, CLR_YELLOW),
GEM("worthless piece of black glass",  "black",  76, 1, 0, 6, 5, GLASS, CLR_BLACK),
GEM("worthless piece of green glass", "green",   77, 1, 0, 6, 5, GLASS, CLR_GREEN),
GEM("worthless piece of violet glass", "violet", 77, 1, 0, 6, 5, GLASS, CLR_MAGENTA),

/* Placement note: there is a wishable subrange for
 * "gray stones" in the o_ranges[] array in objnam.c
 * that is currently everything between luckstones and flint (inclusive).
 */
ROCK("luckstone", "gray",	0,  8,  10, 60, 3, 3, 1, 10, 7, MINERAL, CLR_GRAY),
ROCK("loadstone", "gray",	0,  9, 500,  1, 3, 3, 1, 10, 6, MINERAL, CLR_GRAY),
/* always generated cursed; adds to natural healing (see healthstone_mod()
 * in allmain.c); as common as a luckstone, so the rocks give up 8 */
ROCK("healthstone", "gray",	0,  8,  10, 100, 3, 3, 1, 10, 6, MINERAL, CLR_GRAY),
/* soaks up a curse-items effect (see rndcurse() in sit.c) in your pack */
ROCK("talisman stone", "gray",	0,  7,  10, 120, 3, 3, 1, 10, 6, MINERAL, CLR_GRAY),
ROCK("touchstone", "gray",	0,  7,  10, 45, 3, 3, 1, 10, 6, MINERAL, CLR_GRAY),
ROCK("salt chunk", "gray", 0,  5,   5,  1, 2, 2, 0, 10, 2, MINERAL, CLR_GRAY),
ROCK("flint", "gray",		0,  9,   1,  1, 6, 6, 0, 10, 7, MINERAL, CLR_GRAY),
ROCK("rock", (char *)0,		1, 85,  10,  0, 3, 3, 0, 10, 7, MINERAL, CLR_GRAY),
#undef GEM
#undef ROCK

/* miscellaneous ... */
/* Note: boulders and rocks are not normally created at random; the
 * probabilities only come into effect when you try to polymorph them.
 * Boulders weigh more than MAX_CARR_CAP; statues use corpsenm to take
 * on a specific type and may act as containers (both affect weight).
 */
OBJECT(OBJ("boulder",(char *)0), BITS(1,0,0,0,0,0,0,0,1,0,0,P_NONE,MINERAL), 0,
		ROCK_CLASS,   100, 0, 6000,  0, 20, 20, 0, 0, 2000, HI_MINERAL),
OBJECT(OBJ("statue", (char *)0), BITS(1,0,0,1,0,0,0,0,0,0,0,P_NONE,MINERAL), 0,
		ROCK_CLASS,   900, 0, 2500,  0, 20, 20, 0, 0, 2500, CLR_WHITE),
OBJECT(OBJ("skull", (char *)0), BITS(1,0,0,1,0,0,0,0,0,0,0,P_NONE,BONE), 0,
		ROCK_CLASS,   0, 0, 10,  0, 3, 3, 0, 0, 10, CLR_WHITE),

OBJECT(OBJ("heavy iron ball", (char *)0), BITS(1,0,0,0,0,0,0,0,0,0,WHACK,P_NONE,IRON), 0,
		BALL_CLASS,  1000, 0,  480, 10, 25, 25, 0, 0,  200, HI_METAL),
						/* +d4 when "very heavy" */
OBJECT(OBJ("iron chain", (char *)0), BITS(1,0,0,0,0,0,0,0,0,0,WHACK,P_NONE,IRON), 0,
		CHAIN_CLASS, 1000, 0,  120,  0,  4,  4, 0, 0,  200, HI_METAL),
						/* +1 both l & s */

OBJECT(OBJ("blinding venom", "splash of venom"),
		BITS(0,1,0,0,0,0,0,1,0,0,0,P_NONE,LIQUID), 0,
		VENOM_CLASS,  500, 0,	 1,  0,  0,  0, 0, 0,	 0, HI_ORGANIC),
OBJECT(OBJ("acid venom", "splash of venom"),
		BITS(0,1,0,0,0,0,0,1,0,0,0,P_NONE,LIQUID), 0,
		VENOM_CLASS,  500, 0,	 1,  0,  6,  6, 0, 0,	 0, HI_ORGANIC),
		/* +d6 small or large */


#define FURN(name,desc,wt,material,chr,color) OBJECT(	\
	    OBJ(name,desc), \
	    BITS(0,1,0,0,0,0,0,1,1,0,0,0,material), 0, \
	    FURNITURE_CLASS, 0, 0, wt, 0, 3, 3, chr, 0, 0, color )
	/* oc_oc1 == map symbol */
	FURN("throne", (char *)0, 5000, MINERAL, '\\', CLR_YELLOW),
	FURN("gravestone", (char *)0, 3500, MINERAL, '|', CLR_GRAY),
	FURN("brazier", (char *)0, 5000, MINERAL, '(', CLR_YELLOW),
#ifdef SINKS
	FURN("kitchen sink", (char *)0, 1000, METAL, '#', CLR_GRAY),
#endif
#undef FURN

/* fencepost, the deadly Array Terminator -- name [1st arg] *must* be NULL */
	OBJECT(OBJ((char *)0,(char *)0), BITS(0,0,0,0,0,0,0,0,0,0,0,P_NONE,0), 0,
		ILLOBJ_CLASS, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
}; /* objects[] */

#ifndef OBJECTS_PASS_2_

/* perform recursive compilation for second structure */
#  undef OBJ
#  undef OBJECT
#  define OBJECTS_PASS_2_
#include "objects.c"

void NDECL(objects_init);

/* dummy routine used to force linkage */
void
objects_init()
{
    return;
}

#endif	/* !OBJECTS_PASS_2_ */

/*objects.c*/
