/*	SCCS Id: @(#)wizard.c	3.4	2003/02/18	*/
/* Copyright (c) Stichting Mathematisch Centrum, Amsterdam, 1985. */
/* NetHack may be freely redistributed.  See license for details. */

/* wizard code - inspired by rogue code from Merlyn Leroy (digi-g!brian) */
/*	       - heavily modified to give the wiz balls.  (genat!mike)   */
/*	       - dewimped and given some maledictions. -3. */
/*	       - generalized for 3.1 (mike@bullns.on01.bull.ca) */

#include "hack.h"
#include "qtext.h"
#include "epri.h"

extern const int monstr[];

#ifdef OVLB

STATIC_DCL short FDECL(which_arti, (int));
STATIC_DCL boolean FDECL(mon_has_arti, (struct monst *,SHORT_P));
STATIC_DCL struct monst *FDECL(other_mon_has_arti, (struct monst *,SHORT_P));
STATIC_DCL struct obj *FDECL(on_ground, (SHORT_P));
STATIC_DCL boolean FDECL(you_have, (int));
STATIC_DCL long FDECL(target_on, (int,struct monst *));
STATIC_DCL long FDECL(strategy, (struct monst *));

static NEARDATA const int nasties[] = {
	PM_COCKATRICE, PM_ETTIN, PM_STALKER, PM_MINOTAUR, PM_RED_DRAGON,
	PM_BLACK_DRAGON, PM_GREEN_DRAGON, PM_OWLBEAR, PM_PURPLE_WORM,
	PM_ROCK_TROLL, PM_XAN, PM_GREMLIN, PM_UMBER_HULK, PM_VAMPIRE_LORD,
	PM_XORN, PM_ZRUTY, PM_ELF_LORD, PM_ELVENKING, PM_YELLOW_DRAGON,
	PM_LEOCROTTA, PM_BALUCHITHERIUM, PM_CARNIVOROUS_APE, PM_FIRE_GIANT,
	PM_COUATL, PM_CAPTAIN, PM_WINGED_GARGOYLE, PM_MASTER_MIND_FLAYER,
	PM_FIRE_ELEMENTAL, PM_JABBERWOCK, PM_ARCH_LICH, PM_OGRE_KING,
	PM_OLOG_HAI, PM_IRON_GOLEM, PM_OCHRE_JELLY, PM_GREEN_SLIME,
	PM_DISENCHANTER, PM_MAGICAL_EYE, PM_MEROZALGHU, PM_CHAIN_DEVIL
	};

static NEARDATA const unsigned wizapp[] = {
	PM_HUMAN, PM_WATER_DEMON, PM_VAMPIRE,
	PM_RED_DRAGON, PM_TROLL, PM_UMBER_HULK,
	PM_XORN, PM_XAN, PM_COCKATRICE,
	PM_FLOATING_EYE,
	PM_GUARDIAN_NAGA,
	PM_TRAPPER
};

#endif /* OVLB */
#ifdef OVL0

/* If you've found the Amulet, make the Wizard appear after some time */
/* Also, give hints about portal locations, if amulet is worn/wielded -dlc */
void
amulet()
{
	struct monst *mtmp;
	struct trap *ttmp;
	struct obj *amu = 0;
	struct obj* otmp;

#if 0		/* caller takes care of this check */
	if (!u.uhave.amulet)
		return;
#endif

	/* have to do this to pick up the amulet object itself */
	for (otmp = invent; otmp; otmp = otmp->nobj)
	{
		if (otmp->otyp == AMULET_OF_YENDOR)
		{
			amu = otmp;
		}
	}

	if (amu && !rn2(15)) {
		for(ttmp = ftrap; ttmp; ttmp = ttmp->ntrap) {
			if(ttmp->ttyp == MAGIC_PORTAL) {
				int du = distu(ttmp->tx, ttmp->ty);
				if (du <= 9)
					pline("%s hot!", Tobjnam(amu, "feel"));
				else if (du <= 64)
					pline("%s very warm.", Tobjnam(amu, "feel"));
				else if (du <= 144)
					pline("%s warm.", Tobjnam(amu, "feel"));
				/* else, the amulet feels normal */
				break;
			}
		}
	}

	if (!flags.no_of_wizards)
		return;
	/* find Wizard, and wake him if necessary */
	for(mtmp = fmon; mtmp; mtmp = mtmp->nmon)
	    if (!DEADMONSTER(mtmp) && mtmp->iswiz && mtmp->msleeping && !rn2(40)) {
		mtmp->msleeping = 0;
		if (distu(mtmp->mx,mtmp->my) > 2)
		    You(
    "get the creepy feeling that somebody noticed your taking the Amulet."
		    );
		return;
	    }
}

#endif /* OVL0 */
#ifdef OVLB

int
mon_has_amulet(mtmp)
register struct monst *mtmp;
{
	register struct obj *otmp;

	for(otmp = mtmp->minvent; otmp; otmp = otmp->nobj)
		if(otmp->otyp == AMULET_OF_YENDOR) return(1);
	return(0);
}

int
mon_has_special(mtmp)
register struct monst *mtmp;
{
	register struct obj *otmp;

	for(otmp = mtmp->minvent; otmp; otmp = otmp->nobj)
		if(otmp->otyp == AMULET_OF_YENDOR ||
			is_quest_artifact(otmp) ||
			otmp->otyp == BELL_OF_OPENING ||
			otmp->otyp == CANDELABRUM_OF_INVOCATION ||
			otmp->otyp == SPE_BOOK_OF_THE_DEAD) return(1);
	return(0);
}

