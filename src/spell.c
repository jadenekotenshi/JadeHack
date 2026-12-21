/*	SCCS Id: @(#)spell.c	3.4	2003/01/17	*/
/*	Copyright (c) M. Stephenson 1988			  */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"

static NEARDATA schar delay;		/* moves left for this spell */
static NEARDATA struct obj *book;	/* last/current book being xscribed */

/* spellmenu arguments; 0 thru n-1 used as spl_book[] index when swapping */
#define SPELLMENU_CAST (-2)
#define SPELLMENU_VIEW (-1)

#define KEEN 20000
#define MAX_SPELL_STUDY 3
#define incrnknow(spell)        spl_book[spell].sp_know = KEEN

#define spellev(spell)		spl_book[spell].sp_lev
#define spellname(spell)	OBJ_NAME(objects[spellid(spell)])
#define spellet(spell)	\
	((char)((spell < 26) ? ('a' + spell) : ('A' + spell - 26)))

STATIC_DCL int FDECL(spell_let_to_idx, (CHAR_P));
STATIC_DCL boolean FDECL(cursed_book, (struct obj *bp));
STATIC_DCL boolean FDECL(confused_book, (struct obj *));
STATIC_DCL void FDECL(deadbook, (struct obj *));
STATIC_PTR int NDECL(learn);
STATIC_DCL boolean FDECL(getspell, (int *));
STATIC_DCL boolean FDECL(dospellmenu, (const char *,int,int *));
STATIC_DCL int FDECL(percent_success, (int));
STATIC_DCL int NDECL(throwspell);
extern boolean notonhead;	/* for long worms */
STATIC_DCL void NDECL(cast_protection);
STATIC_DCL void FDECL(spell_backfire, (int));
STATIC_DCL const char *FDECL(spelltypemnemonic, (int));
STATIC_DCL int FDECL(isqrt, (int));

/* The roles[] table lists the role-specific values for tuning
 * percent_success().
 *
 * Reasoning:
 *   spelbase, spelheal:
 *	Arc are aware of magic through historical research
 *	Bar abhor magic (Conan finds it "interferes with his animal instincts")
 *	Cav are ignorant to magic
 *	Hea are very aware of healing magic through medical research
 *	Kni are moderately aware of healing from Paladin training
 *	Mon use magic to attack and defend in lieu of weapons and armor
 *	Pri are very aware of healing magic through theological research
 *	Ran avoid magic, preferring to fight unseen and unheard
 *	Rog are moderately aware of magic through trickery
 *	Sam have limited magical awareness, prefering meditation to conjuring
 *	Tou are aware of magic from all the great films they have seen
 *	Val have limited magical awareness, prefering fighting
 *	Wiz are trained mages
 *
 *	The arms penalty is lessened for trained fighters Bar, Kni, Ran,
 *	Sam, Val -
 *	the penalty is its metal interference, not encumbrance.
 *	The `spelspec' is a single spell which is fundamentally easier
 *	 for that role to cast.
 *
 *  spelspec, spelsbon:
 *	Arc map masters (SPE_MAGIC_MAPPING)
 *	Bar to frighten enemies (SPE_CAUSE_FEAR)
 *	Cav born to dig (SPE_DIG)
 *	Hea to heal (SPE_CURE_SICKNESS)
 *	Kni to lay on hands (SPE_EXTRA_HEALING)
 *	Mon to preserve their abilities (SPE_RESTORE_ABILITY)
 *	Pri to bless (SPE_REMOVE_CURSE)
 *	Ran to hide (SPE_INVISIBILITY)
 *	Rog to find loot (SPE_DETECT_TREASURE)
 *	Sam to be At One (SPE_CLAIRVOYANCE)
 *	Tou to smile (SPE_CHARM_MONSTER)
 *	Val to maintain their armor (SPE_REPAIR_ARMOR)
 *	Wiz all really, but SPE_MAGIC_MISSILE is their party trick
 *
 *	See percent_success() below for more comments.
 *
 *  uarmbon, uarmsbon, uarmhbon, uarmgbon, uarmfbon:
 *	Fighters find body armour & shield a little less limiting.
 *	Headgear, Gauntlets and Footwear are not role-specific (but
 *	still have an effect, except helm of brilliance, which is designed
 *	to permit magic-use).
 */

#define uarmhbon 4 /* Metal helmets interfere with the mind */
#define uarmgbon 6 /* Casting channels through the hands */
#define uarmfbon 2 /* All metal interferes to some degree */

/* since the spellbook itself doesn't blow up, don't say just "explodes" */
static const char explodes[] = "radiates explosive energy";

/* convert a letter into a number in the range 0..51, or -1 if not a letter */
STATIC_OVL int
spell_let_to_idx(ilet)
char ilet;
{
    int indx;

    indx = ilet - 'a';
    if (indx >= 0 && indx < 26) return indx;
    indx = ilet - 'A';
    if (indx >= 0 && indx < 26) return indx + 26;
    return -1;
}

/* TRUE: book should be destroyed by caller */
STATIC_OVL boolean
cursed_book(bp)
	struct obj *bp;
{
	int lev = objects[bp->otyp].oc_level;
	int mishap = rn2(lev);

	/* the book of cure sickness is never contact-poisoned */
	if (mishap == 5 && bp->otyp == SPE_CURE_SICKNESS) mishap = rn2(5);
	switch(mishap) {
	case 0:
		You_feel("a wrenching sensation.");
		tele();		/* teleport him */
		break;
	case 1:
		You_feel("threatened.");
		aggravate();
		break;
	case 2:
		make_blinded(Blinded + rn1(100,250),TRUE);
		break;
	case 3:
		take_gold();
		break;
	case 4:
		pline("These runes were just too much to comprehend.");
		make_confused(HConfusion + rn1(7,16),FALSE);
		break;
	case 5:
		pline_The("book was coated with contact poison!");
		if (uarmg) {
		    if (uarmg->oerodeproof || !is_corrodeable(uarmg)) {
			Your("gloves seem unaffected.");
		    } else if (uarmg->oeroded2 < MAX_ERODE) {
			if (uarmg->greased) {
			    grease_protect(uarmg, "gloves", &youmonst);
			} else {
			    Your("gloves corrode%s!",
				 uarmg->oeroded2+1 == MAX_ERODE ?
				 " completely" : uarmg->oeroded2 ?
				 " further" : "");
			    uarmg->oeroded2++;
			}
		    } else
			Your("gloves %s completely corroded.",
			     Blind ? "feel" : "look");
		    break;
		}
		/* temp disable in_use; death should not destroy the book */
		bp->in_use = FALSE;
		losestr(resist_reduce(rn1(4,3),POISON_RES)+rn1(2,1));
		losehp(resist_reduce(rnd(6),POISON_RES)+rnd(6),"contact-poisoned spellbook", KILLED_BY_AN);
		bp->in_use = TRUE;
		break;
	case 6:
		if(Antimagic) {
		    shieldeff(u.ux, u.uy);
		    pline_The("book %s, but you are unharmed!", explodes);
		} else {
		    pline("As you read the book, it %s in your %s!",
			  explodes, body_part(FACE));
		    losehp(2*rnd(10)+5, "exploding rune", KILLED_BY_AN);
		}
		return TRUE;
	default:
		rndcurse();
		break;
	}
	return FALSE;
}

/* study while confused: returns TRUE if the book is destroyed */
STATIC_OVL boolean
confused_book(spellbook)
struct obj *spellbook;
{
	boolean gone = FALSE;

	if (!rn2(3) && spellbook->otyp != SPE_BOOK_OF_THE_DEAD) {
	    spellbook->in_use = TRUE;	/* in case called from learn */
	    pline(
	"Being confused you have difficulties in controlling your actions.");
	    display_nhwindow(WIN_MESSAGE, FALSE);
	    You("accidentally tear the spellbook to pieces.");
	    if (!objects[spellbook->otyp].oc_name_known &&
		!objects[spellbook->otyp].oc_uname)
		docall(spellbook);
	    useup(spellbook);
	    gone = TRUE;
	} else {
	    You("find yourself reading the %s line over and over again.",
		spellbook == book ? "next" : "first");
	}
	return gone;
}

/* special effects for The Book of the Dead */
STATIC_OVL void
deadbook(book2)
struct obj *book2;
{
    struct monst *mtmp, *mtmp2;
    coord mm;

    You("turn the pages of the Book of the Dead...");
    makeknown(SPE_BOOK_OF_THE_DEAD);
    /* KMH -- Need ->known to avoid "_a_ Book of the Dead" */
    book2->known = 1;
    if(invocation_pos(u.ux, u.uy) && !On_stairs(u.ux, u.uy)) {
	register struct obj *otmp;
	register boolean arti1_primed = FALSE, arti2_primed = FALSE,
			 arti_cursed = FALSE;

	if(book2->cursed) {
	    pline_The("runes appear scrambled.  You can't read them!");
	    return;
	}

	if(!u.uhave.bell || !u.uhave.menorah) {
	    pline("A chill runs down your %s.", body_part(SPINE));
	    if(!u.uhave.bell) You_hear("a faint chime...");
	    if(!u.uhave.menorah) pline("Vlad's doppelganger is amused.");
	    return;
	}

	for(otmp = invent; otmp; otmp = otmp->nobj) {
	    if(otmp->otyp == CANDELABRUM_OF_INVOCATION &&
	       otmp->spe == 7 && otmp->lamplit) {
		if(!otmp->cursed) arti1_primed = TRUE;
		else arti_cursed = TRUE;
	    }
	    if(otmp->otyp == BELL_OF_OPENING &&
	       (moves - otmp->age) < 5L) { /* you rang it recently */
		if(!otmp->cursed) arti2_primed = TRUE;
		else arti_cursed = TRUE;
	    }
	}

	if(arti_cursed) {
	    pline_The("invocation fails!");
	    pline("At least one of your artifacts is cursed...");
	} else if(arti1_primed && arti2_primed) {
	    unsigned soon = (unsigned) d(2,6);	/* time til next intervene() */

	    /* successful invocation */
	    mkinvokearea();
	    u.uevent.invoked = 1;
		 /* trigger the candles to start burning */
		 for (otmp = invent; otmp; otmp = otmp->nobj) {
			 if (otmp->otyp == CANDELABRUM_OF_INVOCATION) {
				 begin_burn(otmp,TRUE);
			 }
		 }
	    /* in case you haven't killed the Wizard yet, behave as if
	       you just did */
	    u.uevent.udemigod = 1;	/* wizdead() */
	    if (!u.udg_cnt || u.udg_cnt > soon) u.udg_cnt = soon;
	} else {	/* at least one artifact not prepared properly */
	    You("have a feeling that %s is amiss...", something);
	    goto raise_dead;
	}
	return;
    }

