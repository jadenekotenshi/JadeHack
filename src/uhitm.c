/*	SCCS Id: @(#)uhitm.c	3.4	2003/02/18	*/
/* Copyright (c) Stichting Mathematisch Centrum, Amsterdam, 1985. */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"

/* the damage artifact_hit() gives an instant-death blow (see artifact.c) */
#define FATAL_DAMAGE_MODIFIER 200

STATIC_DCL boolean FDECL(known_hitum, (struct monst *,struct obj *,int *,struct attack *,int));
STATIC_DCL void FDECL(steal_it, (struct monst *, struct attack *));
STATIC_DCL boolean FDECL(hitum, (struct monst *,int,struct attack *));
STATIC_DCL boolean FDECL(hmon_hitmon, (struct monst *,struct obj *,int,int));
STATIC_DCL void FDECL(noisy_hit,(struct monst*,struct obj*,int));
#ifdef STEED
STATIC_DCL int FDECL(joust, (struct monst *,struct obj *));
#endif
STATIC_DCL void NDECL(demonpet);
STATIC_DCL boolean FDECL(m_slips_free, (struct monst *mtmp,struct attack *mattk));
STATIC_DCL int FDECL(explum, (struct monst *,struct attack *));
STATIC_DCL void FDECL(start_engulf, (struct monst *));
STATIC_DCL void NDECL(end_engulf);
STATIC_DCL int FDECL(gulpum, (struct monst *,struct attack *));
STATIC_DCL boolean FDECL(hmonas, (struct monst *,int));
STATIC_DCL void FDECL(nohandglow, (struct monst *));
STATIC_DCL boolean FDECL(shade_aware, (struct obj *));

extern boolean notonhead;	/* for long worms */

/* Used to flag attacks caused by Stormbringer's maliciousness. */
static boolean override_confirmation = FALSE;

#define PROJECTILE(obj)	((obj) && is_ammo(obj))

/* modified from hurtarmor() in mhitu.c */
/* This is not static because it is also used for monsters rusting monsters */
void
hurtmarmor(mdef, attk)
struct monst *mdef;
int attk;
{
	int	hurt;
	struct obj *target;

	switch(attk) {
	    /* 0 is burning, which we should never be called with */
	    case AD_RUST: hurt = 1; break;
	    case AD_CORR: hurt = 3; break;
	    default: hurt = 2; break;
	}
	/* What the following code does: it keeps looping until it
	 * finds a target for the rust monster.
	 * Head, feet, etc... not covered by metal, or covered by
	 * rusty metal, are not targets.  However, your body always
	 * is, no matter what covers it.
	 */
	while (1) {
	    switch(rn2(5)) {
	    case 0:
		target = which_armor(mdef, W_ARMH);
		if (!target || !rust_dmg(target, xname(target), hurt, FALSE, mdef))
		    continue;
		break;
	    case 1:
		target = which_armor(mdef, W_ARMC);
		if (target) {
		    (void)rust_dmg(target, xname(target), hurt, TRUE, mdef);
		    break;
		}
		if ((target = which_armor(mdef, W_ARM)) != (struct obj *)0) {
		    (void)rust_dmg(target, xname(target), hurt, TRUE, mdef);
#ifdef TOURIST
		} else if ((target = which_armor(mdef, W_ARMU)) != (struct obj *)0) {
		    (void)rust_dmg(target, xname(target), hurt, TRUE, mdef);
#endif
		}
		break;
	    case 2:
		target = which_armor(mdef, W_ARMS);
		if (!target || !rust_dmg(target, xname(target), hurt, FALSE, mdef))
		    continue;
		break;
	    case 3:
		target = which_armor(mdef, W_ARMG);
		if (!target || !rust_dmg(target, xname(target), hurt, FALSE, mdef))
		    continue;
		break;
	    case 4:
		target = which_armor(mdef, W_ARMF);
		if (!target || !rust_dmg(target, xname(target), hurt, FALSE, mdef))
		    continue;
		break;
	    }
	    break; /* Out of while loop */
	}
}

/* FALSE means it's OK to attack */
boolean
attack_checks(mtmp, wep)
register struct monst *mtmp;
struct obj *wep;	/* uwep for attack(), null for kick_monster() */
{
	char qbuf[QBUFSZ];

	/* if you're close enough to attack, alert any waiting monster */
	end_wait(mtmp);

	if (u.uswallow && mtmp == u.ustuck) return FALSE;

	if (flags.forcefight) {
		/* Do this in the caller, after we checked that the monster
		 * didn't die from the blow.  Reason: putting the 'I' there
		 * causes the hero to forget the square's contents since
		 * both 'I' and remembered contents are stored in .glyph.
		 * If the monster dies immediately from the blow, the 'I' will
		 * not stay there, so the player will have suddenly forgotten
		 * the square's contents for no apparent reason.
		if (!canspotmon(mtmp) &&
		    !glyph_is_invisible(levl[u.ux+u.dx][u.uy+u.dy].glyph))
			map_invisible(u.ux+u.dx, u.uy+u.dy);
		 */
		return FALSE;
	}

	/* Put up an invisible monster marker, but with exceptions for
	 * monsters that hide and monsters you've been warned about.
	 * The former already prints a warning message and
	 * prevents you from hitting the monster just via the hidden monster
	 * code below; if we also did that here, similar behavior would be
	 * happening two turns in a row.  The latter shows a glyph on
	 * the screen, so you know something is there.
	 */
	if (!canspotmon(mtmp) &&
		    !glyph_is_warning(glyph_at(u.ux+u.dx,u.uy+u.dy)) &&
		    !glyph_is_invisible(levl[u.ux+u.dx][u.uy+u.dy].glyph) &&
		    !(!Blind && mtmp->mundetected && hides_under(mtmp->data))) {
		pline("Wait!  There's %s there you can't see!",
			something);
		map_invisible(u.ux+u.dx, u.uy+u.dy);
		/* if it was an invisible mimic, treat it as if we stumbled
		 * onto a visible mimic
		 */
		if(mtmp->m_ap_type && !Protection_from_shape_changers) {
		    if(!u.ustuck && !mtmp->mflee && dmgtype(mtmp->data,AD_STCK))
			u.ustuck = mtmp;
		}
		wakeup(mtmp); /* always necessary; also un-mimics mimics */
		return TRUE;
	}

	if (mtmp->m_ap_type && !Protection_from_shape_changers &&
	   !sensemon(mtmp) &&
	   !glyph_is_warning(glyph_at(u.ux+u.dx,u.uy+u.dy))) {
		/* If a hidden mimic was in a square where a player remembers
		 * some (probably different) unseen monster, the player is in
		 * luck--he attacks it even though it's hidden.
		 */
		if (glyph_is_invisible(levl[mtmp->mx][mtmp->my].glyph)) {
		    seemimic(mtmp);
		    return(FALSE);
		}
		stumble_onto_mimic(mtmp);
		return TRUE;
	}

	if (mtmp->mundetected && !canseemon(mtmp) &&
		!glyph_is_warning(glyph_at(u.ux+u.dx,u.uy+u.dy)) &&
		(hides_under(mtmp->data) || mtmp->data->mlet == S_EEL)) {
	    mtmp->mundetected = mtmp->msleeping = 0;
	    newsym(mtmp->mx, mtmp->my);
	    if (glyph_is_invisible(levl[mtmp->mx][mtmp->my].glyph)) {
		seemimic(mtmp);
		return(FALSE);
	    }
	    if (!(Blind ? Blind_telepat : Unblind_telepat)) {
		struct obj *obj;

		if (Blind || (is_pool(mtmp->mx,mtmp->my) && !Underwater))
		    pline("Wait!  There's a hidden monster there!");
		else if ((obj = level.objects[mtmp->mx][mtmp->my]) != 0)
		    pline("Wait!  There's %s hiding under %s!",
			  an(l_monnam(mtmp)), doname(obj));
		return TRUE;
	    }
	}

	/*
	 * make sure to wake up a monster from the above cases if the
	 * hero can sense that the monster is there.
	 */
	if ((mtmp->mundetected || mtmp->m_ap_type) && sensemon(mtmp)) {
	    mtmp->mundetected = 0;
	    wakeup(mtmp);
	}

	if (flags.confirm && mtmp->mpeaceful
	    && !Confusion && !Hallucination && !Stunned) {
		/* Intelligent chaotic weapons (Stormbringer) want blood */
		if (wep && wep->oartifact == ART_STORMBRINGER) {
			override_confirmation = TRUE;
			return(FALSE);
		}
		if (canspotmon(mtmp)) {
			Sprintf(qbuf, "Really attack %s?", mon_nam(mtmp));
			if (yn(qbuf) != 'y') {
				flags.move = 0;
				return(TRUE);
			}
		}
	}

	return(FALSE);
}

/*
 * It is unchivalrous for a knight to attack the defenseless or from behind.
 */
void
check_caitiff(mtmp)
struct monst *mtmp;
{
	if (Role_if(PM_KNIGHT) && u.ualign.type == A_LAWFUL &&
	    (!mtmp->mcanmove || mtmp->msleeping ||
	     (mtmp->mflee && !mtmp->mavenge))) {
	    You("caitiff!");
		 minor_sin();
	}
}

/* the chance, in percent, that a critical hit with this weapon is a major
   one, by skill: none up to Basic, 10 Skilled, 25 Expert, 50 Master, 75
   Grand Master */
int
crit_double_chance(obj)
struct obj *obj;
{
	int skill = weapon_type(obj);

	if (skill == P_NONE) return 0;
	switch (P_SKILL(skill)) {
	    case P_GRAND_MASTER:	return 75;
	    case P_MASTER:		return 50;
	    case P_EXPERT:		return 25;
	    case P_SKILLED:		return 10;
	    default:			return 0;
	}
}

/* the to-hit bonus of a weapon that does not depend on what it hits: its
   enchantment and its own accuracy */
STATIC_OVL int
weapon_hit_base(otmp)
struct obj *otmp;
{
	int tmp = objects[otmp->otyp].oc_hitbon;

	if (otmp->oclass == WEAPON_CLASS || is_weptool(otmp) ||
	    otmp->oclass == GEM_CLASS)
	    tmp += otmp->spe;
	return tmp;
}

/* Your base to-hit bonus against armor class 0, leaving out whatever
   depends on the circumstances (the target, distance, how burdened you
   are).  A melee blow hits when this plus the target's AC is above a d20
   roll; a thrown or fired missile, when it is at least the roll.  Ranged
   is for the quivered object, or just you when nothing is quivered. */
int
base_to_hit(ranged)
boolean ranged;
{
	int tmp;
	struct obj *obj;

	if (!ranged) {
	    tmp = 1 + (Luck/3) + abon() + u.uhitinc +
		maybe_polyd(youmonst.data->mlevel, (u.ulevel > 20 ? 20 : u.ulevel));
	    if (glove_look(uarmg, "fencing gloves")) tmp += 3;
	    if (Role_if(PM_MONK) && !Upolyd) {
		if (uarm) tmp -= urole.spelarmr;
		else if (!uwep && !wearing_shield()) tmp += (u.ulevel / 3) + 2;
	    }
	    if (!uwep && uarmg) tmp += uarmg->spe;
	    if (!Upolyd) {
		if (uwep) tmp += weapon_hit_base(uwep);
		tmp += weapon_hit_bonus(uwep);
		if (racial_melee_weapon(uwep)) tmp++;
	    }
	    return tmp;
	}

	tmp = -1 + (Luck/2) + u.uhitinc +
		maybe_polyd(youmonst.data->mlevel, u.ulevel);
	if (ACURR(A_DEX) < 4) tmp -= 3;
	else if (ACURR(A_DEX) < 6) tmp -= 2;
	else if (ACURR(A_DEX) < 8) tmp -= 1;
	else if (ACURR(A_DEX) >= 14) tmp += (ACURR(A_DEX) - 14);
	if (glove_look(uarmg, "fencing gloves")) tmp += 3;
	/* adrenaline sharpens you; the exhaustion after it dulls you */
	if (u.uadrenaline > 0) tmp += 4;
	else if (u.uexhaust > 0) tmp -= 3;
	if ((obj = uquiver) == 0) return tmp;
	if (obj->oclass == WEAPON_CLASS || is_weptool(obj) ||
	    obj->oclass == GEM_CLASS) {
	    tmp += weapon_hit_base(obj);
	    if (is_ammo(obj)) {
		if (!uwep || !ammo_and_launcher(obj, uwep)) {
		    tmp -= 4;
		} else {
		    tmp += uwep->spe - greatest_erosion(uwep);
		    tmp += weapon_hit_bonus(uwep);
		    if (racial_launcher_shot(obj, uwep)) tmp++;
		    if (frostbite_shot(obj)) tmp += 5;
		    if (uwep->oartifact == ART_HEARTSEEKER &&
			    objects[obj->otyp].oc_skill == -P_BOW)
			tmp += 5;
		    if (uwep->oartifact == ART_PLAGUE &&
			    objects[obj->otyp].oc_skill == -P_BOW)
			tmp += 5;
		    if ((Race_if(PM_ELF) || Role_if(PM_SAMURAI)) &&
				(!Upolyd || your_race(youmonst.data)) &&
				objects[uwep->otyp].oc_skill == P_BOW) {
			tmp++;
			if (Race_if(PM_ELF) && uwep->otyp == ELVEN_BOW)
			    tmp++;
			else if (Role_if(PM_SAMURAI) && uwep->otyp == YUMI)
			    tmp++;
		    }
		}
	    } else {
		if (obj->otyp == BOOMERANG) tmp += 4;
		else if (throwing_weapon(obj)) tmp += 2;
		else tmp -= 2;
		if (obj->otyp == SICKLE) tmp--;
		tmp += weapon_hit_bonus(obj);
	    }
	}
	return tmp;
}

/* "melee/ranged" THAC0: the roll needed on a d20, counted from the top,
   to hit armor class 0 (lower is better).  With the showthac0=tohit option
   it is instead your total to-hit bonus, 20 minus the THAC0 (higher is
   better), so a THAC0 of 15 is +5. */
void
thac0_text(buf)
char *buf;
{
	int melee = 22 - base_to_hit(FALSE);

	if (iflags.thac0tohit) {
	    if (uquiver)
		Sprintf(buf, "%+d/%+d", 20 - melee, 20 - (21 - base_to_hit(TRUE)));
	    else
		Sprintf(buf, "%+d/-", 20 - melee);
	} else if (uquiver)
	    Sprintf(buf, "%d/%d", melee, 21 - base_to_hit(TRUE));
	else
	    Sprintf(buf, "%d/-", melee);
}

/* the word that goes in front of it on the status line */
const char *
thac0_label()
{
	return iflags.thac0tohit ? "Hit" : "THAC0";
}

/* your total melee damage bonus: strength, rings and gauntlets of power,
   skill (or martial arts) and the enchantment of what you wield */
int
dmgbonus_value()
{
	int bonus = dbon() + u.udaminc + weapon_dam_bonus(uwep);

	if (uwep && (uwep->oclass == WEAPON_CLASS || is_weptool(uwep)))
	    bonus += uwep->spe;
	return bonus;
}

void
dmgbonus_text(buf)
char *buf;
{
	Sprintf(buf, "%+d", dmgbonus_value());
}

/* the level at which showdmg also tells you how hard you hit: the roles
   that fight for a living learn to judge a blow sooner */
int
showdmg_level()
{
	if (Role_if(PM_HEALER)) return 8;
	if (Role_if(PM_BARBARIAN) || Role_if(PM_CAVEMAN) || Role_if(PM_MONK))
	    return 10;
	if (Role_if(PM_VALKYRIE) || Role_if(PM_SAMURAI) || Role_if(PM_KNIGHT))
	    return 12;
	if (Role_if(PM_RANGER) || Role_if(PM_ROGUE) || Role_if(PM_PIRATE) ||
	    Role_if(PM_NINJA))
	    return 14;
	return 18;
}

/* showdmg: after you hit something, "[N dmg]" once you are experienced enough */
void
show_dmg_dealt(n)
int n;
{
	if (iflags.showdmg && n > 0 && u.ulevel >= showdmg_level()) {
	    iflags.last_dmg_dealt = n;
	    pline("[%d dmg]", n);
	}
}

