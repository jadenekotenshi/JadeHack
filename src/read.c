/*	SCCS Id: @(#)read.c	3.4	2003/10/22	*/
/* Copyright (c) Stichting Mathematisch Centrum, Amsterdam, 1985. */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"

/* KMH -- Copied from pray.c; this really belongs in a header file */
#define DEVOUT 14
#define STRIDENT 4

#define Your_Own_Role(mndx) \
	((mndx) == urole.malenum || \
	 (urole.femalenum != NON_PM && (mndx) == urole.femalenum))
#define Your_Own_Race(mndx) \
	((mndx) == urace.malenum || \
	 (urace.femalenum != NON_PM && (mndx) == urace.femalenum))

#ifdef OVLB

boolean	known;

static NEARDATA const char readable[] =
		   { ALL_CLASSES, SCROLL_CLASS, SPBOOK_CLASS, 0 };
static const char all_count[] = { ALLOW_COUNT, ALL_CLASSES, 0 };

static void FDECL(wand_explode, (struct obj *));
static void NDECL(do_class_genocide);
static void FDECL(stripspe,(struct obj *));
static void FDECL(p_glow1,(struct obj *));
static void FDECL(p_glow2,(struct obj *,const char *));
static void FDECL(randomize,(int *, int));
static void FDECL(forget_single_object, (int));
static void FDECL(forget, (int));
static void FDECL(maybe_tame, (struct monst *,struct obj *));

STATIC_PTR void FDECL(set_lit, (int,int,genericptr_t));
STATIC_PTR void FDECL(flood_square, (int,int,genericptr_t));

int
doread()
{
	register struct obj *scroll;
	register boolean confused;

	known = FALSE;
	if(check_capacity((char *)0)) return (0);
	scroll = getobj(readable, "read");
	if(!scroll) return(0);

	/* outrumor has its own blindness check */
	if(scroll->otyp == FORTUNE_COOKIE) {
	    if(flags.verbose)
		You("break up the cookie and throw away the pieces.");
	    outrumor(bcsign(scroll), BY_COOKIE);
	    if (!Blind) u.uconduct.literate++;
	    useup(scroll);
	    return(1);
#ifdef TOURIST
	} else if (scroll->otyp == T_SHIRT) {
	    static const char *shirt_msgs[] = { /* Scott Bigham */
    "I explored the Dungeons of Doom and all I got was this lousy T-shirt!",
    "Is that Mjollnir in your pocket or are you just happy to see me?",
    "It's not the size of your sword, it's how #enhance'd you are with it.",
    "Madame Elvira's House O' Succubi Lifetime Customer",
    "Madame Elvira's House O' Succubi Employee of the Month",
    "Ludios Vault Guards Do It In Small, Dark Rooms",
    "Yendor Military Soldiers Do It In Large Groups",
    "I survived Yendor Military Boot Camp",
    "Ludios Accounting School Intra-Mural Lacrosse Team",
    "Oracle(TM) Fountains 10th Annual Wet T-Shirt Contest",
    "Hey, black dragon!  Disintegrate THIS!",
    "I'm With Stupid -->",
    "Don't blame me, I voted for Izchak!",
    "Don't Panic",				/* HHGTTG */
    "Furinkan High School Athletic Dept.",	/* Ranma 1/2 */
    "Hel-LOOO, Nurse!",			/* Animaniacs */

    "=^.^=",
    "100% goblin hair - do not wash",
    "Aberzombie and Fitch",
    "Aim >>> <<< here",
    "cK -- Cockatrice touches the Kop",
    "Croesus for President 2008 - Campaign Finance Reform Now (for the other guy)",
    "- - - - - - CUT HERE - - - - - -",
    "Don't ask me, I only adventure here",
    "Down With Pants!",
    "d, your dog or a killer?",
    "FREE PUG AND NEWT!",
    "Gehennoms Angels",
    "Glutton For Punishment",
    "Go Team Ant!",
    "Got Newt?",
    "Heading for Godhead",
    "Hey! Nymphs! Steal This T-Shirt!",
    "I <3 Dungeon of Doom",
    "I <3 Maud",
    "I am a Valkyrie. If you see me running, try to keep up.",
    "I Am Not a Pack Rat - I Am a Collector",
    "I bounced off a rubber tree",
    "If you can read this, I can hit you with my polearm",
    "I'm Confused!",
    "I met Carl, the swordmaster of Jambalaya island and all I got was this lousy t-shirt",
    "I'm in ur base, killin ur doods",
    "I scored with the princess",
    "I Support Single Succubi",
    "I want to live forever or die in the attempt.",
    "Kop Killaz",
    "Lichen Park",
    "LOST IN THOUGHT - please send search party",
    "Meat Is Mordor",
    "Minetown Better Business Bureau",
    "Minetown Watch",
    "Ms. Palm's House of Negotiable Affection -- A Very Reputable House Of Disrepute",
    "^^  My eyes are up there!  ^^",
    "Neferet/Pelias '08",
    "Next time you wave at me, use more than one finger, please.",
    "No Outfit Is Complete Without a Little Cat Fur",
    "Objects In This Shirt Are Closer Than They Appear",
    "Protection Racketeer",
    "P Happens",
    "Real men love Crom",
    "Rodney in '08. OR ELSE!",
    "Sokoban Gym -- Get Strong or Die Trying",
    "Somebody stole my Mojo!",
    "The Hellhound Gang",
    "The Werewolves",
    "They Might Be Storm Giants",
    "Up with miniskirts!",
    "Weapons don't kill people, I kill people",
    "Where's the beef?",
    "White Zombie",
    "Worship me",
    "You laugh because I'm different, I laugh because you're about to die",
    "You're killing me!",
    "You should hear what the voices in my head are saying about you.",
	    };
	    char buf[BUFSZ];
	    int erosion;

	    if (Blind) {
		You_cant("feel any Braille writing.");
		return 0;
	    }
	    /* can't read a shirt worn under a suit; under a cloak is OK
	       (NetHack 3.6.0 fix); a suit of crystal can be seen through */
	    if (uarm && scroll == uarmu && uarm->otyp != CRYSTAL_CUIRASS) {
		char sbuf[BUFSZ];

		pline("%s shirt is obscured by %s %s.",
		      scroll->unpaid ? "That" : "Your",
		      shk_your(sbuf, uarm), xname(uarm));
		return 0;
	    }
	    u.uconduct.literate++;
	    if(flags.verbose)
		pline("It reads:");
	    Strcpy(buf, shirt_msgs[scroll->o_id % SIZE(shirt_msgs)]);
	    erosion = greatest_erosion(scroll);
	    if (erosion)
		wipeout_text(buf,
			(int)(strlen(buf) * erosion / (2*MAX_ERODE)),
			     scroll->o_id ^ (unsigned)u.ubirthday);
	    pline("\"%s\"", buf);
	    return 1;
	} else if (scroll->otyp == CREDIT_CARD) {
	    static const char *card_msgs[] = {
		"Leprechaun Gold Tru$t - Shamrock Card",
		"Magic Memory Vault Charge Card",
		"Larn National Bank", /* Larn */
		"First Bank of Omega", /* Omega */
		"Bank of Zork - Frobozz Magic Card", /* Zork */
		"Ankh-Morpork Merchant's Guild Barter Card",
		"Ankh-Morpork Thieves' Guild Unlimited Transaction Card",
		"Ransmannsby Moneylenders Association",
		"Bank of Gehennom - 99% Interest Card",
		"Yendorian Express - Copper Card",
		"Yendorian Express - Silver Card",
		"Yendorian Express - Gold Card",
		"Yendorian Express - Mithril Card",
		"Yendorian Express - Platinum Card",
            };
            if (Blind) {
                You("feel the embossed numbers:");
            } else {
		if(flags.verbose)
                    pline("It reads:");
                pline("\"%s\"", scroll->oartifact ? card_msgs[SIZE(card_msgs)-1]
		      : card_msgs[scroll->o_id % (SIZE(card_msgs)-1)]);
            }
            /* Make a credit card number */
	    pline("\"%ld0%ld %ld%ld1 0%d%ld0\"", ((scroll->o_id % 89)+10), (scroll->o_id % 4),
		  (((scroll->o_id * 499) % 899999) + 100000), (scroll->o_id % 10),
		  (!(scroll->o_id % 3)), ((scroll->o_id * 7) % 10));
            u.uconduct.literate++;
            return 1;
#endif	/* TOURIST */
	} else if (scroll->otyp == ALCHEMY_SMOCK) {
	    static const char *apron_msgs[] = {
		"Kiss the cook",
		"I'm making SCIENCE!",
		"Don't mess with the chef",
		"Don't make me poison you",
		"Gehennom's Kitchen",
		"Rat: The other white meat",
		"If you can't stand the heat, get out of Gehennom!",
		"If we weren't meant to eat animals, why are they made out of meat?",
		"If you don't like the food, I'll stab you"
	    };
	    char buf[BUFSZ];
	    int erosion;
	    /* duplicates the t-shirt read code */
	    if (Blind) {
		You_cant("feel any Braille writing.");
		return 0;
	    }
	    u.uconduct.literate++;
	    if(flags.verbose)
		pline("It reads:");
	    Strcpy(buf, apron_msgs[scroll->o_id % SIZE(apron_msgs)]);
	    erosion = greatest_erosion(scroll);
	    if (erosion)
		wipeout_text(buf,
			(int)(strlen(buf) * erosion / (2*MAX_ERODE)),
			     scroll->o_id ^ (unsigned)u.ubirthday);
	    pline("\"%s\"", buf);
	    return 1;
        } else if (scroll->otyp == TIN) {
	    static const char *tin_jokes[] = {
		"Tuna Fish - expires Feb 6, 1989",
		"Water Chestnuts - be sure to eat while underwater",
		"Yendorian Brand Applesauce",
		"This Tin Is Not Booby-Trapped",
		"Fresh Tinned Adventurer Meat",
		"Rare Meat of a Genocided %s"
	    };
	    if (scroll->spe == -1) {	/* made at home: no label */
		pline("This %s has no label.", singular(scroll, xname));
		return(0);
	    } else {
		if (Blind) {
		    You_cant("feel any Braille writing.");
		    return 0;
		}
		/* the same tin always says the same thing: either the truth,
		   or something that has nothing to do with what is inside */
		if (scroll->o_id % 2) {
		    pline("The label reads: \"%s\"", tin_content_text(scroll));
		} else {
		    unsigned j = (scroll->o_id / 2) % SIZE(tin_jokes);
		    char buf[BUFSZ];

		    if (j == SIZE(tin_jokes) - 1)
			Sprintf(buf, tin_jokes[j], rndmonnam());
		    else
			Strcpy(buf, tin_jokes[j]);
		    pline("The label reads: \"%s\"", buf);
		}
		u.uconduct.literate++;
		return 1;
	    }
	} else if (scroll->otyp == C_RATION || scroll->otyp == K_RATION) {
	    static const char *army_foods[] = {
		"Meat, Beans and Biscuits",	/* more or less authentic */
		"Ham and Eggs, Chopped",
		"Beef and Potatoes with Gravy",
		"Pork Loaf and Crackers",
		"Chicken and Vegetables",
		"Spiced Beef and Fruit Bar",
		"Cheese, Processed, and Cigarettes (4)"
	    };
	    if (Blind) {
		You_cant("feel any Braille writing.");
		return 0;
	    }
	    pline("The label reads: \"%s\"",
		  army_foods[scroll->o_id % SIZE(army_foods)]);
	    u.uconduct.literate++;
	    return 1;
	} else if (scroll->otyp == CAN_OF_GREASE) {
            pline("This %s has no label.", singular(scroll, xname));
            return(0);
	} else if (scroll->otyp == CANDY_BAR) {
	    static const char *wrapper_msgs[] = {
		"Apollo",	/* Lost */
		"Moon Crunchy", /* South Park */
		"Snacky Cake",
		"Chocolate Nuggie",
		"The Small Bar",
		"Crispy Yum Yum",
		"Nilla Crunchie",
		"Berry Bar",
		"Choco Nummer",
		"Om-nom",	/* Cat Macro */
		"Fruity Oaty",	/* Serenity */
		"Wonka"		/* Charlie and the Chocolate Factory */
	    };
	    if (Blind) {
		You_cant("feel any Braille writing.");
		return 0;
	    }
	    pline("The wrapper reads: \"%s\"", wrapper_msgs[scroll->o_id % SIZE(wrapper_msgs)]);
	    u.uconduct.literate++;
	    return 1;
	} else if (OBJ_DESCR(objects[scroll->otyp]) &&
		   !strncmp(OBJ_DESCR(objects[scroll->otyp]), "runed", 5) &&
		   scroll->oclass != SCROLL_CLASS &&
		   scroll->oclass != SPBOOK_CLASS) {
	    if (scroll->otyp == RUNESWORD) {
	        You_cant("decipher the arcane runes.");
		return 0;
	    } if (!Race_if(PM_ELF) && !Role_if(PM_ARCHEOLOGIST)) {
	        You_cant("decipher the Elvish runes.");
		return 0;
	    }
            u.uconduct.literate++;
	    if (objects[scroll->otyp].oc_merge) {
		if (Blind)
		    You("feel the engraved runes:");
		else if (flags.verbose) pline("The runes read:");
		pline("\"Made in Elfheim.\"");
		return 1;
	    } else {
		/* "Avoid any artifact with Runes on it, even if the Runes
		 *  prove only to spell the maker's name." -- Diana Wynne Jones
		 */
		if (Blind)
		    You("feel the engraved signature:");
		else pline("It is signed:");
	        pline("\"%s\"", elf_name(scroll->o_id));
	        return 1;
	    }
	} else if (scroll->oclass != SCROLL_CLASS
		&& scroll->oclass != SPBOOK_CLASS) {
	    pline(silly_thing_to, "read");
	    return(0);
	} else if (Blind) {
	    const char *what = 0;
	    if (scroll->oclass == SPBOOK_CLASS) {
		/* the one book that can be read blind is the cure for
		   blindness, once you know it when you hold it */
		if (!(scroll->otyp == SPE_CURE_BLINDNESS &&
		      objects[SPE_CURE_BLINDNESS].oc_name_known))
		    what = "mystic runes";
	    } else if (!scroll->dknown)
		what = "formula on the scroll";
	    if (what) {
		pline("Being blind, you cannot read the %s.", what);
		return(0);
	    }
	}

	/* Actions required to win the game aren't counted towards conduct */
	if (scroll->otyp != SPE_BOOK_OF_THE_DEAD &&
		scroll->otyp != SPE_BLANK_PAPER &&
		scroll->otyp != SCR_BLANK_PAPER)
	    u.uconduct.literate++;

	/* the Marauder's Map is read like the clairvoyance spell and never
	   used up */
	if (scroll->oartifact == ART_MARAUDER_S_MAP) {
	    You("study %s.", the(artiname(scroll->oartifact)));
	    do_vicinity_map();
	    return 1;
	}

	confused = (Confusion != 0);
#ifdef MAIL
	if (scroll->otyp == SCR_MAIL) confused = FALSE;
#endif
	if(scroll->oclass == SPBOOK_CLASS) {
	    return(study_book(scroll));
	}
	scroll->in_use = TRUE;	/* scroll, not spellbook, now being read */
	if(scroll->otyp != SCR_BLANK_PAPER) {
	  if(Blind)
	    pline("As you %s the formula on it, the scroll disappears.",
			is_silent(youmonst.data) ? "cogitate" : "pronounce");
	  else
	    pline("As you read the scroll, it disappears.");
	  if(confused) {
	    if (Hallucination)
		pline("Being so trippy, you screw up...");
	    else
		pline("Being confused, you mis%s the magic words...",
			is_silent(youmonst.data) ? "understand" : "pronounce");
	  }
	}
	if(!seffects(scroll))  {
		if(!objects[scroll->otyp].oc_name_known) {
		    if(known) {
			makeknown(scroll->otyp);
			more_experienced(0,10);
		    } else if(!objects[scroll->otyp].oc_uname)
			docall(scroll);
		}
		if(scroll->otyp != SCR_BLANK_PAPER)
			useup(scroll);
		else scroll->in_use = FALSE;
	}
	return(1);
}