    /* when not an invocation situation */
    if (book2->cursed) {
raise_dead:

	You("raised the dead!");
	/* first maybe place a dangerous adversary: now and then the dead
	   answer with Koshchei himself, if he has not been seen yet */
	if (!rn2(18) &&
	    !(mvitals[PM_KOSHCHEI_THE_DEATHLESS].mvflags & (G_GENOD|G_EXTINCT)) &&
	    mvitals[PM_KOSHCHEI_THE_DEATHLESS].born == 0 &&
	    (mtmp = makemon(&mons[PM_KOSHCHEI_THE_DEATHLESS],
			    u.ux, u.uy, NO_MINVENT)) != 0) {
	    mtmp->mpeaceful = 0;
	    set_malign(mtmp);
	    pline("A deathless presence stirs in the dark.");
	} else
	if (!rn2(3) && ((mtmp = makemon(&mons[PM_MASTER_LICH],
					u.ux, u.uy, NO_MINVENT)) != 0 ||
			(mtmp = makemon(&mons[PM_NALFESHNEE],
					u.ux, u.uy, NO_MINVENT)) != 0)) {
	    mtmp->mpeaceful = 0;
	    set_malign(mtmp);
	}
	/* next handle the affect on things you're carrying */
	(void) unturn_dead(&youmonst);
	/* last place some monsters around you */
	mm.x = u.ux;
	mm.y = u.uy;
	mkundead(&mm, TRUE, NO_MINVENT);
    } else if(book2->blessed) {
	for(mtmp = fmon; mtmp; mtmp = mtmp2) {
	    mtmp2 = mtmp->nmon;		/* tamedog() changes chain */
	    if (DEADMONSTER(mtmp)) continue;

	    if (is_undead(mtmp->data) && cansee(mtmp->mx, mtmp->my)) {
		mtmp->mpeaceful = TRUE;
		if(sgn(mtmp->data->maligntyp) == sgn(u.ualign.type)
		   && distu(mtmp->mx, mtmp->my) < 4)
		    if (mtmp->mtame) {
			if (mtmp->mtame < 20)
			    mtmp->mtame++;
		    } else
			(void) tamedog(mtmp, (struct obj *)0);
		else monflee(mtmp, 0, FALSE, TRUE);
	    }
	}
    } else {
	switch(rn2(3)) {
	case 0:
	    Your("ancestors are annoyed with you!");
	    break;
	case 1:
	    pline_The("headstones in the cemetery begin to move!");
	    break;
	default:
	    pline("Oh my!  Your name appears in the book!");
	}
    }
    return;
}

STATIC_PTR int
learn()
{
	int i;
	short booktype;
	char splname[BUFSZ];
	boolean costly = TRUE;

	/* JDS: lenses give 50% faster reading; 33% smaller read time */
	if (delay && ublindf && is_lens_otyp(ublindf->otyp) && rn2(2)) delay++;
	if (Confusion) {		/* became confused while learning */
	    (void) confused_book(book);
	    book = 0;			/* no longer studying */
	    nomul(delay, "reading a book");		/* remaining delay is uninterrupted */
	    delay = 0;
	    return(0);
	}
	if (delay) {	/* not if (delay++), so at end delay == 0 */
	    delay++;
	    return(1); /* still busy */
	}
	exercise(A_WIS, TRUE);		/* you're studying. */
	booktype = book->otyp;
	if(booktype == SPE_BOOK_OF_THE_DEAD) {
	    deadbook(book);
	    return(0);
	}

	Sprintf(splname, objects[booktype].oc_name_known ?
			"\"%s\"" : "the \"%s\" spell",
		OBJ_NAME(objects[booktype]));
	for (i = 0; i < MAXSPELL; i++)  {
		if (spellid(i) == booktype)  {
			if (book->spestudied > MAX_SPELL_STUDY) {
			    pline("This spellbook is too faint to be read any more.");
			    book->otyp = booktype = SPE_BLANK_PAPER;
			} else if (spellknow(i) <= 1000) {
			    Your("knowledge of %s is keener.", splname);
			    incrnknow(i);
			    book->spestudied++;
			    exercise(A_WIS,TRUE);       /* extra study */
			} else { /* 1000 < spellknow(i) <= MAX_SPELL_STUDY */
			    You("know %s quite well already.", splname);
			    costly = FALSE;
			}
			/* make book become known even when spell is already
			   known, in case amnesia made you forget the book */
			makeknown((int)booktype);
			break;
		} else if (spellid(i) == NO_SPELL)  {
			spl_book[i].sp_id = booktype;
			spl_book[i].sp_lev = objects[booktype].oc_level;
			incrnknow(i);
			book->spestudied++;
			You(i > 0 ? "add %s to your repertoire." : "learn %s.",
			    splname);
			makeknown((int)booktype);
			break;
		}
	}
	if (i == MAXSPELL) impossible("Too many spells memorized!");

	if (book->cursed) {	/* maybe a demon cursed it */
	    if (cursed_book(book)) {
		useup(book);
		book = 0;
		return 0;
	    }
	}
	if (costly) check_unpaid(book);
	book = 0;
	return(0);
}

int
study_book(spellbook)
register struct obj *spellbook;
{
	register int	 booktype = spellbook->otyp;
	register boolean confused = (Confusion != 0);
	boolean too_hard = FALSE;

	if (delay && !confused && spellbook == book &&
		    /* handle the sequence: start reading, get interrupted,
		       have book become erased somehow, resume reading it */
		    booktype != SPE_BLANK_PAPER && booktype != SPE_MINDBURN) {
		You("continue your efforts to memorize the spell.");
	} else {
		/* KMH -- Simplified this code */
		if (booktype == SPE_BLANK_PAPER || booktype == SPE_MINDBURN) {
			/* (mindburn was removed; a copy in an old game is blank) */
			pline("This spellbook is all blank.");
			makeknown(booktype);
			return(1);
		}
		switch (objects[booktype].oc_level) {
		 case 1:
		 case 2:
			delay = -objects[booktype].oc_delay;
			break;
		 case 3:
		 case 4:
			delay = -(objects[booktype].oc_level - 1) *
				objects[booktype].oc_delay;
			break;
		 case 5:
		 case 6:
			delay = -objects[booktype].oc_level *
				objects[booktype].oc_delay;
			break;
		 case 7:
			delay = -8 * objects[booktype].oc_delay;
			break;
		 default:
			impossible("Unknown spellbook level %d, book %d;",
				objects[booktype].oc_level, booktype);
			return 0;
		}

		/* A book that is not cursed shows what spell it teaches once
		   you begin to read it (from GnollHack), and you may stop; a
		   cursed one reveals nothing.  Neither says whether it is
		   blessed or uncursed. */
		if (!spellbook->cursed && !confused &&
		    booktype != SPE_BOOK_OF_THE_DEAD &&
		    !objects[booktype].oc_name_known) {
		    char qbuf[QBUFSZ];

		    makeknown(booktype);
		    Sprintf(qbuf, "This is %s.  Continue reading?",
			    an(xname(spellbook)));
		    if (yn(qbuf) != 'y') {
			delay = 0;
			return(1);
		    }
		}

		/* Books are often wiser than their readers (Rus.) */
		spellbook->in_use = TRUE;
		if ((!spellbook->blessed || (spellbook->blessed && Role_if(PM_CAVEMAN))) &&
		    spellbook->otyp != SPE_BOOK_OF_THE_DEAD) {
		    if (spellbook->cursed) {
			too_hard = TRUE;
		    } else {
			/* uncursed - chance to fail */
			int read_ability = ACURR(A_INT) + 4 + u.ulevel/2
			    - 2*objects[booktype].oc_level
			    + ((ublindf && is_lens_otyp(ublindf->otyp)) ? 2 : 0)
			    + (ring_witchcraft() ? 4 : 0);
			/* only wizards and witches know if a spell is too
			   difficult; healers, priests and ninja know it
			   for their own schools (healing, clerical and
			   escape) */
			if ((Role_if(PM_WIZARD) || Role_if(PM_WITCH) ||
			     (Role_if(PM_HEALER) &&
			      spell_skilltype(booktype) == P_HEALING_SPELL) ||
			     (Role_if(PM_PRIEST) &&
			      spell_skilltype(booktype) == P_CLERIC_SPELL) ||
			     (Role_if(PM_NINJA) &&
			      spell_skilltype(booktype) == P_ESCAPE_SPELL)) &&
			    read_ability < 20 &&
			    !confused) {
			    char qbuf[QBUFSZ];
			    Sprintf(qbuf,
		      "This spellbook is %sdifficult to comprehend. Continue?",
				    (read_ability < 12 ? "very " : ""));
			    if (yn(qbuf) != 'y') {
				spellbook->in_use = FALSE;
				return(1);
			    }
			}

			/* Cavemen always have at least a 20% chance to fail */
			if (Role_if(PM_CAVEMAN) && read_ability > 16) {
				read_ability = 16;
			}

			/* its up to random luck now */
			if (rnd(20) > read_ability) {
			    too_hard = TRUE;
			}
		    }
		}

		if (too_hard) {
		    boolean gone = cursed_book(spellbook);
		    /* a book that has never been read never crumbles, and one
		       read n times does so n times in six when you fail; the
		       failure counts as a reading */
		    int reads = spellbook->spestudied;

		    spellbook->spestudied++;
		    nomul(delay, "reading a book");			/* study time */
		    delay = 0;
		    if(gone || rn2(6) < reads) {
			if (!gone) pline_The("spellbook crumbles to dust!");
			if (!objects[spellbook->otyp].oc_name_known &&
				!objects[spellbook->otyp].oc_uname)
			    docall(spellbook);
			useup(spellbook);
		    } else
			spellbook->in_use = FALSE;
		    return(1);
		} else if (confused) {
		    if (!confused_book(spellbook)) {
			spellbook->in_use = FALSE;
		    }
		    nomul(delay, "reading a book");
		    delay = 0;
		    return(1);
		}
		spellbook->in_use = FALSE;

		You("begin to %s the runes.",
		    spellbook->otyp == SPE_BOOK_OF_THE_DEAD ? "recite" :
		    "memorize");
	}

	book = spellbook;
	set_occupation(learn, "studying", 0);
	return(1);
}