/*
 *	New for 3.1  Strategy / Tactics for the wiz, as well as other
 *	monsters that are "after" something (defined via mflag3).
 *
 *	The strategy section decides *what* the monster is going
 *	to attempt, the tactics section implements the decision.
 */
#define STRAT(w, x, y, typ) (w | ((long)(x)<<16) | ((long)(y)<<8) | (long)typ)

#define M_Wants(mask)	(mtmp->data->mflags3 & (mask))

STATIC_OVL short
which_arti(mask)
	register int mask;
{
	switch(mask) {
	    case M3_WANTSAMUL:	return(AMULET_OF_YENDOR);
	    case M3_WANTSBELL:	return(BELL_OF_OPENING);
	    case M3_WANTSCAND:	return(CANDELABRUM_OF_INVOCATION);
	    case M3_WANTSBOOK:	return(SPE_BOOK_OF_THE_DEAD);
	    default:		break;	/* 0 signifies quest artifact */
	}
	return(0);
}

/*
 *	If "otyp" is zero, it triggers a check for the quest_artifact,
 *	since bell, book, candle, and amulet are all objects, not really
 *	artifacts right now.	[MRS]
 */
STATIC_OVL boolean
mon_has_arti(mtmp, otyp)
	register struct monst *mtmp;
	register short	otyp;
{
	register struct obj *otmp;

	for(otmp = mtmp->minvent; otmp; otmp = otmp->nobj) {
	    if(otyp) {
		if(otmp->otyp == otyp)
			return(1);
	    }
	     else if(is_quest_artifact(otmp)) return(1);
	}
	return(0);

}

STATIC_OVL struct monst *
other_mon_has_arti(mtmp, otyp)
	register struct monst *mtmp;
	register short	otyp;
{
	register struct monst *mtmp2;

	for(mtmp2 = fmon; mtmp2; mtmp2 = mtmp2->nmon)
	    /* no need for !DEADMONSTER check here since they have no inventory */
	    if(mtmp2 != mtmp)
		if(mon_has_arti(mtmp2, otyp)) return(mtmp2);

	return((struct monst *)0);
}

STATIC_OVL struct obj *
on_ground(otyp)
	register short	otyp;
{
	register struct obj *otmp;

	for (otmp = fobj; otmp; otmp = otmp->nobj)
	    if (otyp) {
		if (otmp->otyp == otyp)
		    return(otmp);
	    } else if (is_quest_artifact(otmp))
		return(otmp);
	return((struct obj *)0);
}

STATIC_OVL boolean
you_have(mask)
	register int mask;
{
	switch(mask) {
	    case M3_WANTSAMUL:	return(boolean)(u.uhave.amulet);
	    case M3_WANTSBELL:	return(boolean)(u.uhave.bell);
	    case M3_WANTSCAND:	return(boolean)(u.uhave.menorah);
	    case M3_WANTSBOOK:	return(boolean)(u.uhave.book);
	    case M3_WANTSARTI:	return(boolean)(u.uhave.questart);
	    default:		break;
	}
	return(0);
}

STATIC_OVL long
target_on(mask, mtmp)
	register int mask;
	register struct monst *mtmp;
{
	register short	otyp;
	register struct obj *otmp;
	register struct monst *mtmp2;

	if(!M_Wants(mask))	return(STRAT_NONE);

	otyp = which_arti(mask);
	if(!mon_has_arti(mtmp, otyp)) {
	    if(you_have(mask))
		return(STRAT(STRAT_PLAYER, u.ux, u.uy, mask));
	    else if((otmp = on_ground(otyp)))
		return(STRAT(STRAT_GROUND, otmp->ox, otmp->oy, mask));
	    else if((mtmp2 = other_mon_has_arti(mtmp, otyp)))
		return(STRAT(STRAT_PLAYER, u.ux, u.uy, mask));
		 /* Don't fight over the Amulet, mostly */
	}
	return(STRAT_NONE);
}

STATIC_OVL long
strategy(mtmp)
	register struct monst *mtmp;
{
	long strat, dstrat;

	if (!is_covetous(mtmp->data) ||
		/* perhaps a shopkeeper has been polymorphed into a master
		   lich; we don't want it teleporting to the stairs to heal
		   because that will leave its shop untended */
		(mtmp->isshk && inhishop(mtmp)))
	    return STRAT_NONE;

	switch((mtmp->mhp*3)/mtmp->mhpmax) {	/* 0-3 */

	   default:
	    case 0:	/* panic time - mtmp is almost snuffed */
			return(STRAT_HEAL);

	    case 1:	/* the wiz is less cautious */
			if(mtmp->data != &mons[PM_WIZARD_OF_YENDOR])
			    return(STRAT_HEAL);
			/* else fall through */

	    case 2:	dstrat = STRAT_HEAL;
			break;

	    case 3:	dstrat = STRAT_NONE;
			break;
	}

	/* do not let multiple Juiblexes fight for the stairs;
	 * it's not like he needs to heal anyway */
	if (mtmp->data == &mons[PM_JUIBLEX] && dstrat == STRAT_HEAL)
	{
		dstrat = STRAT_NONE;
	}

	if(flags.made_amulet)
	    if((strat = target_on(M3_WANTSAMUL, mtmp)) != STRAT_NONE)
		return(strat);

	if(u.uevent.invoked) {		/* priorities change once gate opened */

	    if((strat = target_on(M3_WANTSARTI, mtmp)) != STRAT_NONE)
		return(strat);
	    if((strat = target_on(M3_WANTSBOOK, mtmp)) != STRAT_NONE)
		return(strat);
	    if((strat = target_on(M3_WANTSBELL, mtmp)) != STRAT_NONE)
		return(strat);
	    if((strat = target_on(M3_WANTSCAND, mtmp)) != STRAT_NONE)
		return(strat);
	} else {

	    if((strat = target_on(M3_WANTSBOOK, mtmp)) != STRAT_NONE)
		return(strat);
	    if((strat = target_on(M3_WANTSBELL, mtmp)) != STRAT_NONE)
		return(strat);
	    if((strat = target_on(M3_WANTSCAND, mtmp)) != STRAT_NONE)
		return(strat);
	    if((strat = target_on(M3_WANTSARTI, mtmp)) != STRAT_NONE)
		return(strat);
	}
	return(dstrat);
}

