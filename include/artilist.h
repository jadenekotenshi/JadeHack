/*	SCCS Id: @(#)artilist.h 3.4	2003/02/12	*/
/* Copyright (c) Stichting Mathematisch Centrum, Amsterdam, 1985. */
/* NetHack may be freely redistributed.  See license for details. */

#ifdef MAKEDEFS_C
/* in makedefs.c, all we care about is the list of names */

#define A(nam,typ,s1,s2,mt,atk,dfn,cry,inv,al,cl,rac,cost) nam

static const char *artifact_names[] = {
#else
/* in artifact.c, set up the actual artifact list structure */

#define A(nam,typ,s1,s2,mt,atk,dfn,cry,inv,al,cl,rac,cost) \
 { typ, nam, s1, s2, mt, atk, dfn, cry, inv, al, cl, rac, cost }

#define     NO_ATTK	{0,0,0,0}		/* no attack */
#define     NO_CARY	{0,0,0,0}		/* no carry effects */
#define     DFNS(c)	{0,c,0,0}
#define     CARY(c)	{0,c,0,0}
#define     PHYS(a,b)	{0,AD_PHYS,a,b}		/* physical */
#define     DRLI(a,b)	{0,AD_DRLI,a,b}		/* life drain */
#define     COLD(a,b)	{0,AD_COLD,a,b}
#define     FIRE(a,b)	{0,AD_FIRE,a,b}
#define     ELEC(a,b)	{0,AD_ELEC,a,b}		/* electrical shock */
#define     STUN(a,b)	{0,AD_STUN,a,b}		/* magical attack */
#define		DRST(a,b)	{0,AD_DRST,a,b}		/* poison attack */

STATIC_OVL NEARDATA struct artifact artilist[] = {
#endif	/* MAKEDEFS_C */

/* Artifact cost rationale:
 * 1.  The more useful the artifact, the better its cost.
 * 2.  Quest artifacts are highly valued.
 * 3.  Chaotic artifacts are inflated due to scarcity (and balance).
 */


/*  dummy element #0, so that all interesting indices are non-zero */
A("",				STRANGE_OBJECT,
	0, 0, 0, NO_ATTK, SPDF_NONE, NO_CARY, 0, A_NONE, NON_PM, NON_PM, 0L ),

A("Excalibur",			LONG_SWORD,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_SEEK|SPFX_DEFN|SPFX_INTEL|SPFX_SEARCH),0,0,
	PHYS(5,10),	SPDF_DRAIN,	NO_CARY,	0, A_LAWFUL, PM_KNIGHT, NON_PM, 4000L ),
/* 
 * The Knight needed a chaotic longsword to obtain, since Excalibur
 * will be restricted from him...  It is also an ordinary random artifact
 * (no SPFX_NOGEN), so any chaotic character can find or be given it.
*/
A("Dirge",			LONG_SWORD,
	(SPFX_ATTK|SPFX_RESTR|SPFX_DEFN|SPFX_INTEL),0,0,
	DRST(5,0),	SPDF_DRAIN,	NO_CARY,	0, A_CHAOTIC, NON_PM, NON_PM, 3000L ),
/*
 *	Stormbringer only has a 2 because it can drain a level,
 *	providing 8 more.
 */
A("Stormbringer",		RUNESWORD,
	(SPFX_RESTR|SPFX_ATTK|SPFX_DEFN|SPFX_INTEL|SPFX_DRLI), 0, 0,
	DRLI(5,2),	SPDF_DRAIN,	NO_CARY,	0, A_CHAOTIC, NON_PM, NON_PM, 8000L ),
/*
 * Lifestealer gets the same restrictions as Stormy, but it's designed
 * to be generated in Vlad's hands anyway, so this isn't such a big deal.
 * It's two-handed so players (hopefully) won't really want to use it...
 */
A("Lifestealer",		GREATSWORD,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_ATTK|SPFX_DEFN|SPFX_INTEL|SPFX_DRLI), 0, 0,
	DRLI(5,2),	SPDF_DRAIN,	NO_CARY,	0, A_CHAOTIC, NON_PM, NON_PM, 8000L ),
/*
 *	Mjollnir will return to the hand of the wielder when thrown
 *	if the wielder is a Valkyrie wearing Gauntlets of Power.
 */
A("Mjollnir",			WAR_HAMMER,		/* Mjo:llnir */
	(SPFX_RESTR|SPFX_ATTK|SPFX_DEFN),  0, 0,
	ELEC(5,24),	SPDF_ELEC,	NO_CARY,	LIGHTNING_BLAST, A_NEUTRAL, PM_VALKYRIE, NON_PM, 4000L ),

A("Cleaver",			BATTLE_AXE,
	SPFX_RESTR, 0, 0,
	PHYS(3,6),	SPDF_NONE,	NO_CARY,	0, A_NEUTRAL, PM_BARBARIAN, NON_PM, 1500L ),

/*
 *	Grimtooth (as in NetHack 5.0): warns of elves, but its damage bonus
 *	applies to everything (special case in spec_dbon()).  Permanently
 *	poisoned, protects from poison when wielded, and can fling venom
 *	when invoked.
 */