static void
stripspe(obj)
register struct obj *obj;
{
	if (obj->blessed) pline("%s", nothing_happens);
	else {
		if (obj->spe > 0) {
		    obj->spe = 0;
		    if (obj->otyp == OIL_LAMP || obj->otyp == BRASS_LANTERN)
			obj->age = 0;
		    Your("%s %s briefly.",xname(obj), otense(obj, "vibrate"));
		} else pline("%s", nothing_happens);
	}
}

static void
p_glow1(otmp)
register struct obj	*otmp;
{
	Your("%s %s briefly.", xname(otmp),
	     otense(otmp, Blind ? "vibrate" : "glow"));
}

static void
p_glow2(otmp,color)
register struct obj	*otmp;
register const char *color;
{
	Your("%s %s%s%s for a moment.",
		xname(otmp),
		otense(otmp, Blind ? "vibrate" : "glow"),
		Blind ? "" : " ",
		Blind ? nul : hcolor(color));
}

/* Is the object chargeable?  For purposes of inventory display; it is */
/* possible to be able to charge things for which this returns FALSE. */
boolean
is_chargeable(obj)
struct obj *obj;
{
	if (obj->oclass == WAND_CLASS) return TRUE;
	/* known && !uname is possible after amnesia/mind flayer */
	if (obj->oclass == RING_CLASS)
	    return (boolean)(objects[obj->otyp].oc_charged &&
			(obj->known || objects[obj->otyp].oc_uname));
	if (is_weptool(obj))	/* specific check before general tools */
	    return FALSE;
	if (obj->oclass == TOOL_CLASS)
	    return (boolean)(objects[obj->otyp].oc_charged);
	return FALSE; /* why are weapons/armor considered charged anyway? */
}

/*
 * recharge an object; curse_bless is -1 if the recharging implement
 * was cursed, +1 if blessed, 0 otherwise.
 */
void
recharge(obj, curse_bless)
struct obj *obj;
int curse_bless;
{
	register int n;
	boolean is_cursed, is_blessed;

	is_cursed = curse_bless < 0;
	is_blessed = curse_bless > 0;

	if (obj->oclass == WAND_CLASS) {
	    /* undo any prior cancellation, even when is_cursed */
	    if (obj->spe == -1) obj->spe = 0;

	    /*
	     * Recharging might cause wands to explode.
	     *	v = number of previous recharges
	     *	      v = percentage chance to explode on this attempt
	     *		      v = cumulative odds for exploding
	     *	0 :   0       0
	     *	1 :   0.29    0.29
	     *	2 :   2.33    2.62
	     *	3 :   7.87   10.28
	     *	4 :  18.66   27.02
	     *	5 :  36.44   53.62
	     *	6 :  62.97   82.83
	     *	7 : 100     100
	     */
	    n = (int)obj->recharged;
	    if (n > 0 && (obj->otyp == WAN_WISHING || obj->otyp == WAN_DEATH ||
		    (n * n * n > rn2(7*7*7)))) {	/* recharge_limit */
		wand_explode(obj);
		return;
	    }
	    /* didn't explode, so increment the recharge count */
	    obj->recharged = (unsigned)(n + 1);

	    /* now handle the actual recharging */
	    if (is_cursed) {
		stripspe(obj);
	    } else {
		int lim = (obj->otyp == WAN_WISHING) ? 3 :
			(objects[obj->otyp].oc_dir != NODIR) ? 8 : 15;

		n = (lim == 3) ? 3 : rn1(5, lim + 1 - 5);
		if (!is_blessed) n = rnd(n);

		if (obj->spe < n) obj->spe = n;
		else obj->spe++;
		if (obj->otyp == WAN_WISHING && obj->spe > 3) {
		    wand_explode(obj);
		    return;
		}
		if (obj->spe >= lim) p_glow2(obj, NH_BLUE);
		else p_glow1(obj);
	    }

	} else if (obj->oclass == RING_CLASS &&
					objects[obj->otyp].oc_charged) {
	    /* charging does not affect ring's curse/bless status */
	    int s = is_blessed ? rnd(3) : is_cursed ? -rnd(2) : 1;
	    boolean is_on = (obj == uleft || obj == uright);

	    /* destruction depends on current state, not adjustment: a ring
	       that has already given warning goes, however it is charged */
	    if (obj->otrapped || (is_cursed && obj->spe <= -5)) {
		Your("%s %s momentarily, then %s!",
		     xname(obj), otense(obj,"pulsate"), otense(obj,"explode"));
		if (is_on) Ring_gone(obj);
		s = rnd(3 * abs(obj->spe));	/* amount of damage */
		useup(obj);
		losehp(s, "exploding ring", KILLED_BY_AN);
	    } else {
		long mask = is_on ? (obj == uleft ? LEFT_RING :
				     RIGHT_RING) : 0L;
		Your("%s spins %sclockwise for a moment.",
		     xname(obj), s < 0 ? "counter" : "");
		/* cause attributes and/or properties to be updated */
		if (is_on) Ring_off(obj);
		obj->spe += s;	/* update the ring while it's off */
		if (s < 0) {
		    /* each point lost may undo the flaw */
		    int pts;

		    for (pts = -s; pts > 0; pts--)
			if (obj->otrapped && rn2(2)) obj->otrapped = 0;
		} else if (obj->spe > 0 && rn2(7) < obj->spe) {
		    /* a warning, like a vibrating weapon; it does not hurt,
		       but the ring is now flawed and will not take another
		       charge */
		    Your("%s %s unexpectedly.", xname(obj),
			 otense(obj, "vibrate"));
		    obj->otrapped = 1;
		}
		if (is_on) setworn(obj, mask), Ring_on(obj);
		/* oartifact: if a touch-sensitive artifact ring is
		   ever created the above will need to be revised  */
	    }

	} else if (obj->oclass == TOOL_CLASS) {
	    int rechrg = (int)obj->recharged;

	    if (objects[obj->otyp].oc_charged) {
		/* tools don't have a limit, but the counter used does */
		if (rechrg < 7)	/* recharge_limit */
		    obj->recharged++;
	    }
	    switch(obj->otyp) {
	    case BELL_OF_OPENING:
		if (is_cursed) stripspe(obj);
		else if (is_blessed) obj->spe += rnd(3);
		else obj->spe += 1;
		if (obj->spe > 5) obj->spe = 5;
		break;
	    case MAGIC_MARKER:
	    case TINNING_KIT:
#ifdef TOURIST
	    case EXPENSIVE_CAMERA:
#endif
		if (is_cursed) stripspe(obj);
		else if (rechrg && obj->otyp == MAGIC_MARKER) {	/* previously recharged */
		    obj->recharged = 1;	/* override increment done above */
		    if (obj->spe < 3)
			Your("marker seems permanently dried out.");
		    else
			pline("%s", nothing_happens);
		} else if (is_blessed) {
		    n = rn1(16,15);		/* 15..30 */
		    if (obj->spe + n <= 50)
			obj->spe = 50;
		    else if (obj->spe + n <= 75)
			obj->spe = 75;
		    else {
			int chrg = (int)obj->spe;
			if ((chrg + n) > 127)
				obj->spe = 127;
			else
				obj->spe += n;
		    }
		    p_glow2(obj, NH_BLUE);
		} else {
		    n = rn1(11,10);		/* 10..20 */
		    if (obj->spe + n <= 50)
			obj->spe = 50;
		    else {
			int chrg = (int)obj->spe;
			if ((chrg + n) > 127)
				obj->spe = 127;
			else
				obj->spe += n;
		    }
		    p_glow2(obj, NH_WHITE);
		}
		break;
	    case OIL_LAMP:
	    case BRASS_LANTERN:
		if (is_cursed) {
		    stripspe(obj);
		    if (obj->lamplit) {
			if (!Blind)
			    pline("%s out!", Tobjnam(obj, "go"));
			end_burn(obj, TRUE);
		    }
		} else if (is_blessed) {
		    obj->spe = 1;
		    obj->age = 1500;
		    p_glow2(obj, NH_BLUE);
		} else {
		    obj->spe = 1;
		    obj->age += 750;
		    if (obj->age > 1500) obj->age = 1500;
		    p_glow1(obj);
		}
		break;
	    case CRYSTAL_BALL:
		if (is_cursed) stripspe(obj);
		else if (is_blessed) {
		    obj->spe = 6;
		    p_glow2(obj, NH_BLUE);
		} else {
		    if (obj->spe < 5) {
			obj->spe++;
			p_glow1(obj);
		    } else pline("%s", nothing_happens);
		}
		break;
	    case HORN_OF_PLENTY:
	    case BAG_OF_TRICKS:
	    case CAN_OF_GREASE:
		if (is_cursed) stripspe(obj);
		else if (is_blessed) {
		    if (obj->spe <= 10)
			obj->spe += rn1(10, 6);
		    else obj->spe += rn1(5, 6);
		    if (obj->spe > 50) obj->spe = 50;
		    p_glow2(obj, NH_BLUE);
		} else {
		    obj->spe += rnd(5);
		    if (obj->spe > 50) obj->spe = 50;
		    p_glow1(obj);
		}
		break;
	    case MAGIC_FLUTE:
	    case MAGIC_HARP:
	    case FROST_HORN:
	    case FIRE_HORN:
	    case DRUM_OF_EARTHQUAKE:
		if (is_cursed) {
		    stripspe(obj);
		} else if (is_blessed) {
		    obj->spe += d(2,4);
		    if (obj->spe > 20) obj->spe = 20;
		    p_glow2(obj, NH_BLUE);
		} else {
		    obj->spe += rnd(4);
		    if (obj->spe > 20) obj->spe = 20;
		    p_glow1(obj);
		}
		break;
	    default:
		goto not_chargable;
		/*NOTREACHED*/
		break;
	    } /* switch */

	} else {
 not_chargable:
	    You("have a feeling of loss.");
	}
}