/* a spellbook has been destroyed or the character has changed levels;
   the stored address for the current book is no longer valid */
void
book_disappears(obj)
struct obj *obj;
{
	if (obj == book) book = (struct obj *)0;
}

/* renaming an object usually results in it having a different address;
   so the sequence start reading, get interrupted, name the book, resume
   reading would read the "new" book from scratch */
void
book_substitution(old_obj, new_obj)
struct obj *old_obj, *new_obj;
{
	if (old_obj == book) book = new_obj;
}

/* called from moveloop() */
void
age_spells()
{
	int i;
	/*
	 * The time relative to the hero (a pass through move
	 * loop) causes all spell knowledge to be decremented.
	 * The hero's speed, rest status, conscious status etc.
	 * does not alter the loss of memory.
	 */
	for (i = 0; i < MAXSPELL && spellid(i) != NO_SPELL; i++)
	    if (spellknow(i))
		decrnknow(i);
	return;
}

/*
 * Return TRUE if a spell was picked, with the spell index in the return
 * parameter.  Otherwise return FALSE.
 */
STATIC_OVL boolean
getspell(spell_no)
	int *spell_no;
{
	int nspells, idx;
	char ilet, lets[BUFSZ], qbuf[QBUFSZ];

	if (spellid(0) == NO_SPELL)  {
	    You("don't know any spells right now.");
	    return FALSE;
	}
	if (flags.menu_style == MENU_TRADITIONAL) {
	    /* we know there is at least 1 known spell */
	    for (nspells = 1; nspells < MAXSPELL
			    && spellid(nspells) != NO_SPELL; nspells++)
		continue;

	    if (nspells == 1)  Strcpy(lets, "a");
	    else if (nspells < 27)  Sprintf(lets, "a-%c", 'a' + nspells - 1);
	    else if (nspells == 27)  Sprintf(lets, "a-zA");
	    else Sprintf(lets, "a-zA-%c", 'A' + nspells - 27);

	    for(;;)  {
		Sprintf(qbuf, "Cast which spell? [%s ?]", lets);
		if ((ilet = yn_function(qbuf, (char *)0, '\0')) == '?')
		    break;

		if (index(quitchars, ilet))
		    return FALSE;

		idx = spell_let_to_idx(ilet);
		if (idx >= 0 && idx < nspells) {
		    *spell_no = idx;
		    return TRUE;
		} else
		    You("don't know that spell.");
	    }
	}
	return dospellmenu("Choose which spell to cast",
			   SPELLMENU_CAST, spell_no);
}

/* the 'Z' command -- cast a spell */
int
docast()
{
	int spell_no;

	/* NetHack 3.6.0: a stunned hero can't cast */
	if (Stunned) {
	    You("are too impaired to cast a spell.");
	    return 0;
	}
	if (u.uspellblock > 0) {
	    pline_The("antimagic field around you stops you casting spells.");
	    return 0;
	}
	if (getspell(&spell_no))
	    return spelleffects(spell_no, FALSE);
	return 0;
}

/* Narya's flame, Nenya's ice strike and Vilya's healing spells can
   always be cast by the wearer, whatever else hampers spellcasting except
   lack of energy, stun, hands that are not free, and hunger so bad that
   you are about to faint (those are checked as usual) */
boolean
ring_spell_free(otyp)
int otyp;
{
	int art;

	if (otyp == SPE_FLAME) art = ART_NARYA;
	else if (otyp == SPE_ICE_STRIKE) art = ART_NENYA;
	else if (otyp == SPE_HEALING || otyp == SPE_EXTRA_HEALING ||
		 otyp == SPE_SUPERIOR_HEALING) art = ART_VILYA;
	else return FALSE;
	return (boolean)((uleft && uleft->oartifact == art) ||
			 (uright && uright->oartifact == art));
}

/* which spell a ring teaches (0 if none) and its bit in u.uringspells */
STATIC_OVL int
ring_taught_spell(obj, bit)
struct obj *obj;
int *bit;
{
	if (!obj || obj->oclass != RING_CLASS) return 0;
	if (obj->oartifact == ART_NARYA) { *bit = 1; return SPE_FLAME; }
	if (obj->oartifact == ART_NENYA) { *bit = 2; return SPE_ICE_STRIKE; }
	if (obj->oartifact == ART_VILYA) { *bit = 4; return SPE_HEALING; }
	return 0;
}

/* wearing Narya or Nenya teaches its spell if it is not already known */
void
lotr_ring_on(obj)
struct obj *obj;
{
	int i, otyp, bit;

	otyp = ring_taught_spell(obj, &bit);
	if (!otyp) return;
	if (spell_known_p(otyp)) return;
	for (i = 0; i < MAXSPELL; i++)
	    if (spellid(i) == NO_SPELL) {
		spl_book[i].sp_id = otyp;
		spl_book[i].sp_lev = objects[otyp].oc_level;
		spl_book[i].sp_know = 0;
		incrnknow(i);
		u.uringspells |= bit;
		You("know the %s spell.", OBJ_NAME(objects[otyp]));
		return;
	    }
}

/* ...and the spell is forgotten again when the ring comes off */
void
lotr_ring_off(obj)
struct obj *obj;
{
	int i, otyp, bit;

	otyp = ring_taught_spell(obj, &bit);
	if (!otyp) return;
	if (!(u.uringspells & bit)) return;
	u.uringspells &= ~bit;
	for (i = 0; i < MAXSPELL; i++)
	    if (spellid(i) == otyp) {
		for (; i < MAXSPELL - 1; i++)
		    spl_book[i] = spl_book[i + 1];
		spl_book[MAXSPELL - 1].sp_id = NO_SPELL;
		spl_book[MAXSPELL - 1].sp_lev = 0;
		spl_book[MAXSPELL - 1].sp_know = 0;
		break;
	    }
}

STATIC_OVL const char *
spelltypemnemonic(skill)
int skill;
{
	switch (skill) {
	    case P_ATTACK_SPELL:
		return "attack";
	    case P_HEALING_SPELL:
		return "healing";
	    case P_DIVINATION_SPELL:
		return "divination";
	    case P_ENCHANTMENT_SPELL:
		return "enchantment";
	    case P_CLERIC_SPELL:
		return "clerical";
	    case P_ESCAPE_SPELL:
		return "escape";
	    case P_MATTER_SPELL:
		return "matter";
	    case P_BARDIC_LORE:
		return "lore";
	    default:
		impossible("Unknown spell skill, %d;", skill);
		return "";
	}
}

int
spell_skilltype(booktype)
int booktype;
{
	return (objects[booktype].oc_skill);
}

/* Wizards, and to a lesser degree Bards and Witches, learn what spellbooks
   look like as they gain skill in a spell school (NetHack 5.0): a book is
   identified once the hero's skill in its school covers its level.
   Wizards:        unskilled up to level 1, basic 3, skilled 5, expert 7;
   Bards, Witches: unskilled none, basic 1, skilled 3, expert 5. */
void
skill_based_spellbook_id()
{
	int booktype, skill, known_up_to;
	boolean is_wiz = Role_if(PM_WIZARD);

	if (!is_wiz && !Role_if(PM_BARD) && !Role_if(PM_WITCH)) return;

	for (booktype = bases[SPBOOK_CLASS]; booktype < bases[SPBOOK_CLASS + 1];
	     booktype++) {
	    if (objects[booktype].oc_class != SPBOOK_CLASS) continue;
	    skill = spell_skilltype(booktype);
	    if (skill == P_NONE || P_RESTRICTED(skill)) continue;

	    switch (P_SKILL(skill)) {
	    case P_UNSKILLED:	known_up_to = is_wiz ? 1 : 0; break;
	    case P_BASIC:	known_up_to = is_wiz ? 3 : 1; break;
	    case P_SKILLED:	known_up_to = is_wiz ? 5 : 3; break;
	    case P_EXPERT:
	    case P_MASTER:
	    case P_GRAND_MASTER: known_up_to = is_wiz ? 7 : 5; break;
	    default:		known_up_to = 0; break;
	    }
	    if (objects[booktype].oc_level <= known_up_to &&
		!objects[booktype].oc_name_known)
		makeknown(booktype);
	}
}