A("Grimtooth",			ORCISH_DAGGER,
	(SPFX_RESTR|SPFX_WARN|SPFX_DFLAG2), 0, M2_ELF,
	PHYS(2,6),	SPDF_POISON,	NO_CARY,	FLING_POISON, A_CHAOTIC, NON_PM, PM_ORC, 1200L ),
/*
 *	Orcrist and Sting have same alignment as elves.
 *	The combination of SPFX_WARN and M2_something on an artifact
 *	will trigger EWarn_of_mon for all monsters that have the appropriate
 *	M2_something flags.  In Sting's case it will trigger EWarn_of_mon
 *	for M2_SPIDER monsters; in Orcrist, for M2_ORC.
 */
A("Orcrist",			ELVEN_BROADSWORD,
	(SPFX_WARN|SPFX_DCLAS), 0, S_ORC,
	PHYS(5,8),	SPDF_NONE,	NO_CARY,	0, A_CHAOTIC, NON_PM, PM_ELF, 2000L ),

A("Sting",			ELVEN_DAGGER,
	(SPFX_WARN|SPFX_DCLAS), 0, S_SPIDER,
	PHYS(5,3),	SPDF_NONE,	NO_CARY,	0, A_CHAOTIC, NON_PM, PM_ELF, 800L ),
/*
 *	Glamdring, the other elven blade of Gondolin: a lawful elven broadsword
 *	(not self-willed, not restricted, so anyone may use it and it can be
 *	made by naming an elven broadsword).  +d5 to hit and +d6 damage against
 *	chaotic monsters (spec_applies(): not neutral, not unaligned), and it
 *	warns of orcs, imps and demons while wielded (S_ORCDEMON, hack.h).
 *	Orcrist hits harder (d8) but only orcs.
 */
A("Glamdring",			ELVEN_BROADSWORD,
	(SPFX_WARN|SPFX_DCHAOS), 0, S_ORCDEMON,
	PHYS(5,6),	SPDF_NONE,	NO_CARY,	0, A_LAWFUL, NON_PM, NON_PM, 2000L ),
/*
 *	Magicbane is a bit different!  Its magic fanfare
 *	unbalances victims in addition to doing some damage.
 */
A("Magicbane",			ATHAME,
	(SPFX_RESTR|SPFX_ATTK|SPFX_DEFN), 0, 0,
	STUN(3,4),	SPDF_MAGIC,	NO_CARY,	0, A_NEUTRAL, PM_WIZARD, NON_PM, 3500L ),

/*
 *	The Boline of Cerridwen: a witch's white-handled sickle.  A flat
 *	d5 to hit and d10 damage against everything, and it helps healing
 *	and enchantment spells when wielded (spell.c).  #invoke brews a
 *	potion (see arti_invoke).  The Witch's first sacrifice gift, in her own
 *	alignment (hack_artifacts); neutral for everyone else.
 */
A("The Boline of Cerridwen",	SICKLE,
	(SPFX_RESTR), 0, 0,
	PHYS(5,10),	SPDF_NONE,	NO_CARY,
	CREATE_POTION,	A_NEUTRAL, PM_WITCH, NON_PM, 4000L ),

A("Frost Brand",		BROADSWORD,
	(SPFX_RESTR|SPFX_ATTK|SPFX_DEFN), 0, 0,
	COLD(5,0),	SPDF_COLD,	NO_CARY,	ICE_BLAST, A_NONE, NON_PM, NON_PM, 3000L ),

A("Fire Brand",			BROADSWORD,
	(SPFX_RESTR|SPFX_ATTK|SPFX_DEFN), 0, 0,
	FIRE(5,0),	SPDF_FIRE,	NO_CARY,	FIRE_BLAST, A_NONE, NON_PM, NON_PM, 3000L ),

A("Dragonbane",			DWARVISH_SPEAR,
	(SPFX_WARN|SPFX_RESTR|SPFX_DCLAS), 0, S_DRAGON,
	PHYS(5,4),	SPDF_ELEMENTAL,	NO_CARY,	0, A_NONE, NON_PM, NON_PM, 1500L ),

A("Demonbane",			SILVER_MACE,
	(SPFX_WARN|SPFX_RESTR|SPFX_DCLAS), 0, S_DEMON,
	PHYS(5,4),	SPDF_NONE,	NO_CARY,	0, A_LAWFUL, PM_PRIEST, NON_PM, 2500L ),

/* Werebane is a ring of protection from shape changers now: worn, it warns
   of lycanthropes and gives double damage (with any weapon), a silver
   sear and, on a critical hit, a fair chance of killing them outright
   (see werebane_worn() and hmon_hitmon()) */
A("Werebane",			RIN_PROTECTION_FROM_SHAPE_CHAN,
	(SPFX_WARN|SPFX_RESTR|SPFX_DCLAS|SPFX_POLYC), 0, S_WERE,
	PHYS(5,4),	SPDF_WERE,	NO_CARY,	0, A_NONE, NON_PM, NON_PM, 1500L ),

/* Grayswandir: +d5 to hit and +2d8 damage against everything (it used to
   double the damage; the flat 2d8 is in spec_dbon()) */