/* Forget known information about this object class. */
static void
forget_single_object(obj_id)
	int obj_id;
{
	objects[obj_id].oc_name_known = 0;
	objects[obj_id].oc_pre_discovered = 0;	/* a discovery when relearned */
	if (objects[obj_id].oc_uname) {
	    free((genericptr_t)objects[obj_id].oc_uname);
	    objects[obj_id].oc_uname = 0;
	}
	undiscover_object(obj_id);	/* after clearing oc_name_known */

	/* clear & free object names from matching inventory items too? */
}


#if 0	/* here if anyone wants it.... */
/* Forget everything known about a particular object class. */
static void
forget_objclass(oclass)
	int oclass;
{
	int i;

	for (i=bases[oclass];
		i < NUM_OBJECTS && objects[i].oc_class==oclass; i++)
	    forget_single_object(i);
}
#endif


/* randomize the given list of numbers  0 <= i < count */
static void
randomize(indices, count)
	int *indices;
	int count;
{
	int i, iswap, temp;

	for (i = count - 1; i > 0; i--) {
	    if ((iswap = rn2(i + 1)) == i) continue;
	    temp = indices[i];
	    indices[i] = indices[iswap];
	    indices[iswap] = temp;
	}
}


/* Forget % of known objects. */
void
forget_objects(percent)
	int percent;
{
	int i, count;
	int indices[NUM_OBJECTS];

	if (percent == 0) return;
	if (percent <= 0 || percent > 100) {
	    impossible("forget_objects: bad percent %d", percent);
	    return;
	}

	for (count = 0, i = 1; i < NUM_OBJECTS; i++)
	    if (OBJ_DESCR(objects[i]) &&
		    (objects[i].oc_name_known || objects[i].oc_uname))
		indices[count++] = i;

	randomize(indices, count);

	/* forget first % of randomized indices */
	count = ((count * percent) + 50) / 100;
	for (i = 0; i < count; i++)
	    forget_single_object(indices[i]);
}


/* Forget some or all of map (depends on parameters). */
void
forget_map(howmuch)
	int howmuch;
{
	register int zx, zy;

	if (In_sokoban(&u.uz))
	    return;

	known = TRUE;
	for(zx = 0; zx < COLNO; zx++) for(zy = 0; zy < ROWNO; zy++)
	    if (howmuch & ALL_MAP || rn2(7)) {
		/* Zonk all memory of this location. */
		levl[zx][zy].seenv = 0;
		levl[zx][zy].waslit = 0;
		levl[zx][zy].glyph = cmap_to_glyph(S_stone);
		levl[zx][zy].styp = STONE;
	    }
}

/* Forget all traps on the level. */
void
forget_traps()
{
	register struct trap *trap;

	/* forget all traps (except the one the hero is in :-) */
	for (trap = ftrap; trap; trap = trap->ntrap)
	    if ((trap->tx != u.ux || trap->ty != u.uy) && (trap->ttyp != HOLE))
		trap->tseen = 0;
}

/*
 * Forget given % of all levels that the hero has visited and not forgotten,
 * except this one.
 */
void
forget_levels(percent)
	int percent;
{
	int i, count;
	xchar  maxl, this_lev;
	int indices[MAXLINFO];

	if (percent == 0) return;

	if (percent <= 0 || percent > 100) {
	    impossible("forget_levels: bad percent %d", percent);
	    return;
	}

	this_lev = ledger_no(&u.uz);
	maxl = maxledgerno();

	/* count & save indices of non-forgotten visited levels */
	/* Sokoban levels are pre-mapped for the player, and should stay
	 * so, or they become nearly impossible to solve.  But try to
	 * shift the forgetting elsewhere by fiddling with percent
	 * instead of forgetting fewer levels.
	 */
	for (count = 0, i = 0; i <= maxl; i++)
	    if ((level_info[i].flags & VISITED) &&
			!(level_info[i].flags & FORGOTTEN) && i != this_lev) {
		if (ledger_to_dnum(i) == sokoban_dnum)
		    percent += 2;
		else
		    indices[count++] = i;
	    }
	
	if (percent > 100) percent = 100;

	randomize(indices, count);

	/* forget first % of randomized indices */
	count = ((count * percent) + 50) / 100;
	for (i = 0; i < count; i++) {
	    level_info[indices[i]].flags |= FORGOTTEN;
	    forget_mapseen(indices[i]);
	}
}

/*
 * Forget some things (e.g. after reading a scroll of amnesia).  Since
 * NetHack 5.0 that is skill training and spells; the map, the traps and
 * what you have learned about objects are kept.  When called, the following
 * are always forgotten:
 *
 *	- felt ball & chain
 *	- a quarter of the progress made toward the next skill advance
 *
 * Other things are subject to flags:
 *
 *	howmuch & ALL_MAP	= forget half of it instead of a quarter
 *	howmuch & ALL_SPELLS	= forget some spells (losespells())
 */
static void
forget(howmuch)
int howmuch;
{

	if (Punished) u.bc_felt = 0;	/* forget felt ball&chain */

	/*
	 * NetHack 5.0: amnesia takes your training and your spells, not the
	 * map and what you know about objects.  ALL_MAP now means the heavier
	 * dose of lost training (half of it instead of a quarter).
	 */
	forget_skill_training((howmuch & ALL_MAP) ? 2 : 4);

	if (howmuch & ALL_SPELLS) losespells();
}

/* monster is hit by scroll of taming's effect */
static void
maybe_tame(mtmp, sobj)
struct monst *mtmp;
struct obj *sobj;
{
	if (sobj->cursed) {
	    setmangry(mtmp);
	} else if (sobj->otyp == SPE_CHARM_MONSTER && !mtmp->isshk) {
	    /* the spell is a gentler thing than the scroll: it never makes a
	       pet of an enemy, it only calms it (and how well depends on the
	       monster's resistance); a monster that is already at peace can be
	       befriended, depending on how you stack up against it, and a
	       clumsy attempt may offend one that can understand */
	    if (!mtmp->mpeaceful) {
		if (!resist(mtmp, sobj->oclass, 0, NOTELL)) {
		    mtmp->mpeaceful = 1;
		    mtmp->mstrategy &= ~STRAT_WAITMASK;
		    if (canseemon(mtmp))
			pline("%s calms down.", Monnam(mtmp));
		} else if (canseemon(mtmp))
		    pline("%s is unmoved.", Monnam(mtmp));
	    } else if (mtmp->mtame) {
		/* already yours */
	    } else if (rnd(u.ulevel + 10) > mtmp->m_lev + rn2(4)) {
		(void) tamedog(mtmp, (struct obj *) 0);
	    } else if (!mindless(mtmp->data) &&
		       mtmp->data->msound != MS_SILENT) {
		if (canseemon(mtmp))
		    pline("%s takes offense at your attempt!", Monnam(mtmp));
		setmangry(mtmp);
	    } else if (canseemon(mtmp))
		pline("%s ignores you.", Monnam(mtmp));
	} else {
	    if (mtmp->isshk)
		make_happy_shk(mtmp, FALSE);
	    else if (!resist(mtmp, sobj->oclass, 0, NOTELL))
		(void) tamedog(mtmp, (struct obj *) 0);
	}
}

/* scroll of flood: argument block for flood_square() */
struct floodarg {
	boolean drain;		/* confused: remove water instead of making it */
	int bc;			/* bcsign of the scroll */
	int count;		/* squares changed */
	boolean herepool;	/* the hero's own square was flooded */
};

/* do_clear_area() callback for the scroll of flood */
STATIC_PTR void
flood_square(x, y, arg)
int x, y;
genericptr_t arg;
{
	struct floodarg *fa = (struct floodarg *)arg;
	int dist = distmin(u.ux, u.uy, x, y);
	boolean here = (x == u.ux && y == u.uy);
	struct monst *mtmp;
	struct trap *ttmp;

	if (fa->drain) {
	    /* confused: the pools in a circle around you dry up */
	    int r = 3 + fa->bc * 2;		/* 1 (cursed), 3 or 5 */
	    if (r < 1) r = 1;
	    if (distu(x, y) > r * r + 1 || levl[x][y].typ != POOL) return;
	    levl[x][y].typ = ROOM;
	    levl[x][y].icedpool = 0;
	    fa->count++;
	    if (here) u.uinwater = 0;
	    if ((mtmp = m_at(x, y)) != 0) mtmp->mundetected = 0;
	    newsym(x, y);
	    return;
	}

	if (here) {
	    /* only an uncursed scroll may flood your own square, and only
	       sometimes; a cursed one floods nothing else, a blessed one
	       never floods yours */
	    if (fa->bc > 0) return;
	    if (fa->bc == 0 && rn2(4)) return;
	    if (levl[x][y].typ != ROOM && levl[x][y].typ != CORR) return;
	} else {
	    if (fa->bc < 0) return;
	    if (rn2(1 + dist / 2)) return;
	    if (levl[x][y].typ != ROOM || sobj_at(BOULDER, x, y) ||
		nexttodoor(x, y))
		return;
	}
	if (dist > 4) return;

	if ((ttmp = t_at(x, y)) != 0 && !delfloortrap(ttmp))
	    return;

	levl[x][y].typ = POOL;
	levl[x][y].looted = 0;
	del_engr_at(x, y);
	water_damage(level.objects[x][y], FALSE, TRUE);
	fa->count++;
	if (here) fa->herepool = TRUE;

	if ((mtmp = m_at(x, y)) != 0)
	    (void) minliquid(mtmp);
	else
	    newsym(x, y);
}

/* Store more hits of shocking grasp (or its confused cold/fire versions).
 * Used by the scroll and the spell; at most 40 hits can be stored, and a
 * different kind of charge replaces whatever was stored before. */
void
charge_hands(hits, newtype)
int hits;
unsigned newtype;
{
	const char *hands = makeplural(body_part(HAND));
	boolean more = (u.ushock && u.ushtype == newtype);

	if (u.ushock && !more) u.ushock = 0;
	if (newtype == 1) {
	    if (Blind)
		Your("%s feel cold%s.", hands, more ? " as ice" : "");
	    else
		Your("%s are sheathed with rime%s.", hands,
		     more ? " even more thickly" : "");
	} else if (newtype == 2) {
	    if (Blind)
		Your("%s feel hot%s.", hands, more ? " even more" : "");
	    else
		Your("%s are wreathed in flame%s.", hands,
		     more ? " even more brightly" : "");
	} else {
	    if (Blind)
		Your("%s tingle%s.", hands, more ? " even more" : "");
	    else
		pline("Lightning crackles around your %s%s.", hands,
		      more ? " even more" : "");
	}
	u.ushtype = newtype;
	u.ushock += hits;
	if (u.ushock > 40) u.ushock = 40;
}

/* an eroded (rusty, burnt, corroded, rotted or melted) weapon, armor or
   weapon-tool that a scroll of repair can mend */
STATIC_OVL boolean
repairable(obj)
struct obj *obj;
{
	return (boolean)((obj->oclass == WEAPON_CLASS ||
			  obj->oclass == ARMOR_CLASS || is_weptool(obj)) &&
			 obj->otyp != CRYSKNIFE &&
			 (obj->oeroded || obj->oeroded2 || obj->ocracked));
}

/* worn armor an enchant armor scroll may be used on (the kidney belt is the
   only belt that takes an enchantment) */
