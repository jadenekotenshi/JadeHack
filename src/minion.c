/*	SCCS Id: @(#)minion.c	3.4	2003/01/09	*/
/* Copyright (c) Stichting Mathematisch Centrum, Amsterdam, 1985. */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"
#include "emin.h"
#include "epri.h"

void
msummon(mon)		/* mon summons a monster */
struct monst *mon;
{
	register struct permonst *ptr;
	register int dtype = NON_PM, cnt = 0;
	aligntyp atyp;
	struct monst *mtmp;

	if (mon) {
	    /* Wielded Demonbane prevents demons from gating in others. */
            if (uwep && uwep->oartifact == ART_DEMONBANE && is_demon(mon->data)) {
                pline("%s looks puzzled for a moment.",Monnam(mon));
                return;
            }
	    ptr = mon->data;
	    atyp = (ptr->maligntyp==A_NONE) ? A_NONE : sgn(ptr->maligntyp);
	    if (mon->ispriest || mon->data == &mons[PM_ALIGNED_PRIEST]
		|| mon->data == &mons[PM_ANGEL])
		atyp = EPRI(mon)->shralign;
	} else {
	    ptr = &mons[PM_WIZARD_OF_YENDOR];
	    atyp = (ptr->maligntyp==A_NONE) ? A_NONE : sgn(ptr->maligntyp);
	}
	    
	if (summon_capped()) return;	/* enough have been called already */

	if (ptr == &mons[PM_BAALZEBUB] && !mon->mcan && !rn2(2)) {
	    /* the Lord of the Flies calls up his swarm */
	    int swarm = rn1(4, 3);

	    if (canseemon(mon)) {
		if (Hallucination)
		    pline("Baalzebub has a devil put aside for you!");
		else
		    pline("%s calls, and a droning swarm answers!", Monnam(mon));
	    }
	    while (swarm-- > 0) {
		struct permonst *ip = mkclass(S_ANT, 0);

		if (!ip) break;
		mark_summoned(makemon(ip, u.ux, u.uy, NO_MM_FLAGS));
		if (summon_capped()) break;
	    }
	    return;
	}

	if (is_dprince(ptr) || (ptr == &mons[PM_WIZARD_OF_YENDOR])) {
	    dtype = (!rn2(20)) ? dprince(atyp) :
				 (!rn2(4)) ? dlord(atyp) : ndemon(atyp);
	    cnt = (dtype != NON_PM && !rn2(4) && is_ndemon(&mons[dtype])) ? 2 : 1;
	} else if (is_dlord(ptr)) {
	    dtype = (!rn2(50)) ? dprince(atyp) :
				 (!rn2(20)) ? dlord(atyp) : ndemon(atyp);
	    cnt = (dtype != NON_PM && !rn2(4) && is_ndemon(&mons[dtype])) ? 2 : 1;
	} else if (is_ndemon(ptr)) {
	    dtype = (!rn2(20)) ? dlord(atyp) :
				 (!rn2(6)) ? ndemon(atyp) : monsndx(ptr);
	    cnt = 1;
	} else if (ptr == &mons[PM_MEROZALGHU_CULTIST]) {
	    /* a cultist calls up some random "weird monster" */
	    struct permonst *zp = mkclass(S_ZRUTY, 0);

	    if (!zp) return;
	    dtype = monsndx(zp);
	    cnt = 1;
	    if (canseemon(mon))
		pline("%s chants, and something answers!", Monnam(mon));
	} else if (ptr == &mons[PM_LEMURE]) {
	    /* lemures gate in more lemures, one or two at a time */
	    dtype = PM_LEMURE;
	    cnt = rnd(2);
	    if (mvitals[dtype].mvflags & G_GONE) return;
	} else if (ptr == &mons[PM_MIRALT]) {
	    /* Miralt gates in his own kind */
	    static const int kin[] = { PM_LESSER_MEROZALGHU,
		PM_LESSER_MEROZALGHU_SOLDIER, PM_MEROZALGHU,
		PM_MEROZALGHU_CAPTAIN, PM_MEROZALGHU_WARLOCK, PM_MEROZALGHU_SHAMAN,
		PM_MEROZALGHU_NECROMANCER, PM_MEROZALGHU_CULTIST,
		PM_ACCURSED_MEROZALGHU };
	    dtype = kin[rn2(SIZE(kin))];
	    cnt = rn2(3) ? 1 : 2;
	    if (mvitals[dtype].mvflags & G_GONE) return;
	} else if (is_lminion(mon)) {
	    dtype = (is_lord(ptr) && !rn2(20)) ? llord() :
		     (is_lord(ptr) || !rn2(6)) ? lminion() : monsndx(ptr);
	    cnt = (dtype != NON_PM && !rn2(4) && !is_lord(&mons[dtype])) ? 2 : 1;
	} else if (ptr == &mons[PM_ANGEL]) {
	    /* non-lawful angels can also summon */
	    if (!rn2(6)) {
		switch (atyp) { /* see summon_minion */
		case A_NEUTRAL:
		    dtype = PM_AIR_ELEMENTAL + rn2(4);
		    break;
		case A_CHAOTIC:
		case A_NONE:
		    dtype = ndemon(atyp);
		    break;
		}
	    } else {
		dtype = PM_ANGEL;
	    }
	    cnt = (dtype != NON_PM && !rn2(4) && !is_lord(&mons[dtype])) ? 2 : 1;
	}