A("Grayswandir",		SILVER_SABER,
	(SPFX_RESTR|SPFX_HALRES), 0, 0,
	PHYS(5,16),	SPDF_NONE,	NO_CARY,	0, A_LAWFUL, NON_PM, NON_PM, 8000L ),

A("Giantslayer",		SLING,
	(SPFX_WARN|SPFX_RESTR|SPFX_DCLAS|SPFX_STR), 0, S_GIANT,
	PHYS(5,8),	SPDF_NONE,	NO_CARY,	0, A_NEUTRAL, NON_PM, NON_PM, 1200L ),

A("Ogresmasher",		WAR_HAMMER,
	(SPFX_WARN|SPFX_RESTR|SPFX_DCLAS|SPFX_CON), 0, S_OGRE,
	PHYS(5,4),	SPDF_NONE,	NO_CARY,	0, A_NONE, NON_PM, NON_PM, 1200L ),

A("Trollsbane",			MORNING_STAR,
	(SPFX_WARN|SPFX_RESTR|SPFX_DCLAS|SPFX_REGEN), 0, S_TROLL,
	PHYS(5,4),	SPDF_NONE,	NO_CARY,	0, A_NONE, NON_PM, NON_PM, 1200L ),
/*
 *	Two problems:  1) doesn't let trolls regenerate heads,
 *	2) doesn't give unusual message for 2-headed monsters (but
 *	allowing those at all causes more problems than worth the effort).
 */
A("Vorpal Blade",		LONG_SWORD,
	(SPFX_RESTR|SPFX_BEHEAD), 0, 0,
	PHYS(5,1),	SPDF_NONE,	NO_CARY,	0, A_NEUTRAL, NON_PM, NON_PM, 4000L ),
/*
 *	(Snickersnee, now Kiku-Ichimonji, does 2d6; see spec_dbon().)
 *	Ah, never shall I forget the cry,
 *		or the shriek that shrieked he,
 *	As I gnashed my teeth, and from my sheath
 *		I drew my Snickersnee!
 *			--Koko, Lord high executioner of Titipu
 *			  (From Sir W.S. Gilbert's "The Mikado")
 */
A("Kiku-Ichimonji",		KATANA,
	SPFX_RESTR, 0, 0,
	PHYS(5,6),	SPDF_NONE,	NO_CARY,	0, A_LAWFUL, PM_SAMURAI, NON_PM, 1200L ),

A("Sunsword",			SILVER_LONG_SWORD,
	(SPFX_WARN|SPFX_RESTR|SPFX_DCLAS), 0, S_UNDEAD,
	PHYS(5,4),	SPDF_BLIND,	NO_CARY,	0, A_LAWFUL, NON_PM, NON_PM, 1500L ),

A("Keolewa",CLUB,
	SPFX_RESTR, 0, 0,
	PHYS(5,10), SPDF_NONE, NO_CARY, 0, A_NEUTRAL, PM_CAVEMAN, NON_PM, 1000L ),

/*
 *	JadeHack originals.  The flat damage bonuses (+4, +10) and Gungnir's
 *	flat +5 to-hit are applied in spec_dbon()/spec_abon(); the damd value
 *	here only has to be non-zero.  Luck Blade is a luckstone while carried
 *	(SPFX_LUCK), Quicksilver gives Super Fast (speed 24) when wielded (SPFX_FAST),
 *	Ravenbrand blocks blindness (SPDF_BLIND); the rest is in artifact_hit().
 */
A("Luck Blade",			SHORT_SWORD,
	(SPFX_RESTR|SPFX_LUCK), 0, 0,
	PHYS(5,4),	SPDF_NONE,	NO_CARY,	0, A_NEUTRAL, NON_PM, NON_PM, 3000L ),

A("Quicksilver",		SILVER_SHORT_SWORD,
	(SPFX_RESTR|SPFX_FAST), 0, 0,
	PHYS(5,4),	SPDF_NONE,	NO_CARY,	0, A_NEUTRAL, NON_PM, NON_PM, 3500L ),

A("Ravenbrand",			SCIMITAR,
	SPFX_RESTR, 0, 0,
	PHYS(5,10),	SPDF_BLIND,	NO_CARY,	0, A_NEUTRAL, NON_PM, NON_PM, 3500L ),

A("Pernicimordax",		CRYSTEEL_FALCHION,
	(SPFX_RESTR|SPFX_ATTK), 0, 0,
	COLD(5,4),	SPDF_NONE,	NO_CARY,	TIMED_COLD_RES, A_NEUTRAL, NON_PM, NON_PM, 3500L ),

/*
 *	Dramborleg (as in EvilHack): warns of demons, but its +d8 to hit and
 *	+d8 damage apply to everything, and it kills balrogs outright.
 */
A("Dramborleg",			DWARVISH_BEARDED_AXE,
	(SPFX_RESTR|SPFX_INTEL|SPFX_WARN|SPFX_DFLAG2), 0, M2_DEMON,
	PHYS(8,8),	SPDF_MAGIC,	NO_CARY,	0, A_LAWFUL, NON_PM, NON_PM, 9000L ),