static boolean
enchantable_worn(obj)
struct obj *obj;
{
	return (boolean) (obj && obj->oclass == ARMOR_CLASS &&
			  (obj->owornmask & W_ARMOR) &&
			  (obj != uarmb || obj->otyp == KIDNEY_BELT));
}

/* let the hero choose which worn piece a blessed scroll of enchant armor goes
   to; returns null (so one is picked at random) if there is no choice to make
   or the prompt is given up */
static struct obj *
pick_worn_armor()
{
	static const char armor_only[] = { ARMOR_CLASS, 0 };
	struct obj *otmp;
	int n = 0, tries;

	for (otmp = invent; otmp; otmp = otmp->nobj)
	    if (enchantable_worn(otmp)) n++;
	if (n <= 1) return (struct obj *) 0;
	for (tries = 0; tries < 3; tries++) {
	    otmp = getobj(armor_only, "enchant");
	    if (!otmp) return (struct obj *) 0;
	    if (enchantable_worn(otmp)) return otmp;
	    You("are not wearing %s that can be enchanted.", something);
	}
	return (struct obj *) 0;
}

int
seffects(sobj)
register struct obj	*sobj;
{
	register int cval;
	register boolean confused = (Confusion != 0);
	register struct obj *otmp;

	if (objects[sobj->otyp].oc_magic)
		exercise(A_WIS, TRUE);		/* just for trying */
	switch(sobj->otyp) {
#ifdef MAIL
	case SCR_MAIL:
		known = TRUE;
		if (sobj->spe)
		    pline("This seems to be junk mail addressed to the finder of the Eye of Larn.");
		/* note to the puzzled: the game Larn actually sends you junk
		 * mail if you win!
		 */
		else readmail(sobj);
		break;
#endif
	case SCR_ENCHANT_ARMOR:
	    {
		register schar s;
		boolean special_armor;
		boolean same_color;

		otmp = (struct obj *) 0;
		if (!sobj->cursed && !confused) {
		    /* a blessed or uncursed scroll says what it is, and lets
		       you choose which of the pieces you wear to enchant; a
		       cursed one picks a random piece to harm */
		    pline("This is an enchant armor scroll.");
		    known = TRUE;
		    otmp = pick_worn_armor();
		}
		if (!otmp) otmp = some_armor(&youmonst);
		if(!otmp) {
			strange_feeling(sobj,
					!Blind ? "Your skin glows then fades." :
					"Your skin feels warm for a moment.");
			exercise(A_CON, !sobj->cursed);
			exercise(A_STR, !sobj->cursed);
			return(1);
		}
		if(confused) {
			otmp->oerodeproof = !(sobj->cursed);
			if(Blind) {
			    otmp->rknown = FALSE;
			    Your("%s %s warm for a moment.",
				xname(otmp), otense(otmp, "feel"));
			} else {
			    otmp->rknown = TRUE;
			    Your("%s %s covered by a %s %s %s!",
				xname(otmp), otense(otmp, "are"),
				sobj->cursed ? "mottled" : "shimmering",
				 hcolor(sobj->cursed ? NH_BLACK : NH_GOLDEN),
				sobj->cursed ? "glow" :
				  (is_shield(otmp) ? "layer" : "shield"));
			}
			if (otmp->oerodeproof &&
			    (otmp->oeroded || otmp->oeroded2)) {
			    otmp->oeroded = otmp->oeroded2 = 0;
			    Your("%s %s as good as new!",
				 xname(otmp),
				 otense(otmp, Blind ? "feel" : "look"));
			}
			break;
		}
		/* elven armor vibrates warningly when enchanted beyond a limit */
		special_armor = is_elven_armor(otmp) ||
			(Role_if(PM_WIZARD) && otmp->otyp == CORNUTHAUM);
		if (sobj->cursed)
		    same_color =
			(otmp->otyp == BLACK_DRAGON_SCALE_MAIL ||
			 otmp->otyp == BLACK_DRAGON_SCALES);
		else
		    same_color =
			(otmp->otyp == SILVER_DRAGON_SCALE_MAIL ||
			 otmp->otyp == SILVER_DRAGON_SCALES ||
			 otmp->otyp == SHIELD_OF_REFLECTION);
		if (Blind) same_color = FALSE;

		/* KMH -- catch underflow */
		s = sobj->cursed ? -otmp->spe : otmp->spe;
		if (s > (otmp->otyp == DWARVISH_BRACERS ? 7 :
			 special_armor ? 5 : 3) && rn2(s)) {
		if (otmp->oartifact && obj_resists(otmp, 0, 25)) {
		    /* it holds together, and gets nothing for the trouble */
		    Your("%s violently %s for a while, but holds together.",
			 xname(otmp), otense(otmp, Blind ? "vibrate" : "glow"));
		    break;
		}
		exercise(A_WIS, FALSE);	/* destroying good gear is foolish */
		Your("%s violently %s%s%s for a while, then %s.",
		     xname(otmp),
		     otense(otmp, Blind ? "vibrate" : "glow"),
		     (!Blind && !same_color) ? " " : nul,
		     (Blind || same_color) ? nul :
			hcolor(sobj->cursed ? NH_BLACK : NH_SILVER),
		     otense(otmp, "evaporate"));
			if(is_cloak(otmp)) (void) Cloak_off();
			if(is_boots(otmp)) (void) Boots_off();
			if(is_helmet(otmp)) (void) Helmet_off();
			if(is_gloves(otmp)) (void) Gloves_off();
			if(is_shield(otmp)) (void) Shield_off();
			if(otmp == uarm) (void) Armor_gone();
			useup(otmp);
			break;
		}
		s = sobj->cursed ? -1 :
		    otmp->spe >= 9 ? (rn2(otmp->spe) == 0) :
		    sobj->blessed ? rnd(3-otmp->spe/3) : 1;
		if (s >= 0 && otmp->otyp >= GRAY_DRAGON_SCALES &&
					otmp->otyp <= AMETHYST_DRAGON_SCALES) {
			/* dragon scales get turned into dragon scale mail */
			Your("%s merges and hardens!", xname(otmp));
			setworn((struct obj *)0, W_ARM);
			/* assumes same order */
			otmp->otyp = GRAY_DRAGON_SCALE_MAIL +
						otmp->otyp - GRAY_DRAGON_SCALES;
			otmp->cursed = 0;
			if (sobj->blessed) {
				otmp->spe++;
				otmp->blessed = 1;
			}
			otmp->known = 1;
			setworn(otmp, W_ARM);
			break;
		}
		Your("%s %s%s%s%s for a %s.",
			xname(otmp),
		        s == 0 ? "violently " : nul,
			otense(otmp, Blind ? "vibrate" : "glow"),
			(!Blind && !same_color) ? " " : nul,
			(Blind || same_color) ? nul : hcolor(sobj->cursed ? NH_BLACK : NH_SILVER),
			  (s*s>1) ? "while" : "moment");
		otmp->cursed = sobj->cursed;
		if (!otmp->blessed || sobj->cursed)
			otmp->blessed = sobj->blessed;
		if (s) {
			otmp->spe += s;
			adj_abon(otmp, s);
			known = otmp->known;
		}

		if ((otmp->spe > (special_armor ? 5 : 3)) &&
		    (special_armor || !rn2(7)))
			Your("%s suddenly %s %s.",
				xname(otmp), otense(otmp, "vibrate"),
				Blind ? "again" : "unexpectedly");
		break;
	    }
	case SCR_DESTROY_ARMOR:
	    {
		/* as in NetHack 5.0: uncursed it only wears two to four of your
		   worn pieces down (and finishes off one that is already
		   ruined), blessed lets you pick the piece to destroy, and
		   cursed destroys a random one */
		struct obj *worn[8];
		int nworn = 0, i, hits;

		if (uarmc) worn[nworn++] = uarmc;
		if (uarm) worn[nworn++] = uarm;
#ifdef TOURIST
		if (uarmu) worn[nworn++] = uarmu;
#endif
		if (uarmh) worn[nworn++] = uarmh;
		if (uarmg) worn[nworn++] = uarmg;
		if (uarmf) worn[nworn++] = uarmf;
		if (uarms) worn[nworn++] = uarms;
		if (uarmb) worn[nworn++] = uarmb;
		otmp = nworn ? worn[rn2(nworn)] : (struct obj *)0;

		if(confused) {
			if(!otmp) {
				strange_feeling(sobj,"Your bones itch.");
				exercise(A_STR, FALSE);
				exercise(A_CON, FALSE);
				return(1);
			}
			otmp->oerodeproof = sobj->cursed;
			p_glow2(otmp, NH_PURPLE);
			break;
		}
		if (!otmp) {
		    strange_feeling(sobj,"Your skin itches.");
		    exercise(A_STR, FALSE);
		    exercise(A_CON, FALSE);
		    return(1);
		}
		if (sobj->blessed && nworn > 1) {
		    /* choose which piece goes */
		    winid win = create_nhwindow(NHW_MENU);
		    menu_item *sel = (menu_item *)0;
		    anything any;
		    int n;

		    known = TRUE;
		    any.a_void = 0;
		    start_menu(win);
		    for (i = 0; i < nworn; i++) {
			any.a_obj = worn[i];
			add_menu(win, NO_GLYPH, &any, worn[i]->invlet, 0,
				 ATR_NONE, doname(worn[i]), MENU_UNSELECTED);
		    }
		    end_menu(win, "Destroy which piece of armor?");
		    n = select_menu(win, PICK_ONE, &sel);
		    destroy_nhwindow(win);
		    if (n > 0) {
			otmp = sel[0].item.a_obj;
			free((genericptr_t)sel);
		    }
		    /* (nothing chosen: the random piece above) */
		    if (arcanos_buzz(otmp)) {
			/* nothing else happens */
		    } else if (!destroy_arm(otmp))
			pline("%s is untouched.", Yname2(otmp));
		} else if (sobj->cursed) {
		    if (arcanos_buzz(otmp)) {
			/* nothing else happens */
		    } else if (otmp->cursed) {	/* armor and scroll both cursed */
			Your("%s %s.", xname(otmp), otense(otmp, "vibrate"));
			if (otmp->spe >= -6) {
			    otmp->spe--;
			    adj_abon(otmp, -1);
			}
			make_stunned(HStun + rn1(10, 10), TRUE);
		    } else if (destroy_arm(otmp)) {
			known = TRUE;
		    } else {
			pline("%s is untouched.", Yname2(otmp));
		    }
		} else {
		    /* two to four random pieces worn down by a level each; one
		       that is already as ruined as it gets is destroyed, and
		       that ends it */
		    for (hits = rn1(3, 2); hits > 0; hits--) {
			otmp = worn[rn2(nworn)];
			if (arcanos_buzz(otmp)) continue;
			if (otmp->oerodeproof) {
			    pline("%s is not affected.", Yname2(otmp));
			    continue;
			}
			if (greatest_erosion(otmp) >= MAX_ERODE) {
			    if (destroy_arm(otmp)) {
				known = TRUE;
				break;
			    }
			} else {
			    (void) _erode_obj(otmp, AD_MAGM);
			    known = TRUE;
			}
		    }
		}
	    }
	    break;
	case SCR_CONFUSE_MONSTER:
	case SPE_CONFUSE_MONSTER:
		if(youmonst.data->mlet != S_HUMAN || sobj->cursed) {
			if(!HConfusion) You_feel("confused.");
			make_confused(HConfusion + rnd(100),FALSE);
		} else  if(confused) {
		    if(!sobj->blessed) {
			Your("%s begin to %s%s.",
			    makeplural(body_part(HAND)),
			    Blind ? "tingle" : "glow ",
			    Blind ? nul : hcolor(NH_PURPLE));
			make_confused(HConfusion + rnd(100),FALSE);
		    } else {
			pline("A %s%s surrounds your %s.",
			    Blind ? nul : hcolor(NH_RED),
			    Blind ? "faint buzz" : " glow",
			    body_part(HEAD));
			make_confused(0L,TRUE);
		    }
		} else {
		    if (!sobj->blessed) {
			Your("%s%s %s%s.",
			makeplural(body_part(HAND)),
			Blind ? "" : " begin to glow",
			Blind ? (const char *)"tingle" : hcolor(NH_RED),
			u.umconf ? " even more" : "");
			u.umconf++;
		    } else {
			if (Blind)
			    Your("%s tingle %s sharply.",
				makeplural(body_part(HAND)),
				u.umconf ? "even more" : "very");
			else
			    Your("%s glow a%s brilliant %s.",
				makeplural(body_part(HAND)),
				u.umconf ? "n even more" : "",
				hcolor(NH_RED));
			/* after a while, repeated uses become less effective */
			if (u.umconf >= 40)
			    u.umconf++;
			else
			    u.umconf += rn1(8, 2);
		    }
		}
		break;
	case SCR_SHOCKING_GRASP:
		/* like confuse monster, it does not identify itself */
		if (sobj->cursed) {
		    pline_The("lightning arcs back at you!");
		    if (Shock_resistance) {
			shieldeff(u.ux, u.uy);
			You("seem unhurt.");
			ugolemeffects(AD_ELEC, d(1,10));
		    } else {
			losehp(d(1,10), "scroll of shocking grasp",
			       KILLED_BY_AN);
		    }
		} else {
		    /* confused: rime or flame instead of lightning */
		    unsigned newtype = confused ? (rn2(2) ? 1 : 2) : 0;

		    /* an uncursed scroll adds one hit, a blessed one d8+1 */
		    charge_hands(sobj->blessed ? rnd(8) + 1 : 1, newtype);
		}
		break;
	case SCR_SCARE_MONSTER:
	case SPE_CAUSE_FEAR:
	    {	register int ct = 0;
		register struct monst *mtmp;

		for(mtmp = fmon; mtmp; mtmp = mtmp->nmon) {
		    if (DEADMONSTER(mtmp)) continue;
		    if(cansee(mtmp->mx,mtmp->my)) {
			if(confused || sobj->cursed) {
			    mtmp->mflee = mtmp->mfrozen = mtmp->msleeping = 0;
			    mtmp->mcanmove = 1;
			} else
			    if (! resist(mtmp, sobj->oclass, 0, NOTELL))
				monflee(mtmp, 0, FALSE, FALSE);
			if(!mtmp->mtame) ct++;	/* pets don't laugh at you */
		    }
		}
		if(!ct)
		      You_hear("%s in the distance.",
			       (confused || sobj->cursed) ? "sad wailing" :
							"maniacal laughter");
		else if(sobj->otyp == SCR_SCARE_MONSTER)
			You_hear("%s close by.",
				  (confused || sobj->cursed) ? "sad wailing" :
						 "maniacal laughter");
		break;
	    }
	case SCR_BLANK_PAPER:
	    if (Blind)
		You("don't remember there being any magic words on this scroll.");
	    else
		pline("This scroll seems to be blank.");
	    known = TRUE;
	    break;
	case SCR_REMOVE_CURSE:
	case SPE_REMOVE_CURSE:
	    {	register struct obj *obj;
		if(confused)
		    if (Hallucination)
			You_feel("the power of the Force against you!");
		    else
			You_feel("like you need some help.");
		else
		    if (Hallucination)
			You_feel("in touch with the Universal Oneness.");
		    else
			You_feel("like someone is helping you.");

		if (sobj->cursed) {
		    pline_The("scroll disintegrates.");
		    /* but not before it does a little good: it frees one
		       cursed item, picked at random */
		    if (sobj->otyp == SCR_REMOVE_CURSE) {
			struct obj *cand = (struct obj *)0;
			int ncand = 0;

			for (obj = invent; obj; obj = obj->nobj)
			    if (obj->cursed && obj->oclass != COIN_CLASS &&
				    obj != sobj && !rn2(++ncand))
				cand = obj;
			if (cand) {
			    uncurse(cand);
			    if (!Blind)
				Your("%s softly glows %s.", xname(cand),
				     hcolor("amber"));
			}
		    }
		} else {
		    for (obj = invent; obj; obj = obj->nobj) {
			long wornmask;
#ifdef GOLDOBJ
			/* gold isn't subject to cursing and blessing */
			if (obj->oclass == COIN_CLASS) continue;
#endif
			wornmask = (obj->owornmask & ~(W_BALL|W_ART|W_ARTI));
			if (wornmask && !sobj->blessed) {
			    /* handle a couple of special cases; we don't
			       allow auxiliary weapon slots to be used to
			       artificially increase number of worn items */
			    if (obj == uswapwep) {
				if (!u.twoweap) wornmask = 0L;
			    } else if (obj == uquiver) {
				if (obj->oclass == WEAPON_CLASS) {
				    /* mergeable weapon test covers ammo,
				       missiles, spears, daggers & knives */
				    if (!objects[obj->otyp].oc_merge) 
					wornmask = 0L;
				} else if (obj->oclass == GEM_CLASS) {
				    /* possibly ought to check whether
				       alternate weapon is a sling... */
				    if (!uslinging()) wornmask = 0L;
				} else {
				    /* weptools don't merge and aren't
				       reasonable quivered weapons */
				    wornmask = 0L;
				}
			    }
			}
			if (sobj->blessed || wornmask ||
			     obj->otyp == LOADSTONE ||
			     (obj->otyp == LEASH && obj->leashmon)) {
			    if(confused) blessorcurse(obj, 2);
			    else uncurse(obj);
			}
		    }
		}
		if(Punished && !confused) unpunish();
		update_inventory();
		break;
	    }
	case SCR_CREATE_MONSTER:
	case SPE_CREATE_MONSTER:
	    if (sobj->oclass == SCROLL_CLASS && confused && Hallucination) {
		/* confused and hallucinating: BEES */
		int bx, by;
		struct monst *bee;

		pline("BEEEEEEEEEEEEEEEEES!");
		for (bx = u.ux - 1; bx <= u.ux + 1; bx++)
		    for (by = u.uy - 1; by <= u.uy + 1; by++) {
			if ((bx == u.ux && by == u.uy) || !isok(bx, by))
			    continue;
			bee = makemon(mkclass(S_ANT, 0), bx, by, NO_MM_FLAGS);
			if (!bee) continue;
			bee->mpeaceful = rn2(2) ? TRUE : FALSE;
			set_malign(bee);
		    }
		known = TRUE;
		break;
	    }
	    if (create_critters(1 + ((confused || sobj->cursed) ? 12 : 0) +
				((sobj->blessed || rn2(73)) ? 0 : rnd(4)),
			confused ? &mons[PM_ACID_BLOB] : (struct permonst *)0))
		known = TRUE;
	    /* no need to flush monsters; we ask for identification only if the
	     * monsters are not visible
	     */
	    break;
	case SCR_ENCHANT_WEAPON:
		if(uwep && (uwep->oclass == WEAPON_CLASS || is_weptool(uwep))
			&& confused) {
		/* oclass check added 10/25/86 GAN */
			uwep->oerodeproof = !(sobj->cursed);
			if (Blind) {
			    uwep->rknown = FALSE;
			    Your("weapon feels warm for a moment.");
			} else {
			    uwep->rknown = TRUE;
			    Your("%s covered by a %s %s %s!",
				aobjnam(uwep, "are"),
				sobj->cursed ? "mottled" : "shimmering",
				hcolor(sobj->cursed ? NH_PURPLE : NH_GOLDEN),
				sobj->cursed ? "glow" : "shield");
			}
			if (uwep->oerodeproof && (uwep->oeroded || uwep->oeroded2 || uwep->ocracked)) {
			    uwep->oeroded = uwep->oeroded2 = uwep->ocracked = 0;
			    Your("%s as good as new!",
				 aobjnam(uwep, Blind ? "feel" : "look"));
			}
		} else return !chwepon(sobj,
				       sobj->cursed ? -1 :
				       !uwep ? 1 :
				       uwep->spe >= 9 ? (rn2(uwep->spe) == 0) :
				       sobj->blessed ? rnd(3-uwep->spe/3) : 1);
		break;
	case SCR_TAMING:
	case SPE_CHARM_MONSTER:
		if (u.uswallow) {
		    maybe_tame(u.ustuck, sobj);
		} else {
		    int i, j, bd = confused ? 5 : 1;
		    struct monst *mtmp;

		    for (i = -bd; i <= bd; i++) for(j = -bd; j <= bd; j++) {
			if (!isok(u.ux + i, u.uy + j)) continue;
			if ((mtmp = m_at(u.ux + i, u.uy + j)) != 0)
			    maybe_tame(mtmp, sobj);
		    }
		}
		break;
	case SCR_GENOCIDE:
		You("have found a scroll of genocide!");
		known = TRUE;
		if (Confusion && !sobj->cursed) {
		    /* no more monsters will be born on this level, and no
		       risk to yourself */
		    level.flags.nospawn = 1;
		    pline("A hush falls over the area.");
		    break;
		}
		if (sobj->blessed) do_class_genocide();
		else do_genocide(!sobj->cursed | (2 * !!Confusion));
		break;
	case SCR_LIGHT:
		if(!Blind) known = TRUE;
		litroom(!confused && !sobj->cursed, sobj);
		break;
	case SCR_TELEPORTATION:
		if(confused || sobj->cursed) level_tele();
		else {
			if (sobj->blessed && !Teleport_control) {
				known = TRUE;
				if (yn("Do you wish to teleport?")=='n')
					break;
				/* a blessed scroll grants one-shot teleport
				   control (NetHack 5.0) */
				{
				    long savetc = HTeleport_control;

				    HTeleport_control |= I_SPECIAL;
				    tele();
				    HTeleport_control = savetc;
				}
			} else
			tele();
			if(Teleport_control || !couldsee(u.ux0, u.uy0) ||
			   (distu(u.ux0, u.uy0) >= 16))
				known = TRUE;
		}
		break;
	case SCR_GOLD_DETECTION:
		if (confused || sobj->cursed) return(trap_detect(sobj));
		else return(gold_detect(sobj));
	case SPE_OBTAIN_FOOD:
		/* even basic skill creates food as well as detect it */
		if (!sobj->cursed) {
			pline("A food ration appears at your feet!");
			mksobj_at(FOOD_RATION,u.ux,u.uy,TRUE,FALSE);
		}
	case SPE_IDENTIFY:
		/* how much the spell identifies depends on skill (spell.c) */
		cval = spell_idcount;
		goto id;
	case SCR_IDENTIFY:
		/* known = TRUE; */
		if(confused)
			You("identify this as an identify scroll.");
		else
			pline("This is an identify scroll.");
		if (sobj->blessed) {
			/* everything, or else three to six things */
			cval = rn2(5);
			if (cval != 0) cval = rnd(4) + 2;
		} else if (!sobj->cursed && !rn2(5)) {
			cval = rn2(5);
			/* Note: if rn2(5)==0, identify all items */
		} else	cval = 1;
		if(!objects[sobj->otyp].oc_name_known) more_experienced(0,10);
		useup(sobj);
		makeknown(SCR_IDENTIFY);
		if (confused) {
		    /* you identify yourself */
		    You_feel("self-aware.");
		    enlightenment(0);
		    return(1);
		}
	id:
		if(invent && !confused) {
		    identify_pack(cval);
		}
		return(1);
	case SCR_CHARGING:
		if (confused) {
		    You_feel("charged up!");
		    if (u.uen < u.uenmax)
			u.uen = u.uenmax;
		    else
			u.uen = (u.uenmax += d(5,4));
		    flags.botl = 1;
		    break;
		}
		known = TRUE;
		pline("This is a charging scroll.");
		otmp = getobj(all_count, "charge");
		if (!otmp) break;
		recharge(otmp, sobj->cursed ? -1 : (sobj->blessed ? 1 : 0));
		break;
	case SCR_MAGIC_MAPPING:
		if (level.flags.nommap) {
		    Your("mind is filled with crazy lines!");
		    if (Hallucination)
			pline("Wow!  Modern art.");
		    else
			Your("%s spins in bewilderment.", body_part(HEAD));
		    make_confused(HConfusion + rnd(30), FALSE);
		    break;
		}
		if (sobj->blessed) {
		    register int x, y;

		    for (x = 1; x < COLNO; x++)
		    	for (y = 0; y < ROWNO; y++)
		    	    if (levl[x][y].typ == SDOOR)
		    	    	cvt_sdoor_to_door(&levl[x][y]);
		    /* do_mapping() already reveals secret passages */
		}
		known = TRUE;
	case SPE_MAGIC_MAPPING:
		if (level.flags.nommap) {
		    Your("%s spins as %s blocks the spell!", body_part(HEAD), something);
		    make_confused(HConfusion + rnd(30), FALSE);
		    break;
		}
		pline("A map coalesces in your mind!");
		cval = (sobj->cursed && !confused);
		if(cval) HConfusion = 1;	/* to screw up map */
		do_mapping();
		if(cval) {
		    HConfusion = 0;		/* restore */
		    pline("Unfortunately, you can't grasp the details.");
		}
		break;
	case SCR_AMNESIA:
		known = TRUE;
		forget(	(!sobj->blessed ? ALL_SPELLS : 0) |
			(!confused || sobj->cursed ? ALL_MAP : 0) );
		if (Hallucination) /* Ommmmmm! */
			Your("mind releases itself from mundane concerns.");
		else if (!strncmpi(plname, "Maud", 4))
			pline("As your mind turns inward on itself, you forget everything else.");
		else if (rn2(2))
			pline("Who was that Maud person anyway?");
		else
			pline("Thinking of Maud you forget everything else.");
		exercise(A_WIS, FALSE);
		break;
	case SCR_FIRE:
		/*
		 * Note: Modifications have been made as of 3.0 to allow for
		 * some damage under all potential cases.
		 */
		cval = bcsign(sobj);
		if(!objects[sobj->otyp].oc_name_known) more_experienced(0,10);
		useup(sobj);
		makeknown(SCR_FIRE);
		if(confused) {
		    if(how_resistant(FIRE_RES) == 100) {
				shieldeff(u.ux, u.uy);
				monstseesu(M_SEEN_FIRE);
				if(!Blind)
					pline("Oh, look, what a pretty fire in your %s.",
					makeplural(body_part(HAND)));
				else You_feel("a pleasant warmth in your %s.",
					makeplural(body_part(HAND)));
		    } else {
				pline_The("scroll catches fire and you burn your %s.",makeplural(body_part(HAND)));
				losehp(1, "scroll of fire", KILLED_BY_AN);
		    }
		    return(1);
		}
		if (Underwater) {
			pline_The("water around you vaporizes violently!");
			explode(u.ux, u.uy, 11, d(3 + 2 * cval, 6),
							SCROLL_CLASS, EXPL_FIERY);
			return(1);
		}
		{
		    /* like the scroll of ice, the blast is aimed */
		    coord cc;

		    You("have found a scroll of fire!");
		    pline("Where do you want to center the blast?");
		    cc.x = u.ux;
		    cc.y = u.uy;
		    if (getpos(&cc, TRUE, "the desired position") < 0) {
			pline("%s", Never_mind);
			return(1);
		    }
		    if (!cansee(cc.x, cc.y) || distu(cc.x, cc.y) >= 32) {
			You_feel("a sudden warmth.");
			return(1);
		    }
		    if (cc.x == u.ux && cc.y == u.uy) {
			pline_The("scroll erupts in a tower of flame!");
			burn_away_slime();
		    }
		    explode(cc.x, cc.y, 11, d(3 + 2 * cval, 6),
							SCROLL_CLASS, EXPL_FIERY);
		}
		return(1);
	case SCR_EARTH:
	    /* TODO: handle steeds */
	    if (
#ifdef REINCARNATION
		!Is_rogue_level(&u.uz) && 
#endif
	    	 (!In_endgame(&u.uz) || Is_earthlevel(&u.uz))) {
	    	register int x, y;

	    	/* Identify the scroll */
	    	pline_The("%s rumbles %s you!", ceiling(u.ux,u.uy),
	    			sobj->blessed ? "around" : "above");
	    	known = 1;
	    	if (In_sokoban(&u.uz))
	    	    sokoban_guilt();	/* Sokoban guilt */

	    	/* Loop through the surrounding squares */
	    	if (!sobj->cursed) for (x = u.ux-1; x <= u.ux+1; x++) {
	    	    for (y = u.uy-1; y <= u.uy+1; y++) {

	    	    	/* Is this a suitable spot? */
	    	    	if (isok(x, y) && !closed_door(x, y) &&
	    	    			!IS_ROCK(levl[x][y].typ) &&
	    	    			!IS_AIR(levl[x][y].typ) &&
					(x != u.ux || y != u.uy)) {
			    register struct obj *otmp2;
			    register struct monst *mtmp;

	    	    	    /* Make the object(s) */
	    	    	    otmp2 = mksobj(confused ? ROCK : BOULDER,
	    	    	    		FALSE, FALSE);
	    	    	    if (!otmp2) continue;  /* Shouldn't happen */
	    	    	    otmp2->quan = confused ? rn1(5,2) : 1;
	    	    	    otmp2->owt = weight(otmp2);

	    	    	    /* Find the monster here (won't be player) */
	    	    	    mtmp = m_at(x, y);
	    	    	    if (mtmp && !amorphous(mtmp->data) &&
	    	    	    		!passes_walls(mtmp->data) &&
	    	    	    		!noncorporeal(mtmp->data) &&
	    	    	    		!unsolid(mtmp->data)) {
				struct obj *helmet = which_armor(mtmp, W_ARMH);
				int mdmg;

				if (cansee(mtmp->mx, mtmp->my)) {
				    pline("%s is hit by %s!", Monnam(mtmp),
	    	    	    			doname(otmp2));
				    if (mtmp->minvis && !canspotmon(mtmp))
					map_invisible(mtmp->mx, mtmp->my);
				}
	    	    	    	mdmg = dmgval(otmp2, mtmp) * otmp2->quan;
				if (helmet) {
				    if(is_hard_helmet(helmet)) {
					if (canspotmon(mtmp))
					    pline("Fortunately, %s is wearing a hard helmet.", mon_nam(mtmp));
					else if (flags.soundok)
					    You_hear("a clanging sound.");
					if (mdmg > 2) mdmg = 2;
				    } else {
					if (canspotmon(mtmp))
					    pline("%s's %s does not protect %s.",
						Monnam(mtmp), xname(helmet),
						mhim(mtmp));
				    }
				}
							damage_mon(mtmp,mdmg,AD_PHYS);
	    	    	    	if (mtmp->mhp <= 0)
	    	    	    	    xkilled(mtmp, 1);
	    	    	    	else
	    	    	    	    wakeup(mtmp);	/* hit monsters get angry (3.6.1 fix) */
	    	    	    }
	    	    	    /* Drop the rock/boulder to the floor */
	    	    	    if (!flooreffects(otmp2, x, y, "fall")) {
	    	    	    	place_object(otmp2, x, y);
	    	    	    	stackobj(otmp2);
	    	    	    	newsym(x, y);  /* map the rock */
	    	    	    }
	    	    	}
		    }
		}
		/* Attack the player */
		if (!sobj->blessed) {
		    int dmg;
		    struct obj *otmp2;

		    /* Okay, _you_ write this without repeating the code */
		    otmp2 = mksobj(confused ? ROCK : BOULDER,
				FALSE, FALSE);
		    if (!otmp2) break;
		    otmp2->quan = confused ? rn1(5,2) : 1;
		    otmp2->owt = weight(otmp2);
		    if (!amorphous(youmonst.data) &&
				!Passes_walls &&
				!noncorporeal(youmonst.data) &&
				!unsolid(youmonst.data)) {
			You("are hit by %s!", doname(otmp2));
			dmg = dmgval(otmp2, &youmonst) * otmp2->quan;
			if (uarmh && !sobj->cursed) {
			    if(is_hard_helmet(uarmh)) {
				pline("Fortunately, you are wearing a hard helmet.");
				if (dmg > 2) dmg = 2;
			    } else if (flags.verbose) {
				Your("%s does not protect you.",
						xname(uarmh));
			    }
			}
		    } else
			dmg = 0;
		    /* Must be before the losehp(), for bones files */
		    if (!flooreffects(otmp2, u.ux, u.uy, "fall")) {
			place_object(otmp2, u.ux, u.uy);
			stackobj(otmp2);
			newsym(u.ux, u.uy);
		    }
		    if (dmg) losehp(dmg, "scroll of earth", KILLED_BY_AN);
		}
	    }
	    break;
	case SCR_PUNISHMENT:
		known = TRUE;
		if(confused || sobj->blessed) {
			You_feel("guilty.");
			if (confused && sobj->cursed && u.ugangr) {
			    u.ugangr--;
			    You_feel("a little forgiven.");
			}
			break;
		}
		punish(sobj);
		break;
	case SCR_REPAIR:
	    {
		int nfix = 0, want, n;
		struct obj *cand;

		if (confused) {
		    /* the scroll mends the reader instead */
		    You_feel("repaired!");
		    healup(sobj->cursed ? d(4,4) : sobj->blessed ? d(4,8) : d(4,6),
			   0, FALSE, FALSE);
		    break;
		}
		/* blessed: 1d6 items, otherwise one; cursed: none at all */
		want = sobj->cursed ? 0 : sobj->blessed ? rnd(6) : 1;
		while (nfix < want) {
		    cand = (struct obj *)0;
		    n = 0;
		    for (otmp = invent; otmp; otmp = otmp->nobj)
			if (repairable(otmp) && !rn2(++n)) cand = otmp;
		    if (!cand) break;
		    cand->oeroded = cand->oeroded2 = cand->ocracked = 0;
		    if (cand->owornmask) {
			find_ac();
			flags.botl = 1;
		    }
		    pline("%s %s as good as new!", Yname2(cand),
			  otense(cand, "look"));
		    nfix++;
		}
		if (nfix) known = TRUE;
		else if (sobj->cursed) Your("skin burns!");
		else Your("skin burns for a moment.");	/* nothing to mend */
		break;
	    }
	case SCR_TEMPEST:
		known = TRUE;
		pline("Violent winds swirl around you!");
		tempest(u.ux, u.uy, 1, 50);
		break;
	case SCR_ICE: {
		coord cc;
		int dam, x, y;

		known = TRUE;
		if (confused) {
		    /* only the floor around you freezes; nothing is hurt */
		    cc.x = u.ux; cc.y = u.uy;
		    pline_The("air around you turns bitterly cold.");
		    dam = 0;
		} else {
		    You("have found a scroll of ice!");
		    pline("Where do you want to center the blast?");
		    cc.x = u.ux;
		    cc.y = u.uy;
		    if (getpos(&cc, TRUE, "the desired position") < 0) {
			pline("%s", Never_mind);
			return 0;
		    }
		    if (!cansee(cc.x, cc.y) || distu(cc.x, cc.y) >= 32) {
			You_feel("a sudden chill.");
			return 0;
		    }
		    /* damage by beatitude: blessed 6d6, uncursed 4d6, cursed 2d6 */
		    dam = d(4 + 2 * bcsign(sobj), 6);
		    explode(cc.x, cc.y, 12, dam, SCROLL_CLASS, EXPL_FROSTY);
		}
		/* leave ice on the floor in the blast area */
		for (x = cc.x - 1; x <= cc.x + 1; x++)
		    for (y = cc.y - 1; y <= cc.y + 1; y++) {
			if (!isok(x, y)) continue;
			if (Is_waterlevel(&u.uz)) continue;
			if (is_lava(x, y)) {
			    levl[x][y].typ = ROOM;	/* lava cools to rock */
			    newsym(x, y);
			} else if (is_pool(x, y)) {
			    levl[x][y].icedpool =
				(levl[x][y].typ == POOL ? ICED_POOL : ICED_MOAT);
			    levl[x][y].typ = ICE;
			    bury_objs(x, y);
			    newsym(x, y);
			} else if (levl[x][y].typ == FOUNTAIN ||
				   levl[x][y].typ == SINK) {
			    /* fountains and sinks freeze solid and are destroyed */
			    if (cansee(x, y))
				pline_The("%s freezes solid!",
					  levl[x][y].typ == FOUNTAIN ?
					  "fountain" : "sink");
			    if (levl[x][y].typ == FOUNTAIN) {
				if (level.flags.nfountains > 0)
				    level.flags.nfountains--;
				levl[x][y].looted = 0;
			    } else if (level.flags.nsinks > 0) {
				level.flags.nsinks--;
			    }
			    levl[x][y].typ = ICE;
			    levl[x][y].icedpool = 0;
			    newsym(x, y);
			} else if (levl[x][y].typ == ROOM ||
				   levl[x][y].typ == CORR) {
			    levl[x][y].typ = ICE;
			    levl[x][y].icedpool = 0;
			    del_engr_at(x, y);
			    newsym(x, y);
			}
		    }
		break;
	}
	case SCR_ANTIMAGIC:
		if (confused) {
		    if (sobj->cursed) {
			/* confused and cursed: a surge of magical energy */
			if (u.uen < u.uenmax) {
			    known = TRUE;
			    You_feel("full of magical energy!");
			    u.uen += 400;
			    if (u.uen > u.uenmax) u.uen = u.uenmax;
			    flags.botl = 1;
			} else
			    You_feel("a brief surge of magic.");
		    } else if ((HAntimagic & TIMEOUT) || u.uspellblock > 0) {
			/* confused: any antimagic field you have goes away */
			known = TRUE;
			HAntimagic &= ~TIMEOUT;
			u.uspellblock = 0;
			Your("antimagic field dissipates.");
		    } else
			You_feel("a faint tingle.");
		} else if (sobj->cursed) {
		    if (u.uen > 0) {
			known = TRUE;
			You_feel("drained of magical energy!");
			u.uen -= 400;
			if (u.uen < 0) u.uen = 0;
			flags.botl = 1;
		    } else
			You_feel("a faint tingle.");
		} else {
		    /* 400 turns of magic resistance, and no spellcasting */
		    known = TRUE;
		    pline("An antimagic field surrounds you!");
		    incr_itimeout(&HAntimagic, 400);
		    u.uspellblock += 400;
		    if (spellid(0) != NO_SPELL)
			You("will not be able to cast spells while it lasts.");
		}
		break;
	case SCR_FLOOD: {
		struct floodarg fa;

		fa.drain = confused;
		fa.bc = bcsign(sobj);
		fa.count = 0;
		fa.herepool = FALSE;
		if (Is_waterlevel(&u.uz) || Is_airlevel(&u.uz) ||
		    In_sokoban(&u.uz)) {
		    pline("A little water drips from the scroll.");
		    break;
		}
		do_clear_area(u.ux, u.uy, confused ? 6 : 4, flood_square,
			      (genericptr_t)&fa);
		if (confused) {
		    if (fa.count) {
			known = TRUE;
			pline("The water around you drains away!");
		    } else
			You_hear("a faint gurgling.");
		} else if (fa.count) {
		    known = TRUE;
		    if (sobj->cursed)
			pline("Water wells up from the floor beneath you!");
		    else
			pline("Water gushes forth around you!");
		    if (fa.herepool) {
			/* the floor under you is now water */
			vision_full_recalc = 1;
			spoteffects(TRUE);
		    }
		} else
		    pline("A little water drips from the scroll.");
		break;
	}
	case SCR_STINKING_CLOUD: {
	        coord cc;

		You("have found a scroll of stinking cloud!");
		known = TRUE;
		pline("Where do you want to center the cloud?");
		cc.x = u.ux;
		cc.y = u.uy;
		if (getpos(&cc, TRUE, "the desired position") < 0) {
		    pline("%s", Never_mind);
		    return 0;
		}
		if (!cansee(cc.x, cc.y) || distu(cc.x, cc.y) >= 32) {
		    You("smell rotten eggs.");
		    return 0;
		}
		(void) create_gas_cloud(cc.x, cc.y, 3+bcsign(sobj),
						8+4*bcsign(sobj));
		break;
	}
	default:
		impossible("What weird effect is this? (%u)", sobj->otyp);
	}
	return(0);
}