int
tactics(mtmp)
	register struct monst *mtmp;
{
	long strat = strategy(mtmp);
	int j;
	schar nx,ny;

	mtmp->mstrategy = (mtmp->mstrategy & STRAT_WAITMASK) | strat;

	/* this should be in strategy() but the STRAT_ flags are
	 * overloaded and i'm in no mood to fix them right now;
	 * if monster is scared, don't 'flee' right next
	 * to the player */
	if (mtmp->mflee) {
		mtmp->mavenge = 1;
		for (j=0;j<400;j++) {
			nx = rnd(COLNO-1);
			ny = rn2(ROWNO);
			if (rloc_pos_ok(nx,ny,mtmp) && distu(nx,ny) > 64) {
				rloc_to(mtmp,nx,ny);
				/* this was the part that was missing before -- faster heals
				 * this should solve the problem of scared covetous running
				 * all over the damn place for 2k+ turns */
				if(mtmp->mhp <= mtmp->mhpmax - 8) {
					mtmp->mhp += rnd(8);
				}
				return 1;
			}
		}
		/* we couldn't find someplace far enough away from the player
		 * to run to, which should be very rare, but ...
		 * and in that case, just fall through so we do something */
		pline("%s looks around nervously.",Monnam(mtmp));
	}

	switch (strat) {
	    case STRAT_HEAL:	/* hide and recover */
			/* if wounded, hole up on or near the stairs (to block them) */
			/* unless, of course, there are no stairs (e.g. endlevel) */
			mtmp->mavenge = 1; /* covetous monsters attack while fleeing */
			if (In_W_tower(mtmp->mx, mtmp->my, &u.uz) ||
				(mtmp->iswiz && !xupstair && !mon_has_amulet(mtmp))) {
				if (!rn2(3 + mtmp->mhp/10)) (void) rloc(mtmp, FALSE);
			} else if (xupstair &&
				(mtmp->mx != xupstair || mtmp->my != yupstair)) {
				(void) mnearto(mtmp, xupstair, yupstair, TRUE);
			}
			/* if you're not around, cast healing spells */
			if (distu(mtmp->mx,mtmp->my) > 64)
				if(mtmp->mhp <= mtmp->mhpmax - 8) {
				mtmp->mhp += rnd(8);
				return(1);
				}
			/* fall through :-) */

	    case STRAT_NONE:	/* harrass */
		{
			xchar tx = STRAT_GOALX(strat),
					ty = STRAT_GOALY(strat),
					dx = 0,
					dy = 0,
					stx = tx,
					sty = ty;

			/* If we're close enough, pounce */
			if (distu(mtmp->mx, mtmp->my) <= 25) {
				mnexto(mtmp);
			} else {
				/* figure out what direction the player's in */
				dx = sgn(u.ux - mtmp->mx);
				dy = sgn(u.uy - mtmp->my);

				/* since we're not close enough -- use short jumps to change that */
				stx = mtmp->mx + ((rn2(3) + 4)*dx);
				sty = mtmp->my + ((rn2(3) + 3)*dy);
				mnearto(mtmp,stx,sty,TRUE);
			}

			return(0);
		}

	    default:		/* kill, maim, pillage! */
	    {
				long  where = (strat & STRAT_STRATMASK);
				xchar tx = STRAT_GOALX(strat),
						ty = STRAT_GOALY(strat),
						dx = 0,
						dy = 0,
						stx = tx,
						sty = ty;
				int   targ = strat & STRAT_GOAL;
				struct obj *otmp;

				if(!targ) { /* simply wants you to close */
					return(0);
				}

				/* player is standing on it (or has it) */
				if ((u.ux == tx && u.uy == ty) || where == STRAT_PLAYER) {
					/* If we're close enough, pounce */
					if (distu(mtmp->mx, mtmp->my) <= 25) {
						mnexto(mtmp);
					} else {
						/* figure out what direction the player's in */
						dx = sgn(u.ux - mtmp->mx);
						dy = sgn(u.uy - mtmp->my);

						/* since we're not close enough -- use short jumps to change that */
						stx = mtmp->mx + ((rn2(3) + 4)*dx);
						sty = mtmp->my + ((rn2(3) + 3)*dy);
						mnearto(mtmp,stx,sty,TRUE);
					}
					return(0);
				}

				if(where == STRAT_GROUND) {
					if(!MON_AT(tx, ty) || (mtmp->mx == tx && mtmp->my == ty)) {
						/* teleport to it and pick it up */
						rloc_to(mtmp, tx, ty);	/* clean old pos */

						if ((otmp = on_ground(which_arti(targ))) != 0) {
							if (cansee(mtmp->mx, mtmp->my))
							pline("%s picks up %s.",
								Monnam(mtmp),
								(distu(mtmp->mx, mtmp->my) <= 5) ?
								doname(otmp) : distant_name(otmp, doname));
							obj_extract_self(otmp);
							(void) mpickobj(mtmp, otmp);
							return(1);
						} else return(0);
					} else {
						/* a monster is standing on it - cause some trouble */
						if (!rn2(5)) mnexto(mtmp);
						return(0);
					}
				} else { /* a monster has it - 'port beside it. */
					(void) mnearto(mtmp, tx, ty, FALSE);
					return(0);
				}
	    }
	}
	/*NOTREACHED*/
	return(0);
}