/* showdmg: when something hurts you, "[-N HP]" */
void
show_dmg_taken(n)
int n;
{
	if (iflags.showdmg && n > 0) {
	    iflags.last_dmg_taken = n;
	    pline("[-%d HP]", n);
	}
}

schar
find_roll_to_hit(mtmp)
register struct monst *mtmp;
{
	schar tmp;
	int tmp2,wepskill,twowepskill,useskill;

	tmp = 1 + (Luck/3) + abon() + find_mac(mtmp) + u.uhitinc +
		maybe_polyd(youmonst.data->mlevel, (u.ulevel > 20 ? 20 : u.ulevel));
	/* fencing gloves help you hit */
	if (glove_look(uarmg, "fencing gloves")) tmp += 3;

	check_caitiff(mtmp);

/*	attacking peaceful creatures is bad for the samurai's giri */
	if (Role_if(PM_SAMURAI) && mtmp->mpeaceful &&
	    u.ualign.record > -10) {
	    You("dishonorably attack the innocent!");
		 minor_sin();
	}

/*	Adjust vs. (and possibly modify) monster state.		*/

	if(mtmp->mstun) tmp += 2;
	if(mtmp->mflee) tmp += 2;

	if (mtmp->msleeping) {
		mtmp->msleeping = 0;
		tmp += 2;
	}
	if(!mtmp->mcanmove) {
		tmp += 4;
		if(!rn2(10)) {
			mtmp->mcanmove = 1;
			mtmp->mfrozen = 0;
		}
	}
	if (is_orc(mtmp->data) && maybe_polyd(is_elf(youmonst.data),
			Race_if(PM_ELF)))
	    tmp++;
	if(Role_if(PM_MONK) && !Upolyd) {
	    if (uarm) {
		Your("armor is rather cumbersome...");
		tmp -= urole.spelarmr;
	    } else if (!uwep && !wearing_shield()) {
		tmp += (u.ulevel / 3) + 2;
	    }
	}

	/* gloves' bonus contributes if unarmed */
	if (!uwep && uarmg) {
		tmp += uarmg->spe;
	}

/*	with a lot of luggage, your agility diminishes */
	if ((tmp2 = near_capacity()) != 0) tmp -= (tmp2*2) - 1;
	if (u.utrap) tmp -= 3;
/*	Some monsters have a combination of weapon attacks and non-weapon
 *	attacks.  It is therefore wrong to add hitval to tmp; we must add
 *	it only for the specific attack (in hmonas()).
 */
	if (!Upolyd) {
		tmp += hitval(uwep, mtmp);
		tmp += weapon_hit_bonus(uwep);  /* picks up bare-handed bonuses */
		/* a weapon of your own people's make fits the hand */
		if (racial_melee_weapon(uwep)) tmp++;
	}
	/* Let's make UNSKILLED matter, shall we?  If you're UNSKILLED,
	 * you never get more than an 75% chance to hit anything.
	 * (we'll let the fisticuffs guys slide on this, they've got
	 * a hard enough row to hoe anyway)
	 */
	if (uwep && !u.uswallow) {
		wepskill = P_SKILL(weapon_type(uwep));
		twowepskill = P_SKILL(P_TWO_WEAPON_COMBAT);
		/* use the lesser skill of two-weapon or your primary */
		useskill = (u.twoweap && twowepskill < wepskill) ? twowepskill : wepskill;
		if ((useskill == P_UNSKILLED || useskill == P_ISRESTRICTED) && tmp > 15) {
			tmp = 15;
			if (!rn2(3)) {
				/* there's no 'right way' to swing a cockatrice corpse... */
				if (uwep->oclass != WEAPON_CLASS && !is_weptool(uwep)) {
					You("are having a tough time swinging the %s.",aobjnam(uwep, (char*)0));
				} else {
					You("aren't sure you're doing this the right way...");
				}
			}
		}
	}
	return tmp;
}

/* try to attack; return FALSE if monster evaded */
/* u.dx and u.dy must be set */
/* an automatic shield bash, tacked onto a melee attack (never with F,
   never with bracers) */
STATIC_OVL void
shield_bash(mtmp)
struct monst *mtmp;
{
	int sk, chance, dmg;
	boolean small;

	if (!wearing_shield() || flags.forcefight || mtmp->mhp < 1) return;
	sk = P_SKILL(P_SHIELD);
	if (sk < P_BASIC) return;
	chance = (sk >= P_EXPERT) ? 4 : (sk >= P_SKILLED) ? 6 : 8;
	if (rn2(chance)) return;

	small = (uarms->otyp == SMALL_SHIELD || uarms->otyp == ELVEN_SHIELD);
	dmg = small ? rnd(3) + 1 : rnd(6) + 2;
	if (sk >= P_EXPERT) dmg += rnd(4);
	if (uarms->spe > 0) dmg += uarms->spe;
	You("bash %s with your %s!", mon_nam(mtmp), xname(uarms));
	if (objects[uarms->otyp].oc_material == SILVER && hates_silver(mtmp->data)) {
	    dmg += d(2,6);
	    pline("%s %s on %s!", The(xname(uarms)), "sears", mon_nam(mtmp));
	}
	if (uarms->blessed && hates_blessed(mtmp->data))
	    dmg += rnd(4);
	if (!rn2(4)) {
	    switch (uarms->otyp) {
	    case FLAME_SHIELD:
		if (!resists_fire(mtmp)) dmg += rnd(6);
		break;
	    case ICE_SHIELD:
		if (!resists_cold(mtmp)) dmg += rnd(6);
		break;
	    case LIGHTNING_SHIELD:
		if (!resists_elec(mtmp)) dmg += rnd(6);
		break;
	    default: break;
	    }
	}
	use_skill(P_SHIELD, 1);
	wakeup(mtmp);
	mtmp->mhp -= dmg;
	if (mtmp->mhp < 1) {
	    killed(mtmp);
	    return;
	}
	if (sk >= P_EXPERT && !rn2(10) && !mtmp->mstun) {
	    mtmp->mstun = 1;
	    pline("%s is stunned!", Monnam(mtmp));
	}
	/* Aegis: the Gorgon's head may terrify what it bashes */
	if (uarms && uarms->oartifact == ART_AEGIS && mtmp->mhp > 0 &&
		!rn2(3)) {
	    if (canseemon(mtmp))
		pline("%s is terrified by the Gorgon's head!", Monnam(mtmp));
	    monflee(mtmp, rnd(10) + 5, TRUE, FALSE);
	}
}

boolean
attack(mtmp)
register struct monst *mtmp;
{
	schar tmp;
	register struct permonst *mdat = mtmp->data;

	/* This section of code provides protection against accidentally
	 * hitting peaceful (like '@') and tame (like 'd') monsters.
	 * Protection is provided as long as player is not: blind, confused,
	 * hallucinating or stunned.
	 * changes by wwp 5/16/85
	 * More changes 12/90, -dkh-. if its tame and safepet, (and protected
	 * 07/92) then we assume that you're not trying to attack. Instead,
	 * you'll usually just swap places if this is a movement command
	 */
	/* Intelligent chaotic weapons (Stormbringer) want blood */
	if (is_safepet(mtmp) && !flags.forcefight) {
	    if (!uwep || uwep->oartifact != ART_STORMBRINGER) {
		/* there are some additional considerations: this won't work
		 * if in a shop or Punished or you miss a random roll or
		 * if you can walk thru walls and your pet cannot (KAA) or
		 * if your pet is a long worm (unless someone does better).
		 * there's also a chance of displacing a "frozen" monster.
		 * sleeping monsters might magically walk in their sleep.
		 */
		boolean foo = (Punished || !rn2(7) || is_longworm(mtmp->data)),
			inshop = FALSE;
		char *p;

		for (p = in_rooms(mtmp->mx, mtmp->my, SHOPBASE); *p; p++)
		    if (tended_shop(&rooms[*p - ROOMOFFSET])) {
			inshop = TRUE;
			break;
		    }

		if (inshop || foo ||
			(IS_ROCK(levl[u.ux][u.uy].typ) &&
					!passes_walls(mtmp->data))) {
		    char buf[BUFSZ];

		    monflee(mtmp, rnd(6), FALSE, FALSE);
		    Strcpy(buf, y_monnam(mtmp));
		    buf[0] = highc(buf[0]);
		    You("stop.  %s is in the way!", buf);
		    return(TRUE);
		} else if (mtmp->mfrozen || mtmp->msleeping || (!mtmp->mcanmove)
				|| (mtmp->data->mmove == 0 && rn2(6))) {
		    pline("%s doesn't seem to move!", Monnam(mtmp));
		    return(TRUE);
		} else return(FALSE);
	    }
	}

	/* possibly set in attack_checks;
	   examined in known_hitum, called via hitum or hmonas below */
	override_confirmation = FALSE;
	if (attack_checks(mtmp, uwep)) return(TRUE);

	if (Upolyd) {
		/* certain "pacifist" monsters don't attack */
		if(noattacks(youmonst.data)) {
			You("have no way to attack monsters physically.");
			end_wait(mtmp);
			goto atk_done;
		}
	}

	if(check_capacity("You cannot fight while so heavily loaded."))
	    goto atk_done;

	if (u.twoweap && !can_twoweapon())
		untwoweapon();

	if(unweapon) {
	    unweapon = FALSE;
	    if(flags.verbose) {
		if(uwep)
		    You("begin bashing monsters with your %s.",
			aobjnam(uwep, (char *)0));
		else if (!cantwield(youmonst.data))
		    You("begin %sing monsters with your %s %s.",
			Role_if(PM_MONK) ? "strik" : "bash",
			uarmg ? "gloved" : "bare",	/* Del Lamb */
			makeplural(body_part(HAND)));
	    }
	}
	exercise(A_STR, TRUE);		/* you're exercising muscles */
	/* andrew@orca: prevent unlimited pick-axe attacks */
	u_wipe_engr(3);
	torment_act();

	/* Is the "it died" check actually correct? */
	if(mdat->mlet == S_LEPRECHAUN && !mtmp->mfrozen && !mtmp->msleeping &&
	   !mtmp->mconf && mtmp->mcansee && !rn2(7) &&
	   (m_move(mtmp, 0) == 2 ||			    /* it died */
	   mtmp->mx != u.ux+u.dx || mtmp->my != u.uy+u.dy)) /* it moved */
		return(FALSE);

	tmp = find_roll_to_hit(mtmp);
	if (Upolyd)
		(void) hmonas(mtmp, tmp);
	else
		(void) hitum(mtmp, tmp, youmonst.data->mattk);
	if (!Upolyd && mtmp->mhp > 0) shield_bash(mtmp);
	end_wait(mtmp);

atk_done:
	/* see comment in attack_checks() */
	/* we only need to check for this if we did an attack_checks()
	 * and it returned 0 (it's okay to attack), and the monster didn't
	 * evade.
	 */
	if (flags.forcefight && mtmp->mhp > 0 && !canspotmon(mtmp) &&
	    !glyph_is_invisible(levl[u.ux+u.dx][u.uy+u.dy].glyph) &&
	    !(u.uswallow && mtmp == u.ustuck))
		map_invisible(u.ux+u.dx, u.uy+u.dy);

	return(TRUE);
}

STATIC_OVL boolean
known_hitum(mon, weapon, mhit, uattk, dieroll)	/* returns TRUE if monster still lives */
register struct monst *mon;
struct obj *weapon;
register int *mhit;
struct attack *uattk;
int dieroll;
{
	register boolean malive = TRUE;

	if (override_confirmation) {
	    /* this may need to be generalized if weapons other than
	       Stormbringer acquire similar anti-social behavior... */
	    if (flags.verbose) Your("bloodthirsty blade attacks!");
	}

	if(!*mhit) {
	    missum(mon, uattk);
	} else {
	    int oldhp = mon->mhp,
		x = u.ux + u.dx, y = u.uy + u.dy;
	    long oldweaphit = u.uconduct.weaphit;

	    /* KMH, conduct */
	    if (weapon && (weapon->oclass == WEAPON_CLASS || is_weptool(weapon)))
		u.uconduct.weaphit++;

	    /* we hit the monster; be careful: it might die or
	       be knocked into a different location */
	    notonhead = (mon->mx != x || mon->my != y);
	    malive = hmon(mon, weapon, 0, dieroll);
	    if (malive) {
		/* monster still alive */
		if(!rn2(25) && mon->mhp < mon->mhpmax/2
			    && !(u.uswallow && mon == u.ustuck)) {
		    /* maybe should regurgitate if swallowed? */
		    if(!rn2(3)) {
			monflee(mon, rnd(100), FALSE, TRUE);
		    } else monflee(mon, 0, FALSE, TRUE);

		    if(u.ustuck == mon && !u.uswallow && !sticks(youmonst.data))
			u.ustuck = 0;
		}
		/* Vorpal Blade hit converted to miss */
		/* could be headless monster or worm tail */
		if (mon->mhp == oldhp) {
		    *mhit = 0;
		    /* a miss does not break conduct */
		    u.uconduct.weaphit = oldweaphit;
		}
		if (mon->wormno && *mhit)
		    cutworm(mon, x, y, uwep);
	    }
	}
	return(malive);
}

/* Bare-handed or martial arts fighter without a shield, with enough skill,
 * sometimes gets a second attack (NetHack 5.0).  Chance per attack:
 *   unskilled/basic 0%, skilled 20%, expert 40%, master 60%, grand master 80% */
STATIC_OVL boolean
double_punch()
{
	int skl_lvl = P_SKILL(P_BARE_HANDED_COMBAT);

	if (!uwep && !wearing_shield() && skl_lvl > P_BASIC)
	    return (boolean) ((skl_lvl - P_BASIC) > rn2(5));
	return FALSE;
}


STATIC_OVL boolean
hitum(mon, tmp, uattk)		/* returns TRUE if monster still lives */
struct monst *mon;
int tmp;
struct attack *uattk;
{
	boolean malive;
        int dieroll = rnd(20);
	int mhit = (tmp > dieroll || u.uswallow);
	int x = u.ux + u.dx, y = u.uy + u.dy;

	if(tmp > dieroll) exercise(A_DEX, TRUE);
	malive = known_hitum(mon, uwep, &mhit, uattk, dieroll);
	(void) passive(mon, mhit, malive, AT_WEAP);

        /* second attack for two-weapon combat; won't occur if Stormbringer
           overrode confirmation (assumes Stormbringer is primary weapon)
           or if the monster was killed or knocked to different location */
        if (u.twoweap && !override_confirmation && malive && m_at(x, y) == mon) {
            dieroll = rnd(20);
            mhit = (tmp > dieroll || u.uswallow);
            malive = known_hitum(mon, uswapwep, &mhit, uattk, dieroll);
            /* second passive counter-attack only occurs if second attack hits */
            if (mhit)
                (void) passive(mon, mhit, malive, AT_WEAP);
        } else if (!u.twoweap && malive && m_at(x, y) == mon && double_punch()) {
            /* second punch or kick */
            dieroll = rnd(20);
            mhit = (tmp > dieroll || u.uswallow);
            malive = known_hitum(mon, (struct obj *)0, &mhit, uattk, dieroll);
            if (mhit)
                (void) passive(mon, mhit, malive, AT_WEAP);
        }
	return(malive);
}

boolean			/* general "damage monster" routine */
hmon(mon, obj, thrown, dieroll)		/* return TRUE if mon still alive */
struct monst *mon;
struct obj *obj;
int thrown;
int dieroll;
{
	boolean result, anger_guards;

	anger_guards = (mon->mpeaceful &&
			    (mon->ispriest || mon->isshk ||
			     mon->data == &mons[PM_WATCHMAN] ||
			     mon->data == &mons[PM_WATCH_CAPTAIN]));

	/* check to see if what we're doing would wake up nearby critters */
	noisy_hit(mon,obj,thrown);

	/* go ahead and 'hit' the monster */
	result = hmon_hitmon(mon, obj, thrown, dieroll);

	if (mon->ispriest && !rn2(2)) ghod_hitsu(mon);
	if (anger_guards) (void)angry_guards(!flags.soundok);

	return result;
}