static void
wand_explode(obj)
register struct obj *obj;
{
    obj->in_use = TRUE;	/* in case losehp() is fatal */
    Your("%s vibrates violently, and explodes!",xname(obj));
    nhbell();
    losehp(rnd(2*(u.uhpmax+1)/3), "exploding wand", KILLED_BY_AN);
    useup(obj);
    exercise(A_STR, FALSE);
}

/*
 * Low-level lit-field update routine.
 */
STATIC_PTR void
set_lit(x,y,val)
int x, y;
genericptr_t val;
{
	if (val)
	    levl[x][y].lit = 1;
	else {
	    levl[x][y].lit = 0;
	    snuff_light_source(x, y);
	}
}

void
litroom(on,obj)
register boolean on;
struct obj *obj;
{
	char is_lit;	/* value is irrelevant; we use its address
			   as a `not null' flag for set_lit() */

	/* first produce the text (provided you're not blind) */
	if(!on) {
		register struct obj *otmp;

		if (!Blind) {
		    if(u.uswallow) {
			pline("It seems even darker in here than before.");
			return;
		    }
		    if (uwep && artifact_light(uwep) && uwep->lamplit)
			pline("Suddenly, the only light left comes from %s!",
				the(xname(uwep)));
		    else
			You("are surrounded by darkness!");
		}

		/* the magic douses lamps, et al, too */
		for(otmp = invent; otmp; otmp = otmp->nobj)
		    if (otmp->lamplit)
			(void) snuff_lit(otmp);
		if (Blind) goto do_it;
	} else {
		if (Blind) goto do_it;
		if(u.uswallow){
			if (is_animal(u.ustuck->data))
				pline("%s %s is lit.",
				        s_suffix(Monnam(u.ustuck)),
					mbodypart(u.ustuck, STOMACH));
			else
				if (is_whirly(u.ustuck->data))
					pline("%s shines briefly.",
					      Monnam(u.ustuck));
				else
					pline("%s glistens.", Monnam(u.ustuck));
			return;
		}
		pline("A lit field surrounds you!");
	}

do_it:
	/* No-op in water - can only see the adjacent squares and that's it! */
	if (Underwater || Is_waterlevel(&u.uz)) return;
	/*
	 *  If we are darkening the room and the hero is punished but not
	 *  blind, then we have to pick up and replace the ball and chain so
	 *  that we don't remember them if they are out of sight.
	 */
	if (Punished && !on && !Blind)
	    move_bc(1, 0, uball->ox, uball->oy, uchain->ox, uchain->oy);

#ifdef REINCARNATION
	if (Is_rogue_level(&u.uz)) {
	    /* Can't use do_clear_area because MAX_RADIUS is too small */
	    /* rogue lighting must light the entire room */
	    int rnum = levl[u.ux][u.uy].roomno - ROOMOFFSET;
	    int rx, ry;
	    if(rnum >= 0) {
		for(rx = rooms[rnum].lx-1; rx <= rooms[rnum].hx+1; rx++)
		    for(ry = rooms[rnum].ly-1; ry <= rooms[rnum].hy+1; ry++)
			set_lit(rx, ry,
				(genericptr_t)(on ? &is_lit : (char *)0));
		rooms[rnum].rlit = on;
	    }
	    /* hallways remain dark on the rogue level */
	} else
#endif
	    do_clear_area(u.ux,u.uy,
		(obj && obj->oclass==SCROLL_CLASS && obj->blessed) ? 9 : 5,
		set_lit, (genericptr_t)(on ? &is_lit : (char *)0));