void
aggravate()
{
	register struct monst *mtmp;

	for(mtmp = fmon; mtmp; mtmp = mtmp->nmon)
	    if (!DEADMONSTER(mtmp)) {
		mtmp->msleeping = 0;
		if(!mtmp->mcanmove && !rn2(5)) {
			mtmp->mfrozen = 0;
			mtmp->mcanmove = 1;
		}
	    }
}

void
clonewiz()
{
	register struct monst *mtmp2;

	if ((mtmp2 = makemon(&mons[PM_WIZARD_OF_YENDOR],
				u.ux, u.uy, NO_MM_FLAGS)) != 0) {
	    mtmp2->msleeping = mtmp2->mtame = mtmp2->mpeaceful = 0;
	    if (!u.uhave.amulet && rn2(2)) {  /* give clone a fake */
		(void) add_to_minv(mtmp2, mksobj(FAKE_AMULET_OF_YENDOR,
					TRUE, FALSE));
	    }
	    mtmp2->m_ap_type = M_AP_MONSTER;
	    mtmp2->mappearance = wizapp[rn2(SIZE(wizapp))];
	    newsym(mtmp2->mx,mtmp2->my);
	}
}

/* also used by newcham() */
int
pick_nasty()
{
    /* To do?  Possibly should filter for appropriate forms when
       in the elemental planes or surrounded by water or lava. */
    return nasties[rn2(SIZE(nasties))];
}

/* pick a nasty that is less difficult than difcap (the caster's own
   difficulty), so that a caster cannot summon more of itself or anything
   stronger (NetHack 5.0); if none is, the weakest one */
int
pick_nasty_cap(difcap)
int difcap;
{
    int i, n = 0, pick, weakest = nasties[0];

    if (difcap <= 0) return pick_nasty();
    for (i = 0; i < SIZE(nasties); i++) {
	if (monstr[nasties[i]] < monstr[weakest]) weakest = nasties[i];
	if (monstr[nasties[i]] < difcap) n++;
    }
    if (!n) return weakest;
    pick = rn2(n);
    for (i = 0; i < SIZE(nasties); i++)
	if (monstr[nasties[i]] < difcap && pick-- == 0) return nasties[i];
    return weakest;	/* not reached */
}

/* Summoned monsters are remembered (msummoned) so that the summoning spells
   can see how many of them are already about, and stop adding to the pile
   once the level holds too many. */
#define MAX_SUMMONED 12

int
count_summoned()
{
    struct monst *m;
    int n = 0;

    for (m = fmon; m; m = m->nmon)
	if (!DEADMONSTER(m) && m->msummoned) n++;
    return n;
}

boolean
summon_capped()
{
    return (boolean) (count_summoned() >= MAX_SUMMONED);
}

void
mark_summoned(mtmp)
struct monst *mtmp;
{
    if (mtmp) mtmp->msummoned = 1;
}

/* the zombie that a living thing would make, as far as a lich's summoning
   is concerned; NON_PM if there is none */
int
zombie_counterpart(mndx)
int mndx;
{
    struct permonst *ptr = &mons[mndx];

    if (is_undead(ptr) || ptr->mlet == S_LICH) return NON_PM;
    if (mndx == PM_ETTIN) return PM_ETTIN_ZOMBIE;
    if (ptr->mlet == S_KOBOLD) return PM_KOBOLD_ZOMBIE;
    if (is_giant(ptr)) return PM_GIANT_ZOMBIE;
    if (is_gnome(ptr)) return PM_GNOME_ZOMBIE;
    if (is_orc(ptr)) return PM_ORC_ZOMBIE;
    if (is_dwarf(ptr)) return PM_DWARF_ZOMBIE;
    if (is_elf(ptr)) return PM_ELF_ZOMBIE;
    if (is_human(ptr)) return PM_HUMAN_ZOMBIE;
    return NON_PM;
}