STATIC_OVL void
cast_protection()
{
	int loglev = 0;
	int l = u.ulevel;
	int natac = u.uac - u.uspellprot;
	int gain;

	/* loglev=log2(u.ulevel)+1 (1..5) */
	while (l) {
	    loglev++;
	    l /= 2;
	}

	/* The more u.uspellprot you already have, the less you get,
	 * and the better your natural ac, the less you get.
	 *
	 *	LEVEL AC    SPELLPROT from sucessive SPE_PROTECTION casts
	 *      1     10    0,  1,  2,  3,  4
	 *      1      0    0,  1,  2,  3
	 *      1    -10    0,  1,  2
	 *      2-3   10    0,  2,  4,  5,  6,  7,  8
	 *      2-3    0    0,  2,  4,  5,  6
	 *      2-3  -10    0,  2,  3,  4
	 *      4-7   10    0,  3,  6,  8,  9, 10, 11, 12
	 *      4-7    0    0,  3,  5,  7,  8,  9
	 *      4-7  -10    0,  3,  5,  6
	 *      7-15 -10    0,  3,  5,  6
	 *      8-15  10    0,  4,  7, 10, 12, 13, 14, 15, 16
	 *      8-15   0    0,  4,  7,  9, 10, 11, 12
	 *      8-15 -10    0,  4,  6,  7,  8
	 *     16-30  10    0,  5,  9, 12, 14, 16, 17, 18, 19, 20
	 *     16-30   0    0,  5,  9, 11, 13, 14, 15
	 *     16-30 -10    0,  5,  8,  9, 10
	 */
	gain = loglev - (int)u.uspellprot / (4 - min(3,(10 - natac)/10));

	if (gain > 0) {
	    if (!Blind) {
		const char *hgolden = hcolor(NH_GOLDEN);

		if (u.uspellprot)
		    pline_The("%s haze around you becomes more dense.",
			      hgolden);
		else
		    pline_The("%s around you begins to shimmer with %s haze.",
			/*[ what about being inside solid rock while polyd? ]*/
			(Underwater || Is_waterlevel(&u.uz)) ? "water" : "air",
			      an(hgolden));
	    }
	    u.uspellprot += gain;
	    u.uspmtime =
		P_SKILL(spell_skilltype(SPE_PROTECTION)) == P_EXPERT ? 20 : 10;
	    if (!u.usptime)
		u.usptime = u.uspmtime;
	    find_ac();
	} else {
	    Your("skin feels warm for a moment.");
	}
}

/* attempting to cast a forgotten spell will cause disorientation */
STATIC_OVL void
spell_backfire(spell)
int spell;
{
    long duration = (long)((spellev(spell) + 1) * 3);	 /* 6..24 */

    /* prior to 3.4.1, the only effect was confusion; it still predominates */
    switch (rn2(10)) {
    case 0:
    case 1:
    case 2:
    case 3: make_confused(duration, FALSE);			/* 40% */
	    break;
    case 4:
    case 5:
    case 6: make_confused(2L * duration / 3L, FALSE);		/* 30% */
	    make_stunned(duration / 3L, FALSE);
	    break;
    case 7:
    case 8: make_stunned(2L * duration / 3L, FALSE);		/* 20% */
	    make_confused(duration / 3L, FALSE);
	    break;
    case 9: make_stunned(duration, FALSE);			/* 10% */
	    break;
    }
    return;
}

/* is the spell with this object type currently known to the hero? */
boolean
spell_known_p(otyp)
int otyp;
{
	int i;

	for (i = 0; i < MAXSPELL && spellid(i) != NO_SPELL; i++)
	    if (spellid(i) == otyp && spellknow(i) > 0) return TRUE;
	return FALSE;
}

/* the shields that do not count as heavy for casting (they still add the
   role's shield penalty): the small shield and the magic shields of free
   action (mobility), venom, ice, fire (flame), shock (lightning) and
   drain resistance */
STATIC_OVL boolean
light_casting_shield(obj)
struct obj *obj;
{
	switch (obj->otyp) {
	    case SMALL_SHIELD:
	    case SHIELD_OF_MOBILITY:
	    case VENOM_SHIELD:
	    case ICE_SHIELD:
	    case FLAME_SHIELD:
	    case LIGHTNING_SHIELD:
	    case SHIELD_OF_DRAIN_RESISTANCE:
	    case SHIELD_OF_ACID_RESISTANCE:
		return TRUE;
	}
	return FALSE;
}

/* an athame, a quarterstaff, the wizard staff or a school staff is a
   caster's tool: even welded to your hands it still lets you cast */
STATIC_OVL boolean
casting_focus(obj)
struct obj *obj;
{
	return (boolean)(obj && (is_athame(obj) || obj->otyp == QUARTERSTAFF ||
		obj->otyp == SILVERED_STAFF ||
		obj->otyp == WIZARD_STAFF ||
		(obj->otyp >= STAFF_OF_DIVINATION &&
		 obj->otyp <= STAFF_OF_ENCHANTMENT)));
}

/* the hero is wielding the very spellbook that this spell was learned from */
STATIC_OVL boolean
wielding_spellbook(spell)
int spell;
{
	return (boolean) (uwep && uwep->oclass == SPBOOK_CLASS &&
			  uwep->otyp == spellid(spell));
}

STATIC_DCL int FDECL(spelleffects_main, (int,BOOLEAN_P));

int
spelleffects(spell, atme)
int spell;
boolean atme;
{
	int res;

	/* a wielded spellbook lets you read the spell off the page: it can be
	   cast even if forgotten, costs a quarter less, and heals or harms a
	   quarter more */
	spellbook_boost = wielding_spellbook(spell) ? 25 : 0;
	res = spelleffects_main(spell, atme);
	spellbook_boost = 0;
	return res;
}