/*
 *	Mouser's Scalpel (as in Hack'EM): +5 to hit, +1 damage, and each hit
 *	may strike again for +d8+1+enchantment (see artifact_hit()).
 */
A("Mouser's Scalpel",		RAPIER,
	SPFX_RESTR, 0, 0,
	PHYS(5,1),	SPDF_NONE,	NO_CARY,	0, A_NEUTRAL, NON_PM, NON_PM, 600L ),

A("Spineseeker",		STILETTO,
	SPFX_RESTR, 0, 0,
	PHYS(5,4),	SPDF_NONE,	NO_CARY,	0, A_CHAOTIC, PM_ROGUE, NON_PM, 2500L ),

A("Gungnir",			SPEAR,
	SPFX_RESTR, 0, 0,
	PHYS(5,10),	SPDF_NONE,	NO_CARY,	0, A_NEUTRAL, NON_PM, NON_PM, 5000L ),

/*
 *	Claiomh Solais: a lawful falchion that shines like Sunsword
 *	(artifact_light()), +d5 to hit and +d10 damage against everything,
 *	and polymorph control while wielded.  Not self-willed.
 */
A("Claiomh Solais",		FALCHION,
	(SPFX_RESTR|SPFX_POLYC), 0, 0,
	PHYS(5,10),	SPDF_NONE,	NO_CARY,	0, A_LAWFUL, NON_PM, NON_PM, 4500L ),

/*
 *	Ichigeki: +d3 to hit, +d6 damage against everything, and a 1 in 20
 *	chance per hit to strike a fatal weakness (see artifact_hit()).  It is
 *	the first sacrifice gift of a Ninja (in the Ninja's alignment, see
 *	hack_artifacts()); otherwise neutral.
 */
A("Ichigeki",			DAGGER,
	SPFX_RESTR, 0, 0,
	PHYS(3,6),	SPDF_NONE,	NO_CARY,	0, A_NEUTRAL, PM_NINJA, NON_PM, 3500L ),

/*
 *	Narya and Nenya: unaligned rings whose base ring is chosen after the
 *	ring appearances are shuffled (fix_lotr_rings() in artifact.c); the
 *	otyp given here is only the fallback.  Their spell, damage and
 *	Charisma effects are in spell.c and uhitm.c via ring_spell_free(),
 *	lotr_ring_damage() and lotr_cha_bonus(); the resistance comes from the
 *	defn field (skipped when the base ring already confers it).  The
 *	damage bonus is one d10 however many of the two rings are worn.
 */
A("Narya",			RIN_FIRE_RESISTANCE,
	SPFX_RESTR, 0, 0,
	NO_ATTK,	SPDF_FIRE,	NO_CARY,	0, A_NONE, NON_PM, NON_PM, 5000L ),

A("Nenya",			RIN_COLD_RESISTANCE,
	SPFX_RESTR, 0, 0,
	NO_ATTK,	SPDF_COLD,	NO_CARY,	0, A_NONE, NON_PM, NON_PM, 5000L ),

/*
 *	The Wallet of Perseus (as in SLASH'EM): an unaligned bag of holding
 *	that shrinks its contents even more (see bag_contents_weight()).  A
 *	random or level-file bag of holding (Sokoban's, Perseus's on
 *	Medusa's level) becomes it one time in twenty (mksobj()); it is
 *	also a sacrifice gift (never the first one), a wish, or from bones.
 */
A("The Wallet of Perseus",	BAG_OF_HOLDING,
	SPFX_RESTR, 0, 0,
	NO_ATTK,	SPDF_NONE,	NO_CARY,	0, A_NONE, NON_PM, NON_PM, 10000L ),

/*
 *	Reaver (after dNetHack): the Pirate's crowning gift, a cutlass.
 *	+d5 to hit and +2d8 damage against
 *	everything (see spec_dbon()), and a Pirate who hits sometimes
 *	snatches an item from the target (see artifact_hit()).
 */
A("Reaver",			CUTLASS,
	(SPFX_NOGEN|SPFX_RESTR), 0, 0,
	PHYS(5,16),	SPDF_NONE,	NO_CARY,	0, A_CHAOTIC, PM_PIRATE, NON_PM, 4000L ),

/*
 *	The Marauder's Map (after dNetHack): a scroll of magic mapping that
 *	is never used up.  Reading it works like the clairvoyance spell;
 *	#invoke senses the artifacts on the level.  It is the only
 *	sacrifice gift a Pirate can receive.  While a Pirate carries it,
 *	objects are four times as likely to be generated as artifacts.
 */
A("The Marauder's Map",		SCR_MAGIC_MAPPING,
	SPFX_RESTR, 0, 0,
	NO_ATTK,	SPDF_NONE,	NO_CARY,	DETECT_ARTIFACTS, A_CHAOTIC, PM_PIRATE, NON_PM, 2500L ),

/*
 *	Yoichi no Yumi: a lawful yumi (randomly generated, but never a gift);
 *	ya fired from it get +d10 to hit and +d12 damage (dothrow.c, uhitm.c),
 *	and #invoke makes 2d12 ya matching its blessing and enchantment.
 */