/* create some nasty monsters, aligned or neutral with the caster */
/* a null caster defaults to a chaotic caster (e.g. the wizard) */
int
nasty(mcast,centered_on_stairs)
struct monst *mcast;
BOOLEAN_P centered_on_stairs;
{
    register struct monst	*mtmp;
	 struct permonst* mdat;
    register int	i, j, tmp;
    int castalign = (mcast ? mcast->data->maligntyp : -1);
    coord bypos;
    int count=0;

    if(!rn2(10) && Inhell) {
		msummon((struct monst *) 0);	/* summons like WoY */
		count++;
    } else {
		tmp = (u.ulevel > 3) ? u.ulevel/3 : 1; /* just in case -- rph */
		/* if we don't have a casting monster, the nasties appear around you
		 * ...unless we're being called with the 'stairs' flag to block the
		 * adventurer's return with the amulet */
		if (centered_on_stairs && xupstair) {
			bypos.x = xupstair;
			bypos.y = yupstair;
		} else {
			bypos.x = u.ux;
			bypos.y = u.uy;
		}
		for(i = rnd(tmp); i > 0; --i) {
			/* the level is full of summoned monsters already */
			if (summon_capped()) break;
			for(j=0; j<20; j++) {
				int makeindex;

				/* Nothing as difficult as the caster or more, so that
				* arch-liches and Archons do not summon more of
				* themselves (NetHack 5.0).
				*/
				makeindex = pick_nasty_cap(mcast ?
						(int) monstr[mcast->mnum] : 0);
				/* a lich raises the dead: where a nasty has a zombie
				   counterpart, that is what answers the call */
				if (mcast && mcast->data->mlet == S_LICH) {
				    int zi = zombie_counterpart(makeindex);

				    if (zi != NON_PM) makeindex = zi;
				}
				/* do this after picking the monster to place */
				if (mcast &&
					!enexto(&bypos, mcast->mux, mcast->muy, &mons[makeindex]))
					continue;
				/* If this is a demon prince, tend to make more demons */
				if (mcast && is_dprince(mcast->data) && !rn2(2)) {
					mdat = mkclass(S_DEMON,0);
					if (mdat && mcast &&
					    monstr[monsndx(mdat)] >= monstr[mcast->mnum])
					    mdat = (struct permonst *)0;
					mtmp = makemon(mdat ? mdat : &mons[makeindex],bypos.x, bypos.y, MM_ADJACENTOK);
				} else {
					mtmp = makemon(&mons[makeindex], bypos.x, bypos.y, MM_ADJACENTOK);
				}
				if (mtmp != 0) {
					mtmp->msleeping = mtmp->mpeaceful = mtmp->mtame = 0;
					set_malign(mtmp);
				} else /* GENOD? */
					mtmp = makemon((struct permonst *)0,
							bypos.x, bypos.y, MM_ADJACENTOK);
				mark_summoned(mtmp);
				if(mtmp && (mtmp->data->maligntyp == 0 ||
								sgn(mtmp->data->maligntyp) == sgn(castalign)) ) {
					count++;
					break;
				}
			}
		}
		/* the Wizard's harassment has no caster to point at */
		if (!mcast && count) {
			pline("Monsters appear from nowhere!");
			display_nhwindow(WIN_MESSAGE, TRUE);	/* --More-- */
		}
    }
    return count;
}

/*	Let's resurrect the wizard, for some unexpected fun.	*/
void
resurrect()
{
	struct monst *mtmp, **mmtmp;
	long elapsed;
	const char *verb;

	if (!flags.no_of_wizards) {
	    /* make a new Wizard */
	    verb = "kill";
	    mtmp = makemon(&mons[PM_WIZARD_OF_YENDOR], u.ux, u.uy, MM_NOWAIT);
	} else {
	    /* look for a migrating Wizard */
	    verb = "elude";
	    mmtmp = &migrating_mons;
	    while ((mtmp = *mmtmp) != 0) {
		if (mtmp->iswiz &&
			/* if he has the Amulet, he won't bring it to you */
			!mon_has_amulet(mtmp) &&
			(elapsed = monstermoves - mtmp->mlstmv) > 0L) {
		    mon_catchup_elapsed_time(mtmp, elapsed);
		    if (elapsed >= LARGEST_INT) elapsed = LARGEST_INT - 1;
		    elapsed /= 50L;
		    if (mtmp->msleeping && rn2((int)elapsed + 1))
			mtmp->msleeping = 0;
		    if (mtmp->mfrozen == 1) /* would unfreeze on next move */
			mtmp->mfrozen = 0,  mtmp->mcanmove = 1;
		    if (mtmp->mcanmove && !mtmp->msleeping) {
			*mmtmp = mtmp->nmon;
			mon_arrive(mtmp, TRUE);
			/* note: there might be a second Wizard; if so,
			   he'll have to wait til the next resurrection */
			break;
		    }
		}
		mmtmp = &mtmp->nmon;
	    }
	}

	if (mtmp) {
		mtmp->msleeping = mtmp->mtame = mtmp->mpeaceful = 0;
		set_malign(mtmp);
		pline("A voice booms out...");
		verbalize("So thou thought thou couldst %s me, fool.", verb);
	}

}

/*	Here, we make trouble for the poor shmuck who actually	*/
/*	managed to do in the Wizard.				*/
void
intervene()
{
	/* many cases don't apply on the Astral level or Planes */
	int which = Is_astralevel(&u.uz) ? rnd(4) : rn2(8);

	switch (which) {
	    case 0:
	    case 1:	You_feel("vaguely nervous.");
			break;
	    case 2:	if (!Blind)
			    You("notice a %s glow surrounding you.",
				  hcolor(NH_BLACK));
			rndcurse();
			break;
	    case 3:	aggravate();
			break;
	    case 4:	
			(void)nasty((struct monst *)0,FALSE);
			break;
	    case 5:	
			resurrect();
		 case 6:
		 case 7:
			(void)nasty((struct monst*)0,TRUE);
			break;
	}
}

void
wizdead()
{
	flags.no_of_wizards--;
	if (!u.uevent.udemigod) {
		u.uevent.udemigod = TRUE;
		u.udg_cnt = rn1(250, 50);
	}
}

const char * const random_insult[] = {
	"antic",
	"blackguard",
	"caitiff",
	"chucklehead",
	"coistrel",
	"craven",
	"cretin",
	"cur",
	"dastard",
	"demon fodder",
	"dimwit",
	"dolt",
	"fool",
	"footpad",
	"imbecile",
	"knave",
	"maledict",
	"miscreant",
	"niddering",
	"poltroon",
	"rattlepate",
	"reprobate",
	"scapegrace",
	"varlet",
	"villein",	/* (sic.) */
	"wittol",
	"worm",
	"wretch",
};

const char * const random_malediction[] = {
	"Hell shall soon claim thy remains,",
	"I chortle at thee, thou pathetic",
	"Prepare to die, thou",
	"Resistance is useless,",
	"Surrender or die, thou",
	"There shall be no mercy, thou",
	"Thou shalt repent of thy cunning,",
	"Thou art as a flea to me,",
	"Thou art doomed,",
	"Thy fate is sealed,",
	"Verily, thou shalt be one dead"
};