STATIC_OVL int
spelleffects_main(spell, atme)
int spell;
boolean atme;
{
	int energy, damage, chance, n, intell;
	int skill, role_skill;
	boolean confused = (Confusion != 0);
	boolean ringfree = ring_spell_free(spellid(spell));
	struct obj *pseudo;
	struct obj* otmp;
	coord cc;

	/* mindburn was removed: a spell of it that an old game still knows is
	   dropped from the list the first time it is cast */
	if (spellid(spell) == SPE_MINDBURN) {
	    int i;

	    pline("The spell of mindburn has faded from your memory for good.");
	    for (i = spell; i < MAXSPELL - 1; i++)
		spl_book[i] = spl_book[i + 1];
	    spellid(MAXSPELL - 1) = NO_SPELL;
	    return(0);
	}

	/*
	 * Spell casting no longer affects knowledge of the spell. A
	 * decrement of spell knowledge is done every turn.
	 */
	if (ringfree) {
	    ;	/* Narya/Nenya: nothing but energy matters */
	} else if (spellbook_boost) {
	    if (spellknow(spell) <= 0)
		You("read the spell from %s.", yname(uwep));
	} else if (spellknow(spell) <= 0) {
	    Your("knowledge of this spell is twisted.");
	    pline("It invokes nightmarish images in your mind...");
	    spell_backfire(spell);
	    return(0);
	} else if (spellknow(spell) <= 100) {
	    You("strain to recall the spell.");
	} else if (spellknow(spell) <= 1000) {
	    Your("knowledge of this spell is growing faint.");
	}
	energy = (spellev(spell) * 5);    /* 5 <= energy <= 35 */
	/* wizards and witches cast force bolt cheaply, and ever more so with
	   skill in attack spells */
	if (spellid(spell) == SPE_FORCE_BOLT &&
	    (Role_if(PM_WIZARD) || Role_if(PM_WITCH)))
	    energy = (P_SKILL(P_ATTACK_SPELL) >= P_EXPERT) ? 3 :
		     (P_SKILL(P_ATTACK_SPELL) >= P_SKILLED) ? 2 : 1;
	if (spellbook_boost) energy = max(1, (energy * 3 + 2) / 4);


	if (u.uhunger <= 10 && spellid(spell) != SPE_OBTAIN_FOOD) {
		You("are too hungry to cast that spell.");
		return(0);
	} else if (!ringfree && ACURR(A_STR) < 4)  {
		You("lack the strength to cast spells.");
		return(0);
	} else if(!ringfree && check_capacity(
		"Your concentration falters while carrying so much stuff.")) {
	    return (1);
	} else if (!freehand() && !casting_focus(uwep)) {
		Your("arms are not free to cast!");
		return (0);
	}

	if (u.uhave.amulet) {
		You_feel("the amulet draining your energy away.");
		energy += rnd(2*energy);
	}
	if(energy > u.uen)  {
		You("don't have enough energy to cast that spell.");
		return(0);
	} else {
		if (spellid(spell) != SPE_OBTAIN_FOOD) {
			int hungr = energy * 2;

			/* If hero is a wizard, their current intelligence
			 * (bonuses + temporary + current)
			 * affects hunger reduction in casting a spell.
			 * 1. int = 17-18 no reduction
			 * 2. int = 16    1/4 hungr
			 * 3. int = 15    1/2 hungr
			 * 4. int = 1-14  normal reduction
			 * The reason for this is:
			 * a) Intelligence affects the amount of exertion
			 * in thinking.
			 * b) Wizards have spent their life at magic and
			 * understand quite well how to cast spells.
			 * Witches get the same from Wisdom and bards from
			 * Charisma, the stats they cast with.
			 */
			intell = 10;
			if (Role_if(PM_WIZARD) || Role_if(PM_WITCH) ||
			    Role_if(PM_BARD))
			    intell = acurr(urole.spelstat);
			switch (intell) {
				case 25: case 24: case 23: case 22:
				case 21: case 20: case 19: case 18:
				case 17: hungr = 0; break;
				case 16: hungr /= 4; break;
				case 15: hungr /= 2; break;
			}
			/* a ring of witchcraft takes off three quarters of
			   what is left */
			if (ring_witchcraft()) hungr /= 4;
			/* don't put player (quite) into fainting from
			 * casting a spell, particularly since they might
			 * not even be hungry at the beginning; however,
			 * this is low enough that they must eat before
			 * casting anything else except detect food
			 */
			if (hungr > u.uhunger-3)
				hungr = u.uhunger-3;
			morehungry(hungr);
		}
	}

	chance = percent_success(spell);
	if (!ringfree && (confused || (rnd(100) > chance))) {
		if (rn2(2))
		    You("fail to cast the spell correctly.");
		else
		    pline_The("air around you crackles as you goof up.");
		u.uen -= energy / 2;
		flags.botl = 1;
		return(1);
	}

	u.uen -= energy;
	flags.botl = 1;
	exercise(A_WIS, TRUE);
	/* pseudo is a temporary "false" object containing the spell stats */
	pseudo = mksobj(spellid(spell), FALSE, FALSE);
	pseudo->blessed = pseudo->cursed = 0;
	pseudo->quan = 20L;			/* do not let useup get it */
	/*
	 * Find the skill the hero has in a spell type category.
	 * See spell_skilltype for categories.
	 */
	skill = spell_skilltype(pseudo->otyp);
	role_skill = P_SKILL(skill);

	switch(pseudo->otyp)  {
	/*
	 * At first spells act as expected.  As the hero increases in skill
	 * with the appropriate spell type, some spells increase in their
	 * effects, e.g. more damage, further distance, and so on, without
	 * additional cost to the spellcaster.
	 */
	case SPE_ICE_STRIKE:
	case SPE_FLAME:
	case SPE_LIGHTNING_BOLT:
	case SPE_ACID_BLAST:
	case SPE_POISON_BLAST:
	    /* from Skilled these call down a barrage on a chosen square;
	       lightning bolt stays a ray at every skill level */
	    if (role_skill >= P_SKILLED && pseudo->otyp != SPE_LIGHTNING_BOLT) {
	        if (throwspell()) {
		    cc.x=u.dx;cc.y=u.dy;
		    n=rnd(8)+1;
		    while(n--) {
			if(!u.dx && !u.dy && !u.dz) {
			    if ((damage = zapyourself(pseudo, TRUE)) != 0) {
				char buf[BUFSZ];
				Sprintf(buf, "zapped %sself with a spell", uhim());
				losehp(damage, buf, NO_KILLER_PREFIX);
			    }
			} else {
			    explode(u.dx, u.dy,
				    (pseudo->otyp == SPE_LIGHTNING_BOLT) ? 15 :
				    (pseudo->otyp == SPE_ACID_BLAST) ? 17 :
				    (pseudo->otyp == SPE_POISON_BLAST) ? 16 :
				    pseudo->otyp - SPE_MAGIC_MISSILE + 10,
				    max(1, book_boost(u.ulevel/2 + 1) + spell_damage_bonus()), 0,
					(pseudo->otyp == SPE_ICE_STRIKE) ?
						EXPL_FROSTY :
					(pseudo->otyp == SPE_LIGHTNING_BOLT) ?
						EXPL_MAGICAL :
					(pseudo->otyp == SPE_ACID_BLAST ||
					 pseudo->otyp == SPE_POISON_BLAST) ?
						EXPL_NOXIOUS : EXPL_FIERY);
			}
			u.dx = cc.x+rnd(3)-2; u.dy = cc.y+rnd(3)-2;
			if (!isok(u.dx,u.dy) || !cansee(u.dx,u.dy) ||
			    IS_STWALL(levl[u.dx][u.dy].typ) || u.uswallow) {
			    /* Spell is reflected back to center */
			    u.dx = cc.x;
			    u.dy = cc.y;
		        }
		    }
		    /* the blast of poison leaves a stinking cloud there,
		       like the scroll of stinking cloud */
		    if (pseudo->otyp == SPE_POISON_BLAST)
			(void) create_gas_cloud(cc.x, cc.y, 3, 8);
		}
		break;
	    } /* else fall through... */


		if (atme) u.dx = u.dy = u.dz = 0;
		else if (!getdir((char *)0)) {
		    pline_The("magical energy is released!");
		    confdir();
		}
		weffects(pseudo);
		break;

	case SPE_SLEEP:
	    /* a beam up to basic skill, a ray at skilled (both come from
	       weffects() below), and at expert a burst where you choose */
	    if (role_skill >= P_EXPERT) {
		if (throwspell()) {
		    if (u.uswallow) {
			boolean could = u.ustuck->mcanmove;

			(void) sleep_monst(u.ustuck, d(u.ulevel / 2 + 1, 25),
					   '\0');
			if (could && !u.ustuck->mcanmove) slept_monst(u.ustuck);
		    } else
			sleep_burst(u.dx, u.dy);
		}
		break;
	    }
	    /* fall through */

	/* these spells are all duplicates of wand effects */
	case SPE_FORCE_BOLT:
	case SPE_BANISH_AGONY:
	case SPE_BEDEVIL:
	case SPE_INFLICT_WOUNDS:
	case SPE_MAGIC_MISSILE:
	case SPE_KNOCK:
	case SPE_SLOW_MONSTER:
	case SPE_WIZARD_LOCK:
	case SPE_DIG:
	case SPE_TURN_UNDEAD:
	case SPE_POLYMORPH_CREATURE:
	case SPE_TELEPORT_AWAY:
	case SPE_CANCELLATION:
	case SPE_FINGER_OF_DEATH:
	case SPE_LIGHT:
	case SPE_DETECT_UNSEEN:
	case SPE_HEALING:
	case SPE_EXTRA_HEALING:
	case SPE_SUPERIOR_HEALING:
	case SPE_DRAIN_LIFE:
	case SPE_STONE_TO_FLESH:
		if (!(objects[pseudo->otyp].oc_dir == NODIR)) {
			if (atme) u.dx = u.dy = u.dz = 0;
			else if (!getdir((char *)0)) {
			    /* getdir cancelled, use random direction */
			    pline_The("magical energy is released!");
				 confdir();
			}
			if(!u.dx && !u.dy && !u.dz) {
			    if ((damage = zapyourself(pseudo, TRUE)) != 0) {
				char buf[BUFSZ];
				Sprintf(buf, "zapped %sself with a spell", uhim());
				losehp(damage, buf, NO_KILLER_PREFIX);
			    }
			} else weffects(pseudo);
		} else weffects(pseudo);
		update_inventory();	/* spell may modify inventory */
		break;

	/* these are all duplicates of scroll effects */
	case SPE_OBTAIN_FOOD:
		/* for this case only, unskilled is cursed scroll */
		if (role_skill < P_BASIC) pseudo->cursed = 1;
	case SPE_REMOVE_CURSE:
	case SPE_CONFUSE_MONSTER:
	case SPE_CAUSE_FEAR:
		/* high skill yields effect equivalent to blessed scroll */
		if (role_skill >= P_SKILLED) pseudo->blessed = 1;
		/* fall through */
	case SPE_CHARM_MONSTER:
	case SPE_MAGIC_MAPPING:
	case SPE_CREATE_MONSTER:
		(void) seffects(pseudo);
		break;

	case SPE_IDENTIFY:
		/* one thing at restricted or unskilled, one to four at basic,
		   three to six at skilled, and everything at expert */
		spell_idcount = (role_skill >= P_EXPERT) ? 0 :
				(role_skill >= P_SKILLED) ? rnd(4) + 2 :
				(role_skill >= P_BASIC) ? rnd(4) : 1;
		(void) seffects(pseudo);
		break;

	/* these are all duplicates of potion effects */
	case SPE_HASTE_SELF:
	case SPE_DETECT_TREASURE:
	case SPE_DETECT_MONSTERS:
	case SPE_LEVITATION:
	case SPE_RESTORE_ABILITY:
		/* high skill yields effect equivalent to blessed potion */
		if (role_skill >= P_SKILLED) pseudo->blessed = 1;
		/* fall through */
	case SPE_INVISIBILITY:
		(void) peffects(pseudo);
		break;

	case SPE_CURE_BLINDNESS:
		healup(0, 0, FALSE, TRUE);
		/* clears the head as well as the eyes */
		if (HHallucination)
		    (void) make_hallucinated(0L, TRUE, 0L);
		break;
	case SPE_CURE_SICKNESS:
		if (Sick) You("are no longer ill.");
		cure_poison();
		cure_withering();
		if (Slimed) {
		    pline_The("slime disappears!");
		    Slimed = 0;
		 /* flags.botl = 1; -- healup() handles this */
		}
		healup(0, 0, TRUE, FALSE);
		break;
	case SPE_CREATE_FAMILIAR:
		(void) make_familiar((struct obj *)0, u.ux, u.uy, FALSE);
		break;
	case SPE_CLAIRVOYANCE:
		if (!BClairvoyant)
		    do_vicinity_map();
		/* at present, only one thing blocks clairvoyance */
		else if (uarmh && uarmh->otyp == CORNUTHAUM)
		    You("sense a pointy hat on top of your %s.",
			body_part(HEAD));
		break;
	case SPE_PROTECTION:
		cast_protection();
		break;
	case SPE_INSIGHT:
		/* as an uncursed potion of enlightenment */
		You_feel("self-knowledgeable...");
		display_nhwindow(WIN_MESSAGE, FALSE);
		enlightenment(0);
		pline_The("feeling subsides.");
		exercise(A_WIS, TRUE);
		break;
	case SPE_AEGIS:
		u.uaegis = aegis_turns();
		pline("A shimmering ward settles over you.");
		break;
	case SPE_VAMPIRIC_GRASP:
		u.uvampgrasp = vamp_strikes();
		Your("hands darken and grow hungry.");
		break;
	case SPE_REGENERATE_WOUNDS:
		/* one more hit point a turn, on top of everything else that
		   heals you, for a while; casting it again renews the time
		   if the new casting runs longer */
		{
		    int turns = regen_wounds_turns();

		    if (turns > u.uregenwounds) u.uregenwounds = turns;
		    You_feel("your wounds begin to knit closed.");
		}
		break;
	/* the targeted spells: pick a monster or a square in view and the
	   spell takes effect on whatever is there */
	case SPE_HOLY_SMITE:
	case SPE_EXILE:
	case SPE_POWER_SURGE:
	case SPE_VICIOUS_MOCKERY:
	    {
		struct monst *mtmp = (struct monst *)0;
		int tx, ty;

		if (u.uswallow) {
		    mtmp = u.ustuck;
		    tx = mtmp->mx; ty = mtmp->my;
		} else {
		    if (!throwspell()) break;
		    tx = u.dx; ty = u.dy;
		    if (tx == u.ux && ty == u.uy) {
			/* a spell cast on yourself */
			if ((damage = zapyourself(pseudo, TRUE)) != 0) {
			    char buf[BUFSZ];
			    Sprintf(buf, "zapped %sself with a spell", uhim());
			    losehp(damage, buf, NO_KILLER_PREFIX);
			}
			break;
		    }
		    mtmp = m_at(tx, ty);
		}
		if (!mtmp) {
		    pline_The("spell finds nothing there.");
		    break;
		}
		bhitpos.x = tx; bhitpos.y = ty;
		notonhead = (tx != mtmp->mx || ty != mtmp->my);
		(void) bhitm(mtmp, pseudo);
		break;
	    }
	case SPE_TRUE_STRIKE:
		/* the next melee blow that connects strikes a weakness */
		u.uevent.truestrike = 1;
		Your("eyes narrow as you look for a weakness to strike.");
		break;
	case SPE_JUMPING:
		if (!jump(max(role_skill,1)))
			pline("%s", nothing_happens);
		break;
	case SPE_CHAIN_LIGHTNING:
		chain_lightning();
		break;
	case SPE_TEMPEST:
		/* a blast of wind around you: wider with skill, and at Expert
		   it can be aimed (the skill only changes how far it reaches
		   and how often what it throws about is left stunned) */
		if (role_skill >= P_EXPERT) {
		    if (throwspell()) {
			pline("Winds swirl around the target!");
			tempest(u.dx, u.dy, 2, 95);
		    }
		} else if (role_skill >= P_SKILLED) {
		    pline("Winds swirl around you!");
		    tempest(u.ux, u.uy, 2, 75);
		} else {
		    pline("Winds swirl around you!");
		    tempest(u.ux, u.uy, 1, 50);
		}
		break;
	case SPE_SHOCKING_GRASP:
		/* hits stored depend on skill in attack spells */
		charge_hands(role_skill >= P_EXPERT ? d(4,4) :
			     role_skill >= P_SKILLED ? d(2,6) :
			     role_skill >= P_BASIC ? rnd(8) : rnd(4), 0);
		break;
	case SPE_REPAIR_ARMOR:
		/* removes one level of erosion (both types) for a random piece of armor */
		otmp = some_armor(&youmonst);
		if (otmp) {
			if (greatest_erosion(otmp) > 0) {
				if (!Blind) {
					pline("Your %s glows faintly golden for a moment.",xname(otmp));
				}
				if (otmp->oeroded > 0) { otmp->oeroded--; }
				if (otmp->oeroded2 > 0) { otmp->oeroded2--; }
			} else {
				if (!Blind) {
					pline("Your %s glows briefly, but looks as new as ever.",xname(otmp));
				}
			}
		} else {
			/* the player can probably feel this, so no need for a !Blind check :) */
			pline("Your embarrassing skin rash clears up slightly.");
		}
		break;
	default:
		impossible("Unknown spell %d attempted.", spell);
		obfree(pseudo, (struct obj *)0);
		return(0);
	}

	/* gain skill for successful cast */
	use_skill(skill, spellev(spell));

	obfree(pseudo, (struct obj *)0);	/* now, get rid of it */
	return(1);
}