/* guts of hmon() */
STATIC_OVL boolean
hmon_hitmon(mon, obj, thrown, dieroll)
struct monst *mon;
struct obj *obj;
int thrown;
int dieroll;
{
	int tmp;
	struct permonst *mdat = mon->data;
	int barehand_silver_rings = 0;
	/* The basic reason we need all these booleans is that we don't want
	 * a "hit" message when a monster dies, so we have to know how much
	 * damage it did _before_ outputting a hit message, but any messages
	 * associated with the damage don't come out until _after_ outputting
	 * a hit message.
	 */
	boolean hittxt = FALSE, destroyed = FALSE, already_killed = FALSE;
	boolean get_dmg_bonus = TRUE;
	boolean shockmsg = FALSE, shockdone = FALSE;
	boolean ispoisoned = FALSE, needpoismsg = FALSE, poiskilled = FALSE;
	boolean silvermsg = FALSE, silverobj = FALSE;
	boolean valid_weapon_attack = FALSE;
	boolean unarmed = !uwep && !uarm && !wearing_shield();
	boolean bigpunch = (uarmg && uarmg->otyp == GAUNTLETS_OF_FORCE);
	/* the spell of true strike: this melee hit strikes a weakness */
	boolean tstrike = (u.uevent.truestrike && !thrown);
	boolean artfatal = FALSE;
#ifdef STEED
	int jousting = 0;
	int joustdmg;
#endif
	int wtype;
	struct obj *monwep;
	char yourbuf[BUFSZ];
	char unconventional[BUFSZ];	/* substituted for word "attack" in msg */
	char saved_oname[BUFSZ];

	unconventional[0] = '\0';
	saved_oname[0] = '\0';

	wakeup(mon);
	if(!obj) {	/* attack with bare hands */
	    if (mdat == &mons[PM_SHADE])
		tmp = 0;
	    else if (martial_bonus())
		tmp = rnd(4);	/* bonus for martial arts */
	    else
		tmp = rnd(2);
		 valid_weapon_attack = TRUE;	/* remove dorky 1 = d1 and no bonuses */
	    /* blessed gloves give bonuses when fighting 'bare-handed' */
	    if (uarmg && uarmg->blessed && hates_blessed(mdat))
		tmp += rnd(4);
		 /* fighting with fists will get the gloves' bonus... */
		 if (uarmg) {
			 tmp += uarmg->spe;
		 }
	    /* So do silver rings.  Note: rings are worn under gloves, so you
	     * don't get both bonuses.
	     */
	    if (!uarmg) {
		if (uleft && objects[uleft->otyp].oc_material == SILVER)
		    barehand_silver_rings++;
		if (uright && objects[uright->otyp].oc_material == SILVER)
		    barehand_silver_rings++;
		if (barehand_silver_rings && hates_silver(mdat)) {
		    tmp += d(2,6);
		    silvermsg = TRUE;
		}
	    }
	} else {
	    Strcpy(saved_oname, cxname(obj));
	    if(obj->oclass == WEAPON_CLASS || is_weptool(obj) ||
	       obj->oclass == GEM_CLASS) {

		/* is it not a melee weapon? */
		if (/* if you strike with a bow... */
		    is_launcher(obj) ||
		    /* or strike with a missile in your hand... */
		    (!thrown && (is_missile(obj) || is_ammo(obj))) ||
		    /* or use a pole at short range and not mounted... */
		    (!thrown &&
#ifdef STEED
		     !u.usteed &&
#endif
		     is_pole(obj)) ||
		    /* or throw a missile without the proper bow... */
		    (is_ammo(obj) && !ammo_and_launcher(obj, uwep))) {
		    /* then do only 1-2 points of damage */
		    if (mdat == &mons[PM_SHADE] && obj->otyp != SILVER_ARROW &&
			obj->otyp != SILVER_CROSSBOW_BOLT)
			tmp = 0;
		    else
			tmp = rnd(2);
		    /* silver ammo still hurts silver-haters (NetHack 3.6.0 fix) */
		    if (objects[obj->otyp].oc_material == SILVER &&
			    hates_silver(mdat)) {
			silvermsg = silverobj = TRUE;
			tmp += tmp ? d(2,6) : rnd(6);
		    }
		    if (!thrown && obj == uwep && obj->otyp == BOOMERANG &&
			    rnl(4) == 4-1) {
			boolean more_than_1 = (obj->quan > 1L);

			pline("As you hit %s, %s%s %s breaks into splinters.",
			      mon_nam(mon), more_than_1 ? "one of " : "",
			      shk_your(yourbuf, obj), xname(obj));
			if (!more_than_1) uwepgone();	/* set unweapon */
			useup(obj);
			if (!more_than_1) obj = (struct obj *) 0;
			hittxt = TRUE;
			if (mdat != &mons[PM_SHADE])
			    tmp++;
		    }
		} else {
		    /* a natural 20 is a critical hit: the weapon's damage dice
		       (and an artifact's) are rolled once, at their maximum;
		       enchantment, blessed and silver damage are as usual */
		    crit_hit = FALSE;
		    if (dieroll == 20 && (obj->oclass == WEAPON_CLASS ||
					  is_weptool(obj))) {
			crit_maxdice = TRUE;
			crit_hit = (dmgval_dice(obj, mon) > 0);
			crit_maxdice = FALSE;
		    }
		    /* with skill, a critical hit may be a major one, which
		       counts the weapon's dice yet one more time */
		    crit_double = (crit_hit &&
				   rn2(100) < crit_double_chance(obj));
		    crit_maxdice = crit_hit;
		    tmp = dmgval(obj, mon);
		    crit_maxdice = FALSE;
		    if (crit_double && tmp <= 0) crit_double = FALSE;
		    /* an atlatl adds its enchantment to the damage */
		    if (thrown && atlatl_shot(obj) && uwep->spe > 0)
			tmp += uwep->spe;
		    /* a minimal hit doesn't exercise proficiency */
		    valid_weapon_attack = (tmp > 1);
		    if (crit_hit) {
			if (mdat == &mons[PM_RABITE] ||
			    mdat == &mons[PM_SILKTAIL] ||
			    mdat == &mons[PM_STINKBITE])
			    pline("%s gets whacked!", Monnam(mon));
			else if (crit_double)
			    You("land a devastating critical hit on %s!",
				mon_nam(mon));
			else
			    You("critically hit %s!", mon_nam(mon));
			crit_double = FALSE;
			hittxt = TRUE;
		    }
		    /* pirates and ninjas: a lesser backstab with a blade
		       against a fleeing or helpless monster */
		    if (valid_weapon_attack && !thrown && !Upolyd &&
			(Role_if(PM_PIRATE) || Role_if(PM_NINJA)) &&
			(mon->mflee || mon->msleeping || !mon->mcanmove ||
			 mon->mfrozen) &&
			((wtype = weapon_type(obj)) == P_DAGGER ||
			 wtype == P_SHORT_SWORD ||
			 wtype == P_LONG_SWORD || wtype == P_CURVED_SWORD) &&
			rn2(2)) {
			int sl = u.ulevel;

			You("sneak attack %s!", mon_nam(mon));
			tmp += (sl >= 30) ? d(2,10) : (sl >= 21) ? d(2,8) :
			       (sl >= 17) ? rnd(12) : (sl >= 13) ? rnd(10) :
			       (sl >= 9) ? rnd(8) : (sl >= 5) ? rnd(6) : rnd(4);
			hittxt = TRUE;
		    }
		    if (!valid_weapon_attack || mon == u.ustuck) {
			;	/* no special bonuses */
		    } else if (mon->mflee && Role_if(PM_ROGUE) && 
								!Upolyd && !thrown) {
				 /* Rogues get the backstab bonus for fleeing monsters...
				  * at least if they're in _melee_ :P  (with either
				  * weapon when fighting with two) */
				You("strike %s from behind!", mon_nam(mon));
				tmp += rnd(u.ulevel);
				hittxt = TRUE;
		    } else if (dieroll == 2 && obj == uwep && !u.twoweap &&
			  obj->oclass == WEAPON_CLASS &&
			  (bimanual(obj) ||
			    (Role_if(PM_SAMURAI) && obj->otyp == KATANA && !uarms)) &&
			  ((wtype = uwep_skill_type()) != P_NONE &&
			    P_SKILL(wtype) >= P_SKILLED) &&
			  ((monwep = MON_WEP(mon)) != 0 &&
			   !is_flimsy(monwep) &&
			   !obj_resists(monwep,
				 50 + 15 * greatest_erosion(obj), 100))) {
			/*
			 * 2.5% chance of shattering defender's weapon when
			 * using a two-handed weapon; less if uwep is rusted.
			 * [dieroll == 2 is most successful non-beheading or
			 * -bisecting hit, in case of special artifact damage;
			 * the percentage chance is (1/20)*(50/100).]
			 */
			setmnotwielded(mon,monwep);
			MON_NOWEP(mon);
			mon->weapon_check = NEED_WEAPON;
			pline("%s %s %s from the force of your blow!",
			      s_suffix(Monnam(mon)), xname(monwep),
			      otense(monwep, "shatter"));
			m_useup(mon, monwep);
			/* If someone just shattered MY weapon, I'd flee! */
			if (rn2(4)) {
			    monflee(mon, d(2,3), TRUE, TRUE);
			}
			hittxt = TRUE;
		    }

		    if (obj->oartifact || /* special case for rocks fired from giantslayer */
					((obj->oclass == GEM_CLASS) && uwep && uwep->oartifact == ART_GIANTSLAYER)) {
			boolean arthit;

			/* a true strike always springs the instant-death
			   blows of Ichigeki, the Vorpal Blade and the Katana
			   of Masamune */
			true_strike_hit = tstrike;
			arthit = artifact_hit(&youmonst, mon, obj, &tmp, dieroll);
			true_strike_hit = FALSE;
			/* the instant-death blows leave nothing to quadruple */
			if (arthit && tmp >= 2 * mon->mhp + FATAL_DAMAGE_MODIFIER)
			    artfatal = TRUE;
			if (arthit) {
			    if(mon->mhp <= 0) { /* artifact killed monster */
				if (tstrike) u.uevent.truestrike = 0;
				return FALSE;
			    }
			    if (tmp == 0) return TRUE;
			    hittxt = TRUE;
			}
		    }
		    if (obj->oprops) oprop_hit(&youmonst, mon, obj, &tmp);
		    if ((objects[obj->otyp].oc_material == SILVER ||
				heartseeker_shot(obj))
				&& hates_silver(mdat)) {
			silvermsg = TRUE; silverobj = TRUE;
		    }
#ifdef STEED
		    if (u.usteed && !thrown && tmp > 0 &&
			    weapon_type(obj) == P_LANCE && mon != u.ustuck) {
			jousting = joust(mon, obj);
			/* exercise skill even for minimal damage hits */
			if (jousting) valid_weapon_attack = TRUE;
		    }
#endif
		    if (thrown && (is_ammo(obj) || is_missile(obj))) {
			if (ammo_and_launcher(obj, uwep)) {
			    /* Elves and Samurai do extra damage using
			     * their bows&arrows; they're highly trained.
			     */
			    if (Role_if(PM_SAMURAI) &&
				obj->otyp == YA && uwep->otyp == YUMI)
				tmp++;
			    else if (Race_if(PM_ELF) &&
				     obj->otyp == ELVEN_ARROW &&
				     uwep->otyp == ELVEN_BOW)
				tmp++;
			    /* orcs, gnomes and dwarves with their own kit */
			    if (racial_launcher_shot(obj, uwep))
				tmp++;
			}
			if((obj->opoisoned && is_poisonable(obj)) ||
			   obj->oartifact == ART_GRIMTOOTH)
			    ispoisoned = TRUE;
		    }
		}
	    } else if(obj->oclass == POTION_CLASS) {
		if (obj->quan > 1L)
		    obj = splitobj(obj, 1L);
		else
		    setuwep((struct obj *)0);
		freeinv(obj);
		potionhit(mon, obj, TRUE);
		if (mon->mhp <= 0) return FALSE;	/* killed */
		hittxt = TRUE;
		/* in case potion effect causes transformation */
		mdat = mon->data;
		tmp = (mdat == &mons[PM_SHADE]) ? 0 : 1;
	    } else {
		if (mdat == &mons[PM_SHADE] && !shade_aware(obj)) {
		    tmp = 0;
		    Strcpy(unconventional, cxname(obj));
		} else {
		    switch(obj->otyp) {
		    case BOULDER:		/* 1d20 */
		    case HEAVY_IRON_BALL:	/* 1d25 */
		    case IRON_CHAIN:		/* 1d4+1 */
			tmp = dmgval(obj, mon);
			break;
		    case MIRROR:
			if (breaktest(obj)) {
			    You("break %s mirror.  That's bad luck!",
				shk_your(yourbuf, obj));
			    change_luck(-2);
			    useup(obj);
			    obj = (struct obj *) 0;
			    unarmed = FALSE;	/* avoid obj==0 confusion */
			    get_dmg_bonus = FALSE;
			    hittxt = TRUE;
			}
			tmp = 1;
			break;
#ifdef TOURIST
		    case EXPENSIVE_CAMERA:
			You("succeed in destroying %s camera.  Congratulations!",
			        shk_your(yourbuf, obj));
			(void) camera_demon(obj, u.ux,u.uy);
			useup(obj);
			return(TRUE);
			/*NOTREACHED*/
			break;
#endif
		    case CORPSE:		/* fixed by polder@cs.vu.nl */
			if (touch_petrifies(&mons[obj->corpsenm])) {
			    static const char withwhat[] = "corpse";
			    tmp = 1;
			    hittxt = TRUE;
			    You("hit %s with %s %s.", mon_nam(mon),
				obj->dknown ? the(mons[obj->corpsenm].mname) :
				an(mons[obj->corpsenm].mname),
				(obj->quan > 1) ? makeplural(withwhat) : withwhat);
			    if (!munstone(mon, TRUE))
				minstapetrify(mon, TRUE);
			    if (resists_ston(mon)) break;
			    /* note: hp may be <= 0 even if munstoned==TRUE */
			    return (boolean) (mon->mhp > 0);
#if 0
			} else if (touch_petrifies(mdat)) {
			    /* maybe turn the corpse into a statue? */
#endif
			}
			tmp = (obj->corpsenm >= LOW_PM ?
					mons[obj->corpsenm].msize : 0) + 1;
			/* the corpse of a gazer of fire, ice or lightning is still
			   dangerous to touch */
			if (obj->corpsenm >= LOW_PM) {
			    const char *burn = (char *)0;
			    int elem_dmg = d(2, 4);

			    if (obj->corpsenm == PM_PYROLISK) {
				if (!resists_fire(mon)) burn = "scorched";
			    } else if (!strcmp(mons[obj->corpsenm].mname, "cryolisk")) {
				if (!resists_cold(mon)) burn = "frozen";
			    } else if (!strcmp(mons[obj->corpsenm].mname, "electrolisk")) {
				if (!resists_elec(mon)) burn = "shocked";
			    }
			    if (burn) {
				tmp += elem_dmg;
				if (canseemon(mon))
				    pline("%s is %s by the corpse!", Monnam(mon), burn);
			    }
			}
			break;
		    case ORANGE:
		    case GRAPEFRUIT:
			if (thrown) {
			    pline("Splork!");
			    hittxt = TRUE;
			}
			tmp = 1;		/* nominal physical damage */
			get_dmg_bonus = FALSE;
			break;
		    case EGG:
		      {
#define useup_eggs(o)	{ if (thrown) obfree(o,(struct obj *)0); \
			  else useupall(o); \
			  o = (struct obj *)0; }	/* now gone */
			long cnt = obj->quan;

			tmp = 1;		/* nominal physical damage */
			get_dmg_bonus = FALSE;
			hittxt = TRUE;		/* message always given */
			/* egg is always either used up or transformed, so next
			   hand-to-hand attack should yield a "bashing" mesg */
			if (obj == uwep) unweapon = TRUE;
			if (obj->spe && obj->corpsenm >= LOW_PM) {
			    if (obj->quan < 5)
				change_luck((schar) -(obj->quan));
			    else
				change_luck(-5);
			}

			if (touch_petrifies(&mons[obj->corpsenm])) {
			    /*learn_egg_type(obj->corpsenm);*/
			    pline("Splat! You hit %s with %s %s egg%s!",
				mon_nam(mon),
				obj->known ? "the" : cnt > 1L ? "some" : "a",
				obj->known ? mons[obj->corpsenm].mname : "petrifying",
				plur(cnt));
			    obj->known = 1;	/* (not much point...) */
			    useup_eggs(obj);
			    if (!munstone(mon, TRUE))
					minstapetrify(mon, TRUE);
			    if (resists_ston(mon)) break;
				return (boolean) (mon->mhp > 0);
			} else {	/* ordinary egg(s) */
				struct monst* montmp;
			    const char *eggp =
				     (obj->corpsenm != NON_PM && obj->known) ?
					      the(mons[obj->corpsenm].mname) :
					      (cnt > 1L) ? "some" : "an";
			    You("hit %s with %s egg%s.", mon_nam(mon), eggp, plur(cnt));
			    if (touch_petrifies(mdat) && !stale_egg(obj)) {
					pline_The("egg%s %s alive any more...", plur(cnt),
							(cnt == 1L) ? "isn't" : "aren't");
					if (obj->timed) obj_stop_timers(obj);
					obj->otyp = ROCK;
					obj->oclass = GEM_CLASS;
					obj->oartifact = 0;
					obj->spe = 0;
					obj->known = obj->dknown = obj->bknown = 0;
					obj->owt = weight(obj);
					if (thrown) place_object(obj, mon->mx, mon->my);
			    } else {
					pline("Splat!");
					useup_eggs(obj);
					exercise(A_WIS, FALSE);
			    }
				 /* Oz reference: Nomes ('gnomes') are afraid of eggs */
				 for (montmp = fmon; montmp; montmp = montmp->nmon) {
					 if (is_gnome(montmp->data) && m_canseeu(montmp)) {
						 monflee(montmp,rnd(6)+4,TRUE,TRUE);
					 }
				 }
			}
			break;
#undef useup_eggs
		      }
		    case CLOVE_OF_GARLIC:	/* no effect against demons */
			if (is_undead(mdat)) {
			    monflee(mon, d(2, 4), FALSE, TRUE);
			}
			tmp = 1;
			break;
		    case CREAM_PIE:
		    case BLINDING_VENOM:
			mon->msleeping = 0;
			if (can_blnd(&youmonst, mon, (uchar)
				    (obj->otyp == BLINDING_VENOM
				     ? AT_SPIT : AT_WEAP), obj)) {
			    if (Blind) {
				pline(obj->otyp == CREAM_PIE ?
				      "Splat!" : "Splash!");
			    } else if (obj->otyp == BLINDING_VENOM) {
				pline_The("venom blinds %s%s!", mon_nam(mon),
					  mon->mcansee ? "" : " further");
			    } else {
				char *whom = mon_nam(mon);
				char *what = The(xname(obj));
				if (!thrown && obj->quan > 1)
				    what = An(singular(obj, xname));
				/* note: s_suffix returns a modifiable buffer */
				if (haseyes(mdat)
				    && mdat != &mons[PM_FLOATING_EYE])
				    whom = strcat(strcat(s_suffix(whom), " "),
						  mbodypart(mon, FACE));
				pline("%s %s over %s!",
				      what, vtense(what, "splash"), whom);
			    }
			    setmangry(mon);
			    mon->mcansee = 0;
			    tmp = rn1(25, 21);
			    if(((int) mon->mblinded + tmp) > 127)
				mon->mblinded = 127;
			    else mon->mblinded += tmp;
			} else {
			    pline(obj->otyp==CREAM_PIE ? "Splat!" : "Splash!");
			    setmangry(mon);
			}
			if (thrown) obfree(obj, (struct obj *)0);
			else useup(obj);
			obj = 0;	/* gone: it is looked at below */
			hittxt = TRUE;
			get_dmg_bonus = FALSE;
			tmp = 0;
			break;
		    case ACID_VENOM: /* thrown (or spit) */
			if (resists_acid(mon)) {
				Your("venom hits %s harmlessly.",
					mon_nam(mon));
				tmp = 0;
			} else {
				Your("venom burns %s!", mon_nam(mon));
				tmp = dmgval(obj, mon);
			}
			if (thrown) obfree(obj, (struct obj *)0);
			else useup(obj);
			obj = 0;	/* gone: it is looked at below */
			hittxt = TRUE;
			get_dmg_bonus = FALSE;
			break;
		    default:
			/* non-weapons can damage because of their weight */
			/* (but not too much) */
			tmp = obj->owt/100;
			if(tmp < 1) tmp = 1;
			else tmp = rnd(tmp);
			if(tmp > 6) tmp = 6;
			/*
			 * Things like silver wands can arrive here so
			 * so we need another silver check.
			 */
			if (objects[obj->otyp].oc_material == SILVER
						&& hates_silver(mdat)) {
				tmp += d(2,6);
				silvermsg = TRUE; silverobj = TRUE;
			}
		    }
		}
	    }
	}

	/****** NOTE: perhaps obj is undefined!! (if !thrown && BOOMERANG)
	 *      *OR* if attacking bare-handed!! */

	if (get_dmg_bonus && tmp > 0) {
		tmp += u.udaminc;
		/* If you throw using a propellor, you don't get a full strength
		 * bonus.  For that matter, if you throw anything _period_ 
		 * you don't get a full strength bonus; it's silly to consider that 
		 * you could throw anything hard enough to match the force with 
		 * which you could strike holding it.
		 *
		 * Magic increase-damage is different; it's _magic_.
		 */
		if(!thrown || !obj || !uwep) /* || !ammo_and_launcher(obj, uwep)) */
		    tmp += dbon();
		else if (thrown)
			tmp += (dbon() > 1) ? 2 : dbon();
	}

	/* Red make Zog MAD!  Zog hit harder. */
	if (uarm && (uarm->otyp == RED_DRAGON_SCALE_MAIL || uarm->otyp == RED_DRAGON_SCALES)) {
		tmp += rnd(6);
	}

	/* adrenaline adds weight to a blow; exhaustion takes some away */
	if (get_dmg_bonus && tmp > 0) {
	    if (u.uadrenaline > 0) tmp += 3;
	    else if (u.uexhaust > 0 && tmp > 2) tmp -= 2;
	}

	/* vampiric grasp: melee strikes drain 1d6 and heal you by as much;
	   the drain-resistant and the undead are immune, and vampires drain
	   you in turn */
	if (!thrown && u.uvampgrasp > 0 && tmp > 0) {
	    int drain = rnd(6);

	    if (mdat->mlet == S_VAMPIRE) {
		if (mon->mhp < mon->mhpmax) {
		    mon->mhp += drain;
		    if (mon->mhp > mon->mhpmax) mon->mhp = mon->mhpmax;
		}
		You("feel %s drain you in turn!", mon_nam(mon));
		losehp(drain, "a vampire's hunger", KILLED_BY);
		u.uvampgrasp--;
	    } else if (!resists_drli(mon) && !is_undead(mdat)) {
		tmp += drain;
		if (Upolyd) {
		    u.mh += drain;
		    if (u.mh > u.mhmax) u.mh = u.mhmax;
		} else {
		    u.uhp += drain;
		    if (u.uhp > u.uhpmax) u.uhp = u.uhpmax;
		}
		flags.botl = 1;
		You("siphon life from %s.", mon_nam(mon));
		u.uvampgrasp--;
	    }
	    if (u.uvampgrasp == 0) Your("hands lose their hunger.");
	}

	/* Yoichi no Yumi: ya fired from it do +d12 damage */
	if (thrown && obj && obj->otyp == YA && uwep &&
		uwep->oartifact == ART_YOICHI_NO_YUMI &&
		ammo_and_launcher(obj, uwep))
	    tmp += rnd(12);

	/* Frostbite: bolts fired from it do +d8 damage, and 2d6 of cold */
	if (thrown && obj && frostbite_shot(obj)) {
	    tmp += rnd(8);
	    if (!resists_cold(mon))
		tmp += d(2,6);
	}

	/* Heartseeker: arrows fired from it do +d8 damage */
	if (thrown && obj && heartseeker_shot(obj))
	    tmp += rnd(8);

	/* Plague: arrows fired from it do +d8 damage */
	if (thrown && obj && uwep && uwep->oartifact == ART_PLAGUE &&
		objects[obj->otyp].oc_skill == -P_BOW &&
		ammo_and_launcher(obj, uwep))
	    tmp += rnd(8);

	/* Narya and Nenya: extra damage with any melee, thrown or fired hit */
	tmp += lotr_ring_damage(mon);

	/* Werebane, worn: double damage to lycanthropes whatever you strike
	   with, a silver sear, and a critical hit may kill outright */
	if (werebane_worn() && is_were(mdat) && mdat != &mons[PM_SHADE]) {
	    tmp *= 2;
	    silvermsg = TRUE;
	    if (dieroll == 20 && rn2(2)) {
		if (canspotmon(mon))
		    You("slay %s with the power of Werebane!", mon_nam(mon));
		tmp = 2 * mon->mhp + FATAL_DAMAGE_MODIFIER;
		hittxt = TRUE;
	    }
	}

	if (valid_weapon_attack) {
	    struct obj *wep;

	    /* to be valid a projectile must have had the correct projector */
	    wep = PROJECTILE(obj) ? uwep : obj;
	    tmp += weapon_dam_bonus(wep);
	    /* [this assumes that `!thrown' implies wielded...] */
	    wtype = thrown ? weapon_type(wep) : uwep_skill_type();
	    use_skill(wtype, 1);
	}

	if (ispoisoned || (obj && obj->oartifact == ART_DIRGE)) {
	    int nopoison = (10 - (obj->owt/10));            
	    if(nopoison < 2) nopoison = 2;
	    if Role_if(PM_SAMURAI) {
		You("dishonorably use a poisoned weapon!");
		minor_sin();
	    } else if ((u.ualign.type == A_LAWFUL) && (u.ualign.record > -10)) {
		You_feel("like an evil coward for using a poisoned weapon.");
		if (Role_if(PM_KNIGHT)) {
			minor_sin();
		} else {
			venial_sin();
		}
	    }
	    if (obj && !rn2(nopoison) && obj->oartifact != ART_DIRGE &&
		obj->oartifact != ART_GRIMTOOTH) {
		obj->opoisoned = FALSE;
		Your("%s %s no longer poisoned.", xname(obj),
		     otense(obj, "are"));
	    }
	    if (resists_poison(mon))
		needpoismsg = TRUE;
	    else if (rn2(10))
		tmp += rnd(6);
	    else poiskilled = TRUE;
	}
	if (tmp < 1) {
	    /* make sure that negative damage adjustment can't result
	       in inadvertently boosting the victim's hit points */
	    tmp = 0;
	    if (mdat == &mons[PM_SHADE]) {
		if (!hittxt) {
		    const char *what = unconventional[0] ? unconventional : "attack";
		    Your("%s %s harmlessly through %s.",
		    	what, vtense(what, "pass"),
			mon_nam(mon));
		    hittxt = TRUE;
		}
	    } else {
		if (get_dmg_bonus) tmp = 1;
	    }
	}

	/* true strike: the first melee blow that connects strikes a weakness
	   and does four times the damage, all bonuses included */
	if (tstrike) {
	    u.uevent.truestrike = 0;
	    if (tmp > 0 && mdat != &mons[PM_SHADE] && !artfatal) {
		tmp *= 4;
		pline("You strike a weakness in %s%s", mon_nam(mon), exclam(tmp));
		hittxt = TRUE;
	    }
	}

	/* shocking grasp: each melee strike that is not resisted uses up one
	   stored hit and does an extra d10 of electricity (or cold, or fire,
	   if it was read while confused).  Two-weapon combat spends one hit
	   per strike, so both blows are charged while two or more remain. */
	if (u.ushock && !thrown && mdat != &mons[PM_SHADE] &&
		!(u.ushtype == 1 ? resists_cold(mon) :
		  u.ushtype == 2 ? resists_fire(mon) : resists_elec(mon))) {
	    tmp += rnd(10);
	    shockmsg = TRUE;
	    if (!--u.ushock) shockdone = TRUE;
	}

	/* a boomerang, thrown or swung, kills a keese outright */
	if (obj && obj->otyp == BOOMERANG && mdat == &mons[PM_KEESE] &&
		mon->mhp > tmp)
	    tmp = mon->mhp;