A("Yoichi no Yumi",		YUMI,
	SPFX_RESTR, 0, 0,
	NO_ATTK,	SPDF_NONE,	NO_CARY,	CREATE_YA, A_LAWFUL, NON_PM, NON_PM, 4000L ),

/*
 *	Plague (after SLASH'EM): a chaotic orcish bow.  Arrows fired from it get
 *	+5 to hit (dothrow.c) and +d8 damage (uhitm.c), and are poisoned as
 *	they leave the string (dothrow.c).  Wielding it confers sickness
 *	resistance (defends(AD_DISE) in youprop.h).
 */
A("Plague",			ORCISH_BOW,
	SPFX_RESTR, 0, 0,
	NO_ATTK,	SPDF_SICK,	NO_CARY,	0, A_CHAOTIC, NON_PM, NON_PM, 3500L ),

/*
 *	Heartseeker: a neutral elven bow that is not self-willed.  Arrows fired
 *	from it get +5 to hit (dothrow.c) and +d8 damage (uhitm.c), and count as
 *	blessed and silver against what they hit while remaining whatever they
 *	really are (heartseeker_shot() in weapon.c).  Silver arrows fired from
 *	it have an even chance of one extra shot (dothrow.c).
 */
A("Heartseeker",		ELVEN_BOW,
	SPFX_RESTR, 0, 0,
	NO_ATTK,	SPDF_NONE,	NO_CARY,	0, A_NEUTRAL, NON_PM, NON_PM, 4000L ),

/*
 *	Mirrorbright: a neutral shield of reflection (so it reflects), with
 *	hallucination resistance while worn, no spellcasting penalty (spell.c,
 *	as for Aegis), one point better base AC (ARM_BONUS in hack.h) and a weak light source (radius 1, lit while worn: see
 *	artifact_light(), Shield_on() and Shield_off()).
 */
A("Mirrorbright",		SHIELD_OF_REFLECTION,
	(SPFX_RESTR|SPFX_HALRES), 0, 0,
	NO_ATTK,	SPDF_NONE,	NO_CARY,	0, A_NEUTRAL, NON_PM, NON_PM, 3000L ),

/*
 *	Frostbite: a neutral crossbow.  Cold resistance while wielded; bolts
 *	fired from it get +5 to hit (dothrow.c) and +d8 damage (uhitm.c), and
 *	a bolt that hits adds 2d6 cold damage to its target and sends 2d6 into
 *	each hostile monster next to the target (frost_burst() in dothrow.c).
 */
A("Frostbite",			CROSSBOW,
	SPFX_RESTR, 0, 0,
	NO_ATTK,	SPDF_COLD,	NO_CARY,	0, A_NEUTRAL, NON_PM, NON_PM, 3500L ),

/*
 *	Durandal: a lawful broadsword, the first sacrifice gift of a lawful
 *	Knight (the role field makes mk_artifact() pick it for them).  +d5 to
 *	hit and +d10 damage against anything that is not lawful.  In the off hand
 *	it is accepted only beside Excalibur (artifact_offhand_ok()).  Weaker
 *	than Kiku-Ichimonji on purpose: Excalibur is easy for a Knight to get,
 *	and the two together are strong.
 */
A("Durandal",			BROADSWORD,
	(SPFX_RESTR|SPFX_DALIGN), 0, 0,
	PHYS(5,10),	SPDF_NONE,	NO_CARY,	0, A_LAWFUL, PM_KNIGHT, NON_PM, 3000L ),

/*
 *	Arcanos Guard: a neutral crystal cuirass, the first sacrifice gift of
 *	a Healer (and also a random find).  Energy regeneration while worn, four
 *	points off the spellcasting penalty (spell.c), and #invoke sends a burst
 *	of arcane force into every hostile monster next to you (arcane_burst()
 *	in artifact.c).
 */
A("Arcanos Guard",		CRYSTAL_CUIRASS,
	(SPFX_RESTR|SPFX_EREGEN), 0, 0,
	NO_ATTK,	SPDF_NONE,	NO_CARY,	ARCANE_BURST, A_NEUTRAL, PM_HEALER, NON_PM, 4000L ),

/*
 *	Kusanagi: a neutral broadsword (the samurai call it a ninja-to), the
 *	first sacrifice gift of a neutral Samurai (a lawful one gets
 *	Kiku-Ichimonji); it may also turn up at random.  +d10 damage against
 *	everything and double
 *	damage against snakes, dragons and other serpentine monsters (see
 *	artifact_hit()); fire and poison resistance while wielded; it cuts
 *	through spider webs (dotrap()); #invoke works like a wand of wind.
 */
A("Kusanagi",			BROADSWORD,
	SPFX_RESTR, 0, 0,
	PHYS(0,10),	(SPDF_FIRE|SPDF_POISON),	NO_CARY,	WIND_BLAST, A_NEUTRAL, PM_SAMURAI, NON_PM, 4000L ),