	if (dtype == NON_PM) return;

	if (ptr == &mons[PM_BAALZEBUB] && Hallucination && canseemon(mon))
	    pline("Baalzebub has a devil put aside for you!");

	/* sanity checks */
	if (cnt > 1 && (mons[dtype].geno & G_UNIQ)) cnt = 1;
	/*
	 * If this daemon is unique and being re-summoned (the only way we
	 * could get this far with an extinct dtype), try another.
	 */
	if (mvitals[dtype].mvflags & G_GONE) {
	    dtype = ndemon(atyp);
	    if (dtype == NON_PM) return;
	}

	while (cnt > 0) {
	    mtmp = makemon(&mons[dtype], u.ux, u.uy, NO_MM_FLAGS);
	    mark_summoned(mtmp);
	    if (mtmp && (dtype == PM_ANGEL)) {
		/* alignment should match the summoner */
		EPRI(mtmp)->shralign = atyp;
	    }
	    if (mon && mtmp && (is_demon(mon->data) || ptr == &mons[PM_LEMURE]) &&
		canspotmon(mtmp))
		pline("%s gates in %s!", Monnam(mon), a_monnam(mtmp));
	    cnt--;
	}
}

void
summon_minion(alignment, talk)
aligntyp alignment;
boolean talk;
{
    register struct monst *mon;
    int mnum;

    switch ((int)alignment) {
	case A_LAWFUL:
	    mnum = lminion();
	    break;
	case A_NEUTRAL:
	    mnum = PM_AIR_ELEMENTAL + rn2(4);
	    break;
	case A_CHAOTIC:
	case A_NONE:
	    mnum = ndemon(alignment);
	    break;
	default:
	    impossible("unaligned player?");
	    mnum = ndemon(A_NONE);
	    break;
    }
    if (mnum == NON_PM) {
	mon = 0;
    } else if (mons[mnum].pxlth == 0) {
	struct permonst *pm = &mons[mnum];
	mon = makemon(pm, u.ux, u.uy, MM_EMIN);
	if (mon) {
	    mon->isminion = TRUE;
	    EMIN(mon)->min_align = alignment;
	}
    } else if (mnum == PM_ANGEL) {
	mon = makemon(&mons[mnum], u.ux, u.uy, NO_MM_FLAGS);
	if (mon) {
	    mon->isminion = TRUE;
	    EPRI(mon)->shralign = alignment;	/* always A_LAWFUL here */
	}
    } else
	mon = makemon(&mons[mnum], u.ux, u.uy, NO_MM_FLAGS);
    if (mon) {
	if (talk) {
	    if (flags.soundok)
		pline_The("voice of %s booms:", align_gname(alignment));
	    verbalize("Thou shalt pay for thy indiscretion!");
	    if (!Blind)
		pline("%s appears before you.", Amonnam(mon));
	}
	mon->mpeaceful = FALSE;
	/* don't call set_malign(); player was naughty */
    }
}