#ifdef XLOGFILE
/*
 * The Wizard remembers how you died before: the last few deaths in the
 * extended logfile (not quits, escapes or ascensions) are his to taunt you
 * with.  The file is read once per game, and only its tail.
 */
#define WIZ_DEATHS	4
#define WIZ_TAIL	8192
static char wiz_deaths[WIZ_DEATHS][BUFSZ];
static int wiz_ndeaths = -1;	/* -1: not read yet */

STATIC_OVL void
read_wiz_deaths()
{
	FILE *f;
	char buf[BUFSZ*2], *p, *q;
	char all[WIZ_DEATHS * 3][BUFSZ];
	long len;
	int n = 0, i;

	wiz_ndeaths = 0;
	if (!(f = fopen_datafile(XLOGFILE, "r", SCOREPREFIX))) return;
	if (fseek(f, 0L, SEEK_END) == 0 && (len = ftell(f)) > WIZ_TAIL)
	    (void) fseek(f, len - WIZ_TAIL, SEEK_SET);
	else
	    (void) fseek(f, 0L, SEEK_SET);
	while (fgets(buf, sizeof buf, f)) {
	    if (strncmp(buf, "version=", 8)) continue;	/* (maybe a cut line) */
	    if (!(p = strstr(buf, "\tdeath="))) continue;
	    p += 7;
	    if ((q = index(p, '\t')) != 0) *q = '\0';
	    if ((q = index(p, '\n')) != 0) *q = '\0';
	    if (!*p || !strncmp(p, "quit", 4) || !strncmp(p, "escaped", 7) ||
		    !strncmp(p, "ascended", 8) || !strncmp(p, "defied", 6) ||
		    !strncmp(p, "left", 4) || !strncmp(p, "(", 1))
		continue;
	    /* every death is kept in a ring of the last few */
	    Strcpy(all[n % (WIZ_DEATHS * 3)], p);
	    all[n % (WIZ_DEATHS * 3)][BUFSZ-1] = '\0';
	    n++;
	}
	(void) fclose(f);
	if (n > WIZ_DEATHS) {
	    for (i = 0; i < WIZ_DEATHS; i++)
		Strcpy(wiz_deaths[i], all[(n - WIZ_DEATHS + i) % (WIZ_DEATHS * 3)]);
	    wiz_ndeaths = WIZ_DEATHS;
	} else {
	    for (i = 0; i < n; i++) Strcpy(wiz_deaths[i], all[i]);
	    wiz_ndeaths = n;
	}
}

/* a taunt that quotes one of your recent deaths, or nothing */
STATIC_OVL boolean
wiz_death_taunt()
{
	char *how, cap[BUFSZ];

	if (wiz_ndeaths < 0) read_wiz_deaths();
	if (wiz_ndeaths <= 0) return FALSE;
	how = wiz_deaths[rn2(wiz_ndeaths)];
	Strcpy(cap, how);
	(void) upstart(cap);
	switch (rn2(4)) {
	    case 0:
		verbalize("Dost thou remember? \"%s\"! It shall be worse this time, %s.",
			  cap,
			  random_insult[rn2(SIZE(random_insult))]);
		break;
	    case 1:
		verbalize("I have read thy obituaries, %s: \"%s\".",
			  random_insult[rn2(SIZE(random_insult))], how);
		break;
	    case 2:
		verbalize("%s, last time. Thou art a poor student of thy own end, %s.",
			  cap, random_insult[rn2(SIZE(random_insult))]);
		break;
	    default:
		verbalize("Thou wert \"%s\" once, %s, and thou shalt be again!",
			  how, random_insult[rn2(SIZE(random_insult))]);
		break;
	}
	return TRUE;
}
#endif /* XLOGFILE */

/* Insult or intimidate the player */
void
cuss(mtmp)
register struct monst	*mtmp;
{
	if (mtmp->iswiz) {
	    if (!rn2(5))  /* typical bad guy action */
		pline("%s laughs fiendishly.", Monnam(mtmp));
#ifdef XLOGFILE
	    else if (!rn2(3) && wiz_death_taunt())
		;	/* he has reminded you how you died */
#endif
	    else
		if (u.uhave.amulet && !rn2(SIZE(random_insult)))
		    verbalize("Relinquish the amulet, %s!",
			  random_insult[rn2(SIZE(random_insult))]);
		else if (u.uhp < 5 && !rn2(2))	/* Panic */
		    verbalize(rn2(2) ?
			  "Even now thy life force ebbs, %s!" :
			  "Savor thy breath, %s, it be thy last!",
			  random_insult[rn2(SIZE(random_insult))]);
		else if (mtmp->mhp < 5 && !rn2(2))	/* Parthian shot */
		    verbalize(rn2(2) ?
			      "I shall return." :
			      "I'll be back.");
		else
		    verbalize("%s %s!",
			  random_malediction[rn2(SIZE(random_malediction))],
			  random_insult[rn2(SIZE(random_insult))]);
	} else if(is_lminion(mtmp)) {
		com_pager(rn2(QTN_ANGELIC - 1 + (Hallucination ? 1 : 0)) +
			      QT_ANGELIC);
	} else {
	    if (!rn2(5))
		pline("%s casts aspersions on your ancestry.", Monnam(mtmp));
	    else
	        com_pager(rn2(QTN_DEMONIC) + QT_DEMONIC);
	}
}

/*
 * The Candelabrum of Invocation is not always in Vlad's tower: when the game
 * begins it is given to Vlad (one time in two), to the gugs' vault (one in
 * twenty) or to one of five demons, picked by when the game began.  It goes
 * into the chosen monster's pack when that monster is created, so a demon who
 * is gated in elsewhere still has it, and there is only ever one copy.
 */