#ifdef STEED
	if (jousting) {
		/*
		 * jousting damage is a bit too strong in the early game
		 * ...another change necessitated by making the Knight 100%
		 * to ride his starting pony.
		 *
		 * While it's appropriate to consider that a fully-armored Knight
		 * on a horse would be able to completely mop up the Mines,
		 * game balance says there should be at least SOME effort
		 * involved in getting to the luckstone.... 
		 */
		 joustdmg = 5 + u.ulevel/3;	 /* 2d5 -> 2d15 */
	    tmp += d(2, (obj == uwep) ? joustdmg : 2);	/* [was in dmgval()] */
	    You("joust %s%s",
			 mon_nam(mon), canseemon(mon) ? exclam(tmp) : ".");
	    if (jousting < 0 && obj->oerodeproof) {
		/* an erodeproof lance does not crack, let alone break */
		jousting = 1;
	    } else if (jousting < 0 && obj->ocracked < 2) {
		obj->ocracked++;
		Your("%s %s!", xname(obj),
		     obj->ocracked > 1 ? "is badly cracked now" : "cracks under the impact");
		jousting = 1;
	    }
	    if (jousting < 0) {
		Your("%s shatters on impact!", xname(obj));
		/* (must be either primary or secondary weapon to get here) */
		u.twoweap = FALSE;	/* untwoweapon() is too verbose here */
		if (obj == uwep) uwepgone();		/* set unweapon */
		/* minor side-effect: broken lance won't split puddings */
		useup(obj);
		obj = 0;
	    }
	    /* avoid migrating a dead monster */
	    if (mon->mhp > tmp) {
		mhurtle(mon, u.dx, u.dy, 1);
		mdat = mon->data; /* in case of a polymorph trap */
		if (DEADMONSTER(mon)) already_killed = TRUE;
	    }
	    hittxt = TRUE;
	} else