#define Athome	(Inhell && !mtmp->cham)

int
demon_talk(mtmp)		/* returns 1 if it won't attack. */
register struct monst *mtmp;
{
	long cash, demand, offer;

	if (uwep && (uwep->oartifact == ART_EXCALIBUR ||
		     uwep->oartifact == ART_DEMONBANE ||
		     uwep->oartifact == ART_LANCEA_LONGINI)) {
	    pline("%s looks very angry.", Amonnam(mtmp));
	    mtmp->mpeaceful = mtmp->mtame = 0;
	    set_malign(mtmp);
	    newsym(mtmp->mx, mtmp->my);
	    return 0;
	}

	/* Slight advantage given. */
	if (is_dprince(mtmp->data) && mtmp->minvis) {
	    mtmp->minvis = mtmp->perminvis = 0;
	    if (!Blind) pline("%s appears before you.", Amonnam(mtmp));
	    newsym(mtmp->mx,mtmp->my);
	}
	if (youmonst.data->mlet == S_DEMON) {	/* Won't blackmail their own. */
	    pline("%s says, \"Good hunting, %s.\"",
		  Amonnam(mtmp), flags.female ? "Sister" : "Brother");
	    if (!tele_restrict(mtmp)) (void) rloc(mtmp, FALSE);
	    return(1);
	}

	/* This isn't _that_ much better than the old way, but it removes
	 * the trivial case of people being able to bribe demons with 
	 * 10 gold pieces to bypass him.  You can still carry lots of gold,
	 * of course, but at least now you have to lug it with you. */
	do {
		cash = rnd(15000) + 5000;

		demand = (cash * (rnd(80) + 20 * Athome)) /
			(100 * (1 + (sgn(u.ualign.type) == sgn(mtmp->data->maligntyp))));
	} while (demand < 3000);

	if (
#ifndef GOLDOBJ
			u.ugold == 0
#else
			money_cnt(invent) == 0
#endif
			) {						  /* you have no gold */
	    mtmp->mpeaceful = 0;
	    set_malign(mtmp);
	    return 0;
	} else {
	    /* make sure that the demand is unmeetable if the monster
	       has the Amulet, preventing monster from being satisified
	       and removed from the game (along with said Amulet...) */
	    if (mon_has_amulet(mtmp))
			demand = 
#ifndef GOLDOBJ
				u.ugold
#else
				money_cnt(invent)
#endif
				+ (long)rn1(10000,40);

	    pline("%s demands %ld %s for safe passage.",
		  Amonnam(mtmp), demand, currency(demand));

	    if ((offer = bribe(mtmp)) >= demand) {
		pline("%s vanishes, laughing about cowardly mortals.",
		      Amonnam(mtmp));
                #ifdef LIVELOG
                livelog_printf("bribed %s with %ld %s for safe passage", Amonnam(mtmp), offer, currency(demand));
                #endif
	    } else if (offer > 0L && (long)rnd(40) > (demand - offer)) {
		pline("%s scowls at you menacingly, then vanishes.",
		      Amonnam(mtmp));
                #ifdef LIVELOG
                livelog_printf("bribed %s with %ld %s for safe passage", Amonnam(mtmp), offer, currency(demand));
                #endif
	    } else {
		pline("%s gets angry...", Amonnam(mtmp));
		mtmp->mpeaceful = 0;
		set_malign(mtmp);
		return 0;
	    }
	}
	mongone(mtmp);
	return(1);
}

long
bribe(mtmp)
struct monst *mtmp;
{
	char buf[BUFSZ] = "";
	long offer;
#ifdef GOLDOBJ
	long umoney = money_cnt(invent);
#endif

	getlin("How much will you offer?", buf);
	if (sscanf(buf, "%ld", &offer) != 1) offer = 0L;