/* Choose location where spell takes effect. */
STATIC_OVL int
throwspell()
{
	coord cc;

	if (u.uinwater) {
	    pline("You're joking! In this weather?"); return 0;
	} else if (Is_waterlevel(&u.uz)) {
	    You("had better wait for the sun to come out."); return 0;
	}

	pline("Where do you want to cast the spell?");
	cc.x = u.ux;
	cc.y = u.uy;
	if (getpos(&cc, TRUE, "the desired position") < 0)
	    return 0;	/* user pressed ESC */
	/* The number of moves from hero to where the spell drops.*/
	if (distmin(u.ux, u.uy, cc.x, cc.y) > 10) {
	    pline_The("spell dissipates over the distance!");
	    return 0;
	} else if (u.uswallow) {
	    pline_The("spell is cut short!");
	    exercise(A_WIS, FALSE); /* What were you THINKING! */
	    u.dx = 0;
	    u.dy = 0;
	    return 1;
	} else if (!cansee(cc.x, cc.y) || IS_STWALL(levl[cc.x][cc.y].typ)) {
	    Your("mind fails to lock onto that location!");
	    return 0;
	} else {
	    u.dx=cc.x;
	    u.dy=cc.y;
	    return 1;
	}
}

void
losespells()
{
	boolean confused = (Confusion != 0);
	int  n, nzap, i;

	book = 0;
	for (n = 0; n < MAXSPELL && spellid(n) != NO_SPELL; n++)
		continue;
	if (n) {
		nzap = rnd(n) + confused ? 1 : 0;
		if (nzap > n) nzap = n;
		for (i = n - nzap; i < n; i++) {
		    spellid(i) = NO_SPELL;
		    exercise(A_WIS, FALSE);	/* ouch! */
		}
	}
}

/* the '+' command -- view known spells */
int
dovspell()
{
	char qbuf[QBUFSZ];
	int splnum, othnum;
	struct spell spl_tmp;

	if (spellid(0) == NO_SPELL)
	    You("don't know any spells right now.");
	else {
	    while (dospellmenu("Currently known spells",
			       SPELLMENU_VIEW, &splnum)) {
		Sprintf(qbuf, "Reordering spells; swap '%c' with",
			spellet(splnum));
		if (!dospellmenu(qbuf, splnum, &othnum)) break;

		spl_tmp = spl_book[splnum];
		spl_book[splnum] = spl_book[othnum];
		spl_book[othnum] = spl_tmp;
	    }
	}
	return 0;
}

STATIC_OVL boolean
dospellmenu(prompt, splaction, spell_no)
const char *prompt;
int splaction;	/* SPELLMENU_CAST, SPELLMENU_VIEW, or spl_book[] index */
int *spell_no;
{
	winid tmpwin;
	int i, n, how;
	char buf[BUFSZ];
	menu_item *selected;
	anything any;

	tmpwin = create_nhwindow(NHW_MENU);
	start_menu(tmpwin);
	any.a_void = 0;		/* zero out all bits */

	/*
	 * The correct spacing of the columns depends on the
	 * following that (1) the font is monospaced and (2)
	 * that selection letters are pre-pended to the given
	 * string and are of the form "a - ".
	 *
	 * To do it right would require that we implement columns
	 * in the window-ports (say via a tab character).
	 */
	if (!iflags.menu_tab_sep)
		Sprintf(buf, "%-20s     Level  %-12s Fail  Memory",
			"    Name", "Category");
	else
		Sprintf(buf, "Name\tLevel\tCategory\tFail");
	add_menu(tmpwin, NO_GLYPH, &any, 0, 0, ATR_BOLD, buf, MENU_UNSELECTED);
	for (i = 0; i < MAXSPELL && spellid(i) != NO_SPELL; i++) {
		Sprintf(buf, iflags.menu_tab_sep ?
			"%s\t%-d%s\t%s\t%-d%%" : "%-20s  %2d%s   %-12s %3d%%"
			"   %3d%%",
			spellname(i), spellev(i),
			(spellknow(i) > 1000) ? " " : (spellknow(i) ? "!" : "*"),
			spelltypemnemonic(spell_skilltype(spellid(i))),
			100 - percent_success(i),
			(spellknow(i) * 100 + (KEEN-1)) / KEEN);

		any.a_int = i+1;	/* must be non-zero */
		add_menu(tmpwin, NO_GLYPH, &any,
			 spellet(i), 0, ATR_NONE, buf,
			 (i == splaction) ? MENU_SELECTED : MENU_UNSELECTED);
	      }
	end_menu(tmpwin, prompt);

	how = PICK_ONE;
	if (splaction == SPELLMENU_VIEW && spellid(1) == NO_SPELL)
	    how = PICK_NONE;	/* only one spell => nothing to swap with */
	n = select_menu(tmpwin, how, &selected);
	destroy_nhwindow(tmpwin);
	if (n > 0) {
		*spell_no = selected[0].item.a_int - 1;
		/* menu selection for `PICK_ONE' does not
		   de-select any preselected entry */
		if (n > 1 && *spell_no == splaction)
		    *spell_no = selected[1].item.a_int - 1;
		free((genericptr_t)selected);
		/* default selection of preselected spell means that
		   user chose not to swap it with anything */
		if (*spell_no == splaction) return FALSE;
		return TRUE;
	} else if (splaction >= 0) {
	    /* explicit de-selection of preselected spell means that
	       user is still swapping but not for the current spell */
	    *spell_no = splaction;
	    return TRUE;
	}
	return FALSE;
}