#endif

	/* VERY small chance of stunning opponent if unarmed. */
	if (unarmed && tmp > 1 && !thrown && !obj && !Upolyd) {
	    if ((rnd(100) < P_SKILL(P_BARE_HANDED_COMBAT) && !bigmonst(mdat) && !thick_skinned(mdat)) || bigpunch) {
			/* try to avoid spamming the user with "powerful strike" messages just because they're
			 * slinging around the gloves of punchy */
			if (canspotmon(mon)) {
				if (!bigpunch || !rn2(3)) {
					pline("%s %s from your powerful strike!", Monnam(mon), makeplural(stagger(mon->data, "stagger")));
					hittxt = TRUE;
				}
			}
			/* avoid migrating a dead monster */
			if (mon->mhp > tmp) {
				mhurtle(mon, u.dx, u.dy, (bigmonst(mdat) || thick_skinned(mdat) || !bigpunch) ? 1 : rnd(4));
				mdat = mon->data; /* in case of a polymorph trap */
				if (DEADMONSTER(mon)) already_killed = TRUE;
			}
	    }
	}

	/* artifact_hit handles flaming-sword type damage */
	if (!already_killed) damage_mon(mon,tmp,AD_PHYS);
	/* adjustments might have made tmp become less than what
	   a level draining artifact has already done to max HP */
	if (mon->mhp > mon->mhpmax) mon->mhp = mon->mhpmax;
	if (mon->mhp < 1)
		destroyed = TRUE;
	if (mon->mtame && (!mon->mflee || mon->mfleetim) && tmp > 0) {
		abuse_dog(mon);
		monflee(mon, 10 * rnd(tmp), FALSE, FALSE);
	}
	if((mdat == &mons[PM_BLACK_PUDDING] || mdat == &mons[PM_BROWN_PUDDING])
		   && obj && obj == uwep
		   && objects[obj->otyp].oc_material == IRON
		   && mon->mhp > 1 && !thrown && !mon->mcan
		   /* && !destroyed  -- guaranteed by mhp > 1 */ ) {
		if (clone_mon(mon, 0, 0)) {
			pline("%s divides as you hit it!", Monnam(mon));
			hittxt = TRUE;
		}
	}

	if (mdat == &mons[PM_JUIBLEX] && mon->mhp > 1 && !thrown && !mon->mcan)
	{
		if (clone_mon(mon, 0, 0)) {
			pline("%s swirls and reforms in two!", Monnam(mon));
			hittxt = FALSE;
		}
	}

	if (!hittxt &&			/*( thrown => obj exists )*/
	  (!destroyed || (thrown && m_shot.n > 1 && m_shot.o == obj->otyp))) {
		if (thrown) hit(mshot_xname(obj), mon, exclam(tmp));
		else if (!flags.verbose) You("hit it.");
		else You("%s %s%s", Role_if(PM_BARBARIAN) ? "smite" : "hit",
			 mon_nam(mon), canseemon(mon) ? exclam(tmp) : ".");
	}

	if (!destroyed || canspotmon(mon)) show_dmg_dealt(tmp);

	if (silvermsg) {
		const char *fmt;
		char *whom = mon_nam(mon);
		char silverobjbuf[BUFSZ];

		if (canspotmon(mon)) {
		    if (barehand_silver_rings == 1)
			fmt = "Your silver ring sears %s!";
		    else if (barehand_silver_rings == 2)
			fmt = "Your silver rings sear %s!";
		    else if (silverobj && saved_oname[0]) {
		    	Sprintf(silverobjbuf, "Your %s%s %s %%s!",
		    		strstri(saved_oname, "silver") ?
					"" : "silver ",
				saved_oname, vtense(saved_oname, "sear"));
		    	fmt = silverobjbuf;
		    } else
			fmt = "The silver sears %s!";
		} else {
		    *whom = highc(*whom);	/* "it" -> "It" */
		    fmt = "%s is seared!";
		}
		/* note: s_suffix returns a modifiable buffer */
		if (!noncorporeal(mdat))
		    whom = strcat(s_suffix(whom), " flesh");
		pline(fmt, whom);
	}

	if (shockmsg && canspotmon(mon))
		pline("%s is %s!", Monnam(mon),
		      u.ushtype == 1 ? "chilled" :
		      u.ushtype == 2 ? "scorched" : "shocked");
	if (shockdone) {
	    /* the last stored hit has been spent */
	    if (Blind)
		Your("%s stop %s.", makeplural(body_part(HAND)),
		     u.ushtype == 1 ? "feeling cold" :
		     u.ushtype == 2 ? "feeling hot" : "tingling");
	    else if (u.ushtype == 1)
		Your("%s are no longer sheathed with rime.",
		     makeplural(body_part(HAND)));
	    else if (u.ushtype == 2)
		Your("%s are no longer wreathed in flame.",
		     makeplural(body_part(HAND)));
	    else
		Your("%s stop crackling with lightning.",
		     makeplural(body_part(HAND)));
	    u.ushtype = 0;
	}

	if (needpoismsg)
		pline_The("poison doesn't seem to affect %s.", mon_nam(mon));
	/* a blow from a chicken, wielded, can shame a monster into running */
	if (!destroyed && !poiskilled && !already_killed && obj && !thrown &&
		obj == uwep && obj->otyp == CORPSE &&
		obj->corpsenm == PM_CHICKEN && mon->mhp > 0 && !rn2(10) &&
		!mindless(mdat) && mdat != &mons[PM_CHICKEN]) {
	    if (canspotmon(mon))
		pline("%s chickens out!", Monnam(mon));
	    monflee(mon, rnd(8), TRUE, FALSE);
	}
	/* a poisoned weapon that does not kill outright may still leave the
	   monster sick */
	if (ispoisoned && !needpoismsg && !poiskilled && !destroyed &&
		mon->mhp > 0 && !rn2(2))
	    (void) mon_poison(mon, rn1(6,5));
	if (poiskilled) {
		pline_The("poison was deadly...");
		if (!already_killed) xkilled(mon, 0);
		return FALSE;
	} else if (destroyed) {
		if (!already_killed) {
		    /* flaming and lightning weapons cook chickens and newts */
		    roast_kill = (obj && (obj->oartifact == ART_FIRE_BRAND ||
				obj->oartifact == ART_SUNSWORD ||
				obj->oartifact == ART_MJOLLNIR));
		    brand_nocorpse = (!thrown && obj && !rn2(20)) ?
			(obj->oartifact == ART_FIRE_BRAND ? 1 :
			 obj->oartifact == ART_FROST_BRAND ? 2 : 0) : 0;
		    killed(mon);	/* takes care of most messages */
		    brand_nocorpse = 0;
		    roast_kill = FALSE;
		}
	} else if(u.umconf && !thrown) {
		nohandglow(mon);
		if (!mon->mconf && !resist(mon, SPBOOK_CLASS, 0, NOTELL)) {
			mon->mconf = 1;
			if (!mon->mstun && mon->mcanmove && !mon->msleeping &&
				canseemon(mon))
			    pline("%s appears confused.", Monnam(mon));
		}
	}

	return((boolean)(destroyed ? FALSE : TRUE));
}

/* It's always seemed a bit odd that you can chop up a throne room,
 * piece by piece, and nothing ever wakes up, yes?  Let's curb
 * that behavior a bit; fighting is noisy!  This is a place to
 * drop any special noise effects you may want to occur when a
 * particular monster is hit.  */

STATIC_OVL void
noisy_hit(mtmp,otmp,thrown)
struct monst* mtmp;
struct obj* otmp;
int thrown;
{
	struct monst* mtmp2;
	int noiserange;
	schar skilltype = P_NONE;

	if (otmp && otmp->oclass == WEAPON_CLASS) { 
		skilltype = objects[otmp->otyp].oc_skill; 
	}

	/* properly fired missiles shouldn't make much noise on impact,
	 * and thrown darts, shuriken, and daggers and knives are by definition sneaky */
	if (otmp && thrown) {
		if ((ammo_and_launcher(otmp,uwep) && rn2(3)) || 
				otmp->otyp == DART || otmp->otyp == SHURIKEN || skilltype == P_DAGGER) {
			return;
		}
	}

	/* If you're stealthy, you can slit throats with knives and daggers */
	if (otmp && Stealth && skilltype == P_DAGGER) {
		return;
	}

	/* Stealth will reduce the amount of noise made while fighting,
	 * but won't reduce it entirely to zero */
	noiserange = Stealth ? 9 : 64;

	/* Some things are just never sneaky.
	 * For example, smacking things with lightning is loud.
	 * (TODO: add wand sounds for loud wands) */
	if (otmp && (otmp->oclass != WEAPON_CLASS || 
				otmp->oartifact == ART_MJOLLNIR || otmp->otyp == BULLWHIP)) {
		noiserange = 64;
	}

	/* Check and see who was close enough to hear it */
	for (mtmp2 = fmon; mtmp2; mtmp2 = mtmp2->nmon) {
		if (dist2(mtmp->mx,mtmp->my,mtmp2->mx,mtmp2->my) < noiserange) {
			/* Rogues get a bit of a bonus for knowing how to kill
			 * in nice, quiet ways */
			if (rn2(Role_if(PM_ROGUE) ? 3 : 5)) {
				mtmp2->msleeping = 0;
			}
		}
	}
}


STATIC_OVL boolean
shade_aware(obj)
struct obj *obj;
{
	if (!obj) return FALSE;
	/*
	 * The things in this list either
	 * 1) affect shades.
	 *  OR
	 * 2) are dealt with properly by other routines
	 *    when it comes to shades.
	 */
	if (obj->otyp == BOULDER || obj->otyp == HEAVY_IRON_BALL
	    || obj->otyp == IRON_CHAIN		/* dmgval handles those first three */
	    || obj->otyp == MIRROR		/* silver in the reflective surface */
	    || obj->otyp == CLOVE_OF_GARLIC	/* causes shades to flee */
	    || objects[obj->otyp].oc_material == SILVER)
		return TRUE;
	return FALSE;
}

/* check whether slippery clothing protects from hug or wrap attack */
/* [currently assumes that you are the attacker] */
STATIC_OVL boolean
m_slips_free(mdef, mattk)
struct monst *mdef;
struct attack *mattk;
{
	struct obj *obj;

	if (mattk->adtyp == AD_DRIN) {
	    /* intelligence drain attacks the head */
	    obj = which_armor(mdef, W_ARMH);
	} else {
	    /* grabbing attacks the body */
	    obj = which_armor(mdef, W_ARMC);		/* cloak */
	    if (!obj) obj = which_armor(mdef, W_ARM);	/* suit */
#ifdef TOURIST
	    if (!obj) obj = which_armor(mdef, W_ARMU);	/* shirt */
#endif
	}

	/* if your cloak/armor is greased, monster slips off; this
	   protection might fail (33% chance) when the armor is cursed */
	if (obj && (obj->greased || obj->otyp == OILSKIN_CLOAK) &&
		(!obj->cursed || rn2(3))) {
	    You("%s %s %s %s!",
		mattk->adtyp == AD_WRAP ?
			"slip off of" : "grab, but cannot hold onto",
		s_suffix(mon_nam(mdef)),
		obj->greased ? "greased" : "slippery",
		/* avoid "slippery slippery cloak"
		   for undiscovered oilskin cloak */
		(obj->greased || objects[obj->otyp].oc_name_known) ?
			xname(obj) : cloak_simple_name(obj));

	    if (obj->greased && !rn2(2)) {
		pline_The("grease wears off.");
		obj->greased = 0;
	    }
	    return TRUE;
	}
	return FALSE;
}

/* used when hitting a monster with a lance while mounted */
STATIC_OVL int	/* 1: joust hit; 0: ordinary hit; -1: joust but break lance */
joust(mon, obj)
struct monst *mon;	/* target */
struct obj *obj;	/* weapon */
{
    int skill_rating, joust_dieroll;

    if (Fumbling || Stunned) return 0;
    /* sanity check; lance must be wielded in order to joust */
    if (obj != uwep && (obj != uswapwep || !u.twoweap)) return 0;

    /* if using two weapons, use worse of lance and two-weapon skills */
    skill_rating = P_SKILL(weapon_type(obj));	/* lance skill */
    if (u.twoweap && P_SKILL(P_TWO_WEAPON_COMBAT) < skill_rating)
	skill_rating = P_SKILL(P_TWO_WEAPON_COMBAT);
    if (skill_rating == P_ISRESTRICTED) skill_rating = P_UNSKILLED; /* 0=>1 */

    /* odds to joust are expert:80%, skilled:60%, basic:40%, unskilled:20% */
    if ((joust_dieroll = rn2(5)) < skill_rating) {
	if (joust_dieroll == 0 && rnl(50) == (50-1) &&
		!unsolid(mon->data) && !obj_resists(obj, 0, 100))
	    return -1;	/* hit that breaks lance */
	return 1;	/* successful joust */
    }
    return 0;	/* no joust bonus; revert to ordinary attack */
}

/*
 * Send in a demon pet for the hero.  Exercise wisdom.
 *
 * This function used to be inline to damageum(), but the Metrowerks compiler
 * (DR4 and DR4.5) screws up with an internal error 5 "Expression Too Complex."
 * Pulling it out makes it work.
 */
STATIC_OVL void
demonpet()
{
	int i;
	struct permonst *pm;
	struct monst *dtmp;

	pline("Some hell-p has arrived!");
	i = !rn2(6) ? ndemon(u.ualign.type) : NON_PM;
	pm = i != NON_PM ? &mons[i] : youmonst.data;
	if ((dtmp = makemon(pm, u.ux, u.uy, NO_MM_FLAGS)) != 0)
	    (void)tamedog(dtmp, (struct obj *)0);
	exercise(A_WIS, TRUE);
}

/*
 * Player uses theft attack against monster.
 *
 * If the target is wearing body armor, take all of its possesions;
 * otherwise, take one object.  [Is this really the behavior we want?]
 *
 * This routine implicitly assumes that there is no way to be able to
 * resist petfication (ie, be polymorphed into a xorn or golem) at the
 * same time as being able to steal (poly'd into nymph or succubus).
 * If that ever changes, the check for touching a cockatrice corpse
 * will need to be smarter about whether to break out of the theft loop.
 */
STATIC_OVL void
steal_it(mdef, mattk)
struct monst *mdef;
struct attack *mattk;
{
	struct obj *otmp, *stealoid, **minvent_ptr;
	long unwornmask;

	if (!mdef->minvent) return;		/* nothing to take */

	/* look for worn body armor */
	stealoid = (struct obj *)0;
	if (could_seduce(&youmonst, mdef, mattk)) {
	    /* find armor, and move it to end of inventory in the process */
	    minvent_ptr = &mdef->minvent;
	    while ((otmp = *minvent_ptr) != 0)
		if (otmp->owornmask & W_ARM) {
		    if (stealoid) panic("steal_it: multiple worn suits");
		    *minvent_ptr = otmp->nobj;	/* take armor out of minvent */
		    stealoid = otmp;
		    stealoid->nobj = (struct obj *)0;
		} else {
		    minvent_ptr = &otmp->nobj;
		}
	    *minvent_ptr = stealoid;	/* put armor back into minvent */
	}

	if (stealoid) {		/* we will be taking everything */
	    if (gender(mdef) == (int) u.mfemale &&
			youmonst.data->mlet == S_NYMPH)
		You("charm %s.  She gladly hands over her possessions.",
		    mon_nam(mdef));
	    else
		You("seduce %s and %s starts to take off %s clothes.",
		    mon_nam(mdef), mhe(mdef), mhis(mdef));
	}

	while ((otmp = mdef->minvent) != 0) {
	    if (!Upolyd) break;		/* no longer have ability to steal */
	    /* take the object away from the monster */
	    obj_extract_self(otmp);
	    if ((unwornmask = otmp->owornmask) != 0L) {
		mdef->misc_worn_check &= ~unwornmask;
		if (otmp->owornmask & W_WEP) {
		    setmnotwielded(mdef,otmp);
		    MON_NOWEP(mdef);
		}
		otmp->owornmask = 0L;
		update_mon_intrinsics(mdef, otmp, FALSE, FALSE);

		if (otmp == stealoid)	/* special message for final item */
		    pline("%s finishes taking off %s suit.",
			  Monnam(mdef), mhis(mdef));
	    }
	    /* give the object to the character */
	    otmp = hold_another_object(otmp, "You snatched but dropped %s.",
				       doname(otmp), "You steal: ");
	    if (otmp->where != OBJ_INVENT) continue;
	    if (otmp->otyp == CORPSE &&
		    touch_petrifies(&mons[otmp->corpsenm]) && !uarmg) {
		char kbuf[BUFSZ];

		Sprintf(kbuf, "stolen %s corpse", mons[otmp->corpsenm].mname);
		instapetrify(kbuf);
		break;		/* stop the theft even if hero survives */
	    }
	    /* more take-away handling, after theft message */
	    if (unwornmask & W_WEP) {		/* stole wielded weapon */
		possibly_unwield(mdef, FALSE);
	    } else if (unwornmask & W_ARMG) {	/* stole worn gloves */
		mselftouch(mdef, (const char *)0, TRUE);
		if (mdef->mhp <= 0)	/* it's now a statue */
		    return;		/* can't continue stealing */
	    }

	    if (!stealoid) break;	/* only taking one item */
	}
}