/*
 *	Aegis: a lawful dwarvish roundshield, only available as the crowning
 *	gift of a lawful Healer (gcrownu()) or by wishing.  Reflection and
 *	stoning resistance (set_artifact_intrinsic()), shock resistance (defn),
 *	magic cancellation 3 (magic_negation()) and a chance to terrify what
 *	it bashes (shield_bash()).  #invoke gives the ward status (AEGIS_WARD).
 *	Not self-willed.
 */
A("Aegis",			DWARVISH_ROUNDSHIELD,
	(SPFX_NOGEN|SPFX_RESTR), 0, 0,
	NO_ATTK,	SPDF_ELEC,	NO_CARY,	AEGIS_WARD, A_LAWFUL, NON_PM, NON_PM, 4000L ),

/*
 *	Vilya: shock and disintegration resistance, warning (spfx) and magical
 *	breathing (set_artifact_intrinsic()); an Intelligence-based AC bonus
 *	(find_ac()), +1 HP regeneration (moveloop) and failure-free healing
 *	spells (spell.c).  Base ring chosen in fix_lotr_rings().
 */
A("Vilya",			RIN_PROTECTION,
	(SPFX_RESTR|SPFX_WARN), 0, 0,
	NO_ATTK,	(SPDF_ELEC|SPDF_DISINT),	NO_CARY,	0, A_NONE, NON_PM, NON_PM, 5000L ),

/*
 *	The artifacts for the quest dungeon, all self-willed.
 */

A("The Orb of Detection",	CRYSTAL_BALL,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL), (SPFX_ESP|SPFX_HSPDAM), 0,
	NO_ATTK,	SPDF_NONE,	CARY(AD_MAGM),
	INVIS,		A_LAWFUL, PM_ARCHEOLOGIST, NON_PM, 2500L ),

A("The Heart of Ahriman",	LUCKSTONE,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL), SPFX_STLTH, 0,
	/* this stone does double damage if used as a projectile weapon */
	PHYS(5,0),	SPDF_NONE,	NO_CARY,
	LEVITATION,	A_NEUTRAL, PM_BARBARIAN, NON_PM, 2500L ),

A("The Sceptre of Might",	MACE,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL|SPFX_DALIGN), 0, 0,
	PHYS(5,0),	SPDF_NONE,	CARY(AD_MAGM),
	CONFLICT,	A_LAWFUL, PM_CAVEMAN, NON_PM, 2500L ),

#if 0	/* OBSOLETE */
A("The Palantir of Westernesse",	CRYSTAL_BALL,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL),
		(SPFX_ESP|SPFX_REGEN|SPFX_HSPDAM), 0,
	NO_ATTK,	NO_DFNS,	NO_CARY,
	TAMING,		A_CHAOTIC, NON_PM , PM_ELF, 8000L ),
#endif

A("The Staff of Aesculapius",	QUARTERSTAFF,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_ATTK|SPFX_INTEL|SPFX_DRLI|SPFX_REGEN), 0,0,
	DRLI(0,0),	SPDF_DRAIN,	NO_CARY,
	HEALING,	A_NEUTRAL, PM_HEALER, NON_PM, 5000L ),

A("The Magic Mirror of Merlin", MIRROR,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL|SPFX_SPEAK|SPFX_REFLECT), 
	(SPFX_REFLECT|SPFX_ESP|SPFX_HSPDAM), 0,
	NO_ATTK,	SPDF_NONE,	NO_CARY,
	0,		A_LAWFUL, PM_KNIGHT, NON_PM, 1500L ),

A("The Eyes of the Overworld",	LENSES,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL|SPFX_XRAY), 0, 0,
	NO_ATTK,	SPDF_NONE,	CARY(AD_MAGM),
	ENLIGHTENING,	A_NEUTRAL,	 PM_MONK, NON_PM, 2500L ),

A("The Mitre of Holiness",	HELM_OF_BRILLIANCE,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_DFLAG2|SPFX_INTEL), 0, M2_UNDEAD,
	NO_ATTK,	SPDF_NONE,	CARY(AD_FIRE),
	ENERGY_BOOST,	A_LAWFUL, PM_PRIEST, NON_PM, 2000L ),

/*
 *	The Besom of Hecate, the Witch's quest artifact: a broom that is always
 *	ridden at Expert (apply.c), is a staff of every school when wielded
 *	(spell.c), and warns of enemies and halves spell damage when carried.
 */
A("The Besom of Hecate", BROOM,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL), (SPFX_WARN|SPFX_HSPDAM), 0,
	PHYS(5,6),	SPDF_NONE,	CARY(AD_MAGM),
	ENERGY_BOOST,	A_NEUTRAL, PM_WITCH, NON_PM, 4000L ),

A("The Longbow of Diana", BOW,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL|SPFX_REFLECT), SPFX_ESP, 0,
	PHYS(5,0),	SPDF_NONE,	NO_CARY,
	CREATE_AMMO, A_CHAOTIC, PM_RANGER, NON_PM, 4000L ),

A("The Master Key of Thievery", SKELETON_KEY,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL|SPFX_SPEAK),
		(SPFX_WARN|SPFX_TCTRL|SPFX_HPHDAM), 0,
	NO_ATTK,	SPDF_NONE,	NO_CARY,
	UNTRAP,		A_CHAOTIC, PM_ROGUE, NON_PM, 3500L ),