#ifdef DUMP_LOG
void 
dump_spells()
{
	int i;
	char buf[BUFSZ];

	if (spellid(0) == NO_SPELL) {
	    dump("", "You didn't know any spells.");
	    dump("", "");
	    return;
	}
	dump("", "Spells known in the end");

	Sprintf(buf, "%-20s   Level    %-12s Fail  Memory", "    Name", "Category");
	dump("  ",buf);
	for (i = 0; i < MAXSPELL && spellid(i) != NO_SPELL; i++) {
		Sprintf(buf, "%c - %-20s  %2d%s   %-12s %3d%%" "   %3d%%",
			spellet(i), spellname(i), spellev(i),
			(spellknow(i) > 1000) ? " " : (spellknow(i) ? "!" : "*"),
			spelltypemnemonic(spell_skilltype(spellid(i))),
			100 - percent_success(i),
			(spellknow(i) * 100 + (KEEN-1)) / KEEN);
		dump("  ", buf);
	}
	dump("","");

} /* dump_spells */
#endif

/* Integer square root function without using floating point. */
STATIC_OVL int
isqrt(val)
int val;
{
    int rt = 0;
    int odd = 1;
    while(val >= odd) {
	val = val-odd;
	odd = odd+2;
	rt = rt + 1;
    }
    return rt;
}

STATIC_OVL int
percent_success(spell)
int spell;
{
	/* Intrinsic and learned ability are combined to calculate
	 * the probability of player's success at cast a given spell.
	 */
	int chance, splcaster, special, statused;
	int difficulty;
	int skill;
	int penalty;
	boolean paladin_bonus;

	if (ring_spell_free(spellid(spell))) return 100;

	/* Calculate intrinsic ability (splcaster) */

	splcaster = urole.spelbase;
	special = urole.spelheal;
	/* the role's casting stat: Int, Wis, or (for a Bard) Cha */
	statused = ACURR(urole.spelstat);
	
	/* Knights don't get metal armor penalty for clerical spells */
	paladin_bonus = Role_if(PM_KNIGHT) && spell_skilltype(spellid(spell)) == P_CLERIC_SPELL;

	if (uarm && is_metallic(uarm) && !paladin_bonus) {
	    int armpen = urole.spelarmr;

	    /* a bronze cuirass is clumsier than a robe but gets in the
	       way of spellcasting half as much as other metal armor */
	    if (uarm->otyp == BRONZE_CUIRASS) armpen /= 2;
	    if (uarmc && uarmc->otyp == ROBE) armpen /= 2;
	    splcaster += armpen;
	} else if (uarmc && uarmc->otyp == ROBE)
	    splcaster -= urole.spelarmr/2;
	/* (Priests are not bothered by a shield at all, nor is anyone by bracers
	   or a crystal shield) */
	if (wearing_shield() && !Role_if(PM_PRIEST) && uarms->otyp != CRYSTAL_SHIELD &&
	    uarms->oartifact != ART_AEGIS && uarms->oartifact != ART_MIRRORBRIGHT &&
	    !(uarmh && uarmh->oartifact == ART_MITRE_OF_HOLINESS))	/* it sanctifies the shield */
	    splcaster += urole.spelshld;

	/* Arcanos Guard makes every spell easier */
	if (uarm && uarm->oartifact == ART_ARCANOS_GUARD)
	    splcaster -= 4;

	if (uarmh && is_metallic(uarmh) && !paladin_bonus)
		splcaster += uarmhbon;
	if (uarmg && is_metallic(uarmg) && !paladin_bonus) splcaster += uarmgbon;
	if (uarmf && is_metallic(uarmf) && !paladin_bonus) splcaster += uarmfbon;

	if (spellid(spell) == urole.spelspec)
		splcaster += urole.spelsbon;


	/* `healing spell' bonus */
	if (spellid(spell) == SPE_HEALING ||
	    spellid(spell) == SPE_EXTRA_HEALING ||
	    spellid(spell) == SPE_SUPERIOR_HEALING ||
	    spellid(spell) == SPE_BANISH_AGONY ||
	    spellid(spell) == SPE_REGENERATE_WOUNDS ||
	    spellid(spell) == SPE_CURE_BLINDNESS ||
	    spellid(spell) == SPE_CURE_SICKNESS ||
	    spellid(spell) == SPE_RESTORE_ABILITY ||
	    spellid(spell) == SPE_REMOVE_CURSE) splcaster += special;

	/* an athame, a quarterstaff, the wizard staff, a school staff, or the
	   Boline or Besom makes casting come easier */
	if (uwep && (is_athame(uwep) || uwep->otyp == QUARTERSTAFF ||
		     uwep->otyp == SILVERED_STAFF ||
		     uwep->otyp == WIZARD_STAFF ||
		     (uwep->otyp >= STAFF_OF_DIVINATION &&
		      uwep->otyp <= STAFF_OF_ENCHANTMENT) ||
		     uwep->oartifact == ART_BOLINE_OF_CERRIDWEN ||
		     uwep->oartifact == ART_BESOM_OF_HECATE))
	    splcaster -= 4;

	/* a ring of wizardry helps further: 8 blessed, 4 uncursed */
	splcaster -= ring_wizardry();

	if (splcaster > 20) splcaster = 20;

	/* Calculate learned ability */

	/* Players basic likelihood of being able to cast any spell
	 * is based of their `magic' statistic. (Int or Wis)
	 */
	chance = 11 * statused / 2;
	/* Narya and Nenya: Charisma bonus to all spellcasting */
	chance += lotr_cha_bonus();

	/*
	 * High level spells are harder.  Easier for higher level casters.
	 * The difficulty is based on the hero's level and their skill level
	 * in that spell type.
	 */
	skill = P_SKILL(spell_skilltype(spellid(spell)));
	skill = max(skill,P_UNSKILLED) - 1;	/* unskilled => 0 */
	difficulty= (spellev(spell)-1) * 4 - ((skill * 6) + (u.ulevel/3) + 1);

	if (difficulty > 0) {
		/* Player is too low level or unskilled. */
		chance -= isqrt(900 * difficulty + 2000);
	} else {
		/* Player is above level.  Learning continues, but the
		 * law of diminishing returns sets in quickly for
		 * low-level spells.  That is, a player quickly gains
		 * no advantage for raising level.
		 */
		int learning = 15 * -difficulty / spellev(spell);
		chance += learning > 20 ? 20 : learning;
	}

	/* Clamp the chance: >18 stat and advanced learning only help
	 * to a limit, while chances below "hopeless" only raise the
	 * specter of overflowing 16-bit ints (and permit wearing a
	 * shield to raise the chances :-).
	 */
	if (chance < 0) chance = 0;
	if (chance > 120) chance = 120;

	/* Wearing anything but a light shield makes it very awkward
	 * to cast a spell.  The penalty is not quite so bad for the
	 * player's role-specific spell.
	 */
	if (wearing_shield() && !Role_if(PM_PRIEST) && uarms->otyp != CRYSTAL_SHIELD &&
	    uarms->oartifact != ART_AEGIS && uarms->oartifact != ART_MIRRORBRIGHT &&
	    !(uarmh && uarmh->oartifact == ART_MITRE_OF_HOLINESS) &&
	    !light_casting_shield(uarms) &&
	    weight(uarms) > (int) objects[SMALL_SHIELD].oc_weight) {
		if (spellid(spell) == urole.spelspec) {
			chance /= 2;
		} else {
			chance /= 4;
		}
	}

	/* Finally, chance (based on player intell/wisdom and level) is
	 * combined with ability (based on player intrinsics and
	 * encumbrances).  No matter how intelligent/wise and advanced
	 * a player is, intrinsics and encumbrance can prevent casting;
	 * and no matter how able, learning is always required.
	 */
	chance = chance * (20-splcaster) / 15 - splcaster;

	/* Wielding one of the special staves will help enormously.
	 * It won't fix the Wizard's body armor restriction, but for all other
	 * classes it should be a significant help.
	 */
	if (uwep && ((uwep->otyp >= STAFF_OF_DIVINATION &&
		      uwep->otyp <= STAFF_OF_ENCHANTMENT) || uwep->otyp == BROOM ||
		     uwep->oartifact == ART_BOLINE_OF_CERRIDWEN ||
		     uwep->oartifact == ART_BESOM_OF_HECATE))
	{
		/* wizards and priests get half as much again from a staff */
		int staffbonus = (Role_if(PM_WIZARD) || Role_if(PM_PRIEST)) ? 75 : 50;
		if (spell_skilltype(spellid(spell)) == P_CLERIC_SPELL && uwep->otyp == STAFF_OF_HOLINESS)
		{
			chance += staffbonus;
		}
		if (spell_skilltype(spellid(spell)) == P_HEALING_SPELL &&
			(uwep->otyp == STAFF_OF_HEALING ||
			 uwep->oartifact == ART_BOLINE_OF_CERRIDWEN))
		{
			chance += staffbonus;
		}
		if (spell_skilltype(spellid(spell)) == P_DIVINATION_SPELL && uwep->otyp == STAFF_OF_DIVINATION)
		{
			chance += staffbonus;
		}
		if (spell_skilltype(spellid(spell)) == P_MATTER_SPELL && uwep->otyp == STAFF_OF_MATTER)
		{
			chance += staffbonus;
		}
		if (spell_skilltype(spellid(spell)) == P_ESCAPE_SPELL && uwep->otyp == STAFF_OF_ESCAPE)
		{
			chance += staffbonus;
		}
		if (spell_skilltype(spellid(spell)) == P_ATTACK_SPELL && uwep->otyp == STAFF_OF_BATTLE)
		{
			chance += staffbonus;
		}
		/* a broom works as a staff of enchantment */
		if (spell_skilltype(spellid(spell)) == P_ENCHANTMENT_SPELL &&
			(uwep->otyp == STAFF_OF_ENCHANTMENT || uwep->otyp == BROOM ||
			 uwep->oartifact == ART_BOLINE_OF_CERRIDWEN))
		{
			chance += staffbonus;
		}
		/* the Besom of Hecate is a staff of every school (its broom
		   nature already covers enchantment) */
		if (uwep->oartifact == ART_BESOM_OF_HECATE &&
			spell_skilltype(spellid(spell)) != P_ENCHANTMENT_SPELL)
		{
			chance += staffbonus;
		}
	}

	/* The wizard staff gives a small bonus to every school, on top of the
	 * -4 on the casting penalty above that it shares with an athame and a
	 * quarterstaff.  A school athame, in its own
	 * school, helps like the matching staff does: fully for a witch or a
	 * bard, a bit less for anyone else. */
	if (uwep && uwep->otyp == WIZARD_STAFF)
		chance += 10;
	/* a witch's hat is worth a flat 10 to anyone */
	if (uarmh && uarmh->otyp == WITCH_S_HAT)
		chance += 10;
	if (uwep && is_athame(uwep) && uwep->otyp != ATHAME) {
		int school = P_NONE;

		switch (uwep->otyp) {
		    case ATHAME_OF_DIVINATION: school = P_DIVINATION_SPELL; break;
		    case ATHAME_OF_HEALING:	school = P_HEALING_SPELL; break;
		    case ATHAME_OF_HOLINESS:	school = P_CLERIC_SPELL; break;
		    case ATHAME_OF_MATTER:	school = P_MATTER_SPELL; break;
		    case ATHAME_OF_ESCAPE:	school = P_ESCAPE_SPELL; break;
		    case ATHAME_OF_BATTLE:	school = P_ATTACK_SPELL; break;
		    case ATHAME_OF_ENCHANTMENT: school = P_ENCHANTMENT_SPELL; break;
		}
		if (school != P_NONE && spell_skilltype(spellid(spell)) == school) {
		    int abonus = (Role_if(PM_WITCH) || Role_if(PM_BARD)) ? 50 : 30;

		    /* witches and healers get half as much again; bards, who
		       fight better than they cast, do not */
		    if (Role_if(PM_WITCH) || Role_if(PM_HEALER))
			abonus = abonus * 3 / 2;
		    chance += abonus - 10;	/* less what a plain athame's -4 is worth */
		}
	}

	/* Oh, wait... and there's one more.  Wizards are casters,
	 * not combat monkeys.  Bolting body armor onto a Wizard is
	 * very similar to bolting body armor onto a Monk.  It just isn't
	 * going to work that well.  So there's a minimum chance of failure...
	 * which of course increases with the spell difficulty. */

	if (Role_if(PM_WIZARD) && uarm) { 
		penalty = 90 - spellev(spell) * 10;
		if (chance > penalty) { chance = penalty; }
	}

	/* Clamp to percentile */
	if (chance > 100) chance = 100;
	if (chance < 0) chance = 0;

	return chance;
}