	/*
	 *  If we are not blind, then force a redraw on all positions in sight
	 *  by temporarily blinding the hero.  The vision recalculation will
	 *  correctly update all previously seen positions *and* correctly
	 *  set the waslit bit [could be messed up from above].
	 */
	if (on) blindingflash();

	if (!Blind) {
	    vision_recalc(2);

	    /* replace ball&chain */
	    if (Punished && !on)
		move_bc(0, 0, uball->ox, uball->oy, uchain->ox, uchain->oy);
	}

	vision_full_recalc = 1;	/* delayed vision recalculation */
}

/* 1/9/08 DSR: Experimental change; what if blessed geno wiped out
 * two species, but selected those species at random (with preference
 * to the weaker stuff first)?
 */
static void
do_class_genocide()
{
	int i, j, immunecnt, gonecnt, goodcnt, class, feel_dead = 0;
	int killed, candidates;
	char buf[BUFSZ] = "";
	boolean gameover = FALSE;	/* true iff killed self */

	for(j=0; ; j++) {
		if (j >= 5) {
			pline("%s", thats_enough_tries);
			return;
		}
		do {
		    if (buf[0]=='\033') buf[0] = 0;
		    getlin("What class of monsters do you wish to genocide?",
			buf);
		    (void)mungspaces(buf);
		    /* '?' shows what has been genocided already, then
		       asks again without costing a try (NetHack 5.0) */
		    if (buf[0] == '?' && !buf[1]) {
			show_genocided();
			buf[0] = 0;
		    }
		} while (buf[0]=='\033' || !buf[0]);
		/* choosing "none" preserves genocideless conduct */
		if (!strcmpi(buf, "none") ||
		    !strcmpi(buf, "nothing")) return;

		if (strlen(buf) == 1) {
		    if (buf[0] == ILLOBJ_SYM)
			buf[0] = def_monsyms[S_MIMIC];
		    class = def_char_to_monclass(buf[0]);
		} else {
		    char buf2[BUFSZ];

		    class = 0;
		    Strcpy(buf2, makesingular(buf));
		    Strcpy(buf, buf2);
		}
		immunecnt = gonecnt = goodcnt = 0;
		for (i = LOW_PM; i < NUMMONS; i++) {
		    if (class == 0 && strstri(monexplain[(int)mons[i].mlet], buf) != 0)
				class = mons[i].mlet;
		    if (mons[i].mlet == class) {
				if (!(mons[i].geno & G_GENO)) immunecnt++;
				else if(mvitals[i].mvflags & G_GENOD) gonecnt++;
				else goodcnt++;
		    }
		}
		/*
		 * TODO[?]: If user's input doesn't match any class
		 *	    description, check individual species names.
		 */
		if (!goodcnt && class != mons[urole.malenum].mlet &&
				class != mons[urace.malenum].mlet) {
			if (gonecnt)
				pline("All such monsters are already nonexistent.");
			else if (immunecnt || (buf[0] == DEF_INVISIBLE && buf[1] == '\0'))
				You("aren't permitted to genocide such monsters.");
			else
#ifdef WIZARD	/* to aid in topology testing; remove pesky monsters */
			if (wizard && buf[0] == '*') {
			    register struct monst *mtmp, *mtmp2;

			    gonecnt = 0;
			    for (mtmp = fmon; mtmp; mtmp = mtmp2) {
				mtmp2 = mtmp->nmon;
			    	if (DEADMONSTER(mtmp)) continue;
				mongone(mtmp);
				gonecnt++;
			    }
				pline("Eliminated %d monster%s.", gonecnt, plur(gonecnt));
			    return;
			} else
#endif
	pline("That symbol does not represent any monster.");
			continue;
		}

		killed = candidates = 0;
		for (i = LOW_PM; i < NUMMONS; i++) {
		    if(mons[i].mlet == class) {
			char nam[BUFSZ];

			Strcpy(nam, makeplural(mons[i].mname));
			/* Although "genus" is Latin for race, the hero benefits
			 * from both race and role; thus genocide affects either.
			 */
			candidates++;
			if (Your_Own_Role(i) || Your_Own_Race(i) ||
				((mons[i].geno & G_GENO) && !(mvitals[i].mvflags & G_GENOD))) {
			/* This check must be first since player monsters might
			 * have G_GENOD or !G_GENO.  We also have to keep track of
			 * whether there are only two or fewer critters left available for us
			 * to geno in the first place; we must get them all then.
			 * finally, we have to make sure the self-geno cases always happen.
			 */
				if ((killed < 2 && (!rn2(goodcnt) || (killed+candidates > goodcnt-2))) ||
					Your_Own_Role(i) || Your_Own_Race(i)) {
					killed++;
					mvitals[i].mvflags |= (G_GENOD|G_NOCORPSE);
					reset_rndmonst(i);
					u.uconduct.killer++;	/* wiping out a species is killing */
					kill_genocided_monsters();
					update_inventory();		/* eggs & tins */
					pline("Wiped out all %s.", nam);
					if (Upolyd && i == u.umonnum) {
						u.mh = -1;
						if (Unchanging) {
							if (!feel_dead++) You("die.");
							/* finish genociding this class of
								monsters before ultimately dying */
							gameover = TRUE;
						} else
							rehumanize();
					}
					/* Self-genocide if it matches either your race
						or role.  Assumption:  male and female forms
						share same monster class. */
					if (i == urole.malenum || i == urace.malenum) {
						u.uhp = -1;
						if (Upolyd) {
							if (!feel_dead++) You_feel("dead inside.");
						} else {
							if (!feel_dead++) You("die.");
							gameover = TRUE;
						}
					}
				} 
			} else if (mvitals[i].mvflags & G_GENOD) {
			    if (!gameover)
					pline("All %s are already nonexistent.", nam);
			} else if (!gameover) {
			  /* suppress feedback about quest beings except
			     for those applicable to our own role */
			  if ((mons[i].msound != MS_LEADER ||
			       quest_info(MS_LEADER) == i)
			   && (mons[i].msound != MS_NEMESIS ||
			       quest_info(MS_NEMESIS) == i)
			   && (mons[i].msound != MS_GUARDIAN ||
			       quest_info(MS_GUARDIAN) == i)
			/* non-leader/nemesis/guardian role-specific monster */
			   && (i != PM_NINJA ||		/* nuisance */
			       Role_if(PM_SAMURAI) || Role_if(PM_NINJA))) {
					boolean named, uniq;

					named = type_is_pname(&mons[i]) ? TRUE : FALSE;
					uniq = (mons[i].geno & G_UNIQ) ? TRUE : FALSE;
					/* one special case */
					if (i == PM_HIGH_PRIEST) uniq = FALSE;

					You("aren't permitted to genocide %s%s.",
						(uniq && !named) ? "the " : "",
						(uniq || named) ? mons[i].mname : nam);
			    }
				}
		    }
		}
		if (gameover || u.uhp == -1) {
		    killer_format = KILLED_BY_AN;
		    killer = "scroll of genocide";
		    if (gameover) done(GENOCIDED);
		}
		return;
	}
}