int
damageum(mdef, mattk)
register struct monst *mdef;
register struct attack *mattk;
{
	register struct permonst *pd = mdef->data;
	register int	tmp = d((int)mattk->damn, (int)mattk->damd);
	int armpro;
	boolean negated;

	armpro = magic_negation(mdef);
	/* since hero can't be cancelled, only defender's armor applies */
	negated = !((rn2(3) >= armpro) || !rn2(50));

	if (is_demon(youmonst.data) && !rn2(13) && !uwep
		&& u.umonnum != PM_SUCCUBUS && u.umonnum != PM_INCUBUS
		&& u.umonnum != PM_BALROG) {
	    demonpet();
	    return(0);
	}
	switch(mattk->adtyp) {
	    case AD_STUN:
		if(!Blind)
		    pline("%s %s for a moment.", Monnam(mdef),
			  makeplural(stagger(mdef->data, "stagger")));
		mdef->mstun = 1;
		goto physical;
	    case AD_LEGS:
	     /* if (u.ucancelled) { */
	     /*    tmp = 0;	    */
	     /*    break;	    */
	     /* }		    */
		goto physical;
	    case AD_WERE:	    /* no special effect on monsters */
	    case AD_HEAL:	    /* likewise */
	    case AD_PHYS:
 physical:
		if(mattk->aatyp == AT_WEAP) {
		    if(uwep) tmp = 0;
		} else if(mattk->aatyp == AT_KICK) {
		    if(thick_skinned(mdef->data)) tmp = 0;
		    if(mdef->data == &mons[PM_SHADE]) {
			if (!(uarmf && uarmf->blessed)) {
			    impossible("bad shade attack function flow?");
			    tmp = 0;
			} else
			    tmp = rnd(4); /* bless damage */
		    }
		}
		break;
	    case AD_FIRE:
		if (negated) {
		    tmp = 0;
		    break;
		}
		if (!Blind)
		    pline("%s is %s!", Monnam(mdef),
			  on_fire(mdef->data, mattk));
		if (pd == &mons[PM_STRAW_GOLEM] ||
		    pd == &mons[PM_PAPER_GOLEM]) {
		    if (!Blind)
			pline("%s burns completely!", Monnam(mdef));
		    xkilled(mdef,2);
		    tmp = 0;
		    break;
		    /* Don't return yet; keep hp<1 and tmp=0 for pet msg */
		}
		tmp += destroy_mitem(mdef, SCROLL_CLASS, AD_FIRE);
		tmp += destroy_mitem(mdef, SPBOOK_CLASS, AD_FIRE);
		if (resists_fire(mdef)) {
		    if (!Blind)
			pline_The("fire doesn't heat %s!", mon_nam(mdef));
		    golemeffects(mdef, AD_FIRE, tmp);
		    shieldeff(mdef->mx, mdef->my);
		    tmp = 0;
		}
		/* only potions damage resistant players in destroy_item */
		tmp += destroy_mitem(mdef, POTION_CLASS, AD_FIRE);
		break;
	    case AD_COLD:
		if (negated) {
		    tmp = 0;
		    break;
		}
		/* a wendigo starves what the cold cannot touch: full damage */
		if (youmonst.data == &mons[PM_WENDIGO] && resists_cold(mdef)) {
		    if (!Blind) pline("%s is gnawed by hunger!", Monnam(mdef));
		    break;
		}
		if (!Blind) pline("%s is covered in frost!", Monnam(mdef));
		if (resists_cold(mdef)) {
		    shieldeff(mdef->mx, mdef->my);
		    if (!Blind)
			pline_The("frost doesn't chill %s!", mon_nam(mdef));
		    golemeffects(mdef, AD_COLD, tmp);
		    tmp = 0;
		}
		tmp += destroy_mitem(mdef, POTION_CLASS, AD_COLD);
		break;
	    case AD_ELEC:
		if (negated) {
		    tmp = 0;
		    break;
		}
		if (!Blind) pline("%s is zapped!", Monnam(mdef));
		tmp += destroy_mitem(mdef, WAND_CLASS, AD_ELEC);
		if (resists_elec(mdef)) {
		    if (!Blind)
			pline_The("zap doesn't shock %s!", mon_nam(mdef));
		    golemeffects(mdef, AD_ELEC, tmp);
		    shieldeff(mdef->mx, mdef->my);
		    tmp = 0;
		}
		/* only rings damage resistant players in destroy_item */
		tmp += destroy_mitem(mdef, RING_CLASS, AD_ELEC);
		break;
	    case AD_ACID:
		if (resists_acid(mdef)) tmp = 0;
		break;
	    case AD_STON:
		if (!munstone(mdef, TRUE))
		    minstapetrify(mdef, TRUE);
		tmp = 0;
		break;
#ifdef SEDUCE
	    case AD_SSEX:
#endif
	    case AD_SEDU:
	    case AD_SITM:
		steal_it(mdef, mattk);
		tmp = 0;
		break;
	    case AD_SGLD:
#ifndef GOLDOBJ
		if (mdef->mgold) {
		    u.ugold += mdef->mgold;
		    mdef->mgold = 0;
		    Your("purse feels heavier.");
		}
#else
                /* This you as a leprechaun, so steal
                   real gold only, no lesser coins */
	        {
		    struct obj *mongold = findgold(mdef->minvent);
	            if (mongold) {
		        obj_extract_self(mongold);  
		        if (merge_choice(invent, mongold) || inv_cnt() < 52) {
			    addinv(mongold);
			    Your("purse feels heavier.");
			} else {
                            You("grab %s's gold, but find no room in your knapsack.", mon_nam(mdef));
			    dropy(mongold);
		        }
		    }
	        }
#endif
		exercise(A_DEX, TRUE);
		tmp = 0;
		break;
	    case AD_TLPT:
		if (tmp <= 0) tmp = 1;
		if (!negated && tmp < mdef->mhp) {
		    char nambuf[BUFSZ];
		    boolean u_saw_mon = canseemon(mdef) ||
					(u.uswallow && u.ustuck == mdef);
		    /* record the name before losing sight of monster */
		    Strcpy(nambuf, Monnam(mdef));
		    if (u_teleport_mon(mdef, FALSE) &&
			    u_saw_mon && !canseemon(mdef))
			pline("%s suddenly disappears!", nambuf);
		}
		break;
	    case AD_BLND:
		if (can_blnd(&youmonst, mdef, mattk->aatyp, (struct obj*)0)) {
		    if(!Blind && mdef->mcansee)
			pline("%s is blinded.", Monnam(mdef));
		    mdef->mcansee = 0;
		    tmp += mdef->mblinded;
		    if (tmp > 127) tmp = 127;
		    mdef->mblinded = tmp;
		}
		tmp = 0;
		break;
	    case AD_CURS:
		if (night() && !rn2(10) && !mdef->mcan) {
		    if (mdef->data == &mons[PM_CLAY_GOLEM]) {
			if (!Blind)
			    pline("Some writing vanishes from %s head!",
				s_suffix(mon_nam(mdef)));
			xkilled(mdef, 0);
			/* Don't return yet; keep hp<1 and tmp=0 for pet msg */
		    } else {
			mdef->mcan = 1;
			You("chuckle.");
		    }
		}
		tmp = 0;
		break;
	    case AD_DRLI:
		if (!negated && !rn2(3) && !resists_drli(mdef)) {
			int xtmp = d(2,6);
			pline("%s suddenly seems weaker!", Monnam(mdef));
			mdef->mhpmax -= xtmp;
			if (damage_mon(mdef,xtmp,AD_DRLI) || !mdef->m_lev) {
				pline("%s dies!", Monnam(mdef));
				xkilled(mdef,0);
			} else
				mdef->m_lev--;
			tmp = 0;
		}
		break;
	    case AD_RUST:
		if (pd == &mons[PM_IRON_GOLEM]) {
			pline("%s falls to pieces!", Monnam(mdef));
			xkilled(mdef,0);
		}
		hurtmarmor(mdef, AD_RUST);
		tmp = 0;
		break;
	    case AD_CORR:
		hurtmarmor(mdef, AD_CORR);
		tmp = 0;
		break;
	    case AD_DCAY:
		if (pd == &mons[PM_WOOD_GOLEM] ||
		    pd == &mons[PM_LEATHER_GOLEM]) {
			pline("%s falls to pieces!", Monnam(mdef));
			xkilled(mdef,0);
		}
		hurtmarmor(mdef, AD_DCAY);
		tmp = 0;
		break;
	    case AD_DRST:
	    case AD_DRDX:
	    case AD_DRCO:
		if (!negated && !rn2(8)) {
		    Your("%s was poisoned!", mpoisons_subj(&youmonst, mattk));
		    if (resists_poison(mdef))
			pline_The("poison doesn't seem to affect %s.",
				mon_nam(mdef));
		    else {
			if (!rn2(10)) {
			    Your("poison was deadly...");
			    tmp = mdef->mhp;
			} else tmp += rn1(10,6);
		    }
		}
		break;
	    case AD_DRIN:
		if (notonhead || !has_head(mdef->data)) {
		    pline("%s doesn't seem harmed.", Monnam(mdef));
		    tmp = 0;
		    if (!Unchanging && mdef->data == &mons[PM_GREEN_SLIME]) {
				if (!Slimed) {
					You("suck in some slime and don't feel very well.");
					Slimed = 10L;
				}
		    }
		    if (how_resistant(COLD_RES) != 100 && mdef->data == &mons[PM_BLUE_JELLY]) {
				pline("Aggh!  Brain freeze!");
			 }
		    break;
		}
		if (m_slips_free(mdef, mattk)) break;

		if ((mdef->misc_worn_check & W_ARMH) && rn2(8)) {
		    pline("%s helmet blocks your attack to %s head.",
			  s_suffix(Monnam(mdef)), mhis(mdef));
		    break;
		}

		You("eat %s brain!", s_suffix(mon_nam(mdef)));
		u.uconduct.food++;
		if (touch_petrifies(mdef->data) && !Stone_resistance && !Stoned) {
		    Stoned = 5;
		    killer_format = KILLED_BY_AN;
		    delayed_killer = mdef->data->mname;
		}
		if (!vegan(mdef->data))
		    u.uconduct.unvegan++;
		if (!vegetarian(mdef->data))
		    violated_vegetarian();
		/* a lizard's brain is as good a cure for stoning as the rest of it */
		if (mdef->data == &mons[PM_LIZARD] && Stoned)
		    fix_petrification();
		if (mindless(mdef->data)) {
		    pline("%s doesn't notice.", Monnam(mdef));
		    break;
		}
		tmp += rnd(10);
		morehungry(-rnd(30)); /* cannot choke */
		if (ABASE(A_INT) < AMAX(A_INT)) {
			ABASE(A_INT) += rnd(4);
			if (ABASE(A_INT) > AMAX(A_INT))
				ABASE(A_INT) = AMAX(A_INT);
			flags.botl = 1;
		}
		exercise(A_WIS, TRUE);
		break;
	    case AD_STCK:
		if (!negated && !sticks(mdef->data))
		    u.ustuck = mdef; /* it's now stuck to you */
		break;
	    case AD_WRAP:
		if (!sticks(mdef->data)) {
		    if (!u.ustuck && !rn2(10)) {
			if (m_slips_free(mdef, mattk)) {
			    tmp = 0;
			} else {
			    You("swing yourself around %s!",
				  mon_nam(mdef));
			    u.ustuck = mdef;
			}
		    } else if(u.ustuck == mdef) {
			/* Monsters don't wear amulets of magical breathing */
			if (is_pool(u.ux,u.uy) && !is_swimmer(mdef->data) &&
			    !amphibious(mdef->data)) {
			    You("drown %s...", mon_nam(mdef));
			    tmp = mdef->mhp;
			} else if(mattk->aatyp == AT_HUGS)
			    pline("%s is being crushed.", Monnam(mdef));
		    } else {
			tmp = 0;
			if (flags.verbose)
			    You("brush against %s %s.",
				s_suffix(mon_nam(mdef)),
				mbodypart(mdef, LEG));
		    }
		} else tmp = 0;
		break;
	    case AD_PLYS:
		if (!negated && mdef->mcanmove && !mon_free_action(mdef) &&
		    !rn2(3) && tmp < mdef->mhp) {
		    if (!Blind) pline("%s is frozen by you!", Monnam(mdef));
		    mdef->mcanmove = 0;
		    mdef->mfrozen = rnd(10);
		}
		break;
	    case AD_SLEE:
		if (!negated && !mdef->msleeping &&
			    sleep_monst(mdef, rnd(10), -1)) {
		    if (!Blind)
			pline("%s is put to sleep by you!", Monnam(mdef));
		    slept_monst(mdef);
		}
		break;
	    case AD_SLIM:
		if (negated) break;	/* physical damage only */
		if (!rn2(4) && !flaming(mdef->data) &&
				mdef->data != &mons[PM_GREEN_SLIME]) {
		    You("turn %s into slime.", mon_nam(mdef));
		    (void) newcham(mdef, &mons[PM_GREEN_SLIME], FALSE, FALSE);
		    tmp = 0;
		}
		break;
	    case AD_ENCH:	/* KMH -- remove enchantment (disenchanter) */
		/* there's no msomearmor() function, so just do damage */
	     /* if (negated) break; */
		break;
	    case AD_SLOW:
		if (!negated && mdef->mspeed != MSLOW) {
		    unsigned int oldspeed = mdef->mspeed;

		    mon_adjust_speed(mdef, -1, (struct obj *)0);
		    if (mdef->mspeed != oldspeed && canseemon(mdef))
			pline("%s slows down.", Monnam(mdef));
		}
		break;
	    case AD_CONF:
		if (!mdef->mconf) {
		    if (canseemon(mdef))
			pline("%s looks confused.", Monnam(mdef));
		    mdef->mconf = 1;
		}
		break;
	    default:	tmp = 0;
		break;
	}

	mdef->mstrategy &= ~STRAT_WAITFORU; /* in case player is very fast */
	if(damage_mon(mdef,tmp,mattk->adtyp)) {
	    if (mdef->mtame && !cansee(mdef->mx,mdef->my)) {
		You_feel("embarrassed for a moment.");
		if (tmp) xkilled(mdef, 0); /* !tmp but hp<1: already killed */
	    } else if (!flags.verbose) {
		You("destroy it!");
		if (tmp) xkilled(mdef, 0);
	    } else
		if (tmp) killed(mdef);
	    return(2);
	}
	return(1);
}

STATIC_OVL int
explum(mdef, mattk)
register struct monst *mdef;
register struct attack *mattk;
{
	register int tmp = d((int)mattk->damn, (int)mattk->damd);

	You("explode!");
	switch(mattk->adtyp) {
	    boolean resistance; /* only for cold/fire/elec */

	    case AD_BLND:
		if (!resists_blnd(mdef)) {
		    pline("%s is blinded by your flash of light!", Monnam(mdef));
		    mdef->mblinded = min((int)mdef->mblinded + tmp, 127);
		    mdef->mcansee = 0;
		}
		break;
	    case AD_STUN:
		if (!mdef->mstun) {
		    pline("%s is stunned by your flash of light!", Monnam(mdef));
		    mdef->mstun = 1;
		}
		break;
	    case AD_CURE:
		if (mdef->mconf || mdef->mstun || !mdef->mcansee) {
		    pline("%s looks better.", Monnam(mdef));
		    mdef->mconf = mdef->mstun = 0;
		    mdef->mcansee = 1;
		    mdef->mblinded = 0;
		}
		resistance = FALSE;
		goto common;
	    case AD_CONF:
	    case AD_HALU:
		if (haseyes(mdef->data) && mdef->mcansee) {
		    pline("%s is affected by your flash of light!",
			  Monnam(mdef));
		    /* monsters cannot hallucinate; they are stunned instead */
		    if (mattk->adtyp == AD_HALU) {
			mdef->mstun = 1;
			mdef->mstuntime = rnd(10);
		    } else
			mdef->mconf = 1;
		}
		break;
	    case AD_COLD:
		resistance = resists_cold(mdef);
		goto common;
	    case AD_FIRE:
		resistance = resists_fire(mdef);
		goto common;
	    case AD_ELEC:
		resistance = resists_elec(mdef);
common:
		if (!resistance) {
		    pline("%s gets blasted!", Monnam(mdef));
			 damage_mon(mdef,tmp,AD_ELEC);
		    if (mdef->mhp <= 0) {
			 killed(mdef);
			 return(2);
		    }
		} else {
		    shieldeff(mdef->mx, mdef->my);
		    if (is_golem(mdef->data))
			golemeffects(mdef, (int)mattk->adtyp, tmp);
		    else
			pline_The("blast doesn't seem to affect %s.",
				mon_nam(mdef));
		}
		break;
	    default:
		break;
	}
	return(1);
}