/* #hex: a witch's curse.  Costs 5 Pw.  The first monster in the chosen line
 * (within 8 squares, and visible) is slowed by a third, hits less often and
 * is easier to hit, for some turns.  Undead and mindless creatures have no
 * mind to hex; others may shrug it off by magic resistance. */
int
dohex()
{
	struct monst *mtmp = (struct monst *)0;
	int i, dur, alev, dlev;
	xchar x, y;

	if (!Role_if(PM_WITCH)) {
	    You("don't know how to hex.");
	    return 0;
	}
	if (u.uen < 5) {
	    You("lack the energy to hex.");
	    return 0;
	}
	if (!getdir((char *)0)) return 0;
	if (u.dz || (!u.dx && !u.dy)) {
	    You("cannot hex %s.", u.dz ? "that direction" : "yourself");
	    return 0;
	}
	x = u.ux;
	y = u.uy;
	for (i = 0; i < 8; i++) {
	    x += u.dx;
	    y += u.dy;
	    if (!isok(x, y) || !ZAP_POS(levl[x][y].typ) || closed_door(x, y))
		break;
	    if ((mtmp = m_at(x, y)) != 0 && canspotmon(mtmp)) break;
	    mtmp = (struct monst *)0;
	}
	if (!mtmp) {
	    pline("Your hex finds no one to cling to.");
	    return 1;
	}
	if (is_undead(mtmp->data) || mindless(mtmp->data)) {
	    pline("%s has no mind to hex.", Monnam(mtmp));
	    return 0;
	}
	u.uen -= 5;
	flags.botl = 1;
	exercise(A_WIS, TRUE);
	/* level and Wisdom against the target's level and magic resistance */
	alev = u.ulevel + ((int)ACURR(A_WIS) - 10) / 2;
	dlev = (int)mtmp->m_lev;
	if (dlev > 50) dlev = 50;
	else if (dlev < 1) dlev = 1;
	if (rn2(100 + alev - dlev) < mtmp->data->mr) {
	    shieldeff(mtmp->mx, mtmp->my);
	    pline("%s shrugs off your hex.", Monnam(mtmp));
	} else {
	    dur = rn1(6, 5) + u.ulevel / 3;
	    if (ACURR(A_WIS) > 14) dur += ((int)ACURR(A_WIS) - 14) / 2;
	    if (dur > mtmp->mhexed) mtmp->mhexed = dur;
	    pline("A baleful light settles over %s!", mon_nam(mtmp));
	}
	wakeup(mtmp);
	return 1;
}

/* #familiar: from XL7, a witch can look through the eyes of a seeing
 * familiar on the level (8 Pw).  Shows what it sees within 8 squares. */
int
dofamiliar()
{
	struct monst *mtmp, *fam = (struct monst *)0;
	int x, y, dist, best = 0;
	int lo_x, hi_x, lo_y, hi_y;

	if (!Role_if(PM_WITCH)) {
	    You("have no familiar bond.");
	    return 0;
	}
	if (u.ulevel < 7) {
	    You("have not yet learned to see through your familiar's eyes.");
	    return 0;
	}
	for (mtmp = fmon; mtmp; mtmp = mtmp->nmon) {
	    if (DEADMONSTER(mtmp) || !mtmp->mtame ||
		    !is_familiar_species(mtmp->data) ||
		    !mtmp->mcansee || mtmp->msleeping)
		continue;
	    dist = distmin(u.ux, u.uy, mtmp->mx, mtmp->my);
	    if (!fam || dist < best) {
		fam = mtmp;
		best = dist;
	    }
	}
	if (!fam) {
	    You("sense no familiar nearby whose eyes you could use.");
	    return 0;
	}
	if (u.uen < 8) {
	    You("lack the energy to share your familiar's sight.");
	    return 0;
	}
	u.uen -= 8;
	flags.botl = 1;
	You("look through %s eyes...", s_suffix(mon_nam(fam)));
	cls();
	lo_x = fam->mx - 8 < 1 ? 1 : fam->mx - 8;
	hi_x = fam->mx + 8 > COLNO - 1 ? COLNO - 1 : fam->mx + 8;
	lo_y = fam->my - 8 < 0 ? 0 : fam->my - 8;
	hi_y = fam->my + 8 > ROWNO - 1 ? ROWNO - 1 : fam->my + 8;
	for (x = lo_x; x <= hi_x; x++)
	    for (y = lo_y; y <= hi_y; y++) {
		if (!m_cansee(fam, x, y)) continue;
		show_glyph(x, y, back_to_glyph(x, y));
		if (level.objects[x][y])
		    show_glyph(x, y, obj_to_glyph(level.objects[x][y]));
		if ((mtmp = m_at(x, y)) != 0 && !mtmp->mundetected &&
			(!mtmp->minvis || perceives(fam->data)))
		    show_glyph(x, y, mon_to_glyph(mtmp));
	    }
	display_self();
	pline("This is what %s sees.", mon_nam(fam));
	display_nhwindow(WIN_MAP, TRUE);
	docrt();
	return 1;
}

/* Learn a spell during creation of the initial inventory */
void
initialspell(obj)
struct obj *obj;
{
	int i;

	for (i = 0; i < MAXSPELL; i++) {
	    if (spellid(i) == obj->otyp) {
	         pline("Error: Spell %s already known.",
	         		OBJ_NAME(objects[obj->otyp]));
	         return;
	    }
	    if (spellid(i) == NO_SPELL)  {
	        spl_book[i].sp_id = obj->otyp;
	        spl_book[i].sp_lev = objects[obj->otyp].oc_level;
	        incrnknow(i);
	        return;
	    }
	}
	impossible("Too many spells memorized!");
	return;
}

/*spell.c*/