static const int cand_demons[] = {
	PM_DISPATER, PM_BAALZEBUB, PM_GERYON, PM_DEMOGORGON, PM_ASMODEUS
};

int
candelabrum_holder()
{
	if (u.uevent.candholder == 1) return CAND_GUGS;
	if (u.uevent.candholder == 2)
	    return cand_demons[(unsigned long) u.ubirthday % SIZE(cand_demons)];
	return PM_VLAD_THE_IMPALER;
}

/* give the Candelabrum to the monster that is meant to have it; Vlad has it
   unless a demon (or the gugs) took it, and then he has a cursed potion of
   gain level instead (and Lifestealer, his sword, as ever) */
void
candelabrum_stock(mtmp)
struct monst *mtmp;
{
	struct obj *otmp;
	boolean has_cand = FALSE, has_gain = FALSE;
	int mndx = monsndx(mtmp->data);
	int holder = candelabrum_holder();

	if (mndx != PM_VLAD_THE_IMPALER && mndx != holder) return;
	for (otmp = mtmp->minvent; otmp; otmp = otmp->nobj) {
	    if (otmp->otyp == CANDELABRUM_OF_INVOCATION) has_cand = TRUE;
	    if (otmp->otyp == POT_GAIN_LEVEL && otmp->cursed) has_gain = TRUE;
	}
	if (mndx == holder) {
	    if (!has_cand) (void) mongets(mtmp, CANDELABRUM_OF_INVOCATION);
	} else if (!has_gain) {
	    otmp = mksobj(POT_GAIN_LEVEL, TRUE, FALSE);
	    curse(otmp);
	    (void) mpickobj(mtmp, otmp);
	}
}

/* Vlad, no longer in possession of the Candelabrum, tells you who is */
void
vlad_clue(mtmp)
struct monst *mtmp;
{
	int holder = candelabrum_holder();
	char buf[BUFSZ];

	if (holder == PM_VLAD_THE_IMPALER) return;
	if (holder == CAND_GUGS)
	    Strcpy(buf, "Fool!  The Candelabrum is not here.  The gugs carried it off to their city, and they keep it in their vault.");
	else
	    Sprintf(buf, "Fool!  The Candelabrum is not here.  %s took it from me, and keeps it still.",
		    mons[holder].mname);
	if (canspotmon(mtmp))
	    pline("%s snarls: \"%s\"", Monnam(mtmp), buf);
	else
	    You_hear("a voice snarl: \"%s\"", buf);
}

/* the demon who took the Candelabrum leaves his mark in Vlad's tower, and the
   gugs' vault gets it if they have it */
void
place_candelabrum_marks()
{
	s_level *sp = Is_special(&u.uz);
	int holder = candelabrum_holder();
	struct monst *mtmp;

	if (!sp) return;
	/* Vlad and the demons made by a level file got their inventory from the
	   file, not from the code that gives them the Candelabrum */
	for (mtmp = fmon; mtmp; mtmp = mtmp->nmon) candelabrum_stock(mtmp);
	if (!strcmp(sp->proto, "tower1")) {
	    struct obj *throne, *otmp, *fc = (struct obj *) 0;
	    char buf[BUFSZ];
	    int i, ex, ey;
	    static const int ddx[4] = { -1, 1, 0, 0 }, ddy[4] = { 0, 0, 1, -1 };

	    /* the "Court room" layout has a Candelabrum standing in for the
	       real one in one of its closets: it is the real one half the
	       time Vlad has it, and goes away otherwise */
	    if (tower_layout == 3) {
		for (otmp = fobj; otmp; otmp = otmp->nobj)
		    if (otmp->otyp == CANDELABRUM_OF_INVOCATION) { fc = otmp; break; }
		if (fc) {
		    if (holder == PM_VLAD_THE_IMPALER && rn2(2)) {
			for (mtmp = fmon; mtmp; mtmp = mtmp->nmon)
			    if (mtmp->data == &mons[PM_VLAD_THE_IMPALER]) {
				for (otmp = mtmp->minvent; otmp; otmp = otmp->nobj)
				    if (otmp->otyp == CANDELABRUM_OF_INVOCATION) {
					m_useup(mtmp, otmp);
					break;
				    }
				break;
			    }
			fc->spe = 0;
			fc->age = 0L;
			fc->lamplit = FALSE;
			fc->blessed = fc->cursed = FALSE;
		    } else {
			/* (delobj() will not touch the Candelabrum) */
			obj_extract_self(fc);
			obfree(fc, (struct obj *) 0);
		    }
		}
	    }
	    if (holder != PM_VLAD_THE_IMPALER && holder != CAND_GUGS) {
		for (throne = fobj; throne; throne = throne->nobj)
		    if (throne->otyp == FUR_THRONE) {
			Sprintf(buf, "I now hold the Candelabrum, since you're a fool - %s",
				mons[holder].mname);
			/* beside the throne if there is floor there to write
			   on, and on its own square if it stands in a closet */
			ex = throne->ox; ey = throne->oy;
			for (i = 0; i < 4; i++)
			    if (isok(throne->ox + ddx[i], throne->oy + ddy[i]) &&
				ACCESSIBLE(levl[throne->ox + ddx[i]][throne->oy + ddy[i]].typ)) {
				ex = throne->ox + ddx[i];
				ey = throne->oy + ddy[i];
				break;
			    }
			make_engr_at(ex, ey, buf, 0L, BURN);
			return;
		    }
	    }
	} else if (!strcmp(sp->proto, "gugs") && holder == CAND_GUGS) {
	    struct obj *chest, *otmp, *cand;

	    for (chest = fobj; chest; chest = chest->nobj) {
		if (!Is_container(chest)) continue;
		for (otmp = chest->cobj; otmp; otmp = otmp->nobj)
		    if (otmp->oartifact == ART_ELDER_SIGN) {
			cand = mksobj(CANDELABRUM_OF_INVOCATION, TRUE, FALSE);
			cand->spe = 0;
			cand->age = 0L;
			cand->lamplit = FALSE;
			cand->blessed = cand->cursed = FALSE;
			(void) add_to_container(chest, cand);
			return;
		    }
	    }
	}
}