STATIC_OVL void
start_engulf(mdef)
struct monst *mdef;
{
	if (!Invisible) {
		map_location(u.ux, u.uy, TRUE);
		tmp_at(DISP_ALWAYS, mon_to_glyph(&youmonst));
		tmp_at(mdef->mx, mdef->my);
	}
	You("engulf %s!", mon_nam(mdef));
	delay_output();
	delay_output();
}

STATIC_OVL void
end_engulf()
{
	if (!Invisible) {
		tmp_at(DISP_END, 0);
		newsym(u.ux, u.uy);
	}
}

STATIC_OVL int
gulpum(mdef,mattk)
register struct monst *mdef;
register struct attack *mattk;
{
	register int tmp;
	register int dam = d((int)mattk->damn, (int)mattk->damd);
	struct obj *otmp;
	/* Not totally the same as for real monsters.  Specifically, these
	 * don't take multiple moves.  (It's just too hard, for too little
	 * result, to program monsters which attack from inside you, which
	 * would be necessary if done accurately.)  Instead, we arbitrarily
	 * kill the monster immediately for AD_DGST and we regurgitate them
	 * after exactly 1 round of attack otherwise.  -KAA
	 */

	if(mdef->data->msize >= MZ_HUGE) return 0;

	if(u.uhunger < 1500 && !u.uswallow) {
	    for (otmp = mdef->minvent; otmp; otmp = otmp->nobj)
		(void) snuff_lit(otmp);

	    if(!touch_petrifies(mdef->data) || Stone_resistance) {
#ifdef LINT	/* static char msgbuf[BUFSZ]; */
		char msgbuf[BUFSZ];
#else
		static char msgbuf[BUFSZ];
#endif
		start_engulf(mdef);
		switch(mattk->adtyp) {
		    case AD_DGST:
			/* eating a Rider or its corpse is fatal */
			if (is_rider(mdef->data)) {
			 pline("Unfortunately, digesting any of it is fatal.");
			    end_engulf();
			    Sprintf(msgbuf, "unwisely tried to eat %s",
				    mdef->data->mname);
			    killer = msgbuf;
			    killer_format = NO_KILLER_PREFIX;
			    done(DIED);
			    return 0;		/* lifesaved */
			}

			if (Slow_digestion) {
			    dam = 0;
			    break;
			}

			/* KMH, conduct */
			u.uconduct.food++;
			if (!vegan(mdef->data))
			     u.uconduct.unvegan++;
			if (!vegetarian(mdef->data))
			     violated_vegetarian();

			/* Use up amulet of life saving */
			if (!!(otmp = mlifesaver(mdef))) m_useup(mdef, otmp);

			newuhs(FALSE);
			xkilled(mdef,2);
			if (mdef->mhp > 0) { /* monster lifesaved */
			    You("hurriedly regurgitate the sizzling in your %s.",
				body_part(STOMACH));
			} else {
			    tmp = 1 + (mdef->data->cwt >> 8);
			    if (corpse_chance(mdef, &youmonst, TRUE) &&
				!(mvitals[monsndx(mdef->data)].mvflags &
				  G_NOCORPSE)) {
				/* nutrition only if there can be a corpse */
				u.uhunger += (mdef->data->cnutrit+1) / 2;
			    } else tmp = 0;
			    Sprintf(msgbuf, "You totally digest %s.",
					    mon_nam(mdef));
			    if (tmp != 0) {
				/* setting afternmv = end_engulf is tempting,
				 * but will cause problems if the player is
				 * attacked (which uses his real location) or
				 * if his See_invisible wears off
				 */
				You("digest %s.", mon_nam(mdef));
				if (Slow_digestion) tmp *= 2;
				nomul(-tmp, "digesting something");
				nomovemsg = msgbuf;
			    } else pline("%s", msgbuf);
			    if (mdef->data == &mons[PM_GREEN_SLIME]) {
				Sprintf(msgbuf, "%s isn't sitting well with you.",
					The(mdef->data->mname));
				if (!Unchanging) {
					Slimed = 5L;
					flags.botl = 1;
				}
			    } else
			    exercise(A_CON, TRUE);
			}
			end_engulf();
			return(2);
		    case AD_PHYS:
			if (youmonst.data == &mons[PM_FOG_CLOUD]) {
			    pline("%s is laden with your moisture.",
				  Monnam(mdef));
			    if (amphibious(mdef->data) &&
				!flaming(mdef->data)) {
				dam = 0;
				pline("%s seems unharmed.", Monnam(mdef));
			    }
			} else
			    pline("%s is pummeled with your debris!",
				  Monnam(mdef));
			break;
		    case AD_ACID:
			pline("%s is covered with your goo!", Monnam(mdef));
			if (resists_acid(mdef)) {
			    pline("It seems harmless to %s.", mon_nam(mdef));
			    dam = 0;
			}
			break;
		    case AD_BLND:
			if (can_blnd(&youmonst, mdef, mattk->aatyp, (struct obj *)0)) {
			    if (mdef->mcansee)
				pline("%s can't see in there!", Monnam(mdef));
			    mdef->mcansee = 0;
			    dam += mdef->mblinded;
			    if (dam > 127) dam = 127;
			    mdef->mblinded = dam;
			}
			dam = 0;
			break;
		    case AD_ELEC:
			if (rn2(2)) {
			    pline_The("air around %s crackles with electricity.", mon_nam(mdef));
			    if (resists_elec(mdef)) {
				pline("%s seems unhurt.", Monnam(mdef));
				dam = 0;
			    }
			    golemeffects(mdef,(int)mattk->adtyp,dam);
			} else dam = 0;
			break;
		    case AD_COLD:
			if (rn2(2)) {
			    if (resists_cold(mdef)) {
				pline("%s seems mildly chilly.", Monnam(mdef));
				dam = 0;
			    } else
				pline("%s is freezing to death!",Monnam(mdef));
			    golemeffects(mdef,(int)mattk->adtyp,dam);
			} else dam = 0;
			break;
		    case AD_FIRE:
			if (rn2(2)) {
			    if (resists_fire(mdef)) {
				pline("%s seems mildly hot.", Monnam(mdef));
				dam = 0;
			    } else
				pline("%s is burning to a crisp!",Monnam(mdef));
			    golemeffects(mdef,(int)mattk->adtyp,dam);
			} else dam = 0;
			break;
		}
		end_engulf();
		if (damage_mon(mdef,dam,mattk->adtyp)) {
		    killed(mdef);
		    if (mdef->mhp <= 0)	/* not lifesaved */
			return(2);
		}
		You("%s %s!", is_animal(youmonst.data) ? "regurgitate"
			: "expel", mon_nam(mdef));
		if (Slow_digestion || is_animal(youmonst.data)) {
		    pline("Obviously, you didn't like %s taste.",
			  s_suffix(mon_nam(mdef)));
		}
	    } else {
		char kbuf[BUFSZ];

		You("bite into %s.", mon_nam(mdef));
		Sprintf(kbuf, "swallowing %s whole", an(mdef->data->mname));
		instapetrify(kbuf);
	    }
	}
	return(0);
}

void
missum(mdef,mattk)
register struct monst *mdef;
register struct attack *mattk;
{
	if (could_seduce(&youmonst, mdef, mattk))
		You("pretend to be friendly to %s.", mon_nam(mdef));
	else if(canspotmon(mdef) && flags.verbose)
		You("miss %s.", mon_nam(mdef));
	else
		You("miss it.");
	if (!mdef->msleeping && mdef->mcanmove)
		wakeup(mdef);
}

STATIC_OVL boolean
hmonas(mon, tmp)		/* attack monster as a monster. */
register struct monst *mon;
register int tmp;
{
	struct attack *mattk, alt_attk;
	int	i, sum[NATTK], hittmp = 0;
	int	nsum = 0;
	int	dhit = 0;
	int	dieroll;

	for(i = 0; i < NATTK; i++) {

	    sum[i] = 0;
	    mattk = getmattk(youmonst.data, i, sum, &alt_attk);
	    switch(mattk->aatyp) {
		case AT_WEAP:
use_weapon:
	/* Certain monsters don't use weapons when encountered as enemies,
	 * but players who polymorph into them have hands or claws and thus
	 * should be able to use weapons.  This shouldn't prohibit the use
	 * of most special abilities, either.
	 */
	/* Potential problem: if the monster gets multiple weapon attacks,
	 * we currently allow the player to get each of these as a weapon
	 * attack.  Is this really desirable?
	 */
			hittmp = hitval(uwep, mon);
			hittmp += weapon_hit_bonus(uwep);
			tmp += hittmp;
			dhit = (tmp > (dieroll = rnd(20)) || u.uswallow);
			/* KMH -- Don't accumulate to-hit bonuses */
			if (uwep) tmp -= hittmp;
			/* Enemy dead, before any special abilities used */
			if (!known_hitum(mon,uwep,&dhit,mattk,dieroll)) {
			    sum[i] = 2;
			    break;
			} else sum[i] = dhit;
			/* might be a worm that gets cut in half */
			if (m_at(u.ux+u.dx, u.uy+u.dy) != mon) return((boolean)(nsum != 0));
			/* Do not print "You hit" message, since known_hitum
			 * already did it.
			 */
			if (dhit && mattk->adtyp != AD_SPEL
				&& mattk->adtyp != AD_PHYS)
				sum[i] = damageum(mon,mattk);
			break;
		case AT_CLAW:
			if (i==0 && uwep && !cantwield(youmonst.data)) goto use_weapon;
#ifdef SEDUCE
			/* succubi/incubi are humanoid, but their _second_
			 * attack is AT_CLAW, not their first...
			 */
			if (i==1 && uwep && (u.umonnum == PM_SUCCUBUS ||
				u.umonnum == PM_INCUBUS)) goto use_weapon;
#endif
		case AT_KICK:
		case AT_BITE:
		case AT_STNG:
		case AT_TUCH:
		case AT_BUTT:
		case AT_TENT:
		case AT_TAIL:
			if (i==0 && uwep && (youmonst.data->mlet==S_LICH)) goto use_weapon;
			if ((dhit = (tmp > (dieroll = rnd(20)) || u.uswallow)) != 0) {
			    int compat;

			    if (!u.uswallow &&
				(compat=could_seduce(&youmonst, mon, mattk))) {
				You("%s %s %s.",
				    mon->mcansee && haseyes(mon->data)
				    ? "smile at" : "talk to",
				    mon_nam(mon),
				    compat == 2 ? "engagingly":"seductively");
				/* doesn't anger it; no wakeup() */
				sum[i] = damageum(mon, mattk);
				break;
			    }
			    wakeup(mon);
			    /* maybe this check should be in damageum()? */
			    if (mon->data == &mons[PM_SHADE] &&
					!(mattk->aatyp == AT_KICK &&
					    uarmf && uarmf->blessed)) {
				Your("attack passes harmlessly through %s.",
				    mon_nam(mon));
				break;
			    }
			    if (mattk->aatyp == AT_KICK)
				    You("kick %s.", mon_nam(mon));
			    else if (mattk->aatyp == AT_BITE)
				    You("bite %s.", mon_nam(mon));
			    else if (mattk->aatyp == AT_STNG)
				    You("sting %s.", mon_nam(mon));
			    else if (mattk->aatyp == AT_BUTT)
				    You("butt %s.", mon_nam(mon));
			    else if (mattk->aatyp == AT_TUCH)
				    You("touch %s.", mon_nam(mon));
			    else if (mattk->aatyp == AT_TENT)
				    Your("tentacles suck %s.", mon_nam(mon));
			    else if (mattk->aatyp == AT_TAIL)
				    Your("tail slams %s.", mon_nam(mon));
			    else You("hit %s.", mon_nam(mon));
			    sum[i] = damageum(mon, mattk);
			} else
			    missum(mon, mattk);
			break;

		case AT_HUGS:
			/* automatic if prev two attacks succeed, or if
			 * already grabbed in a previous attack
			 */
			dhit = 1;
			wakeup(mon);
			if (mon->data == &mons[PM_SHADE])
			    Your("hug passes harmlessly through %s.",
				mon_nam(mon));
			else if (!sticks(mon->data) && !u.uswallow) {
			    if (mon==u.ustuck) {
				pline("%s is being %s.", Monnam(mon),
				    u.umonnum==PM_ROPE_GOLEM ? "choked":
				    "crushed");
				sum[i] = damageum(mon, mattk);
			    } else if(i >= 2 && sum[i-1] && sum[i-2]) {
				You("grab %s!", mon_nam(mon));
				u.ustuck = mon;
				sum[i] = damageum(mon, mattk);
			    }
			}
			break;

		case AT_EXPL:	/* automatic hit if next to */
			dhit = -1;
			wakeup(mon);
			sum[i] = explum(mon, mattk);
			break;

		case AT_ENGL:
			if((dhit = (tmp > rnd(20+i)))) {
				wakeup(mon);
				if (mon->data == &mons[PM_SHADE])
				    Your("attempt to surround %s is harmless.",
					mon_nam(mon));
				else {
				    sum[i]= gulpum(mon,mattk);
				    if (sum[i] == 2 &&
					    (mon->data->mlet == S_ZOMBIE ||
						mon->data->mlet == S_MUMMY) &&
					    rn2(5) &&
					    !Sick_resistance) {
					You_feel("%ssick.",
					    (Sick) ? "very " : "");
					mdamageu(mon, rnd(8));
				    }
				}
			} else
				missum(mon, mattk);
			break;

		case AT_MAGC:
			/* No check for uwep; if wielding nothing we want to
			 * do the normal 1-2 points bare hand damage...
			 */
			if (i==0 && (youmonst.data->mlet==S_KOBOLD
				|| youmonst.data->mlet==S_ORC
				|| youmonst.data->mlet==S_GNOME
				)) goto use_weapon;

		case AT_NONE:
		case AT_BOOM:
			continue;
			/* Not break--avoid passive attacks from enemy */

		case AT_BREA:
		case AT_SPIT:
		case AT_GAZE:	/* all done using #monster command */
			dhit = 0;
			break;

		default: /* Strange... */
			impossible("strange attack of yours (%d)",
				 mattk->aatyp);
	    }
	    if (dhit == -1) {
		u.mh = -1;	/* dead in the current form */
		rehumanize();
	    }
	    if (sum[i] == 2)
		return((boolean)passive(mon, 1, 0, mattk->aatyp));
							/* defender dead */
	    else {
		(void) passive(mon, sum[i], 1, mattk->aatyp);
		nsum |= sum[i];
	    }
	    if (!Upolyd)
		break; /* No extra attacks if no longer a monster */
	    if (multi < 0)
		break; /* If paralyzed while attacking, i.e. floating eye */
	}
	return((boolean)(nsum != 0));
}

/*	Special (passive) attacks on you by monsters done here.		*/

STATIC_DCL int FDECL(passive_one, (struct monst *,BOOLEAN_P,int,UCHAR_P,int));

/* a monster may have more than one passive attack (Juiblex's blood and
   his acid): every one of them takes its turn */
int
passive(mon, mhit, malive, aatyp)
register struct monst *mon;
register boolean mhit;
register int malive;
uchar aatyp;
{
	register struct permonst *ptr = mon->data;
	register int i, r = (malive | mhit), rr;

	for (i = 0; i < NATTK; i++) {
	    if (ptr->mattk[i].aatyp != AT_NONE) continue;
	    rr = passive_one(mon, mhit, malive, aatyp, i);
	    if (rr == 2) return 2;
	    r = rr;
	}
	return r;
}