A("The Katana of Masamune",	KATANA,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL|SPFX_BEHEAD|SPFX_LUCK), 0, 0,
	PHYS(0,8),	SPDF_NONE,	NO_CARY,
	0,		A_NONE, PM_SAMURAI, NON_PM, 4500L ),

#ifdef TOURIST
A("The Platinum Yendorian Express Card", CREDIT_CARD,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL|SPFX_DEFN),
		(SPFX_ESP|SPFX_HSPDAM), 0,
	NO_ATTK,	SPDF_NONE,	CARY(AD_MAGM),
	CHARGE_OBJ,	A_NEUTRAL, PM_TOURIST, NON_PM, 7000L ),
#endif

A("The Orb of Fate",		CRYSTAL_BALL,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL|SPFX_LUCK),
		(SPFX_WARN|SPFX_HPHDAM), 0,
	NO_ATTK,	SPDF_NONE,	NO_CARY,
	LEV_TELE,	A_NEUTRAL, PM_VALKYRIE, NON_PM, 3500L ),

A("The Eye of the Aethiopica",	AMULET_OF_POWER,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL), (SPFX_ESP|SPFX_HSPDAM), 0,
	NO_ATTK,	SPDF_NONE,	CARY(AD_MAGM),
	CREATE_PORTAL,	A_NEUTRAL, PM_WIZARD, NON_PM, 4000L ),

A("The Lyre of Orpheus",	WOODEN_HARP,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL), 0, 0,
	NO_ATTK,	SPDF_NONE,	CARY(AD_MAGM),
	TAMING,		A_NEUTRAL, PM_BARD, NON_PM, 5000L ),

A("The Treasury of Proteus",	CHEST,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL|SPFX_LUCK), 0, 0,
	NO_ATTK,	SPDF_NONE,	CARY(AD_MAGM),
	SEA_CHANGE,	A_CHAOTIC, PM_PIRATE, NON_PM, 5000L ),

/*
 *	Fuma-itto no Ken, the Ninja's quest artifact: a broadsword (ninja-to).
 *	A flat +5 to hit and +2d8 damage against everything (spec_abon() and
 *	spec_dbon()), and the +2d8 is tripled against a foe that is asleep,
 *	held, blind, fleeing or cannot see you (shadow_strike_foe() in
 *	artifact_hit()).  Half physical damage while wielded, drain resistance
 *	while carried, and #invoke makes shuriken or throws a smoke bomb.
 *	Self-willed.  It may be wielded in the main hand with Kusanagi or
 *	Ichigeki in the off hand (artifact_offhand_ok()).
 */
A("Fuma-itto no Ken",		BROADSWORD,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_INTEL|SPFX_HPHDAM), 0, 0,
	PHYS(5,16),	SPDF_NONE,	CARY(AD_DRLI),
	CREATE_SHURIKEN,	A_CHAOTIC, PM_NINJA, NON_PM, 4000L ),

/*
 *	Vecna's Domain (after EvilHack).  The Sword of Kas, a chaotic
 *	two-handed sword: +d10 to hit, double damage against anything that
 *	is not chaotic and against liches, triple against Vecna, a poisoned
 *	edge (see artifact_hit()), stoning resistance and Strength 25 while
 *	wielded.  It is not restricted, so any alignment may wield it (a
 *	lawful hero pays for the poison in alignment).  The Hand and the Eye of Vecna are Vecna's death drops, one
 *	or the other; neither is ever generated otherwise.
 */
A("The Sword of Kas",		GREATSWORD,
	(SPFX_NOGEN|SPFX_DALIGN), 0, 0,
	PHYS(10,0),	SPDF_NONE,	NO_CARY,	0, A_CHAOTIC, NON_PM, NON_PM, 15000L ),

A("The Hand of Vecna",		LEATHER_GLOVES,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_REGEN), 0, 0,
	NO_ATTK,	(SPDF_COLD|SPDF_DRAIN),	NO_CARY,	0, A_CHAOTIC, NON_PM, NON_PM, 8000L ),

A("The Eye of Vecna",		LENSES,
	(SPFX_NOGEN|SPFX_RESTR|SPFX_ESP|SPFX_SEARCH|SPFX_HALRES), 0, 0,
	NO_ATTK,	SPDF_BLIND,	NO_CARY,	0, A_CHAOTIC, NON_PM, NON_PM, 8000L ),

/*
 *	Lancea Longini, the Spear of Destiny: a lawful silver spear.  Like the
 *	Sword of Kas (but lawful) it gets +d5 to hit and +d12 damage against
 *	anything that is not lawful; see also artifact_hit() (a 50% chance of
 *	destroying an angelic being outright, as the Lance does in Evangelion),
 *	find_ac() (half of its enchantment counts as armor class), dmgval()
 *	(a blessed one hurts demons and imps more) and makemon.c/minion.c
 *	(like Excalibur it enrages demon lords and princes).  Drain resistance
 *	while wielded.
 */