#endif /* OVLB */

/*wizard.c*/


/* ---- Mephistopheles in the Sanctum ---- */

/* the temple, and the ring of fire around it: where he is not found when he
   is outside it */
#define IN_TEMPLE_BOX(x,y) ((x) >= 11 && (x) <= 25 && (y) >= 3 && (y) <= 14)

static struct monst *
find_monster_of(ptr)
struct permonst *ptr;
{
	struct monst *mtmp;

	for (mtmp = fmon; mtmp; mtmp = mtmp->nmon)
	    if (!DEADMONSTER(mtmp) && mtmp->data == ptr) return mtmp;
	return (struct monst *) 0;
}

/* When the Sanctum is made: three times in four Mephistopheles is somewhere
   outside the temple, awake and waiting for you; otherwise he is in it, the
   High Cleric of Moloch is dead and Mephistopheles has the Amulet. */
void
meph_sanctum_setup()
{
	struct monst *meph = find_monster_of(&mons[PM_MEPHISTOPHELES]);
	struct monst *priest = find_monster_of(&mons[PM_HIGH_PRIEST]);
	struct obj *obj, *amulet = (struct obj *) 0;
	int x, y, tries;

	if (!meph) return;
	meph->msleeping = 0;
	meph->mstrategy |= STRAT_WAITFORU;
	if (rn2(4)) {
	    /* outside the temple, in the western half where the temple is */
	    for (tries = 0; tries < 200; tries++) {
		x = rn1(31, 3);
		y = rn1(16, 2);
		if (IN_TEMPLE_BOX(x, y)) continue;
		if (!goodpos(x, y, meph, 0) || levl[x][y].typ != ROOM) continue;
		rloc_to(meph, x, y);
		break;
	    }
	    return;
	}
	/* in the temple, with the Amulet; the High Cleric is dead */
	if (priest) {
	    for (obj = priest->minvent; obj; obj = obj->nobj)
		if (obj->otyp == AMULET_OF_YENDOR) { amulet = obj; break; }
	    if (amulet) {
		obj_extract_self(amulet);
		(void) mpickobj(meph, amulet);
	    }
	    mondead(priest);
	}
}

/* his boast, the first time you come to the Sanctum */
void
meph_boast()
{
	if (u.uevent.mephboast) return;
	if (!find_monster_of(&mons[PM_MEPHISTOPHELES])) return;
	u.uevent.mephboast = 1;
	pline("Mephistopheles' voice booms through the Sanctum:");
	pline("\"Once I seize the Amulet of Yendor, even Asmodeus will have to bow to me!\"");
}

/* Mephistopheles has the Amulet of Yendor: carry it away.  He bamfs to the
   up stairs, and from there he goes up to his fortress and calls every demon
   lord and prince that is left.  Returns TRUE if he used his move. */
boolean
meph_with_amulet(mtmp)
struct monst *mtmp;
{
	int i;
	struct monst *lord;
	struct obj *obj;

	if (!Is_sanctum(&u.uz) || !xupstair) return FALSE;
	if (mtmp->mx == xupstair && mtmp->my == yupstair) {
	    if (canspotmon(mtmp))
		pline("%s climbs the stairs with the Amulet of Yendor!",
		      Monnam(mtmp));
	    else
		You_hear("a roar of triumph from the stairs!");
	    /* every demon lord and prince that is still around is called to his
	       fortress; the ones already killed or genocided stay dead */
	    for (i = LOW_PM; i < NUMMONS; i++) {
		struct permonst *pm = &mons[i];
		unsigned gone;

		if (i == PM_MEPHISTOPHELES) continue;
		if (!(is_dlord(pm) || is_dprince(pm))) continue;
		if (mvitals[i].died || (mvitals[i].mvflags & G_GENOD)) continue;
		if ((lord = find_monster_of(pm)) == 0) {
		    gone = mvitals[i].mvflags & G_EXTINCT;
		    mvitals[i].mvflags &= ~G_EXTINCT;
		    lord = makemon(pm, 0, 0, NO_MM_FLAGS | MM_NOCOUNTBIRTH);
		    mvitals[i].mvflags |= gone | G_EXTINCT;
		}
		if (lord) {
		    lord->mpeaceful = 0;
		    lord->msleeping = 0;
		    lord->mstrategy &= ~STRAT_WAITMASK;
		    migrate_to_level(lord, ledger_no(&mephisto_level),
				     MIGR_RANDOM, (coord *) 0);
		}
	    }
	    migrate_to_level(mtmp, ledger_no(&mephisto_level), MIGR_RANDOM,
			     (coord *) 0);
	    You_hear("a distant, thunderous call: \"To me, lords of Gehennom!\"");
	    return TRUE;
	}
	/* bamf onto the stairs, unless somebody is standing there */
	if (m_at(xupstair, yupstair) || (u.ux == xupstair && u.uy == yupstair))
	    return FALSE;
	if (canspotmon(mtmp))
	    pline("%s bamfs away with the Amulet of Yendor!", Monnam(mtmp));
	rloc_to(mtmp, xupstair, yupstair);
	newsym(xupstair, yupstair);
	return TRUE;
}