STATIC_OVL int
passive_one(mon, mhit, malive, aatyp, i)
register struct monst *mon;
register boolean mhit;
register int malive;
uchar aatyp;
int i;
{
	register struct permonst *ptr = mon->data;
	register int tmp;

	/* Note: tmp not always used */
	if (ptr->mattk[i].damn)
	    tmp = d((int)ptr->mattk[i].damn, (int)ptr->mattk[i].damd);
	else if(ptr->mattk[i].damd)
	    tmp = d((int)mon->m_lev+1, (int)ptr->mattk[i].damd);
	else
	    tmp = 0;

/*	These affect you even if they just died */

	switch(ptr->mattk[i].adtyp) {

	  case AD_ACID:
	    if(mhit && rn2(2)) {
		if (Blind || !flags.verbose) You("are splashed!");
		else	You("are splashed by %s acid!",
			                s_suffix(mon_nam(mon)));

		if (!Acid_resistance)
			mdamageu(mon, tmp);
		else
			monstseesu(M_SEEN_ACID);
		if(!rn2(30)) erode_armor(&youmonst, TRUE);
	    }
	    if (mhit) {
		if (aatyp == AT_KICK) {
		    if (uarmf && !rn2(6))
			(void)rust_dmg(uarmf, xname(uarmf), 3, TRUE, &youmonst);
		} else if (aatyp == AT_WEAP || aatyp == AT_CLAW ||
			   aatyp == AT_MAGC || aatyp == AT_TUCH)
		    passive_obj(mon, (struct obj*)0, &(ptr->mattk[i]));
	    }
	    exercise(A_STR, FALSE);
	    break;
	  case AD_STON:
	    if (mhit) {		/* successful attack */
		long protector = attk_protection((int)aatyp);

		/* hero using monsters' AT_MAGC attack is hitting hand to
		   hand rather than casting a spell */
		if (aatyp == AT_MAGC) protector = W_ARMG;

		if (protector == 0L ||		/* no protection */
			(protector == W_ARMG && !uarmg && !uwep) ||
			(protector == W_ARMF && !uarmf) ||
			(protector == W_ARMH && !uarmh) ||
			(protector == (W_ARMC|W_ARMG) && (!uarmc || !uarmg))) {
		    if (!Stone_resistance &&
			    !(poly_when_stoned(youmonst.data) &&
				polymon(PM_STONE_GOLEM))) {
			You("turn to stone...");
			done_in_by(mon);
			return 2;
		    }
		}
	    }
	    break;
	  case AD_RUST:
	    if(mhit && !mon->mcan) {
		if (aatyp == AT_KICK) {
		    if (uarmf)
			(void)rust_dmg(uarmf, xname(uarmf), 1, TRUE, &youmonst);
		} else if (aatyp == AT_WEAP || aatyp == AT_CLAW ||
			   aatyp == AT_MAGC || aatyp == AT_TUCH)
		    passive_obj(mon, (struct obj*)0, &(ptr->mattk[i]));
	    }
	    break;
	  case AD_CORR:
	    if(mhit && !mon->mcan) {
		if (aatyp == AT_KICK) {
		    if (uarmf)
			(void)rust_dmg(uarmf, xname(uarmf), 3, TRUE, &youmonst);
		} else if (aatyp == AT_WEAP || aatyp == AT_CLAW ||
			   aatyp == AT_MAGC || aatyp == AT_TUCH)
		    passive_obj(mon, (struct obj*)0, &(ptr->mattk[i]));
	    }
	    break;
	  case AD_PHYS:
	    /* the barbed devil's barbs: a creature that hits it in melee
	       may be pierced */
	    if (mhit && !mon->mcan && mon->data == &mons[PM_BARBED_DEVIL] &&
		    aatyp != AT_NONE && rn2(2)) {
		if (uarmg && aatyp == AT_WEAP && !uwep)
		    tmp = (tmp + 1) / 2;	/* gloves blunt the barbs */
		if (Blind || !flags.verbose)
		    You("are pierced by barbs!");
		else
		    You("are pierced by %s barbs!", s_suffix(mon_nam(mon)));
		mdamageu(mon, tmp);
	    }
	    break;
	  case AD_MAGM:
	    /* wrath of gods for attacking Oracle */
	    if(Antimagic) {
		shieldeff(u.ux, u.uy);
		pline("A hail of magic missiles narrowly misses you!");
	    } else {
		You("are hit by magic missiles appearing from thin air!");
		mdamageu(mon, tmp);
	    }
	    break;
	  case AD_ENCH:	/* KMH -- remove enchantment (disenchanter) */
	    if (mhit) {
		struct obj *obj = (struct obj *)0;

		if (aatyp == AT_KICK) {
		    obj = uarmf;
		    if (!obj) break;
		} else if (aatyp == AT_BITE || aatyp == AT_BUTT ||
			   (aatyp >= AT_STNG && aatyp < AT_WEAP)) {
		    break;		/* no object involved */
		}
		passive_obj(mon, obj, &(ptr->mattk[i]));
	    }
	    break;
	  default:
	    break;
	}

/*	These only affect you if they still live */

	if(malive && !mon->mcan && rn2(3)) {

	    switch(ptr->mattk[i].adtyp) {

	      case AD_PLYS:
		if(ptr == &mons[PM_FLOATING_EYE]) {
		    if (!canseemon(mon)) {
			break;
		    }
		    if(mon->mcansee) {
			if (ureflects("%s gaze is reflected by your %s.",
				    s_suffix(Monnam(mon))))
			    ;
			else if (Free_action)
			    You("momentarily stiffen under %s gaze!",
				    s_suffix(mon_nam(mon)));
			else {
			    You("are frozen by %s gaze!",
				  s_suffix(mon_nam(mon)));
			    nomul((ACURR(A_WIS) > 12 || rn2(4)) ? -tmp : -127, "frozen by a monster's gaze");
			}
		    } else {
			pline("%s cannot defend itself.",
				Adjmonnam(mon,"blind"));
			if(!rn2(500)) change_luck(-1);
		    }
		} else if (Free_action) {
		    You("momentarily stiffen.");
		} else { /* gelatinous cube */
		    You("are frozen by %s!", mon_nam(mon));
	    	    nomovemsg = 0;	/* default: "you can move again" */
		    nomul(-tmp, "frozen by a monster");
		    exercise(A_DEX, FALSE);
		}
		break;
	      case AD_COLD:		/* brown mold or blue jelly */
		if(monnear(mon, u.ux, u.uy)) {
		    if(how_resistant(COLD_RES) == 100) {
				shieldeff(u.ux, u.uy);
				monstseesu(M_SEEN_COLD);
				You_feel("a mild chill.");
				ugolemeffects(AD_COLD, tmp);
				break;
		    }
		    You("are suddenly very cold!");
			 tmp = resist_reduce(tmp,COLD_RES);
		    mdamageu(mon, tmp);
		/* monster gets stronger with your heat! */
		    mon->mhp += tmp / 2;
		    if (mon->mhpmax < mon->mhp) mon->mhpmax = mon->mhp;
		/* at a certain point, the monster will reproduce! */
		    if(mon->mhpmax > ((int) (mon->m_lev+1) * 8))
			(void)split_mon(mon, &youmonst);
		}
		break;
	      case AD_STUN:		/* specifically yellow mold */
		if(!Stunned)
		    make_stunned((long)tmp, TRUE);
		break;
	      case AD_SLEE:		/* specifically orange mold */
		if (monnear(mon, u.ux, u.uy) && multi >= 0) {
		    if (how_resistant(SLEEP_RES) == 100) {
			shieldeff(u.ux, u.uy);
			monstseesu(M_SEEN_SLEEP);
			You("yawn as drowsy spores settle on you.");
		    } else {
			You("are put to sleep by %s spores!",
			    s_suffix(mon_nam(mon)));
			fall_asleep(-resist_reduce(rnd(10), SLEEP_RES), TRUE);
		    }
		}
		break;
	      case AD_FIRE:
				if(monnear(mon, u.ux, u.uy)) {
					if(how_resistant(FIRE_RES) == 100) {
						shieldeff(u.ux, u.uy);
						monstseesu(M_SEEN_FIRE);
						You_feel("mildly warm.");
						ugolemeffects(AD_FIRE, tmp);
						break;
					}
					You("are suddenly very hot!");
					tmp = resist_reduce(tmp,FIRE_RES);
					mdamageu(mon, tmp);
				}
				break;
	      case AD_ELEC:
				if(how_resistant(SHOCK_RES) == 100) {
					shieldeff(u.ux, u.uy);
					monstseesu(M_SEEN_ELEC);
					You_feel("a mild tingle.");
					ugolemeffects(AD_ELEC, tmp);
					break;
				} 
				You("are jolted with electricity!");
				/* a monster-level-scaled passive shock (the
				   energy vortex) does half as many dice */
				if (!ptr->mattk[i].damn && ptr->mattk[i].damd)
				    tmp = d((int)mon->m_lev / 2 + 1,
					    (int)ptr->mattk[i].damd);
				tmp = resist_reduce(tmp,SHOCK_RES);
				mdamageu(mon, tmp);
				break;
			case AD_DISE:	/* gray fungus or Juiblex, for now */
				if (mon->data == &mons[PM_JUIBLEX])
				{
					if (Sick_resistance) {
						You("are sprayed with a vile ichor, but it doesn't hurt at all.");
					} else {
						You("are sprayed with a vile ichor!");
						make_sick(20, "the blood of Juiblex", TRUE, SICK_NONVOMITABLE);
					}
				} else {
					if (Sick_resistance) {
						You("are covered with botulism spores, but they seem to be inert.");
					} else {
						You("are covered with botulism spores!");
						mdamageu(mon, tmp);
						make_sick(20, "bad case of botulism", TRUE, SICK_NONVOMITABLE);
					}
				}
				break;
	      default:
		break;
	    }
	}
	return(malive | mhit);
}

/*
 * Special (passive) attacks on an attacking object by monsters done here.
 * Assumes the attack was successful.
 */
void
passive_obj(mon, obj, mattk)
register struct monst *mon;
register struct obj *obj;	/* null means pick uwep, uswapwep or uarmg */
struct attack *mattk;		/* null means we find one internally */
{
	register struct permonst *ptr = mon->data;
	register int i, j;

	/* if caller hasn't specified an object, use uwep, uswapwep or uarmg */
	if (!obj) {
	    obj = (u.twoweap && uswapwep && !rn2(2)) ? uswapwep : uwep;
	    if (!obj && mattk->adtyp == AD_ENCH)
		obj = uarmg;		/* no weapon? then must be gloves */
	    if (!obj) return;		/* no object to affect */
	}

	/* if caller hasn't specified an attack, find one */
	if (!mattk) {
	    for(i = 0; ; i++) {
		if(i >= NATTK) return;	/* no passive attacks */
		if(ptr->mattk[i].aatyp == AT_NONE) break; /* try this one */
	    }
	    /* a monster with several passive attacks (Juiblex) may have one
	       that matters to a weapon after one that does not */
	    for (j = i; j < NATTK; j++)
		if (ptr->mattk[j].aatyp == AT_NONE &&
		    (ptr->mattk[j].adtyp == AD_ACID ||
		     ptr->mattk[j].adtyp == AD_RUST ||
		     ptr->mattk[j].adtyp == AD_CORR ||
		     ptr->mattk[j].adtyp == AD_ENCH)) { i = j; break; }
	    mattk = &(ptr->mattk[i]);
	}

	switch(mattk->adtyp) {

	case AD_ACID:
	    if(!rn2(6)) {
		_erode_obj(obj,AD_ACID);
	    }
	    break;
	case AD_RUST:
	    if(!mon->mcan) {
		_erode_obj(obj,AD_RUST);
	    }
	    break;
	case AD_CORR:
	    if(!mon->mcan) {
		_erode_obj(obj,AD_ACID);
	    }
	    break;
	case AD_ENCH:
	    if (!mon->mcan) {
		if (drain_item(obj) && carried(obj) &&
		    (obj->known || obj->oclass == ARMOR_CLASS)) {
		    Your("%s less effective.", aobjnam(obj, "seem"));
	    	}
	    	break;
	    }
	  default:
	    break;
	}

	/* erode_obj might have made it go away */
	if (obj && carried(obj)) update_inventory();
}

/* Note: caller must ascertain mtmp is mimicking... */
void
stumble_onto_mimic(mtmp)
struct monst *mtmp;
{
	const char *fmt = "Wait!  That's %s!",
		   *generic = "a monster",
		   *what = 0;

	if(!u.ustuck && !mtmp->mflee && dmgtype(mtmp->data,AD_STCK))
	    u.ustuck = mtmp;

	if (Blind) {
	    if (!Blind_telepat)
		what = generic;		/* with default fmt */
	    else if (mtmp->m_ap_type == M_AP_MONSTER)
		what = a_monnam(mtmp);	/* differs from what was sensed */
	} else {
	    int glyph = levl[u.ux+u.dx][u.uy+u.dy].glyph;

	    if (glyph_is_cmap(glyph) &&
		    (glyph_to_cmap(glyph) == S_hcdoor ||
		     glyph_to_cmap(glyph) == S_vcdoor))
		fmt = "The door actually was %s!";
	    else if (glyph_is_object(glyph) &&
		    glyph_to_obj(glyph) == GOLD_PIECE)
		fmt = "That gold was %s!";

	    /* cloned Wiz starts out mimicking some other monster and
	       might make himself invisible before being revealed */
	    if (mtmp->minvis && !See_invisible)
		what = generic;
	    else
		what = a_monnam(mtmp);
	}
	if (what) pline(fmt, what);

	wakeup(mtmp);	/* clears mimicking */
}

STATIC_OVL void
nohandglow(mon)
struct monst *mon;
{
	char *hands=makeplural(body_part(HAND));

	if (!u.umconf || mon->mconf) return;
	if (u.umconf == 1) {
		if (Blind)
			Your("%s stop tingling.", hands);
		else
			Your("%s stop glowing %s.", hands, hcolor(NH_RED));
	} else {
		if (Blind)
			pline_The("tingling in your %s lessens.", hands);
		else
			Your("%s no longer glow so brightly %s.", hands,
				hcolor(NH_RED));
	}
	u.umconf--;
}

int
flash_hits_mon(mtmp, otmp)
struct monst *mtmp;
struct obj *otmp;	/* source of flash */
{
	int tmp, amt, res = 0, useeit = canseemon(mtmp);

	if (mtmp->msleeping) {
	    mtmp->msleeping = 0;
	    if (useeit) {
		pline_The("flash awakens %s.", mon_nam(mtmp));
		res = 1;
	    }
	} else if (mtmp->data->mlet != S_LIGHT) {
	    if (!resists_blnd(mtmp)) {
		tmp = dist2(otmp->ox, otmp->oy, mtmp->mx, mtmp->my);
		if (useeit) {
		    pline("%s is blinded by the flash!", Monnam(mtmp));
		    res = 1;
		}
		if (mtmp->data == &mons[PM_GREMLIN]) {
		    /* Rule #1: Keep them out of the light. */
		    amt = otmp->otyp == WAN_LIGHT ? d(1 + otmp->spe, 4) :
		          rn2(min(mtmp->mhp,4));
		    pline("%s %s!", Monnam(mtmp), amt > mtmp->mhp / 2 ?
			  "wails in agony" : "cries out in pain");
		    if (damage_mon(mtmp,amt,AD_BLND)) {
			if (flags.mon_moving)
			    monkilled(mtmp, (char *)0, AD_BLND);
			else
			    killed(mtmp);
		    } else if (cansee(mtmp->mx,mtmp->my) && !canspotmon(mtmp)){
			map_invisible(mtmp->mx, mtmp->my);
		    }
		}
		if (mtmp->mhp > 0) {
		    if (!flags.mon_moving) setmangry(mtmp);
		    if (tmp < 9 && !mtmp->isshk && rn2(4)) {
			if (rn2(4))
			    monflee(mtmp, rnd(100), FALSE, TRUE);
			else
			    monflee(mtmp, 0, FALSE, TRUE);
		    }
		    mtmp->mcansee = 0;
		    mtmp->mblinded = (tmp < 3) ? 0 : rnd(1 + 50/tmp);
		}
	    }
	}
	return res;
}

/*uhitm.c*/