#define REALLY 1
#define PLAYER 2
#define ONTHRONE 4
void
do_genocide(how)
int how;
/* 0 = no genocide; create monsters (cursed scroll) */
/* 1 = normal genocide */
/* 3 = forced genocide of player */
/* 5 (4 | 1) = normal genocide from throne */
{
	char buf[BUFSZ] = "";
	register int	i, killplayer = 0;
	register int mndx;
	register struct permonst *ptr;
	const char *which;

	if (how & PLAYER) {
		mndx = u.umonster;	/* non-polymorphed mon num */
		ptr = &mons[mndx];
		Strcpy(buf, ptr->mname);
		killplayer++;
	} else {
	    for(i = 0; ; i++) {
		if(i >= 5) {
		    pline("%s", thats_enough_tries);
		    return;
		}
		getlin("What monster do you want to genocide? [type the name]",
			buf);
		(void)mungspaces(buf);
		/* '?' shows what has been genocided already (NetHack 5.0) */
		if (buf[0] == '?' && !buf[1]) {
		    show_genocided();
		    i--;	/* doesn't count as a try */
		    continue;
		}
		/* choosing "none" preserves genocideless conduct */
		if (!strcmpi(buf, "none") || !strcmpi(buf, "nothing")) {
		    /* ... but no free pass if cursed */
		    if (!(how & REALLY)) {
			ptr = rndmonst();
			if (!ptr) return; /* no message, like normal case */
			mndx = monsndx(ptr);
			break;		/* remaining checks don't apply */
		    } else return;
		}

		mndx = name_to_mon(buf);
		if (mndx == NON_PM || (mvitals[mndx].mvflags & G_GENOD)) {
			pline("Such creatures %s exist in this world.",
			      (mndx == NON_PM) ? "do not" : "no longer");
			continue;
		}
		ptr = &mons[mndx];
		/* Although "genus" is Latin for race, the hero benefits
		 * from both race and role; thus genocide affects either.
		 */
		if (Your_Own_Role(mndx) || Your_Own_Race(mndx)) {
			killplayer++;
			break;
		}

		/* you'll still be punished for some of this... */
		if ((is_human(ptr) && u.ualign.type != A_CHAOTIC) ||
				(is_demon(ptr) && u.ualign.type == A_CHAOTIC)) {
			major_sin();
		} else {
			adjalign(sgn(u.ualign.type));
		}

		if(!(ptr->geno & G_GENO)) {
			if(flags.soundok) {
			    if(flags.verbose)
			pline("A thunderous voice booms:");
			    verbalize("No, mortal!  That will not be done.");
			}
			continue;
		}
		/* KMH -- Unchanging prevents rehumanization */
		if (Unchanging && ptr == youmonst.data)
		    killplayer++;
		break;
	    }
	}

	which = "all ";
	if (Hallucination) {
	    if (Upolyd)
		Strcpy(buf,youmonst.data->mname);
	    else {
		Strcpy(buf, (flags.female && urole.name.f) ?
				urole.name.f : urole.name.m);
		buf[0] = lowc(buf[0]);
	    }
	} else {
	    Strcpy(buf, ptr->mname); /* make sure we have standard singular */
	    if ((ptr->geno & G_UNIQ) && ptr != &mons[PM_HIGH_PRIEST])
		which = !type_is_pname(ptr) ? "the " : "";
	}
	if (how & REALLY) {
	    /* setting no-corpse affects wishing and random tin generation */
	    mvitals[mndx].mvflags |= (G_GENOD | G_NOCORPSE);
	    pline("Wiped out %s%s.", which,
		  (*which != 'a') ? buf : makeplural(buf));

	    if (killplayer) {
		/* might need to wipe out dual role */
		if (urole.femalenum != NON_PM && mndx == urole.malenum)
		    mvitals[urole.femalenum].mvflags |= (G_GENOD | G_NOCORPSE);
		if (urole.femalenum != NON_PM && mndx == urole.femalenum)
		    mvitals[urole.malenum].mvflags |= (G_GENOD | G_NOCORPSE);
		if (urace.femalenum != NON_PM && mndx == urace.malenum)
		    mvitals[urace.femalenum].mvflags |= (G_GENOD | G_NOCORPSE);
		if (urace.femalenum != NON_PM && mndx == urace.femalenum)
		    mvitals[urace.malenum].mvflags |= (G_GENOD | G_NOCORPSE);

		u.uhp = -1;
		if (how & PLAYER) {
		    killer_format = KILLED_BY;
		    killer = "genocidal confusion";
		} else if (how & ONTHRONE) {
		    /* player selected while on a throne */
		    killer_format = KILLED_BY_AN;
		    killer = "imperious order";
		} else { /* selected player deliberately, not confused */
		    killer_format = KILLED_BY_AN;
		    killer = "scroll of genocide";
		}

	/* Polymorphed characters will die as soon as they're rehumanized. */
	/* KMH -- Unchanging prevents rehumanization */
		if (Upolyd && ptr != youmonst.data) {
			delayed_killer = killer;
			killer = 0;
			You_feel("dead inside.");
		} else
			done(GENOCIDED);
	    } else if (ptr == youmonst.data) {
		rehumanize();
	    }
	    reset_rndmonst(mndx);
	    u.uconduct.killer++;	/* wiping out a species is killing */
	    kill_genocided_monsters();
	    update_inventory();	/* in case identified eggs were affected */
	} else {
	    int cnt = 0, census = 0;
	    struct monst *mon;

	    for (mon = fmon; mon; mon = mon->nmon)
		if (!DEADMONSTER(mon)) ++census;
	    if (!(mons[mndx].geno & G_UNIQ) &&
		    !(mvitals[mndx].mvflags & (G_GENOD | G_EXTINCT)))
		for (i = rn1(3, 4); i > 0; i--) {
		    if (!makemon(ptr, u.ux, u.uy, NO_MINVENT))
			break;	/* couldn't make one */
		    ++cnt;
		    if (mvitals[mndx].mvflags & G_EXTINCT)
			break;	/* just made last one */
		}
	    if (cnt) {
		/* groups can make more than 'cnt'; count what actually
		   arrived (NetHack 3.6.0: feedback was plural for one) */
		int now = 0;

		for (mon = fmon; mon; mon = mon->nmon)
		    if (!DEADMONSTER(mon)) ++now;
		cnt = now - census;
		if (cnt > 1)
		    pline("Sent in some %s.", makeplural(buf));
		else
		    pline("Sent in %s.", an(buf));
	    }
	    else
		pline("%s", nothing_happens);
	}
}