	/*Michael Paddon -- fix for negative offer to monster*/
	/*JAR880815 - */
	if (offer < 0L) {
		You("try to shortchange %s, but fumble.",
			mon_nam(mtmp));
		return 0L;
	} else if (offer == 0L) {
		You("refuse.");
		return 0L;
#ifndef GOLDOBJ
	} else if (offer >= u.ugold) {
		You("give %s all your gold.", mon_nam(mtmp));
		offer = u.ugold;
	} else {
		You("give %s %ld %s.", mon_nam(mtmp), offer, currency(offer));
	}
	u.ugold -= offer;
	mtmp->mgold += offer;
#else
	} else if (offer >= umoney) {
		You("give %s all your gold.", mon_nam(mtmp));
		offer = umoney;
	} else {
		You("give %s %ld %s.", mon_nam(mtmp), offer, currency(offer));
	}
	(void) money2mon(mtmp, offer);
#endif
	flags.botl = 1;
	return(offer);
}

int
dprince(atyp)
aligntyp atyp;
{
	int tryct, pm;

	for (tryct = 0; tryct < 20; tryct++) {
	    pm = rn1(PM_DEMOGORGON + 1 - PM_ORCUS, PM_ORCUS);
	    if (!(mvitals[pm].mvflags & G_GONE) &&
		    (atyp == A_NONE || sgn(mons[pm].maligntyp) == sgn(atyp)))
		return(pm);
	}
	return(dlord(atyp));	/* approximate */
}

int
dlord(atyp)
aligntyp atyp;
{
	/*
	 * This code is ridiculous given that there are exactly two demon lords who
	 * could be summoned by this -- Yeenoghu and Juiblex.
	 *
	 * With the Juiblex changes, this means we don't want him to get summoned
	 * by accident anywhere, so all of this code now becomes "Check for Yeeny;
	 * is Yeeny available?  No?  Send in a dingus."
	 *
	int tryct, pm;
	
	for (tryct = 0; tryct < 20; tryct++) {
	    pm = rn1(PM_YEENOGHU + 1 - PM_JUIBLEX, PM_JUIBLEX);
	    if (!(mvitals[pm].mvflags & G_GONE) &&
		    (atyp == A_NONE || sgn(mons[pm].maligntyp) == sgn(atyp)))
		return(pm);
	}

	*/

	/* Yeenoghu, Amdusias and Arioch can be summoned (the other lords are
	   only found in Gehennom); pick one that is still around and of the
	   right alignment */
	{
	    static const int summonable[] = {
		PM_YEENOGHU, PM_AMDUSIAS, PM_ARIOCH
	    };
	    int i, n = 0, pick = NON_PM;

	    for (i = 0; i < SIZE(summonable); i++) {
		int pm = summonable[i];

		if (!(mvitals[pm].mvflags & G_GONE) &&
			(atyp == A_NONE || sgn(mons[pm].maligntyp) == sgn(atyp))
			&& !rn2(++n))
		    pick = pm;
	    }
	    if (pick != NON_PM) return pick;
	}

	return(ndemon(atyp));	/* launch the dingus! */
}

/* create lawful (good) lord */
int
llord()
{
	if (!(mvitals[PM_ARCHON].mvflags & G_GONE))
		return(PM_ARCHON);

	return(lminion());	/* approximate */
}

int
lminion()
{
	int	tryct;
	struct	permonst *ptr;

	for (tryct = 0; tryct < 20; tryct++) {
	    ptr = mkclass(S_ANGEL,0);
	    if (ptr && !is_lord(ptr))
		return(monsndx(ptr));
	}

	return NON_PM;
}

int
ndemon(atyp)
aligntyp atyp;
{
	int	tryct;
	struct	permonst *ptr;

	for (tryct = 0; tryct < 20; tryct++) {
	    ptr = mkclass(S_DEMON, 0);
	    /* mkclass() ignores G_HELL, so keep the Gehennom-only demons
	     * (weredemons, devils, ...) from turning up in the upper dungeon */
	    if (ptr && (ptr->geno & G_HELL) && !Inhell && !In_endgame(&u.uz))
		continue;
	    if (ptr && is_ndemon(ptr) &&
		    (atyp == A_NONE || sgn(ptr->maligntyp) == sgn(atyp)))
		return(monsndx(ptr));
	}

	return NON_PM;
}

/*minion.c*/