A("Lancea Longini",		SILVER_SPEAR,
	(SPFX_RESTR|SPFX_DALIGN), 0, 0,
	PHYS(5,12),	SPDF_DRAIN,	NO_CARY,	0, A_LAWFUL, NON_PM, NON_PM, 4000L ),

/*
 *	Vampire Killer (after Castlevania), a lawful bullwhip.  +d5 to hit and
 *	+d8 damage against everything; against the undead, demons (& and i),
 *	werecreatures and vampires (even any that are not undead) another +d10
 *	to hit and +2d10 damage (see spec_abon() and spec_dbon()).  Drain and
 *	lycanthropy resistance while wielded; #invoke reads an uncursed scroll
 *	of remove curse.  It is accepted in the off hand beside anything.
 */
A("Vampire Killer",		BULLWHIP,
	(SPFX_RESTR), 0, 0,
	PHYS(5,8),	(SPDF_DRAIN|SPDF_WERE),	NO_CARY,	UNCURSE_ALL, A_LAWFUL, NON_PM, NON_PM, 3500L ),

/*
 *	Bramblecoat, an artifact cloak of thorns: its thorns do double damage,
 *	it gives extrinsic protection (a point of magic cancellation, see
 *	magic_negation()), a point of damage reduction (armor_dr()) and, worn,
 *	acts as a healthstone of its own beatitude (healthstone_mod()).
 *	#invoke adds 3d100 turns of displacement.
 */
A("Bramblecoat",		CLOAK_OF_THORNS,
	(SPFX_RESTR), 0, 0,
	NO_ATTK,	SPDF_NONE,	NO_CARY,	TIMED_DISPLACE, A_NONE, NON_PM, NON_PM, 3500L ),

/*
 *	The Elder Sign, an artifact touchstone from the vault of the City of
 *	the Gugs (never generated at random, not a gift).  A ward against the
 *	eldritch (is_eldritch(): the zruty class, shoggoths, deep ones): while
 *	it is carried they cannot paralyze or corrode you, sometimes shrink
 *	from you instead of attacking in melee (distfleeck()), and #invoke
 *	drives every one in sight away.
 */
A("The Elder Sign",		TOUCHSTONE,
	(SPFX_NOGEN|SPFX_RESTR), 0, 0,
	NO_ATTK,	SPDF_NONE,	NO_CARY,	ELDER_WARD, A_NEUTRAL, NON_PM, NON_PM, 4000L ),

/*
 *	The Staff of the Archmagi, an unaligned wizard staff, a gift Wizards
 *	favor.  Anyone may wield it (it is not restricted) and any caster
 *	profits from it as from any wizard staff.  +d5 to hit and +d12 damage
 *	against everything.  Wielded, it doubles the damage of the rays and
 *	beams you zap or cast (zhitm() and bhitm() in zap.c).  #invoke is a
 *	potion of gain energy of its own beatitude that restores Pw without
 *	raising the maximum (see the ENERGY_SURGE case in artifact.c).
 */
A("Staff of the Archmagi",	WIZARD_STAFF,
	(SPFX_ATTK), 0, 0,
	PHYS(5,12),	SPDF_NONE,	NO_CARY,	ENERGY_SURGE, A_NONE, PM_WIZARD, NON_PM, 5000L ),

/*
 *	The Eye of Vigor, an unaligned amulet versus poison that anyone may
 *	wear.  Worn, it is sickness resistance as well as the poison
 *	resistance of the amulet, takes half of the physical damage you
 *	suffer (SPFX_HPHDAM), and makes your Constitution 25 (acurr() in
 *	attrib.c).  #invoke cures poisoning, withering, torment and
 *	deadly illness (see the VIGOR_CURE case in artifact.c).
 */
A("The Eye of Vigor",		AMULET_VERSUS_POISON,
	(SPFX_HPHDAM), 0, 0,
	NO_ATTK,	SPDF_NONE,	NO_CARY,	VIGOR_CURE, A_NONE, NON_PM, NON_PM, 4000L ),

/*
 *	The Bolt Boots: jumping boots of copper.  Worn they give shock
 *	resistance (SPDF_ELEC) and double the damage of a kick, which then
 *	counts as a shock and can destroy the rings and wands a creature
 *	carries (dokick.c).  Their jump passes through other creatures, each
 *	struck as by a wand of lightning (apply.c, dothrow.c).  The copper is
 *	in obj_mat() of objclass.h.
 */
A("Bolt Boots",			JUMPING_BOOTS,
	(SPFX_DEFN), 0, 0,
	NO_ATTK,	SPDF_ELEC,	NO_CARY,	0, A_NONE, NON_PM, NON_PM, 3000L ),

/*
 *  terminator; otyp must be zero
 */
A(0, 0, 0, 0, 0, NO_ATTK, SPDF_NONE, NO_CARY, 0, A_NONE, NON_PM, NON_PM, 0L )

};	/* artilist[] (or artifact_names[]) */

#undef	A

#ifndef MAKEDEFS_C
#undef	NO_ATTK
#undef	DFNS
#undef	PHYS
#undef	DRLI
#undef	COLD
#undef	FIRE
#undef	ELEC
#undef	STUN
#undef	DRST
#endif

/*artilist.h*/