void
punish(sobj)
register struct obj	*sobj;
{
	/* KMH -- Punishment is still okay when you are riding */
	You("are being punished for your misbehavior!");
	if(Punished){
		Your("iron ball gets heavier.");
		uball->owt += 160 * (1 + sobj->cursed);
		return;
	}
	if (amorphous(youmonst.data) || is_whirly(youmonst.data) || unsolid(youmonst.data)) {
		pline("A ball and chain appears, then falls away.");
		dropy(mkobj(BALL_CLASS, TRUE));
		return;
	}
	setworn(mkobj(CHAIN_CLASS, TRUE), W_CHAIN);
	setworn(mkobj(BALL_CLASS, TRUE), W_BALL);
	uball->spe = 1;		/* special ball (see save) */

	/*
	 *  Place ball & chain if not swallowed.  If swallowed, the ball &
	 *  chain variables will be set at the next call to placebc().
	 */
	if (!u.uswallow) {
	    placebc();
	    if (Blind) set_bc(1);	/* set up ball and chain variables */
	    newsym(u.ux,u.uy);		/* see ball&chain if can't see self */
	}
}

void
unpunish()
{	    /* remove the ball and chain */
	struct obj *savechain = uchain;

	obj_extract_self(uchain);
	newsym(uchain->ox,uchain->oy);
	setworn((struct obj *)0, W_CHAIN);
	dealloc_obj(savechain);
	uball->spe = 0;
	setworn((struct obj *)0, W_BALL);
}

/* some creatures have special data structures that only make sense in their
 * normal locations -- if the player tries to create one elsewhere, or to revive
 * one, the disoriented creature becomes a zombie
 */
boolean
cant_create(mtype, revival)
int *mtype;
boolean revival;
{

	/* SHOPKEEPERS can be revived now */
	if (*mtype==PM_GUARD || (*mtype==PM_SHOPKEEPER && !revival)
	     || *mtype==PM_ALIGNED_PRIEST || *mtype==PM_ANGEL) {
		*mtype = PM_HUMAN_ZOMBIE;
		return TRUE;
	} else if (*mtype==PM_LONG_WORM_TAIL) {	/* for create_particular() */
		*mtype = PM_SAND_WORM;
		return TRUE;
	}
	return FALSE;
}

#ifdef WIZARD
/*
 * Make a new monster with the type controlled by the user.
 *
 * Note:  when creating a monster by class letter, specifying the
 * "strange object" (']') symbol produces a random monster rather
 * than a mimic; this behavior quirk is useful so don't "fix" it...
 */
boolean
create_particular()
{
	char buf[BUFSZ] = "", *bufp, monclass = MAXMCLASSES;
	int which, tries, i;
	struct permonst *whichpm;
	struct monst *mtmp;
	boolean madeany = FALSE;
	boolean maketame, makepeaceful, makehostile;

	tries = 0;
	do {
	    which = urole.malenum;	/* an arbitrary index into mons[] */
	    maketame = makepeaceful = makehostile = FALSE;
	    getlin("Create what kind of monster? [type the name or symbol]",
		   buf);
	    bufp = mungspaces(buf);
	    if (*bufp == '\033') return FALSE;
	    /* allow the initial disposition to be specified */
	    if (!strncmpi(bufp, "tame ", 5)) {
		bufp += 5;
		maketame = TRUE;
	    } else if (!strncmpi(bufp, "peaceful ", 9)) {
		bufp += 9;
		makepeaceful = TRUE;
	    } else if (!strncmpi(bufp, "hostile ", 8)) {
		bufp += 8;
		makehostile = TRUE;
	    }
	    /* decide whether a valid monster was chosen */
	    if (strlen(bufp) == 1) {
		monclass = def_char_to_monclass(*bufp);
		if (monclass != MAXMCLASSES) break;	/* got one */
	    } else {
		which = name_to_mon(bufp);
		if (which >= LOW_PM) break;		/* got one */
	    }
	    /* no good; try again... */
	    pline("I've never heard of such monsters.");
	} while (++tries < 5);

	if (tries == 5) {
	    pline("%s", thats_enough_tries);
	} else {
	    (void) cant_create(&which, FALSE);
	    whichpm = &mons[which];
	    for (i = 0; i <= multi; i++) {
		if (monclass != MAXMCLASSES)
		    whichpm = mkclass(monclass, 0);
		if (maketame) {
		    mtmp = makemon(whichpm, u.ux, u.uy, MM_EDOG);
		    if (mtmp) {
			initedog(mtmp);
			set_malign(mtmp);
		    }
		} else {
		    mtmp = makemon(whichpm, u.ux, u.uy, NO_MM_FLAGS);
		    if ((makepeaceful || makehostile) && mtmp) {
			mtmp->mtame = 0;	/* sanity precaution */
			mtmp->mpeaceful = makepeaceful ? 1 : 0;
			set_malign(mtmp);
		    }
		}
		if (mtmp) madeany = TRUE;
	    }
	}
	return madeany;
}
#endif /* WIZARD */

#endif /* OVLB */

/*read.c*/
